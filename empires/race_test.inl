// Included by test.cpp. Race information is public, including in hotseat.
static void raceTests(){
    for(int size=0;size<MapSizes;++size){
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
            assert(goal(w,1,Space)==25*stage+25*(cost/2)/cost);
            town.works=cost-1;
            assert(goal(w,1,Space)==25*stage+24);
        }
        town.works=workCost(w,Colony);
        assert(goal(w,1,Space)==74&&w.winner<0);
        town.project=Farm;town.works=10;town.pending[0]=Colony;
        assert(goal(w,1,Space)==50); // Work on another project does not count.
        town.pending[0]=Idle;
        rival.stage=3;
        assert(goal(w,1,Space)==75);
    }

    // Every seat can complete each live path on every world size.
    for(int size=0;size<MapSizes;++size)for(int side=0;side<4;++side)for(int path:victoryPaths){
        World race;
        start(race,811,size%3,4,4,false,1,size);
        race.active=side;
        auto& nation=race.civ[side];
        switch(path){
        case Domination:
            for(int i=0;i<4;++i)race.tiles[race.home(i)].owner=side;
            break;
        case Wealth:
            productiveCities(race,side);
            assert(income(race,side).money>=prosperityIncome(race));
            nation.prosperityTurns=sustainTurns-1;
            break;
        case Culture:
            productiveCities(race,side);markTerritory(race,side);
            assert(income(race,side).culture>=influenceRate(race));
            nation.influenceTurns=sustainTurns-1;
            break;
        case Council:
            for(int partner:{(side+1)%4,(side+2)%4}){
                auto& p=race.links[side][partner];
                p.peace=p.trade=p.open=4;
                race.links[partner][side]=p;
                p.brokered=true;
            }
            nation.concordTurns=concordTarget(race)-1;
            break;
        case Space:nation.stage=3;nation.voyage=voyageDistance-1;break;
        }
        advance(race);
        ended(race,side,Ending(path));
    }
    auto w=opening(4,true);
    w.civ[0].culture=1200;
    w.civ[1].stage=2;
    auto alert=raceAlert(w,0);
    assert(alert.side==-1&&alert.path==-1&&alert.percent==0);
    w.civ[2].stage=2;
    alert=raceAlert(w,0);
    assert(alert.side==2&&alert.path==Space&&alert.percent==50);
    w.civ[3].stage=3;w.civ[3].voyage=3;
    alert=raceAlert(w,0);
    assert(alert.side==3&&alert.path==Space&&alert.percent==87);
    w.civ[2].stage=3;w.civ[2].voyage=3;
    assert(raceAlert(w,0).side==2);
    assert(leadingGoal(w,2)==Space&&!visible(w,0,w.home(2)));
    assert(raceAlert(w,3).side==1);
    w.tiles[w.home(2)].pop=0;
    assert(leadingGoal(w,2)==-1&&raceAlert(w,0).side==3);
}
