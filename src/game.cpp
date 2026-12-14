#include "game.h"
namespace riven {
Entity& Game::add(int side,Kind k,V p){
    p=nav.snap(p,spec[k].domain);
    bool north=side==1||side==2;
    float heading=north?-2.25f:.9f;
    all.push_back({++serial,side,k,p,side>=2?-heading:heading,spec[k].hp});
    Entity& e=all.back();
    e.shore=nav.coast(p);e.wet=e.shore<0;
    e.fixed=stationary&&k==HQ;
    e.shield=shieldMax(k);
    if(!e.mobile())e.face=north?pi:0;
    return e;
}
void Game::reset(MatchMode choice){
    mode=nav.frontier()?MatchMode::Frontier:(choice==MatchMode::Frontier?MatchMode::Classic:choice);
    players=nav.frontier()?clamp(players,2,4):2;
    practice=false;
    time=0;winner=-1;serial=ticks=nextTicket=0;result.clear();
    all.clear();nav.cache.clear();seams.clear();fx.clear();
    V land=nav.snap((nav.id==MapId::Divide?V{68,15}:V{56,29})*nav.scale,Land,0);
    V sea=nav.snap((nav.id==MapId::Narrows?V{68,60}:V{52,70})*nav.scale,Sea);
    beacons={Beacon{land},Beacon{sea},Beacon{nav.middle},Beacon{nav.mirror(sea,1)},Beacon{nav.mirror(land,1)}};
    if(nav.frontier()){
        for(int i=0;i<4;++i)beacons[i]=Beacon{nav.snap(nav.mirror(V{56,96}*nav.scale,i),Land,0)};
        beacons[4]=Beacon{nav.middle};
    }
    for(int s=0;s<4;++s)team[s]=Side{};
    for(int s=0;s<(nav.frontier()?4:2);++s){
        if(s<2){
            flags[s].home=nav.snap(nav.local({54,91},s),Land,0);
            flags[s].reset();
        }
        if(difficulty==Difficulty::Easy)team[s].think=14/rate();
        // Keep the first ore and construction pad close on every map.
        V port{34,75},offshore{46,79};
        if(nav.id!=MapId::Sound){
            auto water=[&](float x){
                V q{x,nav.home(0).z};
                while(q.z>nav.middle.z-16&&nav.coast(q)>-4)q.z-=1;
                return q;
            };
            port=water(nav.home(0).x+5);
            offshore=water(nav.home(0).x+17);
        }
        harbor[s]=nav.mirror(port,s);
        seams.push_back(nav.local({20,98},s));
        seams.push_back(nav.mirror(offshore,s));
        seams.push_back(nav.local({58,97},s));
        if(nav.frontier()){
            for(V p:{V{80,54},V{68,106},V{27,76},V{11,71},V{48,110},V{82,83},V{44,63}})
                seams.push_back(nav.mirror(p*nav.scale,s));
        }else{
            for(V p:{V{80,54},V{99,99},V{27,24}})seams.push_back(nav.mirror(p*nav.scale,s));
            if(nav.id!=MapId::Sound)for(V p:{V{13,71},V{71,110},V{115,83}})
                seams.push_back(nav.mirror(p*nav.scale,s));
            if(nav.id==MapId::Divide)for(V p:{V{45,59},V{142,103},V{83,23}})
                seams.push_back(nav.mirror(p*nav.scale,s));
        }
        seamsPerSide=int(seams.size())/(s+1);
        if(s<players)add(s,HQ,nav.home(s));
    }
    resetTerrain();
    economy();scan();
}
void Game::economy(){
    for(auto& t:team){
        t.income=0;t.units=0;t.cap=0;t.load=0;t.core=false;t.held=0;
    }
    for(auto& e:all){
        auto& t=team[e.side];
        if(e.hp<=0)continue;
        // Passengers still belong to the army even while hidden inside a dropship.
        if(trainedUnit(e.k))++t.units;
        if(e.progress<1)continue;
        t.cap+=supply(e.k);
        if(e.k==HQ)t.income+=2;
        if(e.k==Mine)t.income+=e.wet?6:4;
        if(e.k==Core)t.core=true;
        t.load+=drain(e.k);
    }
    for(auto& b:beacons)if(b.scoring()){
        ++team[b.owner].held;team[b.owner].income+=1;
    }
    for(auto& t:team)t.income*=rate();
    schedule();
}
void Game::schedule(){
    // Charge a front job once, when it can run. Recompute its reservation when
    // power or technology changes. A repeat goes behind already-waiting jobs.
    for(auto& t:team){t.reserved=0;t.powerWait=false;}
    vector<Entity*> ready;
    for(auto& f:all){
        f.job=Job::Idle;
        if(f.up()&&!f.queue.empty())ready.push_back(&f);
    }
    std::sort(ready.begin(),ready.end(),[](auto a,auto b){return a->ticket<b->ticket;});
    for(Entity* factory:ready){
        auto& f=*factory;
        auto& t=team[f.side];
        Kind k=f.queue.front();
        if(heavy(k)&&!t.core)f.job=Job::Tech;
        else if(t.freePower()<drain(k)){f.job=Job::Power;t.powerWait=true;}
        else if(f.built<0&&t.metal<spec[k].cost)f.job=Job::Metal;
        else{
            if(f.built<0){t.metal-=spec[k].cost;f.built=0;}
            f.job=Job::Running;
            t.reserved+=drain(k);
        }
    }
}
static void controlOutpost(Beacon& b,int players,float rate){
    int lead=-1,best=0,next=0;
    for(int s=0;s<players;++s){
        int points=b.weight[s];
        if(points>best){next=best;best=points;lead=s;}
        else next=max(next,points);
    }
    b.contested=next>0;
    if(best==next)return;
    float pace=dt*rate*(1.f+.5f*min(4,best-next-1))/5;
    if(b.claimant>=0&&b.claimant!=lead){
        b.claim=max(0.f,b.claim-pace);
        if(b.claim<.0001f){b.claim=0;b.claimant=b.owner=-1;}
    }else{
        b.claimant=lead;b.claim=min(1.f,b.claim+pace);
        if(b.claim>=.9999f){b.owner=lead;b.claim=1;}
    }
}
void Game::score(){
    for(auto& b:beacons){
        b.weight={};
        for(auto& e:all)if(e.up()&&!e.reboot&&sq(b.p-e.p)<=Beacon::radius*Beacon::radius)
            b.weight[e.side]+=captureWeight(e.k,e.fixed);
        if(mode==MatchMode::Frontier){controlOutpost(b,players,rate());continue;}
        b.contested=b.weight[0]&&b.weight[1];
        if(int margin=b.balance()){
            int s=margin<0;
            // One point of advantage takes five seconds. Additional strength
            // speeds the flip up to 3x, preserving time for a response.
            float delta=dt*rate()*(1.f+.5f*min(4,abs(margin)-1))/5;
            b.claim=clamp(b.claim+(s?-delta:delta),-1.f,1.f);
            if(fabsf(b.claim)<.0001f)b.claim=0;
            if((b.owner==0&&b.claim<=0)||(b.owner==1&&b.claim>=0))b.owner=-1;
            if((s?-b.claim:b.claim)>=.9999f){b.claim=s?-1.f:1.f;b.owner=s;}
        }
    }
    economy();
    if(practice)return;
    if(mode==MatchMode::Frontier){
        int top=-1,leader=4;
        for(int s=0;s<players;++s){
            auto& t=team[s];
            t.outpostTicks+=t.held;
            if(t.outpostTicks>top){top=t.outpostTicks;leader=s;}
            else if(t.outpostTicks==top)leader=4;
        }
        if(time>=frontierLimit)finish(leader,"Outpost control at 20:00");
        return;
    }
    if(!find(0,HQ)||!find(1,HQ)){
        finish(!find(0,HQ)?(!find(1,HQ)?2:1):0,"Headquarters destroyed");return;
    }
    if(mode==MatchMode::Flags||mode==MatchMode::Hill){
        if(mode==MatchMode::Flags)updateFlags();
        else if(beacons[2].scoring())++team[beacons[2].owner].hillTicks;
        if(time>=opening){
            int diff=mode==MatchMode::Flags?team[0].captures-team[1].captures:team[0].hillTicks-team[1].hillTicks;
            finish(diff==0?2:diff<0,mode==MatchMode::Flags?"Flags returned":"Time holding C");
        }
        return;
    }
    if(mode==MatchMode::Siege){
        if(time>=siegeLimit){
            float diff=find(0,HQ)->hp-find(1,HQ)->hp;
            finish(diff==0?2:diff<0,"HQ health at 15:00");
        }
        return;
    }
    int lead=team[0].held-team[1].held;
    if(lead!=0){
        Side& loser=team[lead>0];
        loser.points=max(0.f,loser.points-fabsf(float(lead))*dt*drainRate());
        if(loser.points<=0)finish(lead>0?0:1,"Territorial dominance");
    }
    if(blitz()&&time>=opening&&winner<0){
        float diff=team[0].points-team[1].points;
        finish(diff==0?(lead==0?2:lead<0):diff<0,"Blitz time limit");
    }
}
void Game::updateFlags(){
    for(int side:{0,1}){
        auto& flag=flags[side];
        if(flag.carrier){
            auto* unit=get(flag.carrier);
            if(unit&&runner(*unit)){flag.p=unit->p;continue;}
            flag.carrier=0;flag.dropped=true;flag.returnTick=ticks+int(20/dt);
        }
        if(flag.dropped){
            bool returned=ticks>=flag.returnTick;
            for(auto& e:all)if(e.side==side&&runner(e)&&dist(e.p,flag.p)<=Flag::radius)returned=true;
            if(returned){flag.reset();continue;}
        }
        for(auto& e:all)if(e.side!=side&&runner(e)&&dist(e.p,flag.p)<=Flag::radius){
            flag.carrier=e.id;flag.dropped=false;flag.p=e.p;
            // A direct trip returns automatically. Respect an explicit route.
            if(e.orders.empty()||(e.orders.size()==1&&!e.orders.front().patrol&&!e.orders.front().focus&&
                dist(e.orders.front().p,e.p)<Flag::radius+2))command(e,flags[e.side].home);
            break;
        }
    }
    // Resolve both pickups before either team can score.
    for(int side:{0,1}){
        auto& stolen=flags[!side];auto& own=flags[side];
        if(stolen.carrier&&!own.carrier&&!own.dropped&&dist(stolen.p,own.home)<=Flag::radius){
            ++team[side].captures;
            stolen.reset();
        }
    }
}
void Game::scan(){
    revealGround();
    for(auto& e:all){
        e.sight=0;e.contacts={};
        if(!e.active())continue;
        bool concealed=false;
        for(auto& j:all)if(j.k==Jammer&&j.side==e.side&&j.up()&&sq(e.p-j.p)<400){concealed=true;break;}
        for(auto& a:all){
            if(!a.up()||a.side==e.side)continue;
            auto& contact=e.contacts[a.side];
            if(contact==2)continue;
            float d=sq(e.p-a.p);
            if(a.k==Radar&&d<48*48&&!concealed)contact=1;
            if(e.k==Sub){
                if(((a.k==Boat||a.k==Gunship)&&d<16*16)||(a.k==Radar&&d<33*33&&!concealed)){
                    contact=2;
                }
            }else{
                float vision=a.k==Jet?32:max(a.type().range+2,a.mobile()?19.f:15.f);
                if(a.mobile()&&!a.plane()&&a.type().domain!=Sea)vision*=nav.terrain(a.p).vision;
                if(d<vision*vision)contact=2;
            }
            if(players==2&&contact==2)break;
        }
        e.sight=e.contacts[e.side?0:1];
    }
}
string Game::enqueue(Entity& f,Kind k){
    if(!f.up()||!producer(f.k))return "Factory not ready";
    if(k==Leviathan){
        if(f.k!=Yard)return "Select a Naval yard";
        if(!team[f.side].core)return "Build a Tech core first";
        if(find(f.side,Leviathan))return "One active flagship per side";
        for(auto& b:all)if(b.side==f.side&&std::find(b.queue.begin(),b.queue.end(),Leviathan)!=b.queue.end())
            return "Flagship already queued";
    }else{
        bool allowed=false;
        for(int i=0;i<slotsFor(f.k);++i)if(product(f.k,i)==k)allowed=true;
        if(!allowed)return "Wrong producer";
    }
    Side& t=team[f.side];
    if(heavy(k)&&!t.core)return "Build a Tech core first";
    if(f.queue.size()>=30)return "Queue full";
    f.queue.push_back(k);
    if(f.queue.size()==1){
        f.ticket=++nextTicket;f.built=-1;
        schedule();
    }
    return "";
}
BatchResult Game::enqueueBatch(const vector<int>& ids,Kind k,int count){
    vector<Entity*> sites;
    for(int id:ids)if(auto* e=get(id);e&&e->side==0&&e->up()&&producer(e->k)&&
        (sites.empty()||e->k==sites.front()->k))sites.push_back(e);
    if(sites.empty())return {0,"Select a completed production building"};
    // A quantity is a total. Use the shortest queue, preferring idle sites.
    for(int i=0;i<count;++i){
        auto* site=*std::min_element(sites.begin(),sites.end(),[](auto a,auto b){
            return a->queue.size()<b->queue.size();
        });
        string error=enqueue(*site,k);
        if(!error.empty())return {i,error};
    }
    return {count,{}};
}
void Game::cancel(Entity& f){
    if(f.queue.empty())return;
    if(f.queue.size()==1&&f.built>=0)team[f.side].metal+=spec[f.queue.front()].cost;
    f.queue.pop_back();
    if(f.queue.empty()){f.built=0;f.ticket=0;schedule();}
}
void Game::cancelSite(Entity& site){
    if(site.side||site.hp<=0||site.progress>=1||site.mobile())return;
    team[0].metal+=floorf(site.type().cost*(1-site.progress));
    site.hp=0;
    for(auto& e:all)if(e.side==0){
        e.orders.erase(std::remove_if(e.orders.begin(),e.orders.end(),
            [&](auto& order){return order.focus==site.id;}),e.orders.end());
    }
}
string Game::place(Entity& eng,Kind k,V& p,bool commit,bool append){
    if(!eng.up()||(!eng.builds()&&!(eng.fixed&&k==Power))||k<=HQ||k>ShieldHub)return "Select an engineer";
    if(eng.reboot>0)return "HQ recovering";
    if(k==Mine){
        V near=seams.front();
        for(V v:seams)if(sq(p-v)<sq(p-near))near=v;
        if(dist(p,near)>5)return "Place on a gold ore deposit";
        p=near;
    }
    auto& type=spec[k];
    V size=footprint(k);
    if(k!=Mine){
        p.x=roundf((p.x-size.x)*.5f)*2+size.x;
        p.z=roundf((p.z-size.z)*.5f)*2+size.z;
    }
    if(p.x<size.x||p.x>nav.W-size.x||p.z<size.z||p.z>nav.H-size.z)return "Too close to map edge";
    if(type.domain==Land&&nav.coast(p)<type.size*.72f)return "Requires dry land";
    if(type.domain==Sea&&nav.coast(p)>-2.1f)return "Requires open water";
    for(auto& b:beacons){
        if(nav.frontier()&&dist(b.p,p)<14.f+len(size))return "Leave the abandoned base clear";
        if(dist(b.p,p)<type.size+3)return "Leave the beacon clear";
    }
    if(mode==MatchMode::Flags&&!practice)
        for(auto& f:flags)if(dist(f.home,p)<type.size+Flag::radius)return "Leave the flag clear";
    for(auto& e:all)if(!e.mobile()&&e.hp>0){
        V sum=footprint(e.k)+size;
        if(fabsf(e.p.x-p.x)<sum.x&&fabsf(e.p.z-p.z)<sum.z)return "Site occupied";
    }
    if(k!=Mine)for(V v:seams)if(dist(p,v)<type.size+1.2f)return "Reserved for an extractor";
    if(eng.fixed){
        if(dist(p,eng.p)>reactorReach)return "Build closer to your HQ";
        for(auto& b:all)if(b.hp>0&&b.builder==eng.id&&b.progress<1)return "HQ already building a reactor";
    }
    if(eng.k==HQ&&dist(nav.snap(p,Shallow),p)>=5.8f)return "Use a hover engineer offshore";
    // A second construction order preserves earlier projects. Ordinary move
    // commands still replace orders unless the player holds Shift.
    if(!eng.fixed&&!eng.orders.empty()){
        auto* last=get(eng.orders.back().focus);
        if(last&&last->side==eng.side&&last->progress<1)append=true;
        if(append&&eng.orders.size()>=maxOrders)return "Builder queue full";
    }
    if(team[eng.side].metal<type.cost)return "More metal needed";
    if(commit){
        team[eng.side].metal-=type.cost;
        auto& e=add(eng.side,k,p);
        e.progress=0;e.hp=type.hp*.2f;e.builder=eng.id;
        clearGround(e);
        if(!eng.fixed)command(eng,p,append,e.id);
    }
    return "";
}
bool Game::command(Entity& e,V p,bool append,int focus,bool patrol,int beacon){
    p=nav.bounds(p,1.6f);
    auto* contact=get(focus);
    bool attack=contact&&contact->side!=e.side;
    if(attack&&(e.mobile()||!producer(e.k))&&!canHit(e,*contact))return false;
    if(patrol||focus||beacon>=int(beacons.size()))beacon=-1;
    if(!e.mobile()){
        if(!producer(e.k)){
            if(attack)e.orders={{contact->p,focus,false}};
            return attack;
        }
        if(!append)e.rally.clear();
        if(e.rally.size()>=16)return false;
        e.rally.push_back({p,focus,patrol,beacon});
        return true;
    }
    if(!append)e.orders.clear();
    bool anchor=patrol&&(e.orders.empty()||!e.orders.back().patrol);
    if(e.orders.size()+(anchor?2:1)>maxOrders)return false;
    e.finishedTick=-1;
    if(e.k==Ferry&&!append)e.fetch=0;
    if(e.type().domain==Land&&dist(p,nav.middle)<9*nav.scale)p=nav.snap(p,Land,1);
    else p=nav.snap(p,e.type().domain);
    if(beacon>=0&&(!captureWeight(e.k,e.fixed)||dist(p,beacons[beacon].p)>Beacon::radius))beacon=-1;
    if(anchor)e.orders.push_back({e.orders.empty()?e.p:e.orders.back().p,0,true});
    bool construction=contact&&!attack&&e.builds()&&contact->progress<1;
    e.orders.push_back({p,focus,patrol,beacon,construction});
    return true;
}
void Game::industry(Entity& e){
    auto& t=team[e.side];
    if(e.progress<1){
        Entity* b=get(e.builder);
        bool local=b&&b->fixed&&e.k==Power&&dist(b->p,e.p)<=reactorReach;
        if(!local&&(!b||b->orders.empty()||b->orders.front().focus!=e.id)){
            bool reserved=b&&std::any_of(b->orders.begin(),b->orders.end(),[&](auto& o){return o.focus==e.id;});
            b=nullptr;
            for(auto& a:all)if(a.builds()&&a.side==e.side&&a.up()&&!a.reboot&&dist(e.p,a.p)<6){
                if(a.orders.empty()){if(!b&&!reserved)b=&a;}
                else if(a.orders.front().focus==e.id){b=&a;break;}
            }
            if(b)e.builder=b->id;
        }
        if(b&&!b->reboot&&(local||dist(b->p,e.p)<6)){
            float delta=dt*rate()/e.type().seconds;
            e.progress=min(1.f,e.progress+delta);
            e.hp=min(e.type().hp,e.hp+e.type().hp*.8f*delta);
        }
        return;
    }
    if(float radius=repairRadius(e.k)){
        for(auto& a:all)if(a.side==e.side&&a.up()&&a.mobile()&&a.hp<a.type().hp&&
            (e.k==Depot||a.plane())&&sq(a.p-e.p)<radius*radius){
            a.hp=min(a.type().hp,a.hp+dt*19);
            e.repairFlash=a.repairFlash=.24f;
        }
    }
    if(!producing(e))return;
    Kind k=e.queue.front();
    e.built+=dt*rate();
    if(e.built<spec[k].seconds)return;
    bool north=e.side==1||e.side==2;
    V exit=e.p+unit((north?pi:0)-.35f+((serial%3)-1)*.46f)*4.6f;
    if(e.k==Factory||e.k==Yard)exit=e.p+V{float(serial%3-1),north?5.6f:-5.6f};
    if(k==Leviathan)exit=e.p+V{e.side==1||e.side==3?-11.f:11.f,0};
    auto& child=add(e.side,k,exit);
    ++t.units;
    t.reserved-=drain(k);t.load+=drain(k);
    for(auto& o:e.rally)command(child,o.p,true,o.focus,o.patrol,o.beacon);
    if(e.repeat&&k!=Leviathan)e.queue.push_back(k);
    e.queue.pop_front();
    e.built=e.queue.empty()?0.f:-1.f;
    e.job=Job::Idle;e.ticket=e.queue.empty()?0:++nextTicket;
}
}
