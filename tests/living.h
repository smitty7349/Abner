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
#pragma pop_macro("assert")

static void checkLiving(){
    Game g;g.bots[1]=false;
    auto& field=g.field;
    // A live line needs a depot, and every relay needs its own upstream link.
    auto& depot=g.add(0,Depot,{15,99});
    auto& truck=g.add(0,Truck,{44,99});
    auto& relay=g.add(0,Truck,{76,99});
    auto& tank=g.add(0,Tank,{87,99});
    field.supply(g);
    assert(truck.suppliedBy==depot.id&&relay.suppliedBy==truck.id&&tank.suppliedBy==relay.id);
    assert(fabsf(g.reloadDelay(tank)-spec[Tank].delay*.85f)<.001f);
    g.hit(truck,1000,1);field.supply(g);
    assert(!tank.suppliedBy&&!relay.suppliedBy&&g.reloadDelay(tank)==spec[Tank].delay);
    g.reset(false);g.bots[1]=false;
    // A wreck bends the route of a tank. Removing it frees the straight line.
    auto& moving=g.add(0,Tank,{45,99});
    g.recovery.wrecks.push_back({300,Tank,{47,99},100,0,1});
    g.steer(moving,{60,99},0);
    assert(fabsf(moving.p.z-99)>.01f);
    moving.p={45,99};g.recovery.wrecks.clear();
    g.steer(moving,{60,99},0);assert(moving.p.z==99);

    g.reset(false);g.bots[1]=false;
    auto& worker=g.add(0,Engineer,{96.5f,73.5f});
    auto crossing=field.survey(g.nav,worker.p);
    assert(sq(crossing.b-crossing.a)>0);
    assert(g.access(Tank,crossing.a,crossing.b)==Access::Ferry);
    g.team[0].metal=99;
    field.order(g,&worker,7201);assert(!g.hasLiving()&&g.team[0].metal==99);
    g.team[0].metal=1000;
    field.order(g,&worker,7201);
    assert(g.team[0].metal==900&&field.spans.size()==1&&field.spans[0].until==FieldState::pontoonTicks);
    assert(g.access(Tank,crossing.a,crossing.b)==Access::Direct);
    assert(g.nav.ok(g.nav.cell(crossing.center()),Sea));
    auto& armor=g.add(0,Tank,crossing.a);
    V inland=crossing.b+norm(crossing.b-crossing.a)*4;
    assert(g.command(armor,inland));
    for(int n=0;n<300&&!armor.orders.empty();++n)g.step();
    assert(armor.orders.empty()&&dist(armor.p,inland)<1.5f&&g.nav.depth[g.nav.cell(armor.p)]>.58f);
    // Trigger a real shot, then use a fixed stand of trees to isolate wind.
    auto& gun=g.add(0,Arty,{43,97});
    auto& target=g.add(1,Factory,{60,97});target.sight=2;
    g.fight(gun);
    assert(!field.scars.empty()&&g.cover[g.nav.cell(target.p)].craters);
    int center=g.nav.cell({90,102});
    field.flames.clear();
    for(auto& tile:g.cover)tile.trees=0;
    for(int i:{center,center-4,center+4}){
        g.cover[i].spent=false;g.cover[i].trees=1;
    }
    field.blast(g,g.nav.pos(center),0);
    assert(field.flames.size()==3);
    // Leave a single fire at center with fresh trees only on the next tick.
    field.flames.clear();g.cover[center].spent=false;
    field.blast(g,g.nav.pos(center),0);
    g.cover[center-4].spent=g.cover[center+4].spent=false;
    assert(field.flames.size()==1);
    int until=field.flames.front().until;
    while(g.ticks<until-FieldState::burnTicks+3*ticksPerSecond)g.step();
    assert(g.cover[center+4].spent&&!g.cover[center-4].spent);
    // Save to a separate local directory, validate before replacing any file.
    namespace fs=std::filesystem;
    std::wstring old(32768,L'\0');
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",old.data(),DWORD(old.size()));
    assert(n<old.size());old.resize(n);
    auto root=fs::temp_directory_path()/(L"Abner-living-"+std::to_wstring(GetCurrentProcessId())+
                                         L"-"+std::to_wstring(GetTickCount64()));
    if(!fs::create_directory(root)||!SetEnvironmentVariableW(L"LOCALAPPDATA",root.c_str()))std::exit(1);
    assert(saveCheckpoint(g,0,"living"));
    Game restored;string extra;
    assert(loadCheckpoint(restored,0,extra)&&extra=="living");
    assert(restored.field.flames.size()==field.flames.size()&&restored.field.flames.front().until==until);
    assert(restored.cover[center].craters&&restored.access(Tank,crossing.a,crossing.b)==Access::Direct);
    restored.field.spans[0].a.x=-1;
    assert(!saveCheckpoint(restored,0,"invalid")&&loadCheckpoint(restored,0,extra));
    clearCheckpoint(0);
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",old.empty()?nullptr:old.c_str()));
    assert(fs::remove(root/L"Abner")&&fs::remove(root));
    field.spans[0].until=g.ticks+1;armor.p=crossing.center();
    g.step();
    assert(!field.spans[0].hp&&g.nav.ok(g.nav.cell(armor.p),Land));
    assert(g.access(Tank,crossing.a,crossing.b)==Access::Ferry);
    worker.p=crossing.center();worker.moving=false;worker.orders.clear();
    field.order(g,&worker,7202);
    assert(field.spans.size()==1&&field.spans[0].hp==260&&!field.spans[0].until);
    gun.p=crossing.a;
    for(int i=0;i<4;++i){gun.cd=0;field.order(g,&gun,7203);}
    assert(!field.spans[0].hp&&g.access(Tank,crossing.a,crossing.b)==Access::Ferry);
    field.blast(g,g.nav.pos(center),1,true);
    assert(g.cover[center-4].spent&&g.cover[center-4].cleared);
    g.career.weather=false;g.career.fixedSky=2;
    run(g,1);assert(field.flames.empty());
    g.reset(false);
    assert(!g.hasLiving()&&g.nav.deck.empty()&&!g.cover[center].craters);
    std::cout<<"Living battlefield, crossings, fire, supply links and checkpoint validation passed\n";
}
