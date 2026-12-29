#pragma once
#include "game.h"

static void checkLargeRoutes(){
    using namespace riven;
    Game g;
    auto& n=g.nav;
    n.load(MapId::Delta,4812,true);
    auto settings=defaultMatches()[int(MatchMode::Frontier)];
    settings.outposts=20;
    g.reset(MatchMode::Frontier,settings);
    const V from=n.home(0),to=n.home(1),inner=n.middle,outer=g.beacons[6].p;
    // Both islands are dry, but a tank needs a lift between them.
    assert(n.island(inner)&&n.island(outer)&&!n.sameLand(inner,outer));
    assert(g.access(Tank,inner,outer)==Access::Ferry);
    assert(g.access(Behemoth,inner,outer)==Access::Blocked);
    assert(g.access(HQ,from,outer)==Access::Blocked);
    assert(n.sameLand(n.snapLand(inner,outer),outer));
    assert(g.access(HQ,from,n.snap(inner,Shallow))==Access::Direct);
    auto& a=g.add(0,Tank,from);
    auto& b=g.add(0,Tank,from+V{3,0});
    auto& ferry=g.add(0,Ferry,a.p);
    assert(g.command(a,inner)&&g.command(b,outer));
    g.shuttle(ferry);
    assert(a.carrier==ferry.id&&!b.carrier&&b.waits(n));
    for(int i=0;i<3000&&a.carrier;++i)g.shuttle(ferry);
    assert(!a.carrier&&!a.waits(n)&&n.sameLand(a.p,inner));
    assert(g.command(a,outer)&&a.waits(n));

    // Follow every step, including turns around blocked terrain. Exercise
    // cached and uncached orders so a restored game takes the same route.
    auto travel=[&](V p,V goal,Domain d){
        for(int tick=0;tick<18000&&dist(p,goal)>.01f;++tick){
            V step=n.next(p,goal,d)-p;
            assert(len(step)>.00001f);
            p+=norm(step)*min(.22f,len(step));
            assert(n.ok(n.cell(p),d));
        }
        assert(dist(p,goal)<.01f);
    };
    V first=n.next(from,to,Land);
    for(int i=0;i<600;++i){
        V src=from+unit(float(i))*15;
        V step=n.next(src,to,Land);
        assert(n.ok(n.cell(step),Land)&&dist(src,step)>0);
    }
    assert(n.cache.empty()&&n.routes[Land].saved.size()==1);
    n.buildRegions();
    assert(dist(n.next(from,to,Land),first)==0);
    travel(from,to,Land);
    travel(from,to,Shallow);
    travel(from,inner,Reef);
    travel(n.snap(g.harbor[0],Sea),n.snap(g.harbor[1],Sea),Sea);
    n.load(MapId::Delta);
    assert(!n.colossal&&n.routes[Land].boxes.empty());
    std::cout<<"Colossal shared paths, land, sea, reefs and island transfers passed\n";
}
