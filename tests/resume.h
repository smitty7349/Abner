#pragma once
#include "game.h"

static void checkResume(){
    using namespace riven;
    Game g;g.bots[1]=false;
    auto& team=g.team[0];
    auto reset=[&](){
        g.reset(false);
        g.cover.assign(g.cover.size(),{}); // Keep salvage out of the metal balance.
        team.metal=spec[Factory].cost;
    };
    auto assigned=[](const Entity& worker,int id){
        return worker.orders.size()==1&&worker.orders.front().construction&&worker.orders.front().focus==id;
    };
    V location{70,100};
    for(bool manual:{false,true}){
        reset();
        auto& original=g.add(0,Engineer,{68,100});
        assert(g.place(original,Factory,location,true).empty()&&team.metal==0);
        run(g,3);
        int id=g.all.back().id;
        float progress=g.get(id)->progress;
        assert(progress>0&&progress<1);
        if(manual)g.hit(original,10000);
        else assert(g.command(original,{165,100}));
        g.step(); // Resolve losses before taking any new references.

        auto& helper=g.add(0,Engineer,{90,100});
        auto& other=g.add(0,Engineer,{47,100});
        auto& distant=g.add(0,Engineer,{152,104});
        auto& rival=g.add(1,Engineer,{78,96});
        auto& paired=g.add(0,Engineer,{80,108});
        auto& guard=g.add(0,Truck,{84,108});
        assert(g.pairUnits(paired,guard).empty());
        helper.assist=other.assist=false;
        run(g,1);
        auto& site=*g.get(id);
        assert(site.progress==progress&&helper.orders.empty()&&other.orders.empty());
        assert(paired.orders.empty()&&distant.orders.empty()&&rival.orders.empty());

        // Explicit orders still work with assistance off. An idle second
        // engineer must respect that claim while the first is travelling.
        if(manual)assert(g.command(helper,site.p,false,site.id));
        else helper.assist=true;
        other.assist=true;
        run(g,1);
        assert(assigned(helper,id)+assigned(other,id)==1&&site.progress==progress);
        if(manual)assert(assigned(helper,id));
        int replacement=assigned(helper,id)?helper.id:other.id;
        run(g,16);
        assert(site.up()&&site.builder==replacement&&g.idle(helper)&&g.idle(other));
        assert(fabsf(team.metal-team.income*g.time)<.05f);
        assert(std::count_if(g.all.begin(),g.all.end(),[](auto& e){return e.k==Factory;})==1);
    }

    // Both paid sites have a live assignment even before their owner arrives.
    reset();
    team.metal=2*spec[Power].cost;
    auto& owner=g.add(0,Engineer,{46,100});
    auto& spare=g.add(0,Engineer,{104,100});
    V first{70,100},second{84,100};
    assert(g.place(owner,Power,first,true).empty());
    assert(g.place(owner,Power,second,true,true).empty());
    run(g,1);
    assert(spare.orders.empty()&&owner.orders.size()==2);
    for(auto& order:owner.orders){
        auto* site=g.get(order.focus);
        assert(site&&site->builder==owner.id&&site->progress==0);
    }

    // The fixed HQ has no movement queue but actively builds its own reactor.
    g.stationary=true;reset();
    auto& hq=*g.find(0,HQ);
    auto& nearby=g.add(0,Engineer,{42,100});
    V pad{24,106};
    assert(g.place(hq,Power,pad,true).empty()&&hq.orders.empty());
    run(g,1);
    auto& reactor=g.all.back();
    assert(reactor.progress>0&&reactor.builder==hq.id&&nearby.orders.empty());
    std::cout<<"Paid sites resume once after loss or redirection and respect queued builders and HQ work\n";

    // Explicit repair orders work with assistance off, including over water.
    reset();team.metal=0;
    auto& base=*g.find(0,HQ);
    auto& rig=g.add(0,Mine,g.seams[1]);
    auto& worker=g.add(0,Engineer,base.p+V{3,0});
    auto& helper=g.add(0,Engineer,base.p-V{3,0});
    worker.assist=helper.assist=false;
    base.hp-=27;rig.hp-=100;
    assert(base.fixed&&rig.wet&&g.command(worker,base.p,false,base.id));
    assert(g.command(helper,base.p,false,base.id)&&g.command(worker,rig.p,true,rig.id));
    run(g,1);
    assert(fabsf(base.hp-(base.type().hp-9))<.02f&&base.repairFlash>0);
    run(g,1);
    assert(base.hp==base.type().hp&&g.idle(helper));
    assert(worker.orders.size()==1&&worker.orders.front().focus==rig.id&&rig.hp==rig.type().hp-100);
    run(g,6);
    float repaired=rig.hp;
    assert(repaired>rig.type().hp-100&&repaired<rig.type().hp&&rig.repairFlash>0);
    assert(g.command(worker,base.p));
    run(g,1);
    assert(rig.hp==repaired);
    assert(g.command(worker,rig.p,false,rig.id));
    run(g,15);
    assert(rig.hp==rig.type().hp&&g.idle(worker)&&fabsf(team.metal-team.income*g.time)<.05f);
    std::cout<<"Engineer repairs stack in range, finish queued work and stop on redirection without metal costs\n";
}
