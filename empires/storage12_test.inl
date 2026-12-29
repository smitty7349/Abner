static void storage12Tests(){
    const auto dir=fs::path("tmp")/("empire-v12-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=dir/"campaign.sav";
    auto w=opening();
    World copy;
    auto& city=w.tiles[other];
    city.built=buildingBit(Fort)|buildingBit(Bastion)|buildingBit(Citadel);
    city.veteran=3;city.traits=Bulwark;
    const int bay=(w.rows-1)*Cols+w.cols-1;
    auto& boat=w.tiles[bay];
    boat={};boat.terrain=6;boat.vessel=Transport;boat.ship=0;boat.hull=2;
    boat.cargo[Marine]=2;boat.cargoRank=3;boat.cargoTraits=Vanguard|Medics;
    auto restore=[&](bool previous=false){
        assert(save(w,file.wstring()));
        if(previous){
            // Intact walls and no mobilization preserve the v11 wire layout.
            auto data=bytes(file);
            assert(data.find("EMPIRES-14 ")==0);
            data.replace(8,2,"11");
            std::ofstream(file,std::ios::binary)<<data;
        }
        return load(copy,file.wstring());
    };
    assert(restore(true));
    assert(wallLayers(copy.tiles[other])==3&&!copy.tiles[other].wallHit);
    assert(!copy.civ[1].mobilized&&!copy.tiles[other].warProject&&!copy.tiles[other].warWorks);
    assert(copy.tiles[other].veteran==3&&choicesLeft(copy.tiles[other])==2);
    assert(copy.tiles[bay].cargoRank==3&&copy.tiles[bay].cargoTraits==boat.cargoTraits);
    city.veteran=4;
    assert(!restore(true));
    city.veteran=3;boat.cargoRank=4;
    assert(!restore(true));
    boat.cargoRank=3;w.civ[1].mobilized=true;
    assert(!restore(true));
    w.civ[1].mobilized=false;city.warProject=Rangers;
    assert(!restore(true));
    city.warProject=Idle;city.wallLoss=1;
    assert(!restore(true));
    assert(copy.tiles[other].wallLoss==0&&copy.tiles[bay].cargoRank==3);

    trainOfficers(w,0,6);w.civ[0].mobilized=true;
    city.warProject=Rangers;city.warWorks=7;
    city.veteran=boat.cargoRank=10;
    for(int lost:{1,2,3})for(bool hit:{false,true}){
        w.civ[1].mobilized=hit;
        city.wallLoss=lost;city.wallHit=hit;
        assert(restore());
        const auto& loaded=copy.tiles[other];
        assert(loaded.wallLoss==lost&&loaded.wallHit==hit&&wallHolds(loaded)==(hit||lost<3));
        assert(loaded.veteran==10&&loaded.traits==Bulwark&&choicesLeft(loaded)==2);
        assert(copy.tiles[bay].cargoRank==10&&copy.tiles[bay].cargoTraits==boat.cargoTraits);
        assert(copy.civ[0].officers&&copy.civ[0].mobilized);
        assert(!copy.civ[1].officers&&copy.civ[1].mobilized==hit);
        assert(loaded.warProject==Rangers&&loaded.warWorks==7);
    }
    city.wallLoss=0; // The hit flag alone would grant a free response turn.
    assert(!restore());
    city.wallHit=false;city.wallLoss=-1;
    assert(!restore());
    city.wallLoss=4;
    assert(!restore());
    city.wallLoss=2;city.built=buildingBit(Fort);
    assert(!restore());
    city.wallLoss=0;w.tiles[home+1].wallLoss=1;
    assert(!restore());
    w.tiles[home+1].wallLoss=0;
    for(int invalid:{-1,11}){
        city.veteran=invalid;
        assert(!restore());
        city.veteran=10;boat.cargoRank=invalid;
        assert(!restore());
        boat.cargoRank=10;
    }
    for(int invalid:{int(Idle),int(Workers),int(Settlers),int(Farm),int(Projects),-1}){
        city.warProject=invalid;
        assert(!restore());
    }
    city.warProject=Rangers;
    for(int invalid:{-1,workCost(w,Colony)+1}){
        city.warWorks=invalid;
        assert(!restore());
    }
    city.warWorks=0;w.tiles[home+1].warProject=Army;
    assert(!restore());
    auto& rebel=w.tiles[home+1];
    rebel={};rebel.pop=1;rebel.warProject=Army;
    assert(!restore());
    assert(copy.tiles[other].wallHit&&copy.tiles[other].wallLoss==3&&copy.tiles[bay].cargoRank==10);
    fs::remove(file);fs::remove(dir);
}
