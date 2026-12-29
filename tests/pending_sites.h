#pragma once
#include "game.h"

static void checkPendingSites(){
    using namespace riven;
    Game g;g.bots[1]=false;
    auto& team=g.team[0];
    auto reset=[&](bool fixed){
        g.stationary=fixed;g.reset(false);
        g.cover.assign(g.cover.size(),{}); // Isolate income from movement salvage.
        team.metal=0;
    };

    // A manual click reserves the snapped footprint. A second click appends
    // without Shift, and the first payment waits for the last bit of income.
    reset(false);
    auto& worker=g.add(0,Engineer,{35,96});
    V pad{34.4f,100},next{42,100},bad{0,0};
    auto count=g.all.size();
    team.metal=spec[Power].cost-team.income;
    assert(g.place(worker,Power,pad,false).empty()&&worker.orders.empty());
    assert(!g.place(worker,Power,bad,true).empty()&&worker.orders.empty());
    assert(g.place(worker,Power,pad,true).empty()&&pad.x==34&&pad.z==100);
    assert(g.place(worker,Depot,next,true).empty()&&worker.orders.size()==2);
    assert(worker.orders.front().planned==Power&&worker.orders.back().planned==Depot);
    assert(!g.place(*g.find(0,HQ),Power,pad,true).empty());
    run(g,.5f);
    assert(!g.idle(worker)&&g.all.size()==count&&fabsf(team.metal-spec[Power].cost+team.income*.5f)<.01f);
    run(g,1);
    auto* reactor=g.find(0,Power,false);
    assert(reactor&&reactor->builder==worker.id&&sq(reactor->p-pad)==0);
    assert(worker.orders.front().focus==reactor->id&&fabsf(team.metal-team.income*.5f)<.01f);
    team.metal+=spec[Depot].cost;
    run(g,25);
    assert(g.find(0,Power)&&g.find(0,Depot)&&g.idle(worker)&&g.all.size()==count+2);
    assert(fabsf(team.metal-team.income*25.5f)<.05f);

    // A lost worker frees a deposit. The walking HQ must still reach it.
    reset(false);
    auto& mech=*g.find(0,HQ);
    auto& miner=g.add(0,Engineer,g.seams.front());
    V deposit=g.seams.front()+V{1,0};
    assert(g.place(miner,Mine,deposit,true).empty()&&sq(deposit-g.seams.front())==0);
    g.hit(miner,10000);
    assert(g.place(mech,Mine,deposit,true).empty());
    team.metal=spec[Mine].cost;
    g.step();
    assert(!g.find(0,Mine,false)&&team.metal>=spec[Mine].cost);
    run(g,12);
    auto* mine=g.find(0,Mine);
    assert(mine&&mine->builder==mech.id&&sq(mine->p-deposit)==0);

    // Fixed HQ construction has one slot and can run alongside training.
    reset(true);
    auto& hq=*g.find(0,HQ);
    auto& spare=g.add(0,Engineer,{42,100});
    pad={24,106};next={40,100};
    team.metal=spec[Engineer].cost;
    assert(g.place(hq,Power,next,false).empty()&&g.place(hq,Power,pad,true).empty());
    assert(!g.place(hq,Power,next,true).empty()&&!g.place(spare,Power,pad,false).empty());
    hq.orders.clear();
    assert(g.place(spare,Power,pad,false).empty()&&team.metal==spec[Engineer].cost);
    assert(g.place(hq,Power,pad,true).empty()&&g.enqueue(hq,Engineer).empty());
    run(g,1);
    assert(hq.built>0&&!g.find(0,Power,false)&&fabsf(team.metal-team.income)<.01f);
    team.metal+=spec[Power].cost;
    run(g,1);
    reactor=g.find(0,Power,false);
    assert(reactor&&reactor->builder==hq.id&&reactor->progress>0&&hq.built>1);
    run(g,10);
    assert(g.find(0,Power)&&team.units==2&&hq.queue.empty()&&g.place(hq,Power,next,false).empty());
    assert(fabsf(team.metal-team.income*12)<.05f);

    // Only friendly builders respect a reservation. If a rival claims it
    // first, release the slot without charging even when funds have arrived.
    assert(g.place(hq,Power,next,true).empty());
    auto& rival=g.add(1,Engineer,next);
    assert(g.place(rival,Power,next,true).empty());
    team.metal=spec[Power].cost;
    g.step();
    assert(hq.orders.empty()&&g.blockedSites==1&&team.metal>=spec[Power].cost);
    std::cout<<"Manual sites wait for income, preserve reservations and share HQ time with training\n";
}
