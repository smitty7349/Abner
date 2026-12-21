#pragma once
#include "templates.h"
#include <sstream>

static void cargoTemplateTests(){
    using namespace riven;
    const int sea=recipeIndex(Yard),air=recipeIndex(Field);
    Templates library,copy;
    library.batches[sea][9]=2;
    library.batches[air][0]=library.batches[air][5]=1;
    library.loadouts[sea]={Tank,Truck,Vanguard};
    library.loadouts[air]={Truck};
    library.batchCargo[sea]={Vanguard,Tank,Salvager,Truck,Mole,Tank};
    library.batchCargo[air]={Tank,Arty};
    std::stringstream file;
    library.write(file);
    assert(copy.read(file)&&copy.batches==library.batches);
    assert(copy.loadouts==library.loadouts&&copy.batchCargo==library.batchCargo);

    // Invalid manifests and partial writes leave every existing choice intact.
    auto reject=[&](const string& data){
        std::istringstream invalid(data);
        assert(!copy.read(invalid));
        assert(copy.loadouts==library.loadouts&&copy.batchCargo==library.batchCargo);
    };
    reject(file.str().substr(0,file.str().rfind(' ')));
    for(auto cargo:{Cargo(5,Tank),Cargo{Jet},Cargo{Behemoth},Cargo{MeshCount}}){
        auto bad=library;bad.batchCargo[air]=cargo;
        std::ostringstream data;bad.write(data);reject(data.str());
    }
    auto wrongLine=library;wrongLine.loadouts[recipeIndex(Factory)]={Tank};
    std::ostringstream wrong;wrongLine.write(wrong);reject(wrong.str());

    // The old combined flight still includes the original four vehicles.
    std::istringstream previous("ABNER_TEMPLATES 3\n0\n0\n0\n"
        "0 0 0 0 0 0 0 0 0 0\n0 0 0 0 0 0 0 0 0 0\n"
        "0 0 0 0 0 0 0 0 0 0\n0 0 0 0 0 1 0 0 0 0\n");
    assert(copy.read(previous)&&copy.batchCargo[air].empty()&&copy.loadouts[sea].empty());
    auto old=menuOrder(Field,5,copy.batchCargo[air]);
    assert(old.loaded&&old.cost()==500&&old.power()==8);

    Game g;g.bots[1]=false;
    auto& line=g.add(0,Field,{36,107});
    g.add(0,Power,{12,106});
    g.team[0].metal=5000;g.economy();
    // Validate the entire batch before reserving the first interceptor.
    auto print=[&](const Cargo& cargo){
        return queueRecipe(g,{line.id},library.batches[air],nullptr,cargo);
    };
    assert(!print({Boat}).added&&!print(Cargo(5,Tank)).added);
    assert(!print(library.batchCargo[air]).added);
    assert(line.queue.empty()&&g.team[0].metal==5000&&!g.team[0].reserved);
    g.add(0,Core,{16,107});g.economy();
    assert(print(library.batchCargo[air]).added==2);
    assert(line.queue.front().kind==Jet&&line.queue.front().cargo.empty());
    assert(line.queue.back().cargo==library.batchCargo[air]);
    library.batchCargo[air]={Truck};
    assert(line.queue.back().cargo[1]==Arty);

    // A group of two loaded carriers waits together, then lands both squads.
    g.reset(false);g.bots[1]=false;
    auto& yard=g.add(0,Yard,g.harbor[0]);
    for(int i=0;i<3;++i)g.add(0,Power,{20.f+8*i,106});
    g.team[0].metal=5000;g.economy();
    Order water{g.harbor[0]},island{g.beacons[2].p,0,false,2};
    auto send=[&](const Order& destination){
        return queueRecipe(g,{yard.id},library.batches[sea],&destination,library.batchCargo[sea]);
    };
    assert(!send(water).added&&yard.queue.empty()&&g.waves.empty()&&g.team[0].metal==5000);
    assert(send(island).added==2&&g.waves.size()==1);
    for(int n=0;n<2;++n){
        g.economy();
        assert(g.producing(yard)&&yard.queue.front().cargo==library.batchCargo[sea]);
        yard.built=yard.queue.front().seconds();g.step();
        auto* first=g.find(0,LandingShip);
        assert(first&&first->loading&&g.cargoCount(*first)==6);
        if(!n)assert(first->wave&&!first->hasDrop);
        else assert(!first->wave&&first->hasDrop&&g.waves.empty()&&g.sent==2);
    }
    for(int i=0;i<60*ticksPerSecond&&g.armies[0].landings<12;++i)g.step();
    assert(g.armies[0].landings==12&&g.armies[0].trained[Tank]==4);
    for(auto& unit:g.all)if(!unit.side&&passengerKind(unit.k))
        assert(unit.up()&&g.nav.island(unit.p));
    std::cout<<"Saved cargo, legacy templates, passenger tech gates and naval batch landings passed\n";
}
