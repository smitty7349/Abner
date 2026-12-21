#include "game.h"

namespace riven {
static int cacheSite(const Game& g,int wave){
    // Route the caches between approaches. Alternating shores give both
    // corners a chance to lead. Each tour visits every beacon exactly once.
    static constexpr int duels[][5]={{0,4,2,1,3},{1,3,2,4,0},{2,0,4,1,3},{3,1,2,4,0}};
    if(g.nav.frontier()){
        int n=int(g.beacons.size());
        return (wave*3+4)%n;
    }
    int route=g.mode==MatchMode::Flags?1:g.mode==MatchMode::Hill?2:g.mode==MatchMode::Siege?3:0;
    return duels[route][wave%5];
}
void Voyage::start(Game& g,int id){
    *this={};
    index=id;
    g.relay=cacheSite(g,0);
}
void Voyage::step(Game& g){
    const auto& side=g.team[0];
    if(!achieved){
        auto scoring=[&](int n){
            return side.held>=n&&std::count_if(g.beacons.begin(),g.beacons.end(),
                [](const Beacon& b){return b.owner==0&&b.scoring();})>=n;
        };
        switch(mission().feat){
        case Feat::Mines:
            achieved=std::count_if(g.all.begin(),g.all.end(),[](const Entity& e){
                return !e.side&&e.k==Mine&&e.up();
            })>=3;break;
        case Feat::Air:achieved=g.find(0,Field)!=nullptr;break;
        case Feat::Hold:achieved=side.held>=3;break;
        case Feat::Upgrade:achieved=side.hqTier>=3;break;
        case Feat::Ports:achieved=g.find(0,Factory)&&g.find(0,Field)&&g.find(0,Yard);break;
        case Feat::Sweep:achieved=side.held>=6;break;
        case Feat::Airlift:{
            const auto& ring=g.beacons[2];
            achieved=g.armies[0].landings>=cargoCapacity&&ring.owner==0&&ring.scoring()&&
                std::any_of(g.all.begin(),g.all.end(),[&](const Entity& e){
                    return !e.side&&e.k==Tank&&e.up()&&sq(e.p-ring.p)<=Beacon::radius*Beacon::radius;
                });
            break;
        }
        case Feat::Screen:{
            auto* hq=g.find(0,HQ);
            if(!hq||hq->reboot)break;
            for(auto& shield:g.all)if(!shield.side&&shield.k==ShieldHub&&shield.up()&&shield.shield>0){
                float reach=shield.shieldReach();
                if(dist(shield.p,hq->p)>reach)continue;
                achieved=std::any_of(g.all.begin(),g.all.end(),[&](const Entity& e){
                    return !e.side&&e.k==Flak&&e.up()&&dist(shield.p,e.p)<=reach;
                });
                if(achieved)break;
            }
            break;
        }
        case Feat::Supply:achieved=g.space.ports[0].trips>=2&&scoring(4);break;
        case Feat::Coalition:achieved=scoring(7)&&g.find(0,Tank)&&g.find(0,Cruiser)&&g.find(0,Jet);break;
        }
    }
    if(g.relay<0||g.ticks%interval)return;
    auto& b=g.beacons[g.relay];
    lastOwner=b.scoring()?b.owner:-1;
    lastValue=value;
    if(lastOwner>=0){
        g.team[lastOwner].metal+=value;
        if(lastOwner==0)++caches;
        value=180;
    }else value=min(300,value+60);
    int wave=g.ticks/interval;
    g.relay=(wave+1)*interval<=g.rules.minutes*60*ticksPerSecond?cacheSite(g,wave):-1;
}
void Logbook::finish(const Game& g){
    if(g.practice||g.winner<0||g.bots[0])return;
    played=min(999999,played+1);
    if(g.winner!=0)return;
    wins=min(played,wins+1);
    if(g.voyage.active()&&open(g.voyage.index)){
        int i=g.voyage.index;
        awards[i]|=g.voyage.awards();
        bestLevel[i]=max(bestLevel[i],int(g.difficulty)+1);
    }
}
}
