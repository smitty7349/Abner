// War mode borrows production while leaving the five ordinary slots, their
// reserved materials, governor and specialist preferences with the city.
void toggleWarMode(World& w){
    if(w.winner>=0)return;
    auto& nation=w.civ[w.active];
    nation.mobilized=!nation.mobilized;
    notify(w,w.active,nation.mobilized?
        "War mode on. Cities train troops. Orders and jobs saved.":
        "War mode off. City queues and jobs resumed. Training progress saved.");
}

// Call with a resident city from w.tiles. Consider only visible border threats.
bool warDefense(const World& w,const Tile& t){
    if(!t.army||t.wallHit||t.army<armyLimit(w,t.owner)/3)return true;
    for(int j:w.nearTiles(int(&t-w.tiles.data()))){
        const auto& neighbor=w.tiles[j];
        int rival=neighbor.side();
        if(neighbor.army&&rival>=0&&!w.ally(t.owner,rival)&&visible(w,t.owner,j))return true;
    }
    return false;
}
int activeProject(const World& w,const Tile& t){
    if(!inWarMode(w,t))return t.project;
    if(t.warProject)return t.warProject;
    const int i=int(&t-w.tiles.data());
    const bool defense=warDefense(w,t);
    const int rate=max(1,localOutput(w,i).work);
    const int space=armyLimit(w,t.owner)-t.army;
    int best=Idle,score=0;
    for(int k=0;k<Worker;++k){
        const int p=training[k],n=batch(w,t.owner,k);
        if(space>0&&n>space)continue;
        if(!projectRequirements(w,i,p).empty())continue;
        int turns=(workCost(w,p)+rate-1)/rate;
        int attack=unitAttack[k],guard=unitDefense[k];
        if(t.terrain==1||t.terrain==2){
            const int terrain=k==Ranger?2:k==Tank?-3:0;
            guard+=terrain;
        }
        // Favor primary strength, then speed and multi-soldier batches.
        // Defenders under pressure have a shorter planning horizon.
        int strength=defense?4*guard+attack:4*attack+guard;
        int value=strength*(9+n)*100/(turns+(defense?1:3));
        if(value>score){score=value;best=p;}
    }
    return best;
}
static void deployMilitary(Tile&,int,int);
static void trainForWar(World& w,Tile& t,int work){
    if(!t.warProject)t.warProject=activeProject(w,t);
    if(!t.warProject)return;
    const int k=trainedKind(t.warProject),cost=workCost(w,t.warProject);
    const bool waiting=t.warWorks==cost;
    t.warWorks=min(cost,t.warWorks+work);
    if(t.warWorks<cost)return;
    if(!room(w,t,k)){
        if(!waiting)notify(w,t.owner,cityName(t)+" training complete. Move troops out to deploy.");
        return;
    }
    const int n=batch(w,t.owner,k);
    deployMilitary(t,k,n);
    t.ready=k;t.warProject=Idle;t.warWorks=0;
    notify(w,t.owner,cityName(t)+" deployed "+to_string(n)+" "+(n==1?singleNames[k]:unitNames[k])+".");
}
