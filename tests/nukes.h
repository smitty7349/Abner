#pragma once
#include "game.h"

static void checkNukes(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    auto& t=g.team[0];
    auto& n=t.nuke;
    auto prepare=[&](int side)->Entity&{
        auto& core=g.add(side,Core,g.nav.local({16,107},side));
        core.tier=3;
        g.add(side,Power,g.nav.local({12,96},side));
        g.add(side,Power,g.nav.local({48,100},side));
        g.team[side].metal=2*nukeCost;
        g.economy();
        return core;
    };
    // With exactly 24 free power the first order keeps its reservation.
    auto& core=prepare(0);
    auto& factory=g.add(0,Factory,{40,100});
    auto& power=*g.find(0,Power);
    g.economy();
    assert(t.freePower()==24&&!g.buildNuke(factory).empty());
    core.tier=2;
    assert(!g.buildNuke(core).empty());
    core.tier=3;core.progress=.8f;
    assert(!g.buildNuke(core).empty());
    core.progress=1;t.metal=nukeCost-1;
    assert(g.buildNuke(core).empty()&&t.metal==nukeCost-1&&n.stage==NukeStage::Pending);
    assert(!t.reserved&&!g.buildNuke(core).empty()&&!g.launchNuke(core,g.nav.middle).empty());
    assert(g.cancelNuke(core).empty()&&t.metal==nukeCost-1&&n.stage==NukeStage::Idle);
    assert(g.buildNuke(core).empty()&&g.enqueue(factory,Tank).empty());
    t.metal=nukeCost;
    run(g,1);
    assert(n.stage==NukeStage::Pending&&n.remaining==nukeSeconds&&t.metal>=nukeCost);
    assert(g.producing(factory)&&t.reserved==drain(Tank));
    g.cancel(factory);
    assert(n.stage==NukeStage::Building&&t.reserved==nukePower&&t.metal<spec[Tank].cost+5);
    assert(g.cancelNuke(core).empty()&&n.stage==NukeStage::Idle);
    t.metal=2*nukeCost;
    assert(g.enqueue(factory,Tank).empty()&&!g.buildNuke(core).empty());
    g.cancel(factory);
    assert(g.nukeBlock(core).empty()&&g.buildNuke(core).empty());
    assert(t.metal==5000&&t.reserved==24&&n.stage==NukeStage::Building&&n.core==core.id);
    assert(!g.buildNuke(core).empty()&&!g.launchNuke(core,g.nav.middle).empty());
    assert(g.enqueue(factory,Tank).empty()&&factory.job==Job::Power);
    run(g,30);
    assert(n.remaining==90&&t.reserved==24);
    power.progress=.5f;
    g.economy();
    assert(n.paused&&t.powerWait&&g.producing(factory)&&t.reserved==drain(Tank));
    run(g,2);
    assert(n.remaining==90&&factory.built>0);
    float bank=t.metal;
    power.progress=1;
    g.economy();
    assert(!n.paused&&factory.job==Job::Power&&t.reserved==24&&t.metal==bank);
    assert(g.cancelNuke(core).empty()&&n.stage==NukeStage::Idle&&t.metal==bank+3750);
    assert(!g.cancelNuke(core).empty()&&g.producing(factory)&&t.reserved==drain(Tank));
    g.add(0,Power,{64,100});
    auto& backup=g.add(0,Core,{24,107});backup.tier=3;
    g.economy();
    assert(g.buildNuke(core).empty()&&!g.cancelNuke(backup).empty());
    bank=t.metal;
    g.hit(core,1000);
    assert(n.stage==NukeStage::Idle&&t.metal==bank&&t.reserved==drain(Tank));

    // Independent sides, fixed warning duration even at double build pace.
    g.reset(true);
    auto& home=prepare(0);
    auto& away=prepare(1);
    assert(g.buildNuke(home).empty()&&g.buildNuke(away).empty());
    run(g,60-dt);
    assert(n.stage==NukeStage::Building&&fabsf(n.remaining-.1f)<.001f);
    g.step();
    assert(n.stage==NukeStage::Ready&&n.remaining==0&&!t.reserved);
    assert(g.team[1].nuke.stage==NukeStage::Ready&&!g.team[1].reserved);
    g.hit(away,1000);
    assert(g.team[1].nuke.stage==NukeStage::Idle&&g.team[1].metal<2*nukeCost);
    auto& spare=g.add(0,Core,{24,107});spare.tier=3;
    V p=g.nav.snap({82,45},Sea);
    assert(!g.cancelNuke(home).empty()&&!g.launchNuke(spare,p).empty());
    assert(!g.launchNuke(home,{-1,0}).empty()&&!g.launchNuke(home,{0,float(g.nav.H)}).empty());
    assert(n.stage==NukeStage::Ready&&g.launchNuke(home,p).empty());
    assert(n.stage==NukeStage::Incoming&&n.remaining==12&&dist(n.target,p)==0);
    assert(!g.launchNuke(home,p).empty()&&!g.cancelNuke(home).empty()&&!g.buildNuke(spare).empty());
    g.hit(home,1000);
    run(g,12-dt);
    assert(n.stage==NukeStage::Incoming&&g.fx.empty());
    // The initial impact and subsequent fallout have separate lifetimes.
    auto& air=g.add(0,Tempest,p);
    air.landCd=air.waterCd=air.airCd=10;
    int sub=g.add(1,Sub,p).id;
    int nearId=g.add(1,Radar,p+V{0,12}).id;
    int edgeId=g.add(1,Mine,p+V{15,0}).id;
    g.step();
    assert(n.stage==NukeStage::Idle&&!g.get(sub)&&g.find(0,Tempest)&&g.get(nearId)&&g.get(edgeId));
    assert(g.find(0,Tempest)->hp==spec[Tempest].hp-1200&&g.get(edgeId)->hp==spec[Mine].hp);
    assert(fabsf(g.get(nearId)->hp-(spec[Radar].hp-240))<.001f);
    assert(!g.fx.empty()&&g.fx.front().burst&&g.fx.front().nuclear&&g.fx.front().ttl==5);
    assert(g.fx.front().y2==15&&dist(g.fx.front().a,p)==0);
    run(g,5);
    assert(g.fx.empty()&&g.fallout.size()==1);
    assert(g.find(0,Tempest)&&g.find(0,Tempest)->hp==spec[Tempest].hp-1200-5*falloutDps);

    // The normal hit path preserves emergency recall and shield absorption.
    g.reset(false);
    auto& hq=*g.find(0,HQ);
    hq.hp=1;
    auto& radar=g.add(0,Radar,hq.p+V{8,0});
    auto& hub=g.add(0,ShieldHub,hq.p+V{16,0});
    g.team[1].nuke={NukeStage::Incoming,0,dt,false,hq.p};
    g.step();
    assert(hq.reboot>0&&hq.hp==spec[HQ].hp&&radar.hp==spec[Radar].hp&&fabsf(hub.shield-40)<.001f);
    n={NukeStage::Incoming,0,dt,false,hq.p};
    g.reset(false);
    assert(n.stage==NukeStage::Idle&&!t.reserved&&g.fx.empty());
    for(Kind k:{Tank,Factory,Tempest})g.hit(g.add(0,k,{40,100}),10000);
    assert(g.fx.size()==3&&g.fx[0].ttl==1.35f&&g.fx[1].ttl==2.2f&&g.fx[2].ttl==2.2f);
    for(auto& f:g.fx)assert(f.burst&&!f.nuclear);
    run(g,1.35f);
    assert(g.fx.size()==2);
    run(g,.85f);
    assert(g.fx.empty());
    std::cout<<"Tactical nuke economy, warning, area damage and destruction timing passed\n";
}
