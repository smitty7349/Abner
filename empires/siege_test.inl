static void siegeTests(){
    const int city=home+1;
    for(int tiers=1;tiers<=3;++tiers){
        auto w=opening(3);
        front(w);
        auto& t=w.tiles[city];auto& a=w.tiles[home];
        t.built=buildingBit(Fort);
        if(tiers>1)t.built|=buildingBit(Bastion);
        if(tiers>2)t.built|=buildingBit(Citadel);
        t.army=0;t.workers=1;t.specialists={};
        auto& third=w.tiles[home+2];third={};third.army=1;third.owner=2;
        sight(w);
        for(int n=tiers;n>0;--n){
            auto f=forecast(w,home,city);
            assert(f.odds==0&&wallLayers(t)==n);
            auto rng=w.rng;
            battleResult(w,f,true,100,100); // Even a tactical victory cannot bypass walls.
            assert(!t.wallHit&&wallLayers(t)==n&&t.owner==1);
            blocked(w,Delegate,home,city);
            order(w,AssaultOne,home,city);
            assert(t.wallHit&&wallLayers(t)==n-1&&wallHolds(t)&&!t.army);
            assert(w.rng==rng&&a.moved[Infantry]==1&&!a.veteran&&t.workers==1&&t.owner==1);
            assert(w.links[0][1].war&&w.links[1][0].war);
            blocked(w,Assault,home,city);
            w.active=2;blocked(w,Assault,home+2,city);w.active=0;
            advance(w);
            assert(w.active==1&&t.wallHit&&wallHolds(t));
            advance(w);
            assert(w.active==2&&!t.wallHit&&wallLayers(t)==n-1);
            advance(w);
        }
        assert(!wallHolds(t)&&forecast(w,home,city).odds==100);
        order(w,Assault,home,city);
        assert(t.owner==0&&!t.veteran&&t.workers==1&&!wallHolds(t));
    }
    auto w=opening();front(w);
    auto& cityTile=w.tiles[city];
    cityTile.built=buildingBit(Fort);cityTile.army=6;
    w.tiles[home].veteran=3;
    w.tiles[home].graduates[Infantry]=2;
    order(w,AssaultReserve,home,city);
    assert(w.tiles[home].movedGrads[Infantry]==2&&deployable(w.tiles[home])==1);
    assert(cityTile.army==6&&!cityTile.veteran&&w.tiles[home].veteran==3);
    advance(w);
    assert(cityTile.wallHit&&w.active==1);
    order(w,Muster,city);
    assert(cityTile.army==9);
    advance(w);
    assert(!wallHolds(cityTile));
    advance(w);advance(w); // No new strike, one layer restored.
    assert(wallLayers(cityTile)==1&&!cityTile.wallHit);
}
static void eliteTests(){
    for(int rank=0;rank<=maxVeteranRank;++rank){
        auto w=opening();front(w);
        auto& a=w.tiles[home];auto& b=w.tiles[home+1];
        a.veteran=b.veteran=rank;
        int next=std::min(maxVeteranRank,rank+1);
        assert(choicesLeft(a)==std::min(rank,3));
        auto defense=w;
        battleResult(w,forecast(w,home,home+1),true,100,100);
        assert(b.veteran==next&&choicesLeft(b)==std::min(3,next));
        battleResult(defense,forecast(defense,home,home+1),false,50,10);
        assert(defense.tiles[home+1].veteran==next);
    }
    auto w=opening();auto& a=w.tiles[home];a.specialists={};a.army=3;
    a.terrain=0;a.veteran=10;
    assert(fieldAttack(w,a)==16&&fieldDefense(w,a)==20);
    for(int trait:{Vanguard,Bulwark,Medics})assert(promote(w,home,trait).empty());
    assert(!choicesLeft(a)&&!promote(w,home,Medics).empty());
    assert(veteranAttack(4)==0&&veteranAttack(5)==1&&veteranDefense(6)==0&&veteranDefense(7)==1);
    assert(veteranPercent(3)==30&&veteranPercent(10)==44);
}
static void mobilizationTests(){
    auto w=opening();trainOfficers(w);
    auto& seat=w.tiles[home];auto& town=w.tiles[home+2];
    town={};town.owner=0;town.pop=3;town.name=5;
    seat.army=5;seat.specialists={};seat.terrain=0;seat.jobs=3;seat.governor=true;
    for(int p:{Farm,Workers,Army,Fort,Scouts})assert(enqueue(w,home,p).empty());
    seat.works=7;
    auto queue=seat.pending;auto ordinary=output(w,home);
    toggleWarMode(w);
    assert(w.civ[0].mobilized&&!w.civ[1].mobilized&&!warDefense(w,seat)&&warDefense(w,town));
    assert(output(w,home).work>ordinary.work&&output(w,home).food>=0);
    assert(activeProject(w,seat)==Tanks);
    assert(activeProject(w,town)==Army); // The small town can field three guards sooner.
    assert(queueSize(seat)==5&&seat.works==7);
    blocked(w,Workforce,home,2);
    advance(w);advance(w);
    assert(seat.warWorks>0&&town.warWorks>0&&seat.works==7&&seat.pending==queue);
    int progress=seat.warWorks;
    toggleWarMode(w);
    assert(activeProject(w,seat)==Farm&&activeWork(w,seat)==7&&seat.jobs==3);
    advance(w);advance(w);
    assert(seat.works>7&&seat.warWorks==progress);
    toggleWarMode(w);
    assert(activeWork(w,seat)==progress);
    int before=seat.works;
    w.civ[0].money=500;
    order(w,Rush,home);
    assert(troops(seat,Tank)==1&&!seat.warWorks&&seat.works==before&&seat.pending==queue);
    auto limited=opening();auto& full=limited.tiles[home];
    toggleWarMode(limited);
    full.warProject=Rangers;full.warWorks=workCost(limited,Rangers)-1;
    advance(limited);advance(limited);
    assert(deploymentReady(limited,home)&&deploymentShortfall(limited,home)==1);
    assert(full.army==3&&full.warWorks==workCost(limited,Rangers));
    order(limited,MarchOne,home,home+1);
    advance(limited);advance(limited);
    assert(full.army==3&&troops(full,Ranger)==2&&!full.warWorks);
    auto early=opening();auto& empty=early.tiles[home];empty.army=0;empty.specialists={};
    toggleWarMode(early);
    assert(activeProject(early,empty)==Army);
    empty.army=2;assert(activeProject(early,empty)==Rangers);
    empty.pop=12;empty.disaster=2;
    auto food=output(early,home).food;
    toggleWarMode(early);
    assert(output(early,home).food<=food);
}
