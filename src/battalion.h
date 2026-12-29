#pragma once
#include "world.h"

namespace riven {
// The order is also the on-disk order in ABNER_BATTALION 1.
inline constexpr Kind battalionMenu[]={
    Tank,Truck,Engineer,Raider,Arty,ShieldPack,Vanguard,Mole,
    Salvager,Fortress,Boat,Cruiser,Sub,Ship,Kraken,GhostSub,
    Sweeper,Jet,Gunship,Bomber,Phantom,Valkyrie,Swarm,Eclipse
};
inline bool battalionKind(Kind k){
    return std::find(std::begin(battalionMenu),std::end(battalionMenu),k)!=std::end(battalionMenu);
}
enum class Engagement {Defensive,Aggressive,Hold,Pursue,Retreat};
inline constexpr const char* engagementNames[]={"Defensive","Aggressive","Hold","Pursue","Retreat"};
inline constexpr const char* patrolNames[]={"No patrol","North","East","South","West"};
inline constexpr const char* refillNames[]={"Low","Normal","High"};
struct BattalionPlan {
    string name;
    std::array<int,MeshCount> goal{};
    Engagement rule=Engagement::Defensive;
    int patrol=0,withdraw=30,reserve=1000,priority=1;
    int total()const{
        int n=0;
        for(auto k:battalionMenu)n+=goal[k];
        return n;
    }
    bool active()const{return !name.empty();}
    static bool printable(int c){
        return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='-';
    }
    bool valid()const{
        if(name.empty()||name.size()>20||name.find_first_not_of(' ')==string::npos||
           !std::all_of(name.begin(),name.end(),printable))return false;
        for(int k=0;k<MeshCount;++k)if(goal[k]&&(!battalionKind(Kind(k))||goal[k]<0||goal[k]>99))return false;
        return total()>0&&rule>=Engagement::Defensive&&rule<=Engagement::Retreat&&
            patrol>=0&&patrol<=4&&withdraw>=0&&withdraw<=80&&priority>=0&&priority<=2&&reserve>=0&&reserve<=10000;
    }
};
struct Battalion:BattalionPlan {
    V rally{}; // Last deployed leader, kept even after a total loss.
    bool rallied=false;
};
enum class Maneuver {None,Join,Withdraw,NoService,Return,Patrol,Engage,Guard,Blocked,Repair};
struct BattalionDuty {
    int slot=0;
    V post{},destination{};
    bool joining=false,withdrawn=false,reverse=false;
    Maneuver move=Maneuver::None;
    int target=0;
};
}
