#pragma once
#include "world.h"

namespace riven {
enum class MatchMode {Classic,Blitz,Flags,Hill,Siege,Frontier};
inline constexpr std::array<int,3> outpostChoices{5,10,20};
inline constexpr int maxOutposts=outpostChoices.back();

struct MatchRules {
    int minutes;  // Zero is untimed Classic.
    int points;   // Starting pool, or an optional objective in this mode's units.
    int recovery; // Minutes of HQ recovery for Classic and Siege.
    int metal;
    int pace;     // Percent of normal income, production and capture speed.
    int outposts=outpostChoices.front(); // Frontier only. Duels retain five beacons.
};
inline constexpr MatchRules colossalDefaults{40,0,0,1200,100,20};
using MatchList=std::array<MatchRules,6>;
inline constexpr MatchList defaultMatches(){
    return {{{0,500,10,520,100},{10,500,0,520,200},{10,0,0,520,100},
             {10,0,0,520,100},{15,0,10,520,100},{20,0,0,520,65}}};
}
inline bool territory(MatchMode m){return m==MatchMode::Classic||m==MatchMode::Blitz;}
inline bool vulnerableHQ(MatchMode m){return m==MatchMode::Classic||m==MatchMode::Siege;}

enum RuleIndex {MinutesRule,ScoreRule,RecoveryRule,MetalRule,PaceRule,RuleCount};
struct RuleField {
    const char* title;
    int MatchRules::*member;
    int lo,hi,step;
    const char* unit="";
    const char* zero=nullptr;
};
inline RuleField ruleField(MatchMode mode,const MatchRules& r,int i){
    switch(i){
    case MinutesRule:return {"Time limit",&MatchRules::minutes,mode==MatchMode::Classic?0:1,120,5," min","Off"};
    case ScoreRule:
        if(territory(mode))return {"Starting points",&MatchRules::points,1,9999,100};
        if(mode==MatchMode::Flags)return {"Flag returns",&MatchRules::points,0,99,1,"","Off"};
        if(mode==MatchMode::Hill)return {"Hold C for",&MatchRules::points,0,r.minutes*60,30," sec","Off"};
        if(mode==MatchMode::Frontier)return {"Point target",&MatchRules::points,0,r.minutes*60*2*r.outposts,500,"","Off"};
        return {"",&MatchRules::points,0,0,0};
    case RecoveryRule:
        return {"HQ recovery",&MatchRules::recovery,0,
            vulnerableHQ(mode)?(r.minutes?r.minutes-(mode==MatchMode::Siege):120):0,1," min","Off"};
    case MetalRule:return {"Starting metal",&MatchRules::metal,0,10000,100};
    default:return {"Build pace",&MatchRules::pace,50,200,5,"%"};
    }
}
inline bool validRules(MatchMode mode,const MatchRules& r){
    // Check the count before using it to compute the maximum sweep score.
    if(mode!=MatchMode::Frontier&&r.outposts!=outpostChoices.front())return false;
    if(std::find(outpostChoices.begin(),outpostChoices.end(),r.outposts)==outpostChoices.end())return false;
    for(int i=0;i<RuleCount;++i){
        auto f=ruleField(mode,r,i);
        if(r.*f.member<f.lo||r.*f.member>f.hi)return false;
    }
    return true;
}
}
