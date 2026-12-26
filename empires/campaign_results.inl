// The six paths use the same thresholds as victory(). Public progress
// never identifies a rival's shipyard, garrison or private production queue.
static string pathDetail(const World& w,int s,int path){
    auto& nation=w.civ[s];
    int rivals=0,pacts=0;
    for(int j=0;j<w.players;++j)if(!w.ally(s,j)&&towns(w,j)){
        ++rivals;
        if(w.links[s][j].peace&&w.links[s][j].trade)++pacts;
    }
    switch(path){
    case Domination:return rivals?num(rivals)+(rivals==1?" rival nation remains":" rival nations remain"):"No rival cities remain.";
    case Wealth:return cities(towns(w,s))+" of 3 required    /    "+num(nation.money)+" of "+num(w.scaled(2100))+" credits";
    case Science:{
        int labs=0;
        for(auto& t:w.tiles)labs+=t.owner==s&&t.has(School)&&!t.damage;
        return num(labs)+" of 4 active academies    /    Stellar physics "+(nation.knows(Stars)?"discovered":"needed");
    }
    case Culture:return num(nation.culture)+" of "+num(w.scaled(1300))+" culture";
    case Council:return num(nation.favor)+" of "+num(w.scaled(100))+" favor    /    Trade and peace with "+num(pacts)+" of "+num(min(2,rivals))+(rivals==1?" rival":" rivals");
    case Space:{
        if(nation.stage==3)return "Orbital station, lunar base and colony ship complete.";
        int id=Station+nation.stage;
        for(auto& t:w.tiles)if(t.owner==s&&t.pop&&t.project==id)
            return string(projects[id].name)+" at "+cityName(t)+"    /    "+num(t.works)+" of "+num(workCost(w,id))+" work";
        return num(nation.stage)+" of 3 stages complete    /    Next up    "+projects[id].name;
    }
    default:return "Highest "+string(w.teams?"combined team ":"")+"legacy score after round "+num(Limit)+".";
    }
}
// Keep D focused on war first, then pending offers and expiring pacts.
static int urgentRelation(const World& w){
    int s=w.active,soon=-1;
    for(int r=0;r<w.players;++r){
        if(w.ally(s,r))continue;
        auto& p=w.links[s][r];
        if(p.war)return r;
        if(w.links[r][s].offer)soon=r;
        else if(p.peace&&p.peace<=2&&(soon<0||(!w.links[soon][s].offer&&w.links[s][soon].peace>p.peace)))soon=r;
    }
    return soon;
}
static string raceMessage(const RaceAlert& alert){
    if(alert.side<0)return {};
    return string(nations[alert.side])+"    /    "+wins[alert.path]+" "+num(alert.percent)+"%";
}
void Client::milestones(){
    int s=w.active;
    auto alert=raceAlert(w,s);
    string info=alert.side<0?"Complete any path to win. Legacy decides an unfinished campaign after round 120.":
        raceMessage(alert)+(alert.path==Space?"    /    A lunar base lets them rush the colony ship.":"    /    Your nearest rival is within reach of victory.");
    text(230,231,980,info,17,alert.side<0?muted:gold,1);
    for(int i=0;i<Legacy;++i){
        float y=284+69.f*i;
        int progress=goal(w,s,i);
        text(230,y,160,wins[i],21,paper,2);
        text(404,y,560,pathDetail(w,s,i),16,muted);
        meter(974,y-3,171,progress,100,mint);
        text(1149,y,61,num(progress)+"%",16,mint,3,2);
        line(230,y+34,1210,y+34,navy);
    }
    line(230,668,1210,668);
    for(int i=0;i<w.players;++i){
        float x=230+i*247.f;
        int best=leadingGoal(w,i);
        if(i==alert.side)best=alert.path;
        text(x,699,238,string(nations[i])+(i==s?"   /   You":w.ally(i,s)?"   /   Ally":""),17,colors[i],1);
        text(x,731,238,best>=0?string(wins[best])+"    "+num(goal(w,i,best))+"%":"Defeated",16,i==alert.side?gold:paper,1);
        if(best>=0)text(x,758,238,num(score(w,i))+" legacy",15,muted);
    }
}

static string lossSummary(const World& w,int side){
    auto& c=w.civ[side];
    if(!c.lostRound)return "No cities remaining";
    return string(nations[c.lostTo])+" took "+cityName(w.tiles[c.lostCity])+" in round "+num(c.lostRound);
}
void Client::replaySetup(){
    seed=w.seed;climate=w.climate;players=w.players;humans=w.humans;
    teams=w.teams;skill=w.difficulty;founder=w.first;
    mapSize=w.cols==widths[0]?0:w.cols==widths[1]?1:2;
    panel=None;page=Setup;preview();
}
void Client::gameOver(){
    int s=w.winner;
    drawAtlas(rt,fonts.Get(),w,{66,89,39},-1,-1,-1,time);
    box({0,0,1440,900},bg,.75f);box({224,75,992,750},bg);border({224,75,992,750},gold);
    motif(720,144,38,colors[s]);
    bool win=w.human(s)||(w.teams&&w.human(s^1));
    bool solo=w.humans==1;
    int viewer=w.first;
    text(266,215,908,solo?(win?"V I C T O R Y":"D E F E A T"):"C A M P A I G N    C O M P L E T E",18,gold,1,1);
    text(266,266,908,string(nations[s])+(w.teams?string(" and ")+nations[s^1]:"")+(w.teams?" prevail":" prevails"),38,paper,2,1);
    text(266,320,908,string(wins[w.ending])+" victory    /    Round "+num(w.round)+"    /    Seed "+num(w.seed),20,mint,1,1);
    text(266,355,908,string(nations[s])+"    /    "+pathDetail(w,s,w.ending),17,paper,1,1);
    string detail=w.ending==Legacy?"Legacy includes territory, population, armies, technology, space, wealth, culture and favor.":
        "This victory came first. Legacy only breaks a stalemate after round 120.";
    if(solo&&w.civ[viewer].lostRound)detail="Your last city fell. "+lossSummary(w,viewer)+".";
    else if(solo&&!win&&towns(w,viewer)){
        int best=leadingGoal(w,viewer);
        detail="Your strongest path was "+string(wins[best])+" at "+num(goal(w,viewer,best))+"%. Legacy only decides a stalemate.";
    }
    box({268,389,904,51},navy);text(280,414,880,detail,17,gold,1,1);
    for(int i=0;i<w.players;++i){
        float y=482.f+i*55;
        if(w.ally(s,i))box({268,y-25,904,50},0x143b3c);
        text(285,y,200,string(nations[i])+(solo&&i==viewer?"    /    You":""),18,colors[i],1);
        if(!towns(w,i))text(495,y,634,solo&&i==viewer&&w.civ[i].lostRound?"Eliminated    /    Round "+num(w.civ[i].lostRound):lossSummary(w,i),16,muted);
        else{
            int best=s==i?w.ending:leadingGoal(w,i);
            text(495,y,148,cities(towns(w,i)),17,paper);
            text(656,y,252,best==Legacy?"Round limit":string(wins[best])+"    "+num(goal(w,i,best))+"%",17,w.ally(s,i)?mint:muted,1);
            text(917,y,235,num(score(w,i))+" legacy",17,paper,1,2);
        }
    }
    button({333,731,373,54},"Play this map again    R",[&]{replaySetup();},1,"Review the original seed and settings. Starting another campaign requires confirmation.");
    button({723,731,373,54},"Return to title    Enter",[&]{page=Home;panel=None;preview();});
}
