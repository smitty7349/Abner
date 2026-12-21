#pragma once
#include "commander.h"
#include <sstream>

static void checkLegacy(){
    using namespace riven;
    Commander c;
    Game g;
    for(int id=1;id<=factionCount;++id){
        g.reset(false);
        auto& f=factions[id];
        c.faction=id;
        assert(!c.choosePath(1));
        assert(!g.career.signature(0,f.unit));
        c.deploy(g);
        assert(g.career.signature(0,f.unit)&&!g.career.signature(1,f.unit));
        assert(g.career.tech(0,f.specialty)==1&&!g.career.tech(1,f.specialty));
        auto& signature=g.add(0,f.unit,g.nav.home(0));
        signature.hp=10;
        auto& enemy=g.add(1,f.unit,g.nav.home(1));
        g.add(0,f.facility,g.nav.home(0));
        g.add(0,f.facility,g.nav.home(0));
        g.ticks=20*ticksPerSecond;
        auto before=g.team[0];
        g.career.update(g);
        assert(signature.merit==3&&!enemy.merit);
        if(f.facility==Factory)assert(g.team[0].metal==before.metal+1);
        if(f.facility==Yard)assert(g.team[0].crystals==before.crystals+1);
        if(f.facility==Depot)assert(g.team[0].biomass==before.biomass+1);
        if(f.facility==Jammer||f.facility==Field)assert(signature.hp>10);
        g.winner=0;
        c.finish(g,{},20011);
        assert(!c.service[id]);
        g.ticks=60*ticksPerSecond;
        c.finish(g,{},20011);
        assert(c.service[id]==1&&c.choosePath(1));
        assert(!c.choosePath(3)&&c.choosePath(2));
        g.reset(false);c.deploy(g);
        assert(!g.career.tech(0,f.branches[0])&&g.career.tech(0,f.branches[1])==1);
    }
    auto& d=c.world;
    for(int i=0;i<planetCount;++i){
        c.visit(i);
        assert(d.planet==i&&d.next()==0);
        for(int j=0;j<mapCount;++j){
            auto rules=d.rules(j);
            assert(validRules(d.mode(j),rules));
            if(!i)continue;
            g.nav.load(MapId(j),d.seed(j));g.players=d.sides(j);g.reset(d.mode(j),rules);
            assert(g.mode==d.mode(j)&&g.players==d.sides(j)&&int(g.beacons.size())==rules.outposts);
            for(int side=0;side<g.players;++side){
                V home=g.nav.home(side);
                assert(g.find(side,HQ)&&g.nav.coast(home)>0&&g.nav.coast(g.harbor[side])<-2);
                for(auto& b:g.beacons)assert(g.access(Engineer,home,b.p,Beacon::radius)==Access::Direct);
            }
        }
        assert((d.seed(0)==0)==(i==0));
        d.finish(0,true);
    }
    assert(c.planetState(1)->seed(0)!=c.planetState(2)->seed(0));
    c.visit(0);
    auto start=[&](int id){
        g.nav.load(MapId(id),d.seed(id));g.players=d.sides(id);g.reset(d.mode(id),d.rules(id));
        d.apply(g,id);
        assert(g.career.province==id&&g.career.planet==d.planet);
    };
    // Use actual completed entities to leave a garrison on every province.
    while(d.threat<0){
        assert(!d.complete()&&d.turns<35);
        int id=d.next();
        start(id);
        for(auto& e:g.all)if(e.merit)e.hp=0;
        auto& eng=g.add(0,Engineer,g.nav.home(0));
        V p{};
        for(int i=0;i<15;++i){
            p=g.nav.home(0)+V{float(10+i*2),-4};
            if(g.checkSite(eng,Power,p).empty())break;
        }
        assert(g.checkSite(eng,Power,p).empty());
        auto& power=g.add(0,Power,p);
        power.tier=2;power.hp=power.type().hp*.5f;
        g.add(0,Factory,g.nav.home(0)).progress=.4f;
        g.add(0,Tank,g.nav.home(0)).merit=7;
        g.add(0,Jet,g.nav.home(0)).merit=8;
        g.add(0,Tempest,g.nav.home(0)).merit=9;
        d.finish(id,true,&g);
        assert(d.bases[id].size()==1&&d.bases[id][0].health==50);
        assert(d.veterans.size()==2&&d.veterans.front().kind==Jet);
    }
    int target=d.threat;
    int balance=d.credits;
    Dominion pact=d;
    assert(pact.makeTruce()&&pact.threat<0&&pact.credits==balance-pact.trucePrice);
    assert(d.buyShipment()&&!d.buyShipment()&&d.credits==balance-d.aidPrice);
    c.visit(2);
    std::ostringstream out;c.write(out);
    Commander copy;std::istringstream in(out.str());
    assert(copy.read(in)&&copy.paths==c.paths&&copy.service==c.service);
    assert(copy.world.planet==2&&copy.world.turns==1&&copy.planetState(0)->threat==target);
    std::ostringstream same;copy.write(same);assert(out.str()==same.str());
    c=std::move(copy);
    c.visit(0);
    start(target);
    assert(g.team[0].metal==g.rules.metal+d.bonus()+180);
    auto* building=g.find(0,Power);
    assert(building&&building->tier==2&&building->hp==building->type().hp*.5f);
    assert(g.find(0,Jet)&&g.find(0,Jet)->merit==8&&g.find(0,Tank)&&g.find(0,Tank)->merit==7);
    assert(!g.find(0,Tempest)&&!g.find(0,Factory));
    d.finish(target,false,&g);
    assert(d.bases[target].empty()&&d.veterans.empty()&&!d.shipment);
    std::ostringstream old;
    old<<"D1 0 -1 0 -1 -1";
    Dominion legacy;
    for(int owner:legacy.owner)old<<' '<<owner;
    std::istringstream v1(old.str());assert(legacy.read(v1)&&!legacy.planet&&!legacy.credits);
    std::ostringstream corrupt;legacy.planet=planetCount;legacy.write(corrupt);
    std::istringstream invalid(corrupt.str());
    assert(!d.read(invalid)&&d.turns>0);
    std::cout<<"Faction perks, legacy worlds, veteran expedition and persistent defense passed\n";
}
