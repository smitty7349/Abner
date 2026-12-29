#include "game.h"

namespace riven {
namespace {
bool canTake(const Game& g,const Entity& worker,const Entity& target){
    if(worker.k!=Engineer||worker.tier<2||target.side==worker.side||g.ceasefire(worker.side,target.side)||!target.up()||
       !trainedUnit(target.k)||target.plane()||submarine(target.k)||flagship(target.k)||
       target.k==Engineer||target.hp>.30f*target.type().hp||g.seen(target,worker.side)!=2||
       target.boarding()||target.loading||target.fetch||target.reboot)return false;
    for(auto& f:g.flags)if(f.carrier==target.id)return false;
    // Never separate passengers from a carrier, including inbound passengers.
    if(transport(target.k)&&g.cargoCount(target,true))return false;
    return true;
}
bool rebuild(const Entity& worker,const Wreck& wreck){
    return worker.k==Salvager&&worker.tier>=3&&wreck.side==worker.side&&!flagship(wreck.k);
}
bool reserved(const Game& g,int side,int id){
    for(auto& ally:g.all)if(ally.side==side&&ally.up())
        for(auto& o:ally.orders)if(o.recover==id)return true;
    return false;
}
void deploy(Game& g,const Entity& worker,Kind k,V p,float fraction,bool rebuilt){
    auto& e=g.add(worker.side,k,p);
    e.hp=e.type().hp*fraction;
    e.shield=0;
    e.repairFlash=.5f;
    e.rebuilt=rebuilt;
    // Consume free capacity now, even when several jobs finish in one tick.
    // These recruits were not trained, just like units from supply pods.
    auto& team=g.team[e.side];
    if(trainedUnit(k))++team.units;
    team.load+=drain(k);
    team.cap+=e.output();
}
}

void Recovery::reset(const Game& g){
    *this=Recovery{};
    if(!g.nav.frontier())return;
    // The four recognizable ruins around a Frontier outpost share their
    // coordinates with the renderer. Leave room for full-size foundations.
    auto place=[&](Kind k,V p,float yaw,float scale,float damage){
        auto size=footprint(k);
        if(p.x<size.x||p.z<size.z||p.x>g.nav.W-size.x||p.z>g.nav.H-size.z||
           g.nav.coast(p)<spec[k].size*.72f)return;
        for(auto& other:ruins)if(overlaps({k,p},{other.k,other.p}))return;
        for(auto& b:g.beacons)if(dist(b.p,p)<spec[k].size+3)return;
        for(auto seam:g.seams)if(overlaps({k,p},{Mine,seam}))return;
        ruins.push_back({-1-int(ruins.size()),k,p,yaw,scale,damage});
    };
    float yaw=.34f;
    for(auto& b:g.beacons){
        if(g.nav.coast(b.p)<=0)continue;
        V axis=unit(yaw),across=perp(axis);
        place(Factory,b.p+axis*10.7f,yaw+1.4f,.87f,.82f);
        place(Radar,b.p+axis*9+across*8.5f,yaw,.86f,.64f);
        place(Power,b.p-axis*9.7f,yaw+2.7f,.94f,.74f);
        place(Depot,b.p-axis*9+across*6,yaw,.76f,.42f);
        yaw+=1.19f;
    }
}

bool Recovery::visible(const Game& g,const Wreck& w,int side)const{
    return side>=0&&side<g.players&&(w.known&(1<<side))&&w.until>g.ticks;
}
void Recovery::notice(const Game& g,const Entity& worker,const string& text){
    if(worker.side==0){message=text;eventTick=g.ticks;}
}
void Recovery::scrap(Game& g,Entity& worker,vector<Wreck>::iterator at){
    int metal=g.scrapValue(worker,*at);
    if(g.combatRewards&&!g.practice){
        auto& combat=g.armies[worker.side].combat;
        combat.salvage=min(100000000,combat.salvage+metal);
    }
    g.team[worker.side].metal+=metal;
    int rare=g.team[worker.side].collectRare(g.rareSalvage(worker.side,*at));
    if(!worker.side)g.pickups.push_back({at->p,metal,g.time+1.5f,0,0,rare});
    worker.repairFlash=.4f;
    worker.commend();
    wrecks.erase(at);
}

bool Recovery::order(Game& g,Entity& worker,V p,bool append,int focus){
    if((worker.k!=Engineer&&worker.k!=Salvager)||!worker.up()||worker.reboot||worker.escort||g.winner>=0)
        return false;
    int id=0;
    V goal{};
    if(focus){
        auto* enemy=g.get(focus);
        if(!enemy||!canTake(g,worker,*enemy))return false;
        id=focus;goal=enemy->p;
    }else{
        float best=2.5f*2.5f;
        for(auto& w:wrecks)if(visible(g,w,worker.side)&&sq(p-w.p)<best){
            best=sq(p-w.p);id=w.id;goal=w.p;
        }
        if(worker.k==Engineer&&worker.tier>=2)
            for(auto& r:ruins)if(!r.claimed&&sq(p-r.p)<best){
                best=sq(p-r.p);id=r.id;goal=r.p;
            }
        if(!id)return false;
        if(worker.k==Salvager){
            V from=append&&!worker.orders.empty()?worker.orders.back().p:worker.p;
            if(g.access(worker.k,from,goal,autoReach-.25f,&goal)!=Access::Direct)return false;
        }
    }
    if(!g.command(worker,goal,append))return false;
    auto& o=worker.orders.back();
    o.p=goal;
    o.recover=id;
    o.focus=focus;
    return true;
}

bool Recovery::work(Game& g,Entity& worker){
    if(worker.orders.empty()||!worker.orders.front().recover)return false;
    auto& o=worker.orders.front();
    auto finish=[&](){worker.orders.pop_front();return true;};
    if(worker.k!=Engineer&&worker.k!=Salvager)return finish();
    Entity* target=nullptr;
    Derelict* ruin=nullptr;
    auto wreck=wrecks.end();
    int duration=restoreTicks;
    bool dismantle=false;
    V point=o.p;
    Kind kind=MeshCount;
    if(o.focus){
        target=g.get(o.focus);
        if(!target||!canTake(g,worker,*target))return finish();
        point=o.p=target->p;kind=target->k;
        duration=hijackTicks;
    }else if(o.recover<0){
        if(worker.k!=Engineer||worker.tier<2||o.recover< -int(ruins.size()))return finish();
        ruin=&ruins[-o.recover-1];
        if(ruin->claimed)return finish();
        point=ruin->p;kind=ruin->k;
    }else{
        wreck=std::find_if(wrecks.begin(),wrecks.end(),[&](auto& w){return w.id==o.recover;});
        if(wreck==wrecks.end()||!visible(g,*wreck,worker.side))return finish();
        point=wreck->p;kind=wreck->k;
        dismantle=!rebuild(worker,*wreck);
        if(dismantle)duration=scrapTicks;
    }
    float reach=worker.k==Salvager?autoReach:4.5f;
    if(sq(worker.p-point)>reach*reach){
        o.workTicks=0;
        if(!worker.waits(g.nav))g.steer(worker,o.p,0);
        return true;
    }
    worker.repairFlash=.2f;
    if(++o.workTicks<duration)return true;
    if(dismantle){
        scrap(g,worker,wreck);
        return finish();
    }
    auto& team=g.team[worker.side];
    if((drain(kind)>0&&team.freePower()<drain(kind))||(heavy(kind)&&!team.core)){
        if(o.workTicks==duration)notice(g,worker,heavy(kind)&&!team.core?
            "Recovery paused    /    Build a Tech Core":"Recovery paused    /    Need more power");
        o.workTicks=duration;
        return true;
    }
    if(target){
        // Replace the ID so old control groups, escort links, orders and
        // incoming repairs cannot command the unit after conversion.
        if(target->partner)g.unpair(*target);
        deploy(g,worker,kind,point,target->hp/target->type().hp,target->rebuilt);
        auto& previous=g.team[target->side];
        --previous.units;previous.load-=drain(kind);
        target->rebuilt=true;target->hp=0;
        notice(g,worker,string("Captured    /    ")+spec[kind].name);
    }else if(ruin){
        deploy(g,worker,kind,point,.5f,false);
        ruin->claimed=true;
        worker.commend();
        notice(g,worker,string("Reclaimed    /    ")+spec[kind].name);
    }else{
        deploy(g,worker,kind,point,.5f,true);
        wrecks.erase(wreck);
        worker.commend();
        notice(g,worker,string("Rebuilt    /    ")+spec[kind].name);
    }
    return finish();
}

void Recovery::step(Game& g){
    wrecks.erase(std::remove_if(wrecks.begin(),wrecks.end(),[&](auto& w){
        return w.until<=g.ticks;
    }),wrecks.end());
    for(auto& e:g.all){
        if(e.hp>0||e.rebuilt||!trainedUnit(e.k)||e.carrier||e.progress<1)continue;
        int known=1<<e.side;
        for(int s=0;s<g.players;++s)if(g.seen(e,s)==2)known|=1<<s;
        wrecks.push_back({e.id,e.k,e.p,g.ticks+lifetime,e.side,known});
    }
    if(wrecks.empty()||g.ticks%ticksPerSecond)return;
    for(auto& e:g.all){
        if(!e.up()||e.reboot)continue;
        bool idle=e.k==Salvager&&!e.partner&&g.idle(e);
        // A bot may redirect a plain move toward known debris, but not a
        // flag carrier, escort, transport reservation or capture route.
        bool scout=e.k==Salvager&&g.bots[e.side]&&!g.practice&&!e.partner&&!e.wave&&
            (g.mode!=MatchMode::Flags||g.flags[!e.side].carrier!=e.id)&&
            (e.orders.empty()||(e.orders.size()==1&&!e.orders.front().focus&&
             !e.orders.front().recover&&!e.orders.front().patrol&&e.orders.front().beacon<0));
        auto nearest=wrecks.end();
        float best=scout?40.f*40.f:autoReach*autoReach;
        for(auto it=wrecks.begin();it!=wrecks.end();++it){
            if(!idle&&!scout&&(it->known&(1<<e.side)))continue;
            float d=sq(e.p-it->p);
            if(d<=autoReach*autoReach)it->known|=1<<e.side;
            if(d>best||(!idle&&!scout)||!visible(g,*it,e.side))continue;
            // Leave the player time to select a rebuild. Another crawler
            // must never consume a wreck reserved by an allied route.
            if(it->until-g.ticks>lifetime-4*ticksPerSecond||reserved(g,e.side,it->id))continue;
            if(d>autoReach*autoReach&&g.access(e.k,e.p,it->p,autoReach-.25f)!=Access::Direct)continue;
            nearest=it;best=d;
        }
        if(nearest==wrecks.end())continue;
        if(scout&&(best>autoReach*autoReach||!idle||rebuild(e,*nearest)))
            order(g,e,nearest->p);
        else scrap(g,e,nearest);
    }
}
}
