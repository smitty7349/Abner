static void navalTests(){
    // A one-hex-wide channel with a single home berth. Both seats are
    // human so advancing a round never issues AI orders behind the test.
    World w;
    w.players=w.humans=2;w.civ[0].money=1600;w.civ[0].ore=100;
    for(int s=0;s<2;++s){
        auto& capital=w.tiles[w.home(s)];capital.owner=s;capital.pop=3;
    }
    const int bay=home+1,coast=bay+Cols;
    for(int i=bay;i<=bay+6;++i)w.tiles[i].terrain=6;
    auto& sea=w.tiles[bay];sea.owner=0;sea.district=home;sea.improvement=Fishery;
    sight(w);
    auto round=[](World& game){
        advance(game);advance(game);
        assert(game.active==0&&game.winner<0);
    };
    auto refused=[](World& game,int from,int to){
        auto reason=sailCheck(game,from,to);
        assert(!reason.empty()&&sail(game,from,to)==reason);
    };
    auto& city=w.tiles[home];
    assert(!queueCheck(w,home,PatrolBoat).empty());
    for(int project:{Harbor,DeepHarbor,NavalStation}){
        blocked(w,Build,home,project);
        w.civ[0].tech|=1<<(project==Harbor?Sailing:project==DeepHarbor?Steel:Engines);
        assert(!queueCheck(w,home,PatrolBoat).empty());
        order(w,Build,home,project);order(w,Rush,home);
        assert(city.has(project));
    }
    // Prefer domestic water to neutral water even when the neutral berth
    // appears first. Foreign districts never receive a new ship.
    auto& alternate=w.tiles[home-1];alternate.terrain=6;
    assert(launchWater(w,home)==bay&&enqueue(w,home,PatrolBoat).empty());
    order(w,Rush,home);
    assert(sea.ship==0&&sea.hull==3&&!sea.sailed&&sea.improvement==Fishery);
    assert(!queueSize(city)&&launchWater(w,home)==home-1);
    alternate.owner=1;alternate.district=other;
    assert(launchWater(w,home)<0);
    alternate={};sight(w);
    {
        auto waiting=w;
        auto& dock=waiting.tiles[home];
        auto& berth=waiting.tiles[bay];
        // A ship returns after another keel has already been ordered.
        assert(sail(waiting,bay,bay+1).empty());
        assert(enqueue(waiting,home,PatrolBoat).empty());
        assert(enqueue(waiting,home,Farm).empty());
        round(waiting);
        assert(sail(waiting,bay+1,bay).empty());
        berth.hull=2;
        dock.works=workCost(waiting,PatrolBoat)-1;
        round(waiting);
        assert(dock.project==PatrolBoat&&queueSize(dock)==2&&berth.hull==2);
        blocked(waiting,Rush,home);
        assert(sail(waiting,bay,bay+1).empty());
        round(waiting);
        assert(berth.ship==0&&berth.hull==3&&waiting.tiles[bay+1].hull==2);
        assert(dock.project==Farm&&queueSize(dock)==1);
    }
    {
        auto route=w;
        auto& strait=route.tiles[bay+1];
        const int dest=bay+5;
        assert(visible(route,0,dest));
        refused(route,bay,home);
        route.tiles[bay+6].seen|=17;
        refused(route,bay,bay+6);
        strait.terrain=0;refused(route,bay,dest);
        strait.terrain=6;strait.ship=0;strait.hull=3;refused(route,bay,dest);
        strait.ship=-1;strait.hull=0;strait.owner=1;strait.district=other;
        refused(route,bay,dest);
        route.links[0][1].open=route.links[1][0].open=3;
        assert(sailCheck(route,bay,dest).empty());
        route.links[0][1].open=route.links[1][0].open=0;
        route.links[0][1].war=route.links[1][0].war=true;
        int ap=route.ap;
        assert(sail(route,bay,dest).empty()&&route.ap==ap);
        assert(route.tiles[bay].ship<0&&!route.tiles[bay].hull&&route.tiles[bay].improvement==Fishery);
        assert(route.tiles[dest].ship==0&&route.tiles[dest].owner<0&&route.tiles[dest].sailed);
        assert(strait.owner==1);
        refused(route,dest,bay);
        round(route);
        assert(!route.tiles[dest].sailed&&sail(route,dest,bay).empty());
    }
    const int enemy=bay+2;
    auto& rival=w.tiles[enemy];rival.ship=1;rival.hull=3;
    auto& garrison=w.tiles[coast];garrison.owner=1;garrison.army=2;garrison.graduates[Infantry]=1;
    sight(w);
    refused(w,bay,enemy);refused(w,bay,coast);refused(w,enemy,bay);
    assert(!sea.sailed&&rival.hull==3&&garrison.army==2&&!w.links[0][1].war);
    w.links[0][1].war=w.links[1][0].war=true;
    {
        auto fog=w;
        fog.tiles[enemy].seen=fog.tiles[coast].seen=1; // Charted but out of sight.
        refused(fog,bay,enemy);refused(fog,bay,coast);
        auto empty=fog;empty.tiles[enemy].ship=-1;empty.tiles[enemy].hull=0;
        assert(sailCheck(fog,bay,enemy)==sailCheck(empty,bay,enemy));
        fleetAI(fog);
        assert(fog.tiles[enemy].hull==3&&fog.tiles[coast].army==2&&!fog.tiles[bay].sailed);
    }
    assert(sail(w,bay,coast).empty()&&garrison.army==1&&garrison.graduates[Infantry]==1);
    assert(garrison.owner==1&&sea.sailed);
    refused(w,bay,enemy);
    round(w);
    refused(w,bay,coast);
    assert(sail(w,bay,enemy).empty()&&rival.hull==2);
    round(w);
    fleetAI(w);fleetAI(w);
    assert(sea.sailed&&rival.hull==1);
    round(w);
    fleetAI(w);
    assert(rival.ship<0&&!rival.hull&&!rival.sailed&&rival.owner<0&&garrison.army==1);
}
