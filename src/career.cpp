#include "game.h"

namespace riven {
// Each round visits one outpost, then previews the next while in transit.
// The stride is coprime to all three supported outpost counts.
int Orbit::site(const Game& g)const{
    if(!g.career.enabled||g.beacons.empty())return -1;
    int round=g.ticks<first?0:(g.ticks-first)/cycle+(phase(g.ticks)>=window);
    return (int(g.beacons.size())/2+g.nav.seed+3*round)%int(g.beacons.size());
}
void Orbit::step(Game& g){
    int index=site(g);
    if(!active(g.ticks)||index<0){link=owner=-1;progress=0;return;}
    if(owner>=0)return;
    const auto& b=g.beacons[index];
    int side=b.scoring()&&b.weight[b.owner]>0?b.owner:-1;
    if(side!=link){link=side;progress=0;}
    if(side<0||++progress<goal)return;
    owner=side;++won[side];
    auto& stock=g.team[side];
    if(!side?science:stock.crystals<10||stock.biomass<4){
        stock.crystals=min(resourceCap,stock.crystals+4);
        stock.biomass=min(resourceCap,stock.biomass+4);
    }else stock.metal+=180;
}
bool Game::surge(Entity& e){
    if(winner>=0||e.k!=Sub||!e.up()||e.tideReady>ticks)return false;
    e.tideReady=ticks+tideCycle;
    return true;
}
bool Game::inSurge(const Entity& e)const{
    if(e.type().domain!=Sea||!e.up()||!e.mobile())return false;
    for(auto& sub:all)if(sub.side==e.side&&surging(sub,ticks)&&sq(sub.p-e.p)<=tideRadius*tideRadius)return true;
    return false;
}
int veteran(const Entity& e){return min(6,e.merit/3);}

void CareerMatch::secured(Game& game,int id){
    const auto& post=game.beacons[id];
    if(!post.owner){++captured;if(game.nav.island(post.p))++islands;}
    for(auto& e:game.all)if(e.side==post.owner&&e.up()&&trainedUnit(e.k)&&
        captureWeight(e.k,e.fixed)&&sq(e.p-post.p)<=Beacon::radius*Beacon::radius){
        ++game.armies[e.side].captures[e.k];
        e.commend();
    }
}

// Use the match clock so pausing or restoring a checkpoint cannot trigger
// extra payouts. A second facility keeps its network alive without stacking.
static void fieldPerks(Game& game){
    const auto& skills=game.career.skills;
    auto active=[&](Kind k){
        return std::any_of(game.all.begin(),game.all.end(),[=](const Entity& e){
            return !e.side&&e.k==k&&e.up()&&!e.reboot;
        });
    };
    if(game.ticks%(60*ticksPerSecond)==0){
        auto& stock=game.team[0];
        if(skills[Industry]==careerSkillLimit&&active(Mine))
            stock.crystals=min(resourceCap,stock.crystals+1);
        if(skills[Logistics]==careerSkillLimit&&stock.held)
            stock.biomass=min(resourceCap,stock.biomass+1);
        auto& port=game.space.ports[0];
        if(skills[Aerospace]==careerSkillLimit&&port.ready()&&active(Field))
            port.charge=min(SpacePort::capacity,port.charge+1);
    }
    auto* hq=skills[Fortification]==careerSkillLimit?game.find(0,HQ):nullptr;
    bool naval=skills[Maritime]==careerSkillLimit&&active(Yard);
    if(!hq&&!naval)return;
    for(auto& e:game.all)if(!e.side&&e.up()&&!e.reboot&&e.hp<e.type().hp){
        if(hq&&!hq->reboot&&(!e.mobile()||e.k==HQ)&&sq(e.p-hq->p)<=18*18)
            e.hp=min(e.type().hp,e.hp+2);
        if(naval&&e.mobile()&&e.type().domain==Sea)
            e.hp=min(e.type().hp,e.hp+3);
    }
}

void CareerMatch::update(Game& game){
    const auto& us=game.team[0];
    income+=us.income*dt;
    peak=max(peak,us.units);
    if(game.mode==MatchMode::Frontier)for(int s=1;s<game.players;++s)
        deficit=max(deficit,(game.team[s].outpostTicks-us.outpostTicks)/ticksPerSecond);
    if(!enabled||game.ticks%5)return;
    if(game.ticks>0&&game.ticks%ticksPerSecond==0)fieldPerks(game);
    if(faction){
        const auto& f=factions[faction];
        bool active=false;
        for(auto& e:game.all)if(!e.side&&e.up()){
            if(e.k==f.unit)e.merit=max(e.merit,3);
            if(e.k==f.facility)active=true;
        }
        // One network per faction. Extra facilities give redundancy.
        if(active&&game.ticks>0&&game.ticks%ticksPerSecond==0){
            auto& stock=game.team[0];
            if(f.facility==Factory)stock.metal+=1;
            if(game.ticks%(20*ticksPerSecond)==0){
                if(f.facility==Yard)stock.crystals=min(resourceCap,stock.crystals+1);
                if(f.facility==Depot)stock.biomass=min(resourceCap,stock.biomass+1);
            }
            if(f.facility==Field||f.facility==Jammer)for(auto& e:game.all)
                if(!e.side&&e.up()&&(f.facility==Field?e.plane():e.k==Raider))
                    e.hp=min(e.type().hp,e.hp+(f.facility==Field?3.f:4.f));
        }
    }
    // Physical proximity counts, regardless of selection or control groups.
    for(auto& e:game.all){
        e.cohesion=false;
        if(!e.up()||!trainedUnit(e.k))continue;
        int close=0;
        for(const auto& a:game.all)if(a.id!=e.id&&a.side==e.side&&a.up()&&trainedUnit(a.k)
            &&a.plane()==e.plane()&&sq(e.p-a.p)<=64){
            if(a.id==e.partner||++close==2){e.cohesion=true;break;}
        }
    }
}
}
