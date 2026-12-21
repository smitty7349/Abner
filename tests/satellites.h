#pragma once
#include "game.h"
#include <limits>

static void checkSatellites(){
    using namespace riven;
    Game g;
    for(auto& bot:g.bots)bot=false;
    constexpr auto recon=Satellite::Recon,repair=Satellite::Repair;
    auto& t=g.team[0];
    auto& scan=t.satellites[int(recon)];
    auto& heal=t.satellites[int(repair)];
    auto equip=[&](int side)->Entity&{
        auto& core=g.add(side,Core,g.nav.local({16,107},side));
        core.tier=2;
        g.add(side,Power,g.nav.local({12,96},side));
        g.team[side].metal=2000;
        g.economy();
        return core;
    };
    // A pending training order gets its power first. Failed calls never spend
    // metal or start the cooldown. One pass of each kind can run together.
    g.reset(true);
    V p=g.nav.snap({82,45},Sea);
    assert(!g.callSatellite(0,recon,p).empty());
    auto& core=equip(0);
    core.tier=1;
    assert(!g.callSatellite(0,recon,p).empty());
    core.tier=2;core.progress=.9f;
    assert(!g.callSatellite(0,repair,p).empty());
    core.progress=1;t.metal=249;
    assert(!g.callSatellite(0,recon,p).empty()&&t.metal==249);
    t.metal=2000;
    assert(!g.callSatellite(g.players,recon,p).empty());
    assert(!g.callSatellite(0,Satellite(2),p).empty());
    assert(!g.callSatellite(0,recon,{-1,0}).empty());
    assert(!g.callSatellite(0,recon,{0,float(g.nav.H)}).empty());
    assert(!g.callSatellite(0,recon,{std::numeric_limits<float>::quiet_NaN(),0}).empty());
    assert(t.freePower()==14&&t.metal==2000&&!scan.ready&&!heal.ready);
    auto& hq=*g.find(0,HQ);
    assert(g.enqueue(hq,Engineer).empty()&&t.reserved==1);
    auto& enemy=g.add(1,Engineer,p+V{32,0});
    auto& hidden=g.add(1,Sub,p);
    int cell=g.nav.cell(p);
    g.cover[cell].cleared=false;g.unseenClearings.push_back(cell);
    g.scan();
    assert(!enemy.sight&&!hidden.sight&&!g.cover[cell].cleared);
    assert(g.callSatellite(0,recon,p).empty()&&enemy.sight==2&&!hidden.sight);
    assert(g.cover[cell].cleared&&scan.until==400&&scan.ready==1200);
    assert(t.freePower()==7&&!g.callSatellite(0,repair,p).empty()&&!heal.ready);
    g.cancel(hq);
    assert(g.callSatellite(0,repair,p).empty()&&heal.until==300&&heal.ready==1500);
    assert(!g.callSatellite(0,recon,g.nav.middle).empty()&&dist(scan.p,p)==0);
    g.economy();
    assert(t.metal==1350&&t.load==18&&t.freePower()==0);
    enemy.p.x+=1;g.scan();assert(!enemy.sight);
    enemy.p.x-=1;
    run(g,15-dt);
    assert(t.load==18&&enemy.sight==2);
    g.step();
    assert(t.load==10&&!g.callSatellite(0,repair,p).empty());
    run(g,5-dt);
    assert(enemy.sight==2);
    g.step();
    assert(!enemy.sight&&t.load==4&&!g.callSatellite(0,recon,p).empty());
    run(g,40-dt);
    assert(!g.satelliteBlock(0,recon).empty());
    g.step();
    assert(g.callSatellite(0,recon,p).empty()&&scan.until==1600);
    assert(!g.satelliteBlock(0,repair).empty());
    run(g,15);
    assert(g.satelliteBlock(0,repair).empty());
    g.winner=1;
    assert(!g.callSatellite(0,repair,p).empty());

    // Losing infrastructure after a pass starts cannot cancel paid support.
    g.reset(false);
    assert(!scan.ready&&!heal.ready&&t.load==0);
    auto& source=equip(0);
    p={64,98};
    auto& plane=g.add(0,Tempest,p);plane.hp=100;
    plane.landCd=plane.waterCd=plane.airCd=30;
    auto& healthy=g.add(0,Engineer,p+V{18,0});healthy.hp-=1;
    auto& outside=g.add(0,Engineer,p+V{-19,0});outside.hp=80;
    healthy.assist=outside.assist=false;
    auto& rival=g.add(1,Engineer,p+V{-7,0});rival.hp=80;
    auto& site=g.add(0,Mine,p+V{7,0});site.hp=80;
    auto& ferry=g.add(0,Ferry,p+V{0,8});ferry.loading=true;
    auto& passenger=g.add(0,Tank,p);passenger.hp=80;passenger.carrier=ferry.id;
    g.add(0,Power,{46,97});g.economy();
    assert(g.callSatellite(0,repair,p).empty());
    source.progress=.9f;
    for(auto& e:g.all)if(e.k==Power)e.progress=.9f;
    g.economy();
    assert(t.freePower()<0&&!t.core);
    run(g,1);
    assert(fabsf(plane.hp-118)<.01f&&plane.repairFlash>0&&healthy.hp==healthy.type().hp);
    assert(rival.hp==80&&site.hp==80&&passenger.hp==80&&outside.hp==80);
    run(g,14);
    assert(fabsf(plane.hp-370)<.02f);
    float hp=plane.hp;
    run(g,1);assert(plane.hp==hp);

    // A non-player caller gets a private picture in four-side matches.
    g.players=4;g.load(MapId::Delta);equip(2);
    auto& remote=*g.find(3,HQ);
    assert(!g.seen(remote,2)&&!remote.sight);
    assert(g.callSatellite(2,recon,remote.p).empty()&&g.seen(remote,2)==2);
    assert(!remote.sight&&!g.seen(remote,1)&&!scan.ready&&g.team[2].metal==1750);
    run(g,20);
    assert(!g.seen(remote,2));
    std::cout<<"Satellite eligibility, power, costs, cooldowns, visibility and remote repairs passed\n";
}

static void checkFallout(){
    using namespace riven;
    Game g;g.bots[1]=false;
    V p=g.nav.snap({82,45},Sea);
    auto& edge=g.add(0,Jet,p+V{nukeRadius,0});
    edge.cd=60;
    g.team[0].nuke={NukeStage::Incoming,0,dt,false,p};
    g.step();
    assert(edge.hp==edge.type().hp&&g.fallout.size()==1);
    assert(g.fallout[0].until==g.ticks+900&&dist(g.fallout[0].p,p)==0);
    auto& ship=g.add(1,Boat,p);ship.cd=60;
    auto& site=g.add(0,Mine,p+V{0,-5});
    auto& visitor=g.add(0,Engineer,p+V{0,6});visitor.stance=Stance::Defense;
    auto& shield=g.add(0,ShieldHub,p+V{-19,0});
    auto& protectedUnit=g.add(0,Engineer,p+V{-11,0});
    auto& lift=g.add(1,Ferry,p+V{-7,0});lift.loading=true; // Hold for a destination inside the zone.
    auto& aboard=g.add(1,Tank,p);aboard.carrier=lift.id;
    run(g,1);
    assert(edge.hp==edge.type().hp-10&&ship.hp==ship.type().hp-10);
    assert(lift.hp==lift.type().hp-10&&aboard.hp==aboard.type().hp&&site.hp==site.type().hp);
    assert(protectedUnit.hp==protectedUnit.type().hp&&shield.shield<shield.shieldLimit());
    assert(fabsf(visitor.hp-(visitor.type().hp-9*g.nav.terrain(visitor.p).damage))<.01f);
    edge.p.x+=1;run(g,1);assert(edge.hp==edge.type().hp-10);
    edge.p.x-=1;run(g,1);assert(edge.hp==edge.type().hp-20);

    // Overlapping zones apply only one dose per tick. Their timers keep
    // running on the match clock even when production runs twice as fast.
    g.reset(true);assert(g.fallout.empty());
    g.team[0].nuke={NukeStage::Incoming,0,dt,false,p};
    g.team[1].nuke={NukeStage::Incoming,0,dt,false,p+V{3,0}};
    g.step();
    auto& heavy=g.add(0,Tempest,p);
    run(g,45-dt);
    assert(!g.fallout.empty()&&heavy.hp==heavy.type().hp-449.5f);
    g.step();
    assert(g.fallout.empty()&&heavy.hp==heavy.type().hp-450);
    run(g,1);assert(heavy.hp==heavy.type().hp-450);
    std::cout<<"Fallout entry, shield and stance, exit, overlap, expiry and reset passed\n";
}
