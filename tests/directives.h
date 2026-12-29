#pragma once
#include "grand_front.h"

namespace allied_checks {
using namespace riven;
static void saveAndContinue(Game& g){
    namespace fs=std::filesystem;
    std::wstring old(32768,L'\0');
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",old.data(),DWORD(old.size()));
    assert(n<old.size());old.resize(n);
    auto dir=fs::temp_directory_path()/(L"Abner-allies-"+std::to_wstring(GetCurrentProcessId())+
        L"-"+std::to_wstring(GetTickCount64()));
    if(!fs::create_directory(dir)||!SetEnvironmentVariableW(L"LOCALAPPDATA",dir.c_str()))std::exit(1);
    assert(saveCheckpoint(g,0,"orders"));
    Game copy;string extra;
    assert(loadCheckpoint(copy,0,extra)&&extra=="orders");
    assert(g.directives.reserve==copy.directives.reserve&&g.directives.power==copy.directives.power);
    for(int w=1;w<g.teamSize();++w){
        auto& a=g.directives.orders[w];
        auto& b=copy.directives.orders[w];
        assert(a.task==b.task&&a.reply==b.reply&&a.members==b.members&&a.arrival==b.arrival);
        assert(a.beacon==b.beacon&&a.secured==b.secured&&a.focus==b.focus&&!dist(a.point,b.point));
    }
    g.directives.orders[1].beacon=int(g.beacons.size());
    assert(!saveCheckpoint(g,0,"invalid")&&hasCheckpoint(0));
    clearCheckpoint(0);
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",old.empty()?nullptr:old.c_str()));
    assert(fs::remove(dir/L"Abner")&&fs::remove(dir));
    g=std::move(copy);
}
static void check(){
    Game g;
    g.stationary=true;g.nav.load(MapId::Delta,4123,true);g.lineup(4);
    g.reset(MatchMode::Frontier,colossalDefaults);
    assert(!g.directives.changed()&&g.teamSize()==4);
    assert(string(wingStyle(g,0,1))!=wingStyle(g,0,2)&&string(wingStyle(g,0,1))!=wingStyle(g,0,3));
    V base=g.nav.home(0);
    g.directives.reserve=5400;g.directives.power=44;g.team[0].metal=5400;
    g.supportWing(0);
    assert(g.all.size()==8&&g.team[0].metal==5400);
    assert(!assignWing(g,1,Directive::Hold,{},0).empty());
    int lead=g.add(0,Tank,base).id;
    int troops[4]{};
    for(int w=1;w<=3;++w){
        auto& u=g.add(0,Gunship,base+V{float(10*w),0});
        u.wing=w;troops[w]=u.id;
    }
    assert(!assignWing(g,1,Directive::Escort,{},-1,9999).empty());
    assert(assignWing(g,1,Directive::Escort,{},-1,lead).empty());
    assert(g.get(troops[1])->orders.front().focus==lead);
    assert(!assignWing(g,1,Directive::Hold,{},0).empty()); // No capture unit. Keep escorting.
    assert(g.directives.orders[1].task==Directive::Escort);
    g.get(lead)->hp=0;g.ticks=ticksPerSecond;updateDirectives(g);
    assert(g.directives.orders[1].reply==Reply::Lost&&g.get(troops[1])->orders.empty());
    assert(assignWing(g,1,Directive::Raid,base+V{70,0}).empty());
    assert(g.get(troops[1])->stance==Stance::Attack&&!g.get(troops[1])->orders.empty());
    assert(assignWing(g,2,Directive::Reinforce,base).empty());
    assert(g.get(troops[2])->stance==Stance::Defense);
    assert(assignWing(g,2,Directive::Joint,{},4).empty());
    int common=g.directives.orders[1].arrival;
    assert(common>g.ticks&&g.directives.orders[2].arrival==common&&g.directives.orders[3].arrival==common);
    g.economy();g.time=g.ticks*dt;
    saveAndContinue(g);
    g.ticks=(common/ticksPerSecond+1)*ticksPerSecond;updateDirectives(g);
    for(int w=1;w<=3;++w)assert(!g.get(troops[w])->orders.empty());
    auto* manual=g.get(troops[1]);
    takeCommand(g,*manual);
    assert(!manual->wing&&g.directives.orders[1].reply==Reply::Released);
    assert(g.command(*manual,base));
    g.supportWing(0);assert(dist(manual->orders.front().p,base)<1);
    auto& guard=g.add(0,Tank,g.beacons[0].p);guard.wing=1;
    g.beacons[0].owner=0;
    assert(assignWing(g,1,Directive::Hold,{},0).empty());
    assert(g.directives.orders[1].reply==Reply::Station);
    g.beacons[0].owner=-1;updateDirectives(g);
    assert(g.directives.orders[1].reply==Reply::Lost);
    g.allyAuto=false;
    assert(!assignWing(g,1,Directive::Raid,base).empty());
    g.reset(MatchMode::Frontier,colossalDefaults);
    assert(!g.directives.changed());
    auto& siege=g.add(0,Arty,base);siege.experimental=true;siege.tier=3;
    auto& sortie=g.add(1,Gunship,base+V{45,0});
    g.economy();
    siege.sight=1;g.bot(1);
    assert(sortie.orders.empty()||sortie.orders.front().focus!=siege.id);
    siege.sight=2;g.bot(1);
    assert(!sortie.orders.empty()&&sortie.orders.front().focus==siege.id);
    siege.sight=0;sortie.orders.clear();
    g.convoy.start();g.ticks=Convoy::first;g.convoy.step(g);
    auto& escort=g.add(0,Jet,base);escort.wing=1;
    assert(assignWing(g,1,Directive::Convoy).empty());
    g.bot(1);
    assert(!sortie.orders.empty()&&dist(sortie.orders.front().p,g.convoy.position(g))<1);
    assert(g.directives.orders[1].contains(escort.id));
    g.allyAuto=false;
    g.convoy.arrival=0;g.convoy.side=0;g.convoy.repairUntil=0;
    updateDirectives(g);
    assert(g.directives.orders[1].reply==Reply::Lost);

    for(Kind kind:{Arty,Tank}){
        g.reset(MatchMode::Frontier,colossalDefaults);
        g.directives.reserve=1800;g.directives.power=24;
        auto& grid=g.team[0];
        V station=g.nav.home(g.seat(0,1));
        auto& factory=g.add(0,Factory,station);factory.wing=1;
        auto& core=g.add(0,Core,station);core.wing=1;
        for(int i=0;i<6;++i)g.add(0,Power,station).wing=1;
        g.economy();grid.metal=1800;
        assert(assignWing(g,1,kind==Arty?Directive::Skyfall:Directive::Bastion).empty());
        g.supportWing(0);
        assert(grid.metal==1800&&!factory.experimental);
        grid.metal=20000;
        for(int i=0;i<18&&!factory.experimental;++i)g.supportWing(0);
        assert(grid.labReady()&&factory.experimental&&factory.wing==1&&factory.queue.front().kind==kind);
        assert(grid.metal>=1800&&grid.freePower()>=24&&g.directives.orders[1].reply==Reply::Training);
        int lab=factory.id;saveAndContinue(g);
        auto* line=g.get(lab);
        line->built=prototype(kind).seconds-dt*.1f;g.industry(*line);
        assert(g.directives.orders[1].reply==Reply::Complete);
        assert(g.all.back().wing==1&&g.all.back().experimental&&g.all.back().k==kind);
    }
    // The actual construction path from a bare HQ must be able to fund a
    // project, including power recovery while trained workers are scarce.
    g.nav.load(MapId::Badlands);g.lineup(3);g.reset(MatchMode::Frontier);
    g.bots[1]=false;g.team[0].metal=12000;g.directives.reserve=1800;g.directives.power=8;
    assert(assignWing(g,1,Directive::Skyfall).empty());
    for(int i=0;i<480*ticksPerSecond&&g.directives.orders[1].active();++i){
        g.step();assert(g.team[0].metal>=1800);
    }
    assert(g.directives.orders[1].reply==Reply::Complete);
    std::cout<<"Allied assignments, reserves, control transfer, joint attack, siege response and checkpoints passed\n";
}
}
