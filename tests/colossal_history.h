#pragma once
#include <sstream>
#include "commander.h"

static void checkColossalHistory(){
    using namespace riven;
    Profiles profiles,loaded;
    profiles.current().colossal.minutes=55;
    profiles.current().colossal.outposts=10;
    std::stringstream settings;
    profiles.write(settings);
    assert(loaded.read(settings));
    assert(loaded.current().colossal.minutes==55&&loaded.current().colossal.outposts==10);
    assert(loaded.current().matches[int(MatchMode::Frontier)].outposts==defaultMatches()[int(MatchMode::Frontier)].outposts);
    Commander player,restored;
    Game g;
    g.nav.load(MapId::Delta,0,true);
    for(int layout:{3,4,5,6}){
        g.lineup(layout);g.reset(MatchMode::Frontier);
        assert(g.lineup()==layout);
        g.team[g.players-1].outpostTicks=340;
        g.beacons.front().owner=g.players-1;
        Journal j;j.sample(g,true);j.winner=g.players-1;
        j.measured=true;j.armies[j.winner].trained[Jet]=5;
        player.history.push_back(j);
    }
    std::stringstream log;
    player.write(log);
    assert(restored.read(log)&&restored.history.size()==4);
    for(int i=0;i<4;++i){
        auto& j=restored.history[i];
        assert(j.colossal&&j.teams==(i!=3)&&j.eight==(i>0));
        assert(j.players==(i<2?2:i==2?4:8));
        assert(j.frames.front().score[j.players-1]==17&&j.armies[j.players-1].trained[Jet]==5);
    }
    std::cout<<"Colossal profile settings, alliances and eight-army history passed\n";
}
