#pragma once
#include "game.h"

namespace riven {
// Keep preview directions separate. Hovering over a destination must never
// alter the simulation's shared flow selection or its checkpoint.
struct RouteChart {
    MapId map=MapId::Count;
    int seed=0;
    bool colossal=false;
    uint64_t crossings=0;
    std::array<Navigation::RouteGraph,Reef+1> routes;
    vector<V> trace(const Navigation& nav,Domain domain,V from,V goal);
};
struct Approach {
    const Entity* unit;
    Access route;
    V from,goal;
    bool aboard=false;
};
struct LiftPlan {
    vector<Entity*> passengers,ramps,lines;
    int seats=0,queued=0;
    float eta=-1;
    string obstacle;
    int shortfall()const{return max(0,int(passengers.size())-seats-queued*cargoCapacity);}
    int flights()const{return (max(0,shortfall()-int(ramps.size())*transportSeats(LandingShip))+cargoCapacity-1)/cargoCapacity;}
};
bool crossing(Game& game,const Entity& unit,V& destination);
LiftPlan planLift(Game& game);
string requestLift(Game& game);
V fitSlot(const Game& game,const Entity& unit,V center,V slot,V direction,int rank,float radius);
}
