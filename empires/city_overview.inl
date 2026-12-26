// Production status on the map, in turn review, and in the city list.
static int cityPriority(const World& w,int i){
    const auto& t=w.tiles[i];
    if(t.owner!=w.active||!t.pop)return 0;
    if(t.damage)return 5;
    if(deploymentShortfall(w,i))return deploymentReady(w,i)?4:2;
    if(t.loyalty<25)return 3;
    return !t.project&&!t.governor?1:0;
}
static int cityAttention(const World& w){
    int total=0;
    for(int i=0;i<N;++i)if(cityPriority(w,i))++total;
    return total;
}
static string deploymentHint(const World& w,int i){
    int n=deploymentShortfall(w,i);
    int k=trainedKind(w.tiles[i].project);
    string unit=k==Worker?"worker":k==Settler?"settler":"troop";
    return "Move "+num(n)+" "+unit+(n==1?"":"s")+" out";
}
void Client::cityOverview(){
    std::vector<int> list;
    for(int i=0;i<N;++i)if(w.tiles[i].owner==w.active&&w.tiles[i].pop)list.push_back(i);
    std::stable_sort(list.begin(),list.end(),[&](int a,int b){return cityPriority(w,a)>cityPriority(w,b);});
    int n=int(list.size()),issues=cityAttention(w);
    text(230,232,970,cities(n)+"     /     "+num(issues)+(issues==1?" needs":" need")+" attention     /     Select a city to visit it or open its queue.",17,muted);
    text(245,269,236,"CITY    /    POPULATION",13,gold,1);
    text(494,269,180,"GARRISON",13,gold,1);
    text(656,269,220,"PRODUCTION",13,gold,1);
    text(923,269,238,"STATUS",13,gold,1);
    for(int row=0;row<6&&cityPage*6+row<n;++row){
        int i=list[cityPage*6+row],priority=cityPriority(w,i);
        const auto& t=w.tiles[i];
        float y=287+67.f*row;
        const int k=trainedKind(t.project);
        bool waiting=deploymentReady(w,i),blocked=deploymentShortfall(w,i)>0;
        int rate=output(w,i).work,remaining=workCost(w,t.project)-t.works;
        int eta=rate?max(1,(remaining+rate-1)/rate):0;
        Rect visit{230,y,825,60};
        box({230,y,980,60},visit.has(mouse)?slate:navy);
        const Color accent=priority>=3?red:priority?gold:mint;
        box({230,y,4,60},accent);
        text(246,y+18,234,cityName(t),18,paper,1);
        text(246,y+42,240,"Pop "+num(t.pop)+"/"+num(capacity(t))+"    /    Loyalty "+num(t.loyalty),14,t.loyalty<25?red:muted);
        text(494,y+18,150,t.army?num(t.army)+" / "+num(armyLimit(w,w.active))+" troops":"Exposed",16,t.army?paper:red,1);
        text(494,y+42,150,num(t.workers)+(t.workers==1?" worker":" workers")+(t.autoWorkers?"   /   Auto":""),14,muted);
        text(656,y+18,254,t.project?string(projects[t.project].name)+"    "+num(queueSize(t))+"/5":t.governor?"Governor":"No project",16,paper,1);
        if(t.project)meter(656,y+39,232,t.works,workCost(w,t.project),accent);
        else text(656,y+42,220,num(rate)+" work per turn",14,muted);
        string state=t.damage?"Repair in "+num(t.damage):blocked?deploymentHint(w,i):waiting?"Deploys next":!t.project?(t.governor?"Automatic":"Idle"):!rate?"No work":num(eta)+(eta==1?" turn":" turns");
        text(923,y+18,155,state,15,accent,1);
        text(923,y+42,148,priority==3?"Low loyalty":blocked?(waiting?"Queue paused":"Before arrival"):t.damage?"Damaged":!t.army?"No defenders":t.governor?"Governor on":"Manual",14,muted);
        hits.push_back({visit,[=]{focus(i);panel=None;if(blocked&&k>=Worker)detachment=k;},
            blocked?deploymentHint(w,i)+". A finished batch deploys at turn end when there is room.":"Visit "+cityName(t)+"."});
        button({1083,y+10,112,40},t.project?"Queue":"Build",[=]{focus(i);show(k<0?Industry:Train);},priority==1?1:0,
               "Edit this city's five project slots.",15);
    }
    if(n>6){
        button({230,716,167,47},"Previous",cityPage?Fn([&]{--cityPage;}):Fn{});
        button({415,716,167,47},"Next",n>(cityPage+1)*6?Fn([&]{++cityPage;}):Fn{});
    }else text(230,739,369,"Find a visible resource",16,muted);
    for(int k=1;k<=4;++k)button({616.f+150*(k-1),716,142,47},resourceNames[k],[=]{
        for(int step=1;step<=N;++step){
            int i=(selection+step)%N;
            if(w.tiles[i].resource==k&&visible(w,w.active,i)){
                panel=None;focus(i);return;
            }
        }
        toast("No "+string(resourceNames[k])+" in sight.");
    },2,"Find the next visible source.");
}
