#pragma once
#include "game.h"

namespace riven {
struct Brief {
    const char *title,*why,*action,*takeaway;
};
struct Drill {
    int player=0,enemy=0,ally=0,extra=0;
    V target{};
    int phase=0,stamp=0;
    float value=0;
};
const Brief& unitBrief(Kind kind);
void startDrill(Game& g,Kind kind,Drill& d);
int stepDrill(Game& g,Kind kind,Drill& d);
const Brief& supportBrief(int id);
void startSupport(Game& g,int id,Drill& d);
int stepSupport(Game& g,int id,Drill& d);
struct Course {const char* name;int start;};
inline constexpr Course courses[]={
    {"Establish your base",0},{"Build an army",1},{"Ground warfare",3},
    {"Naval warfare",11},{"Air superiority",19},{"Base defense",26},
    {"Army management",30},{"Advanced warfare",32},{"Strategic expansion",41},
    {"Graduation battle",43}
};
// IDs are stable save slots. Keep graduation at ID 29 when inserting new drills.
inline constexpr int syllabus[]={
    0,24,25,
    1,2,3,4,5,30,31,32,
    6,7,8,9,34,35,36,37,
    10,11,12,13,38,39,40,
    17,18,19,20,26,27,
    14,15,16,33,41,21,22,42,43,
    23,28,29
};
inline constexpr Kind academyUnits[]={
    Engineer,Raider,Tank,Truck,Arty,ShieldPack,Boat,Cruiser,Sub,Ship,Jet,Ferry,Gunship,Bomber,
    Behemoth,Leviathan,Tempest,Vanguard,Mole,Salvager,Fortress,Kraken,GhostSub,LandingShip,
    Sweeper,Phantom,Valkyrie,Swarm,Eclipse
};
struct Academy {
    static constexpr int count=int(std::size(syllabus)),chapters=int(std::size(courses));
    enum Phase {Closed,Directory,Briefing,Live,Won,Lost} phase=Closed;
    int cursor=0,xp=0;
    Drill drill{};
    bool active()const{return phase!=Closed;}
    bool modal()const{return active()&&phase!=Live;}
    int id()const{return syllabus[cursor];}
    int chapter()const{
        int n=0;while(n+1<chapters&&cursor>=courses[n+1].start)++n;
        return n;
    }
    static constexpr int limit(int chapter){return chapter+1==chapters?count:courses[chapter+1].start;}
    Kind unit()const{
        if(id()<=16)return academyUnits[id()];
        if(id()>=30&&id()<42)return academyUnits[17+id()-30];
        return MeshCount;
    }
    bool unitDrill()const{return id()>0&&unit()!=MeshCount;}
    const Brief& brief()const;
    string instruction(Game& g)const;
    void setup(Game& g);
    int result(Game& g,const vector<int>& group);
};
}
