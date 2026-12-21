#pragma once
#include "world.h"

namespace riven {
struct Game;

// A public amphibious column follows a fixed approach. Arrival and all
// effects use simulation ticks so a speed change or a save cannot extend them.
struct Convoy {
    static constexpr int first=8*60*ticksPerSecond,cycle=6*60*ticksPerSecond;
    static constexpr int coverNeeded=12,raidLimit=12;
    static constexpr int repairTime=75*ticksPerSecond,stormTime=90*ticksPerSecond;
    static constexpr float radius=24,fieldRadius=66,stormRadius=72;
    bool enabled=false;
    int side=-1,beach=-1,arrival=0;
    int cover=0,damage=0,repairUntil=0,stormUntil=0;
    int escorted=0,raided=0;
    bool active()const{return arrival>0;}
    bool storm(int tick)const{return tick<stormUntil;}
    bool blackout(int tick,V point,V island)const{
        return storm(tick)&&sq(point-island)<=stormRadius*stormRadius;
    }
    int travel(const Game& g)const;
    int next(int now)const{return now<first?first:now+cycle-(now-first)%cycle;}
    V position(const Game& g)const;
    void start();
    void step(Game& g);
    bool valid(const Game& g)const;
};

template<class IO,class G>
bool recordConvoy(IO& io,G& g){
    auto& c=g.convoy;
    io(c.enabled,c.side,c.beach,c.arrival,c.cover,c.damage,c.repairUntil,c.stormUntil,c.escorted,c.raided);
    return c.valid(g);
}
}
