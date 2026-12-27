// A pending proposal, an active deal and both new projects survive the same save.
static void storage7Tests(){
    const auto dir=fs::path("tmp")/("empire-v7-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=dir/"campaign.sav";
    auto w=opening(4,true);
    w.links[0][3].offer=3;
    for(auto* link:{&w.links[0][2],&w.links[2][0]})link->trade=link->open=7;
    w.civ[0].tech=(1<<Writing)|(1<<Banking)|(1<<Tools)|(1<<Steel)|(1<<Engines);
    w.tiles[home].built|=buildingBit(Market)|buildingBit(Mill);
    assert(enqueue(w,home,Bank).empty()&&enqueue(w,home,Factory).empty());
    // Acquired cities can retain buildings their new owners cannot yet build.
    w.tiles[other].built|=(1<<Bank)|(1<<Factory);
    World copy;
    assert(save(w,file.wstring())&&load(copy,file.wstring()));
    assert(copy.links[0][3].offer==3&&!copy.links[0][3].open);
    assert(copy.links[0][2].open==7&&copy.links[2][0].open==7);
    assert(copy.tiles[home].project==Bank&&copy.tiles[home].pending[0]==Factory);
    assert(copy.tiles[other].has(Bank)&&copy.tiles[other].has(Factory));

    auto reject=[&](auto alter){
        auto bad=w;
        alter(bad);
        assert(save(bad,file.wstring())&&!load(copy,file.wstring()));
        assert(copy.links[0][2].open==7&&copy.links[0][3].offer==3);
    };
    reject([](World& b){b.links[0][2].open=6;});
    reject([](World& b){b.links[2][0].trade=6;});
    reject([](World& b){b.links[2][0].offer=3;});
    reject([](World& b){b.links[0][2].embargo=1;});
    reject([](World& b){b.links[0][1].offer=3;}); // Allied seats.
    reject([](World& b){b.links[3][0].embargo=1;});
    reject([](World& b){
        for(auto* p:{&b.links[0][3],&b.links[3][0]}){p->war=true;p->warStart=1;}
    });
    reject([](World& b){b.tiles[home+1].built|=1<<Factory;});
    reject([](World& b){b.civ[0].tech&=~(1<<Banking);});
    fs::remove(file);fs::remove(dir);
}
