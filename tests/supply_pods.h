#pragma once
#include "game.h"

static void checkSupplyPods(){
    using namespace riven;
    Game g;
    auto& drops=g.space.drops;
    g.bots[1]=false;
    g.ticks=SupplyDrops::first-1;
    g.step();
    assert(drops.pods.empty()); // Sessions must opt in.
    g.reset(false);
    drops.enabled=true;
    g.ticks=SupplyDrops::first-2;
    g.step();
    assert(drops.pods.empty()&&drops.next(g.ticks)==1);
    g.step();
    assert(drops.pods.size()==4&&drops.next(g.ticks)==SupplyDrops::interval);
    {
        auto found=std::find_if(drops.pods.begin(),drops.pods.end(),[](const auto& p){return p.cargo==Tank;});
        assert(found!=drops.pods.end());
        auto& pod=*found;
        g.add(0,Engineer,pod.p);
        g.step();
        assert(pod.claimed&&g.find(0,Tank)&&dist(g.find(0,Tank)->p,pod.p)<=SupplyDrops::radius);
        assert(g.team[0].units==2&&g.team[0].load==drain(Engineer)+drain(Tank));
        assert(!g.armies[0].trained[Tank]&&!g.career.trained&&!g.career.made[Tank]);
        g.step();
        assert(g.team[0].units==2); // Remaining in the circle cannot duplicate the tank.
    }

    // Each wave replaces old pods. Every start gets the same travel distances and cargo.
    for(int i=0;i<mapCount;++i)for(int seed:{0,7429}){
        const auto& nav=g.nav;
        g.nav.load(MapId(i),seed);
        auto mode=nav.frontier()?MatchMode::Frontier:MatchMode::Classic;
        auto settings=defaultMatches()[int(mode)];
        g.players=nav.frontier()?(seed?3:4):2;
        settings.outposts=nav.frontier()?(seed?10:20):5;
        g.reset(mode,settings);
        assert(!drops.enabled&&drops.pods.empty());
        drops.enabled=true;
        g.ticks=SupplyDrops::first;
        for(Kind reinforcement:{Tank,Boat,Truck,Raider}){
            drops.step(g);
            assert(int(drops.pods.size())==2*g.players);
            for(const auto& pod:drops.pods)for(const auto& other:drops.pods)
                if(&pod!=&other)assert(dist(pod.p,other.p)>2*SupplyDrops::radius);
            for(Kind cargo:{MeshCount,reinforcement}){
                auto first=std::find_if(drops.pods.begin(),drops.pods.end(),[&](const auto& p){return p.cargo==cargo;});
                assert(first!=drops.pods.end());
                for(int s=0;s<g.players;++s){
                    V point=nav.mirror(first->p,s);
                    assert(std::any_of(drops.pods.begin(),drops.pods.end(),[&](const auto& p){
                        return p.cargo==cargo&&!p.claimed&&dist(p.p,point)<.01f;
                    }));
                    if(cargo!=MeshCount)assert(nav.ok(nav.cell(point),spec[cargo].domain));
                    if(cargo!=Boat)assert(g.access(Tank,nav.home(s),point)==Access::Direct);
                    for(int n=0;n<g.players;++n)assert(dist(point,nav.home(n))>=24);
                    for(auto ore:g.seams)assert(dist(point,ore)>=7);
                    for(const auto& post:g.beacons)assert(dist(point,post.p)>=15);
                }
            }
            drops.pods.front().claimed=true;
            g.ticks+=SupplyDrops::interval;
        }
    }

    g.nav.load(MapId::Sound);
    auto fresh=[&](){
        g.reset(false);
        drops.enabled=true;
        g.ticks=SupplyDrops::first+1;
    };
    auto collect=[&](){g.economy();drops.step(g);++g.ticks;};
    g.stationary=true;
    fresh();
    V p=g.nav.home(0);
    drops.pods={{p}};
    auto& flight=g.add(0,Ferry,p);
    g.add(0,Tank,p).carrier=flight.id;
    auto& scout=g.add(0,Engineer,p);
    scout.reboot=1;
    collect();
    assert(!drops.pods[0].claimed); // Fixed HQ, aircraft, passenger and rebooting engineer.
    scout.reboot=0;
    auto& rival=g.add(1,Tank,p);
    float before=g.team[1].metal;
    collect();
    assert(drops.pods[0].contested&&!drops.pods[0].claimed&&g.team[1].metal==before);
    scout.p.x+=SupplyDrops::radius+1;
    collect();collect();
    assert(drops.pods[0].claimed&&g.team[1].metal==before+SupplyDrops::metal);
    assert(rival.up()&&g.team[0].metal==g.rules.metal);

    // The grid can support either tank but not both while a paid engineer is training.
    fresh();
    V a{45,98},b{65,98};
    drops.pods={{a,Tank},{b,Tank}};
    g.add(0,Engineer,a);g.add(0,Engineer,b);
    auto& hq=*g.find(0,HQ);
    g.economy();
    assert(g.enqueue(hq,Engineer).empty()&&g.team[0].freePower()==3);
    before=g.team[0].metal;
    collect();collect();
    assert(drops.pods[0].claimed&&drops.pods[1].claimed);
    assert(g.find(0,Tank)&&g.team[0].units==3&&g.team[0].metal==before+SupplyDrops::metal);
    assert(g.producing(hq)&&g.team[0].reserved==1&&g.team[0].freePower()==1);

    // Even if a base grew over the drop, the reward stays on this side of the strait.
    fresh();
    drops.pods={{a,Tank}};
    g.add(0,Factory,a);
    g.add(0,Engineer,a+V{4,0});
    collect();
    assert(drops.pods[0].claimed&&!g.find(0,Tank)&&g.team[0].metal==g.rules.metal+SupplyDrops::metal);

    fresh();
    V sea=g.nav.snap({58,59},Sea);
    drops.pods={{sea,Boat}};
    g.add(1,Sub,sea);
    collect();
    auto* boat=g.find(1,Boat);
    assert(boat&&g.nav.ok(g.nav.cell(boat->p),Sea)&&dist(boat->p,sea)<=SupplyDrops::radius);
    assert(drops.pods[0].claimed&&!g.armies[1].trained[Boat]);

    // A small detachment can collect without overriding the main force.
    fresh();
    auto& runner=g.add(1,Raider,a);
    auto& partner=g.add(1,Raider,a+V{-3,0});
    auto& worker=g.add(1,Engineer,a);
    g.add(1,Tank,a);
    g.economy();
    drops.pods={{b}};
    g.difficulty=Difficulty::Easy;
    drops.scout(g,1);
    assert(runner.orders.empty()&&partner.orders.empty());
    g.difficulty=Difficulty::Medium;
    drops.scout(g,1);
    assert(!runner.orders.empty()&&partner.orders.empty()&&worker.orders.empty());
    for(int i=0;i<100&&!drops.pods.front().claimed;++i)g.step();
    assert(drops.pods.front().claimed&&g.team[1].metal>=g.rules.metal+SupplyDrops::metal);
    std::cout<<"Supply pods passed, 25 maps x 2 seeds x 4 waves, shared pickups, power, terrain and AI scout\n";
}
