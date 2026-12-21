#include "crew.h"
#include "templates.h"

namespace riven {
int crewBonus(const Game& game,const Entity& engineer){
    if(engineer.k!=Engineer||!engineer.up()||engineer.reboot)return 0;
    int count=0;
    for(const auto& e:game.all){
        if(e.side!=engineer.side||e.k!=Engineer||!e.up()||e.reboot||sq(e.p-engineer.p)>12*12)continue;
        if(++count==5)return 20;
    }
    return count>=3?10:0;
}

string assignCrew(Game& game,const vector<int>& selected,Kind work,int quantity,bool append,int sites,int nearest){
    if(game.winner>=0)return "Match over";
    bool capture=work==Engineer;
    if(!capture&&work!=Mine&&work!=Power)return "Choose a crew task";
    bool everyDeposit=work==Mine&&quantity==allExtractors;
    if(!capture&&!everyDeposit&&(quantity<1||quantity>maxLayout))return "Choose 1 to 100 sites";
    struct Worker {
        Entity* unit;
        int assigned=0;
        bool keep=false;
    };
    vector<Worker> workers;
    for(auto& e:game.all){
        if(e.side||e.k!=Engineer||!e.up()||e.reboot||e.partner||e.wave||e.boarding()||(work==Mine&&e.escort)||
           std::find(selected.begin(),selected.end(),e.id)==selected.end())continue;
        // A normal click replaces plain routes. Never abandon a funded site,
        // pending layout or repair. Shift appends even after a movement order.
        bool keep=append||std::any_of(e.orders.begin(),e.orders.end(),[](const Order& o){
            return o.construction||o.focus||o.repair||o.recover;
        });
        if(!keep||e.orders.size()<maxBuilderOrders)workers.push_back({&e,0,keep});
    }
    if(workers.empty())return "Select an available, unpaired engineer";
    int count=0,used=0;
    if(capture){
        std::array<bool,maxOutposts> reserved{};
        for(auto& e:game.all)if(e.side==0&&e.k==Engineer&&e.up()){
            bool replacing=std::any_of(workers.begin(),workers.end(),[&](auto& w){return w.unit==&e&&!w.keep;});
            if(!replacing)for(auto& o:e.orders)if(o.beacon>=0)reserved[o.beacon]=true;
        }
        // Rank from the crew's current positions before routing. A chain
        // of short hops could otherwise take the crew far from its start.
        if(nearest>0){
            vector<std::pair<float,int>> candidates;
            for(int i=0;i<int(game.beacons.size());++i){
                auto& b=game.beacons[i];
                if(reserved[i]||!b.owner||(sites&&!(sites&(1<<i))))continue;
                float best=1.e20f;
                for(auto& w:workers)if(sq(w.unit->p-b.p)<best&&
                    game.access(Engineer,w.unit->p,b.p,Beacon::radius)==Access::Direct)
                    best=sq(w.unit->p-b.p);
                if(best<1.e20f)candidates.emplace_back(best,i);
            }
            if(candidates.empty())return "No new capture stops available";
            std::sort(candidates.begin(),candidates.end());
            sites=0;
            for(int i=0;i<min(nearest,int(candidates.size()));++i)sites|=1<<candidates[i].second;
        }
        // One new stop per engineer per pass. Choose the nearest available
        // pair each time, then route from the end of that worker's queue.
        for(;;){
            Worker* chosen=nullptr;
            float best=0;
            int target=-1;
            V destination;
            for(auto& w:workers){
                auto& e=*w.unit;
                if((w.keep&&e.orders.size()>=maxBuilderOrders)||(chosen&&w.assigned>chosen->assigned))continue;
                V origin=w.keep&&!e.orders.empty()?e.orders.back().p:e.p;
                for(int i=0;i<int(game.beacons.size());++i){
                    const auto& b=game.beacons[i];
                    if(reserved[i]||!b.owner||(sites&&!(sites&(1<<i))))continue;
                    float distance=sq(origin-b.p);
                    if(chosen&&w.assigned==chosen->assigned&&distance>=best)continue;
                    V dest;
                    if(game.access(e.k,origin,b.p,Beacon::radius,&dest)!=Access::Direct)continue;
                    target=i;chosen=&w;best=distance;destination=dest;
                }
            }
            if(!chosen)break;
            reserved[target]=true;
            auto& e=*chosen->unit;
            if(game.command(e,destination,chosen->keep,0,false,target)){
                e.orders.back().secure=0;
                chosen->keep=true;used+=chosen->assigned++==0;++count;
            }
        }
        if(!count)return "No new capture stops available";
    }else if(work==Mine){
        // All unpaired hover engineers can reach the same deposits. Reserve
        // each one once, balancing new jobs before comparing travel distance.
        auto& first=*workers.front().unit;
        auto deposits=freeDeposits(game,first,first.p,int(game.seams.size()));
        if(deposits.empty())return "No free deposits on this map";
        if(everyDeposit)quantity=int(deposits.size());
        while(count<quantity&&!deposits.empty()){
            Worker* chosen=nullptr;
            float distance=0;
            int next=0;
            for(auto& w:workers){
                auto& e=*w.unit;
                if((w.keep&&e.orders.size()>=maxBuilderOrders)||(chosen&&w.assigned>chosen->assigned))continue;
                V from=w.keep&&!e.orders.empty()?e.orders.back().p:e.p;
                for(int i=0;i<int(deposits.size());++i){
                    float d=sq(deposits[i].p-from);
                    if(chosen&&w.assigned==chosen->assigned&&d>=distance)continue;
                    chosen=&w;next=i;distance=d;
                }
            }
            if(!chosen)break;
            auto& e=*chosen->unit;
            auto site=deposits[next];
            deposits.erase(deposits.begin()+next);
            std::deque<Order> previous;
            if(!chosen->keep)previous.swap(e.orders);
            if(!game.stamp(e,{site},true,true).empty()){
                if(!chosen->keep)previous.swap(e.orders);
                continue;
            }
            takeCommand(game,e);
            e.orders.back().autoBuild=false;
            chosen->keep=true;used+=chosen->assigned++==0;++count;
        }
        if(!count)return "No room for extractors in the crew's queues";
    }else{
        // Stamp one legal site at a time. The next worker sees the updated
        // reservations, including sites that have not drawn metal yet.
        bool progress=true;
        while(count<quantity&&progress){
            progress=false;
            for(auto& w:workers){
                if(count==quantity)break;
                auto& e=*w.unit;
                if(w.keep&&e.orders.size()>=maxBuilderOrders)continue;
                auto site=autoSites(game,e,work,1,e.p,false);
                if(site.empty())continue;
                std::deque<Order> previous;
                if(!w.keep)previous.swap(e.orders);
                if(!game.stamp(e,site,true,true).empty()){
                    if(!w.keep)previous.swap(e.orders);
                    continue;
                }
                // The task belongs to the selected group. Idle workers
                // elsewhere should not pull sites from these queues.
                e.orders.back().autoBuild=false;
                w.keep=true;used+=w.assigned++==0;++count;progress=true;
            }
        }
        if(!count)return "No free reactor sites within 60 units";
    }
    string label=capture?"capture stop":work==Mine?"extractor":"reactor";
    string total=std::to_string(count);
    if(capture&&count<nearest)total+=" of "+std::to_string(nearest);
    if(!capture&&count<quantity)total+=" of "+std::to_string(quantity);
    return total+" "+label+(count==1?"":"s")+" queued   /   "+std::to_string(used)+" engineer"+(used==1?"":"s");
}

float repairRate(const Game& game,const Entity& engineer){
    return engineerRepairRate*engineer.workRate()*(1+.01f*crewBonus(game,engineer))*
        (1+.1f*game.career.tech(engineer.side,Fortification)+.05f*veteran(engineer));
}

void updateCrew(Game& game){
    for(auto& e:game.all)if(e.k==Engineer&&e.up()&&!e.reboot){
        while(!e.orders.empty()&&e.orders.front().secure>=0){
            auto& o=e.orders.front();
            const auto& b=game.beacons[o.beacon];
            // Walk already holds a beacon order until the site scores. Skip
            // stops secured by someone else, or contested without progress.
            if(b.owner!=e.side||!b.scoring()){
                int rival=0;
                for(int s=0;s<game.players;++s)if(s!=e.side)rival=max(rival,b.weight[s]);
                if(sq(e.p-b.p)>Beacon::radius*Beacon::radius||!rival||b.weight[e.side]>rival){
                    o.secure=0;break;
                }
                if(++o.secure<crewWait)break;
            }
            e.orders.pop_front();
            if(e.orders.empty())e.finishedTick=game.ticks;
        }
    }
}
}
