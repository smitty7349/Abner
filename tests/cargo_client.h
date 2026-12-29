// Exercise the visible controls, old quick orders and template editor in a real match.
{
    auto previousLibrary=library;
    library={};action(Start);batch=1;
    auto& dock=game.add(0,Yard,game.harbor[0]);
    auto& hangar=game.add(0,Field,{36,109});
    game.team[0].metal=6000;game.economy();
    r.resize(960,624,v);
    key('C');record="build/cargo-yard.bmp";draw();click(Buy+LandingShip);
    ensure(passengers.open()&&passengers.vehicle==LandingShip&&passengers.seats.empty());
    auto frozen=game.ticks;advance(.2f);ensure(frozen==game.ticks);
    key('3');ensure(passengers.seats.empty()&&!passengers.warning.empty());
    draw();click(CargoAdd);key('4');key('2');key('6');key('5');
    draw();click(CargoFill+1);key('1');ensure(passengers.seats.size()==8);
    draw();click(CargoSeat+6);key(VK_BACK);
    Cargo landing{Tank,Vanguard,Truck,Salvager,Mole,Truck};
    ensure(passengers.seats==landing);
    record="build/cargo-ship.bmp";draw();click(CargoConfirm);
    ensure(!passengers.open()&&dock.queue.size()==1&&dock.queue.front().cargo==landing);
    key('C');key('0');ensure(dock.queue.size()==2&&dock.queue.back().cargo==landing);
    key('V');draw();click(CargoOpen);ensure(passengers.open()&&passengers.seats.empty());
    key('R');ensure(passengers.seats==defaultCargo(Ferry));
    key('C');key('5');key('1');key('2');
    Cargo flight{Mole,Tank,Truck};
    record="build/cargo-air.bmp";draw();key(VK_RETURN);
    ensure(!passengers.open()&&hangar.queue.size()==1&&hangar.queue.front().cargo==flight);
    key('U');ensure(passengers.seats==flight);key('C');key(VK_ESCAPE);
    ensure(hangar.queue.size()==1&&!passengers.open());
    draw();click(Buy+Ferry);ensure(passengers.seats==flight);
    draw();click(CargoEmpty);ensure(hangar.queue.size()==2&&!hangar.queue.back().loaded);
    key('V');key('6');ensure(hangar.queue.back().cargo==flight);
    key('C');key('U');ensure(passengers.seats==landing);mouseDown(2,false);mouseUp(2);
    ensure(!passengers.open()&&dock.queue.size()==2);
    game.add(0,Core,{16,107});game.economy();
    for(auto* site:{&hangar,&dock}){
        key(site==&hangar?'V':'C');key('T');draw();click(ClearBatch);
        draw();click(CargoOpen);ensure(passengers.editingBatch);
        key('C');key('3');key('7');key(VK_RETURN);
        Cargo heavyPair{Arty,Fortress};
        ensure(planner.cargo==heavyPair&&recipeTotal(planner.mix)==1);
        record=site==&hangar?"build/cargo-batch-air.bmp":"build/cargo-batch-ship.bmp";draw();
        click(SaveBatch);draw();click(PrintBatch);
        ensure(site->queue.back().cargo==heavyPair);
        key(VK_ESCAPE);key('T');ensure(planner.cargo==heavyPair);
        key(VK_ESCAPE);key('U');ensure(passengers.seats==(site==&hangar?flight:landing));
        key(VK_ESCAPE);
    }
    // Bring both fronts online. A half-full transport waits for our landing
    // command and cannot silently collect extra troops on the crossing.
    for(int i=0;i<5;++i)game.add(0,Power,{50.f+i*6,112});
    game.economy();
    for(auto* site:{&dock,&hangar}){
        ensure(site->job==Job::Running);
        site->built=site->queue.front().seconds();
        game.industry(*site);
        auto* transport=game.find(0,site==&dock?LandingShip:Ferry);
        ensure(transport&&transport->loading&&!transport->hasDrop);
        auto idle=idleUnits();
        ensure(std::find(idle.begin(),idle.end(),transport->id)!=idle.end());
        ensure(game.cargoCount(*transport)==(site==&dock?6:3));
        selected={transport->id};v.span=53;v.focus(transport->p);v.adjust();
        mouse={10,10};record=site==&dock?"build/cargo-ready-ship.bmp":"build/cargo-ready-air.bmp";draw();
        mouse={v.w*.5f,30};mouseDown(2,false);mouseUp(2);
        ensure(transport->hasDrop&&transport->dropBeacon==2);
    }
    for(int i=0;i<460&&game.armies[0].landings<9;++i)play(1);
    ensure(game.armies[0].landings==9);
    r.resize(1440,850,v);library=previousLibrary;
    log<<"Custom passengers, seat controls, quick builds and saved air and sea batches passed.\n";
}
