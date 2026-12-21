#pragma once
#include "game.h"

static void checkBuildRelief(){
    using namespace riven;
    Game g;
    g.stationary=true;
    auto reset=[&](){
        g.reset(false);
        g.bots[1]=false;
        g.cover.assign(g.cover.size(),{}); // Keep movement salvage out of the cost checks.
        g.team[0].metal=0;
    };
    auto& team=g.team[0];
    const V first{70,100},next{84,100};
    const vector<PlannedSite> plan{{Power,first},{Power,next}};
    auto oneReplacement=[&](){
        auto& hq=*g.find(0,HQ);
        assert(hq.queue.size()==1&&hq.queue.front().kind==Engineer&&hq.queue.front().replacement);
    };

    // A distant, available engineer takes an unpaid job ahead of a new hire.
    reset();
    auto& lead=g.add(0,Engineer,first);
    g.add(0,Engineer,{64,96}).assist=false;
    auto& paired=g.add(0,Engineer,{74,94});
    auto& guard=g.add(0,Truck,{76,94});
    assert(g.pairUnits(paired,guard).empty());
    int spare=g.add(0,Engineer,{170,106}).id;
    assert(g.stamp(lead,{{Power,first}},true,true).empty());
    g.hit(lead,10000);
    run(g,2);
    assert(g.get(spare));
    auto& route=g.get(spare)->orders;
    assert(route.size()==1&&route.front().autoBuild&&route.front().planned==Power&&sq(route.front().p-first)==0);
    assert(g.find(0,HQ)->queue.empty()&&g.buildReserve.empty());
    team.metal=spec[Power].cost;
    run(g,45);
    assert(g.find(0,Power)&&g.find(0,Power)->builder==spare&&!g.armies[0].trained[Engineer]);

    // Queue one recruit through both shortages. Cancel it to end the retries
    // and release every reserved footprint, even after funds recover.
    reset();
    int tank=g.add(0,Tank,{32,100}).id;
    g.add(0,Tank,{36,100});g.add(0,Tank,{40,100});
    auto& worker=g.add(0,Engineer,first);
    int observer=g.add(0,Engineer,{44,100}).id;
    g.get(observer)->assist=false;
    assert(g.stamp(worker,plan,true,true).empty());
    g.hit(worker,10000);
    run(g,2);
    oneReplacement();
    assert(g.find(0,HQ)->job==Job::Power&&g.buildReserve.size()==plan.size());
    V point=next;
    assert(!g.checkSite(*g.get(observer),Power,point,true).empty());
    g.hit(*g.get(tank),10000);
    run(g,2);
    oneReplacement();
    assert(g.find(0,HQ)->job==Job::Metal&&!g.armies[0].trained[Engineer]);
    g.cancel(*g.find(0,HQ));
    team.metal=1000;
    run(g,12);
    assert(g.buildReserve.empty()&&g.find(0,HQ)->queue.empty()&&!g.armies[0].trained[Engineer]);
    assert(g.checkSite(*g.get(observer),Power,point,true).empty());

    // Lose the lead mid-build and the first replacement en route. The paid
    // site keeps its identity and progress, the second site stays unpaid.
    reset();
    auto& original=g.add(0,Engineer,first);
    team.metal=2*spec[Power].cost+2*spec[Engineer].cost;
    auto* hq=g.find(0,HQ);
    hq->repeat=true;
    assert(g.command(*hq,{150,20}));
    assert(g.stamp(original,plan,true,true).empty());
    run(g,2);
    auto* site=g.find(0,Power,false);
    assert(site&&site->progress>0&&site->progress<1);
    int paid=site->id;
    float progress=site->progress;
    g.hit(original,10000);
    run(g,2);
    oneReplacement();
    assert(team.reserved==drain(Engineer)&&g.find(0,HQ)->job==Job::Running);
    run(g,spec[Engineer].seconds);
    auto* relief=g.find(0,Engineer);
    assert(relief&&!relief->orders.empty()&&relief->orders.front().focus==paid);
    assert(g.get(paid)->progress==progress&&g.find(0,HQ)->queue.empty());
    g.hit(*relief,10000);
    run(g,60);
    assert(g.armies[0].trained[Engineer]==2&&g.buildReserve.empty()&&g.find(0,HQ)->queue.empty());
    assert(g.find(0,Engineer)&&g.get(paid)&&g.get(paid)->up()&&g.get(paid)->builder==g.find(0,Engineer)->id);
    for(auto& job:plan)assert(std::count_if(g.all.begin(),g.all.end(),[&](auto& e){
        return !e.side&&e.k==job.k&&e.up()&&sq(e.p-job.p)==0;
    })==1);
    assert(fabsf(team.metal-team.income*g.time)<.1f);

    // A newly freed worker beats the pending hire. Refund exactly the hire,
    // leaving a subsequent player order and its ordinary production cost.
    reset();
    team.metal=1000;
    auto& lost=g.add(0,Engineer,first);
    assert(g.stamp(lost,plan,true,true).empty());
    g.hit(lost,10000);run(g,1);
    oneReplacement();
    hq=g.find(0,HQ);assert(hq->built>0);
    assert(g.enqueue(*hq,Engineer).empty());
    spare=g.add(0,Engineer,{162,100}).id;
    g.step();
    assert(g.buildReserve.empty()&&g.get(spare)->orders.size()==2);
    assert(hq->queue.size()==1&&!hq->queue.front().replacement);
    assert(fabsf(team.metal-(1000+team.income*g.time-spec[Engineer].cost))<.1f);

    // Scrapping the last unfinished foundation cancels the outstanding relief.
    reset();
    team.metal=1000;
    auto& founder=g.add(0,Engineer,first);
    assert(g.stamp(founder,{{Power,first}},true,true).empty());
    run(g,1);g.hit(founder,10000);run(g,1);oneReplacement();
    auto* paidSite=g.find(0,Power,false);
    assert(paidSite&&paidSite->progress<1);
    g.cancelSite(*paidSite);run(g,10);
    assert(!g.find(0,Power,false)&&g.buildReserve.empty()&&!g.find(0,Engineer));
    assert(g.find(0,HQ)->queue.empty());

    // Right-clicking a waiting footprint assigns just that site to one worker.
    reset();
    auto& selected=g.add(0,Engineer,first);
    assert(g.stamp(selected,plan,true,true).empty());
    g.hit(selected,10000);run(g,1);oneReplacement();
    auto& chosen=g.add(0,Engineer,next);chosen.assist=false;
    assert(g.takeWaitingSite(chosen,next)&&!chosen.orders.front().autoBuild);
    assert(!g.takeWaitingSite(chosen,next)&&g.buildReserve.size()==1);
    assert(g.takeWaitingSite(chosen,first)&&g.buildReserve.empty()&&chosen.orders.size()==2);
    assert(g.find(0,HQ)->queue.empty());

    // A solo task, a practice order and an opposing army each stay isolated.
    for(int mode:{0,1,2}){
        reset();
        int side=mode==2?1:0;
        g.practice=mode==1;
        g.bots[1]=side==1;g.team[1].think=1000;
        auto& builder=g.add(side,Engineer,first);
        assert(g.stamp(builder,plan,true,mode!=0).empty());
        g.hit(builder,10000);
        run(g,2);
        assert(g.buildReserve.empty()&&g.find(0,HQ)->queue.empty()&&g.find(1,HQ)->queue.empty());
    }
    std::cout<<"Builder relief, shortages, cancellation, repeated losses and exact site costs passed\n";
}
