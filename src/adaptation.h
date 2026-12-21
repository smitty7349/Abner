#pragma once
#include "profiles.h"

namespace riven {
struct Commander;

// Freeze preferences when the match starts. No name, map positions, saved
// commands, enemy orders or contacts cross from one match to another.
struct BotStyle {
    vector<Kind> opening;
    vector<TierGoal> upgrades;
    std::array<int,MeshCount> preference{};
    int samples=0,stance=-1,rally=0;
    bool personalized()const{
        return !opening.empty()||!upgrades.empty()||stance>=0||rally||
            std::any_of(preference.begin(),preference.end(),[](int n){return n>0;});
    }
};
BotStyle learnStyle(const OpeningProfile& profile,const Commander& commander,MatchMode mode);

// Only the last identified group size and its time. No contacts to chase
// once a unit goes dark. Wings on the same side share reconnaissance.
struct ReconMemory {
    std::array<int,MeshCount> count{},seenAt{},water{};
};
}
