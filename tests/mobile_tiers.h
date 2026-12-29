#pragma once
#include "../src/crew.h"
#include "templates.h"

static void mobileTierTests(){
    using namespace riven;
    auto nearValue=[](float a,float b){return fabsf(a-b)<.001f;};
    Game g;
    g.bots[0]=g.bots[1]=false;
    auto& us=g.team[0];
    auto setup=[&]{
        g.reset(false);
        g.find(0,HQ)->tier=3;
        g.add(0,Core,{24,97});
        g.add(0,Power,{12,106}).tier=3;
        us.metal=10000;
        g.economy();
    };
    int checked=0;
    for(int i=0;i<MeshCount;++i){
        Kind k=Kind(i);
        if(!trainedUnit(k))continue;
        ++checked;
        setup();
        auto& unit=g.add(0,k,{42,95});
        auto& peer=g.add(1,k,{60,96});
        g.economy();
        int demand=us.load;
        float service=g.serviceRate(unit),training=g.trainingRate(unit),damage=strikeDamage(unit,peer);
        assert(unit.tier==1&&unit.type().hp==spec[k].hp);
        for(int n=1;n<=2;++n){
            int price=unit.upgradeCost();
            assert(price%5==0&&price>=.4f*n*spec[k].cost-.001f&&price<.4f*n*spec[k].cost+5);
            assert(crystalCost(unit)==(flagship(k)?5:2)*n);
            unit.hp=2;
            float metal=us.metal;
            assert(g.upgrade(unit).empty()&&us.metal==metal-price&&us.load==demand);
            assert(unit.level()==n+1&&unit.hp==unit.type().hp&&nearValue(unit.hp,spec[k].hp*(1+.10f*n)));
            assert(peer.level()==1&&peer.hp==spec[k].hp&&peer.type().damage==spec[k].damage);
            if(k==ShieldPack){
                assert(nearValue(unit.shieldLimit(),240+48.f*n)&&unit.shield==240&&unit.shieldReach()==8+n);
            }else if(k==Engineer){
                assert(nearValue(unit.workRate(),1+.12f*n)&&nearValue(repairRate(g,unit),9*unit.workRate()));
            }else if(k==Ferry)assert(nearValue(unit.type().speed,spec[k].speed*(1+.12f*n)));
            else if(k==Sweeper||k==Salvager||k==Valkyrie)assert(!damage&&unit.type().hp>spec[k].hp);
            else assert(damage>0&&nearValue(strikeDamage(unit,peer),damage*(1+.08f*n)));
            if(k==Leviathan)assert(g.serviceRate(unit)==service&&g.trainingRate(unit)==training);
        }
        assert(!g.upgrade(unit).empty()&&!unit.upgradeCost()&&!crystalCost(unit));
        assert(us.completedUpgrades==2&&g.lesson.tiers.empty());
    }
    assert(checked==29);

    // Fund the selected unit first. Pending work must wait for its owner
    // to return from transport and for the required infrastructure.
    setup();
    auto& hq=*g.find(0,HQ);
    auto& other=g.add(0,Tank,{50,95});
    auto& chosen=g.add(0,Tank,{51,97});
    auto& transport=g.add(0,Ferry,{50,95});
    auto& rival=g.add(1,Tank,{82,95});
    hq.tier=1;g.economy();
    assert(!g.upgrade(chosen).empty());
    hq.tier=2;g.economy();
    g.career.enabled=true;us.crystals=2;us.metal=45;
    chosen.hp=other.hp=10;
    auto batch=g.upgradeGroup(chosen,true);
    assert(batch.count==2&&batch.pending==1&&batch.cost==90&&batch.crystals==4);
    assert(chosen.tier==2&&other.upgradePending&&!us.metal&&!us.crystals);
    assert(rival.tier==1&&!rival.upgradePending&&!g.upgrade(chosen).empty());
    other.carrier=transport.id;
    us.metal=200;us.crystals=2;
    g.step();
    assert(other.tier==1&&other.hp==10&&other.upgradePending&&!g.upgrade(other).empty());
    other.carrier=0;g.step();
    assert(other.tier==2&&!other.upgradePending&&other.hp==other.type().hp&&!us.crystals);
    hq.tier=3;g.economy();
    assert(g.upgrade(chosen).empty()&&chosen.upgradePending);
    auto& core=*g.find(0,Core);
    us.crystals=4;core.progress=.9f;g.step();
    assert(chosen.tier==2&&chosen.upgradePending&&us.crystals==4);
    core.progress=1;g.step();
    assert(chosen.tier==3&&!chosen.upgradePending&&!us.crystals&&g.lesson.tiers.empty());
    assert(g.upgrade(other).empty()&&g.cancelUpgrades(other)==1&&!other.upgradePending);

    // Docked aircraft retain paid hull upgrades and pending jobs through
    // deck repairs, then resume payment only after launch.
    setup();
    auto& leviathan=g.add(0,Leviathan,g.harbor[0]);
    auto& jet=g.add(0,Jet,leviathan.p);
    assert(g.upgrade(jet).empty()&&g.land(jet,leviathan).empty());
    us.metal=0;assert(g.upgrade(jet).empty()&&jet.upgradePending);
    g.step();assert(jet.carrier==leviathan.id);
    us.metal=300;jet.hp=jet.type().hp-.5f;g.step();
    assert(jet.hp==jet.type().hp&&jet.tier==2&&jet.upgradePending);
    assert(g.launch(leviathan).size()==1);g.step();
    assert(jet.tier==3&&!jet.upgradePending&&jet.hp==jet.type().hp);

    // Meeting a wave quota, joining a regiment and loading passengers each
    // create new T1 units, including when a veteran of that type is present.
    setup();
    auto& veteranTank=g.add(0,Tank,{55,96});
    auto& factory=g.add(0,Factory,{37,98});
    auto& field=g.add(0,Field,{46,95});
    assert(g.upgrade(veteranTank).empty());
    Order move{{90,97}};
    assert(queueRecipe(g,{factory.id},{0,1},&move).added==1);
    factory.queue.front().squad=3;
    factory.built=spec[Tank].seconds;
    g.step();
    auto& fresh=g.all.back();
    assert(fresh.k==Tank&&fresh.tier==1&&fresh.hp==spec[Tank].hp&&g.sent==1);
    assert(!g.officer.arrivals.empty()&&g.officer.arrivals.back().second==fresh.id);
    assert(g.enqueue(field,Ferry,false,true).empty());
    field.built=field.queue.front().seconds();
    g.step();
    auto* drop=g.find(0,Ferry);
    assert(drop&&drop->tier==1&&g.cargoCount(*drop)==cargoCapacity);
    for(auto& passenger:g.all)if(passenger.carrier==drop->id)
        assert(passenger.tier==1&&passenger.hp==spec[passenger.k].hp);
    std::cout<<"Mobile upgrades across 29 units, group payments, docking and new recruits passed\n";
}
