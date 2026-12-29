#pragma once
#include "../src/profiles.h"
#include <iostream>
#include <sstream>

static void checkProfiles(){
    using namespace riven;
    auto encode=[](const Profiles& profiles){
        std::ostringstream out;
        profiles.write(out);
        assert(out.good());
        return out.str();
    };
    // Preserve the active slot, layout and full opening history when the file
    // predates per-mode settings. The next ordinary save upgrades all slots.
    const string legacy="ABNER_PROFILES 1 1\n"
        "\"Alpha\" 1 2 3 4 0 0 0 0\n0\n"
        "\"River\" 4 5 6 2 1 1 1 2\n3 12 15 16\n1 12\n3 12 15 16\n"
        "\"Delta\" 2 3 4 1 0 1 0 0\n0\n";
    Profiles migrated;
    migrated.current().matches[int(MatchMode::Frontier)].minutes=30;
    std::istringstream old(legacy);
    assert(migrated.read(old)&&migrated.active==1);
    auto& river=migrated.current();
    assert(river.name=="River"&&river.engineers==4&&river.extractors==5&&river.reactors==6&&river.layout==2);
    assert(river.useLearned&&river.autoStart&&river.remember&&river.learned==vector<Kind>({Engineer,Mine,Power}));
    assert(river.history.size()==2&&river.history.front()==vector<Kind>{Engineer}&&river.history.back()==river.learned);
    assert(migrated.slots[0].name=="Alpha"&&migrated.slots[2].name=="Delta");
    auto upgraded=encode(migrated);
    assert(upgraded.find("ABNER_PROFILES 4 1\n")==0);
    for(auto& p:migrated.slots)p.matches=defaultMatches();
    assert(encode(migrated)==upgraded);
    Profiles reopened;
    std::istringstream modern(upgraded);
    assert(reopened.read(modern)&&encode(reopened)==upgraded);

    // Version 2 has five numbers per mode. Keep customized targets, timers,
    // learning history and slot boundaries when adding the outpost choice.
    const string v2Rules="30 1250 15 1020 150\n8 750 0 720 175\n25 7 0 420 90\n"
                         "6 225 0 0 75\n40 0 22 1400 125\n120 72000 0 10000 50\n";
    std::istringstream previous("ABNER_PROFILES 2 1\n"
        "\"Alpha\" 1 2 3 4 0 0 0 0\n0\n"+v2Rules+
        "\"River\" 4 5 6 2 1 1 1 2\n3 12 15 16\n1 12\n3 12 15 16\n"+v2Rules+
        "\"Delta\" 2 3 4 1 0 1 0 0\n0\n"+v2Rules);
    reopened.current().matches[int(MatchMode::Frontier)].outposts=20;
    assert(reopened.read(previous)&&reopened.active==1&&reopened.current().history==river.history);
    for(auto& p:reopened.slots){
        assert(p.matches[int(MatchMode::Frontier)].outposts==5);
        assert(p.matches[int(MatchMode::Frontier)].points==72000);
        assert(p.matches[int(MatchMode::Classic)].recovery==15);
    }

    // A preexisting v3 profile keeps both Auto settings, its examples and
    // outpost count. Missing habits must not inherit a previously loaded plan.
    const string v3Rules="30 1250 15 1020 150 5\n8 750 0 720 175 5\n25 7 0 420 90 5\n"
                         "6 225 0 0 75 5\n40 0 22 1400 125 5\n120 72000 0 10000 50 20\n";
    std::istringstream v3("ABNER_PROFILES 3 1\n"
        "\"Alpha\" 1 2 3 4 0 0 0 0\n0\n"+v3Rules+
        "\"River\" 4 5 6 2 1 1 1 2\n3 12 15 16\n1 12\n3 12 15 16\n"+v3Rules+
        "\"Delta\" 2 3 4 1 0 1 0 0\n0\n"+v3Rules);
    reopened.current().habits.production={Tank};
    reopened.current().starter=true;
    assert(reopened.read(v3)&&reopened.active==1);
    assert(reopened.current().history==river.history&&reopened.current().learned==river.learned);
    assert(reopened.current().autoStart&&reopened.current().remember&&reopened.current().layout==2);
    for(auto& p:reopened.slots){
        assert(p.habits.empty()&&p.useHabits&&!p.starter);
        assert(p.matches[int(MatchMode::Frontier)].outposts==20);
    }
    auto converted=encode(reopened);
    std::istringstream v4(converted);
    assert(reopened.read(v4)&&encode(reopened)==converted);

    Profiles saved;
    assert(saved.current().name=="Player 1"&&saved.slots[1].name=="Player 2"&&saved.slots[2].name=="Player 3");
    assert(!saved.current().remember&&!saved.current().autoStart&&!saved.current().useLearned);
    assert(saved.current().reactors==4&&saved.current().layout==0);
    saved.active=1;
    auto& player=saved.current();
    player.name="Player.1_Abner-XYZ"; // 18 characters
    player.engineers=6;player.extractors=16;player.reactors=50;player.layout=3;
    player.remember=player.autoStart=player.useLearned=true;
    player.learned={Engineer,Mine,Power,Mine,Factory,ShieldHub};
    player.history={{Engineer,Mine},{Mine,Power,Factory},{Yard},{Field,Flak},player.learned};
    player.starter=true;player.useHabits=false;
    player.habits.additions={Engineer,Mine,Power};
    player.habits.production={Raider,Tank,Tank,Boat,Jet,ShieldPack,Leviathan,Behemoth,Tempest};
    player.habits.upgrades={{HQ,2},{Power,3}};
    player.habits.ore=1;player.habits.stance=2;player.habits.rally=2;
    player.matches[int(MatchMode::Classic)]={30,1250,15,1020,150};
    player.matches[int(MatchMode::Blitz)]={8,750,0,720,175};
    player.matches[int(MatchMode::Flags)]={25,7,0,420,90};
    player.matches[int(MatchMode::Hill)]={6,225,0,0,75};
    player.matches[int(MatchMode::Siege)]={40,0,22,1400,125};
    player.matches[int(MatchMode::Frontier)]={120,288000,0,10000,50,20};
    saved.slots[2].matches[int(MatchMode::Frontier)].points=800;
    saved.slots[2].matches[int(MatchMode::Frontier)].outposts=10;
    saved.slots[2].learned.assign(maxOpening,Power);
    saved.slots[2].engineers=saved.slots[2].extractors=saved.slots[2].reactors=1;
    saved.slots[2].layout=4;

    const auto good=encode(saved);
    Profiles loaded;
    std::istringstream input(good);
    assert(loaded.read(input)&&loaded.active==1&&encode(loaded)==good);
    assert(loaded.slots[0].layout==0&&loaded.current().layout==3&&loaded.slots[2].layout==4);
    assert(loaded.current().name==player.name&&loaded.current().history==player.history);
    assert(loaded.current().learned==player.learned&&loaded.slots[0].learned.empty());
    assert(loaded.slots[0].habits.empty()&&loaded.slots[2].habits.empty());
    assert(loaded.current().starter&&!loaded.current().useHabits&&!loaded.current().habits.empty());
    const auto& habits=loaded.current().habits;
    assert(habits.additions==player.habits.additions&&habits.production==player.habits.production);
    assert(habits.upgrades.size()==2&&habits.upgrades[0].kind==HQ&&habits.upgrades[0].tier==2);
    assert(habits.upgrades[1].kind==Power&&habits.upgrades[1].tier==3);
    assert(habits.ore==1&&habits.stance==2&&habits.rally==2);
    assert(!loaded.slots[2].remember&&loaded.slots[2].history.empty()&&loaded.slots[2].learned.size()==maxOpening);
    assert(loaded.slots[0].matches[int(MatchMode::Frontier)].points==0);
    assert(loaded.current().matches[int(MatchMode::Frontier)].points==288000);
    assert(loaded.slots[2].matches[int(MatchMode::Frontier)].points==800);
    assert(loaded.slots[0].matches[int(MatchMode::Frontier)].outposts==5);
    assert(loaded.current().matches[int(MatchMode::Frontier)].outposts==20);
    assert(loaded.slots[2].matches[int(MatchMode::Frontier)].outposts==10);
    assert(loaded.current().matches[int(MatchMode::Flags)].points==7);
    assert(loaded.current().matches[int(MatchMode::Hill)].points==225);

    // A bad record in any slot must leave the selected player and every other slot intact.
    auto reject=[&](const string& data){
        std::istringstream broken(data);
        assert(!loaded.read(broken)&&encode(loaded)==good);
    };
    reject(good.substr(0,good.size()-4));
    reject(good+"extra");
    reject("ABNER_PROFILES 2 0\n");
    reject(legacy+"extra");
    auto changed=[&](const string& from,const string& to){
        string data=good;
        auto pos=data.find(from);
        assert(pos!=string::npos);
        reject(data.replace(pos,from.size(),to));
    };
    changed("ABNER_PROFILES 4 1","ABNER_PROFILES 4 3");
    changed("ABNER_PROFILES 4 1","ABNER_PROFILES 5 1");
    for(const char* invalid:{"2 1 1 2 2","0 2 1 2 2","0 1 -1 2 2","0 1 3 2 2",
                             "0 1 1 -2 2","0 1 1 3 2","0 1 1 2 -1","0 1 1 2 3"})
        changed("\n0 1 1 2 2\n","\n"+string(invalid)+"\n");
    changed("\n3 12 15 16\n","\n3 12 1 16\n");
    changed("\n3 12 15 16\n","\n101 12 15 16\n");
    for(int invalid:{-1,int(Engineer),int(HQ),int(Ore),int(MeshCount),2147483647})
        changed("\n9 0 1 1 ","\n9 "+std::to_string(invalid)+" 1 1 ");
    changed("\n9 0 1 1 ","\n-1 0 1 1 ");
    for(const char* invalid:{"-1","101","2 12 2 16 3","2 14 1 16 3","2 14 2 16 4","2 14 2 2147483647 3"})
        changed("\n2 14 2 16 3\n","\n"+string(invalid)+"\n");
    changed("30 1250 15 1020 150 5","30 1250 15 1020 150 10");
    changed("30 1250 15 1020 150","10 1250 15 1020 150"); // Recovery exceeds time limit.
    changed("8 750 0 720 175","8 0 0 720 175");
    changed("25 7 0 420 90","25 100 0 420 90");
    changed("6 225 0 0 75","3 225 0 0 75");
    changed("40 0 22 1400 125","40 0 40 1400 125");
    const string frontier="120 288000 0 10000 50 20";
    changed(frontier,"1 288000 0 10000 50 20");
    changed(frontier,"120 288000 0 -1 50 20");
    changed(frontier,"120 288000 0 10000 201 20");
    changed(frontier,"120 288000 0 10000 50");
    changed(frontier,"120 288000 0 10000 50 10");
    changed(frontier,"120 0 0 10000 50 15");
    changed(frontier,"120 0 0 10000 50 2147483647");
    changed(player.name,"");
    changed(player.name,"   ");
    changed(player.name,"Anna/Ben");
    changed(player.name,player.name+"A");
    changed(player.name,string("A\0B",3));
    const string settings="6 16 50 3 1 1 1 5\n";
    for(const char* invalid:{"0 16 50 3 1 1 1 5","6 17 50 3 1 1 1 5","6 16 51 3 1 1 1 5",
                             "6 16 50 -1 1 1 1 5","6 16 50 5 1 1 1 5",
                             "6 16 50 3 1 2 1 5","6 16 50 3 1 1 1 -1","6 16 50 3 1 1 1 6"})
        changed(settings,string(invalid)+"\n");
    changed(settings+"6 ",settings+"101 ");
    changed(settings+"6 ",settings+"-1 ");
    changed(settings+"6 "+std::to_string(Engineer),settings+"6 "+std::to_string(Tank));
    changed(settings+"6 "+std::to_string(Engineer),settings+"6 "+std::to_string(HQ));
    changed("1 "+std::to_string(Yard)+"\n","0\n");
    Profiles invalidRules=saved;
    invalidRules.slots[2].matches[int(MatchMode::Frontier)].minutes=0;
    std::ostringstream rejected;
    invalidRules.write(rejected);
    assert(!rejected&&rejected.str().empty());
    saved.current().history.front().clear();
    std::ostringstream invalid;
    saved.write(invalid);
    assert(!invalid&&invalid.str().empty());

    // All three slots at their limits must fit the existing 16 KiB file cap.
    Profiles full;
    for(auto& p:full.slots){
        p.learned.assign(maxOpening,ShieldHub);
        p.history.assign(maxOpeningHistory,p.learned);
        p.habits.additions=p.learned;
        p.habits.production.assign(maxOpening,ShieldPack);
        p.habits.upgrades.assign(maxOpening,TierGoal{ShieldHub,3});
    }
    const auto packed=encode(full);
    std::istringstream maxInput(packed);
    assert(packed.size()<=16384&&reopened.read(maxInput)&&encode(reopened)==packed);
    auto rejectHabits=[&](OpeningHabits bad){
        Profiles sample;
        sample.current().habits=bad;
        std::ostringstream out;
        sample.write(out);
        assert(!out&&out.str().empty());
    };
    auto bad=full.current().habits;bad.additions.push_back(Mine);rejectHabits(bad);
    bad=full.current().habits;bad.production.push_back(Boat);rejectHabits(bad);
    bad=full.current().habits;bad.upgrades.push_back({HQ,2});rejectHabits(bad);
    bad=full.current().habits;bad.production={Engineer};rejectHabits(bad);
    bad=full.current().habits;bad.upgrades={{HQ,4}};rejectHabits(bad);
    std::cout<<"Three local profiles, v1/v2/v3 migration, opening habits, match settings, outposts, layouts and corrupt records passed\n";
}
