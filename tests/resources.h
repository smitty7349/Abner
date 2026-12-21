#pragma once
#include "../src/game.h"

static void checkResources(){
    using namespace riven;
    Game g;
    auto& us=g.team[0];
    auto& ai=g.team[1];
    auto restart=[&](){
        g.reset(false);
        g.bots[1]=false;
        g.career.enabled=true;
        g.cover.assign(g.nav.N,{});
    };
    restart();
    for(int side:{0,1}){
        auto& t=g.team[side];
        assert(t.crystals==5&&t.biomass==0&&!t.boostTicks);
        auto& walker=g.add(side,Engineer,g.nav.mirror({60,98},side));
        auto& tile=g.cover[g.nav.cell(walker.p)];
        tile.rocks=2;tile.trees=3;walker.moving=true;
        float before=t.metal;
        g.clearGround(walker);g.clearGround(walker);
        assert(t.crystals==5&&t.biomass==0&&t.metal==before+7);
        auto& other=g.add(side,Engineer,g.nav.mirror({50,98},side));
        auto& next=g.cover[g.nav.cell(other.p)];
        next.rocks=8;next.trees=17;other.moving=true;
        g.clearGround(other);
        assert(t.crystals==6&&t.biomass==2&&t.metal==before+40);
        auto& idle=g.add(side,Engineer,g.nav.mirror({70,98},side));
        auto& more=g.cover[g.nav.cell(idle.p)];
        more.rocks=more.trees=5;
        g.clearGround(idle);idle.moving=true;g.clearGround(idle);
        assert(t.crystals==6&&t.biomass==2);
    }

    // Passive income counts completed mines, operational HQs and scoring
    // posts, even if a team has no mobile units left to harvest with.
    restart();
    g.add(0,Mine,g.seams[0]);
    g.add(0,Mine,g.seams[1]).progress=.75f;
    g.beacons[0].owner=1;
    g.beacons[1].owner=0;
    g.beacons[1].weight={1,1,0,0};
    g.economy();
    for(int tick=0;tick<60*ticksPerSecond;++tick)updateResources(g);
    assert(us.crystals==6&&ai.crystals==5&&us.biomass==0&&ai.biomass==1);
    for(int tick=0;tick<60*ticksPerSecond;++tick)updateResources(g);
    assert(us.crystals==8&&ai.crystals==6&&us.biomass==0&&ai.biomass==2);
    ai.crystals=ai.biomass=resourceCap;
    updateResources(g);
    assert(ai.crystals==resourceCap&&ai.biomass==resourceCap&&!ai.crystalTicks&&!ai.biomassTicks);

    // Upgrades consume both resources together, including group orders.
    restart();
    us.metal=4000;
    auto& hq=*g.find(0,HQ);
    auto& first=g.add(0,Power,{12,106});
    auto& second=g.add(0,Power,{16,106});
    g.add(0,Core,{30,108});
    g.economy();
    assert(g.upgrade(hq).empty()&&hq.tier==2&&!us.crystals);
    float before=us.metal;
    assert(g.upgrade(hq).empty()&&hq.upgradePending&&us.metal==before);
    us.crystals=9;us.crystalTicks=120*ticksPerSecond-1;us.metal=0;
    g.step();
    assert(us.crystals==10&&hq.upgradePending);
    us.metal=4000;g.step();
    assert(!hq.upgradePending&&hq.tier==3&&us.crystals==0);
    second.tier=2;
    second.hp-=42;
    us.crystals=5;
    auto batch=g.upgradeGroup(first,false);
    assert(batch.count==2&&batch.crystals==15&&us.crystals==5);
    batch=g.upgradeGroup(first,true);
    assert(first.tier==2&&!first.upgradePending&&batch.pending==1&&second.upgradePending);
    assert(!us.crystals&&second.hp<second.type().hp);
    us.crystals=10;g.step();
    assert(!second.upgradePending&&second.tier==3&&!us.crystals&&second.hp==second.type().hp);
    assert(g.upgrade(first).empty()&&g.cancelUpgrades(first)==1);
    us.crystals=4;g.step();
    assert(first.tier==2&&us.crystals==4);

    // A single charge accelerates every active production line. Unpaid
    // work cannot drain the bank and empty queues preserve unused time.
    restart();
    auto& home=*g.find(0,HQ);
    auto& line=g.add(0,Factory,{40,100});
    g.add(0,Power,{12,106});
    us.biomass=4;us.metal=0;g.economy();
    assert(g.enqueue(line,Tank).empty()&&g.enqueue(home,Engineer).empty());
    g.step();
    assert(!us.boosting&&!us.boostTicks&&us.biomass==4);
    us.metal=5000;g.step();
    assert(us.boosting&&us.boostTicks==boostDuration-1&&!us.biomass);
    assert(line.built==dt*biomassRate&&home.built==line.built);
    g.cancel(home);g.cancel(line);
    for(int i=0;i<100;++i)g.step();
    assert(!us.boosting&&us.boostTicks==boostDuration-1);
    assert(g.enqueueBatch({line.id},Tank,10).added==10);
    float expected=10*spec[Tank].seconds-(biomassRate-1)*us.boostTicks*dt;
    assert(fabsf(g.queueSeconds(line)-expected)<.001f);
    for(int i=0;i<boostDuration-1;++i)g.step();
    assert(!us.boostTicks);
    g.step();
    assert(!us.boosting&&g.trainingRate(line)==1);

    // Standard matches keep their previous costs, payouts and training rates.
    restart();g.career.enabled=false;
    us.crystals=0;us.biomass=4;
    auto& base=*g.find(0,HQ);
    assert(g.upgrade(base).empty()&&base.tier==2);
    assert(g.enqueue(base,Engineer).empty());
    g.step();
    assert(us.biomass==4&&!us.boosting&&g.trainingRate(base)==1.5f);
}
