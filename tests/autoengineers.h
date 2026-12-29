#pragma once
#include "templates.h"

static void checkAutoEngineers(){
    using namespace riven;
    Game g;g.bots[1]=false;
    auto& team=g.team[0];
    auto reset=[&](){
        g.reset(false);
        g.cover.assign(g.cover.size(),{}); // No movement salvage in payment checks.
        team.metal=0;
    };
    const auto plan=locateLayout(presetBase(0),{78,100});
    reset();
    auto& lead=g.add(0,Engineer,{72,92});
    auto& helper=g.add(0,Engineer,{84,96});
    helper.assist=false;
    auto before=g.all.size();
    assert(g.stamp(lead,plan,false,true).empty()&&lead.orders.empty());
    assert(g.stamp(lead,plan,true,true).empty()&&lead.orders.size()==4&&team.metal==0);
    run(g,1);
    assert(helper.orders.empty()&&lead.orders.size()==4&&g.all.size()==before);
    helper.assist=true;
    run(g,1);
    assert(lead.orders.size()==3&&helper.orders.size()==1&&g.all.size()==before);
    assert(lead.orders.front().autoBuild&&sq(lead.orders.front().p-plan[0].p)==0);
    auto& borrowed=helper.orders.front();
    assert(borrowed.autoBuild&&borrowed.planned==Power&&sq(borrowed.p-plan[0].p)>0);
    V reserved=borrowed.p;
    assert(!g.checkSite(lead,Power,reserved).empty());

    // Fund one start, then the remaining three. Each footprint is paid once,
    // regardless of which worker receives the next site.
    team.metal=spec[Power].cost;
    g.step();
    assert(g.all.size()==before+1&&fabsf(team.metal-team.income*dt)<.01f);
    team.metal+=3*spec[Power].cost;
    run(g,50);
    assert(g.idle(lead)&&g.idle(helper)&&g.all.size()==before+4);
    assert(fabsf(team.metal-team.income*(50+dt))<.05f);
    assert(team.cap==supply(HQ)+4*supply(Power));
    for(auto& s:plan)assert(std::count_if(g.all.begin(),g.all.end(),[&](auto& e){
        return e.up()&&e.k==Power&&sq(e.p-s.p)==0;
    })==1);
    assert(std::any_of(g.all.begin(),g.all.end(),[&](auto& e){return e.k==Power&&e.builder==helper.id;}));

    // A busy helper finishes its own route first. A paired leader, a remote
    // worker and the other side's worker must never take over these orders.
    reset();
    auto& source=g.add(0,Engineer,{72,92});
    auto& busy=g.add(0,Engineer,{72,110});
    auto& far=g.add(0,Engineer,{170,106});
    auto& enemy=g.add(1,Engineer,{92,98});
    auto& paired=g.add(0,Engineer,{65,94});
    auto& guard=g.add(0,Truck,{62,94});
    assert(g.pairUnits(paired,guard).empty()&&paired.partner&&!paired.escort);
    assert(g.command(busy,{84,110})&&g.stamp(source,plan,true,true).empty());
    g.step();
    assert(source.orders.size()==4&&busy.orders.size()==1&&!busy.orders.front().autoBuild);
    run(g,5);
    assert(source.orders.size()==3&&busy.orders.size()==1&&busy.orders.front().autoBuild);
    assert(paired.orders.empty()&&far.orders.empty()&&enemy.orders.empty());

    // Ordinary stamped layouts stay with the original engineer.
    reset();
    auto& manual=g.add(0,Engineer,{72,92});
    auto& freeWorker=g.add(0,Engineer,{84,96});
    assert(g.stamp(manual,plan,true).empty());
    run(g,1);
    assert(manual.orders.size()==plan.size()&&freeWorker.orders.empty());
    for(auto& order:manual.orders)assert(!order.autoBuild);

    // Auto plans may reserve exact deposits on either land or open water.
    // A near miss cannot silently snap, or reserve the valid prefix.
    reset();
    auto& miner=g.add(0,Engineer,g.seams[0]);
    auto& offshore=g.add(0,Engineer,g.seams[1]);
    Layout mines={{Mine,g.seams[0]},{Mine,g.seams[1]}};
    assert(!g.stamp(*g.find(0,HQ),plan,true,true).empty());
    assert(!g.stamp(miner,mines,true).empty());
    auto bad=mines;bad[1].p.x+=1;
    assert(!g.stamp(miner,bad,true,true).empty()&&miner.orders.empty());
    assert(g.stamp(miner,mines,true,true).empty());
    run(g,1);
    assert(miner.orders.size()==1&&offshore.orders.size()==1);
    assert(sq(offshore.orders.front().p-g.seams[1])==0&&!g.find(0,Mine,false));
    team.metal=2*spec[Mine].cost;
    run(g,10);
    assert(g.idle(miner)&&g.idle(offshore));
    assert(team.income==12); // HQ, land extractor and offshore rig.
    std::cout<<"Automatic engineers preserve manual work, exact deposits, payments and reservations\n";
}
