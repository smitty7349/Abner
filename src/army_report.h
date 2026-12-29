#pragma once
#include "commander.h"

namespace riven {
// A category here describes how a unit was produced. The amphibious
// flagship belongs to its shipyard and support vehicles to the land force.
inline constexpr Kind roster[]={Raider,Tank,Truck,Arty,Behemoth,Engineer,ShieldPack,
    Boat,Cruiser,Ship,Leviathan,Sub,Jet,Ferry,Gunship,Bomber,Tempest,
    Vanguard,Mole,Salvager,Fortress,Kraken,GhostSub,LandingShip,Sweeper,Phantom,Valkyrie,Swarm,Eclipse};
inline int branchOf(Kind kind){
    if(submarine(kind))return 3;
    if(spec[kind].domain==Air)return 2;
    return kind==LandingShip||kind==Sweeper||kind==Leviathan||spec[kind].domain==Sea?1:0;
}
inline int activity(const ArmyRecord& s,int metric,Kind kind){
    return metric==0?s.trained[kind]:metric==1?s.lost[kind]:metric==2?s.defeats[kind]:s.captures[kind];
}
inline int countArmy(const ArmyRecord& s,int metric=0,int branch=-1){
    int count=0;
    for(auto k:roster)if(branch<0||branchOf(k)==branch)count+=activity(s,metric,k);
    return count;
}
struct AllArmies {
    int matches=0,seats=0;
    long long landings=0;
    std::array<long long,MeshCount> personal{},rivals{},present{},defeats{},captures{},losses{};
    template<class History>void add(const History& history){
        for(auto& j:history)if(j.measured){
            ++matches;
            for(int side=0;side<j.players;++side){
                ++seats;
                auto& record=j.armies[side];
                landings+=record.landings;
                for(auto k:roster){
                    (side?rivals:personal)[k]+=record.trained[k];
                    present[k]+=record.trained[k]>0;
                    defeats[k]+=record.defeats[k];
                    captures[k]+=record.captures[k];
                    losses[k]+=record.lost[k];
                }
            }
        }
    }
    explicit AllArmies(const Commander& commander){add(commander.history);}
};
struct ArmyTrend {
    struct Entry {const Journal* journal;int side;};
    vector<Entry> games;
    int wins=0;
    std::array<int,MeshCount> used{},wonWith{};
    // Personalities can change seats in conquest. Match named rivals by name,
    // and standard AI by seat. Skip battles from before counters existed.
    ArmyTrend(const Commander& c,const Journal& selected,int seat){
        for(auto it=c.history.rbegin();it!=c.history.rend();++it){
            const auto& j=*it;
            if(!j.measured)continue;
            int side=seat;
            if(seat&&selected.rival(seat)){
                side=1;
                while(side<j.players&&j.rival(side)!=selected.rival(seat))++side;
            }
            if(side>=j.players||(seat&&j.rival(side)!=selected.rival(seat)))continue;
            games.push_back({&j,side});
            wins+=j.winner==side;
            for(auto k:roster)if(j.armies[side].trained[k]){
                ++used[k];wonWith[k]+=j.winner==side;
            }
        }
    }
};
inline string coaching(const Journal& j,int seat){
    const auto& s=j.armies[seat];
    int opponent=0;
    for(int i=1;i<j.players;++i)if(i!=seat&&(opponent==seat||countArmy(j.armies[i])>countArmy(j.armies[opponent])))opponent=i;
    const auto& other=j.armies[opponent];
    if(s.trained[LandingShip]&&!s.landings)return "Select your landing carrier near idle vehicles, press U and right-click an island outpost.";
    if(s.trained[Ferry]&&!s.landings)return "Dropships trained, no passengers landed. Try a Loaded drop and right-click dry land.";
    if(!s.trained[Ferry]&&!s.trained[LandingShip]&&s.trained[Tank]+s.trained[Truck]>=4)
        return "Try sending a squad across water. Select a naval yard or airfield, press U, choose passengers and press Enter.";
    bool cover=false;
    for(auto k:roster)if(s.trained[k]&&(targets(k)&InAir)){cover=true;break;}
    if(countArmy(other,0,2)>=3&&!cover)
        return "A rival favored aircraft. Try including mobile air cover in the next production mix.";
    if(s.lost[Tank]>=3&&!s.trained[Salvager])return "Try a salvage crawler behind your tanks. It recovers half the metal from wrecks. Press Z then 9.";
    if(s.trained[Sub]&&countArmy(s,0,1)==0)
        return "Try bringing another ship along. Tidal surge also repairs nearby ships and speeds them up.";
    if(!countArmy(s,3)&&countArmy(s,0))
        return "No trained unit helped secure a post. Select engineers and try Capture nearest in Tasks.";
    if(!s.trained[Sub]&&countArmy(s,0,1)>1)
        return "Try adding a submarine to this fleet. Tidal surge supports nearby ships for eight seconds.";
    if(!countArmy(s,0))return "No completed training orders. Start with an engineer at HQ and build a factory.";
    if(s.lost[Engineer]>1)return "Several engineers were lost. Try a smaller route or pair a builder with an escort.";
    return "Check which units helped take posts. Try changing one part of your mix on the same map.";
}
}
