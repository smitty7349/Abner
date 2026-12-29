#pragma once
#include "game.h"

static void checkMatchRules(){
    using namespace riven;
    Game g;
    for(auto& bot:g.bots)bot=false;
    const auto defaults=defaultMatches();
    constexpr int second=int(1/dt),minute=60*second;
    auto start=[&](MatchMode mode,MatchRules rules){
        assert(validRules(mode,rules));
        g.reset(mode,rules);
        assert(g.mode==mode&&g.limitSeconds()==rules.minutes*60&&g.winner<0&&g.ticks==0);
        assert(g.rules.points==rules.points&&fabsf(g.rate()-rules.pace*.01f)<.0001f);
        for(int i=0;i<g.players;++i){
            assert(g.team[i].metal==rules.metal&&g.team[i].income==2*g.rate());
            assert(!g.team[i].hillTicks&&!g.team[i].captures&&!g.team[i].outpostTicks);
        }
    };
    auto deadline=[&](int minutes,int winner){
        g.ticks=minutes*minute-2;
        g.step();assert(g.winner<0);
        g.step();assert(g.winner==winner&&g.time==minutes*60);
    };
    auto classic=defaults[int(MatchMode::Classic)];
    classic.minutes=15;classic.points=800;classic.recovery=5;classic.metal=900;classic.pace=150;
    start(MatchMode::Classic,classic);
    assert(g.team[0].points==800&&g.team[1].points==800);
    g.team[1].points=799;
    deadline(15,0);
    start(MatchMode::Classic,classic);
    deadline(15,2);

    // The grace period and the end of a timed match are independent.
    auto siege=defaults[int(MatchMode::Siege)];
    siege.minutes=20;siege.recovery=5;
    for(auto mode:{MatchMode::Classic,MatchMode::Siege}){
        start(mode,mode==MatchMode::Classic?classic:siege);
        g.ticks=5*minute-2;g.step();
        g.hit(*g.find(1,HQ),5000);assert(g.find(1,HQ));
        g.step();assert(g.winner<0);
        g.hit(*g.find(1,HQ),5000);g.step();assert(g.winner==0);
    }
    start(MatchMode::Siege,siege);
    g.hit(*g.find(0,HQ),100);
    deadline(20,1);
    start(MatchMode::Siege,siege);
    deadline(20,2);
    classic.minutes=0;classic.recovery=0;
    start(MatchMode::Classic,classic);
    g.ticks=30*minute;g.step();assert(g.winner<0);
    g.beacons[0].owner=1;g.beacons[0].claim=-1;
    g.team[0].points=.001f;
    g.step();assert(g.winner==1&&g.team[0].points==0);

    auto blitz=defaults[int(MatchMode::Blitz)];
    blitz.minutes=5;blitz.points=100;
    start(MatchMode::Blitz,blitz);
    assert(g.team[0].points==100&&g.team[1].points==100);
    deadline(5,2);
    start(MatchMode::Blitz,blitz);
    g.team[0].points=98;deadline(5,1);
    start(MatchMode::Blitz,blitz);
    g.ticks=5*minute-1;g.time=300;
    g.beacons[0].owner=0;g.beacons[0].claim=1;
    g.team[0].points=g.team[1].points-.0075;
    g.step();assert(g.team[0].points==g.team[1].points&&g.winner==0);
    blitz.points=9999;
    start(MatchMode::Blitz,blitz);
    g.beacons[0].owner=0;g.beacons[0].claim=1;
    for(int i=0;i<minute;++i)g.step();
    assert(g.team[1].points==9990);
    g.beacons[0].owner=1;g.beacons[0].claim=-1;
    for(int i=0;i<minute;++i)g.step();
    assert(g.team[0].points==g.team[1].points);

    auto flags=defaults[int(MatchMode::Flags)];
    flags.minutes=15;flags.points=2;
    start(MatchMode::Flags,flags);
    for(int returns=1;returns<=2;++returns){
        auto& courier=g.add(1,Raider,g.flags[0].home);
        g.step();assert(g.flags[0].carrier==courier.id&&g.winner<0);
        courier.p=g.flags[1].home;
        g.step();assert(g.team[1].captures==returns&&g.winner==(returns==2?1:-1));
    }
    flags.points=0;
    start(MatchMode::Flags,flags);
    g.team[0].captures=3;
    g.ticks=10*minute;g.step();g.hit(*g.find(1,HQ),5000);
    assert(g.winner<0&&g.find(1,HQ)&&g.find(1,HQ)->reboot>0);
    deadline(15,0);

    auto hill=defaults[int(MatchMode::Hill)];
    hill.minutes=5;hill.points=30;
    start(MatchMode::Hill,hill);
    g.beacons[2].owner=0;g.beacons[2].claim=1;
    g.team[0].hillTicks=30*second-2;
    g.step();assert(g.winner<0);
    g.step();assert(g.winner==0&&g.team[0].hillTicks==30*second);
    start(MatchMode::Hill,hill);
    g.team[1].hillTicks=1;
    deadline(5,1);
    start(MatchMode::Hill,hill);
    g.practice=true;g.ticks=5*minute;g.team[0].hillTicks=30*second;
    g.step();assert(g.winner<0);

    g.nav.load(MapId::Badlands);g.players=4;
    auto frontier=defaults[int(MatchMode::Frontier)];
    assert(frontier.outposts==5);
    for(int count:{5,10,20}){
        auto settings=frontier;
        settings.outposts=count;
        settings.points=20*60*2*count;
        assert(validRules(MatchMode::Frontier,settings));
        ++settings.points;
        assert(!validRules(MatchMode::Frontier,settings));
    }
    for(auto mode:{MatchMode::Classic,MatchMode::Blitz,MatchMode::Flags,MatchMode::Hill,MatchMode::Siege}){
        auto settings=defaults[int(mode)];settings.outposts=10;
        assert(!validRules(mode,settings));
    }
    frontier.minutes=30;frontier.points=100;frontier.metal=900;frontier.pace=150;
    start(MatchMode::Frontier,frontier);
    g.beacons[0].owner=g.beacons[0].claimant=3;g.beacons[0].claim=1;
    g.team[3].outpostTicks=g.team[3].byOutpost[0]=100*second-2;
    g.step();assert(g.winner<0);
    g.step();assert(g.winner==3&&g.team[3].outpostTicks==100*second);
    // Two players reaching the same goal on the same tick cannot win by index.
    start(MatchMode::Frontier,frontier);
    for(int s:{0,2}){
        g.beacons[s].owner=g.beacons[s].claimant=s;g.beacons[s].claim=1;
        g.team[s].outpostTicks=g.team[s].byOutpost[s]=100*second-1;
    }
    g.step();assert(g.winner==4);
    frontier.points=0;
    start(MatchMode::Frontier,frontier);
    g.team[2].outpostTicks=101*second;
    g.ticks=20*minute-1;g.step();
    assert(g.winner<0&&g.clinchedTick<0);
    deadline(30,2);
    g.reset(MatchMode::Frontier);
    assert(g.limitSeconds()==1200&&g.rate()==.65f&&g.team[0].metal==520);
    g.nav.load(MapId::Sound);g.reset(MatchMode::Classic);
    assert(!g.limitSeconds()&&g.team[0].points==500&&g.rate()==1);
    std::cout<<"Custom match clocks, goals, resources, recovery, draws, practice and resets passed\n";
}
