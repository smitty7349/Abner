#pragma once
#pragma push_macro("assert")
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <filesystem>
#include <fstream>
#include "../src/checkpoint.h"
#include "../src/game.h"
#pragma pop_macro("assert")

namespace grand_front {
using namespace riven;

static void resume(Game& g){
    namespace fs=std::filesystem;
    // Isolate the checkpoint before accessing slot 1, even on setup failure.
    std::wstring old(32768,L'\0');
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",old.data(),DWORD(old.size()));
    assert(n<old.size());old.resize(n);
    auto temp=fs::temp_directory_path()/(L"Abner-front-"+std::to_wstring(GetCurrentProcessId())+
                                         L"-"+std::to_wstring(GetTickCount64()));
    if(!fs::create_directory(temp)||!SetEnvironmentVariableW(L"LOCALAPPDATA",temp.c_str())){
        std::cerr<<"Cannot isolate Frontier checkpoint tests\n";std::exit(1);
    }
    assert(saveCheckpoint(g,0,"front")&&hasCheckpoint(0));
    {
        std::ifstream file(temp/L"Abner"/L"checkpoint-1.bin",std::ios::binary);
        char header[12];
        assert(file.read(header,sizeof(header))&&header[8]==11);
    }
    Game restored;string extra;
    assert(loadCheckpoint(restored,0,extra)&&extra=="front");
    clearCheckpoint(0);assert(!hasCheckpoint(0));
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",old.empty()?nullptr:old.c_str()));
    assert(fs::remove(temp/L"Abner")&&fs::remove(temp));
    assert(restored.nav.colossal==g.nav.colossal&&restored.nav.seed==g.nav.seed&&restored.nav.id==g.nav.id);
    assert(restored.players==g.players&&restored.teams==g.teams&&restored.eight==g.eight&&restored.allyAuto==g.allyAuto);
    assert(restored.ticks==g.ticks&&restored.all.size()==g.all.size()&&restored.beacons.size()==g.beacons.size());
    assert(restored.frontierHistory==g.frontierHistory&&restored.frontierLeader==g.frontierLeader);
    for(size_t i=0;i<g.beacons.size();++i){
        auto& b=restored.beacons[i];
        assert(b.owner==g.beacons[i].owner&&b.weight==g.beacons[i].weight&&b.claim==g.beacons[i].claim);
    }
    for(int s=0;s<g.players;++s){
        assert(restored.bots[s]==g.bots[s]&&restored.team[s].metal==g.team[s].metal);
        assert(restored.team[s].outpostTicks==g.team[s].outpostTicks&&restored.team[s].byOutpost==g.team[s].byOutpost);
    }
    for(auto& e:g.all){
        auto* copy=restored.get(e.id);
        assert(copy&&copy->side==e.side&&copy->wing==e.wing&&copy->k==e.k&&copy->queue==e.queue);
        assert(copy->orders.size()==e.orders.size());
        for(size_t i=0;i<e.orders.size();++i)assert(!dist(copy->orders[i].p,e.orders[i].p));
    }
    g=std::move(restored);
}

static void flagships(Game& g){
    g.add(0,Core,g.nav.home(0));g.economy();
    for(auto building:{Factory,Yard,Field}){
        Kind capital=building==Factory?Behemoth:building==Yard?Leviathan:Tempest;
        auto& first=g.add(0,building,g.nav.home(0));
        auto& second=g.add(0,building,g.nav.home(3));second.wing=1;
        auto& site=g.add(0,building,g.nav.home(0));site.progress=.5f;
        g.add(1,building,g.nav.home(1));
        g.economy();
        // The first producer can use both slots. Neither the enemy producer
        // nor the unfinished site grants an extra one.
        assert(g.enqueue(first,capital).empty()&&g.enqueue(first,capital).empty());
        assert(!g.canEnqueue(second,capital).empty());
        g.cancel(first);
        assert(g.canEnqueue(second,capital).empty());
        auto& deployed=g.add(0,capital,second.p);deployed.wing=1;
        assert(!g.canEnqueue(first,capital).empty());
        site.progress=1;
        assert(g.canEnqueue(first,capital).empty());
        g.hit(site,100000,1);
        assert(!g.canEnqueue(second,capital).empty());
        g.hit(deployed,100000,1);
        assert(g.canEnqueue(second,capital).empty());
    }
}

static void sharedOrders(Game& g){
    Entity* ally=nullptr;
    for(auto& e:g.all)if(e.side==0&&e.wing==1)ally=&e;
    assert(ally&&ally->k==HQ&&ally->fixed);
    const int id=ally->id;
    V base=ally->p;
    g.add(0,Power,base+V{0,10}).wing=1;
    auto& manual=g.add(0,Tank,base+V{7,0});manual.wing=1;
    auto& idle=g.add(0,Tank,base+V{0,-8});idle.wing=1;
    auto& own=g.add(0,Tank,g.nav.home(0));
    g.economy();
    g.allyAuto=false;g.supportWing(0);
    assert(ally->queue.empty()&&idle.orders.empty());
    assert(g.command(manual,base+V{-20,0})&&g.command(manual,base+V{-35,0},true));
    V first=manual.orders.front().p,last=manual.orders.back().p;
    g.allyAuto=true;g.supportWing(0);
    assert(ally->queue.size()==1&&ally->queue.front().kind==Engineer);
    assert(!idle.orders.empty()&&own.orders.empty());
    assert(manual.orders.size()==2&&!dist(first,manual.orders.front().p)&&!dist(last,manual.orders.back().p));
    g.allyAuto=false;g.step();
    resume(g);
    // Production already paid for still completes while automation is off.
    for(int i=0;i<20*ticksPerSecond&&!g.find(0,Engineer);++i)g.step();
    auto* worker=g.find(0,Engineer);
    assert(worker&&worker->wing==1&&g.get(id)&&g.get(id)->queue.empty());
    g.supportWing(0);
    assert(worker->orders.empty()&&g.get(id)->queue.empty());
    g.allyAuto=true;g.supportWing(0);
    assert(!g.get(id)->queue.empty()||!worker->orders.empty());
}

static void eightSeats(Game& g,int sides){
    g.teams=sides!=8;g.eight=true;g.players=sides;g.reset(MatchMode::Frontier);
    int size=8/sides;
    assert(g.eight&&g.players==sides&&g.teamSize()==size&&g.all.size()==8&&g.beacons.size()==20);
    bool occupied[8]{};
    for(auto& h:g.all){
        assert(h.k==HQ&&h.side>=0&&h.side<sides&&h.wing>=0&&h.wing<size);
        int seat=g.seat(h.side,h.wing);
        assert(seat>=0&&seat<8&&!occupied[seat]&&dist(h.p,g.nav.home(seat))<3);
        for(auto& other:g.all)if(other.id!=h.id)assert(dist(h.p,other.p)>50);
        occupied[seat]=true;
    }
    for(int s=0;s<sides;++s){
        assert(g.bots[s]==(s!=0)&&g.team[s].metal==size*1200);
        assert(g.team[s].cap==6*size&&g.team[s].income==2*size);
    }
    if(g.teams){
        // Each wing contributes to one claim and one score, even wing 3.
        for(int w=0;w<size;++w)g.add(0,Tank,g.beacons[6].p+V{float(w),0}).wing=w;
        g.step();
        assert(g.beacons[6].weight[0]==2*size&&g.beacons[6].claimant==0);
        for(auto& e:g.all)if(e.k==HQ&&e.wing)assert(!e.queue.empty()&&e.queue.front().kind==Engineer);
        for(int i=1;i<100;++i)g.step();
        assert(g.beacons[6].owner==0&&g.team[0].outpostTicks>0&&g.team[0].byOutpost[6]==g.team[0].outpostTicks);
        assert(g.frontierLeader==0&&g.frontierHistory.size()==1&&g.frontierHistory.back()[0]==g.team[0].outpostTicks);
        if(size==4)resume(g);
        return;
    }
    // Side 4 must not collide with the old four-side draw sentinel.
    g.step();assert(g.frontierLeader==8&&g.drawCode()==8);
    g.add(4,Tank,g.beacons[6].p);
    for(int i=1;i<100;++i)g.step();
    assert(g.frontierLeader==4&&g.beacons[6].owner==4&&g.team[4].outpostTicks>0);
    g.add(7,Tank,g.beacons[7].p);
    g.add(7,Tank,g.beacons[8].p);
    for(int i=0;i<200;++i)g.step();
    assert(g.frontierLeader==7&&g.team[7].held==2&&g.frontierHistory.size()==3);
    assert(g.frontierHistory.back()[7]==g.team[7].outpostTicks);
    resume(g);
    auto& b=g.beacons[6];
    g.add(7,Tank,b.p);
    int previous=g.team[4].outpostTicks;
    g.score();
    assert(b.weight[7]==2&&b.weight[4]==2&&b.contested&&!b.scoring()&&g.team[4].outpostTicks==previous);
    g.time=g.limitSeconds();g.score();assert(g.winner==7);
}
}

static void checkGrandFront(){
    using namespace riven;
    Game g;
    g.nav.load(MapId::Delta,4123,true);
    g.stationary=true;g.teams=true;g.reset(MatchMode::Frontier);
    assert(g.nav.colossal&&g.nav.W==1152&&g.nav.H==1152&&g.nav.scale==6);
    assert(g.rules.minutes==40&&!g.rules.points&&!g.rules.recovery&&g.rules.pace==100);
    assert(g.rules.metal==1200&&g.rules.outposts==20&&g.beacons.size()==20);
    assert(g.teams&&g.allyAuto&&g.players==2&&g.all.size()==4);
    for(int s=0;s<2;++s)assert(g.team[s].cap==12&&g.team[s].income==4&&g.team[s].metal==2400);
    grand_front::sharedOrders(g);
    for(int sides:{2,4,8})grand_front::eightSeats(g,sides);
    g.players=2;g.teams=true;
    g.nav.load(MapId::Delta);g.reset(MatchMode::Frontier);
    assert(!g.nav.colossal&&!g.eight&&g.teams&&g.allyAuto&&g.rules.minutes==20&&g.rules.pace==65);
    assert(g.rules.metal==520&&g.beacons.size()==5&&g.team[0].metal==1040);
    grand_front::flagships(g);
    g.players=3;g.reset(MatchMode::Frontier);
    assert(!g.teams&&g.all.size()==3&&g.team[0].metal==520);
}
