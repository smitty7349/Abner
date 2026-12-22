#include "game.h"
#include "terrain_ops.h"

namespace riven {
void Convoy::start(){
    *this={};
    enabled=true;
    beach=4; // Also the first landing target for the allied carrier.
}
int Convoy::travel(const Game& g)const{return (g.nav.colossal?150:90)*ticksPerSecond;}
V Convoy::position(const Game& g)const{
    if(beach<0)return g.nav.middle;
    V end=g.beacons[beach].p;
    if(!active())return end;
    return end+(g.harbor[side]-end)*clamp(float(arrival-g.ticks)/travel(g),0.f,1.f);
}
bool Convoy::valid(const Game& g)const{
    // Only a field launch can assign a tide deadline to an engineer.
    for(auto& e:g.all)if(e.k==Engineer&&e.tideReady&&
        (!enabled||e.tideReady<0||e.tideReady%(2*coast::phase)||e.tideReady-g.ticks>2*coast::phase))
        return false;
    bool campaign=g.voyage.index>=teamCampaign;
    if(campaign&&(!g.teams||g.nav.colossal||!enabled||g.voyage.index>=operationCount||
        g.rules.outposts!=g.voyage.mission().rules.outposts))return false;
    if(!enabled)return side==-1&&beach==-1&&!arrival&&!cover&&!damage&&!repairUntil&&!stormUntil&&!escorted&&!raided;
    if((!campaign&&!g.nav.colossal)||!g.nav.frontier()||g.practice)return false;
    if(beach<4||beach>5||beach>=int(g.beacons.size())||side< -1||side>=g.players)return false;
    if(g.ticks<first)return side==-1&&beach==4&&!arrival&&!cover&&!damage&&!repairUntil&&!stormUntil&&!escorted&&!raided;
    int runs=1+(g.ticks-first)/cycle,departure=first+(runs-1)*cycle;
    if(side<0||escorted<0||raided<0||escorted>runs||raided>runs-escorted||stormUntil<0)return false;
    if(cover<0||cover>coverNeeded||damage<0||damage>raidLimit)return false;
    if(active())return arrival==departure+travel(g)&&arrival>g.ticks&&damage<raidLimit&&!repairUntil&&!stormUntil;
    int resolved=stormUntil-stormTime;
    return resolved>=departure&&resolved<=g.ticks&&resolved<=departure+travel(g)&&
        (damage==raidLimit||resolved==departure+travel(g))&&
        (!repairUntil||(repairUntil==resolved+repairTime&&damage<raidLimit&&cover==coverNeeded));
}
void Convoy::step(Game& g){
    int now=g.ticks;
    if(now>=first&&(now-first)%cycle==0){
        int wave=(now-first)/cycle;
        if(g.voyage.index==teamCampaign||g.voyage.index==teamCampaign+1){
            // Give both teams a turn and the optional objective a second chance.
            side=(wave+g.voyage.index-teamCampaign)%2;
        }else{
            // The lowest scoring side gets a chance to recover. Rotate ties.
            side=(g.nav.seed+wave)%g.players;
            for(int s=0;s<g.players;++s)
                if(g.team[s].outpostTicks<g.team[side].outpostTicks)side=s;
        }
        beach=g.beacons.size()>5&&g.harbor[side].x>g.nav.middle.x?5:4;
        arrival=now+travel(g);cover=damage=repairUntil=stormUntil=0;
        return;
    }
    if(now%ticksPerSecond)return;
    if(active()){
        V at=position(g);
        int guards=0,raiders=0;
        bool playerRaiding=false;
        for(const auto& e:g.all){
            if(!trainedUnit(e.k)||!e.up()||!e.type().damage||e.disabledUntil>now||sq(e.p-at)>radius*radius)continue;
            if(e.side==side)++guards;
            else if(!g.ceasefire(e.side,side)){++raiders;if(!e.side)playerRaiding=true;}
        }
        if(raiders>guards)++damage;
        else if(guards){
            cover=min(coverNeeded,cover+1);
            damage=max(0,damage-1);
        }
        if(damage<raidLimit&&now<arrival)return;
        if(damage==raidLimit){
            if(playerRaiding)++raided;
        }else if(guards&&guards>=raiders&&cover==coverNeeded){
            repairUntil=now+repairTime;
            if(!side)++escorted;
        }
        arrival=0;
        stormUntil=now+stormTime;
    }
    if(now<repairUntil){
        V depot=g.beacons[beach].p;
        for(auto& e:g.all)if(e.side==side&&trainedUnit(e.k)&&e.up()&&e.hp<e.type().hp&&sq(e.p-depot)<=fieldRadius*fieldRadius){
            e.hp=min(e.hp+4,e.type().hp);
            e.repairFlash=.24f;
        }
    }
}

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
static void fleet(Game& g,Feat feat,bool reinforcement){
    g.convoy.start();
    auto carrier=[&](int wing){
        auto& ship=g.add(0,LandingShip,g.harbor[g.seat(0,wing)]);
        ship.loading=true;ship.wing=wing;
        for(Kind kind:dropSquad){
            auto& unit=g.add(0,kind,ship.p);
            unit.p=ship.p;unit.wing=wing;unit.carrier=ship.id;
        }
    };
    for(int s:{0,1}){
        g.add(s,Power,g.nav.local({22,90},s)).tier=3;
        if(feat==Feat::Beachhead){
            g.add(s,Power,g.nav.local({30,108},s)).tier=3;
            auto& prototype=g.add(s,s?Arty:Tank,g.nav.local({38,94},s));
            prototype.experimental=true;prototype.tier=3;
            prototype.hp=prototype.type().hp;prototype.shield=prototype.shieldLimit();
        }else{
            g.add(s,Raider,g.nav.local({38,94},s));
            g.add(s,Raider,g.nav.local({38,99},s));
        }
    }
    if(feat==Feat::Escort)carrier(1);
    if(feat==Feat::Beachhead||(feat==Feat::Raid&&reinforcement))carrier(0);
    if(feat==Feat::Beachhead&&reinforcement)
        for(float x:{28.f,33.f})g.add(0,Gunship,g.nav.local({x,92},0));
    for(auto& e:g.all)g.clearGround(e);
    g.economy();g.scan();
}
void Voyage::start(Game& g,int id,bool reinforcement){
    *this={};
    index=id;
    g.relay=cacheSite(g,0);
    if(mission().teams)fleet(g,mission().feat,reinforcement);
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
        case Feat::Escort:achieved=g.convoy.escorted>0;break;
        case Feat::Raid:achieved=g.convoy.raided>0;break;
        case Feat::Beachhead:
            achieved=g.armies[0].landings>=4&&g.beacons[4].owner==0&&g.beacons[4].scoring()&&
                g.beacons[5].owner==0&&g.beacons[5].scoring()&&
                std::any_of(g.all.begin(),g.all.end(),[](const Entity& e){
                    return !e.side&&e.experimental&&e.k!=Factory&&e.up();
                });
            break;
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
