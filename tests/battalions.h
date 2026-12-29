#pragma once
#pragma push_macro("assert")
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include "../src/battalion_panel.h"
#include "../src/checkpoint.h"
#pragma pop_macro("assert")

static void checkBattalions(){
    using namespace riven;
    Game g;
    auto setup=[&]{
        g.reset(false);g.bots[1]=false;
        g.add(0,Power,{18,94});g.economy();
    };
    BattalionPlan plan;
    plan.name="North guard";plan.goal[Tank]=15;plan.goal[Truck]=5;plan.goal[Engineer]=3;
    plan.patrol=1;
    assert(plan.valid()&&plan.total()==23);
    auto broken=plan;
    broken.goal[HQ]=1;assert(!broken.valid());
    broken=plan;broken.goal[Truck]=-1;assert(!broken.valid());
    broken=plan;broken.rule=Engagement(10);assert(!broken.valid());
    broken=plan;broken.name="\n";assert(!broken.valid());
    assert(!g.deployBattalion(0,plan,{})&&!g.deployBattalion(10,plan,{}));
    g.practice=true;assert(!g.deployBattalion(1,plan,{}));
    setup();
    auto& factory=g.add(0,Factory,{35,94});
    auto& hq=*g.find(0,HQ);
    g.economy();
    assert(g.deployBattalion(2,plan,{}));
    g.team[0].metal=5000;g.opener.active=true;
    g.reinforceBattalions();assert(hq.queue.empty()&&factory.queue.empty());
    g.opener.active=false;g.team[0].cap=g.team[0].load;
    g.reinforceBattalions();assert(hq.queue.empty()&&factory.queue.empty());
    g.economy();
    g.team[0].metal=1084;
    g.reinforceBattalions();
    assert(factory.queue.empty()&&hq.queue.empty());
    g.team[0].metal=1195;
    g.reinforceBattalions();
    assert(g.team[0].metal==1000&&factory.queue.size()==1&&hq.queue.size()==1);
    assert(factory.queue.front().kind==Tank&&hq.queue.front().kind==Engineer&&hq.queue.front().squad==2);
    assert(g.lesson.training.empty());
    g.reinforceBattalions();assert(g.team[0].metal==1000);
    auto frame=battleFrame(g);Game restored;
    assert(!frame.empty()&&restoreFrame(restored,frame)&&restored.hasBattalions());
    auto& resumed=restored.officer.battalions[2];
    assert(resumed.goal==plan.goal&&resumed.patrol==1&&resumed.name==plan.name&&resumed.withdraw==30);
    assert(restored.find(0,HQ)->queue.front().squad==2);
    resumed.reserve=-1;assert(battleFrame(restored).empty());
    g.dismissBattalion(2);
    assert(!g.hasBattalions()&&!factory.queue.front().squad&&!hq.queue.front().squad);
    setup();
    auto& gunLine=g.add(0,Factory,{38,90});
    g.team[0].metal=5000;g.economy();
    BattalionPlan heavyGuns;heavyGuns.name="Long guns";heavyGuns.goal[Arty]=2;
    assert(g.deployBattalion(4,heavyGuns,{}));
    g.reinforceBattalions();assert(gunLine.queue.empty());
    g.add(0,Core,{45,90});g.economy();
    g.reinforceBattalions();assert(gunLine.queue.size()==1&&gunLine.queue.front().kind==Arty);

    // Higher priority wins the only idle line, even in a later group.
    setup();
    auto& line=g.add(0,Factory,{35,94});
    auto& lead=g.add(0,Tank,{55,96});int leader=lead.id;
    g.team[0].metal=5000;g.economy();
    BattalionPlan low;low.name="Second";low.goal[Truck]=1;low.priority=0;
    BattalionPlan high;high.name="First";high.goal[Tank]=2;high.priority=2;
    assert(g.deployBattalion(1,low,{})&&g.deployBattalion(9,high,{leader}));
    g.reinforceBattalions();
    assert(line.queue.size()==1&&line.queue.front().squad==9);
    line.built=spec[Tank].seconds;g.industry(line);
    auto& recruit=g.all.back();int replacement=recruit.id;
    assert(recruit.duty.slot==9&&recruit.duty.joining);
    g.drillBattalions();
    assert(recruit.duty.move==Maneuver::Join);
    g.reinforceBattalions();
    assert(line.queue.size()==1&&line.queue.front().squad==1);
    int site=line.id;
    run(g,6);
    assert(!g.get(replacement)->duty.joining&&dist(g.get(replacement)->p,g.get(leader)->p)<7);
    assert(g.get(site)->queue.empty());
    g.get(leader)->hp=0;
    run(g,1.2f);
    assert(g.get(site)->queue.size()==1&&g.get(site)->queue.front().squad==9);
    g.dismissBattalion(9);assert(!g.get(replacement)->duty.slot);

    // A temporary detour leaves the player's actual patrol in its queue.
    setup();
    auto& depot=g.add(0,Depot,{32,90});
    auto& guard=g.add(0,Tank,{60,96});
    assert(g.guardLine(guard,{60,96},{67,96},false));
    high.goal[Tank]=1;
    assert(g.deployBattalion(4,high,{guard.id}));
    guard.hp=guard.type().hp*.25f;
    run(g,1);
    assert(guard.duty.withdrawn&&guard.duty.move==Maneuver::Withdraw&&guard.orders.size()==2);
    assert(dist(guard.p,depot.p)<28);
    assert(restoreFrame(restored,battleFrame(g))&&restored.get(guard.id)->duty.withdrawn);
    run(g,25);
    assert(!guard.duty.withdrawn&&guard.hp>=guard.type().hp*.95f&&guard.p.x>56&&guard.orders.size()==2);
    guard.orders.clear();
    high.patrol=1;assert(g.deployBattalion(4,high,{guard.id}));
    g.drillBattalions();
    assert(guard.duty.move==Maneuver::Patrol&&guard.duty.destination.z<g.nav.middle.z);
    high.patrol=0;high.rule=Engagement::Retreat;
    assert(g.deployBattalion(4,high,{guard.id}));
    g.drillBattalions();assert(guard.duty.move==Maneuver::Withdraw);

    setup();
    auto& scout=g.add(0,Tank,{43,96});
    auto& foe=g.add(1,Tank,{63,96});
    high.rule=Engagement::Hold;
    assert(g.deployBattalion(2,high,{scout.id}));
    foe.sight=2;g.drillBattalions();assert(scout.duty.move==Maneuver::Guard);
    auto& orders=g.officer.battalions[2];
    orders.rule=Engagement::Defensive;g.drillBattalions();assert(!scout.duty.target);
    orders.rule=Engagement::Aggressive;g.drillBattalions();assert(scout.duty.target==foe.id);
    foe.sight=1;g.drillBattalions();assert(!scout.duty.target);
    foe.p={75,96};foe.sight=2;
    g.drillBattalions();assert(!scout.duty.target);
    orders.rule=Engagement::Pursue;g.drillBattalions();assert(scout.duty.target==foe.id);
    g.command(scout,{45,98});g.drillBattalions();assert(!scout.duty.target);
    scout.hp=30;g.drillBattalions();assert(scout.duty.move==Maneuver::NoService);

    // Do not touch a player's plan library in a test process.
    namespace fs=std::filesystem;
    std::wstring old(32768,L'\0');
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",old.data(),DWORD(old.size()));
    assert(n<old.size());old.resize(n);
    auto dir=fs::temp_directory_path()/(L"Abner-orders-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    assert(fs::create_directory(dir)&&SetEnvironmentVariableW(L"LOCALAPPDATA",dir.c_str()));
    BattalionPlan read;
    assert(saveBattalionPlan(0,3,plan)&&!loadBattalionPlan(1,3,read)&&!loadBattalionPlan(0,4,read));
    assert(loadBattalionPlan(0,3,read)&&read.goal==plan.goal&&read.name==plan.name&&read.patrol==1);
    auto path=dir/L"Abner"/battalionFile(0,3);
    std::ofstream(path,std::ios::app)<<" junk";
    assert(!loadBattalionPlan(0,3,read)&&read.goal==plan.goal);
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",n?old.c_str():nullptr));
    fs::remove(path);fs::remove(dir/L"Abner");fs::remove(dir);
    std::cout<<"Named battalions, priority and reserve, losses, travel, patrol, repair, contacts and saves passed\n";
}
