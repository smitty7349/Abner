#pragma once
#include "army_report.h"

static void expansionTests(){
    using namespace riven;
    {
        // Two yards in a developed career fleet share one support order.
        for(int enabled:{0,1}){
            Game g;g.reset(MatchMode::Frontier);g.career.enabled=enabled!=0;
            auto home=g.nav.home(1);
            g.add(1,Core,home);g.add(1,Power,home);g.add(1,Power,home);
            g.add(1,Engineer,home);g.add(1,Cruiser,g.harbor[1]);
            g.add(1,Yard,g.harbor[1]);g.add(1,Yard,g.harbor[1]);
            g.team[1].metal=2000;g.economy();g.bot(1);
            int pending=0;
            for(auto& yard:g.all)if(yard.k==Yard)
                for(auto& job:yard.queue)pending+=job.kind==Sub;
            assert(pending==enabled);
        }
    }
    {
        Game g;g.nav.load(MapId::Starfall);g.players=4;
        auto rules=defaultMatches()[int(MatchMode::Frontier)];
        rules.outposts=20;g.reset(MatchMode::Frontier,rules);
        auto& e=g.add(0,Engineer,g.beacons[4].p);
        auto& f=g.add(0,Engineer,g.beacons[9].p);
        auto& reserved=g.add(0,Engineer,g.beacons[8].p);
        g.beacons[4].owner=0;
        assert(g.command(reserved,g.beacons[8].p,false,0,false,8));
        vector<std::pair<float,int>> ranked;
        for(int i=0;i<20;++i)if(i!=4&&i!=8)
            ranked.emplace_back(min(sq(g.beacons[i].p-e.p),sq(g.beacons[i].p-f.p)),i);
        std::sort(ranked.begin(),ranked.end());
        int wanted=0,actual=0;
        for(int i=0;i<5;++i)wanted|=1<<ranked[i].second;
        assignCrew(g,{e.id,f.id},Engineer,1,true,0,5);
        for(auto worker:{&e,&f})for(auto& o:worker->orders)actual|=1<<o.beacon;
        assert(wanted==actual&&e.orders.size()+f.orders.size()==5&&e.orders.size()&&f.orders.size());
        auto blockedResult=assignCrew(g,{f.id},Engineer,1,true,(1<<4)|(1<<8),1);
        assert(blockedResult=="No new capture stops available");
    }
    {
        Game g;g.bots[1]=false;
        g.ticks=Orbit::first;
        assert(g.orbit.site(g)<0);
        g.career.enabled=true;auto& o=g.orbit;
        int post=o.site(g);auto& b=g.beacons[post];
        b.owner=0;float start=g.team[0].metal;
        for(int i=0;i<250;++i)o.step(g);
        assert(!o.progress);
        b.weight[0]=1;
        for(int i=0;i<100;++i){o.step(g);++g.ticks;}
        b.weight[1]=1;o.step(g);assert(!o.progress&&o.owner<0);
        b.weight[1]=0;
        for(int i=0;i<Orbit::goal-1;++i){o.step(g);++g.ticks;}
        assert(g.team[0].metal==start&&o.owner<0);
        o.step(g);o.step(g);
        assert(o.owner==0&&o.won[0]==1&&g.team[0].metal==start+180);
        g.ticks=Orbit::first+Orbit::window;o.step(g);
        assert(o.owner<0&&!o.progress&&o.site(g)!=post);
        g.ticks=Orbit::first+Orbit::cycle;
        auto& next=g.beacons[o.site(g)];next.owner=0;next.weight[0]=2;
        o.science=true;
        for(int i=0;i<Orbit::goal;++i){o.step(g);++g.ticks;}
        assert(g.team[0].biomass==4&&g.team[0].crystals==9&&o.won[0]==2);
        g.reset(false);assert(!g.orbit.won[0]&&!g.orbit.science);
        auto& sub=g.add(0,Sub,g.harbor[0]);
        auto& boat=g.add(0,Boat,sub.p);
        auto& enemy=g.add(1,Sub,sub.p);enemy.cd=5;
        auto& extra=g.add(0,Sub,sub.p);
        assert(!g.inSurge(boat)&&g.surge(sub)&&!g.surge(sub)&&g.surge(extra));
        assert(g.inSurge(boat)&&!g.inSurge(enemy)&&!g.surge(boat));
        boat.hp=50;g.step();assert(fabsf(boat.hp-50-6*dt)<.001f);
        g.ticks=tideDuration;assert(!g.inSurge(boat)&&!g.surge(sub));
        g.ticks=tideCycle;assert(g.surge(sub));
    }
    {
        Game g;g.bots[1]=false;
        auto& a=g.add(0,Tank,{37,100});
        auto& b=g.add(1,Truck,a.p+V{1,0});b.hp=1;b.sight=2;
        g.fight(a);assert(g.armies[1].lost[Truck]==1&&g.armies[0].defeats[Tank]==1);
        auto& ferry=g.add(1,Ferry,a.p);
        auto& cargo=g.add(1,Tank,a.p);cargo.carrier=ferry.id;
        g.hit(ferry,10000);g.hit(ferry,10000);
        assert(g.armies[1].lost[Ferry]==1&&g.armies[1].lost[Tank]==1);
        g.beacons[0].owner=0;a.p=g.beacons[0].p;g.career.secured(g,0);
        assert(g.armies[0].captures[Tank]==1);
        Commander c;
        for(int i=0;i<3;++i){
            g.nav.load(MapId::Starfall);g.players=4;g.reset(MatchMode::Frontier);
            g.career.enabled=true;g.career.rival=i+1;g.ticks=500;g.winner=i;
            g.armies[0].trained[Sub]=i;g.armies[1].trained[Ferry]=1;
            g.armies[3].lost[Truck]=2;g.orbit.won[3]=1;
            c.finish(g,{},20000);
        }
        std::ostringstream out;c.write(out);
        std::istringstream in(out.str());Commander saved;assert(saved.read(in));
        auto& j=saved.history.front();
        assert(j.measured&&j.armies[3].lost[Truck]==2&&j.uplinks[3]==1);
        auto our=ArmyTrend(saved,j,0);auto rivals=ArmyTrend(saved,j,2);
        assert(our.games.size()==3&&our.used[Sub]==2&&our.wins==1&&our.wonWith[Sub]==0);
        assert(rivals.games.size()==3&&rivals.games[0].side==1&&rivals.games[2].side==2);
        assert(rivals.used[Ferry]==1);
        // Reconstruct an old profile with a genuine v1 timeline and no ledger.
        std::ostringstream previous;Commander{}.write(previous);
        string legacy=previous.str();legacy[13]='1';legacy.replace(legacy.size()-2,2,"1\n");
        std::ostringstream log;j.write(log);
        std::istringstream old(legacy+log.str());Commander migrated;assert(migrated.read(old));
        assert(migrated.history.size()==1&&!migrated.history.front().measured);
        std::istringstream corrupt(out.str().substr(0,out.str().size()-7));
        assert(!saved.read(corrupt)&&saved.history.size()==3);
        g.completeRecords=false;c.finish(g,{},20000);assert(!c.history.front().measured);
    }
    std::cout<<"Army history and migration, nearest crew, submarine surge and orbital rewards passed\n";
}
