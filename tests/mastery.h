#pragma once
#include "../src/checkpoint.h"
#include "../src/commander.h"
#include "../src/strategy.h"

static void checkMastery(){
    using namespace riven;
    StrategicDesk desk;Commander profile;
    for(int kit=1;kit<=7;++kit){
        assert(string(masteryPerk(kit)).size()<75);
        auto& count=profile.mastery[desk.focus[kit]];
        count=4;assert(desk.rank(profile,kit)==0);
        count=5;assert(desk.rank(profile,kit)==1);
        count=25;assert(desk.rank(profile,kit)==5);
        count=70;assert(desk.rank(profile,kit)==10);
    }
    Game g;
    auto trigger=[&](int kit,int rank,int seconds){
        g.ticks=seconds*ticksPerSecond;g.time=g.ticks*dt;
        masteryStep(g,kit,rank);
    };
    auto home=g.nav.home(0);
    float bank=g.team[0].metal;
    auto& crawler=g.add(0,Salvager,home);
    g.add(0,Salvager,home).wing=1;
    g.add(1,Salvager,home);
    trigger(0,10,15);trigger(1,0,15);trigger(1,1,14);
    crawler.disabledUntil=16*ticksPerSecond;trigger(1,1,15);
    assert(g.team[0].metal==bank);
    trigger(1,1,30);assert(g.team[0].metal==bank+7);
    g.add(0,Salvager,home);
    trigger(1,10,45);assert(g.team[0].metal==bank+32&&g.team[1].metal==bank);
    g.bots[0]=true;trigger(1,10,60);g.bots[0]=false;
    g.practice=true;trigger(1,10,75);g.practice=false;
    g.winner=0;trigger(1,10,90);
    assert(g.team[0].metal==bank+32);
    g.reset(false);
    assert(g.team[0].metal==bank);
    auto& site=g.add(0,Factory,home);
    auto& distant=g.add(0,Factory,g.nav.home(1));
    auto& foe=g.add(1,Factory,home);
    auto& incomplete=g.add(0,Depot,home);incomplete.progress=.4f;
    site.hp=distant.hp=foe.hp=incomplete.hp=100;
    g.add(0,Engineer,home);g.add(0,Engineer,home);
    trigger(2,5,5);
    assert(site.hp==116&&distant.hp==100&&foe.hp==100&&incomplete.hp==100);
    auto& ship=g.add(0,Boat,g.harbor[0]);
    ship.hp=100;trigger(3,5,6);assert(ship.hp==100);
    ship.moving=true;trigger(3,5,9);assert(ship.hp==107);
    auto& jet=g.add(0,Jet,home);
    auto& enemy=g.add(1,Jet,home);
    auto& siegeGun=g.add(0,Arty,home);siegeGun.experimental=true;
    jet.cd=enemy.cd=siegeGun.cd=2;
    trigger(4,10,10);assert(fabsf(jet.cd-1.8f)<.001f&&enemy.cd==2&&siegeGun.cd==2);
    jet.returning=true;trigger(4,10,11);assert(fabsf(jet.cd-1.8f)<.001f);
    siegeGun.moving=true;trigger(6,10,12);assert(siegeGun.cd==2);
    siegeGun.moving=false;trigger(6,10,13);assert(fabsf(siegeGun.cd-1.7f)<.001f);
    auto& guard=g.add(0,Tank,g.beacons[0].p);
    trigger(7,10,24);
    assert(guard.guardUntil==30*ticksPerSecond&&!jet.guardUntil&&!enemy.guardUntil);
    guard.guardUntil=100*ticksPerSecond;trigger(7,1,36);assert(guard.guardUntil==100*ticksPerSecond);
    g.reset(false);
    // Scout only at a friendly location and let the regular sensor model
    // enforce jamming, power and the minimum active Core tier.
    V at{94,60};
    auto& scout=g.add(0,Raider,at);scout.p=at;
    auto& bomber=g.add(1,Bomber,at+V{27,0});
    auto& jammer=g.add(1,Jammer,bomber.p);jammer.p=bomber.p;
    auto& core=g.add(0,Core,home);g.economy();
    auto& pass=g.team[0].satellites[int(Satellite::Recon)];
    trigger(5,10,15);assert(!pass.until);
    core.tier=2;g.economy();trigger(5,10,30);assert(!pass.until);
    g.add(0,Power,home);g.economy();trigger(5,10,45);
    assert(pass.until==75*ticksPerSecond&&!dist(pass.p,at)&&g.team[0].metal==bank);
    assert(!g.seen(bomber,0));
    jammer.disabledUntil=g.ticks+2;g.scan();assert(g.seen(bomber,0)==2);
    scout.p=home;trigger(5,10,60);assert(!dist(pass.p,at)&&pass.until==75*ticksPerSecond);
    std::cout<<"Seven scenario masteries, ranks, human control, power and jamming passed\n";
}
