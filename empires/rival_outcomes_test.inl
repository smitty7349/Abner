// Exercise late civic choices separately from the campaign simulations.
void rivalOutcomeTests() {
    World w;
    start(w,2103,0,2,1,false,1);
    const int home=w.home(0);
    w.ap=1;
    // Keep a visible frontier, with no settlers or worker spending to mask the order.
    for(auto& t:w.tiles)if(t.owner==0){
        t.workers=0;
        t.army=t.pop?3:0;
        t.specialists={};
    }
    auto& field=w.tiles[home+1];
    field=Tile{};field.terrain=0;field.resource=3;field.seen=0x11;
    w.tiles[home].army=3;
    auto cultural=w;
    cultural.civ[0].focus=Culture;
    cultural.civ[0].culture=10;
    computer(cultural);
    assert(influencedTiles(cultural,0)==1&&cultural.civ[0].culture==0);

    auto rich=w;
    rich.civ[0].focus=Wealth;
    rich.tiles[home].loyalty=55;
    computer(rich);
    assert(rich.tiles[home].loyalty==80);

    // Trade and peace alone don't count. Restore passage with an AI partner.
    auto diplomatic=w;
    diplomatic.round=2;
    diplomatic.civ[0].focus=Council;
    auto& partner=diplomatic.links[0][1];
    partner.peace=4;partner.trade=5;
    diplomatic.links[1][0]=partner;
    assert(!concordPartners(diplomatic,0));
    computer(diplomatic);
    assert(partner.open&&concordPartners(diplomatic,0)==1);
}
