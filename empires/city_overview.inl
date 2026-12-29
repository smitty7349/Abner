// Production status on the map, in turn review, and in the city list.
static int cityPriority(const World& w,int i){
    const auto& t=w.tiles[i];
    if(t.owner!=w.active||!t.pop)return 0;
    if(t.wallHit)return 6;
    if(t.damage)return 5;
    if(deploymentShortfall(w,i))return deploymentReady(w,i)?4:2;
    if(t.loyalty<25)return 3;
    return !activeProject(w,t)&&!t.governor?1:0;
}
static int cityAttention(const World& w){
    int total=0;
    for(int i=0;i<N;++i)if(cityPriority(w,i))++total;
    return total;
}
static string deploymentHint(const World& w,int i){
    int n=deploymentShortfall(w,i);
    int k=trainedKind(activeProject(w,w.tiles[i]));
    string unit=k==Worker?"worker":k==Settler?"settler":"troop";
    return "Move "+num(n)+" "+unit+(n==1?"":"s")+" out";
}
void Client::cityOverview(){
    // War production may score many unit types. Do that once per city, never in the sort.
    struct Entry {int tile,priority;};
    std::vector<Entry> list;
    int issues=0;
    for(int i=0;i<w.endIndex();++i)if(w.tiles[i].owner==w.active&&w.tiles[i].pop){
        list.push_back({i,cityPriority(w,i)});
        if(list.back().priority)++issues;
    }
    std::stable_sort(list.begin(),list.end(),[](Entry a,Entry b){return a.priority>b.priority;});
    const int n=int(list.size());
    const bool war=w.civ[w.active].mobilized;
    const string summary=cities(n)+"    /    "+num(issues)+(issues==1?" needs":" need")+" attention";
    text(230,220,754,summary+(war?"    /    Training land troops. Regular queues paused.":"    /    Select a city to visit it or open its queue."),17,paper,1);
    text(230,242,754,war?"Jobs favor production while protecting food supplies. Turn off War mode to resume queues.":
        "War mode pauses regular queues to train land troops across your cities.",15,muted);
    button({1000,211,210,42},war?"War mode ON    F6":"War mode OFF    F6",[&]{
        toggleWarMode(w);cityPage=0;
    },war?1:2,war?"Turn off War mode and resume normal queues.":"Train land troops in every city. Cities shift jobs toward production when food allows.",17);
    text(245,269,236,"CITY    /    POPULATION",13,gold,1);
    text(494,269,180,"GARRISON",13,gold,1);
    text(656,269,220,war?"TRAINING    /    FOCUS":"PRODUCTION",13,gold,1);
    text(923,269,238,"STATUS",13,gold,1);
    for(int row=0;row<6&&cityPage*6+row<n;++row){
        const auto entry=list[cityPage*6+row];
        const int i=entry.tile,priority=entry.priority;
        const auto& t=w.tiles[i];
        float y=287+67.f*row;
        const int project=activeProject(w,t),work=activeWork(w,t),k=trainedKind(project);
        bool waiting=deploymentReady(w,i),blocked=deploymentShortfall(w,i)>0;
        int rate=output(w,i).work,remaining=workCost(w,project)-work;
        int eta=rate?max(1,(remaining+rate-1)/rate):0;
        Rect visit{230,y,845,60};
        box({230,y,980,60},visit.has(mouse)?slate:navy);
        if(t.wallHit)box({230,y,980,60},red,.10f);
        const Color accent=priority>=3?red:priority?gold:mint;
        box({230,y,4,60},accent);
        text(246,y+18,147,cityName(t),18,paper,1);
        const int tier=wallTier(t);
        text(395,y+18,80,tier?"Walls "+num(wallLayers(t))+"/"+num(tier):"No walls",14,t.wallHit?red:wallHolds(t)?mint:tier?gold:muted,1,2);
        text(246,y+42,240,"Pop "+num(t.pop)+"/"+num(capacity(t))+"    /    Loyalty "+num(t.loyalty),14,t.loyalty<25?red:muted);
        text(494,y+18,150,t.army?num(t.army)+" / "+num(armyLimit(w,w.active))+" troops":wallHolds(t)?"Walls only":"Exposed",16,t.army?paper:wallHolds(t)?gold:red,1);
        text(494,y+42,150,num(t.workers)+(t.workers==1?" worker":" workers")+(t.autoWorkers?"   /   Auto":""),14,muted);
        text(656,y+18,war?172.f:254.f,project?string(projects[project].name)+(war?"":"    "+num(queueSize(t))+"/5"):t.governor?"Governor":"No project",16,paper,1);
        if(war)text(830,y+18,67,warDefense(w,t)?"Defense":"Attack",15,gold,1,2);
        if(project)meter(656,y+39,232,work,workCost(w,project),accent);
        else text(656,y+42,220,num(rate)+" work per turn",14,muted);
        string state=t.damage?"Repair in "+num(t.damage):blocked?deploymentHint(w,i):waiting?"Deploys next":!project?(t.governor?"Automatic":"Idle"):!rate?"No work":num(eta)+(eta==1?" turn":" turns");
        text(923,y+18,155,state,15,accent,1);
        const string detail=t.wallHit?"Siege! Reinforce":priority==3?"Low loyalty":blocked?(waiting?"Awaiting space":war&&eta?"Ready in "+num(eta)+(eta==1?" turn":" turns"):"Before arrival"):t.damage?"Damaged":!t.army?"No defenders":war?"Mobilized":t.governor?"Governor on":"Manual";
        text(923,y+42,148,detail,14,t.wallHit?red:muted,t.wallHit?1:0);
        string hint="Visit "+cityName(t)+". ";
        if(t.wallHit)hint+="The walls held. Reinforce before ending your turn. ";
        else if(tier&&!wallHolds(t))hint+="Walls breached. An assault can take the city. ";
        if(war&&k>=0){
            const int nTroops=batch(w,w.active,k);
            hint+="Training "+num(nTroops)+" "+(nTroops==1?singleNames[k]:unitNames[k])+". ";
            hint+=warDefense(w,t)?"Low garrison or nearby threat. Defense takes priority for new batches. ":"Secure garrison. Attack takes priority for new batches. ";
        }
        if(blocked)hint+=deploymentHint(w,i)+". A finished batch deploys at turn end when there is room.";
        hits.push_back({visit,[=]{focus(i);panel=None;if(blocked&&k>=Worker)detachment=k;},hint});
        button({1083,y+10,112,40},war||project?"Queue":"Build",[=]{focus(i);show(k<0?Industry:Train);},priority==1?1:0,
               war?"View the regular queue. Production resumes when War mode ends.":"Edit this city's five project slots.",15);
    }
    if(n>6){
        button({230,716,167,47},"Previous",cityPage?Fn([&]{--cityPage;}):Fn{});
        button({415,716,167,47},"Next",n>(cityPage+1)*6?Fn([&]{++cityPage;}):Fn{});
    }else text(230,739,369,"Find a visible resource",16,muted);
    for(int k=1;k<=DuneOasis;++k)button({600.f+103*(k-1),716,95,47},resourceNames[k],[=]{
        for(int step=1;step<=N;++step){
            int i=(selection+step)%N;
            if(w.tiles[i].resource==k&&visible(w,w.active,i)){
                panel=None;focus(i);return;
            }
        }
        toast("No "+string(resourceNames[k])+" in sight.");
    },2,k==DuneGold?"Next visible gold deposit. +2 credits, plus 3 more with a mine.":
        k==DuneOasis?"Next visible oasis. +2 food, plus 2 more with a farm.":"Find the next visible source.",14);
}
