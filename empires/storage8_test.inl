static void storage8Tests(){
    const auto dir=fs::path("tmp")/("empire-v8-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=dir/"campaign.sav";
    World copy;
    auto restore=[&](const World& source,auto version){
        // Through v10 even a Classic save wrote 47 x 31 records. Expand the
        // fixture to that wire stride so references and padding match, then
        // put its real playable dimensions back into the campaign header.
        World padded=source;
        padded.cols=47;padded.rows=31;
        assert(save(padded,file.wstring()));
        auto data=bytes(file);
        assert(data.compare(0,11,"EMPIRES-14 ")==0);
        auto body=data.substr(data.find('\n')+1);
        auto end=body.find('\n');
        assert(end>=5&&body.compare(end-5,5,"47 31")==0);
        body.replace(end-5,5,std::to_string(source.cols)+" "+std::to_string(source.rows));
        uint32_t sum=2166136261u;
        for(unsigned char c:body)sum=(sum^c)*16777619u;
        std::ofstream(file,std::ios::binary)<<"EMPIRES-"<<version<<' '<<sum<<'\n'<<body;
        return load(copy,file.wstring());
    };
    auto base=opening();
    for(auto& t:base.tiles)if(t.resource>=DuneGold)t.resource=0;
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
        t.moved={2,1,0,0,1};t.moved[Worker]=1;t.held[Infantry]=1;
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
    assert(restore(base,'9'));assert(!restore(base,'X'));
    {
        // All three persisted kinds of tile reference move to a new stride.
        auto old=opening(4);
        auto& city=old.tiles[home];city.army=0;city.specialists={};
        auto& enemy=old.tiles[home+1];enemy.owner=1;enemy.district=-1;
        old.active=1;old.round=16;sight(old);
        order(old,Assault,home+1,home);
        const int bay=(old.rows-1)*Cols+old.cols-1;
        auto& boat=old.tiles[bay];boat.ship=1;boat.hull=2;boat.vessel=Minelayer;
        auto& mine=old.tiles[bay-1];mine.mine=1;mine.mineParent=bay;
        assert(restore(old,10));
        auto checkReferences=[&]{
            assert(copy.civ[0].lostCity==home&&copy.tiles[other+1].district==other);
            assert(copy.tiles[bay-1].mineParent==bay&&copy.tiles[bay].vessel==Minelayer);
        };
        checkReferences();
        assert(save(copy,file.wstring())&&load(copy,file.wstring()));
        checkReferences();
        // A reference into historic padding must never become a playable ID.
        mine.mineParent=bay+1;
        assert(!restore(old,10));
        checkReferences();
    }
    for(int size=3;size<MapSizes;++size){
        World w;start(w,72043,2,4,1,false,1,size);
        const int last=(w.rows-1)*Cols+w.cols-1;
        auto& boat=w.tiles[last];boat={};boat.terrain=6;boat.vessel=Minelayer;boat.ship=0;boat.hull=2;
        auto& mine=w.tiles[last+1-w.cols];mine={};mine.terrain=6;mine.mine=0;mine.mineParent=last;
        assert(save(w,file.wstring()));
        auto data=bytes(file);
        assert(load(copy,file.wstring())&&copy.cols==w.cols&&copy.rows==w.rows&&copy.wraps());
        assert(copy.tiles[last+1-w.cols].mineParent==last&&copy.tiles[last].ship==0);
        assert(copy.tiles[w.home(3)+1].district==w.home(3));
        assert(save(copy,file.wstring())&&bytes(file)==data);
        data.replace(8,2,"10");
        std::ofstream(file,std::ios::binary)<<data;
        assert(!load(copy,file.wstring()));
    }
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
        for(auto& t:w.tiles)if(t.resource>=DuneGold)t.resource=0;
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
        for(auto& t:captured.tiles)if(t.resource>=DuneGold)t.resource=0;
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
    reject([](World& w){auto& padding=w.tiles[30*Cols+46];padding.ship=0;padding.hull=3;});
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
