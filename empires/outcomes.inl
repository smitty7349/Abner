// Campaign outcomes. Public progress is read-only. Only the end of the
// nation's own turn can advance a streak, an agreement or a voyage.
int thrivingCities(const World& w,int s){
    int n=0;
    for(const auto& t:w.tiles)n+=t.owner==s&&t.pop>=4&&t.loyalty>=60&&!t.damage;
    return n;
}
int influencedTiles(const World& w,int s){
    int n=0;
    for(const auto& t:w.tiles)n+=t.owner==s&&t.cultural;
    return n;
}
int concordPartners(const World& w,int s){
    int n=0;
    for(int j=0;j<w.players;++j){
        const auto& p=w.links[s][j];
        if(!w.ally(j,s)&&p.peace&&p.trade&&p.open&&!p.war&&towns(w,j))++n;
    }
    return n;
}
bool leadsPact(const World& w,int s){
    for(int j=0;j<w.players;++j){
        const auto& p=w.links[s][j];
        if(p.brokered&&p.peace&&p.trade&&p.open&&!p.war&&!w.ally(j,s)&&towns(w,j))return true;
    }
    return false;
}
int concordNeeded(const World& w,int s){
    int rivals=0;
    for(int j=0;j<w.players;++j)if(!w.ally(j,s)&&towns(w,j))++rivals;
    return clamp(rivals,1,2);
}
bool atWar(const World& w,int s){
    for(int j=0;j<w.players;++j)
        if(!w.ally(j,s)&&w.links[s][j].war&&towns(w,j))return true;
    return false;
}
bool controlsHome(const World& w,int s){
    const auto& t=w.tiles[w.home(s)];
    return t.pop&&w.ally(s,t.owner);
}
static int missionProgress(const World& w,int s){
    const int stage=w.civ[s].stage;
    if(stage==3)return 75+25*w.civ[s].voyage/voyageDistance;
    const int project=Station+stage,cost=workCost(w,project);
    for(const auto& t:w.tiles)if(t.owner==s&&t.pop&&t.project==project)
        return 25*stage+min(24,25*t.works/cost);
    return 25*stage;
}
static int sustainedProgress(int places,int need,int rate,int target,int turns){
    if(turns>=sustainTurns)return 100;
    const int ready=clamp(min(80*places/need,80*rate/target),0,80);
    return ready==80?80+20*turns/sustainTurns:ready;
}
static int economicProgress(const World& w,int s,int path,const Yield& net){
    const auto& c=w.civ[s];
    if(path==Wealth)return sustainedProgress(thrivingCities(w,s),prosperityCities(w),
        net.money,prosperityIncome(w),c.prosperityTurns);
    return sustainedProgress(influencedTiles(w,s),influenceTarget(w),
        net.culture,influenceRate(w),c.influenceTurns);
}
int goal(const World& w,int s,int end){
    if(s<0||s>=w.players)return 0;
    switch(end){
    case Domination:return capitalsHeld(w,s)*100/w.players;
    case Council:return w.civ[s].concordTurns*100/concordTarget(w);
    case Wealth:case Culture:return economicProgress(w,s,end,income(w,s));
    case Space:return missionProgress(w,s);
    default:return 0; // Historical endings and draws are never live objectives.
    }
}
static RaceAlert strongest(const World& w,int side){
    if(side<0||side>=w.players||!towns(w,side))return {};
    RaceAlert result{side,-1,-1};
    const auto net=income(w,side);
    for(int path:victoryPaths){
        const int percent=(path==Wealth||path==Culture)?economicProgress(w,side,path,net):goal(w,side,path);
        if(percent>result.percent)result={side,path,percent};
    }
    return result;
}
int leadingGoal(const World& w,int side){return strongest(w,side).path;}
RaceAlert raceAlert(const World& w,int viewer){
    RaceAlert best;
    for(int side=0;side<w.players;++side){
        if(w.ally(viewer,side)||!w.met(viewer,side))continue;
        auto rival=strongest(w,side);
        if(rival.path<0)continue;
        if(rival.percent<80){
            if(w.civ[side].stage<2)continue;
            rival={side,Space,missionProgress(w,side)};
        }
        if(rival.percent>best.percent)best=rival;
    }
    return best;
}
static void victory(World& w,int s){
    if(w.winner>=0||!towns(w,s))return;
    const auto& c=w.civ[s];
    if(capitalsHeld(w,s)==w.players)w.ending=Domination;
    else if(c.prosperityTurns>=sustainTurns)w.ending=Wealth;
    else if(c.influenceTurns>=sustainTurns)w.ending=Culture;
    else if(c.concordTurns>=concordTarget(w))w.ending=Council;
    else if(c.stage==3&&c.voyage==voyageDistance)w.ending=Space;
    else return;
    w.winner=s;
}
static void settleOutcomes(World& w,int s,const Yield& net,bool inFlight){
    auto& c=w.civ[s];
    auto sustain=[&](int path,int& turns){
        if(economicProgress(w,s,path,net)>=80){
            ++turns;
            if(turns<sustainTurns)notify(w,s,string(wins[path])+" held for "+to_string(turns)+" of "+to_string(sustainTurns)+" turns.");
        }else if(turns){
            turns=0;
            notify(w,s,string(wins[path])+" interrupted. Press V to check the requirements.");
        }
    };
    sustain(Wealth,c.prosperityTurns);
    sustain(Culture,c.influenceTurns);
    if(leadsPact(w,s)&&!atWar(w,s)&&concordPartners(w,s)>=concordNeeded(w,s)){
        ++c.concordTurns;
        if(c.concordTurns==1||c.concordTurns==concordTarget(w)-3)
            notify(w,s,"Concord agreements active. "+to_string(concordTarget(w)-c.concordTurns)+" more turns needed.");
    }
    if(inFlight){
        if(controlsHome(w,s)){
            c.voyage=min(voyageDistance,c.voyage+(c.knows(Stars)?2:1));
            if(c.voyage==voyageDistance)news(w,s,string(nations[s])+" established an off-world colony.");
            else notify(w,s,"Colony ship in flight. "+to_string(c.voyage)+" of "+to_string(voyageDistance)+" steps complete.");
        }else notify(w,s,"Colony ship waiting. Retake your original capital to restore guidance.");
    }
}
