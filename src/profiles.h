#pragma once
#include "rules.h"
#include <iosfwd>
#include <optional>

namespace riven {
inline constexpr int maxOpening=100;
inline constexpr int maxOpeningHistory=5;

struct TierGoal {
    Kind kind;
    int tier;
};
struct OpeningHabits {
    vector<Kind> additions;
    vector<Kind> production;
    vector<TierGoal> upgrades;
    int ore=0,stance=-1,rally=0;
    bool empty()const{
        return additions.empty()&&production.empty()&&upgrades.empty()&&ore==0&&stance==-1&&rally==0;
    }
};

struct OpeningProfile {
    string name;
    int engineers=3,extractors=4,reactors=4;
    int layout=0; // 0 picks the first saved layout, 1–3 select a slot, 4 skips it.
    bool useLearned=false,autoStart=false,remember=false;
    vector<Kind> learned;
    vector<vector<Kind>> history; // Oldest example first.
    MatchList matches=defaultMatches();
    MatchRules colossal=colossalDefaults;
    OpeningHabits habits;
    bool useHabits=true,starter=false;
    vector<Kind> steps;
    bool useSteps=false;
};

struct Profiles {
    std::array<OpeningProfile,3> slots;
    std::array<std::array<std::optional<OpeningProfile>,6>,3> byMode{};
    int active=0;
    Profiles();
    OpeningProfile& current(){return slots[active];}
    const OpeningProfile& current()const{return slots[active];}
    bool customized(MatchMode mode)const{
        return size_t(mode)<byMode[active].size()&&byMode[active][size_t(mode)].has_value();
    }
    OpeningProfile& plan(MatchMode mode){
        if(!customized(mode))return current();
        auto& p=*byMode[active][size_t(mode)];
        // Player identity and game rules are always edited on the main slot.
        p.name=current().name;p.matches=current().matches;
        return p;
    }
    void customize(MatchMode mode,bool enabled){
        if(size_t(mode)>=byMode[active].size())return;
        auto& p=byMode[active][size_t(mode)];
        if(!enabled)p.reset();
        else if(!p)p=current();
    }
    bool load();
    bool save()const;
    bool read(std::istream& in);
    void write(std::ostream& out)const;
};
}
