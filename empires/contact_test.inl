static void contactTests(){
    World w;
    start(w,51703,0,4,1,false,1,1,true);
    const int home0=w.home(0),home2=w.home(2);
    for(auto order:{DeclareWar,OpenBorders,Trade,Peace,Aid,Sanction,Spy,Sabotage,DeclineOffer}){
        assert(act(w,order,2)=="Meet this nation first");
        assert(!w.links[0][2].offer&&!w.links[0][2].war);
    }
    assert(check(w,March,home0,home2)=="Scout the target first");
    assert(check(w,March,home0,0)=="Scout the target first");
    Routes paths(w,home0,20);
    for(int j=0;j<w.endIndex();++j)if(paths.previous[j])assert(visible(w,0,j));

    w.civ[2].stage=2;
    assert(raceAlert(w,0).side==-1);
    const auto reports=w.log[0].size();
    int outpost=-1;
    for(int i=0;i<w.endIndex();++i)if(visible(w,0,i)&&w.tiles[i].openLand()&&w.distance(i,home0)==2){outpost=i;break;}
    assert(outpost>=0);
    auto& scout=w.tiles[outpost];scout.camp=2;scout.army=1;
    sight(w);sight(w);
    assert(w.met(0,2)&&w.met(2,0)&&!w.met(0,3)&&!w.met(1,2));
    assert(w.log[0].size()==reports+1&&w.log[0].front().find("First contact")!=std::string::npos);
    assert(!(w.tiles[home2].seen&1)&&raceAlert(w,0).side==2);
    scout.camp=-1;scout.army=0;sight(w);
    assert(w.met(0,2)&&!visible(w,0,home2)&&w.log[0].size()==reports+1);
    auto outsider=w.log[1];
    assert(act(w,DeclareWar,2).empty()&&w.links[2][0].war&&w.log[1]==outsider);

    start(w,911,2,4,1,false,1,2,true);
    w.civ[0].tech|=1<<Writing;
    const int distant=w.home(1);
    w.tiles[distant].seen|=1; // Charted terrain alone does not constitute contact.
    sight(w);assert(!w.met(0,1));
    assert(act(w,Survey,distant).empty()&&w.met(0,1)&&visible(w,0,distant));
    advance(w);assert(w.met(1,0)&&!visible(w,0,distant));

    // A submerged vessel on unclaimed water leaves no identity on a distant survey.
    start(w,563,0,2,1,false,1,3,true);
    int ocean=w.index(w.cols/2,0);
    auto& boat=w.tiles[ocean];
    boat.terrain=6;boat.ship=1;boat.vessel=Submarine;boat.submerged=true;boat.surveyed=1;
    sight(w);assert(visible(w,0,ocean)&&!shipVisible(w,0,ocean)&&!w.met(0,1));
    boat.submerged=false;sight(w);assert(w.met(0,1)&&w.met(1,0));

    // One ally can be spotted by a rival without the other being seen.
    start(w,1103,1,4,1,true,1,2,true);
    assert(w.met(0,1)&&!w.met(0,2));
    w.tiles[w.home(0)].seen|=256<<2;
    sight(w);assert(w.met(0,2)&&!w.met(1,2));
    assert(act(w,Trade,2).empty()&&w.links[0][2].trade);
    assert((w.tiles[w.home(2)].seen&1)&&!(w.tiles[w.home(2)].seen&2));
    assert(!visible(w,0,w.home(2)));
    start(w,1103,1,4,1,true,1,2);
    assert(!w.uncharted&&w.met(0,2)&&act(w,Trade,2).empty());
    assert((w.tiles[w.home(2)].seen&3)==3);
}
