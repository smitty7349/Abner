#pragma once
#include "game.h"

static void checkLargeAI(){
    using namespace riven;
    Game g;
    g.stationary=true;
    g.nav.load(MapId::Badlands,0,true);
    g.difficulty=Difficulty::Medium;
    g.players=2;
    g.bots[0]=true;
    g.reset(MatchMode::Frontier,colossalDefaults);
    for(int i=0;i<420*ticksPerSecond;++i)g.step();
    for(int s:{0,1}){
        int ore=0,lines=0,advanced=0,ships=0,air=0;
        for(const auto& e:g.all)if(e.side==s&&e.up()){
            ore+=e.k==Mine;
            lines+=e.k==Factory;
            if(!trainedUnit(e.k))continue;
            advanced+=dist(e.p,g.nav.home(s))>100;
            ships+=e.type().domain==Sea;
            air+=e.type().domain==Air;
        }
        assert(g.team[s].metal>=0&&g.team[s].units>35&&g.team[s].cap>=100);
        assert(ore>=8&&lines>=2&&advanced>20&&air&&ships);
        assert(g.armies[s].landings>=4);
    }

    // Every seat needs its own paid production line, even when multiple
    // headquarters share one team's power grid and metal pool.
    for(int sides:{2,4,8}){
        g.eight=true;
        g.teams=sides<8;
        g.players=sides;
        g.reset(MatchMode::Frontier,colossalDefaults);
        assert(g.players==sides&&g.teamSize()*g.players==8);
        for(int i=0;i<120*ticksPerSecond;++i)g.step();
        for(int s=0;s<sides;++s)for(int w=0;w<g.teamSize();++w){
            bool ore=false,production=false;
            for(auto& e:g.all)if(e.side==s&&e.wing==w&&e.up()){
                ore|=e.k==Mine;
                production|=e.k==Factory&&dist(e.p,g.nav.home(g.seat(s,w)))<70;
            }
            assert(ore&&production&&g.team[s].metal>=0);
        }
    }

    // Ordinary-sized team matches must also have working, independent wing bases.
    g.eight=false;
    g.players=2;
    g.bots[0]=false;
    g.teams=true;
    g.nav.load(MapId::Badlands);
    g.reset(MatchMode::Frontier,defaultMatches()[int(MatchMode::Frontier)]);
    const auto& t=g.team[0];
    float start=t.metal;
    g.supportWing(0);
    assert(t.metal<start&&t.metal>=g.rules.metal&&t.freePower()>=6);
    for(int i=0;i<360*ticksPerSecond;++i)g.step();
    for(int s:{0,1}){
        assert(std::any_of(g.all.begin(),g.all.end(),[&](const auto& e){
            return e.wing&&e.side==s&&e.k==Factory&&e.up();
        }));
    }
}
