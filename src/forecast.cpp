#include "game.h"

namespace riven {
namespace {
struct Group {
    float endurance=0,output=0,opposition=0;
    int count=0;
    int chance(float targetLife)const{
        if(!count||output<=0)return 0;
        // Compare time to lose the group with time to defeat this one target.
        // A symmetric contest is 50%. This is an estimate at contact, not a roll.
        float ours=endurance*output;
        float theirs=targetLife*opposition/count;
        return clamp(int(roundf(100*ours/(ours+theirs))),1,99);
    }
};
float output(const Game& game,const Entity& source,const Entity& target){
    if(source.returning||!source.type().damage)return 0;
    float delay=game.reloadDelay(source);
    // A bomber leaves to rearm after one pass.
    if(source.k==Bomber)delay=max(delay,8.f);
    return strikeDamage(source,target)*salvoScale(source.k,game.targetClass(target),false)/delay;
}
}

string Game::counters(const Entity& target)const{
    if(!target.active()||target.reboot||(target.side&&seen(target,0)!=2))return {};
    // A hover unit can have crossed the coast since it spawned. Aircraft
    // keep their air class, but the local surface determines available cover.
    auto role=targetClass(target);
    switch(target.k){
    case Vanguard:return "Gunships stay above the slam. Keep artillery spread out.";
    case Mole:return "Minesweepers reveal tunnels. Cover the approach with tanks.";
    case Salvager:return "Raiders can chase a crawler away from exposed wrecks.";
    case Fortress:return "Artillery can outrange its guns. Attack while it moves.";
    case Kraken:return "Patrol boats spot the Kraken and strip away its escort subs.";
    case GhostSub:return "Sweepers and gunships reveal the jammer even when sonar is down.";
    case LandingShip:return "Gunships hunt loaded carriers before their ramp opens.";
    case Sweeper:return "Gunships can chase an unarmed sweeper across the coast.";
    case Phantom:return "Interceptors and minesweepers expose cloaked fighters.";
    case Valkyrie:return "Intercept the rescue flight before it reaches a depot.";
    case Swarm:return "Repeated flak hits thin the drone screen and lower its damage.";
    case Eclipse:return "Interceptors can chase Eclipse above the flak line.";
    default:break;
    }
    if(role==Submerged)return "Patrol gunboat reveals subs and deals 70% bonus damage.";
    if(role==InAir){
        bool offshore=nav.depth[nav.cell(target.p)]<0;
        if(flagship(target.k))return offshore?
            "AA cruisers in a group take 40% damage from Tempest.":
            "Flak trucks can team up. Tempest deals 40% damage on land.";
        if(target.k==Jet)return offshore?
            "AA cruiser outranges jets and is immune to their attacks.":
            "Flak truck outranges jets and is immune to their attacks.";
        return "Interceptor can catch it. This aircraft can't hit other planes.";
    }
    bool sea=role==OnWater;
    if(flagship(target.k))return sea?
        "Stealth submarine can hit it. Leviathan can't target subs.":
        "Strike gunships can team up. Its flak deals 40% damage.";
    if(!target.mobile()){
        if(sea)return "Dreadnought deals 55% extra damage to floating buildings.";
        if(target.k==Mine)return "Hover-raider deals 70% extra damage to extractors.";
        if(target.k==Power)return "Heavy bomber gets 55% bonus damage and avoids reactor blasts.";
        return "Siege artillery deals 55% extra damage to buildings.";
    }
    switch(target.k){
    case Tank:return "Strike gunship deals 70% extra damage to tanks.";
    case Arty:return "Strike gunship and Hover-raider both deal 70% extra damage.";
    case Truck:return "Main battle tank can hit it. Flak trucks only target aircraft.";
    case Cruiser:case Ship:return "Stealth submarine deals 70% extra damage to this ship.";
    case Raider:return sea?"Patrol gunboat outranges this scout and has more HP.":
                           "Main battle tank outranges this scout and has more HP.";
    case Engineer:return "Strike gunship can follow engineers across land and sea.";
    case ShieldPack:return sea?"Patrol gunboat keeps its shield recharge on cooldown.":
                               "Main battle tank keeps its shield recharge on cooldown.";
    default:return "Strike gunship can hit it from the air without return fire.";
    }
}

BattleEstimate Game::estimate(const vector<int>& selected,const Entity& enemy)const{
    BattleEstimate odds;
    if(selected.empty()||!enemy.side||!enemy.active()||enemy.reboot||seen(enemy,0)!=2)return odds;
    vector<const Entity*> guards,fields;
    for(auto& e:all){
        if(!e.up()||e.reboot||(e.side&&seen(e,0)!=2))continue;
        if(e.shield>0)fields.push_back(&e);
        if(e.side==enemy.side&&e.id!=enemy.id&&e.type().damage&&!e.returning&&
            sq(e.p-enemy.p)<=14*14)guards.push_back(&e);
    }
    odds.nearby=int(guards.size());
    vector<int> counted;
    auto life=[&](const Entity& e,bool commit){
        float hp=e.hp/e.protection();
        const Entity* best=nullptr;
        for(auto* f:fields)if(f->side==e.side&&(!best||f->shield>best->shield)&&
                dist(f->p,e.p)<=f->shieldReach())best=f;
        if(best&&std::find(counted.begin(),counted.end(),best->id)==counted.end()){
            hp+=best->shield;
            if(commit)counted.push_back(best->id);
        }
        if(e.mobile()&&!e.plane()&&e.type().domain!=Sea)hp/=nav.terrain(e.p).damage;
        return hp;
    };
    float targetLife=life(enemy,false);
    auto reinforce=[&](Group& group,const Entity& e,bool commit){
        if(!e.mobile()||e.returning||!canHit(e,enemy))return;
        // Avoid suggesting a ship against a distant inland target or the
        // reverse. The forecast assumes the group can assemble at contact.
        float shore=nav.depth[nav.cell(enemy.p)];
        if((e.type().domain==Sea&&shore>e.type().range)||
           (e.type().domain==Land&&-shore>e.type().range))return;
        ++group.count;
        group.endurance+=e.id<0?e.hp:life(e,commit);
        group.output+=output(*this,e,enemy);
        if(canHit(enemy,e))group.opposition+=output(*this,enemy,e);
        for(auto* guard:guards)if(canHit(*guard,e))group.opposition+=output(*this,*guard,e);
    };
    auto chosen=[&](int id){return std::find(selected.begin(),selected.end(),id)!=selected.end();};
    Group group;
    bool any=false;
    for(auto& e:all)if(!e.side&&e.mobile()&&e.up()&&chosen(e.id)){
        any=true;reinforce(group,e,true);
    }
    if(!any)return odds;
    odds.able=group.count;
    odds.chance=odds.improved=group.chance(targetLife);
    if(odds.chance==99)return odds;
    float nearest=1e9f;
    for(auto& e:all){
        if(e.side||!trainedUnit(e.k)||!e.type().damage||chosen(e.id)||!idle(e))continue;
        float d=sq(e.p-enemy.p);
        if(d>45*45)continue;
        if(e.type().domain==Land&&!nav.sameLand(e.p,enemy.p)&&d>e.type().range*e.type().range)continue;
        Group plus=group;
        reinforce(plus,e,false);
        int score=plus.chance(targetLife);
        if(score>odds.improved||(score==odds.improved&&score>odds.chance&&d<nearest)){
            odds.extra=e.k;odds.addId=e.id;odds.improved=score;nearest=d;
        }
    }
    if(odds.addId)return odds;
    // If nothing nearby is free, compare a single new, full-health unit.
    // Model a neutral start outside any shield and never enqueue it here.
    for(Kind k:{Raider,Tank,Truck,Boat,Cruiser,Jet,Gunship,Arty,Sub,Ship,Bomber}){
        if(heavy(k)&&!team[0].core)continue;
        Entity sample{-1,0,k,enemy.p,0,spec[k].hp};
        Group plus=group;
        reinforce(plus,sample,false);
        int score=plus.chance(targetLife);
        if(score>odds.improved||(odds.extra!=MeshCount&&score==odds.improved&&spec[k].cost<spec[odds.extra].cost)){
            odds.extra=k;odds.improved=score;
        }
    }
    return odds;
}
}
