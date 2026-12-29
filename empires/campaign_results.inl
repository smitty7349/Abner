// The race compares outcomes. A nation can lead in science without
// completing a path. Rival summaries never name a city or reveal a queue.
static string ratio(int value,int target){return num(value)+" / "+num(target);}
static string pathDetail(const World& w,int s,int path){
    const auto& nation=w.civ[s];
    switch(path){
    case Domination:
        return "Original capitals held  "+ratio(capitalsHeld(w,s),w.players)+(w.teams?"     Allied control counts":"")+
            (controlsHome(w,s)?"     Home capital secure":"     Recapture your capital");
    case Wealth:
        // Training and growth can change the next turn's income after
        // settlement. Show the result earned using the qualifying rate.
        if(nation.prosperityTurns>=sustainTurns)return num(prosperityCities(w))+"+ thriving cities and "+
            num(prosperityIncome(w))+"+ net credits per turn for "+num(sustainTurns)+" turns in a row";
        return "Thriving cities  "+ratio(thrivingCities(w,s),prosperityCities(w))+
            "     Net credits per turn  "+ratio(income(w,s).money,prosperityIncome(w))+
            "     Turns in a row  "+ratio(nation.prosperityTurns,sustainTurns);
    case Culture:
        if(nation.influenceTurns>=sustainTurns)return num(influenceTarget(w))+"+ influenced tiles and "+
            num(influenceRate(w))+"+ culture per turn for "+num(sustainTurns)+" turns in a row";
        return "Influenced tiles held  "+ratio(influencedTiles(w,s),influenceTarget(w))+
            "     Culture per turn  "+ratio(income(w,s).culture,influenceRate(w))+
            "     Turns in a row  "+ratio(nation.influenceTurns,sustainTurns);
    case Council:{
        int partners=concordPartners(w,s),need=concordNeeded(w,s);
        return "Partners  "+ratio(partners,need)+"     Peaceful turns  "+ratio(nation.concordTurns,concordTarget(w))+
            (atWar(w,s)?"     Paused by war":partners<need?"     More agreements needed":!leadsPact(w,s)?"     Propose a peace pact":"     Agreements active");
    }
    case Space:{
        if(nation.stage>=3){
            string progress="Colony voyage  "+ratio(nation.voyage,voyageDistance);
            if(nation.voyage>=voyageDistance)return progress+"     Colony established";
            if(!controlsHome(w,s))return progress+"     Paused until you recover your original capital";
            const int rate=nation.knows(Stars)?2:1;
            const int eta=(voyageDistance-nation.voyage+rate-1)/rate;
            return progress+(rate==2?"     Stellar physics active":"")+"     Arrival in "+num(eta)+(eta==1?" turn":" turns");
        }
        const int id=Station+nation.stage;
        int work=0;
        for(const auto& t:w.tiles)if(t.owner==s&&t.pop&&t.project==id){work=t.works;break;}
        return "Launch projects  "+ratio(nation.stage,3)+"     "+projects[id].name+"  "+ratio(work,workCost(w,id))+" work";
    }
    default:return {};
    }
}
static string pathAdvice(int path){
    switch(path){
    case Domination:return "Hold all original capitals at once, including yours. Gold crowns mark them on the map.";
    case Wealth:return "Meet both targets each turn. A thriving city needs 4+ residents, 60+ loyalty and no damage.";
    case Culture:return "Meet both targets each turn. Use Influence (I) or convert rival territory. Keep the land you gain.";
    case Council:return "Maintain peace, trade and open borders. Propose at least one active pact. War pauses progress.";
    case Space:return "Hold your original capital for "+num(voyageDistance)+" flight steps after launch. Stellar physics doubles speed.";
    default:return {};
    }
}
// Compare progress without disclosing an opponent's private production plans.
static string pathProgress(const World& w,int s,int path){
    const auto& nation=w.civ[s];
    switch(path){
    case Domination:return ratio(capitalsHeld(w,s),w.players)+" capitals";
    case Wealth:return ratio(nation.prosperityTurns,sustainTurns)+" turns in a row";
    case Culture:return ratio(nation.influenceTurns,sustainTurns)+" turns in a row";
    case Council:return ratio(nation.concordTurns,concordTarget(w))+" peaceful turns";
    case Space:return nation.stage<3?ratio(nation.stage,3)+" launch projects":ratio(nation.voyage,voyageDistance)+" flight steps";
    default:return {};
    }
}
// Keep D focused on war first, then pending offers and expiring pacts.
static int urgentRelation(const World& w){
    int s=w.active,soon=-1;
    for(int r=0;r<w.players;++r){
        if(w.ally(s,r)||!w.met(s,r))continue;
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
// Both live reports group unexplored rivals together. Blank rows in seat
// order would identify nations to anyone familiar with the turn sequence.
struct ReportSeats {
    std::array<int,Players> known{};
    int count=0,unmet=0;
    explicit ReportSeats(const World& w){
        for(int s=0;s<w.players;++s){
            if(w.met(w.active,s))known[count++]=s;
            else ++unmet;
        }
    }
    string label()const{return num(unmet)+(unmet==1?" unmet nation":" unmet nations");}
};
void Client::milestones(){
    const int s=w.active;
    auto alert=raceAlert(w,s);
    string info=alert.side<0?"Complete one path by round "+num(Limit)+" or the game ends in a draw. Hover for advice.":
        raceMessage(alert)+"    /    "+pathProgress(w,alert.side,alert.path)+"    /    Check world standings with V.";
    // Keep the advice above the rows so it never covers the targets.
    constexpr float firstRow=249,step=83;
    int hovered=-1;
    if(mouse.x>=230&&mouse.x<1210&&mouse.y>=firstRow&&mouse.y<firstRow+step*float(victoryPaths.size())){
        hovered=victoryPaths[int((mouse.y-firstRow)/step)];
        int coast=0,relics=0,rough=0;
        for(const auto& tile:w.tiles)if(tile.owner==s){
            coast+=tile.terrain==4;
            relics+=tile.resource==3;
            rough+=tile.terrain==1||tile.terrain==2;
        }
        const char* edge[]={"Tideborn earns +1 credit per city.","Verdant grows +1 food per city.",
                            "Dominion gains +1 work per city.","Meridian gains +2 science per city."};
        info=string(edge[s])+"    ";
        switch(hovered){
        case Domination:info+="Factories speed up training. Military academies strengthen recruits.";break;
        case Wealth:info+=num(coast)+" coastal tiles. Banks raise income. Food grows cities. Festivals raise loyalty.";break;
        case Culture:info+=num(relics)+" relic tiles. Work them for culture. Influence costs 10 culture per tile.";break;
        case Council:info+="Open Relations (D). Negotiate open borders with trade, then propose peace yourself.";break;
        case Space:info+=num(rough)+" forests and highlands. Build a station, lunar base and colony ship (40 ore).";break;
        }
    }
    text(230,229,980,info,17,hovered<0&&alert.side>=0?gold:muted,1);
    float y=firstRow;
    for(int path:victoryPaths){
        int progress=goal(w,s,path);
        if(path==hovered)box({224,y,992,step-1},navy);
        text(230,y+27,154,wins[path],21,paper,2);
        meter(230,y+54,97,progress,100,mint);
        text(331,y+56,51,num(progress)+"%",16,mint,3,2);
        text(404,y+27,806,pathDetail(w,s,path),17,paper,1);
        text(404,y+55,806,pathAdvice(path),16,muted);
        y+=step;
        line(230,y,1210,y,ed,1,.55f);
    }
    const ReportSeats seats(w);
    const float width=980.f/(seats.count+(seats.unmet?1:0));
    for(int slot=0;slot<seats.count;++slot){
        const int i=seats.known[slot];
        const float x=230+slot*width;
        int best=leadingGoal(w,i);
        if(i==alert.side)best=alert.path;
        if(slot)line(x,686,x,770,ed);
        text(x,697,width,string(nations[i])+(i==s?"   /   You":w.ally(i,s)?"   /   Ally":""),17,colors[i],1,1);
        text(x,728,width,best>=0?string(wins[best])+"    "+num(goal(w,i,best))+"%":"Defeated",16,i==alert.side?gold:paper,1,1);
        if(best>=0)text(x,756,width,pathProgress(w,i,best),15,muted,0,1);
    }
    if(seats.unmet){
        const float x=230+seats.count*width;
        line(x,686,x,770,ed);
        motif(x+width/2,699,15,muted);
        text(x,728,width,seats.label(),17,paper,1,1);
        text(x,756,width,"Scout to reveal their progress",15,muted,0,1);
    }
}

static string lossSummary(const World& w,int side){
    auto& c=w.civ[side];
    if(!c.lostRound)return "No cities remaining";
    return string(nations[c.lostTo])+" took "+cityName(w.tiles[c.lostCity])+" in round "+num(c.lostRound);
}
void Client::replaySetup(){
    climate=w.climate;players=w.players;humans=w.humans;
    teams=w.teams;skill=w.difficulty;opposing=w.teams&&humans==2&&(w.first&1);
    mapSize=w.sizeIndex();
    panel=None;page=Setup;titleScene();
}
void Client::gameOver(){
    int s=w.winner;
    drawAtlas(rt,fonts.Get(),w,{66,89,39},-1,-1,-1,time);
    box({0,0,1440,900},bg,.75f);box({224,75,992,750},bg);border({224,75,992,750},gold);
    // A draw carries a sentinel outside the playable seats. A completed
    // campaign imported from an earlier ruleset keeps its original winner.
    const bool draw=w.ending==Draw;
    const bool archive=!draw&&(w.ending==Science||w.ending==Legacy||goal(w,s,w.ending)<100);
    const bool win=!draw&&(w.human(s)||(w.teams&&w.human(s^1)));
    const bool solo=w.humans==1;
    const int viewer=w.first;
    motif(720,144,38,draw?gold:colors[s]);
    text(266,215,908,draw?"D R A W":solo?(win?"V I C T O R Y":"D E F E A T"):"C A M P A I G N    C O M P L E T E",18,gold,1,1);
    string headline=draw?"Round limit reached":string(nations[s])+(w.teams?string(" and ")+nations[s^1]:"")+(w.teams?" prevail":" prevails");
    text(266,266,908,headline,38,paper,2,1);
    string result=draw?"Draw":string(wins[w.ending])+" victory";
    text(266,320,908,result+"    /    Round "+num(w.round)+"    /    Seed "+num(w.seed),20,mint,1,1);
    string outcome=draw?"No nation completed a victory path.":archive?"This result was earned under earlier campaign rules.":
        string(nations[s])+"    /    "+pathDetail(w,s,w.ending);
    text(266,355,908,outcome,17,paper,1,1);
    string detail=draw?"Each nation's closest path is shown below.":archive?"The original result is preserved. Play again to use the current rules.":
        w.teams?"Allies share the victory.":"The first nation to complete a path wins.";
    if(solo&&w.civ[viewer].lostRound)detail="Your last city fell. "+lossSummary(w,viewer)+".";
    else if(solo&&!win&&!archive&&towns(w,viewer)){
        int best=leadingGoal(w,viewer);
        detail="Your strongest path was "+string(wins[best])+" at "+num(goal(w,viewer,best))+"%.    "+pathProgress(w,viewer,best);
    }
    box({268,389,904,51},navy);text(280,414,880,detail,17,gold,1,1);
    for(int i=0;i<w.players;++i){
        float y=482.f+i*55;
        bool victor=!draw&&w.ally(s,i);
        if(victor)box({268,y-25,904,50},0x143b3c);
        text(285,y,200,string(nations[i])+(solo&&i==viewer?"    /    You":""),18,colors[i],1);
        if(!towns(w,i))text(495,y,634,solo&&i==viewer&&w.civ[i].lostRound?"Eliminated    /    Round "+num(w.civ[i].lostRound):lossSummary(w,i),16,muted);
        else{
            text(495,y,148,cities(towns(w,i)),17,paper);
            if(archive){
                if(victor)text(656,y,496,"Winner    /    "+string(wins[w.ending]),17,mint,1);
                continue;
            }
            int best=s==i?w.ending:leadingGoal(w,i);
            text(656,y,252,string(wins[best])+"    "+num(goal(w,i,best))+"%",17,victor?mint:muted,1);
            text(917,y,235,pathProgress(w,i,best),17,paper,1,2);
        }
    }
    button({333,731,373,54},"New world    R",[&]{replaySetup();},1,"Keep these settings and start on a fresh, unexplored map.");
    button({723,731,373,54},"Return to title    Enter",[&]{page=Home;panel=None;titleScene();});
}
