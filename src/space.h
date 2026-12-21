#pragma once
#include "world.h"

namespace riven {
struct Game;

// Keys 1 through 8 map to the consecutive station action IDs.
enum SpaceButton {
    SpaceOpen=2200,SpaceClose,SpaceFocus,SpaceStation,SpaceCollector,
    SpaceMetal,SpaceEngineer,SpaceRecon,SpaceRepair,SpaceScience,SpaceAurora,SpaceEclipse,SpacePost=2220,SpacePod=2240
};
enum SpaceWork {DockFree,BuildStation,BuildCollector,HaulMetal,CrewShuttle,HaulScience};
struct SpacePort {
    int collectors=0,charge=0,harvest=0;
    int work=DockFree,remaining=0,post=-1;
    int trips=0,last=0,eventTick=0;
    int shieldPost=-1,shieldUntil=0,shieldReady=0;
    static constexpr float radius=18;
    static constexpr int cycle=30*ticksPerSecond,capacity=9;
    static constexpr int duration[]={0,24,12,10,10,10};
    static constexpr int stationCost=420,collectorCost=210;
    bool ready()const{return collectors!=0;}
    float progress()const;
    int nextCharge()const{
        return ready()&&charge<capacity?(cycle-harvest+collectors-1)/collectors:0;
    }
    string outcome()const;
};

// Neutral drops use neither a station nor the scored waypoint network.
struct SupplyPod {
    V p;
    Kind cargo=MeshCount; // Metal instead of a unit.
    bool claimed=false,contested=false;
};
struct SupplyDrops {
    static constexpr int first=45*ticksPerSecond,interval=240*ticksPerSecond,metal=150;
    static constexpr float radius=4;
    bool enabled=false;
    vector<SupplyPod> pods;
    int next(int ticks)const{return ticks<first?first-ticks:interval-(ticks-first)%interval;}
    void step(Game& g);
    void scout(Game& g,int side)const;
    // Local feedback is transient. Loading a battle must never replay the award.
    int eventTick=0;
    string message;
};

struct SpaceLayer {
    SupplyDrops drops;
    std::array<SpacePort,maxSides> ports{};
    // Surface decals are restricted to explosions already shown to this
    // player. Maximum count keeps the cost independent of match length.
    struct Scar {V p{};float radius=0;int born=0;};
    std::array<Scar,40> scars{};
    int nextScar=0;
    string blocked(const Game& g,int side,int action,int post)const;
    string order(Game& g,int side,int action,int post);
    bool protectedAt(const Game& g,int side,V point)const;
    void step(Game& game);
    template<class Self,class IO>
    static bool record(Self& data,IO& io,int players,int posts){
        if(players<1||players>int(data.ports.size()))return false;
        for(int i=0;i<players;++i){
            auto& p=data.ports[i];
            io(p.collectors,p.charge,p.harvest,p.work,p.remaining,p.post,p.trips,p.last,p.eventTick);
            io(p.shieldPost,p.shieldUntil,p.shieldReady);
            if(p.shieldPost< -1||p.shieldPost>=posts||p.shieldUntil<0||p.shieldReady<p.shieldUntil||
               (p.shieldPost>=0)!=(p.shieldUntil>0)||(!p.ready()&&p.shieldReady))return false;
            if(p.collectors<0||p.collectors>3||p.charge<0||p.charge>SpacePort::capacity||
               p.harvest<0||p.harvest>=SpacePort::cycle||p.work<DockFree||p.work>HaulScience||
               p.remaining<0||p.remaining>SpacePort::duration[p.work]*ticksPerSecond||(p.remaining>0)!=(p.work!=DockFree)||
               p.trips<0||p.last<0||p.last>6||p.eventTick<0)return false;
            if(p.work>=HaulMetal?(p.post<0||p.post>=posts):p.post!=-1)return false;
            if((p.work==BuildStation&&p.ready())||(p.work==BuildCollector&&p.collectors>=3)||
               (!p.ready()&&(p.work>BuildStation||p.harvest||p.charge)))return false;
        }
        io(data.nextScar);
        for(auto& s:data.scars){
            io(s.p,s.radius,s.born);
            if(!(s.radius>=0&&s.radius<=16)||s.born<0)return false;
        }
        return data.nextScar>=0&&data.nextScar<int(data.scars.size());
    }
    template<class IO>bool archive(IO& io,int players,int posts){return record(*this,io,players,posts);}
    template<class IO>bool archive(IO& io,int players,int posts)const{return record(*this,io,players,posts);}
};
struct SpacePanel {
    bool open=false;
    int post=0;
    string feedback;
    int until=0;
};
}
