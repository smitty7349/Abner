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
    text(1125,121,283,(t.pop&&towns(w,side)==1?"LAST CITY    /    ":"YOUR TILE    /    ")+num(threat.to+1),15,gold,1);
    text(1125,165,283,t.pop?cityName(t):terrainNames[t.terrain],27,paper,2);
    text(1125,209,282,string(nations[side])+" vs "+nations[w.active],19,red,1);
    text(1125,238,285,w.links[side][w.active].war?"AT WAR":"WAR DECLARATION",15,red,2);
    text(1125,275,281,"Enemy strength     "+num(f.attack),18,paper);
    text(1125,312,281,"Your defense         "+num(f.defense),18,mint,1);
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
    text(1125,772,279,emptyField(t)?string("Y also yields other empty tiles attacked by ")+nations[w.active]+" this turn. Cities and units still pause. J lists losses.":"No civic orders or movement required. The enemy turn resumes after combat.",15,muted,0,0,90);
}
void Client::defend(bool boost){
    if(panel!=Incoming)return;
    auto& t=w.tiles[threat.to];int side=t.side();auto& c=w.civ[side];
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
    defenseResult="Hex "+num(threat.to+1)+(t.side()==side?" held. "+num(troopsBefore-t.army)+" defenders lost.":" fell to "+string(nations[w.active])+".");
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
    if(detachment==Gun||detachment==Ranger){
        if(!w.inside(selection)||w.tiles[selection].side()!=w.active||!deployable(w.tiles[selection],detachment)){
            toast("Choose a ready archer or artillery unit.");return;
        }
        beginAim(detachment);return;
    }
    if(detachment<0||detachment>=Worker){toast("Choose a military type with 1 to 5 first.");return;}
    order(Special,selection,selection);
}

void Client::veteranPanel(){
    const auto& t=w.tiles[selection];
    int left=choicesLeft(t);
    text(230,245,646,"Hex "+num(selection+1)+"    /    "+num(t.army)+" troops    /    Rank "+num(t.veteran)+" of 3",23,paper,1);
    text(862,245,347,left?num(left)+(left==1?" choice available":" choices available"):t.veteran==3?"Fully trained":"No choices available",19,left?gold:muted,1,2);
    text(230,286,980,hasGeneral(w,t)?"General in command. All 12 together gain 1 extra attack and defense.":"Win on attack or defense to gain a rank. Occupying an unguarded tile does not count.",18,muted);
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
    text(230,674,975,"Training is permanent and costs no orders or movement. Split groups keep their training.",18,paper,1);
    text(230,706,969,"Merging averages ranks by troop count. The larger group keeps its choices up to the new rank. In a tie, the troops already there keep theirs.",17,muted,0,0,68);
}
