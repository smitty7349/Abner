#pragma once
#include "game.h"

static void battleEconomyTests(){
    using namespace riven;
    Game g;
    V spot{58,96};
    auto& earned=g.armies[0].combat;
    auto& stock=g.team[0].metal;
    auto& enemy=g.add(1,Tank,spot);
    auto& gun=g.add(0,Turret,spot+V{3,0});
    auto& worker=g.add(0,Engineer,spot);
    auto& crawler=g.add(0,Salvager,spot);
    Wreck debris{enemy.id,Tank,spot,1000,1,3};
    g.difficulty=Difficulty::Easy;
    assert(g.bountyFor(0,enemy).metal==10&&g.bountyFor(0,enemy).xp==3);
    assert(g.scrapValue(worker,debris)==26&&g.scrapValue(crawler,debris)==52);
    g.difficulty=Difficulty::Medium;
    assert(g.bountyFor(0,enemy).metal==11&&g.scrapValue(worker,debris)==28);
    g.difficulty=Difficulty::Hard;
    assert(g.bountyFor(0,enemy).metal==13&&g.scrapValue(crawler,debris)==65);
    assert(g.bountyFor(1,worker).xp==0&&g.bountyFor(1,worker).metal==int(spec[Engineer].cost)/10);
    enemy.tier=3;enemy.merit=18;enemy.sight=2;
    assert(g.bountyFor(0,enemy).metal==26&&g.bountyFor(0,enemy).xp==38);
    float start=stock;
    g.damageFrom(gun,enemy,1);
    assert(!earned.kills&&stock==start);
    g.damageFrom(gun,enemy,10000);
    g.damageFrom(gun,enemy,10000);
    g.hit(enemy,10000,0);
    assert(stock==start+26&&earned.kills==1&&earned.destroyedValue==105);
    assert(earned.upgraded==1&&earned.veterans==1&&!earned.flagships&&earned.xp==38);
    assert(g.combatNotices.size()==1&&g.combatNotices[0].earned.metal==26);
    // A single wreck can pay exactly one collector. Own debris keeps its base rate.
    g.recovery.wrecks.push_back(debris);
    assert(g.recovery.order(g,crawler,spot));
    for(int i=0;i<Recovery::scrapTicks;++i)g.recovery.work(g,crawler);
    assert(earned.salvage==65&&earned.bounty==26&&stock==start+91);
    assert(g.recovery.wrecks.empty()&&!g.recovery.order(g,crawler,spot));
    debris.side=0;
    assert(g.scrapValue(crawler,debris)==52&&g.scrapValue(worker,debris)==26);
    g.reset(false);
    assert(!earned.kills&&!earned.salvage&&!earned.xp&&g.combatNotices.empty());
    start=stock;
    g.hit(g.add(0,Tank,spot),10000,0);
    g.hit(g.add(1,Factory,spot),10000,0);
    g.hit(g.add(1,Tank,spot),10000);
    g.practice=true;g.hit(g.add(1,Tank,spot),10000,0);g.practice=false;
    g.combatRewards=false;g.hit(g.add(1,Tank,spot),10000,0);g.combatRewards=true;
    assert(!earned.kills&&!earned.bounty&&stock==start);
    // All sides have the same basic bounty. Indirect losses count in the
    // economy, separately from the army report's direct unit victories.
    g.reset(false);g.difficulty=Difficulty::Easy;
    auto& miner=g.add(0,Tank,spot);
    miner.hp=1;
    g.pulses.push_back({miner.p,1,g.targetClass(miner)!=OnLand,false});
    int minerId=miner.id;g.step();
    assert(!g.get(minerId)&&g.armies[1].combat.kills==1&&g.armies[1].combat.bounty==10);
    assert(!g.armies[1].combat.xp);
    auto& flak=g.add(1,Truck,spot);flak.hp=1;
    auto& reactor=g.add(1,Power,spot);
    g.hit(reactor,9999,0);
    assert(flak.hp<=0&&earned.kills==1&&earned.destroyedValue==85&&!earned.flagships);
    assert(g.combatNotices.empty()); // No intelligence from blind shots.
    // Nuclear blasts, fallout and chained explosions must not pay for
    // friendly victims or pay twice when overlapping targets are hit.
    g.reset(false);
    auto& payload=g.team[0].nuke;
    payload.stage=NukeStage::Incoming;payload.target=spot;payload.remaining=0;
    auto& ship=g.add(1,LandingShip,spot);
    auto& carried=g.add(1,Arty,spot+V{40,0});carried.carrier=ship.id;
    auto& ours=g.add(0,Truck,spot);
    int carrierId=ship.id,cargoId=carried.id,allyId=ours.id;g.step();
    assert(!g.get(carrierId)&&!g.get(cargoId)&&!g.get(allyId)&&earned.kills==2);
    assert(earned.destroyedValue==475&&g.fallout.size()==1&&g.fallout[0].side==0);
    auto& wrecks=g.recovery.wrecks;
    auto hull=std::find_if(wrecks.begin(),wrecks.end(),[&](const Wreck& w){return w.id==carrierId;});
    assert(hull!=wrecks.end()&&g.combatNotices.size()==1&&sq(g.combatNotices.front().p-hull->p)<.01f);
    assert(g.combatNotices.front().earned.metal==earned.bounty&&g.combatNotices.front().earned.xp==earned.xp);
    g.fallout.push_back(g.fallout.front());
    auto& late=g.add(1,Jet,spot);late.hp=.01f;
    int jetId=late.id;g.step();g.step();
    assert(!g.get(jetId)&&earned.kills==3);
    g.reset(false);
    g.difficulty=Difficulty::Hard;
    auto& attacker=g.add(0,Tank,spot);
    earned.xp=995;
    auto& heavy=g.add(1,Behemoth,spot);
    heavy.merit=6;heavy.tier=2;
    assert(g.bountyFor(0,heavy).xp==5);
    g.damageFrom(attacker,heavy,100000);
    assert(earned.xp==1000&&earned.flagships==1&&earned.kills==1&&earned.veterans==1);
    assert(earned.upgraded==1&&g.armies[0].defeats[Tank]==1);
    int before=earned.bounty;
    g.damageFrom(attacker,g.add(1,Tank,spot),10000);
    assert(earned.bounty>before&&earned.xp==1000&&earned.valid());
    for(int i=0;i<MeshCount;++i)if(trainedUnit(Kind(i))){
        auto& target=g.add(1,Kind(i),spot);
        target.merit=18;target.tier=3;debris.k=target.k;debris.side=1;
        auto& helper=g.add(0,Salvager,spot);
        assert(g.bountyFor(0,target).metal+g.scrapValue(helper,debris)<spec[i].cost);
    }
    g.lineup(1);
    g.configureDuel(3); // Host and guest against a third, computer-controlled army.
    for(auto level:{Difficulty::Easy,Difficulty::Medium,Difficulty::Hard}){
        g.difficulty=level;
        const int expected=level==Difficulty::Hard?125:level==Difficulty::Medium?110:100;
        assert(g.rewardPercent(0,2)==expected&&g.rewardPercent(1,2)==expected);
        assert(g.rewardPercent(0,1)==100&&g.rewardPercent(1,0)==100);
        assert(g.rewardPercent(2,0)==100&&g.rewardPercent(2,2)==100);
    }
    std::cout<<"Combat payouts, indirect attribution, XP cap and salvage limits passed\n";
}
