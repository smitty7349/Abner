#pragma once
#include "game.h"
#include <iostream>

static void checkArchipelago(){
    using namespace riven;
    Game g;
    auto& nav=g.nav;
    g.stationary=true;
    nav.load(MapId::Sound,0,true);
    assert(!nav.colossal&&nav.W==192&&nav.H==120);
    vector<string> coasts;
    for(int map=0;map<mapCount;++map){
        if(!battlefields[map].frontier)continue;
        nav.load(MapId(map),0,true);
        assert(nav.colossal&&nav.W==1152&&nav.H==1152);
        string outline;
        for(int z=0;z<nav.H;z+=16)for(int x=0;x<nav.W;x+=16)
            outline+=nav.depth[z*nav.W+x]>0?'#':'.';
        assert(std::find(coasts.begin(),coasts.end(),outline)==coasts.end());
        coasts.push_back(outline);
        for(int seats:{2,3,4,8}){
            int count=seats==2?5:seats==3?10:20;
            auto rules=defaultMatches()[int(MatchMode::Frontier)];
            rules.outposts=count;
            g.lineup(seats==8?6:seats-2);
            g.reset(MatchMode::Frontier,rules);
            assert(int(g.all.size())==seats&&int(g.beacons.size())==count);
            assert(g.seamsPerSide==(seats==8?20:28)&&g.seams.size()==(seats==8?160u:112u));
            auto& engineer=g.add(0,Engineer,nav.home(0));
            for(size_t j=0;j<g.seams.size();++j){
                V p=g.seams[j];
                assert(g.place(engineer,Mine,p,false).empty()&&dist(p,g.seams[j])<.01f);
                for(size_t k=0;k<j;++k)assert(!overlaps({Mine,p},{Mine,g.seams[k]}));
            }
            for(int s=0;s<g.players;++s){
                V base=nav.home(s),port=g.harbor[s];
                assert(nav.coast(base)>35&&nav.coast(port)<-4&&dist(port,base)<90);
                assert(g.access(Boat,port,g.harbor[0])==Access::Direct);
                assert(g.access(Tank,base,nav.home(0))==Access::Direct);
                assert(g.access(Raider,base,nav.middle)==Access::Direct);
                assert(g.access(Tank,base,nav.middle)==Access::Ferry);
                assert(g.place(engineer,Yard,port,false).empty());
                assert(dist(port,g.harbor[s])<.01f);
                V yard=footprint(Yard);
                for(int z=-int(yard.z);z<yard.z;++z)for(int x=-int(yard.x);x<yard.x;++x)
                    assert(nav.ok(nav.cell(port)+z*nav.W+x,Sea));
                V pad=nav.local({40,100},s);
                assert(g.place(engineer,Factory,pad,false).empty());
                for(int j=0;j<g.seamsPerSide;++j){
                    V ore=g.seams[s*g.seamsPerSide+j];
                    if(s<4)assert(dist(ore,nav.mirror(g.seams[j],s))<.01f);
                    if(j<10)assert(dist(base,ore)<100);
                }
            }
            vector<int> islands;
            for(int j=0;j<count;++j){
                V p=g.beacons[j].p;
                for(int k=0;k<j;++k)assert(dist(p,g.beacons[k].p)>Beacon::radius*2);
                bool island=j>=4&&j<10;
                assert(nav.island(p)==island);
                assert(g.access(Tank,nav.home(0),p)==(island?Access::Ferry:Access::Direct));
                if(!island)continue;
                int id=nav.regions[Land][nav.cell(p)];
                if(std::find(islands.begin(),islands.end(),id)==islands.end())islands.push_back(id);
                assert(g.access(Raider,nav.home(0),p)==Access::Direct);
                if(count>5)assert(g.access(Boat,g.harbor[0],p,Beacon::radius)==Access::Direct);
            }
            assert(islands.size()==(count==5?1u:5u));
        }
    }
    g.lineup(2);
    assert(coasts.size()==12);
    // A submerged rock shelf used to put both central shore posts out
    // of naval reach with this seed.
    nav.load(MapId::Crescent,1,true);
    g.reset(MatchMode::Frontier,colossalDefaults);
    for(int i=4;i<10;++i)
        assert(g.access(Boat,g.harbor[0],g.beacons[i].p,Beacon::radius)==Access::Direct);
    nav.load(MapId::Starfall,98478,true);
    V sample{440,200};
    auto height=nav.height(sample),shore=nav.coast(sample);
    nav.load(MapId::Starfall,98478);
    assert(!nav.colossal&&nav.W==576&&nav.H==360);
    nav.load(MapId::Starfall,98478,true);
    assert(nav.height(sample)==height&&nav.coast(sample)==shore);
    std::cout<<"Colossal archipelagos, 2-8 HQs, mirrored seams, land, sea and shoal access, and 5/10/20 objectives passed\n";
}
