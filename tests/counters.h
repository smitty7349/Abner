#pragma once
#include "game.h"

static void checkCounters(){
    using namespace riven;
    Game g;
    V land{38,98},water{44,68};
    auto check=[&](const Entity& target,Kind kind){
        auto hint=g.counters(target);
        assert(hint.size()<=70&&hint.find(spec[kind].name)!=string::npos);
        Entity counter{-1,target.side?0:1,kind,target.p,0,spec[kind].hp};
        assert(g.canHit(counter,target));
        float multiplier=strikeDamage(counter,target)/counter.type().damage;
        if(hint.find("70%")!=string::npos)assert(fabsf(multiplier-1.7f)<.001f);
        if(hint.find("55%")!=string::npos)assert(fabsf(multiplier-1.55f)<.001f);
        if(hint.find("40%")!=string::npos)
            assert(salvoScale(target.k,g.targetClass(counter),false)==.4f);
    };
    auto enemy=[&](Kind kind,V position)->Entity&{
        auto& e=g.add(1,kind,position);
        e.sight=2;
        return e;
    };

    // Identify units only on visual contact, including in a four-side match.
    auto& tank=enemy(Tank,land);
    auto& ally=g.add(0,Tank,land);
    check(ally,Gunship);
    assert(g.counters(tank)==g.counters(ally));
    tank.sight=1;assert(g.counters(tank).empty());
    tank.sight=0;assert(g.counters(tank).empty());
    g.players=4;
    auto& rival=g.add(3,Truck,land);
    rival.sight=2;rival.contacts[0]=1;
    assert(g.counters(rival).empty());
    rival.contacts[0]=2;check(rival,Tank);
    rival.carrier=42;assert(g.counters(rival).empty());
    g.reset(false);

    auto& scout=enemy(Raider,land);
    check(scout,Tank);scout.p=water;check(scout,Boat);
    auto& shield=enemy(ShieldPack,water);
    check(shield,Boat);shield.p=land;check(shield,Tank);
    auto& artillery=enemy(Arty,land);
    check(artillery,Gunship);check(artillery,Raider);
    check(enemy(Engineer,water),Gunship);
    check(enemy(Boat,water),Gunship);
    check(enemy(Sub,water),Boat);
    for(Kind k:{Cruiser,Ship})check(enemy(k,water),Sub);
    for(Kind k:{Ferry,Gunship,Bomber})check(enemy(k,land),Jet);
    auto& jet=enemy(Jet,land);
    check(jet,Truck);jet.p=water;check(jet,Cruiser);
    auto& hq=*g.find(0,HQ);
    check(hq,Gunship);hq.fixed=true;check(hq,Arty);
    check(enemy(Mine,land),Raider);
    check(enemy(Power,land),Bomber);
    for(Kind k:{Factory,Field,Core,Radar,Jammer,Depot,Turret,Flak,ShieldHub})
        check(enemy(k,land),Arty);
    for(Kind k:{Mine,Yard,Radar,Jammer,Depot,Turret,Flak})check(enemy(k,water),Ship);
    check(enemy(Behemoth,land),Gunship);
    auto& tempest=enemy(Tempest,water);
    check(tempest,Cruiser);tempest.p=land;check(tempest,Truck);
    auto& flagshipUnit=enemy(Leviathan,land);
    check(flagshipUnit,Gunship);flagshipUnit.p=water;check(flagshipUnit,Sub);

    // Give the two units equal time to defeat each other at 40% air damage.
    // The forecast must apply that factor on either side of the comparison.
    g.reset(false);
    auto& ship=g.add(0,Leviathan,water);
    auto& plane=enemy(Gunship,water);
    float airOutput=.4f*strikeDamage(ship,plane)/ship.type().delay;
    float seaOutput=strikeDamage(plane,ship)/plane.type().delay;
    ship.hp=plane.hp*seaOutput*g.nav.terrain(ship.p).damage/airOutput;
    assert(g.estimate({ship.id},plane).chance==50);
    ship.side=1;ship.sight=2;plane.side=0;
    assert(g.estimate({plane.id},ship).chance==50);
}
