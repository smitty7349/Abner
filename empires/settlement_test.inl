// The settler's preview must not serve as a probe into unexplored territory.
static void settlementTests(){
    World w;
    const int site=4*Cols+6;
    auto hint=[&]{return settlementHint(w,site);};
    assert(settlementHint(w,-1).empty()&&settlementHint(w,N).empty()&&hint().empty());
    for(auto& t:w.tiles)t.seen=17;
    auto& camp=w.tiles[site];
    assert(hint().find("12 cr or 10 culture")!=std::string::npos);
    assert(hint().find("6 open hexes")!=std::string::npos);
    camp.camp=0;camp.settlers=1;
    auto& sea=w.tiles[site+1];
    sea.terrain=6;
    assert(hint().find("Port site")!=std::string::npos&&hint().find("6 open hexes")!=std::string::npos);
    sea.owner=1;
    assert(hint().find("5 open hexes")!=std::string::npos);
    sea.seen=1;
    auto fog=hint();
    assert(fog.find("Port")==std::string::npos&&fog.find("fog")!=std::string::npos);
    sea.terrain=0;sea.owner=-1;
    assert(hint()==fog);
    sea.owner=1;sea.pop=4;sea.army=2;
    assert(hint()==fog);
    sea.seen=17;
    assert(hint().find("Too close")!=std::string::npos);
    sea={};sea.seen=17;

    auto& rival=w.tiles[site+2];
    rival.seen=1;
    const auto before=hint();
    camp.terrain=4;
    assert(hint().size()<=64);
    camp.terrain=0;
    rival.owner=1;rival.pop=1;
    assert(hint()==before);
    rival.seen=17;
    assert(hint().find("Too close")!=std::string::npos);
    rival={};rival.seen=17;
    w.tiles[site+3].pop=2;w.tiles[site+3].owner=1;
    camp.owner=0;camp.camp=-1;camp.terrain=4;
    assert(check(w,Settle,site).empty());
    assert(hint().find("Found")!=std::string::npos&&hint().find("Port site")!=std::string::npos);
    assert(hint().find("fog")==std::string::npos);
    w.active=1;
    assert(hint().empty()); // Other human's turn.
}
