// A single road with ocean on both sides. No detour can hide an illegal crossing.
static void borderTests(){
    constexpr int ally=1,rival=2,border=home+1,beyond=home+2;
    auto w=opening(4,true);
    w.humans=1;
    for(auto& t:w.tiles)if(!t.pop){t={};t.terrain=6;}
    w.tiles[home].settlers=1;
    for(int i:{border,beyond}){
        auto& t=w.tiles[i];
        t={};t.seen=17;t.improvement=Road;
    }
    const std::vector<int> road={home,border,beyond};
    auto& field=w.tiles[border];
    auto& us=w.links[0][rival];
    auto& them=w.links[rival][0];
    auto closedToCivilians=[&]{
        assert(marchPath(w,home,beyond,4,true).empty());
        for(auto a:{MoveWorker,MoveSettler}){
            blocked(w,a,home,border);
            blocked(w,a,home,beyond);
        }
    };
    auto noPassage=[&]{
        assert(marchPath(w,home,beyond,4).empty());
        blocked(w,March,home,beyond);
    };

    assert(marchPath(w,home,beyond,1)==road&&marchPath(w,home,beyond,1,true)==road);
    for(auto a:{March,MoveWorker,MoveSettler})assert(check(w,a,home,beyond).empty());
    field.owner=ally;
    closedToCivilians();
    assert(marchPath(w,home,beyond,1)==road&&check(w,March,home,beyond).empty());
    blocked(w,DeclareWar,ally);
    blocked(w,DeclareWar,0);

    field.owner=rival;
    // Human proposals need consent. A trade counteroffer grants no passage.
    {
        auto proposal=w;
        proposal.humans=4;
        proposal.active=rival;
        order(proposal,OpenBorders,0);
        proposal.active=0;
        assert(proposal.links[rival][0].offer==3&&!proposal.links[0][rival].open);
        blocked(proposal,March,home,beyond);
        auto decline=proposal;
        order(decline,DeclineOffer,rival);
        assert(!decline.links[rival][0].offer&&!decline.links[0][rival].trade);
        auto counter=proposal;
        order(counter,Trade,rival);
        assert(counter.links[0][rival].offer==1&&!counter.links[rival][0].offer);
        blocked(counter,March,home,beyond);
        order(proposal,OpenBorders,rival);
        for(auto& link:{proposal.links[0][rival],proposal.links[rival][0]})
            assert(!link.offer&&link.open==10&&link.trade==10);
        proposal.links[0][rival].open=proposal.links[rival][0].open=1;
        proposal.links[0][rival].trade=proposal.links[rival][0].trade=1;
        for(int seat=0;seat<4;++seat)advance(proposal);
        assert(!proposal.links[0][rival].open&&!proposal.links[rival][0].open);
        blocked(proposal,March,home,beyond);
    }
    {
        auto treaty=w;
        auto& p=treaty.links[0][rival];
        auto& q=treaty.links[rival][0];
        p.opinion=q.opinion=-1;
        blocked(treaty,OpenBorders,rival);
        p.opinion=q.opinion=0;
        order(treaty,OpenBorders,rival);
        assert(p.trade==10&&q.trade==10&&p.open==10&&q.open==10);
        for(auto a:{March,MoveWorker,MoveSettler}){
            blocked(treaty,a,home,border);
            auto pass=treaty;
            order(pass,a,home,beyond);
            assert(pass.tiles[border].owner==rival&&pass.tiles[beyond].camp==0);
            pass=treaty;
            pass.tiles[border].seen=1;
            blocked(pass,a,home,beyond);
            pass.tiles[border].seen=17;pass.tiles[border].workers=1;
            blocked(pass,a,home,beyond);
        }
        auto reverse=treaty;
        reverse.active=rival;
        reverse.tiles[home].owner=rival;
        reverse.tiles[border].owner=0;
        sight(reverse);
        for(auto a:{March,MoveWorker,MoveSettler})
            assert(check(reverse,a,home,beyond).empty());
        for(auto cancel:{DeclareWar,Sanction}){
            auto broken=treaty;
            order(broken,cancel,rival);
            assert(!broken.links[0][rival].open&&!broken.links[rival][0].open);
            blocked(broken,OpenBorders,rival);
            blocked(broken,MoveWorker,home,beyond);
        }
    }
    for(int trade:{0,8}){
        us.trade=them.trade=trade;
        blocked(w,March,home,border);
        noPassage();
        closedToCivilians();
        assert(!us.war&&!them.war&&us.trade==trade&&them.trade==trade);
    }
    // An explicit assault is a declaration and occupation, even without a guard.
    auto invasion=w;
    order(invasion,Assault,home,border);
    assert(invasion.links[0][rival].war&&invasion.links[rival][0].war);
    assert(invasion.tiles[border].owner==0&&invasion.tiles[border].army>0);

    us.offer=them.offer=2;
    order(w,DeclareWar,rival);
    for(auto& link:{us,them}){
        assert(link.war&&link.warStart==w.round&&link.opinion==-22);
        assert(!link.trade&&!link.offer);
    }
    blocked(w,DeclareWar,rival);
    blocked(w,Peace,rival);
    closedToCivilians();

    // Only visible, empty enemy fields are passable. A camp has no land title.
    field.seen=1;noPassage();field.seen=17;
    for(auto occupant:{&Tile::pop,&Tile::army,&Tile::workers,&Tile::settlers}){
        field.*occupant=1;
        noPassage();
        field.*occupant=0;
    }
    field.owner=-1;field.camp=rival;field.army=1;
    noPassage();
    field.camp=-1;field.army=0;field.owner=3;
    noPassage(); // The war does not open a third nation's border.
    field.owner=rival;
    assert(marchPath(w,home,beyond,1)==road);
    auto march=w;
    order(march,March,home,beyond);
    assert(march.tiles[border].owner==rival&&!march.tiles[border].army);
    assert(march.tiles[beyond].owner==-1&&march.tiles[beyond].camp==0&&march.tiles[beyond].army>0);

    w.round+=warFatigue;
    order(w,Peace,rival);
    assert(!us.war&&!them.war&&us.peace&&them.peace);
    blocked(w,DeclareWar,rival);
    blocked(w,Assault,home,border);
    blocked(w,March,home,border);
    noPassage();
}
