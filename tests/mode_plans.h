#pragma once
#include "../src/profiles.h"
#include <sstream>

static void modePlanTests(){
    using namespace riven;
    auto encode=[](const Profiles& p){
        std::ostringstream out;p.write(out);assert(out.good());return out.str();
    };
    Profiles plans;
    const auto original=encode(plans);
    auto blitz=MatchMode::Blitz;
    auto frontier=MatchMode::Frontier;
    assert(!plans.customized(blitz) && &plans.plan(blitz)==&plans.current());
    plans.current().steps={Engineer,Mine,Power};
    plans.current().useSteps=true;
    auto scripted=encode(plans);
    Profiles next;
    std::istringstream noOverrides(scripted);
    assert(next.read(noOverrides)&&!next.customized(blitz)&&next.current().useSteps);
    assert(next.current().steps==plans.current().steps&&encode(next)==scripted);

    plans.customize(blitz,true);
    auto& fast=plans.plan(blitz);
    assert(plans.customized(blitz)&&fast.steps==plans.current().steps);
    fast.steps.push_back(Field);fast.useSteps=false;
    fast.engineers=6;fast.autoStart=true;fast.remember=true;
    fast.learned={Engineer,Factory};fast.useLearned=true;
    fast.history.push_back(fast.learned);fast.habits.production={Raider,Tank};
    plans.customize(blitz,true);
    assert(plans.plan(blitz).engineers==6&&plans.plan(frontier).engineers==3);
    assert(plans.current().history.empty()&&plans.current().steps.size()==3);
    plans.current().name="Wave";
    plans.current().matches[int(blitz)].metal=750;
    assert(plans.plan(blitz).name=="Wave"&&plans.plan(blitz).matches[int(blitz)].metal==750);
    plans.customize(frontier,true);
    plans.plan(frontier).layout=4;
    plans.active=1;
    assert(!plans.customized(blitz)&&!plans.customized(frontier)&&plans.plan(frontier).steps.empty());
    plans.customize(blitz,true);plans.plan(blitz).reactors=8;
    auto saved=encode(plans);
    assert(saved.find("ABNER_PROFILES 5 1\n")==0);
    std::istringstream disk(saved);
    assert(next.read(disk)&&next.active==1&&next.plan(blitz).reactors==8);
    assert(!next.customized(frontier)&&encode(next)==saved);
    next.active=0;
    auto& check=next.plan(blitz);
    assert(check.autoStart&&check.useLearned&&check.remember&&!check.useSteps&&check.steps==fast.steps);
    assert(check.history==fast.history&&check.habits.production==fast.habits.production);
    assert(next.plan(frontier).layout==4&&next.current().layout==0);
    next.customize(blitz,false);
    assert(!next.customized(blitz)&&next.plan(blitz).history.empty()&&next.plan(blitz).useSteps);
    std::istringstream old(original);
    assert(next.read(old)&&encode(next)==original&&!next.customized(frontier));

    // Malformed overrides must not wipe any previously loaded player.
    auto reject=[&](const string& broken){
        std::istringstream input(broken);
        assert(!plans.read(input)&&encode(plans)==saved);
    };
    auto replace=[&](const string& key,const string& bad){
        auto badData=saved;auto start=badData.find(key);
        assert(start!=string::npos);reject(badData.replace(start,key.size(),bad));
    };
    for(auto bad:{"19\n0 1","3\n0 6","3\n3 1","3\n-1 1","3\n0 -1","3\n0 5"})
        replace("\n3\n0 1\n","\n"+string(bad)+"\n");
    for(auto bad:{"1 0","2 0","1 101","1 1 15","1 2 12 1","0 1 14"})
        replace("\n1 3 12 15 16\n","\n"+string(bad)+"\n");
    reject(saved+"extra");reject(saved.substr(0,saved.size()-6));
    auto& altered=plans.plan(blitz);
    for(auto steps:{vector<Kind>{},vector<Kind>{Mine},vector<Kind>{Engineer,Tank},vector<Kind>(maxOpening+1,Engineer)}){
        altered.steps=steps;altered.useSteps=true;
        std::ostringstream out;plans.write(out);assert(!out&&out.str().empty());
    }

    Profiles large;
    for(int i=0;i<3;++i){
        large.active=i;
        auto& p=large.current();
        p.learned.assign(maxOpening,ShieldHub);
        p.steps=p.learned;p.steps.front()=Engineer;
        p.history.assign(maxOpeningHistory,p.learned);
        p.habits.additions=p.learned;
        p.habits.production.assign(maxOpening,ShieldPack);
        p.habits.upgrades.assign(maxOpening,TierGoal{ShieldHub,3});
        for(int mode=0;mode<6;++mode)large.customize(MatchMode(mode),true);
    }
    auto full=encode(large);
    std::istringstream packed(full);
    assert(full.size()>16384&&full.size()<=(96u<<10)&&next.read(packed)&&encode(next)==full);
    std::cout<<"Mode opening overrides, shared rules, custom steps and profile migration passed\n";
}
