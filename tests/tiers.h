#pragma once
#include "game.h"

static void checkTiers(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    auto& team=g.team[0];
    auto closeTo=[](float a,float b){return fabsf(a-b)<.001f;};
    auto blocked=[&](Entity& e){
        int level=e.tier;
        float metal=team.metal,hp=e.hp;
        assert(!g.upgrade(e).empty());
        assert(e.tier==level&&team.metal==metal&&e.hp==hp);
    };
    auto upgradeOne=[&](Entity& e){
        int level=e.tier,cost=e.upgradeCost();
        float metal=team.metal,shield=e.shield,work=e.built;
        e.hp-=10;
        assert(cost>0&&g.upgrade(e).empty());
        assert(e.tier==level+1&&team.metal==metal-cost);
        assert(e.hp==e.type().hp&&e.shield==shield&&e.built==work);
    };

    // The walking and fixed headquarters unlock the same economy.
    for(bool fixed:{false,true}){
        g.stationary=fixed;
        g.reset(false);
        auto& hq=*g.find(0,HQ);
        auto& power=g.add(0,Power,{12,106});
        auto& mine=g.add(0,Mine,g.seams[0]);
        auto& rig=g.add(0,Mine,g.seams[1]);
        auto& factory=g.add(0,Factory,{40,100});
        auto& engineer=g.add(0,Engineer,{44,96});
        g.economy();
        assert(hq.fixed==fixed&&hq.tier==1&&hq.output()==6&&power.output()==12);
        assert(!mine.wet&&rig.wet&&mine.extraction()==4&&rig.extraction()==6);
        assert(team.cap==18&&team.income==12);
        team.metal=20000;
        blocked(factory);
        blocked(engineer);
        hq.reboot=1;blocked(hq);hq.reboot=0;
        hq.hp=500;team.metal=float(hq.upgradeCost()-1);
        assert(g.upgrade(hq).empty()&&hq.upgradePending&&hq.tier==1&&team.metal==319);
        assert(hq.hp==500);
        run(g,.5f);
        assert(!hq.upgradePending&&hq.tier==2&&fabsf(team.metal-(.5f*team.income-1))<.01f);
        assert(hq.hp==hq.type().hp&&hq.output()==9&&g.trainingRate(hq)==1.5f);
        team.metal=20000;
        factory.progress=.5f;blocked(factory);factory.progress=1;
        upgradeOne(factory);upgradeOne(power);upgradeOne(mine);upgradeOne(rig);
        assert(power.output()==18&&mine.extraction()==6&&rig.extraction()==9);
        assert(team.cap==27&&team.income==17);
        blocked(hq);
        auto& core=g.add(0,Core,{16,107});
        core.progress=.9f;g.economy();blocked(hq);
        core.progress=1;g.economy();blocked(factory);
        upgradeOne(hq);upgradeOne(power);upgradeOne(mine);upgradeOne(rig);
        assert(hq.output()==12&&power.output()==24&&mine.extraction()==8&&rig.extraction()==12);
        assert(team.cap==36&&team.income==22&&hq.upgradeCost()==0);
        blocked(hq);blocked(rig);
        core.hp=0;g.economy();blocked(factory);
        assert(team.hqTier==3&&factory.tier==2&&team.cap==36&&team.income==22);
    }

    // A stalled queue has an ETA for the work alone. Speed changes preserve paid work.
    g.reset(true);
    auto& hq=*g.find(0,HQ);
    auto& line=g.add(0,Factory,{40,100});
    g.add(0,Power,{12,106});
    team.metal=0;g.economy();
    assert(g.queueSeconds(line)==0&&g.enqueue(line,Tank).empty()&&g.enqueue(line,Truck).empty());
    float first=spec[Tank].seconds,total=first+spec[Truck].seconds;
    assert(line.job==Job::Metal&&g.queueSeconds(line)==total/2&&g.queueSeconds(line,0)==0);
    team.metal=20000;g.economy();
    assert(g.producing(line)&&team.metal==20000-spec[Tank].cost);
    g.step();
    float paid=line.built;
    assert(closeTo(paid,dt*2));
    upgradeOne(hq);upgradeOne(line);
    assert(line.built==paid&&g.trainingRate(line)==3&&g.producing(line));
    assert(closeTo(g.queueSeconds(line,1),(first-paid)/3));
    assert(closeTo(g.queueSeconds(line),(total-paid)/3));
    g.step();
    assert(closeTo(line.built,paid+dt*3));

    // Only the best completed friendly core affects each clock.
    auto& primary=g.add(0,Core,{16,107});
    auto& spare=g.add(0,Core,{24,107});
    auto& backup=g.add(0,Core,{32,107});
    auto& ship=g.add(0,Leviathan,{52,68});
    g.add(1,Core,{172,15}).tier=3;
    g.add(0,Power,{48,100});
    g.economy();
    upgradeOne(ship); // Hull and weapons improve, deck training gets only the Core bonus.
    upgradeOne(hq);upgradeOne(line);upgradeOne(primary);upgradeOne(spare);
    auto rates=[&](int tier,float training,float building){
        assert(team.coreTier==tier&&line.tier==3);
        assert(closeTo(g.trainingRate(line),4*training));
        assert(closeTo(g.trainingRate(ship),2*training));
        assert(closeTo(g.queueSeconds(line),(total-line.built)/(4*training)));
        assert(closeTo(g.buildRate(0),2*building));
    };
    rates(2,1.1f,1.25f);
    upgradeOne(primary);
    rates(3,1.2f,1.5f);
    auto& worker=g.add(0,Engineer,{51,102});
    auto& site=g.add(0,Radar,{54,102});
    site.progress=0;site.builder=worker.id;
    assert(g.command(worker,site.p,false,site.id));
    g.industry(site);
    assert(closeTo(site.progress,dt*3/site.type().seconds));
    primary.hp=0;g.economy();rates(2,1.1f,1.25f);
    spare.hp=0;g.economy();rates(1,1,1);
    assert(team.core);
    backup.hp=0;g.economy();rates(0,1,1);
    assert(!team.core);

    // Upgrades repair the structure and widen coverage without refilling shields.
    g.reset(false);
    team.metal=10000;
    auto& base=*g.find(0,HQ);
    auto& depot=g.add(0,Depot,{50,100});
    auto& hub=g.add(0,ShieldHub,{44,100});
    auto& unit=g.add(0,Engineer,{60,100});
    g.add(0,Core,{16,107});
    g.add(0,Power,{12,106});
    g.economy();
    unit.hp=100;hub.hp=220;hub.shield=100;
    g.industry(depot);
    assert(unit.hp==100&&!g.protector(unit));
    upgradeOne(base);upgradeOne(depot);upgradeOne(hub);
    assert(hub.hp==hub.type().hp&&hub.shield==100&&hub.shieldLimit()==900&&g.protector(unit)==&hub);
    g.step();
    assert(closeTo(unit.hp,100+26*dt)&&closeTo(hub.shield,100+50*dt));
    upgradeOne(base);upgradeOne(depot);upgradeOne(hub);
    assert(depot.serviceRadius()==13&&hub.shieldReach()==20&&hub.shieldLimit()==1200);
    g.step();
    assert(closeTo(unit.hp,100+(26+33)*dt)&&closeTo(hub.shield,100+(50+60)*dt));
    for(Kind kind:{Turret,Flak}){
        auto& tower=g.add(0,kind,{57,105});
        float initial=strikeDamage(tower,unit);
        upgradeOne(tower);
        assert(closeTo(strikeDamage(tower,unit),initial*1.25f));
        upgradeOne(tower);
        assert(closeTo(strikeDamage(tower,unit),initial*1.5f));
        blocked(tower);
    }
    // Isolate the radius boundaries from HQ vision and test each upgrade.
    g.reset(false);g.all.clear();
    auto& array=g.add(0,Radar,{50,70});
    auto& jammer=g.add(1,Jammer,{125,70});
    auto& scout=g.add(1,Jet,{90,70});
    auto& sub=g.add(1,Sub,{70,70});
    for(int tier=1;tier<=3;++tier){
        array.tier=jammer.tier=tier;
        float radar=48.f+(tier-1)*12.f,sonar=33.f+(tier-1)*8.25f,jam=20.f+(tier-1)*5.f;
        jammer.progress=.5f;
        scout.p=array.p+V{radar,0};sub.p=array.p+V{sonar,0};
        g.scan();assert(!scout.sight&&sub.sight==1);
        // Use binary fractions to keep the next exact-boundary check precise.
        scout.p.x-=.125f;sub.p.x-=.125f;
        g.scan();assert(scout.sight==1&&sub.sight==2);
        jammer.progress=1;jammer.p=scout.p+V{jam,0};
        g.scan();assert(scout.sight==1);
        jammer.p.x-=.125f;
        g.scan();assert(!scout.sight);
    }

    // The selected offshore rig gets priority, then land extractors in
    // creation order. Preview and repeat clicks must not duplicate work.
    g.reset(false);
    g.find(0,HQ)->tier=3;
    g.add(0,Core,{16,107});
    auto& oldest=g.add(0,Mine,g.seams[0]);
    auto& later=g.add(0,Mine,g.seams[2]);
    auto& prior=g.add(0,Mine,g.seams[3]);
    g.add(0,Mine,g.seams[4]).tier=3;
    g.add(0,Mine,g.seams[5]).progress=.5f;
    g.add(0,Mine,{40,100}).reboot=1;
    auto& rival=g.add(1,Mine,g.seams[6]);
    auto& other=g.add(0,Power,{12,106});
    auto& selected=g.add(0,Mine,g.seams[1]);selected.tier=2;
    selected.hp=oldest.hp=later.hp=prior.hp=rival.hp=100;
    g.economy();team.metal=0;
    assert(selected.wet&&!oldest.wet&&g.upgrade(prior).empty()&&g.upgrade(other).empty());
    team.metal=420;
    auto preview=g.upgradeGroup(selected,false);
    assert(preview.count==3&&preview.cost==560&&preview.pending==1);
    assert(team.metal==420&&selected.tier==2&&oldest.tier==1&&!later.upgradePending);
    assert(selected.hp==100&&oldest.hp==100);
    auto batch=g.upgradeGroup(selected,true);
    assert(batch.count==3&&batch.cost==560&&batch.pending==2&&team.metal==0);
    assert(selected.tier==3&&oldest.tier==2&&later.tier==1&&later.upgradePending&&prior.upgradePending);
    assert(selected.hp==spec[Mine].hp&&oldest.hp==spec[Mine].hp&&later.hp==100);
    assert(rival.tier==1&&!rival.upgradePending&&rival.hp==100&&other.upgradePending);
    assert(g.cancelUpgrades(selected)==2&&g.cancelUpgrades(selected)==0&&team.metal==0);
    assert(!prior.upgradePending&&!later.upgradePending&&other.upgradePending&&selected.tier==3);
    assert(prior.hp==100&&later.hp==100);

    // Losing the Core stalls only the tier 3 order. It resumes automatically.
    g.reset(false);
    auto& tech=g.add(0,Core,{16,107});
    auto& advanced=g.add(0,Power,{12,106});advanced.tier=2;
    auto& basic=g.add(0,Power,{24,106});
    advanced.hp=basic.hp=100;
    g.find(0,HQ)->tier=2;g.economy();team.metal=0;
    assert(g.upgradeGroup(basic,false).count==1);
    g.find(0,HQ)->tier=3;g.economy();
    assert(g.upgradeGroup(basic,true).pending==2&&g.upgradeGroup(basic,true).count==0);
    tech.progress=.5f;team.metal=360;g.step();
    assert(advanced.tier==2&&advanced.upgradePending&&basic.tier==2&&!basic.upgradePending);
    assert(advanced.hp==100&&basic.hp==spec[Power].hp);
    assert(closeTo(team.metal,240+team.income*dt));
    tech.progress=1;g.step();
    assert(advanced.tier==3&&!advanced.upgradePending&&closeTo(team.metal,2*team.income*dt));
    assert(advanced.hp==spec[Power].hp);
}
