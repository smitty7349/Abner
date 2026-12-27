static void disasterTests(){
    const int town=home+5,shore=town-1,bay=town+1;
    auto w=coastalVillage(town);
    assert(act(w,Improve,town,Fishery,bay).empty());
    // A nearby field still belongs to the capital's district.
    auto& field=w.tiles[town-2];
    field={};field.owner=0;field.district=home;
    w.civ[0].money=1000;
    w.round=41;w.rng=49; // Round 42 selects the second of three cities, this village.
    auto duration=[&](const World& game,int local,int nearby){
        for(int i:{town,shore,bay})assert(game.tiles[i].disaster==local);
        // A friendly field, foreign water and neutral water share the same storm.
        for(int i:{town-2,town-Cols,town+2})assert(game.tiles[i].disaster==nearby);
        assert(!game.tiles[home].disaster);
    };
    auto drought=[&](World& game,int local){
        advance(game);advance(game);
        assert(game.round==42&&game.active==0);
        duration(game,local,3);
        assert(game.tiles[town].terrain==(local==3?3:0));
    };

    blocked(w,Build,town,Shelter);
    assert(!enqueue(w,town,Shelter).empty());
    w.civ[0].tech=1<<Irrigation;w.civ[0].research=Writing;
    assert(enqueue(w,town,Shelter).empty()&&!enqueue(w,town,Shelter).empty());
    constexpr int power=(1<<Tools)|(1<<Steel)|(1<<Electricity);
    // A queued shelter gives no protection and cannot unlock the upgrade.
    auto late=w;
    late.civ[0].tech|=power;
    blocked(late,Build,town,WeatherNet);
    assert(!enqueue(late,town,WeatherNet).empty());
    drought(late,3);
    order(late,Rush,town);
    duration(late,1,3);
    assert(enqueue(late,town,WeatherNet).empty());
    order(late,Rush,town);
    duration(late,0,3);

    order(w,Rush,town);
    assert(w.tiles[town].has(Shelter)&&!queueSize(w.tiles[town]));
    blocked(w,Build,town,WeatherNet);
    w.civ[0].tech|=power;
    blocked(w,Build,home,WeatherNet);
    assert(enqueue(w,town,WeatherNet).empty()&&!enqueue(w,town,WeatherNet).empty());
    auto sheltered=w;
    drought(sheltered,1);
    advance(sheltered);advance(sheltered);
    duration(sheltered,0,2);

    // Resume with both defenses built and replay the same event.
    order(w,Rush,town);
    const auto dir=fs::path("tmp")/("empire-weather-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto slot=dir/"campaign.sav";
    World resumed;
    assert(save(w,slot.wstring())&&load(resumed,slot.wstring()));
    fs::remove(slot);fs::remove(dir);
    assert(resumed.tiles[town].has(Shelter)&&resumed.tiles[town].has(WeatherNet));
    const auto before=output(resumed,town);
    drought(resumed,0);
    const auto after=output(resumed,town);
    assert(after.food==before.food&&after.work==before.work);
}
