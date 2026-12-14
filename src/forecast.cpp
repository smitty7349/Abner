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
float output(const Entity& source,const Entity& target){
    if(source.returning||!source.type().damage)return 0;
    float delay=source.type().delay;
    // A bomber leaves to rearm after one pass.
    if(source.k==Bomber)delay=max(delay,8.f);
    return strikeDamage(source,target)/delay;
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
        float hp=e.hp/(e.stance==Stance::Defense?.9f:1.f);
        const Entity* best=nullptr;
        for(auto* f:fields)if(f->side==e.side&&(!best||f->shield>best->shield)&&
                dist(f->p,e.p)<=shieldRadius(f->k))best=f;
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
        group.output+=output(e,enemy);
        if(canHit(enemy,e))group.opposition+=output(enemy,e);
        for(auto* guard:guards)if(canHit(*guard,e))group.opposition+=output(*guard,e);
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
        if(e.type().domain==Land&&nav.island(e.p)!=nav.island(enemy.p)&&d>e.type().range*e.type().range)continue;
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
