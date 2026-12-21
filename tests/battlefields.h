#pragma once
#include "game.h"
#include <iostream>

static void checkBattlefields(){
    using namespace riven;
    Game g;
    g.stationary=true;
    vector<string> names,coasts;
    int duels=0,frontiers=0;
    for(int i=0;i<mapCount;++i){
        auto& nav=g.nav;
        nav.load(MapId(i));
        assert(nav.biome()>=0&&nav.biome()<=4&&nav.route()[0]);
        assert(std::find(names.begin(),names.end(),nav.name())==names.end());
        names.emplace_back(nav.name());
        // Compare shorelines at the same scale. Renaming, resizing or
        // recoloring a battlefield alone must not count as a new layout.
        string coast;
        for(int z=1;z<120;z+=2)for(int x=1;x<192;x+=2)
            coast+=nav.coast(V{float(x),float(z)}*nav.scale)>0?'#':'.';
        assert(std::find(coasts.begin(),coasts.end(),coast)==coasts.end());
        coasts.push_back(coast);
        if(i<int(MapId::Serpent))continue;
        if(nav.frontier())++frontiers;else ++duels;
        for(auto surface:{Surface::Road,Surface::Ridge,Surface::Plain,Surface::Water,Surface::Shoal,nav.bank()})
            assert(std::count(nav.tiles.begin(),nav.tiles.end(),surface)>100);
        for(int count:{5,10,20}){
            if(!nav.frontier()&&count!=5)continue;
            auto mode=nav.frontier()?MatchMode::Frontier:MatchMode::Flags;
            auto settings=defaultMatches()[int(mode)];
            g.players=count==5?2:count==10?3:4;
            settings.outposts=count;
            g.reset(mode,settings);
            assert(g.mode==mode&&int(g.all.size())==g.players&&int(g.beacons.size())==count);
            auto& engineer=g.add(0,Engineer,nav.home(0));
            for(size_t j=0;j<g.seams.size();++j){
                V ore=g.seams[j];
                V p=ore;
                assert(g.place(engineer,Mine,p,false).empty()&&sq(p-ore)==0);
                for(size_t k=0;k<j;++k)assert(!overlaps({Mine,p},{Mine,g.seams[k]}));
            }
            for(int s=0;s<g.players;++s){
                V home=nav.home(s),port=g.harbor[s];
                assert(nav.coast(home)>4&&nav.coast(port)<-2.1f);
                assert(g.access(Boat,port,g.harbor[0])==Access::Direct);
                assert(g.access(Tank,home,nav.home(0))==Access::Direct);
                assert(g.access(Raider,home,nav.middle)==Access::Direct);
                assert(g.access(Tank,home,nav.middle)==Access::Ferry);
                for(int k=0;k<g.seamsPerSide;++k)
                    assert(dist(nav.mirror(g.seams[k],s),g.seams[s*g.seamsPerSide+k])<.01f);
                assert(g.place(engineer,Yard,port,false).empty());
                V site=nav.local({40,100},s);
                assert(g.place(engineer,Factory,site,false).empty());
                for(int j=0;j<count;++j){
                    V goal=g.beacons[j].p;
                    V mirror=nav.mirror(goal,s);
                    assert(std::any_of(g.beacons.begin(),g.beacons.end(),[&](auto& b){return dist(mirror,b.p)<.01f;}));
                    for(int k=0;k<j;++k)assert(dist(g.beacons[k].p,goal)>2*Beacon::radius);
                    if(!nav.frontier()&&(j==1||j==3)){
                        assert(g.access(Boat,g.harbor[s],goal)==Access::Direct);
                    }else{
                        bool island=nav.frontier()?(j==4||j==5):j==2;
                        assert(nav.island(goal)==island);
                        assert(g.access(Tank,home,goal)==(island?Access::Ferry:Access::Direct));
                        if(island&&count>5)
                            assert(g.access(Boat,g.harbor[s],goal,Beacon::radius)==Access::Direct);
                    }
                }
            }
        }
    }
    assert(duels==10&&frontiers==10);
    std::cout<<mapCount<<" distinct coastlines, new map routes, build sites and 5/10/20 outposts passed\n";
}
