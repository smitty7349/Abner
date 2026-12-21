#pragma once
#include "game.h"

static void checkRollouts(){
    using namespace riven;
    static_assert(maxOrders==24&&maxBuilderOrders==128&&maxLayout==100);
    auto reactors=[](V start,int cols){
        vector<PlannedSite> sites;
        for(int i=0;i<50;++i)
            sites.push_back({Power,start+V{4.f*(i%cols),4.f*(i/cols)}});
        return sites;
    };
    const auto first=buildingGrid(Power,50,{78,100},false);
    const auto second=reactors({132,102},10);
    Game g;g.bots[1]=false;
    {
        auto& mech=*g.find(0,HQ);
        auto& tank=g.add(0,Tank,{44,106});
        for(int i=0;i<maxOrders;++i)assert(g.command(tank,{50,100},true));
        assert(!g.command(tank,{46,110},true)&&tank.orders.size()==maxOrders);

        // A single stamp has its own limit, even on an empty builder.
        auto full=first;
        full.insert(full.end(),second.begin(),second.end());
        V extra{42,106};
        assert(g.checkSite(mech,Power,extra).empty());
        full.push_back({Power,extra});
        assert(!g.stamp(mech,full,false).empty()&&!g.stamp(mech,full,true).empty());
        assert(mech.orders.empty());
        full.pop_back();
        assert(g.stamp(mech,full,true).empty()&&mech.orders.size()==maxLayout);
        for(int i=maxLayout;i<maxBuilderOrders-1;++i)assert(g.command(mech,{44,100},true));
        assert(!g.command(mech,{44,106},true,0,true)); // Patrol needs two slots.
        assert(mech.orders.size()==maxBuilderOrders-1);
        assert(g.place(mech,Power,extra,true).empty()&&mech.orders.size()==maxBuilderOrders);
        V overflow{52,106};
        auto before=g.all.size();
        float metal=g.team[0].metal;
        assert(g.checkSite(mech,Power,overflow).empty());
        assert(!g.stamp(mech,{{Power,overflow}},true).empty()&&!g.place(mech,Power,overflow,true).empty());
        assert(!g.command(mech,overflow,true)&&mech.orders.size()==maxBuilderOrders);
        assert(g.all.size()==before&&g.team[0].metal==metal);
    }

    auto obstructed=first;
    auto& builder=g.add(0,Engineer,{62,88});
    assert(!g.stamp(builder,obstructed,false).empty());
    g.reset(true);
    auto& fitting=g.add(0,Engineer,{62,88});
    g.add(0,Power,first[0].p);
    assert(!g.stamp(fitting,obstructed,false).empty());
    assert(fitNearby(g,fitting,obstructed)==1&&sq(obstructed[0].p-first[0].p)>0);
    assert(g.stamp(fitting,obstructed,false).empty()&&fitting.orders.empty());
    for(size_t i=1;i<first.size();++i)assert(sq(obstructed[i].p-first[i].p)==0);

    // Reserve all fifty footprints, then let the first two funding decisions
    // happen separately. Only the active step creates a building.
    g.reset(true);
    g.cover.assign(g.cover.size(),{});
    auto& worker=g.add(0,Engineer,{61,88});
    auto& team=g.team[0];
    team.metal=0;
    auto before=g.all.size();
    assert(g.stamp(worker,first,false).empty()&&worker.orders.empty());
    assert(g.stamp(worker,first,true).empty()&&worker.orders.size()==50);
    for(int i=0;i<100;++i)g.step();
    assert(g.all.size()==before&&!g.idle(worker)&&worker.orders.front().planned==Power);
    team.metal=spec[Power].cost;
    g.step();
    assert(g.all.size()==before+1&&fabsf(team.metal-dt*team.income)<.01f);
    assert(worker.orders.front().focus==g.all.back().id&&worker.orders[1].planned==Power);
    for(int i=0;i<200;++i)g.step();
    assert(g.all.size()==before+1&&g.all.back().up()&&worker.orders.size()==49&&!g.idle(worker));
    team.metal=49*spec[Power].cost;
    for(int i=0;i<9000&&!worker.orders.empty();++i)g.step();
    assert(worker.orders.empty()&&g.idle(worker)&&worker.finishedTick==g.ticks);
    assert(g.all.size()==before+50&&team.cap==supply(HQ)+50*supply(Power));
    for(size_t i=0;i<first.size();++i){
        auto& site=g.all[before+i];
        assert(site.k==Power&&site.up()&&sq(site.p-first[i].p)==0);
    }
    std::cout<<"Builder capacity, atomic layout limits and 50 funded reactors passed\n";
}
