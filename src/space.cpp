#include "game.h"

namespace riven {
namespace {
constexpr const char* result[]={
    "", "Station online. One collector deployed.", "Collector online.",
    "Freight delivered. +180 metal.", "Engineer landed.",
    "Lab delivered crystals and biomass.", "Flight returned. Cost refunded."
};
bool heldPost(const Game& g,int side,int post){
    return post>=0&&post<int(g.beacons.size())&&g.beacons[post].owner==side&&g.beacons[post].scoring();
}
void start(SpacePort& port,int job,int to=-1){
    port.work=job;
    port.remaining=SpacePort::duration[job]*ticksPerSecond;
    port.post=to;
}
void touchdown(SpacePort& port,Game& g,int side){
    auto& t=g.team[side];
    const bool crew=port.work==CrewShuttle;
    // Production and any destroyed power sources settle before a new crew
    // can join. Never take capacity away from jobs the player already paid for.
    if(crew)g.economy();
    if(!heldPost(g,side,port.post)||(crew&&t.freePower()<drain(Engineer))){
        port.charge=min(SpacePort::capacity,port.charge+3);
        if(crew)t.metal+=spec[Engineer].cost;
        port.last=6;
        return;
    }
    ++port.trips;
    if(port.work==HaulMetal)t.metal+=180;
    else if(crew){
        V p=g.beacons[port.post].p;
        g.add(side,Engineer,p+norm(g.nav.home(side)-p)*4);
        ++g.armies[side].trained[Engineer];
        if(!side){++g.career.trained;++g.career.made[Engineer];}
    }else{
        t.crystals=min(resourceCap,t.crystals+4);
        t.biomass=min(resourceCap,t.biomass+4);
    }
}
void automate(SpaceLayer& layer,Game& g,int side){
    const auto& p=layer.ports[side];
    auto& t=g.team[side];
    // Other stations are private. Invest on our own clock and budget.
    int opening=g.career.enabled?180:300;
    if(g.difficulty==Difficulty::Easy||p.work||!t.core||g.ticks<opening*ticksPerSecond)return;
    int target=-1;
    for(int i=0;i<int(g.beacons.size());++i)if(heldPost(g,side,i)){target=i;break;}
    if(target<0)return;
    if(!p.ready()&&t.metal>=750+SpacePort::stationCost)layer.order(g,side,SpaceStation,target);
    else if(p.ready()&&p.collectors<3&&t.metal>=750+SpacePort::collectorCost)layer.order(g,side,SpaceCollector,target);
    else{
        // Scout ahead of an advancing group. Use our own orders and public
        // waypoint ownership, even if nobody has identified an enemy yet.
        if(p.charge>=2&&t.coreTier>=satelliteTier&&t.freePower()>=satelliteSpecs[0].power+4&&
           t.satellites[0].ready<=g.ticks){
            int destination=-1,most=1;
            for(int i=0;i<int(g.beacons.size());++i){
                const auto& b=g.beacons[i];
                if(b.owner==side)continue;
                int moving=0;
                for(const auto& u:g.all)if(u.side==side&&u.up()&&trainedUnit(u.k)&&!u.orders.empty()&&
                    sq(u.orders.front().p-b.p)<Beacon::radius*Beacon::radius&&sq(u.p-b.p)>20*20)++moving;
                if(moving>most){most=moving;destination=i;}
            }
            if(destination>=0&&layer.order(g,side,SpaceRecon,destination).empty())return;
        }
        if(p.charge>=3)layer.order(g,side,SpaceMetal,target);
    }
}
}

float SpacePort::progress()const{
    return work?1-remaining*dt/duration[work]:0;
}
string SpacePort::outcome()const{return result[last];}

string SpaceLayer::blocked(const Game& g,int side,int action,int post)const{
    if(side<0||side>=g.players||g.practice||g.winner>=0)return "Orbit unavailable";
    if(action==SpaceScience&&!g.career.enabled)return "Lab supplies require a career battle.";
    auto& t=g.team[side];
    auto& p=ports[side];
    if(!t.core)return "Build a Tech Core to connect.";
    if(!p.ready()&&action!=SpaceStation)return "Build your station first.";
    if(action==SpaceAurora){
        if(!heldPost(g,side,post))return "Choose a waypoint you control.";
        if(p.shieldReady>g.ticks)return "Aurora ready in "+std::to_string(int(ceilf((p.shieldReady-g.ticks)*dt)))+"s.";
        if(p.charge<4)return "Wait for 4 orbital charges.";
        return "";
    }
    if(action==SpaceRecon||action==SpaceRepair){
        const bool recon=action==SpaceRecon;
        const int charge=recon?2:3;
        if(post<0||post>=int(g.beacons.size()))return "Select a waypoint.";
        if(p.charge<charge)return "Waiting for orbital charge.";
        return g.satelliteBlock(side,recon?Satellite::Recon:Satellite::Repair,true);
    }
    if(p.work)return "Dock occupied. Let the current job finish.";
    if(action==SpaceStation||action==SpaceCollector){
        const bool station=action==SpaceStation;
        if(station&&p.ready())return "Your station is already online.";
        if(p.collectors>=3)return "All three collectors are online.";
        const int price=station?SpacePort::stationCost:SpacePort::collectorCost;
        if(t.metal<price)return "Need "+std::to_string(price)+" metal.";
        return "";
    }
    if(action!=SpaceMetal&&action!=SpaceEngineer&&action!=SpaceScience)return "Unknown order.";
    if(!heldPost(g,side,post))return "Choose a waypoint you control.";
    if(p.charge<3)return "Wait for 3 orbital charges.";
    if(action==SpaceScience&&t.crystals>=resourceCap&&t.biomass>=resourceCap)return "Storage is full.";
    if(action==SpaceEngineer){
        if(t.freePower()<drain(Engineer))return "Need 1 free power for an engineer.";
        if(t.metal<spec[Engineer].cost)return "Need 90 metal for an engineer.";
    }
    return "";
}

string SpaceLayer::order(Game& g,int side,int action,int post){
    if(auto why=blocked(g,side,action,post);!why.empty())return why;
    auto& p=ports[side];
    auto& t=g.team[side];
    if(action==SpaceAurora){
        p.charge-=4;
        p.shieldPost=post;
        p.shieldUntil=g.ticks+20*ticksPerSecond;
        p.shieldReady=g.ticks+90*ticksPerSecond;
        return "";
    }
    if(action==SpaceRecon||action==SpaceRepair){
        // Share the surface cooldown and power draw. Charge covers the fare.
        const bool recon=action==SpaceRecon;
        string why=g.callSatellite(side,recon?Satellite::Recon:Satellite::Repair,g.beacons[post].p,true);
        if(why.empty())p.charge-=recon?2:3;
        return why;
    }
    if(action==SpaceStation||action==SpaceCollector){
        const bool station=action==SpaceStation;
        t.metal-=station?SpacePort::stationCost:SpacePort::collectorCost;
        start(p,station?BuildStation:BuildCollector);
        return "";
    }
    if(action==SpaceEngineer)t.metal-=spec[Engineer].cost;
    p.charge-=3;
    start(p,action==SpaceMetal?HaulMetal:action==SpaceEngineer?CrewShuttle:HaulScience,post);
    return "";
}

bool SpaceLayer::protectedAt(const Game& g,int side,V point)const{
    if(side<0||side>=g.players)return false;
    const auto& p=ports[side];
    return p.shieldUntil>g.ticks&&p.shieldPost>=0&&p.shieldPost<int(g.beacons.size())&&
        sq(g.beacons[p.shieldPost].p-point)<=SpacePort::radius*SpacePort::radius;
}

void SpaceLayer::step(Game& g){
    for(auto& e:g.fx)if(e.burst&&e.time==e.ttl&&e.y1==0&&!g.waterTile(e.a)){
        scars[nextScar]={e.a,clamp(e.y2*1.7f,1.6f,16.f),g.ticks};
        nextScar=(nextScar+1)%int(scars.size());
    }
    if(g.practice||g.winner>=0)return;
    for(int s=0;s<g.players;++s){
        auto& p=ports[s];
        if(g.bots[s]&&g.ticks%(5*ticksPerSecond)==s)automate(*this,g,s);
        if(g.team[s].core){
            if(p.charge<SpacePort::capacity&&(p.harvest+=p.collectors)>=SpacePort::cycle){
                p.harvest-=SpacePort::cycle;
                ++p.charge;
            }
        }else if(p.work<HaulMetal)continue; // Launched shuttles finish independently.
        if(!p.work||--p.remaining>0)continue;
        p.last=p.work;p.eventTick=g.ticks;
        if(p.work==BuildStation){p.collectors=1;p.charge=3;}
        else if(p.work==BuildCollector)++p.collectors;
        else touchdown(p,g,s);
        start(p,DockFree);
    }
}
}
