#pragma once
#include "rules.h"
#include <iosfwd>

namespace riven {
struct Game;
inline constexpr int planetCount=3;
inline constexpr const char* planetNames[]={"Meridian","Solace","Rime"};
inline constexpr const char* planetRules[]={"Standard pace","Rich starts, faster industry","Lean starts, crowded frontiers"};
struct OutpostSite {
    Kind kind;
    V p;
    int tier,health; // Percent remaining on the last successful defense.
};
struct ExpeditionUnit {
    Kind kind;
    int merit,callSign=0;
};
enum Rival {StandardRival,Vale,Ibis,Orin};
inline int rivalAt(int first,int side){
    return first>=Vale&&first<=Orin&&side>0?1+(first+side-2)%3:StandardRival;
}
inline const char* rivalName(int rival){
    return rival==Vale?"Vale":rival==Ibis?"Ibis":rival==Orin?"Orin":"Standard";
}
inline const char* rivalStyle(int rival){
    return rival==Vale?"Fast hover patrols":rival==Ibis?"Naval expansion":rival==Orin?"Fortified bases":"Balanced forces";
}
// A province is always the same authored battlefield. Rows run south to
// north, with Riven Sound in the southwest and Starfall in the northeast.
struct Dominion {
    static constexpr int stronghold=int(MapId::Starfall);
    static constexpr int target=15;
    static constexpr int relicSites[]={int(MapId::Badlands),int(MapId::Glass),int(MapId::Compass)};
    static_assert(mapCount==25);
    // -1 independent, 0 player, 1..3 rival. Riven Sound is a safe home.
    std::array<int,mapCount> owner{};
    int turns=0,threat=-1,invader=0,claimed=-1,lost=-1;
    int planet=0,credits=0;
    bool shipment=false;
    std::array<vector<OutpostSite>,mapCount> bases;
    vector<ExpeditionUnit> veterans;
    Dominion(int world=0);
    int seed(int id)const{return planet?planet*170003+id*7129:0;}
    const char* name()const{return planetNames[planet];}
    bool intercept()const{return turns%5==2;}
    bool aid()const{return turns%5==4;}
    static constexpr int aidPrice=6,trucePrice=12,maxSites=4,maxCrew=2;
    bool buyShipment();
    bool makeTruce();
    static int neighbor(int id,int dx,int dy);
    static bool linked(int a,int b);
    static const char* discovery(int id);
    int owned()const;
    int relics()const;
    int bonus()const;
    int rival(int id)const;
    int next()const;
    bool playable(int id)const;
    bool complete()const{return owner[stronghold]==0;}
    MatchMode mode(int id)const;
    MatchRules rules(int id)const;
    int sides(int id)const;
    void apply(Game& game,int id)const;
    void finish(int id,bool won,const Game* game=nullptr);
    void write(std::ostream& out)const;
    bool read(std::istream& in);
private:
    bool connected(int except=-1)const;
    bool borders(int id,int side)const;
    void expand();
    void threaten(int protectedSite);
    void muster(const Game& game,int id);
    void reinforce(Game& game,int id)const;
};
}
