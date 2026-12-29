#pragma once
#include "templates.h"
#include <sstream>

static void airliftTests(){
    using namespace riven;
    const auto drop=menuOrder(Field,5);
    assert(menuSlots(Field)==10&&menuSlots(Leviathan)==4&&drop.loaded&&drop.kind==Ferry);
    assert(drop.cost()==500&&drop.power()==8&&drop.seconds()==34);
    assert(menuOrder(Field,1).kind==Ferry&&!menuOrder(Field,1).loaded);
    Game g;g.bots[1]=false;
    auto& t=g.team[0];
    auto& field=g.add(0,Field,{36,107});
    g.economy();
    // One atomic purchase. Payment waits for both costs and can be fully
    // refunded before completion, including after a power interruption.
    assert(!g.enqueue(field,Jet,false,true).empty()&&field.queue.empty());
    assert(g.enqueueBatch({field.id},Ferry,1,true).added==1);
    assert(field.job==Job::Power&&field.built<0&&t.metal==520);
    auto& power=g.add(0,Power,{12,106});t.metal=499;g.economy();
    assert(field.job==Job::Metal&&!t.reserved&&t.metal==499);
    t.metal=500;g.economy();
    assert(g.producing(field)&&t.reserved==8&&!t.metal&&g.queueSeconds(field)==34);
    run(g,9);
    assert(!g.find(0,Ferry)&&field.built>8&&g.queueSeconds(field)<26);
    float saved=field.built;power.progress=.5f;g.economy();
    assert(field.job==Job::Power&&!t.reserved);
    run(g,.5f);
    assert(field.built==saved);power.progress=1;g.economy();
    float balance=t.metal;
    g.cancel(field);
    assert(t.metal==balance+500&&!t.reserved&&field.queue.empty());
    assert(g.enqueue(field,Ferry,false,true).empty());
    run(g,34.2f);
    auto* lift=g.find(0,Ferry);
    assert(lift&&lift->loading&&!lift->hasDrop&&lift->finishedTick>0&&g.cargoCount(*lift)==4);
    assert(t.units==5&&t.load==drain(Field)+8&&!t.reserved);
    assert(g.armies[0].trained[Ferry]==1&&g.armies[0].trained[Tank]==2&&g.armies[0].trained[Truck]==2);
    assert(g.career.trained==5&&g.career.made==g.armies[0].trained&&!g.armies[0].landings);
    for(auto& p:g.all)if(p.k==Tank||p.k==Truck)assert(!p.up()&&p.carrier==lift->id);
    assert(!g.deliver(*lift,g.harbor[0]).empty()&&!lift->hasDrop);
    assert(g.deliver(*lift,g.nav.middle,2).empty());
    g.cancelLift(*lift);
    assert(lift->loading&&!lift->hasDrop&&g.cargoCount(*lift)==4);
    assert(g.deliver(*lift,g.nav.middle,2).empty()&&lift->finishedTick<0);
    run(g,18);
    assert(g.armies[0].landings==4&&!lift->loading&&g.idle(*lift));
    assert(g.beacons[2].owner==0&&g.beacons[2].weight[0]==6&&t.load==drain(Field)+8);
    for(auto& p:g.all)if(p.k==Tank||p.k==Truck)assert(p.up()&&g.nav.island(p.p));

    // An ordinary ferry stays empty. A shared loaded order remembers the
    // first airfield's rally point and pays the entire squad's power.
    g.reset(false);t.metal=2000;
    auto& first=g.add(0,Field,{36,107});
    auto& second=g.add(0,Field,{49,107});
    g.add(0,Power,{12,106});g.economy();
    assert(g.command(first,g.nav.middle,false,0,false,2));
    assert(g.enqueue(first,Ferry).empty()&&g.enqueue(first,Ferry,false,true).empty());
    assert(g.queueSeconds(first)==42);
    g.step();
    assert(first.queue.size()==1&&second.queue.size()==1&&second.queue.front().loaded&&t.reserved==10);
    run(g,9);
    auto* empty=g.find(0,Ferry);
    assert(empty&&!g.cargoCount(*empty)&&!empty->loading);
    run(g,26);
    bool airborne=false;
    for(auto& flight:g.all)if(flight.k==Ferry&&flight.id!=empty->id)
        airborne=flight.hasDrop&&flight.dropBeacon==2&&g.cargoCount(flight)==4;
    assert(airborne&&t.units==6&&t.load==16);
    run(g,18);
    assert(g.armies[0].landings==4&&g.beacons[2].owner==0);

    // A saved airfield template keeps the option. A flight deck cannot
    // purchase these passengers, and water-only routes fail before payment.
    Recipe mix{0,0,0,0,0,2};
    Templates library,read;
    library.batches[recipeIndex(Field)]=mix;
    std::stringstream file;library.write(file);
    assert(read.read(file)&&read.batches[recipeIndex(Field)]==mix);
    g.reset(false);t.metal=3000;
    auto& line=g.add(0,Field,{36,107});
    auto& deck=g.add(0,Leviathan,g.harbor[0]);
    g.add(0,Power,{12,106});g.add(0,Power,{19,111});g.economy();
    Order water{g.harbor[0]},island{g.nav.middle,0,false,2};
    assert(!queueRecipe(g,{deck.id},mix).added&&!g.enqueue(deck,Ferry,false,true).empty());
    assert(!queueRecipe(g,{line.id},mix,&water).added&&line.queue.empty()&&t.metal==3000);
    assert(queueRecipe(g,{line.id},mix,&island).added==2);
    line.repeat=true;
    line.built=drop.seconds();g.step();
    auto* waiting=g.find(0,Ferry);
    assert(waiting&&waiting->wave&&waiting->loading&&!waiting->hasDrop&&line.queue.back().loaded);
    g.economy();
    line.repeat=false;line.built=drop.seconds();g.step();
    assert(g.waves.empty()&&g.sent==2&&waiting->hasDrop&&!waiting->wave);
    g.cancel(line);run(g,18);
    assert(g.armies[0].landings==8&&g.beacons[2].owner==0);
    std::cout<<"Loaded drop cost, cargo, analytics, cancellation, sharing, repeat, rally and wave delivery passed\n";
}
