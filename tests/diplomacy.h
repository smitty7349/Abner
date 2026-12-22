#pragma once
#include "../src/checkpoint.h"
#include "../src/commander.h"

static void checkDiplomacy(){
    using namespace riven;
    // Each seed gives the same seat a different opening priority. Only
    // normal construction is available and each site has to be paid for.
    for(int seed=0;seed<8;++seed){
        Game g;g.stationary=true;g.nav.load(MapId::Sound,seed);g.reset(false);
        assert(int(commanderStrategy(g,1))==seed);
        auto home=g.nav.home(1);
        for(Kind k:{Engineer,Factory,Power,Power})g.add(1,k,home);
        for(int n=0;n<2;++n)g.add(1,Mine,g.seams[g.seamsPerSide+n]);
        g.team[1].metal=2000;g.economy();g.bot(1);
        Kind priority=doctrines[seed].investment;
        assert(std::count_if(g.all.begin(),g.all.end(),[&](auto& e){return e.side==1&&e.k==priority;})==
               (priority==Mine?3:1));
        assert(g.team[1].metal<=2000-spec[priority].cost);
    }
    {
        Game g;Commander history;
        auto& j=history.history.emplace_front();
        j.players=2;j.measured=true;j.winner=1;
        for(Kind k:{Cruiser,Ship}){
            j.armies[1].trained[k]=6;j.armies[1].defeats[k]=9;
        }
        assert(commanderStrategy(g,1)==Strategy::Industrialist);
        g.botStyle=learnStyle({},history,g.mode);
        assert(commanderStrategy(g,1)==Strategy::Admiral);
        j.armies[1].combat.partial=true;
        assert(commanderStrategy(g,1)==Strategy::Admiral);
        g.botStyle=learnStyle({},history,g.mode);
        assert(commanderStrategy(g,1)==Strategy::Industrialist);
    }
    {
        // A Saboteur needs current identification to aim a Mole.
        Game g;g.nav.load(MapId::Sound,5);g.reset(false);
        auto& mole=g.add(1,Mole,g.nav.home(1));
        auto& reactor=g.add(0,Power,mole.p+V{-7,0});
        reactor.sight=1;g.bot(1);
        assert(mole.orders.empty()||mole.orders.front().focus!=reactor.id);
        mole.orders.clear();reactor.sight=2;g.bot(1);
        assert(!mole.orders.empty()&&mole.orders.front().focus==reactor.id);
    }
    {
        Game g;g.nav.load(MapId::Badlands);g.players=3;g.reset(MatchMode::Frontier);
        auto& us=g.add(0,Tank,g.nav.home(0));
        auto& ally=g.add(1,Tank,us.p);
        auto& rival=g.add(2,Tank,us.p);
        auto& factory=g.add(0,Factory,us.p);
        auto& radar=g.add(0,Radar,us.p);
        g.add(1,GhostSub,us.p).p=radar.p;
        g.scan();
        assert(g.command(us,ally.p,false,ally.id)&&g.command(factory,ally.p,false,ally.id));
        assert(!negotiate(g,0,Parley::Ceasefire).empty()&&!negotiate(g,3,Parley::Ceasefire).empty());
        assert(!negotiate(g,1,Parley::Gift).empty());
        assert(negotiate(g,1,Parley::Ceasefire).empty()&&g.hasDiplomacy());
        assert(!negotiate(g,2,Parley::Ceasefire).empty()&&us.orders.empty()&&factory.rally.empty());
        assert(!g.canHit(us,ally)&&!g.canHit(ally,us)&&g.canHit(ally,rival)&&g.canHit(rival,us));
        assert(!g.command(factory,ally.p,false,ally.id)&&!g.command(us,ally.p,false,ally.id));
        auto hp=us.hp;
        g.hit(us,100,1);assert(us.hp==hp);
        g.ticks=1;g.time=dt;g.specialists();assert(!radar.disabledUntil);
        rival.cd=5;g.team[1].think=g.team[2].think=10;
        g.fallout={{us.p,100,1}};g.step();assert(us.hp==hp);
        g.fallout.push_back({us.p,99,2});g.step();assert(us.hp<hp);
        rival.p=g.nav.home(2);
        g.pulses.push_back({us.p,1,false,true});g.step();
        assert(!us.slowedUntil&&!g.pulses.empty());
        float bank=g.team[1].metal;
        g.team[0].metal=99;
        assert(!negotiate(g,1,Parley::Gift).empty()&&g.team[0].metal==99&&g.team[1].metal==bank);
        g.team[0].metal=100;
        assert(negotiate(g,1,Parley::Gift).empty()&&!g.team[0].metal&&g.team[1].metal==bank+100);
        assert(negotiate(g,1,Parley::Reinforce).empty()&&g.pact.squad[0]==ally.id);
        assert(!negotiate(g,1,Parley::Reinforce).empty());
        g.ticks=g.pact.until-1;g.time=g.ticks*dt;g.step();
        assert(!g.ceasefire(0,1)&&!g.pact.sent()&&g.canHit(ally,us));
        assert(!negotiate(g,1,Parley::Ceasefire).empty());
        g.ticks+=Pact::cooldown-1;g.step();assert(!g.hasDiplomacy());
        g.practice=true;assert(!negotiate(g,1,Parley::Ceasefire).empty());
    }
    {
        Game g;g.nav.load(MapId::Badlands);g.players=3;g.reset(MatchMode::Frontier);
        auto& own=g.add(0,Gunship,g.nav.home(0));
        auto& aid=g.add(1,Gunship,g.nav.home(1));
        auto& target=g.beacons[2];
        assert(negotiate(g,1,Parley::Ceasefire).empty());
        assert(!negotiate(g,1,Parley::Joint,2,{own.id}).empty());
        target.owner=2;
        assert(!negotiate(g,1,Parley::Joint,2,{}).empty()&&aid.orders.empty());
        assert(negotiate(g,1,Parley::Joint,2,{own.id}).empty());
        assert(!own.orders.empty()&&!aid.orders.empty()&&g.pact.squad[0]==aid.id);
        assert(dist(own.orders.front().p,target.p)<9&&dist(aid.orders.front().p,target.p)<9);
        g.bot(1);assert(dist(aid.orders.front().p,target.p)<9);
        Game copy;
        assert(restoreFrame(copy,battleFrame(g)));
        assert(copy.ceasefire(0,1)&&copy.pact.squad==g.pact.squad&&copy.pact.objective==2);
        assert(copy.pact.until==g.pact.until&&commanderStrategy(g,1)==commanderStrategy(copy,1));
        g.pact.squad[1]=aid.id;assert(battleFrame(g).empty());
        g.pact.squad[1]=own.id;assert(battleFrame(g).empty());
        g.pact.squad[1]=0;g.pact.until+=1;assert(battleFrame(g).empty());
        g.reset(false);assert(!g.hasDiplomacy());
    }
    std::cout<<"Commander strategies, sight, ceasefires, transfers, support and checkpoint validation passed\n";
}
