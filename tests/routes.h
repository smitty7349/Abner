#pragma once
#include "route.h"

static void checkRoutes(){
    // A lost ramp cannot silently cancel the destination for passengers
    // still ashore. Cargo already aboard follows the normal combat rules.
    Game g;g.bots[1]=false;
    auto& tank=g.add(0,Tank,{38,98});
    auto& truck=g.add(0,Truck,{56,98});
    auto& ramp=g.add(0,LandingShip,tank.p);
    assert(g.board(tank,ramp).empty()&&g.board(truck,ramp).empty());
    assert(g.deliver(ramp,g.nav.middle,2).empty());
    g.shuttle(ramp);
    assert(tank.carrier==ramp.id&&truck.boarding());
    g.hit(ramp,10000,1);
    assert(!tank.active()&&g.armies[0].lost[Tank]==1);
    assert(truck.waits(g.nav)&&truck.orders.front().beacon==2);
    auto& replacement=g.add(0,Ferry,truck.p);
    g.shuttle(replacement);
    assert(truck.carrier==replacement.id);
    run(g,18);
    assert(g.armies[0].landings==1&&g.beacons[2].owner==0);

    g.reset(false);
    auto& driver=g.add(0,Tank,{40,100});
    auto& factory=g.add(0,Factory,{55,100});
    assert(g.command(driver,{72,100}));
    float closest=100;
    for(int i=0;i<300&&!driver.orders.empty();++i){
        g.step();
        closest=min(closest,dist(driver.p,factory.p));
    }
    assert(driver.orders.empty()&&closest>factory.type().size);

    // Deliberately target the marker. Merely crossing the same road
    // still triggers the field and dedicated sweepers retain area removal.
    auto& eng=g.add(0,Engineer,{44,106});
    V mine{53,106};
    g.pulses.push_back({mine,1,false,true});
    assert(g.command(eng,mine));
    run(g,3);
    assert(g.pulses.empty()&&eng.slowedUntil==0&&eng.orders.empty());

    g.reset(false);
    V beach{44,100},island=g.nav.middle;
    auto& field=g.add(0,Field,{36,107});
    auto& reserve=g.add(0,LandingShip,beach);
    g.add(0,Power,{24,106});g.add(0,Power,{17,106});g.team[0].metal=3000;
    for(int i=0;i<13;++i){
        auto& rider=g.add(0,Truck,beach+V{float(i%4),float(i/4)});
        assert(g.command(rider,island));
    }
    g.economy();
    assert(planLift(g).flights()==2);
    requestLift(g);requestLift(g);
    assert(reserve.fetch&&field.queue.size()==2&&!field.queue.front().loaded);
    assert(g.team[0].metal==3000-spec[Ferry].cost&&planLift(g).shortfall()==0);
    run(g,60);
    assert(g.armies[0].landings==13);

    g.reset(false);
    auto& rider=g.add(0,Tank,beach);
    auto& repeat=g.add(0,Field,{35,107});repeat.repeat=true;
    g.add(1,Field,{160,21});
    auto& loaded=g.add(0,Ferry,beach);loaded.loading=true;
    assert(g.command(rider,island));
    assert(requestLift(g).find("repeat")!=string::npos&&repeat.queue.empty());
    repeat.repeat=false;g.command(repeat,beach);
    assert(requestLift(g).find("rally")!=string::npos&&repeat.queue.empty());
    assert(rider.waits(g.nav));
    RouteChart chart;
    auto count=g.nav.cache.size();
    V from=g.nav.home(0),to=g.nav.home(1);
    auto path=chart.trace(g.nav,Land,from,to);
    assert(path.size()>2&&dist(path.front(),from)<.001f&&dist(path.back(),to)<.001f);
    assert(g.nav.cache.size()==count&&chart.trace(g.nav,Land,beach,island).empty());
    // Fold ranks into the approach when a wide formation reaches a bridge.
    auto& scout=g.add(0,Raider,beach);
    V fold=fitSlot(g,scout,island,g.harbor[0],{0,-1},3,0);
    assert(g.access(Raider,scout.p,fold)==Access::Direct&&dist(fold,island)<10);
    std::cout<<"Mixed approach, obstacle steering, mine clearance, replacement and lift requests passed\n";
}
