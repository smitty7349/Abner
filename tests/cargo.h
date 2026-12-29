#pragma once
#include "game.h"

static void cargoTests(){
    using namespace riven;
    const Cargo armor{Tank,Tank,Truck,Arty,Vanguard,Mole,Salvager,Fortress};
    const Cargo scouts{Mole,Truck};
    const auto ship=menuOrder(Yard,9,armor),flight=menuOrder(Field,5,scouts);
    assert(menuSlots(Yard)==10&&transportSeats(LandingShip)==8&&transportSeats(Ferry)==4);
    assert(ship.kind==LandingShip&&ship.loaded&&ship.needsCore()&&ship.cargo==armor);
    assert(flight.kind==Ferry&&flight.loaded&&!flight.needsCore()&&flight.cargo==scouts);
    assert(ship.cost()==1805&&ship.seconds()==110&&ship.power()==23);
    assert(flight.cost()==390&&flight.seconds()==26&&flight.power()==5);
    assert(!menuOrder(Yard,7,armor).loaded&&!menuOrder(Field,1,scouts).loaded);
    assert(menuOrder(Yard,9).cargo==Cargo({Tank,Tank,Tank,Tank,Truck,Truck,Truck,Truck}));
    assert(menuOrder(Field,5).cargo==Cargo({Tank,Tank,Truck,Truck}));
    for(int i=0;i<MeshCount;++i)
        assert(passengerKind(Kind(i))==(std::find(armor.begin(),armor.end(),Kind(i))!=armor.end()));

    Game g;g.bots[1]=false;
    auto& team=g.team[0];
    auto aboard=[&](const Entity& hull){
        Cargo passengers;
        for(auto& unit:g.all)if(unit.carrier==hull.id){
            assert(!unit.up()&&unit.side==hull.side&&unit.tier==1&&unit.hp==unit.type().hp);
            passengers.push_back(unit.k);
        }
        return passengers;
    };
    // A single invalid seat must reject the whole batch before spending.
    {
        auto& yard=g.add(0,Yard,g.harbor[0]);
        auto& field=g.add(0,Field,{36,107});
        g.add(0,Core,{18,106});g.add(0,Power,{26,106});g.add(0,Power,{32,106});
        team.metal=4000;g.economy();
        for(auto bad:{Raider,Engineer,ShieldPack,Behemoth,Factory,Sub,Jet,LandingShip,MeshCount}){
            auto result=g.enqueueBatch({yard.id},LandingShip,2,true,{Tank,bad});
            assert(!result.added&&!result.error.empty());
        }
        assert(!g.enqueue(yard,LandingShip,false,true,Cargo(9,Tank)).empty());
        assert(!g.enqueue(field,Ferry,false,true,Cargo(5,Tank)).empty());
        assert(!g.enqueue(yard,Boat,false,true,scouts).empty());
        assert(!g.enqueue(field,Ferry,false,false,scouts).empty());
        assert(yard.queue.empty()&&field.queue.empty()&&team.metal==4000&&!team.reserved);
        assert(g.enqueue(yard,LandingShip).empty());
        assert(!yard.queue.front().loaded&&yard.queue.front().cargo.empty());
        assert(team.metal==4000-spec[LandingShip].cost&&team.reserved==drain(LandingShip));
        g.cancel(yard);
        assert(g.enqueue(yard,LandingShip,false,true,scouts).empty());
        yard.built=yard.queue.front().seconds();g.step();
        auto* hull=g.find(0,LandingShip);
        assert(hull&&aboard(*hull)==scouts);
        g.hit(*hull,10000);g.economy();
        const auto& losses=g.armies[0].lost;
        assert(losses[LandingShip]==1&&losses[Truck]==1&&losses[Mole]==1);
        assert(!team.units&&!g.armies[0].landings);
    }
    // The passengers can require a Tech Core even when the transport does not.
    // Keep the original choice even if the player edits the next order.
    {
        g.reset(false);
        auto& yard=g.add(0,Yard,g.harbor[0]);
        g.economy();
        assert(!g.enqueue(yard,LandingShip,false,true,armor).empty()&&yard.queue.empty());
        auto& core=g.add(0,Core,{24,106});
        g.add(0,Power,{12,106});g.economy();
        Cargo choice=armor;
        team.metal=ship.cost()-1;
        assert(g.enqueueBatch({yard.id},LandingShip,1,true,choice).added==1);
        choice.clear();
        assert(yard.job==Job::Power&&yard.built<0&&team.metal==ship.cost()-1);
        g.add(0,Power,{18,106});g.economy();
        assert(yard.job==Job::Metal&&!team.reserved&&yard.queue.front().cargo==armor);
        team.metal=ship.cost();g.economy();
        assert(g.producing(yard)&&!team.metal&&team.reserved==23&&g.queueSeconds(yard)==110);
        run(g,1);
        float work=yard.built;
        core.progress=.5f;run(g,1);
        assert(yard.job==Job::Tech&&yard.built==work&&!team.units&&!team.reserved);
        core.progress=1;g.economy();
        float paid=team.metal;
        g.cancel(yard);
        assert(yard.queue.empty()&&!team.reserved&&team.metal==paid+ship.cost());
        assert(g.enqueue(yard,LandingShip,false,true,armor).empty());
        run(g,ship.seconds()-.25f);
        assert(!g.find(0,LandingShip)&&!team.units&&!g.career.trained);
        run(g,.5f);
        auto* carrier=g.find(0,LandingShip);
        assert(carrier&&carrier->loading&&!carrier->hasDrop&&aboard(*carrier)==armor);
        assert(team.units==9&&team.load==drain(Yard)+drain(Core)+ship.power()&&!team.reserved);
        auto expected=g.armies[0].trained;
        --expected[LandingShip];
        for(auto k:armor)--expected[k];
        for(int count:expected)assert(!count);
        assert(g.career.made==g.armies[0].trained&&g.career.trained==9);
        assert(!g.deliver(*carrier,g.harbor[0]).empty()&&aboard(*carrier)==armor);
        assert(g.deliver(*carrier,g.nav.middle,2).empty());
        for(int i=0;i<40*ticksPerSecond&&!g.armies[0].landings;++i)g.step();
        assert(g.armies[0].landings==8&&!carrier->loading&&!g.cargoCount(*carrier));
        for(auto& unit:g.all)if(passengerKind(unit.k))
            assert(unit.up()&&g.nav.island(unit.p)&&unit.guardUntil>g.ticks);
    }
    // Two different flights share an airfield queue. The helper inherits
    // the rally order and the repeating line keeps the original two seats.
    {
        g.reset(false);team.metal=3000;
        auto& first=g.add(0,Field,{36,107});
        auto& helper=g.add(0,Field,{50,107});
        g.add(0,Power,{12,106});g.add(0,Power,{18,106});g.economy();
        assert(g.command(first,g.nav.middle,false,0,false,2));
        assert(g.enqueue(first,Ferry,false,true,{Tank}).empty());
        assert(g.enqueue(first,Ferry,false,true,scouts).empty());
        g.step();
        assert(first.queue.size()==1&&helper.queue.size()==1&&team.reserved==9);
        assert(helper.queue.front().origin==first.id&&helper.queue.front().cargo==scouts);
        helper.repeat=true;
        helper.built=flight.seconds();g.step();
        auto* lift=g.find(0,Ferry);
        assert(lift&&lift->hasDrop&&lift->dropBeacon==2&&aboard(*lift)==scouts);
        assert(helper.queue.size()==1&&helper.queue.front().cargo==scouts);
        helper.repeat=false;g.cancel(helper);
        run(g,35);
        assert(g.armies[0].landings==3&&g.armies[0].trained[Ferry]==2&&team.units==5);
    }
    std::cout<<"Custom carrier and dropship cargo, eligibility, payment, sharing and landings passed\n";
}
