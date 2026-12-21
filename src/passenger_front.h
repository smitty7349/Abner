// Edit a copy. Neither an existing batch nor queued deliveries change on cancel.
void App::passengerAction(int id){
    auto* site=first();
    auto& pick=passengers;
    auto close=[&](){pick={};buttons.clear();keysOn=false;};
    if(id==CargoOpen){
        if(pick.open()||menu||paused||build||help||game.winner>=0||!site||site->side||!site->up()||
            (site->k!=Field&&site->k!=Yard)||(planner.open()&&planner.page!=Page::Units)||
            aimingNuke()||aimingSatellite()||producers().empty())return;
        pick.owner=site->id;
        pick.vehicle=site->k==Yard?LandingShip:Ferry;
        pick.editingBatch=planner.page==Page::Units;
        pick.count=pick.editingBatch?1:held(VK_SHIFT)?5:batch;
        pick.seats=pick.editingBatch?planner.cargo:library.loadouts[recipeIndex(site->k)];
        if(pick.editingBatch&&planner.mix[loadedSlot(site->k)]&&pick.seats.empty())
            pick.seats=defaultCargo(pick.vehicle);
        drag=None;restCamera();buttons.clear();quickTrain=0;objectiveKey=idleOpen=false;notice=0;
        return;
    }
    if(id==CargoCancel||!site||site->id!=pick.owner||!site->up()){close();return;}
    auto& seats=pick.seats;
    pick.warning.clear();
    if(id==CargoDefault)seats=defaultCargo(pick.vehicle);
    else if(id==CargoClear)seats.clear();
    else if(id==CargoUndo){if(!seats.empty())seats.pop_back();}
    else if(id>=CargoSeat&&id<CargoSeat+int(seats.size()))seats.erase(seats.begin()+(id-CargoSeat));
    else if(id>=CargoAdd&&id<CargoSeat){
        int index=(id-CargoAdd)%10;
        if(index>=int(std::size(passengerMenu)))return;
        Kind k=passengerMenu[index];
        if(id>=CargoMinus&&id<CargoFill){
            auto last=std::find(seats.rbegin(),seats.rend(),k);
            if(last!=seats.rend())seats.erase(last.base()-1);
        }else if(int(seats.size())>=transportSeats(pick.vehicle))pick.warning="Full. Remove a passenger to make room.";
        else if(heavy(k)&&!game.team[0].core&&!pick.editingBatch)pick.warning="Build a Tech Core to train this vehicle.";
        else if(id>=CargoFill)seats.resize(transportSeats(pick.vehicle),k);
        else seats.push_back(k);
    }else if(id==CargoConfirm||id==CargoEmpty){
        bool loaded=id==CargoConfirm&&!seats.empty();
        if(pick.editingBatch){
            if(!loaded){pick.warning="Add passengers or use the empty transport column.";return;}
            int& count=planner.mix[loadedSlot(site->k)];
            if(!count&&recipeTotal(planner.mix)>=30){pick.warning="Remove an order first. A batch holds 30.";return;}
            count=max(1,count);
            planner.cargo=seats;planner.dispatch=false;
            message="Passengers applied to all loaded transports in this batch. Save mix to keep them.";
            notice=4;close();return;
        }
        auto result=game.enqueueBatch(selected,pick.vehicle,pick.count,loaded,loaded?seats:Cargo{});
        if(!result.added){pick.warning=result.error;return;}
        string note=std::to_string(result.added)+" queued. ";
        if(!result.error.empty())note+=result.error;
        else if(loaded)note+="Right-click dry land after launch to unload.";
        else note+="Transport will launch empty.";
        if(loaded){
            library.loadouts[recipeIndex(site->k)]=seats;
            saveLibrary(note);
        }else{message=note;notice=4;audio(1);}
        close();
    }
}
void App::passengerKey(int key){
    if(key>=VK_NUMPAD1&&key<=VK_NUMPAD9)key='1'+key-VK_NUMPAD1;
    if(key>='1'&&key<'1'+int(std::size(passengerMenu)))action((held(VK_SHIFT)?CargoFill:CargoAdd)+key-'1');
    else if(key==VK_ESCAPE)action(CargoCancel);
    else if(key==VK_BACK)action(CargoUndo);
    else if(key=='C')action(CargoClear);
    else if(key=='R')action(CargoDefault);
    else if(key=='E'&&!passengers.editingBatch)action(CargoEmpty);
    else if(key==VK_RETURN)action(CargoConfirm);
}
