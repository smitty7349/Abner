// Included by test.cpp. Race information is public, including in hotseat.
static void raceTests(){
    for(int size=0;size<3;++size){
        World w;
        start(w,3,0,2,1,false,1,size);
        auto& town=w.tiles[w.home(1)];
        auto& rival=w.civ[1];
        assert(goal(w,1,Space)==0);
        for(int stage=0;stage<3;++stage){
            rival.stage=stage;
            int project=Station+stage;
            int cost=workCost(w,project);
            town.project=project;
            town.works=cost/2;
            assert(goal(w,1,Space)==(2*stage+1)*100/6);
            town.works=cost-1;
            assert(goal(w,1,Space)==(stage+1)*100/3-(stage==2));
        }
        town.works=workCost(w,Colony);
        assert(goal(w,1,Space)==99&&w.winner<0);
        town.project=Farm;town.works=10;town.pending[0]=Colony;
        assert(goal(w,1,Space)==66); // Work on another project does not count.
        town.pending[0]=Idle;
        rival.stage=3;
        assert(goal(w,1,Space)==100);
    }

    auto w=opening(4,true);
    w.civ[0].culture=1200;
    w.civ[1].stage=2;
    w.civ[2].culture=1039; // One short of 80 percent.
    auto alert=raceAlert(w,0);
    assert(alert.side==-1&&alert.path==-1&&alert.percent==0);
    w.civ[2].stage=2;
    assert(leadingGoal(w,2)==Culture);
    alert=raceAlert(w,0);
    assert(alert.side==2&&alert.path==Space&&alert.percent==66);
    w.civ[3].culture=1040;
    alert=raceAlert(w,0);
    assert(alert.side==3&&alert.path==Culture&&alert.percent==80);
    w.civ[2].culture=1040;
    assert(raceAlert(w,0).side==2); // Same percent, use nation order.
    auto& town=w.tiles[w.home(2)];
    town.project=Colony;town.works=180;
    assert(!visible(w,0,w.home(2)));
    alert=raceAlert(w,0);
    assert(alert.side==2&&alert.path==Space&&alert.percent==83);
    assert(leadingGoal(w,2)==Space&&!visible(w,0,w.home(2)));
    assert(raceAlert(w,3).side==0);
    town.pop=0;
    assert(leadingGoal(w,2)==-1&&raceAlert(w,0).side==3);
}
