#include "game.h"
#include "crew.h"
#include <unordered_set>
namespace riven {
namespace {
constexpr int second=ticksPerSecond;
int cycle(const Entity& e,int seconds){
    return seconds*second*(100-5*(e.tier-1)-(veteran(e)>=3?15:0))/100;
}
Entity* nearestEnemy(Game& g,const Entity& e,float radius,unsigned mask){
    Entity* result=nullptr;
    float closest=radius*radius;
    for(auto& a:g.all)if(g.canHit(e,a)&&g.seen(a,e.side)==2&&(mask&g.targetClass(a))){
        float d=sq(a.p-e.p);
        if(d<=closest){closest=d;result=&a;}
    }
    return result;
}
void jump(Game& g,Entity& e){
    if(!e.orders.empty()&&(e.orders.front().patrol||e.boarding()))return;
    auto* target=nearestEnemy(g,e,11,OnLand);
    if(!target||!g.nav.sameLand(e.p,target->p))return;
    V to=g.nav.snapLand(target->p+norm(e.p-target->p)*2,e.p);
    if(sq(to-e.p)>121)return;
    e.p=to;e.abilityUntil=g.ticks+4*second;e.abilityReady=g.ticks+cycle(e,18);
    if(!e.side||e.sight==2)g.fx.push_back({to,to,0,4,.48f,.48f,e.side,true});
    for(auto& a:g.all)if(g.canHit(e,a)&&g.targetClass(a)==OnLand&&sq(a.p-to)<25){
        g.damageFrom(e,a,32.f+6*e.level());
        if(a.mobile())a.slowedUntil=max(a.slowedUntil,g.ticks+2*second);
    }
}
Entity* hospital(Game& g,const Entity& e){
    Entity* base=nullptr;
    for(auto& a:g.all)if(a.side==e.side&&(a.k==HQ||a.k==Depot)&&a.up()&&
        (!base||sq(a.p-e.p)<sq(base->p-e.p)))base=&a;
    return base;
}
}

void Game::formations(){
    // Collect occupied transports once, even when many squads overlap.
    nearby.build(all,nav.W,nav.H);
    std::unordered_set<int> occupied;
    for(auto& a:all)if(a.carrier&&a.hp>0)occupied.insert(a.carrier);
    for(auto& e:all){
        e.formation=NoBonus;e.inspired=false;
        if(!trainedUnit(e.k)||!e.up())continue;
        std::array<int,MeshCount> n{};
        int subs=0,loaded=0;
        for(int index:nearby.query(all,e.p,18,false)){
            const auto& a=all[index];
            if(!a.up()||a.side!=e.side||!trainedUnit(a.k)||sq(a.p-e.p)>18*18)continue;
            ++n[a.k];
            if(submarine(a.k))++subs;
            if(a.k==Ferry&&occupied.count(a.id))++loaded;
            if(a.id!=e.id&&veteran(a)>=4&&sq(a.p-e.p)<=12*12)e.inspired=true;
        }
        if((e.k==Tank||e.k==Truck||e.k==ShieldPack)&&n[Tank]>=5&&n[Truck]>=2&&n[ShieldPack])e.formation=Spearhead;
        else if(e.k==Arty&&n[Arty]>=3&&n[Engineer]>=2&&n[Tank]>=2)e.formation=SiegeLine;
        else if(submarine(e.k)&&subs>=4)e.formation=HunterPack;
        else if((e.k==Leviathan||e.k==Jet||e.k==Cruiser)&&n[Leviathan]&&n[Cruiser]>=2&&n[Jet]>=3)e.formation=CarrierGroup;
        else if((e.k==Ferry||e.k==Gunship)&&loaded>=3&&n[Gunship]>=2)e.formation=Airborne;
        else if(e.k==Engineer&&n[Engineer]>=5&&crewBonus(*this,e)==20)e.formation=ConstructionCorps;
    }
    nearby.clear();
}

// Contacts are derived from the local sensor picture, never additional combatants.
bool Game::falseContact(const Entity& ghost,int viewer,V& p)const{
    if(ghost.k!=GhostSub||!ghost.up()||ghost.side==viewer||seen(ghost,viewer)==2)return false;
    p=nav.bounds(ghost.p+unit(ghost.id*1.9f+time*.13f)*10.f,3);
    if(reconCovers(viewer,p)||convoy.blackout(ticks,p,nav.middle)||convoy.blackout(ticks,ghost.p,nav.middle)||
       std::any_of(all.begin(),all.end(),[&](const Entity& j){
           return j.screens(ghost.side,p,ticks)||j.screens(ghost.side,ghost.p,ticks);
       }))return false;
    bool radar=false;
    for(auto& a:all)if(a.side==viewer&&a.up()&&a.disabledUntil<=ticks){
        float d=dist(a.p,p);
        if(a.k==Radar&&d<radarReach(a.level(),viewer))radar=true;
        if((a.k==Sweeper&&d<=14)||(a.k==Jet&&d<25)||d<9)return false;
    }
    return radar;
}

bool Game::evacuate(Entity& plane){
    if(plane.k!=Valkyrie||!plane.fetch)return false;
    auto* unit=get(plane.fetch);
    if(!unit||unit->carrier!=plane.id){plane.fetch=0;return false;}
    auto* base=hospital(*this,plane);
    if(base&&dist(base->p,plane.p)>4){
        steer(plane,base->p,2);
        unit->p=plane.p;
        return true;
    }
    unit->carrier=plane.fetch=0;
    unit->p=nav.snap(plane.p,Land);
    unit->hp=min(unit->type().hp,unit->hp+.25f*unit->type().hp);
    unit->repairFlash=.6f;unit->finishedTick=ticks;
    plane.commend();
    return true;
}

void Game::specialists(){
    bool rescan=false;
    if(ticks%10==1)formations();
    for(auto& e:all){
        if(!e.up()||!trainedUnit(e.k))continue;
        if(veteran(e)<6&&++e.experienceTicks>=120*second){e.experienceTicks=0;e.commend();}
        // Commanders rally once under sustained fire. Legendary crews extend
        // their emergency protection to nearby allies of the same branch.
        if(veteran(e)>=5&&e.serviceReady<=ticks&&e.hp<.4f*e.type().hp){
            e.serviceReady=ticks+60*second;
            e.hp=min(e.type().hp,e.hp+.12f*e.type().hp);
            e.guardUntil=ticks+5*second;
            if(veteran(e)==6)for(auto& a:all)if(a.side==e.side&&a.up()&&trainedUnit(a.k)&&
              a.type().domain==e.type().domain&&sq(e.p-a.p)<=12*12)a.guardUntil=max(a.guardUntil,e.guardUntil);
        }
        if(e.k<Vanguard)continue;
        if(e.k==Fortress){
            if(e.moving||e.wave)e.idleSince=ticks;
            e.deployed=ticks-e.idleSince>=2*second;
        }
        if(e.k==Mole){
            if(e.moving&&e.abilityReady<=ticks){
                rescan|=e.abilityUntil<=ticks;
                e.abilityUntil=ticks+second;
            }
            continue;
        }
        if(e.drones<e.droneLimit()&&e.nextDrone<=ticks){
            ++e.drones;e.nextDrone=ticks+cycle(e,e.k==Kraken?5:3);
        }
        if(e.k==Valkyrie&&!e.fetch){
            Entity* wounded=nullptr;
            for(auto& a:all)if(a.side==e.side&&a.up()&&a.id!=e.id&&trainedUnit(a.k)&&
                    a.hp<a.type().hp&&sq(e.p-a.p)<81){
                if(a.type().domain==Land&&!flagship(a.k)&&!a.partner&&!a.wave&&!a.boarding()&&
                   a.hp<=a.type().hp*.20f&&(mode!=MatchMode::Flags||flags[!e.side].carrier!=a.id))wounded=&a;
                a.hp=min(a.type().hp,a.hp+dt*(8+3*e.tier));
                a.repairFlash=e.repairFlash=.24f;
            }
            if(wounded&&e.abilityReady<=ticks&&!e.inbound()&&!e.partner){
                auto* base=hospital(*this,e);
                if(base&&sq(e.p-base->p)>49){
                    wounded->carrier=e.id;wounded->orders.clear();wounded->moving=false;
                    e.fetch=wounded->id;e.abilityReady=ticks+cycle(e,25);rescan=true;
                }
            }
        }
        if(e.k==Sweeper&&!pulses.empty()){
            pulses.erase(std::remove_if(pulses.begin(),pulses.end(),[&](auto& tile){
                if(tile.side==e.side||ceasefire(tile.side,e.side)||sq(tile.p-e.p)>49)return false;
                e.commend();e.repairFlash=.5f;
                if(!e.side||e.sight==2)fx.push_back({e.p,tile.p,2,.2f,.35f,.35f,e.side,false});
                return true;
            }),pulses.end());
        }
        if(e.k==GhostSub&&ticks%5==1)for(auto& a:all)if(a.side!=e.side&&!ceasefire(a.side,e.side)&&a.up()&&
            (a.k==Radar||a.k==Turret||a.k==Flak)&&sq(a.p-e.p)<=14*14){
                rescan|=a.k==Radar&&a.disabledUntil<=ticks;
                a.disabledUntil=max(a.disabledUntil,ticks+7);
            }
        if(e.abilityReady>ticks)continue;
        if(e.k==Eclipse)for(int side=0;side<players&&e.abilityReady<=ticks;++side)if(side!=e.side&&!ceasefire(e.side,side))
            for(auto& pass:team[side].satellites)if(pass.until>ticks&&sq(pass.p-e.p)<=26*26){
                rescan=true;pass.until=ticks;e.abilityReady=ticks+cycle(e,25);e.abilityUntil=ticks+second;
                e.commend();e.absorbed=.42f;
                if(!side||!e.side)fx.push_back({e.p,pass.p,airY(e.k),12.f,.65f,.65f,e.side,false});
                break;
            }
        if(e.k==Vanguard&&!e.escort&&!e.wave){
            jump(*this,e);
            rescan|=e.abilityReady>ticks;
        }
        if(e.k==Phantom&&nearestEnemy(*this,e,15,OnLand|OnWater|InAir)){
            rescan=true;e.abilityUntil=ticks+4*second;e.abilityReady=ticks+cycle(e,16);
        }
    }
    // Changes to observers, cloaks and sensor coverage can invalidate
    // contacts between the scheduled scan and bot decisions this tick.
    if(rescan)scan();
}

void Game::damageFrom(Entity& attacker,Entity& victim,float damage){
    if(victim.hp<=0)return;
    if(victim.formation==Spearhead&&dot(norm(attacker.p-victim.p),V{sinf(victim.face),-cosf(victim.face)})>.5f)damage*=.8f;
    float before=victim.hp;
    hit(victim,damage,attacker.side);
    if(!trainedUnit(attacker.k))return;
    attacker.inflicted+=clamp(before-victim.hp,0.f,before);
    if(attacker.inflicted>=300){attacker.commend();attacker.inflicted-=300;}
    if(victim.hp>0)return;
    if(!attacker.side)++career.defeated;
    attacker.commend();
    if(trainedUnit(victim.k))++armies[attacker.side].defeats[attacker.k];
}
void Game::veteranFinish(){
    for(auto& e:all)if(e.side==winner&&e.hp>0&&trainedUnit(e.k))e.commend(2);
}
}
