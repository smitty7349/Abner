#pragma once
#include "../src/crew.h"

static void checkCrew(){
    using namespace riven;
    {
        Game g;g.nav.load(MapId::Starfall);
        auto rules=defaultMatches()[int(MatchMode::Frontier)];
        rules.outposts=20;
        g.players=4;g.reset(MatchMode::Frontier,rules);
        auto& a=g.add(0,Engineer,g.beacons[0].p);
        auto& b=g.add(0,Engineer,g.beacons[2].p);
        auto& enemy=g.add(1,Engineer,g.nav.home(1));
        auto& jet=g.add(0,Jet,g.nav.home(0));
        auto& passenger=g.add(0,Engineer,g.nav.home(0));
        passenger.carrier=g.add(0,Ferry,g.nav.home(0)).id;
        vector<int> group={a.id,b.id,a.id,enemy.id,jet.id,passenger.id};
        auto result=assignCrew(g,group,Engineer,1,false);
        assert(result.find("20 capture stops")!=string::npos);
        assert(a.orders.front().beacon==0&&b.orders.front().beacon==2);
        assert(a.orders.size()==10&&b.orders.size()==10);
        assert(enemy.orders.empty()&&jet.orders.empty()&&passenger.orders.empty());
        std::array<bool,maxOutposts> visited{};
        for(auto worker:{&a,&b})for(const auto& order:worker->orders){
            assert(order.secure==0&&order.beacon>=0&&!visited[order.beacon]);
            visited[order.beacon]=true;
        }
        assignCrew(g,group,Engineer,1,true);
        assert(a.orders.size()==10&&b.orders.size()==10);
        // If a teammate scores the second objective in advance, skip it.
        g.beacons[a.orders[1].beacon].owner=0;
        b.p=g.nav.home(0);
        for(int i=0;i<60*ticksPerSecond&&a.orders.size()==10;++i){
            updateCrew(g);g.walk(a);g.score();
        }
        assert(g.beacons[0].owner==0);
        updateCrew(g);assert(a.orders.size()==8);
        auto& contested=g.beacons[b.orders.front().beacon];
        b.p=contested.p;
        contested.owner=1;contested.weight={1,0,0,1};
        for(int i=0;i<crewWait-1;++i)updateCrew(g);
        assert(b.orders.size()==10&&b.orders.front().secure==crewWait-1);
        updateCrew(g);assert(b.orders.size()==9);
        assert(g.command(b,g.nav.home(0)));
        updateCrew(g);assert(b.orders.size()==1&&b.orders.front().secure==-1);
    }
    {
        Game g;g.stationary=true;g.reset(false);g.team[0].metal=0;
        V home=g.nav.home(0);
        auto& a=g.add(0,Engineer,home+V{4,4});
        auto& b=g.add(0,Engineer,home+V{4,-4});
        auto& c=g.add(0,Engineer,home+V{-4,-4});
        assert(g.command(a,{70,50}));
        assignCrew(g,{a.id,b.id},Power,7,false);
        assert(a.orders.size()==4&&b.orders.size()==3&&g.team[0].metal==0);
        for(auto worker:{&a,&b})for(auto& o:worker->orders){
            assert(o.planned==Power&&o.construction&&dist(worker->p,o.p)<=autoSiteRadius);
            for(auto other:{&a,&b})for(auto& p:other->orders)
                if(&o!=&p)assert(!overlaps({Power,o.p},{Power,p.p}));
        }
        assert(g.command(c,{40,90}));
        assignCrew(g,{c.id},Mine,50,true);
        assert(c.orders.size()>1&&c.orders.front().planned==MeshCount);
        for(size_t i=1;i<c.orders.size();++i)assert(c.orders[i].planned==Mine);
        size_t count=a.orders.size();
        assignCrew(g,{a.id},Engineer,1,false);
        assert(a.orders.size()==count+5&&a.orders.front().planned==Power);
        auto& site=a.orders.front();a.p=site.p;
        g.walk(a);assert(site.planned==Power&&!site.focus);
        g.team[0].metal=500;
        g.walk(a);assert(site.focus&&g.get(site.focus)->k==Power);
    }
    {
        Game g;
        V home=g.nav.home(0);
        auto& worker=g.add(0,Engineer,home);
        g.add(1,Engineer,home);
        auto& third=g.add(0,Engineer,home+V{12,0});
        g.add(0,Engineer,home+V{-2,1});
        assert(crewBonus(g,worker)==10);
        third.p.x+=.1f;
        assert(crewBonus(g,worker)==0);
        third.p=home;
        g.add(0,Engineer,home);
        auto& fifth=g.add(0,Engineer,home);fifth.hp=0;
        assert(crewBonus(g,worker)==10);
        fifth.hp=50;assert(crewBonus(g,worker)==20);
        assert(crewBonus(g,*g.find(0,HQ))==0);
        auto& reactor=g.add(0,Power,home+V{3,0});
        reactor.progress=.1f;reactor.builder=worker.id;
        assert(g.command(worker,reactor.p,false,reactor.id));
        g.industry(reactor);
        assert(fabsf(reactor.progress-(.1f+dt*1.2f/spec[Power].seconds))<.00001f);
        reactor.progress=1;reactor.hp=100;
        assert(g.command(worker,reactor.p,false,reactor.id));
        g.walk(worker);
        assert(fabsf(reactor.hp-(100+dt*engineerRepairRate*1.2f))<.0001f);
    }
}
