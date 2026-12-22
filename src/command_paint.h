void defenseWorks(){
    auto* site=a.first();
    if(!site)return;
    float x=a.v.w/2-360,y=a.v.h/2-201;
    auto& stock=a.game.stocks[0];
    box({0,0,a.v.w,a.v.h},deep,.7f);
    box({x,y,720,402},panel,.99f,4);box({x,y,720,4},gold);
    text(x+28,y+38,"Defense works",28,white,3);
    btn({x+557,y+19,137,38},Works,"Return    K");
    text(x+30,y+76,"LAND FACTORY    /    Metal "+num(a.game.team[0].metal)+"    /    "+num(stock.pulse)+" pulse kits    /    "+num(stock.stasis)+" stasis kits",15,ice,2);
    const char* items[]={"1   Pulse kits ×3","2   Stasis kits ×3","3   Flak truck"};
    const char* detail[]={"90 M    /    Ground pulse or sea echo. Replaces the 40 M cost.",
        "105 M    /    Slows for 8 seconds. No direct damage.","Uses the normal vehicle queue and power."};
    for(int i=0;i<3;++i){
        btn({x+29,y+102+i*53.f,180,45},MakePulse+i,items[i],"",false,16);
        text(x+226,y+125+i*53.f,detail[i],15,white,1,465);
    }
    string status="Kits    /    Idle";
    if(!site->fabrication.empty()){
        int kind=site->fabrication.front();
        status=string(kind?"Stasis":"Pulse")+"    "+num(site->fabricating*12.5f)+"%    /    "+num(int(site->fabrication.size()))+" batches";
        if((kind?stock.stasis:stock.pulse)>pulseLimit-3)status+="    /    Stock full";
        else if(a.game.team[0].metal<(kind?105:90))status+="    /    Waiting for metal";
        else status+="    /    "+num(ceilf((8-site->fabricating)/a.game.trainingRate(*site)))+"s";
    }
    text(x+30,y+288,status,16,gold,2,434);
    btn({x+473,y+269,219,37},ClearKit,"Cancel last kit batch    ⌫");
    text(x+30,y+332,"Engineer    /    K pulse or Shift+K stasis. Pick 1–9 sites and click the map.",15,ice,2);
    text(x+30,y+370,a.notice>0?a.message:"Kits use a separate assembly line. Regular vehicles keep training.",14,muted,1,664);
}
void focusKeys(){
    if(!a.keysOn||a.buttons.empty())return;
    int count=int(a.buttons.size());
    a.keyIndex=clamp(a.keyIndex,0,count-1);
    for(int j=0;j<count&&!a.buttons[a.keyIndex].id;++j)a.keyIndex=(a.keyIndex+1)%count;
    auto& item=a.buttons[a.keyIndex];auto b=item.rect;
    if(!item.id)return;
    outline({b.x-2,b.y-2,b.w+4,b.h+4},deep,1,5);
    outline({b.x-2,b.y-2,b.w+4,b.h+4},gold,1,3);
    float x=(a.v.w-604)/2,y=b.y>65?10:a.v.h-58;
    box({x,y,604,44},deep,.99f,3);outline({x,y,604,44},gold);
    center({a.v.w/2,y+22},"KEYBOARD    /    Tab or arrows to move    /    Enter to choose    /    Esc to leave",14,gold,2,586);
}
void commandDesk(){
    auto& desk=a.game.officer;
    float x=a.v.w/2-452,y=a.v.h/2-325;
    box({0,0,a.v.w,a.v.h},deep,.74f);
    box({x,y,904,650},panel,1,5);box({x,y,904,4},ice);
    text(x+30,y+39,"Army groups",29,white,3);
    text(x+249,y+41,std::to_string(a.selected.size())+" selected     /     Orders paused",15,muted,2);
    btn({x+736,y+19,138,38},Armies,"Return    F");
    if(!a.school.active()&&!a.game.practice)btn({x+494,y+19,232,38},BattalionOpen,"Battalions    Ctrl+Shift+G");
    text(x+30,y+78,"Ctrl + number saves     /     Ctrl + Shift adds     /     Number recalls     /     Shift combines",15,ice,2);
    for(int i=1;i<=9;++i){
        float top=y+100+39.f*(i-1);
        int count=a.groupSize(i),ready=a.groupSize(i,true),goal=a.quota(i);
        box({x+29,top,845,37},i%2?deep:0x142c3b,.91f);
        center({x+50,top+19},num(i),17,count?gold:muted,3);
        string members=count?num(count)+(count==1?" member":" members"):"Empty";
        if(ready<count)members+="   /   "+num(count-ready)+" aboard";
        text(x+78,top+19,members,14,count?white:muted,2,196);
        btn({x+280,top+3,99,31},GroupRecall+i,"Recall","Select deployed members and center the camera",false,14);
        btn({x+385,top+3,90,31},GroupSave+i,"Save","Replace this roster with the current selection",false,14);
        btn({x+481,top+3,86,31},GroupAdd+i,"Add","Append without duplicating members",false,14);
        auto& plan=desk.battalions[i];
        if(plan.active())btn({x+573,top+3,191,31},BattalionSlot+i,plan.name,"Edit standing orders",true,14);
        else btn({x+573,top+3,191,31},GroupRefill+i,goal?"Refill to "+num(goal):"Auto refill   Off","Replace lost regular units at idle factories",goal!=0,14);
        btn({x+770,top+3,100,31},GroupClear+i,"Clear","Free this number without removing any units",false,14);
    }
    text(x+30,y+474,"MOVE FORMATION",13,muted,2);
    const char* shapes[]={"Block","Line","Wedge","Column","Ring"};
    for(int i=0;i<5;++i)btn({x+189+i*138.f,y+457,133,35},GroupShape+i,shapes[i],"Use arrow keys to switch",desk.formation==i,15);
    btn({x+30,y+506,259,37},OfficerRepair,desk.repairs?"Repairs   On    R":"Repairs   Off    R","",desk.repairs,15);
    btn({x+298,y+506,259,37},OfficerEconomy,desk.economy?"Economy   On    E":"Economy   Off    E","",desk.economy,15);
    text(x+578,y+525,"Officer reserve    /    "+num(max(200,a.game.battalionReserve()))+" metal",14,gold,2,297);
    text(x+30,y+565,"Idle engineers can repair nearby buildings, add power and expand to eight extractors after your opening.",15,white,1,844);
    text(x+30,y+592,"Refill saves current combat counts. It skips engineers, transports, flagships and members covered by another group.",14,muted,1,847);
    text(x+30,y+624,a.notice>0?a.message:"Arrow keys change formation. Use F12 to navigate all controls.",14,ice,2,842);
}
void keyGuide(float x,float y){
    const char* rows[][2]={
        {"F12 anywhere","Tab or arrows move the gold outline. Enter chooses. Esc cancels."},
        {"H 1    /    E B","Train an engineer at HQ. Select one and open construction."},
        {"B then 1–6","Extractor, reactor, land factory, naval yard, airfield, Tech Core."},
        {"7 8 9 0 - =","Radar, jammer, depot, turret, flak, shield. Enter places nearby."},
        {"Z C V H","Land, sea, air, HQ. Press recipe numbers, Shift for five, Esc to finish."},
        {"Ctrl + Z C V E","Select forces or engineers. End shows group filters. Ctrl+G selects a type map-wide."},
        {"F    /    Ctrl + 1–9","Army groups and officers. Save with Ctrl, add with Ctrl+Shift."},
        {"1–9    /    Shift","Recall or combine groups. End a build or recipe menu with Esc first."},
        {"; then A–T","Dispatch to that outpost. Shift adds to orders. Ctrl + right drag draws a line."},
        {"J then 1–9","N nearest, A all, P power, E extractors. K then 1–9 sets a mine batch."},
        {"Ctrl+B   /   Ctrl+U","Auto build or upgrade. Ctrl+Shift+U upgrades all of one type."},
        {"Ctrl+O   /   M","Orbital command in battle. M opens the map in battle or multiplayer at home."}
    };
    for(int i=0;i<12;++i){
        float top=y-208+i*38.f;
        line({x+30,top-19},{x+680,top-19},edge);
        text(x+32,top,rows[i][0],14,ice,2,148);
        text(x+185,top,rows[i][1],14,white,1,497,0,true,37);
    }
}
