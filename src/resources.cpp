#include "game.h"

namespace riven {
// Integer credits keep income deterministic across pause, speed and reload.
// A full stockpile cannot accrue a hidden balance above the cap.
static void accrue(int& stock,int& ticks,int amount,int interval){
    ticks+=amount;
    stock=min(resourceCap,stock+ticks/interval);
    ticks=stock==resourceCap?0:ticks%interval;
}

void updateResources(Game& g){
    if(!g.career.enabled)return;
    std::array<int,maxSides> sources{};
    std::array<bool,maxSides> training{};
    for(const auto& e:g.all)if(e.up()&&!e.reboot&&e.disabledUntil<=g.ticks){
        // Mines yield one crystal a minute. HQs supply half a mine, so
        // losing all the deposits never locks a player out of upgrades.
        if(e.k==Mine)sources[e.side]+=2;
        if(e.k==HQ)++sources[e.side];
        if(g.producing(e))training[e.side]=true;
    }
    for(int i=0;i<g.players;++i){
        auto& s=g.team[i];
        accrue(s.crystals,s.crystalTicks,sources[i],120*ticksPerSecond);
        accrue(s.biomass,s.biomassTicks,s.held,60*ticksPerSecond);

        // One charge for the whole side, regardless of factory count.
        // Pause the timer while all queues are idle, stalled or rebooting.
        s.boosting=false;
        if(!training[i])continue;
        if(!s.boostTicks&&s.biomass>=biomassCost){
            s.biomass-=biomassCost;
            s.boostTicks=boostDuration;
        }
        if(s.boostTicks){
            s.boosting=true;
            --s.boostTicks;
        }
    }
}
}
