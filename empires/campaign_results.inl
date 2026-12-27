// The six paths use the same thresholds as victory(). Public progress
// never identifies a rival's shipyard, garrison or private production queue.
static string pathDetail(const World& w,int s,int path,string* lowest=nullptr){
    const auto& nation=w.civ[s];
    auto ratio=[](int value,int target){return num(value)+" / "+num(target);};
    switch(path){
    case Domination:{
        const auto& home=w.tiles[w.home(s)];
        return "Original capitals held  "+ratio(capitalsHeld(w,s),w.players)+(w.teams?"     Allied control counts":"")+
            (home.pop&&w.ally(s,home.owner)?"     Home capital secure":"     Recapture your capital");
    }
    case Wealth:{
        const int count=towns(w,s),banks=activeBuildings(w,s,Bank);
        const int needCities=prosperityCities(w),needBanks=prosperityBanks(w),needCredits=prosperityCredits(w);
        // Use the same integer percentages as goal(), including tied minimums.
        if(lowest){
            const int progress=goal(w,s,path);
            auto mark=[&](const char* name,int have,int need){
                if(have<need&&have*100/need==progress){
                    if(!lowest->empty())*lowest+=" + ";
                    *lowest+=name;
                }
            };
            mark("cities",count,needCities);
            mark("banks",banks,needBanks);
            mark("credits",nation.money,needCredits);
        }
        return "Cities  "+ratio(count,needCities)+"     Working Banks  "+ratio(banks,needBanks)+
            "     Credits  "+ratio(nation.money,needCredits);
    }
    case Science:{
        string stars=nation.knows(Stars)?"discovered":nation.research==Stars?
            ratio(min(nation.studied,scienceCost(w,Stars)),scienceCost(w,Stars))+" science":"needed";
        return "Working Academies  "+ratio(activeBuildings(w,s,School),4)+"     Stellar physics  "+stars;
    }
    case Culture:return "Culture saved  "+ratio(nation.culture,cultureTarget(w))+"     "+sign(income(w,s).culture)+" per turn";
    case Council:{
        int rivals=0,pacts=0;
        for(int j=0;j<w.players;++j)if(!w.ally(s,j)&&towns(w,j)){
            ++rivals;
            if(w.links[s][j].peace&&w.links[s][j].trade)++pacts;
        }
        return "Favor  "+ratio(nation.favor,favorTarget(w))+"     Rivals with both trade and peace  "+ratio(pacts,clamp(rivals,1,2))+
            "     "+sign(pacts)+" favor per turn";
    }
    case Space:{
        if(nation.stage>=3)return "3 / 3 stages complete     Orbital station, lunar base and colony ship";
        const int id=Station+nation.stage;
        int work=0;
        for(const auto& t:w.tiles)if(t.owner==s&&t.pop&&t.project==id){work=t.works;break;}
        return ratio(nation.stage,3)+" stages complete     "+projects[id].name+"  "+ratio(work,workCost(w,id))+" work";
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
    const int s=w.active;
    auto alert=raceAlert(w,s);
    string info=alert.side<0?"Complete any path. Hover for local advice. Highest legacy wins after round "+num(Limit)+".":
        raceMessage(alert)+(alert.path==Space?"    /    A lunar base lets them rush the colony ship.":"    /    Your nearest rival is within reach of victory.");
    // Use the existing caption for local advice so it never covers the targets.
    if(mouse.x>=230&&mouse.x<1210&&mouse.y>=250&&mouse.y<664){
        const int path=int((mouse.y-250)/69);
        int coast=0,relics=0,deposits=0,rough=0;
        for(const auto& tile:w.tiles)if(tile.owner==s){
            coast+=tile.terrain==4;
            relics+=tile.resource==3;
            deposits+=tile.resource==4;
            rough+=tile.terrain==1||tile.terrain==2;
        }
        const char* edge[]={"Tideborn earns +1 credit per city.","Verdant grows +1 food per city.",
                            "Dominion gains +1 work per city.","Meridian gains +2 science per city."};
        info=string(edge[s])+"    ";
        switch(path){
        case Domination:info+="Look for gold crowns on charted land. Use highlands to spot enemy guards.";break;
        case Wealth:info+=num(coast)+" coastal tiles. Roads add 2 credits per field. Banks add 8 per city.";break;
        case Science:info+=num(deposits)+" rare earth deposits. These supply science and improve local Academies.";break;
        case Culture:info+=num(relics)+" relic tiles. Each adds 1 culture per turn while productive.";break;
        case Council:info+="Trade also reveals capitals. Renew peace and trade before either runs out.";break;
        case Space:info+=num(rough)+" forest and highland tiles. Develop a productive district and mine iron for ore.";break;
        }
    }
    text(230,231,980,info,17,alert.side<0?muted:gold,1);
    const char* advice[Legacy]={
        "Hold all original capitals at once, including yours, even if rivals still have other cities.",
        "Found or capture cities, use Banking to add Banks to Markets in undamaged cities and save credits.",
        "Build an Academy in each of four cities and research Stellar physics after Rocketry and Fusion.",
        "Build Sanctuaries, assign Artists and adopt a Republic to grow your culture balance.",
        "Keep both agreements with each partner for 1 favor per turn and send aid to rivals for 2 more.",
        "Use Rocketry for the station, then Fusion for the lunar base and colony ship, which costs 40 ore."
    };
    for(int i=0;i<Legacy;++i){
        const float y=284+69.f*i;
        const int progress=goal(w,s,i);
        string lowest;
        auto detail=pathDetail(w,s,i,&lowest);
        text(230,y-12,154,wins[i],21,paper,2);
        meter(230,y+11,97,progress,100,mint);
        text(331,y+13,51,num(progress)+"%",16,mint,3,2);
        text(404,y-12,lowest.empty()?806.f:545.f,detail,17,paper,1);
        if(!lowest.empty())text(954,y-12,256,"Limited by "+lowest,15,gold,1,2);
        text(404,y+13,806,advice[i],16,muted);
        line(230,y+34,1210,y+34,ed,1,.55f);
    }
    const float width=980.f/w.players;
    for(int i=0;i<w.players;++i){
        const float x=230+i*width;
        int best=leadingGoal(w,i);
        if(i==alert.side)best=alert.path;
        if(i)line(x,686,x,770,ed);
        text(x,697,width,string(nations[i])+(i==s?"   /   You":w.ally(i,s)?"   /   Ally":""),17,colors[i],1,1);
        text(x,728,width,best>=0?string(wins[best])+"    "+num(goal(w,i,best))+"%":"Defeated",16,i==alert.side?gold:paper,1,1);
        if(best>=0)text(x,756,width,num(score(w,i)+(w.teams?score(w,i^1):0))+(w.teams?" team legacy":" legacy"),15,muted,0,1);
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
