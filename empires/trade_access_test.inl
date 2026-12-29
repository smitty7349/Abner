static void tradeAccessTests(){
    constexpr int town=home+3,port=home+6;
    auto w=opening();
    auto& city=w.tiles[town];
    auto& seat=w.tiles[home];
    city={};city.owner=0;city.pop=1;city.name=4;
    for(int i:{home+1,home+2}){
        auto& field=w.tiles[i];field={};field.owner=0;field.improvement=Road;
    }
    auto& bridge=w.tiles[home+1];
    bridge.improvement=Crops; // An overlay road must count, a farm alone must not.
    auto& tech=w.civ[0].tech;
    tech=(1<<Writing)|(1<<Banking)|(1<<Tools)|(1<<Steel)|(1<<Electricity)|(1<<Computing);
    auto locked=[&](int p){
        blocked(w,Build,town,p);
        const auto why=queueCheck(w,town,p);
        assert(!why.empty()&&enqueue(w,town,p)==why&&!city.project);
    };
    city.built=buildingBit(Market);
    locked(Bank);
    city.pop=2;
    assert(queueCheck(w,town,Bank).empty()&&check(w,Build,town,Bank).empty());
    city.built|=buildingBit(Bank);
    locked(ExchangeHall);
    city.pop=3;
    assert(queueCheck(w,town,ExchangeHall).empty());
    city.pop=1;city.built=buildingBit(Shelter);
    assert(queueCheck(w,town,WeatherNet).empty());

    constexpr auto lending=buildingBit(Market)|buildingBit(Bank)|buildingBit(School)|buildingBit(Temple);
    seat.built=lending;city.built=buildingBit(Market);
    const auto base=output(w,town),before=income(w,0);
    const int fieldMoney=output(w,home+1).money;
    locked(Bank);
    bridge.paved=true;
    auto support=[&](const World& game,int on){
        auto y=output(game,town);
        // The town's own Market earns two credits per treaty independently.
        const int market=game.links[0][1].trade?2:0;
        assert(y.money==base.money+market+2*on&&y.science==base.science+2*on&&y.culture==base.culture+on);
    };
    support(w,1);
    const auto net=income(w,0);
    assert(net.money==before.money+2+output(w,home+1).money-fieldMoney);
    assert(net.science==before.science+2&&net.culture==before.culture+1);
    auto paid=w;
    advance(paid);
    assert(paid.civ[0].money==w.civ[0].money+net.money&&paid.civ[0].culture==w.civ[0].culture+net.culture);
    assert(paid.civ[0].studied==w.civ[0].studied+net.science);
    // The lender supplies specialists, never the research or a missing local tier.
    city.built=0;locked(Bank);
    city.built=buildingBit(Market);tech&=~(1<<Banking);locked(Bank);
    tech|=1<<Banking;
    seat.damage=1;support(w,0);locked(Bank);seat.damage=0;
    bridge.raid=1;support(w,0);locked(Bank);bridge.raid=0;
    assert(check(w,Build,town,Bank).empty()&&enqueue(w,town,Bank).empty());
    bridge.paved=false;
    assert(validProduction(w)&&city.project==Bank);
    const auto dir=fs::path("tmp")/("trade-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=(dir/"severed.sav").wstring();
    World restored;
    assert(save(w,file)&&load(restored,file)&&restored.tiles[town].project==Bank);
    fs::remove(file);fs::remove(dir);
    assert(cancelProject(w,town,0).empty());locked(Bank);

    // The remote lender reaches the town via a port pair and the capital's road.
    bridge.paved=true;
    auto& remote=w.tiles[port];remote={};remote.owner=0;remote.pop=3;remote.terrain=4;
    seat.terrain=4;seat.built=buildingBit(Harbor);
    remote.built=lending|buildingBit(Harbor);
    support(w,0);
    tech|=(1<<Irrigation)|(1<<Sailing);
    w.civ[0].research=Philosophy;
    support(w,1);
    city.built|=buildingBit(Barracks);remote.built|=buildingBit(Barracks)|buildingBit(Garrison);
    assert(queueCheck(w,town,Garrison).empty());
    seat.built|=lending;support(w,1); // Two suppliers cannot double one service.
    seat.built=0;support(w,0);

    // A trade pact links the capitals. Only real buildings can be lent onward.
    w.tiles[other].built=lending|buildingBit(Barracks)|buildingBit(Garrison);
    auto& pact=w.links[0][1];auto& reverse=w.links[1][0];
    pact.trade=1;support(w,0);
    reverse.trade=1;support(w,1);
    assert(queueCheck(w,town,Bank).empty());
    locked(Garrison); // A foreign capital cannot lend military facilities.
    pact.embargo=1;support(w,0);pact.embargo=0;
    pact.war=reverse.war=true;support(w,0);pact.war=reverse.war=false;
    bridge.paved=false;support(w,0);bridge.paved=true;
    advance(w);advance(w);
    assert(!pact.trade&&!reverse.trade&&output(w,town).science==base.science);

    auto chain=opening(3);
    chain.tiles[chain.home(2)].built=buildingBit(School);
    const auto ownScience=output(chain,home).science,neighborScience=output(chain,other).science;
    chain.links[0][1].trade=chain.links[1][0].trade=3;
    chain.links[1][2].trade=chain.links[2][1].trade=3;
    assert(output(chain,other).science==neighborScience+2&&output(chain,home).science==ownScience);
}
