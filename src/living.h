#pragma once
#include "world.h"

namespace riven {
struct Game;
struct Entity;

// Cell centers on the two banks. Land traffic rides above the water lanes.
struct Span {
    V a,b;
    int hp=0,until=0;
    V center()const{return (a+b)*.5f;}
    float gap(V p)const{
        return dist(p,{clamp(p.x,a.x,b.x),clamp(p.z,a.z,b.z)});
    }
};
struct FieldState {
    static constexpr int spanLimit=24,spanLength=48,pontoonTicks=90*ticksPerSecond;
    static constexpr int flameLimit=96,burnTicks=8*ticksPerSecond,scarLimit=512;
    static constexpr float linkRange=42,serviceRange=18;
    struct Flame {int cell,until,source;};
    struct Scar {V p;float radius;};
    vector<Span> spans;
    vector<Flame> flames;
    vector<Scar> scars;
    void step(Game& g);
    void blast(Game& g,V p,int source,bool nuclear=false);
    void mark(Game& g,const Scar& scar,int amount)const;
    void supply(Game& g)const;
    void routes(Game& g,bool restoring=false)const;
    int nearbySpan(V p,float radius,bool standing=false)const;
    Span survey(const Navigation& nav,V p)const;
    string order(Game& g,Entity* e,int action);
    int wind(const Game& g)const;
    V drift(const Game& g)const;
private:
    void ignite(Game& g,int cell,int source);
    void spread(Game& g);
};
}
