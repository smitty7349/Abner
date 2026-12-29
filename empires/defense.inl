// Pauses are between AI decisions, with the world still on the attacker's
// turn. Only show the human's map. Keep the opponent's planner budget intact.
static bool emptyField(const Tile& t){
    return !t.army&&!t.pop&&!t.workers&&!t.settlers;
}
void Client::yieldFields(){
    if(panel!=Incoming||!emptyField(w.tiles[threat.to]))return;
    yieldTo=w.active;
    defend(false);
}
void Client::incoming(){
    int side=w.tiles[threat.to].side();
    const auto& t=w.tiles[threat.to];
    drawAtlas(rt,fonts.Get(),w,cam,side,threat.to,-1,time);
    drawMinis(rt,fonts.Get(),w,cam,side,threat.to,-1,time,-1,&transit);
    auto p=center(cam,threat.to);
    if(visible(w,side,threat.from)){
        auto a=center(cam,threat.from);
        line(a.x,a.y,p.x,p.y,red,4);
    }
    box({0,0,1440,76},bg);box({0,73,1440,3},red);
    text(29,37,278,"INCOMING ATTACK",23,red,2);
    text(335,37,1054,defenseResult.empty()?"The attack is paused. Choose a defense before combat resolves.":defenseResult,18,paper);
    auto f=forecast(w,threat.from,threat.to,threat.kind,reserveOrder(threat.action),singleOrder(threat.action));
    bool army=t.army>0;
    int cost=army?10:18;
    auto& c=w.civ[side];
    bool can=army?c.money>=cost&&t.guard<10:t.pop&&c.money>=cost&&c.ore>=1;
    box({1098,76,342,824},bg);box({1098,76,3,824},red);
    text(1125,121,283,(t.pop&&towns(w,side)==1?"LAST CITY    /    ":"YOUR TILE    /    ")+num(w.hexNumber(threat.to)),15,gold,1);
    text(1125,165,283,t.pop?cityName(t):terrainNames[t.terrain],27,paper,2);
    text(1125,209,282,string(nations[side])+" vs "+nations[w.active],19,red,1);
    text(1125,238,285,w.links[side][w.active].war?"AT WAR":"WAR DECLARATION",15,red,2);
    if(wallHolds(t)){
        const int left=wallLayers(t)-1;
        text(1125,288,281,"WALLS HOLD",22,mint,1);
        text(1125,334,281,num(wallLayers(t))+" of "+num(wallTier(t))+" layers intact",18,paper,1);
        meter(1125,359,281,wallLayers(t),wallTier(t),mint);
        text(1125,383,281,left?num(left)+(left==1?" layer will remain.":" layers will remain."):
            "This strike breaks the last layer.",17,gold,1);
        text(1125,414,281,"Your city and troops are safe for this attack. No other army can assault this city before you finish your next turn.",17,paper,0,0,152);
        text(1125,556,281,"Send troops or use Rally on your turn. Open Cities with C to find sieges.",16,muted,0,0,95);
        button({1125,676,281,53},"Hold the walls    /    D",[&]{defend(false);},2);
        text(1125,766,281,"No credits, ore or orders required.",16,mint);
        return;
    }
    text(1125,275,281,"Enemy strength     "+num(f.attack)+(visible(w,side,threat.from)&&homePride(w.tiles[threat.from])?"   /   Home +1":""),17,paper);
    text(1125,312,281,"Your defense         "+num(f.defense)+(homePride(t)?"   /   Home +1":""),17,mint,1);
    auto holdChance=[&](Fight attack){
        if(!attack.defense)return 0;
        return 100-min(98,attack.odds+(baseOrder(threat.action)==Delegate?12:0));
    };
    int chance=holdChance(f);
    meter(1125,346,281,chance,100,mint);
    string odds="Hold "+num(chance)+"%";
    if(can){
        auto boosted=forecast(w,threat.from,threat.to,threat.kind,reserveOrder(threat.action),singleOrder(threat.action),true);
        odds+=(army?"    /    Brace ":"    /    Militia ")+num(holdChance(boosted))+"%";
    }
    text(1125,363,282,odds,17,mint,1);
    text(1125,404,281,army?num(t.army)+(t.army==1?" defender":" defenders"):
         t.pop&&can?"No guards. Raise militia or yield.":"No guards. This tile will fall.",17,army?paper:gold);
    if(army&&ground(t).defense)text(1125,428,281,terrainBenefit(t),15,gold,1);
    string impact=army?"Brace adds up to 5 defense here until your turn. Temporary defense caps at 10.":
        t.pop?"Only cities can raise two militia. Survivors stay in the city.":
        !emptyField(t)?"Yielding surrenders the civilians here. Your reserves are safe.":
        "You lose the tile and any income it provides. You keep your stored credits and ore.";
    text(1125,447,283,impact,16,muted,0,0,87);
    box({1125,543,281,61},navy);
    text(1137,559,257,"YOUR RESERVES",13,muted,1);
    text(1137,584,257,num(c.money)+" credits     /     "+num(c.ore)+" ore",16,paper,1);
    if(army||t.pop)button({1125,617,281,51},army?"Brace    10 cr    B":"Militia    18 cr + 1 ore    B",can?Fn([&]{defend(true);}):Fn{},1,can?"":t.guard>=10?"Already at full guard.":"Insufficient reserves.");
    if(emptyField(t))button({1125,617,281,51},"Yield empty tiles    /    Free    Y",[&]{yieldFields();},0,
        "Skip other empty fields against this nation for the rest of this turn.");
    button({1125,682,281,51},army?"Defend as is    /    Free    D":"Yield this tile    /    Free    D",[&]{defend(false);},2);
    text(1125,772,279,emptyField(t)?string("Y also yields other empty tiles attacked by ")+nations[w.active]+" this turn. Cities and guards still pause. J lists losses.":"No civic orders or movement required. The enemy turn resumes after combat.",15,muted,0,0,90);
}
void Client::defend(bool boost){
    if(panel!=Incoming)return;
    auto& t=w.tiles[threat.to];int side=t.side();auto& c=w.civ[side];
    if(boost&&wallHolds(t))return;
    if(boost){
        if(t.army){
            if(c.money<10||t.guard>=10)return;
            c.money-=10;t.guard=min(10,t.guard+5);
        }else{
            if(!t.pop||c.money<18||!c.ore)return;
            c.money-=18;--c.ore;t.army=2;
        }
    }
    int troopsBefore=t.army;
    auto reason=act(w,threat.action,threat.from,threat.to,threat.kind);
    if(!reason.empty()){toast(reason);return;}
    defenseResult=t.wallHit?cityName(t)+" held. Reinforce on your turn. "+num(wallLayers(t))+" wall layers left.":
        "Hex "+num(w.hexNumber(threat.to))+(t.side()==side?" held. "+num(troopsBefore-t.army)+" defenders lost.":" fell to "+string(nations[w.active])+".");
    panel=None;runOpponents(true);
}
void Client::toggleFortify(){
    if(!fortifyGroup(w,selection,detachment)){toast("Select troops to fortify.");return;}
    if(panel==ReviewMoves){
        if(remainingMoves())nextUnit(-1);
        show(ReviewMoves);return;
    }
    auto& t=w.tiles[selection];
    bool fixed=detachment<0?t.fortified!=0:(t.fortified&(1<<detachment))!=0;
    toast(fixed?"Fortified. "+num(positionDefense(w,t))+" defense here. K releases this group.":"Fortification lifted.");
}
void Client::doSpecial(){
    if(!w.inside(selection)){toast("Select a unit first.");return;}
    const auto& t=w.tiles[selection];
    if(t.ship==w.active){
        if(!canSail(t)){toast("Ship already committed.");return;}
        if(!shipAction(t.vessel)){toast(fleetHint(t));return;}
        beginAim(PatrolBoat);return;
    }
    if(detachment<0||detachment>=Worker){toast("Choose a military type on this tile with [ or ].");return;}
    if(passiveSkill(detachment)){toast(skillHelp[detachment]);return;}
    if(targetedSkill(detachment)){
        if(t.side()!=w.active||!deployable(t,detachment)){toast("Choose a group with moves left.");return;}
        if(detachment==Rocket&&t.reload){toast("The battery is reloading.");return;}
        beginAim(detachment);return;
    }
    order(Special,selection,selection);
}

void Client::veteranPanel(){
    const auto& t=w.tiles[selection];
    const int rank=t.veteran,left=choicesLeft(t);
    string heading="Rank "+num(rank)+" of "+num(maxVeteranRank)+"    /    Hex "+num(w.hexNumber(selection))+"    /    "+num(t.army)+(t.army==1?" troop":" troops");
    if(hasGeneral(w,t))heading+="    /    General +1 ATK/DEF";
    text(230,233,762,heading,22,paper,1);
    text(997,233,211,left?num(left)+(left==1?" trait to choose":" traits to choose"):rank>=3?"All traits trained":"No choices available",19,left?gold:muted,1,2);
    const float step=984.f/maxVeteranRank;
    for(int n=1;n<=maxVeteranRank;++n)
        box({230+step*(n-1),260,step-6,8},rank>=n?mint:ed);
    string bonuses="Rank bonus    "+sign(veteranPercent(rank))+"% attack and defense";
    if(veteranAttack(rank))bonuses+="    /    "+sign(veteranAttack(rank))+" attack";
    if(veteranDefense(rank))bonuses+="    /    "+sign(veteranDefense(rank))+" defense";
    text(230,295,678,bonuses,18,mint,1);
    text(910,295,298,rank==maxVeteranRank?"Maximum rank":
        "Next rank    "+sign(veteranPercent(rank+1)-veteranPercent(rank))+" percentage points",17,muted,1,2);
    const char* names[]={"Vanguard","Bulwark","Field medics"};
    const char* perks[]={"+20% attack","+20% defense","Recover 1 in 4 losses"};
    const char* notes[]={"Hit harder when starting a battle. Even a single soldier gains at least 1 attack.",
        "Resist enemy attacks. This stacks with fortification and terrain bonuses.",
        "After combat, a surviving force recovers a quarter of its losses, rounded up. A wipeout stays final."};
    for(int k=0;k<3;++k){
        int trait=1<<k;bool chosen=(t.traits&trait)!=0;
        float x=230.f+332*k;
        Rect card{x,332,314,287};
        box(card,chosen?0x143e3b:navy);border(card,chosen?mint:ed);
        text(x+21,374,269,names[k],24,paper,2);
        text(x+21,414,269,perks[k],19,mint,1);
        text(x+21,441,270,notes[k],16,paper,0,0,91);
        button({x+20,543,274,51},chosen?"Trained":left?"Choose trait":"Locked",!chosen&&left?Fn([=]{
            auto why=promote(w,selection,trait);
            if(!why.empty())toast(why);
        }):Fn{},chosen?2:1);
    }
    constexpr int milestones[]={5,7,10};
    const char* rewards[]={"+1 attack","+1 defense","+1 attack and defense"};
    for(int k=0;k<3;++k){
        const float x=230.f+332*k;
        const int remaining=milestones[k]-rank;
        const bool earned=remaining<=0;
        text(x,651,314,"Rank "+num(milestones[k])+"    /    "+rewards[k],17,earned?mint:paper,1);
        text(x,677,314,earned?"Earned":"Automatic in "+num(remaining)+(remaining==1?" win":" wins"),15,earned?mint:muted);
    }
    line(230,702,1208,702);
    text(230,727,978,rank==maxVeteranRank?"Further wins grant no more ranks or traits. You can still spend any unused choices.":
        "Win a contested battle on attack or defense to advance. Ranks 1 to 3 each unlock one free trait.",17,paper,1);
    text(230,749,978,"Splits keep training. Merges average ranks by troop count. The larger group keeps its traits up to the new rank. The resident group wins ties.",16,muted,0,0,48);
}
