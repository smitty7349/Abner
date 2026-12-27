static void storage8Tests(){
    const auto dir=fs::path("tmp")/("empire-v8-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=dir/"campaign.sav";
    World copy;
    auto restore=[&](const World& source,char version){
        assert(save(source,file.wstring()));
        auto data=bytes(file);
        assert(data.compare(0,10,"EMPIRES-8 ")==0);
        // Without new units or graduates, v8 keeps the original v7 layout.
        // Only the body carries a checksum.
        if(version!='8'){
            data[8]=version;
            std::ofstream(file,std::ios::binary)<<data;
        }
        return load(copy,file.wstring());
    };
    auto base=opening();
    base.civ[0].tech=(1<<TechCount)-1;
    base.civ[0].research=-1;
    base.tiles[home].built|=buildingBit(Factory);
    {
        auto w=base;
        trainOfficers(w,0);
        trainOfficers(w,1,6);
        auto& t=w.tiles[home];
        t.army=8;t.specialists={1,1,1,1};
        t.graduates={3,1,1,1,1};t.movedGrads={1,1,0,0,1};
        t.moved={2,1,0,0,1,1,0};t.held[Infantry]=1;
        w.tiles[other].graduates[Scout]=1; // Training persists through handoff.
        assert(restore(w,'8'));
        const auto& loaded=copy.tiles[home];
        assert(loaded.graduates==t.graduates&&loaded.movedGrads==t.movedGrads);
        assert(loaded.moved==t.moved&&loaded.held==t.held);
        assert(copy.tiles[other].graduates[Scout]==1&&!copy.tiles[other].movedGrads[Scout]);
        assert(!restore(w,'7')); // A v7 mask cannot include training records.
    }
    assert(restore(base,'7')&&copy.tiles[home].built==base.tiles[home].built);
    for(const auto& t:copy.tiles){
        assert(t.ship==-1&&!t.hull&&!t.sailed);
        assert(!t.fighters&&!t.bombers&&!t.fightersUsed&&!t.bombersUsed&&!t.intercepted);
        for(int k=0;k<Worker;++k)assert(!t.graduates[k]&&!t.movedGrads[k]);
    }
    assert(!restore(base,'9'));
    {
        // Existing upgrades do not grant lower tiers or displace orders.
        auto old=base;
        auto& city=old.tiles[home];
        old.civ[0].officers=true;
        city.built|=buildingBit(WarCollege);
        city.project=Mill;city.works=7;city.pending={Bank,Market,House,Idle};
        auto checkOrders=[&]{
            const auto& loaded=copy.tiles[home];
            assert(loaded.built==city.built&&loaded.project==Mill&&loaded.works==7&&loaded.pending==city.pending);
        };
        assert(restore(old,'7'));checkOrders();
        assert(restore(copy,'8'));checkOrders();
    }
    {
        constexpr int town=home+5,foreign=town-Cols,open=town+2;
        auto w=coastalVillage(town);
        w.civ[0]=base.civ[0];
        auto& city=w.tiles[town];
        for(const auto& line:buildingLines)for(int p:line)if(p!=WarCollege)city.built|=buildingBit(p);
        assert(!w.civ[0].officers&&city.has(Garrison)&&city.has(Barracks));
        assert(restore(w,'8')&&copy.tiles[town].built==city.built);
        assert(!restore(w,'7'));
        for(int p=Factory+1;p<PatrolBoat;++p){
            const int previous=projectPrerequisite(p);
            if(previous==Idle)continue;
            auto bad=w;
            bad.tiles[town].built&=~buildingBit(previous);
            assert(!restore(bad,'8'));
        }
        assert(enqueue(w,town,PatrolBoat).empty());
        auto& patrol=w.tiles[foreign];patrol.ship=0;patrol.hull=1;patrol.sailed=true;
        auto& rival=w.tiles[open];rival.ship=1;rival.hull=3;
        assert(restore(w,'8')&&copy.tiles[town].project==PatrolBoat);
        const auto& away=copy.tiles[foreign];
        assert(away.owner==1&&away.ship==0&&away.hull==1&&away.sailed);
        const auto& neutral=copy.tiles[open];
        assert(neutral.owner==-1&&neutral.ship==1&&neutral.hull==3&&!neutral.sailed);
        city.built=0;city.project=Idle;
        assert(restore(w,'8'));
        assert(!restore(w,'7')); // Only the ship records require v8 here.
    }
    constexpr auto hangar=buildingBit(Airstrip)|buildingBit(Airbase);
    {
        auto w=base;
        auto& city=w.tiles[home];
        city.built|=hangar;
        assert(enqueue(w,home,Fighters).empty()&&enqueue(w,home,Bombers).empty());
        assert(restore(w,'8')&&copy.tiles[home].project==Fighters&&copy.tiles[home].pending[0]==Bombers);
        city.project=Idle;city.pending={};
        city.built|=buildingBit(AirCommand);
        city.fighters=2;city.bombers=2;city.fightersUsed=1;city.bombersUsed=2;
        auto& defending=w.tiles[other];
        defending.built|=hangar;
        defending.fighters=1;defending.bombers=1;defending.intercepted=true;
        assert(restore(w,'8'));
        const auto& own=copy.tiles[home];
        const auto& away=copy.tiles[other];
        assert(own.fighters==2&&own.bombers==2&&own.fightersUsed==1&&own.bombersUsed==2&&!own.intercepted);
        assert(away.fighters==1&&away.bombers==1&&!away.fightersUsed&&!away.bombersUsed&&away.intercepted);
    }
    for(int p:{Shelter,WeatherNet}){
        auto w=base;
        auto& city=w.tiles[home];
        if(p==WeatherNet)city.built|=buildingBit(Shelter);
        assert(enqueue(w,home,Fort).empty()&&enqueue(w,home,p).empty());
        assert(restore(w,'8')&&copy.tiles[home].pending[0]==p);
        assert(!restore(w,'7'));
        assert(cancelProject(w,home,0).empty());
        city.works=workCost(w,p)-1;
        assert(restore(w,'8')&&copy.tiles[home].project==p&&copy.tiles[home].works==city.works);
        assert(!restore(w,'7'));
        if(projects[p].need>=0){
            w.civ[0].tech=0;
            assert(!restore(w,'8'));
        }

        // A city can change hands after completion, retaining both defenses.
        auto captured=opening();
        captured.tiles[other].built=city.built|buildingBit(p);
        assert(restore(captured,'8')&&copy.tiles[other].built==captured.tiles[other].built);
        assert(!restore(captured,'7'));
    }
    auto reject=[&](auto alter){
        auto bad=base;
        alter(bad);
        copy.round=42;
        assert(!restore(bad,'8'));
        assert(copy.round==42);
    };
    reject([](World& w){w.tiles[home+1].built=buildingBit(Shelter);});
    reject([](World& w){w.tiles[home+1].built=buildingBit(Shelter)|buildingBit(WeatherNet);});
    reject([](World& w){w.tiles[home].built|=buildingBit(WeatherNet);});
    reject([](World& w){w.tiles[home].project=WeatherNet;});
    reject([](World& w){w.tiles[home].project=Shelter;w.tiles[home].pending[0]=WeatherNet;});
    reject([](World& w){w.tiles[home+1].project=Shelter;});
    reject([](World& w){w.tiles[home].project=Projects;});
    for(int p:{Idle,Army,PatrolBoat,Fighters,Bombers,Projects})
        reject([&](World& w){w.tiles[home].built|=buildingBit(p);});
    for(int p:{Fighters,Bombers}){
        reject([&](World& w){w.tiles[home].project=p;});
        reject([&](World& w){
            auto& t=w.tiles[home];
            t.built|=buildingBit(Airstrip);t.project=Airbase;t.pending[0]=p;
        });
    }
    reject([](World& w){w.tiles[home].fighters=1;});
    reject([](World& w){w.tiles[home].intercepted=true;});
    reject([&](World& w){w.tiles[home+1].built=hangar;w.tiles[home+1].bombers=1;});
    reject([&](World& w){auto& t=w.tiles[other];t.built=hangar;t.fighters=t.fightersUsed=1;});
    reject([&](World& w){auto& t=w.tiles[other];t.built=hangar;t.bombers=t.bombersUsed=1;});
    auto badAircraft=[&](auto alter){
        reject([&](World& w){
            auto& t=w.tiles[home];
            t.built|=hangar;t.fighters=t.bombers=1;
            alter(t);
        });
    };
    badAircraft([](Tile& t){t.fighters=-1;});
    badAircraft([](Tile& t){t.bombers=-1;});
    badAircraft([](Tile& t){t.fighters=2;});
    badAircraft([](Tile& t){t.bombers=2;});
    badAircraft([](Tile& t){t.built|=buildingBit(AirCommand);t.fighters=3;});
    badAircraft([](Tile& t){t.fightersUsed=-1;});
    badAircraft([](Tile& t){t.bombersUsed=-1;});
    badAircraft([](Tile& t){t.fightersUsed=2;});
    badAircraft([](Tile& t){t.bombersUsed=2;});
    badAircraft([](Tile& t){t.fighters=0;t.intercepted=true;});
    reject([](World& w){w.tiles[home].project=PatrolBoat;});
    reject([](World& w){w.tiles[home].ship=0;w.tiles[home].hull=3;});
    reject([](World& w){w.tiles.back().ship=0;w.tiles.back().hull=3;});
    auto badShip=[&](int ship,int hull,bool sailed){
        reject([&](World& w){
            auto& sea=w.tiles[home+5];sea={};sea.terrain=6;
            sea.ship=ship;sea.hull=hull;sea.sailed=sailed;
        });
    };
    badShip(-2,0,false);
    badShip(-1,1,false);
    badShip(-1,0,true);
    badShip(base.players,3,false);
    badShip(0,0,false);
    badShip(0,4,false);
    badShip(1,3,true);
    assert(troops(base.tiles[home+1],Infantry)==1);
    auto badTraining=[&](int graduates,int movedGrads,int moved){
        reject([&](World& w){
            auto& field=w.tiles[home+1];
            field.graduates[Infantry]=graduates;
            field.movedGrads[Infantry]=movedGrads;
            field.moved[Infantry]=moved;
        });
    };
    badTraining(-1,0,0);
    badTraining(2,0,0);  // More graduates than soldiers.
    badTraining(1,-1,0);
    badTraining(0,1,1);  // A moved graduate without any graduates.
    badTraining(1,1,0);  // No soldier moved.
    badTraining(1,0,1);  // No soldier left unmoved.
    fs::remove(file);fs::remove(dir);
}
