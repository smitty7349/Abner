// All four domains (including civilians) share the same five production slots.
static void rosterTests(){
    constexpr int city=home+5;
    auto setup=coastalVillage(city);
    trainOfficers(setup);
    auto& c=setup.civ[0];
    c.tech=(1<<TechCount)-1;c.research=-1;c.money=9000;
    for(auto& line:buildingLines)for(int p:line)setup.tiles[city].built|=buildingBit(p);
    const auto dir=fs::path("tmp")/("roster-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    auto file=(dir/"forces.sav").wstring();
    int groundTypes=0,ships=0,air=0;
    for(int p=1;p<Projects;++p){
        int k=trainedKind(p);
        if(k>=Worker||(!isAir(p)&&!isShip(p)&&k<0))continue;
        auto w=setup;auto& t=w.tiles[city];
        const int prerequisite=projectPrerequisite(p);
        if(prerequisite){
            t.built&=~buildingBit(prerequisite);
            assert(!queueCheck(w,city,p).empty());
            t.built|=buildingBit(prerequisite);
        }
        int tech=projects[p].need;
        if(tech>=0){
            w.civ[0].tech^=1<<tech;
            assert(!queueCheck(w,city,p).empty());
            w.civ[0].tech|=1<<tech;
        }
        int n=k<0?0:troops(t,k);
        int water=launchWater(w,city);
        assert(enqueue(w,city,p).empty()&&validProduction(w));
        assert(save(w,file));
        World loaded;assert(load(loaded,file)&&loaded.tiles[city].project==p);
        order(loaded,Rush,city);
        assert(save(loaded,file)&&load(w,file));
        const auto& factory=w.tiles[city];
        assert(!factory.project);
        if(k>=0){
            ++groundTypes;assert(troops(factory,k)==n+batch(w,0,k));
            assert(factory.graduates[k]==batch(w,0,k));
        }else if(isShip(p)){
            ++ships;assert(w.tiles[water].vessel==p&&w.tiles[water].hull==hullMax(p));
        }else{
            ++air;assert(aircraft(factory,p)==1);
        }
    }
    assert(groundTypes==20&&ships==12&&air==8);
    {
        auto w=setup;auto& t=w.tiles[city];
        for(int p:{Walkers,Interceptor,Marines,Carrier,Electronic})assert(enqueue(w,city,p).empty());
        assert(!enqueue(w,city,Supplies).empty());
        t.army=4;t.specialists={};t.specialists[Walker-1]=2;t.specialists[ShieldGuard-1]=2;
        t.moved[Walker]=t.movedGrads[Walker]=t.graduates[Walker]=1;
        t.held[ShieldGuard]=1;t.ready=Walker;t.reactions=1<<ShieldGuard;
        auto& boat=w.tiles[city+1];boat.ship=0;boat.hull=2;boat.vessel=Transport;
        boat.cargo[Marine]=boat.cargoGrads[Marine]=2;boat.cargo[Rifle]=1;boat.cargoRank=1;boat.cargoTraits=Vanguard;
        auto& carrier=w.tiles[city+2];carrier.ship=0;carrier.hull=5;carrier.vessel=Carrier;
        carrier.deckFighters=1;carrier.deckTorpedoes=carrier.usedDeckTorpedoes=1;
        assert(save(w,file));World loaded;assert(load(loaded,file));
        const auto& town=loaded.tiles[city];
        assert(town.ready==Walker&&town.movedGrads==t.movedGrads&&town.held==t.held&&town.pending==t.pending&&town.reactions==t.reactions);
        assert(loaded.tiles[city+1].cargo==boat.cargo&&loaded.tiles[city+1].cargoGrads==boat.cargoGrads);
        assert(loaded.tiles[city+2].usedDeckTorpedoes==1);
        boat.cargo[Scout]=1;assert(save(w,file)&&!load(loaded,file));
        assert(loaded.tiles[city+1].cargo[Scout]==0);
    }
    auto fight=[](int attacker,int defender){
        World w;w.players=w.humans=2;
        w.links[0][1].war=w.links[1][0].war=true;
        auto& a=w.tiles[home];auto& b=w.tiles[home+1];
        a.owner=0;b.owner=1;a.army=b.army=2;
        if(attacker)a.specialists[attacker-1]=1;
        if(defender)b.specialists[defender-1]=1;
        a.pop=b.pop=1;sight(w);return w;
    };
    for(auto pair:{std::pair<int,int>{Cavalry,Spear},{Tank,AntiTank},{Infantry,Rifle}}){
        auto w=fight(pair.first,pair.second);auto& b=w.tiles[home+1];
        auto plain=forecast(w,home,home+1);w.active=1;
        assert(act(w,Special,home+1,home+1,pair.second).empty());
        advance(w);assert(w.active==0);
        auto counter=forecast(w,home,home+1);
        assert(counter.defense>plain.defense);
        battleResult(w,counter,false,100,0);assert(!b.reactions);
    }
    {
        auto w=fight(Cavalry,Ranger);
        assert(moveRange(w,home,Cavalry)==6&&forecast(w,home,home+1,Cavalry).attack==8);
        w.tiles[home+1].terrain=1;assert(forecast(w,home,home+1,Cavalry).attack==6);
    }
    for(int siege:{Ram,Walker}){
        auto w=fight(siege,Infantry);
        w.tiles[home+1].built=buildingBit(Fort)|buildingBit(Bastion);
        assert(forecast(w,home,home+1).defense==forecast(w,home,home+1,Infantry).defense-(siege==Ram?4:6));
        assert(!check(w,Assault,home,home+1,siege).empty());
    }
    {
        auto w=fight(Ranger,ShieldGuard);auto& b=w.tiles[home+1];
        b.reactions=1<<ShieldGuard;assert(act(w,Special,home,home+1,Ranger).empty());
        assert(!b.reactions&&b.army==2);
    }
    {
        auto w=fight(Rocket,Infantry);auto& battery=w.tiles[home];
        assert(!check(w,Special,home,home+1,Rocket).empty());
        for(int i:{home+4,home+5,home+4+Cols}){
            auto& t=w.tiles[i];t.owner=1;t.army=3;t.seen=17;
        }
        assert(act(w,Special,home,home+4,Rocket).empty());
        assert(w.tiles[home+4].army==1&&w.tiles[home+5].army==2&&battery.reload==2);
        advance(w);advance(w);assert(battery.reload==1);
        advance(w);advance(w);assert(!battery.reload);
    }
    {
        auto w=fight(Car,Engineer);auto& route=w.tiles[home+1+Cols];
        route.owner=1;route.improvement=Road;
        assert(act(w,Special,home,home+1+Cols,Car).empty()&&route.raid);
        w.active=1;assert(act(w,Special,home+1,home+1+Cols,Engineer).empty()&&!route.raid);
        auto& army=w.tiles[home+1];army.specialists={};army.specialists[Supply-1]=1;army.specialists[Radar-1]=1;army.moved={};
        route.army=1;route.specialists[Flak-1]=1;
        assert(act(w,Special,home+1,home+1+Cols,Supply).empty()&&moveRange(w,home+1+Cols,Flak)==6);
        assert(act(w,Special,home+1,home+1+Cols,Radar).empty()&&route.radarBoost==2);
    }
    fs::remove(file);fs::remove(dir);
    std::cout<<"Verified 20 land, 12 naval and 8 air projects, unlocks, orders and v14 saves.\n";
}

// Exercise real older slots without writing to the player's directories.
static void campaignSaveChecks(int argc,char** argv){
    auto folder=fs::path("tmp")/("roster-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(folder));auto file=(folder/"qa.sav").wstring();
    int checks=0;
    auto restore=[&](World& w){
        auto players=w.humans;
        // A native campaign always has at least one human seat.
        if(!w.humans)w.humans=1;
        if(!save(w,file)||!load(w,file)){
            std::cerr<<"Round-trip failed in "<<folder<<" seed "<<w.seed<<" round "<<w.round<<" seat "<<w.active<<std::endl;
            std::abort();
        }
        w.humans=players;++checks;
    };
    for(int i=2;i<argc;++i){
        World w;
        assert(load(w,fs::path(argv[i]).wstring()));
        restore(w);
        std::cout<<"Imported and reloaded "<<argv[i]<<"\n";
    }
    for(int size=0;size<MapSizes;++size)for(int climate=0;climate<3;++climate){
        World w;start(w,11377+climate*31,climate,4,1,climate==1,2,size,true);
        w.humans=0;
        while(w.winner<0){
            computer(w);
            if(w.round%4==0)restore(w);
            advance(w);
        }
        restore(w);
    }
    fs::remove(file);fs::remove(folder);
    std::cout<<checks<<" save round-trips across fifteen AI campaigns and imported fixtures.\n";
}
