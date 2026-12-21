#pragma once
#include "game.h"

static void checkSalvos(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    auto closeTo=[](float a,float b){return fabsf(a-b)<.001f;};
    for(Kind k:{Leviathan,Behemoth,Tempest}){
        g.reset(false);
        auto& unit=g.add(0,k,g.nav.middle);
        auto& nearSite=g.add(1,Core,{98,60});
        auto& site=g.add(1,Core,{90,60});
        auto& ship=g.add(1,Ship,{96,49});
        auto& jet=g.add(1,Jet,{96,65});
        auto& sub=g.add(1,Sub,{96,51});
        auto& hidden=g.add(1,Jet,{96,61});
        hidden.sight=1;
        for(auto* e:{&nearSite,&site,&ship,&jet,&sub})e->sight=2;
        assert(g.targetClass(site)==OnLand&&g.targetClass(ship)==OnWater);
        // Keep all three targets alive to test the cooldowns as well as damage.
        site.hp=ship.hp=jet.hp=1000;
        assert(unit.setStance(Stance::Attack)&&jet.setStance(Stance::Defense));
        assert(g.command(unit,site.p,false,site.id));
        g.fight(unit);
        float strength=spec[k].damage*1.1f;
        assert(closeTo(1000-site.hp,strength*(k==Behemoth?1.f:.4f)));
        assert(closeTo(1000-ship.hp,strength*(k==Leviathan?1.f:.4f)));
        assert(closeTo(1000-jet.hp,strength*(k==Tempest?1.f:.4f)*.9f));
        assert(nearSite.hp==spec[Core].hp&&sub.hp==spec[Sub].hp&&hidden.hp==spec[Jet].hp);
        assert(unit.landCd>0&&unit.waterCd>0&&unit.airCd>0&&g.fx.size()==3);
        unit.orders.clear();
        assert(!g.idle(unit));
        g.fight(unit);
        assert(g.fx.size()==3);
    }

    // A new class can respond immediately while another class is cooling down.
    g.reset(false);
    auto& unit=g.add(0,Leviathan,g.nav.middle);
    auto& site=g.add(1,Core,{90,60});
    auto& ship=g.add(1,Ship,{96,49});
    auto& wing=g.add(1,Jet,{96,65});
    site.sight=2;ship.sight=1;
    float dmg=unit.type().damage;
    g.fight(unit);
    assert(closeTo(site.hp,spec[Core].hp-dmg)&&unit.landCd>0&&!unit.waterCd&&!unit.airCd);
    ship.sight=2;
    g.fight(unit);
    assert(closeTo(ship.hp,spec[Ship].hp-dmg)&&unit.waterCd>0&&!unit.airCd);
    wing.sight=2;
    g.fight(unit);
    assert(closeTo(wing.hp,spec[Jet].hp-dmg*.4f)&&unit.airCd>0);
    unit.landCd=dt;
    g.step();
    assert(closeTo(site.hp,spec[Core].hp-dmg*1.4f));
    assert(closeTo(ship.hp,spec[Ship].hp-dmg)&&closeTo(wing.hp,spec[Jet].hp-dmg*.4f));
    assert(unit.landCd==unit.type().delay&&closeTo(unit.waterCd,unit.landCd-dt)&&
           closeTo(unit.airCd,unit.landCd-dt));

    // The ordinary cruiser still chooses only one contact.
    auto& cruiser=g.add(0,Cruiser,{96,50});
    float before=wing.hp,hull=ship.hp;
    g.fight(cruiser);
    assert(cruiser.cd>0&&wing.hp<before&&ship.hp==hull);
    std::cout<<"Flagship simultaneous attacks, focus and independent cooldowns passed\n";
}
