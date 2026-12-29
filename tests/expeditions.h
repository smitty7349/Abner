#pragma once
#include "game.h"
#include <iostream>

static void checkExpeditions(){
    using namespace riven;
    CareerMatch career;
    assert(!career.sky(80*ticksPerSecond,0));
    career.weather=true;
    for(int seed:{0,1,2,999999})for(int turn=0;turn<4;++turn){
        int start=(120*turn+75)*ticksPerSecond;
        int end=(120*turn+120)*ticksPerSecond;
        int type=1+(seed+turn)%3;
        assert(!career.sky(start-1,seed)&&!career.sky(end,seed));
        assert(career.sky(start,seed)==type&&career.sky(end-1,seed)==type);
    }
    Game game;
    game.career.enabled=game.career.weather=true;
    game.all.clear();
    auto& pilot=game.add(0,Jet,{48,96});
    auto& rival=game.add(1,Jet,{77,96});
    game.scan();
    assert(pilot.sight==2&&rival.sight==2);
    game.ticks=80*ticksPerSecond;
    game.scan();
    assert(!pilot.sight&&!rival.sight);
    auto travel=[&](Entity& e,int seconds){
        V start=e.p;
        game.ticks=seconds*ticksPerSecond;
        game.steer(e,start+V{3,0},0);
        float moved=dist(e.p,start);
        e.p=start;
        return moved;
    };
    auto& tank=game.add(1,Tank,{48,96});
    float flight=travel(pilot,0),drive=travel(tank,0);
    assert(flight>0&&drive>0);
    assert(fabsf(travel(pilot,200)-flight*.88f)<.0001f&&travel(tank,200)==drive);
    assert(fabsf(travel(tank,320)-drive*.85f)<.0001f&&travel(pilot,320)==flight);

    game.stationary=true;
    auto& nav=game.nav;
    for(int id=0;id<mapCount;++id){
        MapId map=MapId(id);
        int seed=id==0?234:id==int(MapId::Thorn)?1:999999-id;
        nav.load(map);
        auto original=nav.depth;
        nav.cacheFlow(nav.cell(nav.home(0)),Land);
        nav.load(map,seed);
        assert(nav.seed==seed&&nav.cache.empty());
        int moved=0;
        for(int i=0;i<nav.N;++i)moved+=(original[i]>0)!=(nav.depth[i]>0);
        assert(moved>100);
        auto mode=nav.frontier()?MatchMode::Frontier:MatchMode::Flags;
        auto settings=defaultMatches()[int(mode)];
        settings.outposts=nav.frontier()?20:5;
        game.players=nav.frontier()?4:2;
        game.reset(mode,settings);
        int copies=game.players;
        assert(!game.scenery.empty()&&game.scenery.size()%copies==0);
        for(size_t i=0;i<game.scenery.size();i+=copies){
            const auto& first=game.scenery[i];
            for(int s=1;s<copies;++s){
                auto& prop=game.scenery[i+s];
                assert(prop.k==first.k&&prop.size==first.size&&sq(nav.mirror(first.p,s)-prop.p)==0);
            }
        }
        auto& engineer=game.add(0,Engineer,nav.home(0));
        for(V ore:game.seams){
            V p=ore;
            assert(game.place(engineer,Mine,p,false).empty()&&sq(ore-p)==0);
        }
        assert(int(game.beacons.size())==settings.outposts);
        for(int side=0;side<game.players;++side){
            V home=nav.home(side),port=game.harbor[side];
            assert(game.place(engineer,Yard,port,false).empty());
            assert(game.access(Boat,port,game.harbor[0])==Access::Direct);
            assert(game.access(Tank,home,nav.home(0))==Access::Direct);
            assert(game.access(Raider,home,nav.middle)==Access::Direct);
            assert(game.access(Tank,home,nav.middle)==Access::Ferry);
            for(int j=0;j<settings.outposts;++j){
                auto p=game.beacons[j].p;
                if(!nav.frontier()&&(j==1||j==3))assert(game.access(Boat,port,p)==Access::Direct);
                else{
                    bool island=nav.frontier()?j==4||j==5:j==2;
                    assert(game.access(Tank,home,p)==(island?Access::Ferry:Access::Direct));
                }
            }
        }
        // Switching away and back must rebuild the exact match and preview.
        if(id==0||id==int(MapId::Starfall)){
            auto depth=nav.depth;
            auto tiles=nav.tiles;
            auto props=game.scenery;
            nav.load(map,seed+1);
            assert(nav.depth!=depth&&nav.tiles!=tiles);
            nav.load(map);
            assert(nav.seed==0&&nav.depth==original);
            nav.load(map,seed);
            game.reset(mode,settings);
            assert(nav.depth==depth&&nav.tiles==tiles&&props.size()==game.scenery.size());
            for(size_t i=0;i<props.size();++i){
                auto& prop=game.scenery[i];
                assert(prop.k==props[i].k&&sq(prop.p-props[i].p)==0&&prop.size==props[i].size);
            }
        }
    }
    std::cout<<"Seeded routes, mirrored starting sites, reproducible terrain and weather passed\n";
}
