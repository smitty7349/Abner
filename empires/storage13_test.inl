static void storage13Tests(){
    const auto dir=fs::path("tmp")/("empire-v13-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=dir/"campaign.sav";
    auto w=opening();
    World copy;
    auto restore=[&](bool previous=false){
        assert(save(w,file.wstring()));
        if(previous){
            // Zero progress and no cultural tiles preserve the exact v12 body.
            auto data=bytes(file);
            assert(data.find("EMPIRES-14 ")==0);
            data.replace(8,2,"12");
            std::ofstream(file,std::ios::binary)<<data;
        }
        return load(copy,file.wstring());
    };
    auto& c=w.civ[0];
    w.civ[1].focus=Science;
    c.mobilized=true;
    w.tiles[home].veteran=7;
    assert(restore(true));
    assert(copy.civ[1].focus==Space&&copy.civ[0].mobilized&&copy.tiles[home].veteran==7);
    assert(!copy.civ[0].prosperityTurns&&!copy.civ[0].influenceTurns&&!copy.civ[0].concordTurns&&!copy.civ[0].voyage);
    assert(!copy.tiles[home].cultural);
    for(auto outcome:{Science,Legacy}){
        w.winner=0;w.ending=outcome;w.round=Limit;
        assert(restore(true)&&copy.winner==0&&copy.ending==outcome);
        w=copy;
        assert(restore()&&copy.winner==0&&copy.ending==outcome);
    }
    w.winner=w.ending=-1;
    trainOfficers(w);
    c.prosperityTurns=1;c.influenceTurns=2;c.concordTurns=concordTarget(w)-1;c.stage=3;c.voyage=3;
    w.civ[1].concordTurns=1;
    assert(!restore(true)); // Nation extension is unavailable before v13.
    const int bay=(w.rows-1)*Cols+w.cols-1;
    auto& water=w.tiles[bay];water={};water.terrain=6;water.owner=0;water.district=home;
    w.tiles[home].cultural=w.tiles[home+1].cultural=water.cultural=true;
    w.links[0][1].peace=w.links[1][0].peace=4;w.links[0][1].brokered=true;
    assert(restore());
    assert(copy.links[0][1].brokered&&!copy.links[1][0].brokered);
    const auto& loaded=copy.civ[0];
    assert(loaded.officers&&loaded.mobilized&&loaded.prosperityTurns==1&&loaded.influenceTurns==2);
    assert(loaded.concordTurns==concordTarget(w)-1&&loaded.voyage==3&&copy.civ[1].concordTurns==1);
    assert(copy.tiles[home].cultural&&copy.tiles[home+1].cultural&&copy.tiles[bay].cultural);
    auto reject=[&](int& field,int maximum){
        const int original=field;
        for(int invalid:{-1,maximum,maximum+1}){
            field=invalid;
            assert(!restore());
        }
        field=original;
    };
    reject(c.prosperityTurns,sustainTurns);reject(c.influenceTurns,sustainTurns);
    reject(c.concordTurns,concordTarget(w));reject(c.voyage,voyageDistance);
    c.stage=2;assert(!restore());
    c.stage=3;water.owner=water.district=-1;
    assert(!restore()&&copy.tiles[bay].cultural&&copy.tiles[bay].owner==0&&loaded.voyage==3);
    w=opening();
    w.tiles[home].cultural=true;
    assert(!restore(true)); // The cultural claim bit was reserved in v12.
    w.tiles[home].cultural=false;
    w.round=Limit;w.ending=Draw;w.winner=w.players;
    assert(!restore(true)&&restore()&&copy.ending==Draw&&copy.winner==copy.players);
    --w.round;assert(!restore());
    ++w.round;w.winner=0;assert(!restore());
    w.winner=w.players;w.ending=Legacy;assert(!restore());
    assert(copy.ending==Draw&&copy.round==Limit);
    w.ending=Draw;
    for(auto& t:w.tiles)if(t.owner==0)t={};
    assert(restore()&&copy.active==0&&!towns(copy,copy.active)&&towns(copy,1));
    for(auto& t:w.tiles)if(t.owner==1)t={};
    assert(!restore()&&towns(copy,1));
    fs::remove(file);fs::remove(dir);
}
