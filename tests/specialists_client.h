// Keep production shortcuts on the same path as normal player input.
{
    action(Start);
    auto& land=game.add(0,Factory,{40,100});
    auto& sea=game.add(0,Yard,game.harbor[0]);
    auto& air=game.add(0,Field,{36,109});
    game.add(0,Core,{16,107});
    game.add(0,Power,{54,105});
    game.team[0].metal=6000;
    batch=1;game.economy();
    for(auto* site:{&land,&sea,&air}){
        key(site==&land?'Z':site==&sea?'C':'V');draw();
        ensure(quickTrain==site->id);
        for(int n=0;n<4;++n){
            int slot=(site==&sea?6:7)+n;
            Kind k=Kind((site==&land?Vanguard:site==&sea?Kraken:Phantom)+n);
            auto it=std::find_if(buttons.begin(),buttons.end(),[&](auto& b){return b.id==Buy+k;});
            ensure(it!=buttons.end()&&it->rect.w>=90&&it->rect.h>=26);
            key('0'+slot%10);
            ensure(int(site->queue.size())==n+1&&site->queue.back().kind==k);
        }
        if(site==&air){record="build/specialist-production.bmp";draw();}
    }
    action(SpaceOpen);draw();click(SpaceEclipse);
    ensure(air.queue.size()==5&&air.queue.back().kind==Eclipse);
    key('0');ensure(air.queue.size()==6);key(VK_ESCAPE);
    ensure(!spacePanel.open);
    action(Start);
    auto& ship=game.add(0,LandingShip,{47,98});
    for(int i=0;i<9;++i)game.add(0,i%2?Tank:Truck,{39.f+i,93});
    game.economy();selected={ship.id};draw();key('U');
    ensure(game.cargoCount(ship,true)==8);
    v.span=40;v.focus(ship.p);v.adjust();
    record="build/ramp.bmp";draw();
    ensure(game.deliver(ship,game.nav.middle,2).empty());
    for(int i=0;i<400&&game.armies[0].landings<8;++i)play(1);
    ensure(!game.cargoCount(ship,true)&&game.armies[0].landings==8);
    log<<"Specialist shortcuts, orbital launch, eight-seat boarding and disembarkation passed.\n";
}
