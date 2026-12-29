#include "game.h"

namespace riven {
// Every human earns the same difficulty bonus against an AI opponent.
// Human losses and bots' own recoveries always use the base payout.
int Game::rewardPercent(int side,int enemy)const{
    if(!combatRewards||practice||side<0||side>=players||bots[side]||
       enemy<0||enemy>=players||!bots[enemy])return 100;
    return difficulty==Difficulty::Hard?125:difficulty==Difficulty::Medium?110:100;
}
int Game::scrapValue(const Entity& worker,const Wreck& wreck)const{
    int divisor=worker.k==Salvager?2:4;
    return int(spec[wreck.k].cost)*rewardPercent(worker.side,wreck.side)/(100*divisor);
}
Bounty Game::bountyFor(int side,const Entity& victim)const{
    if(!combatRewards||practice||side<0||side>=players||side==victim.side||
       !trainedUnit(victim.k)||victim.progress<1)return {};
    // Work in integer percentages, rounding only the final payout down.
    // At the highest rank and tier the bounty doubles before difficulty.
    int cost=int(victim.type().cost),rank=veteran(victim),upgrades=victim.tier-1;
    int percent=rewardPercent(side,victim.side);
    int metal=cost*(100+10*rank+20*upgrades)*percent/100000;
    int xp=0;
    if(!side&&!bots[0]&&!privateDuel){
        int base=(cost+49)/50+3*rank+5*upgrades+(flagship(victim.k)?10:0);
        xp=min(1000-armies[0].combat.xp,base*percent/100);
    }
    return {metal,xp};
}
// Called only on the transition from alive to destroyed. Recovery, capture
// and canceled construction never pass through the combat death path.
void Game::awardKill(int side,const Entity& victim,const Entity* transportLoss){
    auto earned=bountyFor(side,victim);
    if(!earned.metal)return;
    team[side].metal+=earned.metal;
    auto& r=armies[side].combat;
    r.kills=min(100000000,r.kills+1);
    r.destroyedValue=min(100000000,r.destroyedValue+int(victim.type().cost));
    r.bounty=min(100000000,r.bounty+earned.metal);
    r.xp+=earned.xp;
    if(flagship(victim.k))r.flagships=min(r.kills,r.flagships+1);
    if(veteran(victim))r.veterans=min(r.kills,r.veterans+1);
    if(victim.tier>1)r.upgraded=min(r.kills,r.upgraded+1);
    // Roll lost cargo into the visible hull's payout. Never show a hidden
    // victim's position or a passenger's last location before boarding.
    const auto& loss=transportLoss?*transportLoss:victim;
    if(side||loss.sight!=2||loss.carrier)return;
    for(auto& note:combatNotices)if(note.until>time+.65f&&sq(note.p-loss.p)<36){
        note.earned.metal+=earned.metal;note.earned.xp+=earned.xp;
        note.until=time+1.5f;return;
    }
    combatNotices.push_back({loss.p,earned,time+1.5f});
}
}
