#pragma once
#include "commander.h"

namespace riven {
// Capture only broad choices. An AI still has to find a legal location,
// pay for each order and adapt to the current map and opponent.
BotStyle learnStyle(const OpeningProfile& profile,const Commander& commander,MatchMode mode){
    BotStyle style;
    const OpeningProfile defaults;
    bool custom=profile.engineers!=defaults.engineers||profile.extractors!=defaults.extractors||
                profile.reactors!=defaults.reactors;
    bool learned=(profile.remember||profile.useLearned)&&!profile.learned.empty();
    vector<Kind> plan;
    if(learned||(profile.useSteps&&!profile.steps.empty())||custom){
        // openingPlan gives explicit steps priority and moves the engineer
        // forward when a walking HQ built the first observed structure.
        auto selected=profile;
        selected.useLearned=learned;
        plan=openingPlan(selected);
    }
    std::array<int,MeshCount> included{};
    auto append=[&](Kind k){
        if(style.opening.size()>=24||(k!=Engineer&&(k<Mine||k>ShieldHub)))return;
        int cap=k==Mine?5:k==Engineer||k==Power?4:1;
        if(included[k]<cap){++included[k];style.opening.push_back(k);}
    };
    for(Kind k:plan)append(k);

    using Mix=std::array<int,MeshCount>;
    Mix scores{};
    // Give each battle a bounded vote. One long match or a hundred copies
    // of a cheap unit should not overwhelm repeated choices in other games.
    auto vote=[&](const Mix& trained,int weight){
        Mix mix{};
        int total=0;
        for(int k=0;k<MeshCount;++k)if(k!=Engineer&&trainedUnit(Kind(k))){
            mix[k]=clamp(trained[k],0,12);
            total+=mix[k];
        }
        if(!total)return false;
        for(int k=0;k<MeshCount;++k)scores[k]+=100*weight*mix[k]/max(3,total);
        return true;
    };
    if(profile.useHabits){
        const auto& h=profile.habits;
        // Additions describe total targets, including buildings already in the plan.
        Mix goals{},production{};
        for(Kind k:h.additions)if(k==Engineer||(k>=Mine&&k<=ShieldHub))
            if(++goals[k]>included[k])append(k);
        for(Kind k:h.production)if(k>=Raider&&k<MeshCount)++production[k];
        vote(production,30);
        // Preserve priority, without spending the whole match upgrading one type.
        Mix tiers{};
        for(auto goal:h.upgrades)if(goal.kind>=HQ&&goal.kind<=ShieldHub&&
           goal.tier>tiers[goal.kind]&&goal.tier>=2&&goal.tier<=3){
            style.upgrades.push_back(goal);
            tiers[goal.kind]=goal.tier;
        }
        if(h.stance>=0&&h.stance<=2)style.stance=h.stance;
        if(h.rally==1||h.rally==2)style.rally=h.rally;
    }
    // Commander::finish excludes practice and AI-only matches. Never
    // substitute the combined team roster for missing personal counts.
    std::array<Mix,maxSides> outcomes{};
    int weight=10;
    for(const Journal& j:commander.history){
        const auto& trained=j.teams?j.playerTraining:j.armies[0].trained;
        const int influence=weight*(j.mode==int(mode)?2:1);
        if(j.measured&&!j.armies[0].combat.partial&&
           vote(trained,influence))++style.samples;
        // Learn from each AI side's own record only. Kills and captures
        // offset losses. A win adds half credit per deployed unit, including
        // support units. Two extra samples temper one-off successes.
        if(j.measured)for(int s=1;s<min(j.players,maxSides);++s){
            const auto& army=j.armies[s];
            if(army.combat.partial)continue;
            for(Kind line:{Factory,Yard,Field})for(int i=0;i<slotsFor(line);++i){
                Kind k=product(line,i);
                if(flagship(k)||k==Ferry||k==LandingShip||k==Salvager||k==Sweeper)continue;
                long long n=army.trained[k];
                if(n<=0)continue;
                long long results=army.defeats[k]+static_cast<long long>(army.captures[k]);
                auto impact=min(3*n,results)-min<long long>(n,army.lost[k]);
                auto value=2*impact+(j.winner==s?n:0);
                outcomes[s][k]+=int(100*influence*value/(n+2));
            }
        }
        if(!--weight)break;
    }
    // Normalize each production branch separately. A weak signal stays
    // weak even if it is the only unit ever deployed from that branch.
    for(int s=1;s<maxSides;++s)for(Kind line:{Factory,Yard,Field}){
        int scale=2000;
        for(int i=0;i<slotsFor(line);++i)scale=max(scale,outcomes[s][product(line,i)]);
        for(int i=0;i<slotsFor(line);++i){
            Kind k=product(line,i);
            style.lessons[s][k]=100*max(0,outcomes[s][k])/scale;
        }
    }
    int peak=*std::max_element(scores.begin(),scores.end());
    if(peak)for(int k=0;k<MeshCount;++k)style.preference[k]=(100*scores[k]+peak/2)/peak;
    return style;
}
}
