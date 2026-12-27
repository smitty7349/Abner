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

    // Each of the four nations can finish each route on every size. Set
    // up the last requirement and trigger the actual end check via an order.
    for(int size=0;size<3;++size)for(int side=0;side<4;++side)for(int path=0;path<Legacy;++path){
        World race;
        start(race,811,size,4,4,false,1,size);
        race.active=side;
        auto& nation=race.civ[side];
        const int seat=race.home(side);
        int cities=0;
        switch(path){
        case Domination:
            for(int i=0;i<4;++i)race.tiles[race.home(i)].owner=side;
            break;
        case Wealth:case Science:{
            for(int i=0;i<N&&cities<prosperityCities(race);++i){
                auto& town=race.tiles[i];
                if(!race.inside(i)||town.terrain==6||(i!=seat&&town.side()>=0))continue;
                town.owner=side;town.pop=3;
                if(path==Wealth&&cities<prosperityBanks(race))town.built=buildingBit(Market)|buildingBit(Bank);
                if(path==Science&&cities<4)town.built=buildingBit(School);
                ++cities;
            }
            if(path==Wealth)nation.money=prosperityCredits(race);
            else nation.tech=(1<<TechCount)-1;
            break;
        }
        case Culture:nation.culture=cultureTarget(race);break;
        case Council:
            nation.favor=favorTarget(race);
            for(int partner:{(side+1)%4,(side+2)%4}){
                race.links[side][partner].peace=race.links[side][partner].trade=3;
                race.links[partner][side]=race.links[side][partner];
            }
            break;
        case Space:nation.stage=3;break;
        }
        order(race,Workforce,seat,1);
        ended(race,side,Ending(path));
    }

    auto w=opening(4,true);
    w.civ[0].culture=1200;
    w.civ[1].stage=2;
    w.civ[2].culture=cultureTarget(w)*4/5-1; // One short of 80 percent.
    auto alert=raceAlert(w,0);
    assert(alert.side==-1&&alert.path==-1&&alert.percent==0);
    w.civ[2].stage=2;
    assert(leadingGoal(w,2)==Culture);
    alert=raceAlert(w,0);
    assert(alert.side==2&&alert.path==Space&&alert.percent==66);
    w.civ[3].culture=cultureTarget(w)*4/5;
    alert=raceAlert(w,0);
    assert(alert.side==3&&alert.path==Culture&&alert.percent==80);
    w.civ[2].culture=cultureTarget(w)*4/5;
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
