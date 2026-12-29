#include "game.h"

namespace riven {
int Entity::upgradeCost()const{
    if(!upgradeable()||tier>=3)return 0;
    // 40% / 80% of the original unit price, rounded up to five metal.
    if(trainedUnit(k))return 5*((2*tier*int(spec[k].cost)+24)/25);
    // Stronger output is more expensive per point than expanding the base.
    int price=k==HQ?320:k==Core?400:k==Mine?140:k==Power?120:
              producer(k)?200:k==ShieldHub?180:100;
    return price*tier;
}
string Game::upgradeBlock(const Entity& e)const{
    if(!e.upgradeable())return "Select a unit or building";
    if(!e.up()||e.reboot)return trainedUnit(e.k)?"Deploy the unit first":"Building unavailable";
    if(e.tier>=3)return "Maximum tier";
    auto& t=team[e.side];
    if(e.k!=HQ&&t.hqTier<=e.tier)return "Requires HQ tier "+std::to_string(e.tier+1);
    if(e.tier==2&&!t.core)return "Requires a Tech Core";
    return "";
}
static void applyUpgrade(Entity& e,Side& side,int crystals){
    e.upgradePending=side.metal<e.upgradeCost()||side.crystals<crystals;
    if(e.upgradePending)return;
    side.metal-=e.upgradeCost();
    side.crystals-=crystals;
    ++e.tier;
    if(e.hp<e.type().hp)e.repairFlash=.6f;
    e.hp=e.type().hp;
    ++side.completedUpgrades;
}
string Game::upgrade(Entity& e,bool fromProfile){
    if(auto reason=upgradeBlock(e);!reason.empty())return reason;
    applyUpgrade(e,team[e.side],career.enabled?crystalCost(e):0);
    // Keep work already paid for and current shield charge.
    if(!e.upgradePending){
        if(!fromProfile)recordTier(e);
        economy();
    }
    return "";
}
UpgradeBatch Game::upgradeGroup(const Entity& selected,bool commit){
    UpgradeBatch batch;
    if(!selected.upgradeable()||!selected.up())return batch;
    bool changed=false;
    auto include=[&](Entity& e){
        if(e.side!=selected.side||e.k!=selected.k||!e.up())return;
        ++batch.sites;
        if(e.upgradePending){++batch.pending;return;}
        if(!upgradeBlock(e).empty())return;
        ++batch.count;
        batch.cost+=e.upgradeCost();
        int crystals=career.enabled?crystalCost(e):0;
        batch.crystals+=crystals;
        if(!commit)return;
        applyUpgrade(e,team[e.side],crystals);
        if(e.upgradePending)++batch.pending;
        else{recordTier(e);changed=true;}
    };
    // The clicked unit or building gets first use of available resources.
    // Refresh shared bonuses only once after the group has had its turn.
    if(auto* first=get(selected.id))include(*first);
    for(auto& e:all)if(e.id!=selected.id)include(e);
    if(changed)economy();
    return batch;
}
int Game::cancelUpgrades(const Entity& selected){
    int count=0;
    for(auto& e:all)if(e.side==selected.side&&e.k==selected.k&&e.upgradePending){
        e.upgradePending=false;++count;
    }
    return count;
}
float Game::trainingRate(const Entity& e)const{
    int path=e.k==Field?Aerospace:e.k==Yard?Maritime:e.k==HQ?Logistics:-1;
    float boost=path<0?1.f:1+.10f*career.tech(e.side,path);
    if(career.enabled&&team[e.side].boosting)boost*=biomassRate;
    float facility=e.k==Leviathan?1.f:1+.5f*(e.level()-1);
    return rate()*boost*facility*(1+.1f*max(0,team[e.side].coreTier-1));
}
float Game::queueSeconds(const Entity& e,int count)const{
    if(count<=0||e.queue.empty())return 0;
    float work=-max(0.f,e.built);
    for(const auto& k:e.queue){
        work+=k.seconds();
        if(!--count)break;
    }
    float seconds=max(0.f,work)/trainingRate(e);
    if(!career.enabled)return seconds;
    // Forecast against stored fuel only. New harvests and future captures
    // will update the estimate when they happen.
    const auto& side=team[e.side];
    if(side.boosting)seconds*=biomassRate;
    float available=(side.boostTicks+side.biomass/biomassCost*boostDuration)*dt;
    return seconds-(biomassRate-1)*min(available,seconds/biomassRate);
}
}
