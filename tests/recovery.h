#pragma once
#include "../src/game.h"

static void checkRecovery(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    V spot={58,96};
    auto wreck=[&](int side,Kind k){
        auto& victim=g.add(side,k,spot);
        int id=victim.id;
        g.hit(victim,10000);
        g.step();
        assert(!g.get(id)&&!g.recovery.wrecks.empty()&&g.recovery.wrecks.back().id==id);
    };
    // Unknown losses do not reveal an enemy position. Exploring the
    // location exposes it. Two workers can never claim the same payout.
    wreck(1,Tank);
    auto& r=g.recovery;
    assert(!r.visible(g,r.wrecks.front())&&r.visible(g,r.wrecks.front(),1));
    auto& a=g.add(0,Engineer,spot+V{3,0});
    auto& b=g.add(0,Engineer,spot-V{3,0});
    assert(!r.order(g,a,spot));
    run(g,1);
    assert(r.order(g,a,spot)&&r.order(g,b,spot));
    float metal=g.team[0].metal;
    run(g,2.1f);
    assert(r.wrecks.empty()&&a.orders.empty()&&b.orders.empty());
    assert(g.team[0].rareEarths==1&&g.pickups.back().rareEarths==1);
    assert(fabsf(g.team[0].metal-metal-2.1f*g.team[0].income-26)<.02f);

    g.reset(false);
    wreck(0,Tank);
    g.add(0,Salvager,spot);
    metal=g.team[0].metal;
    run(g,5);
    assert(r.wrecks.empty()&&fabsf(g.team[0].metal-metal-5*g.team[0].income-52)<.02f);
    assert(g.find(0,Salvager)->merit==1);
    assert(!g.team[0].rareEarths);
    g.reset(false);
    wreck(1,Arty);
    g.add(0,Salvager,spot);
    run(g,5);
    assert(r.wrecks.empty()&&g.team[0].rareEarths==2&&g.pickups.back().rareEarths==2);
    // A bot can target known friendly losses, but cannot follow an unseen
    // enemy wreck across the map. Hold back its ordinary strategic loop.
    g.reset(false);
    g.bots[1]=true;g.team[1].think=100;
    wreck(0,Tank);
    auto& scout=g.add(1,Salvager,spot+V{20,0});
    run(g,5);
    assert(scout.orders.empty()&&!r.visible(g,r.wrecks.front(),1));
    r.wrecks.front().known|=2;
    run(g,1);
    assert(!scout.orders.empty()&&scout.orders.front().recover==r.wrecks.front().id);
    run(g,7);
    assert(r.wrecks.empty()&&scout.merit==1&&g.team[1].rareEarths==1);
    g.bots[1]=false;
    g.reset(false);
    wreck(0,Tank);
    g.ticks=r.wrecks.front().until-1;
    g.step();
    assert(r.wrecks.empty());

    // The second crawler must not dismantle a reserved chassis even when
    // the first has to wait for power. Rebuilt losses cannot be recycled.
    g.reset(false);
    wreck(0,Tank);
    auto& crawler=g.add(0,Salvager,spot);
    crawler.tier=3;
    g.add(0,Salvager,spot+V{5,0});
    g.add(0,Engineer,{35,92});
    assert(r.order(g,crawler,spot));
    run(g,7);
    assert(!g.find(0,Tank)&&r.wrecks.size()==1&&!crawler.orders.empty());
    g.add(0,Power,{25,95});
    g.step();
    auto* restored=g.find(0,Tank);
    assert(restored&&restored->rebuilt&&restored->hp==spec[Tank].hp*.5f);
    assert(g.team[0].load==7&&r.wrecks.empty()&&crawler.orders.empty());
    g.hit(*restored,10000);
    g.step();
    assert(r.wrecks.empty());
    // Even a tier 3 crawler cannot duplicate a flagship, restore an
    // opponent's hull, or bypass a Tech Core for heavy equipment.
    g.reset(false);
    wreck(0,Behemoth);
    auto& veteran=g.add(0,Salvager,spot);
    veteran.tier=3;
    assert(r.order(g,veteran,spot));
    run(g,2.1f);
    assert(r.wrecks.empty()&&!g.find(0,Behemoth));
    wreck(1,Tank);
    run(g,1);
    assert(r.order(g,*g.find(0,Salvager),spot));
    run(g,2.1f);
    assert(!g.find(0,Tank)&&r.wrecks.empty());
    wreck(0,Arty);
    assert(r.order(g,*g.find(0,Salvager),spot));
    run(g,6.5f);
    assert(!g.find(0,Arty)&&!r.wrecks.empty());
    g.add(0,Power,{25,95});
    g.add(0,Core,{35,95});
    g.step();
    assert(g.find(0,Arty)&&g.find(0,Arty)->rebuilt);

    // No hijacking healthy units. Repairs interrupt a live channel, and a
    // successful conversion releases the previous owner's orders and ID.
    g.reset(false);
    auto& tech=g.add(0,Engineer,spot+V{3,0});
    auto& foe=g.add(1,Truck,spot);
    int old=foe.id;
    g.scan();
    foe.hp=1;
    assert(!r.order(g,tech,spot,false,old));
    tech.tier=2;
    assert(r.order(g,tech,spot,false,old));
    run(g,2);
    assert(g.get(old)&&!tech.orders.empty());
    foe.hp=foe.type().hp;
    g.step();
    assert(tech.orders.empty()&&!r.order(g,tech,spot,false,old));
    foe.hp=25;
    assert(r.order(g,tech,spot,false,old));
    run(g,4.1f);
    auto* captured=g.find(0,Truck);
    assert(!g.get(old)&&captured&&captured->hp==25&&captured->orders.empty());
    assert(r.wrecks.empty()&&!g.team[1].units&&g.team[0].units==2);
    auto& transport=g.add(1,LandingShip,spot);
    transport.hp=20;
    g.add(1,Tank,spot).carrier=transport.id;
    g.scan();
    assert(!r.order(g,*g.find(0,Engineer),spot,false,transport.id));

    g.load(MapId::Badlands);
    assert(!r.ruins.empty());
    auto& site=r.ruins.front();
    auto& restorer=g.add(0,Engineer,site.p+V{3,0});
    assert(!r.order(g,restorer,site.p));
    restorer.tier=2;
    assert(r.order(g,restorer,site.p));
    run(g,6.1f);
    assert(site.claimed&&g.find(0,site.k)&&!r.order(g,restorer,site.p));
    g.load(MapId::Sound);
    assert(r.ruins.empty()&&r.wrecks.empty()&&r.message.empty());
}
