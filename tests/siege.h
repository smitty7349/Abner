#pragma once
#include "grand_front.h"

static void checkSiege(){
    using namespace riven;
    Game g;g.bots[1]=false;
    auto deploy=[&]()->Entity&{
        auto& gun=g.add(0,Arty,{22,96});
        gun.tier=3;gun.experimental=true;gun.hp=gun.type().hp;
        return gun;
    };
    auto& gun=deploy();
    int source=gun.id;
    auto& target=g.add(1,Factory,{150,96});
    int center=target.id;
    V p=target.p;
    assert(dist(p,gun.p)>100&&dist(p,gun.p)<160&&gun.type().range==160);
    g.scan();g.fight(gun);
    assert(!target.sight&&g.barrages.empty());
    g.add(0,Radar,p-V{36,0});g.scan();g.fight(gun);
    assert(target.sight==1&&g.barrages.empty());
    auto& scout=g.add(0,Engineer,p+V{0,7});int friendly=scout.id;
    int nearSite=g.add(1,Core,p-V{8,0}).id;
    int outside=g.add(1,Core,p-V{13,0}).id;
    int plane=g.add(1,Ferry,p).id;
    // This closer contact would win a pure distance contest even with
    // ordinary artillery's focus bonus. The clicked site must take priority.
    int decoy=g.add(1,Core,gun.p-V{10,0}).id;
    g.scan();
    assert(target.sight==2&&g.get(decoy)->sight==2&&g.command(gun,p,false,center));
    g.fight(gun);g.fight(gun);
    assert(g.barrages.size()==1&&gun.cd==16&&target.hp==spec[Factory].hp);
    assert(!dist(g.barrages[0].p,p)&&g.barrages[0].source==source&&g.barrages[0].until==60);
    for(int i=0;i<20;++i)g.step();
    grand_front::resume(g);
    assert(g.get(source)->experimental&&g.barrages.size()==1&&g.barrages[0].until==60);
    for(int i=20;i<59;++i)g.step();
    assert(g.barrages.size()==1&&g.get(center)->hp==spec[Factory].hp);
    g.step();
    assert(g.barrages.empty()&&g.get(center)->hp==spec[Factory].hp-320);
    assert(g.get(nearSite)->hp==spec[Core].hp-160&&g.get(outside)->hp==spec[Core].hp);
    assert(g.get(decoy)->hp==spec[Core].hp&&g.get(friendly)->hp==spec[Engineer].hp&&g.get(plane)->hp==spec[Ferry].hp);
    assert(std::count_if(g.fx.begin(),g.fx.end(),[](auto& f){return f.burst;})==7);
    g.step();assert(g.get(center)->hp==spec[Factory].hp-320&&g.barrages.empty());

    // An automatic coastal shot stays over the marked water after the gun
    // is lost. A ship can escape the circle. A submerged unit is safe inside.
    g.reset(false);
    auto& coast=deploy();
    auto& ship=g.add(1,Ship,{96,42});int hull=ship.id;
    V mark=ship.p;
    g.add(0,Jet,mark);g.scan();g.fight(coast);
    assert(g.barrages.size()==1&&!dist(g.barrages[0].p,mark));
    ship.p=g.nav.snap(mark+V{28,0},Sea);
    assert(dist(ship.p,mark)>barrageRadius);
    int yard=g.add(1,Yard,mark).id;
    int sub=g.add(1,Sub,mark+V{4,0}).id;
    assert(dist(g.get(sub)->p,mark)<barrageRadius);
    g.hit(coast,10000,1);
    for(int i=0;i<60;++i)g.step();
    assert(!g.find(0,Arty)&&g.barrages.empty()&&g.get(yard)->hp==spec[Yard].hp-320);
    assert(g.get(hull)->hp==spec[Ship].hp&&g.get(sub)->hp==spec[Sub].hp);
}
