#pragma once
#pragma push_macro("assert")
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <filesystem>
#include "../src/checkpoint.h"
#include "../src/game.h"
#pragma pop_macro("assert")

static void climateTests(){
    using namespace riven;
    Game g;
    auto& c=g.career;
    for(int sky=0;sky<4;++sky)for(int light=0;light<4;++light){
        c.setClimate(sky,light);
        auto frame=c.climate(318*ticksPerSecond,123);
        assert(frame.sky==sky&&frame.nextSky==sky&&!frame.skySeconds);
        assert(frame.light==light&&frame.nextLight==light&&!frame.lightSeconds);
        assert(c.sunAltitude(108)==c.sunAltitude(0));
    }
    c.setClimate(cycling,cycling);
    for(int seconds=0;seconds<2*solarSeconds;++seconds){
        auto at=seconds*ticksPerSecond;
        auto f=c.climate(at,1);
        assert(f.sky==weatherAt(at,1)&&f.skySeconds>0&&f.lightSeconds>0);
        auto skyEnd=at+f.skySeconds*ticksPerSecond,lightEnd=at+f.lightSeconds*ticksPerSecond;
        assert(c.climate(skyEnd-1,1).sky==f.sky&&c.climate(skyEnd,1).sky==f.nextSky);
        assert(c.climate(lightEnd-1,1).light==f.light&&c.climate(lightEnd,1).light==f.nextLight);
    }
    assert(c.sunAltitude(0)>.99f&&c.sunAltitude(210)<-.99f);

    g.all.clear();g.cover.assign(g.nav.N,{});
    auto& ours=g.add(0,Tank,{45,96});
    auto& theirs=g.add(1,Tank,{63,96});
    auto plain=[&](){
        for(auto& e:g.all)g.nav.tiles[g.nav.cell(e.p)]=Surface::Plain;
    };
    auto mutual=[&](int sky,int light,int expected){
        c.setClimate(sky,light);g.scan();
        assert(ours.sight==expected&&theirs.sight==expected);
    };
    plain();
    mutual(0,0,2);mutual(0,1,0);mutual(1,0,0);
    theirs.p.x=61;plain();
    mutual(0,1,2);mutual(0,2,0);
    theirs.p.x=65;plain();
    mutual(0,0,0);mutual(0,3,2);
    g.nav.tiles[g.nav.cell(ours.p)]=Surface::Ridge;
    c.setClimate(1,0);g.scan();
    assert(theirs.sight==2&&ours.sight==0);
    theirs.p.x=59;plain();mutual(1,0,2);
    auto& grove=g.cover[g.nav.cell(theirs.p+V{3,0})];
    grove.trees=2;g.scan();assert(!theirs.sight&&ours.sight==2);
    grove.spent=true;
    assert(!g.shelter(theirs.p,Fir)&&g.shelter(theirs.p,Fir,true));
    grove.cleared=true;
    assert(!g.shelter(theirs.p,Fir,true));mutual(1,0,2);
    grove={};grove.rocks=2;
    assert(g.shelter(theirs.p,Rock)&&!g.shelter(theirs.p-V{1,0},Rock));
    auto start=theirs.p;
    auto snowTravel=[&](){
        theirs.p=start;theirs.face=0;
        g.steer(theirs,start-V{0,4},0);
        return dist(theirs.p,start);
    };
    c.setClimate(3,0);
    float protectedStep=snowTravel();grove.spent=true;
    assert(protectedStep>0&&fabsf(snowTravel()/protectedStep-.85f)<.002f);
    theirs.p=start;c.setClimate(1,0);
    g.nav.tiles[g.nav.cell(theirs.p)]=Surface::Reeds;
    g.scan();assert(!theirs.sight);
    auto& radar=g.add(0,Radar,{20,96});
    g.scan();assert(theirs.sight==2);
    auto& jammer=g.add(1,Jammer,theirs.p);
    g.scan();assert(!theirs.sight);
    g.team[0].satellites[int(Satellite::Recon)]={theirs.p,100,100};
    g.scan();assert(!theirs.sight); // Remote identification also needs a clear signal.
    jammer.disabledUntil=g.ticks+1;
    g.scan();assert(theirs.sight==2);
    g.team[0].satellites={};jammer.hp=0;
    theirs.p.x=65;plain();
    g.scan();assert(theirs.sight==1); // Radar only at 20 units from the observer.
    c.setClimate(2,0);g.scan();assert(!theirs.sight&&g.radarReach(1)<45);
    c.setClimate(2,2);
    auto& sub=g.add(1,Sub,radar.p+V{32,0});
    g.scan();assert(sub.sight==2);
    g.reset(false);assert(!c.weatherMode()&&!c.lightMode);

    // The clock and its next transition must survive a full binary checkpoint.
    namespace fs=std::filesystem;
    std::wstring old(32768,L'\0');
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",old.data(),DWORD(old.size()));
    assert(n<old.size());old.resize(n);
    auto temp=fs::temp_directory_path()/(L"Abner-climate-"+std::to_wstring(GetCurrentProcessId())+
                                         L"-"+std::to_wstring(GetTickCount64()));
    assert(fs::create_directory(temp)&&SetEnvironmentVariableW(L"LOCALAPPDATA",temp.c_str()));
    Game resumed;string extra;
    g.ticks=134*ticksPerSecond;
    for(int sky:{0,2,cycling}){
        c.setClimate(sky,cycling);
        assert(saveCheckpoint(g,1,"climate")&&loadCheckpoint(resumed,1,extra));
        auto frame=resumed.career.climate(resumed.ticks,resumed.nav.seed);
        assert(extra=="climate"&&resumed.career.weatherMode()==sky&&resumed.career.lightMode==cycling);
        assert(frame.light==1&&frame.lightSeconds==1&&frame.nextLight==2);
    }
    c.lightMode=5;assert(!saveCheckpoint(g,1,"bad"));
    c.lightMode=0;c.fixedSky=1;assert(!saveCheckpoint(g,1,"bad"));
    clearCheckpoint(1);
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",old.empty()?nullptr:old.c_str()));
    assert(fs::remove(temp/L"Abner")&&fs::remove(temp));
    std::cout<<"Weather, day phases, fog terrain, radar, sonar, recon and checkpoint restore passed\n";
}
