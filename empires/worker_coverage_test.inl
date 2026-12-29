// Two human seats, one worker, no AI, governor or production queue. A sea
// backdrop makes the land approaches to distant improvements unambiguous.
static void workerCoverageTests(){
    auto scenario=[]{
        World w;
        w.players=w.humans=2;w.civ[0].money=240;
        for(auto& t:w.tiles)t.terrain=6;
        for(int s=0;s<2;++s){
            auto& t=w.tiles[w.home(s)];t.terrain=0;t.owner=s;t.pop=2;
        }
        w.tiles[home].workers=1;
        return w;
    };
    auto field=[](World& w,int i,int terrain,int city=home)->Tile&{
        auto& t=w.tiles[i];t.owner=0;t.terrain=terrain;t.district=city;
        return t;
    };
    // Match every forecast project to the committed board, including two
    // layers on one hex. Travel is free and roads earn income immediately.
    auto play=[](World& w){
        const int cash=w.civ[0].money;
        auto expected=w;
        auto plans=workerPlans(w);
        int builds=0,travel=-1;
        for(auto p:plans){
            if(p.travel>=0){
                assert(travel<0&&check(w,MoveWorker,p.from,p.travel).empty());
                travel=p.travel;
                continue;
            }
            assert(w.inside(p.to)&&p.project!=NoWork);
            auto& t=expected.tiles[p.to];
            assert(t.owner==0&&!t.disaster&&!t.pop);
            if(p.project==Road){
                assert(!t.road()&&t.terrain!=6);
                if(t.improvement==NoWork)t.improvement=Road;
                else t.paved=true;
            }else{
                assert(t.improvement==NoWork||t.improvement==Road);
                t.paved=t.road();t.improvement=p.project;
            }
            ++builds;
        }
        assert(builds<=3&&cash>=8*builds&&w.civ[0].money==cash);
        advance(w);
        assert(w.active==1);
        int crew=0;
        for(int i=0;i<N;++i){
            const auto& t=w.tiles[i];auto& e=expected.tiles[i];
            assert(t.owner==e.owner&&t.improvement==e.improvement&&t.road()==e.road());
            if(t.workers){
                assert(t.terrain!=6&&(travel<0||travel==i));
                crew+=t.workers;
            }
            // A worker standing on coast contributes one credit this turn.
            e.workers=t.workers;e.camp=t.camp;
        }
        assert(crew==1&&w.civ[0].money==cash-8*builds+income(expected,0).money);
        advance(w);
        assert(w.active==0);
    };
    {
        auto w=scenario();
        auto ring=nearTiles(home);
        const int wanted[]={Crops,Sawmill,Quarry,Quarry,Crops,Road};
        for(int k=0;k<6;++k)field(w,ring[k],k);
        w.tiles[ring[0]].improvement=Road;
        w.tiles[ring[1]].improvement=Sawmill;
        sight(w);
        assert(toggleAllWorkers(w).empty()&&allWorkersAuto(w,0)&&!allWorkersAuto(w,1));
        for(int n=0;n<4&&!workerPlans(w).empty();++n)play(w);
        for(int k=0;k<6;++k){
            auto& t=w.tiles[ring[k]];
            assert(t.improvement==wanted[k]&&t.road());
        }
        assert(workerPlans(w).empty());
    }
    {
        auto w=scenario();
        const int town=home+11,bay=town+1,plot=town-1;
        auto& port=field(w,town,4);port.pop=2;port.district=-1;
        for(int i=home+1;i<town;++i){
            auto& t=field(w,i,0,i<home+6?home:town);
            t.improvement=Crops;t.paved=true;
        }
        w.tiles[plot].improvement=Road;w.tiles[plot].paved=false;
        field(w,bay,6,town);
        sight(w);
        assert(!port.workers&&toggleAllWorkers(w).empty()&&port.autoWorkers);
        auto first=workerPlans(w);
        assert(first.size()==1&&first.front().travel>=0);
        for(int n=0;n<4&&!workerPlans(w).empty();++n)play(w);
        assert(w.tiles[plot].improvement==Crops&&w.tiles[plot].road());
        assert(w.tiles[bay].improvement==Fishery&&!w.tiles[bay].road()&&port.workers==1);
        assert(!port.has(Harbor)&&!w.civ[0].knows(Sailing)&&workerPlans(w).empty());
    }
    {
        auto w=scenario();
        field(w,home+1,0).owner=1;
        field(w,home+2,1);
        w.tiles[home-1].terrain=0; // Available for purchase only.
        const int bay=home+Cols;
        field(w,bay,6).disaster=1;
        sight(w);
        assert(toggleAllWorkers(w).empty()&&workerPlans(w).empty());
        play(w);
        assert(!w.tiles[bay].disaster&&workerPlans(w).size()==1);
        assert(holdPosition(w,home,Worker)&&workerPlans(w).empty());
        play(w);
        w.civ[0].money=7;
        assert(workerPlans(w).empty());
        w.civ[0].money=8;
        assert(toggleAllWorkers(w).empty()&&!allWorkersAuto(w,0)&&workerPlans(w).empty());
        assert(act(w,Improve,home,Fishery,bay).empty());
        assert(w.tiles[bay].improvement==Fishery&&!w.civ[0].money);
    }
}
