#pragma once
#include "world.h"

namespace riven {
struct Game;
struct Entity;

// A wreck keeps the destroyed unit's ID. Derelicts have negative IDs so
// queued orders never accidentally switch to another object at the same spot.
struct Wreck {
    int id;
    Kind k;
    V p;
    int until,side,known;
};
struct Derelict {
    int id;
    Kind k;
    V p;
    float yaw,scale,damage;
    bool claimed=false;
};

struct Recovery {
    static constexpr int lifetime=90*ticksPerSecond,restoreTicks=6*ticksPerSecond;
    static constexpr int hijackTicks=4*ticksPerSecond,scrapTicks=2*ticksPerSecond;
    static constexpr float autoReach=10.f;
    vector<Wreck> wrecks;
    vector<Derelict> ruins;
    string message;
    int eventTick=-1;
    void reset(const Game& g);
    bool visible(const Game& g,const Wreck& w,int side=0)const;
    bool order(Game& g,Entity& worker,V p,bool append=false,int focus=0);
    bool work(Game& g,Entity& worker);
    void step(Game& g);

    // The terrain regenerates the list of derelicts on reset. Only the
    // claimed bits change. Do not replay transient notices on resume.
    template<class Self,class IO,class G>
    static bool record(Self& data,IO& io,const G& g){
        if(io.count(data.ruins,80)!=data.ruins.size())return false;
        for(auto& ruin:data.ruins)io(ruin.claimed);
        bool valid=true;
        vector<int> ids;
        io.list(data.wrecks,32768,[&](auto& w){
            io(w.id,w.k,w.p,w.until,w.side,w.known);
            if(w.side<0||w.side>=g.players||w.id<1||w.id>g.serial||!trainedUnit(w.k)||
               w.until<=g.ticks||w.until>g.ticks+lifetime||w.known<1||w.known>=(1<<g.players)||
               !(w.known&(1<<w.side))||w.p.x<0||w.p.z<0||w.p.x>=g.nav.W||w.p.z>=g.nav.H)
                valid=false;
            ids.push_back(w.id);
        });
        std::sort(ids.begin(),ids.end());
        if(!valid||std::adjacent_find(ids.begin(),ids.end())!=ids.end())return false;
        for(auto& e:g.all){
            if(std::binary_search(ids.begin(),ids.end(),e.id))return false;
            // Work may still reference an expired target, but it cannot
            // also be a construction task, transport reservation or patrol.
            for(auto& o:e.orders)if(o.recover){
                if((e.k!=Engineer&&e.k!=Salvager)||o.recover< -int(data.ruins.size())||
                   (o.focus&&(o.focus!=o.recover||e.k!=Engineer))||
                   o.planned!=MeshCount||o.pulse>=0||o.construction||o.patrol||o.beacon>=0||
                   o.landing||o.pickup||o.repair)return false;
            }else if(o.workTicks)return false;
        }
        return true;
    }
    template<class IO,class G>bool archive(IO& io,const G& g){return record(*this,io,g);}
    template<class IO,class G>bool archive(IO& io,const G& g)const{return record(*this,io,g);}
private:
    void notice(const Game& g,const Entity& worker,const string& text);
    void scrap(Game& g,Entity& worker,vector<Wreck>::iterator at);
};
}
