#pragma once
#include "game.h"

namespace riven::coast {
// Tides change the time it takes to cross, never the cached passability
// graph. A ferry that launched on the ebb still works after the turn.
constexpr int phase=60*ticksPerSecond,ferryCost=420;
inline bool low(int now){return now%(2*phase)<phase;}
inline int turn(int now){return now+phase-now%phase;}
inline float shoalSpeed(const Entity& e,int now){
    if(low(now))return e.k==Raider||e.k==Engineer||e.k==LandingShip?1.25f:1.f;
    // Restore normal ship speed in the deeper channel.
    return e.type().domain==Sea?1.f/rule(Surface::Shoal).speed:1.f;
}
inline bool ambush(const Game& g,const Entity& unit){
    return g.convoy.enabled&&unit.k==Raider&&!unit.moving&&unit.cd<=0&&
        (g.nav.tiles[g.nav.cell(unit.p)]==Surface::Reeds||g.shelter(unit.p,Fir));
}
inline bool battery(const Game& g,const Entity& unit){
    return g.convoy.enabled&&unit.k==Arty&&!unit.experimental&&
        g.nav.tiles[g.nav.cell(unit.p)]==Surface::Ridge;
}
// Keep both the engineer and the broad landing ramp on the bank selected
// by the player. A nearby shoal is enough even on a one-cell-wide beach.
inline bool launchSite(const Navigation& nav,V bank,V& site){
    float best=36.01f;
    for(int z=max(2,int(bank.z)-6);z<=min(nav.H-3,int(bank.z)+6);++z)
        for(int x=max(2,int(bank.x)-6);x<=min(nav.W-3,int(bank.x)+6);++x){
            int i=z*nav.W+x;
            if(nav.tiles[i]!=Surface::Shoal)continue;
            float d=sq(nav.pos(i)-bank);
            if(d<16||d>=best)continue;
            site=nav.pos(i);best=d;
        }
    return best<=36;
}
inline string launch(Game& g,Entity* engineer,int& carrier){
    if(!g.convoy.enabled||g.winner>=0||!engineer||engineer->side||engineer->k!=Engineer||
        !g.idle(*engineer)||engineer->partner||engineer->disabledUntil>g.ticks)
        return "Select one idle, unpaired engineer near a shoal.";
    if(!low(g.ticks))return "Wait for low tide to launch a carrier.";
    if(engineer->tideReady>g.ticks)return "This engineer already launched a carrier this tide.";
    V site;
    if(!launchSite(g.nav,engineer->p,site))return "Move the engineer to the edge of a shoal.";
    for(auto& e:g.all)if(e.active()&&!e.mobile()&&(!e.side||e.sight==2)&&
        dist(e.p,site)<e.type().size+spec[LandingShip].size)
        return "A structure blocks the ramp. Try another part of the shoal.";
    auto& side=g.team[0];
    if(side.metal<ferryCost)return "A field launch costs 420 metal.";
    if(side.freePower()<drain(LandingShip))return "Free 3 power to launch a carrier.";
    side.metal-=ferryCost;
    engineer->tideReady=turn(g.ticks)+phase;
    auto& ship=g.add(0,LandingShip,site);
    carrier=ship.id;
    ++g.armies[0].trained[LandingShip];
    ++g.career.trained;++g.career.naval;++g.career.made[LandingShip];
    g.clearGround(ship);g.economy();g.scan();
    return {};
}
}
