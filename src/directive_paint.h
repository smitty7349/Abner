// Included in Paint. All choices use the normal mouse and F12 focus path.
void alliedOrders(){
    auto& v=a.v;auto& g=a.game;
    auto& panelState=a.directives;
    if(panelState.aim!=Directive::Free){
        bool escort=panelState.aim==Directive::Escort;
        string label=panelState.aim==Directive::Joint?"All wings":"Ally "+num(a.allyIndex);
        label+="    /    "+string(directiveNames[int(panelState.aim)]);
        label+=escort?"    Pick a friendly unit or Enter for selection":"    Click the map or press "+letters(int(g.beacons.size()))+"    /    Tab map";
        float x=(v.w-640)/2;
        box({x,111,640,43},deep,.97f,4);
        text(x+15,132,label,15,ice,2,515);
        btn({x+534,117,99,31},OrdersClose,"Cancel   Esc");
        return;
    }
    auto& d=g.directives;
    float x=(v.w-752)/2,y=(v.h-514)/2;
    box({0,0,v.w,v.h},deep,.70f);
    box({x-24,y-16,800,546},deep,.99f,7);outline({x-24,y-16,800,546},edge);
    text(x,y+15,"Allied orders",26,white,3);
    text(x+189,y+17,"Battle paused    /    Tab cycles allies",14,muted);
    btn({x+500,y,129,34},OrdersResume,g.allyAuto?"Pause AI    R":"Resume AI    R","",!g.allyAuto);
    btn({x+640,y,112,34},OrdersClose,"Close    Esc");
    int wings=g.teamSize()-1;
    float width=(760.f/wings)-8;
    for(int w=1;w<=wings;++w){
        float left=x+(width+8)*(w-1);
        const auto& job=d.orders[w];
        int units=0;
        for(const auto& e:g.all)if(!e.side&&e.wing==w&&e.up()&&trainedUnit(e.k)&&e.type().damage)++units;
        btn({left,y+51,width,33},OrdersWing+w,"Ally "+num(w)+"    /    "+num(units)+" armed","",a.allyIndex==w);
        text(left+2,y+100,wingStyle(g,0,w),14,muted,1,width-4);
        string status=directiveStatus(g,w);
        status.erase(0,status.find(" / ")+3);
        text(left+2,y+123,status,13,job.active()?ice:job.reply==Reply::Idle?white:gold,2,width-4);
    }
    line({x,y+146},{x+752,y+146},edge);
    text(x,y+168,"ASSIGN A JOB",13,ice,2);
    text(x+123,y+168,"A new job replaces this ally's previous assignment.",14,muted);
    const char* hints[]={
        "Resume independent orders. Paid work continues.",
        "Defend one position until relieved or the post falls.",
        "Follow a friendly mobile unit. Click it after choosing Escort.",
        "Send up to three fast units for a 15 second raid.",
        "Send up to six combat units to cover a position for 30 seconds.",
        "All wings converge on one target, replacing all allied assignments.",
        "Upgrade to tier 3, convert a factory permanently and build one Skyfall.",
        "Upgrade to tier 3, convert a factory permanently and build one Bastion.",
        "Shadow the public convoy. Escort our column or intercept a rival's."
    };
    for(int i=1;i<=8;++i){
        string label=directiveNames[i];
        if(i==8&&g.convoy.active())label=g.convoy.side?"Raid convoy":"Escort convoy";
        if(i==8&&!g.convoy.enabled)continue;
        btn({x+(i-1)%4*190.f,y+188+(i-1)/4*51.f,182,42},OrdersChoose+i,
            num(i)+"    "+label,hints[i],d.orders[a.allyIndex].active()&&int(d.orders[a.allyIndex].task)==i,15);
    }
    btn({x,y+290,182,34},OrdersChoose,"0    Release ally",hints[0]);
    btn({x+190,y+290,182,34},OrdersLocate,"Locate    Enter");
    text(x+391,y+307,"Skyfall and Bastion convert a factory permanently.",14,gold,1,360);
    string hint="Hold, raid and reinforce accept map clicks or outpost letters. Joint attack sends all allies.";
    for(auto& b:a.buttons)if(!b.hint.empty()&&b.rect.has(a.mouse))hint=b.hint;
    text(x,y+347,hint,14,white,1,752);
    line({x,y+370},{x+752,y+370},edge);
    auto floor=allyBudget(g);
    text(x,y+393,"PLAYER RESERVE",13,ice,2);
    text(x+148,y+393,"Allies leave at least "+num(floor.metal)+" metal and "+num(floor.power)+" free power for your orders.",14,muted);
    btn({x,y+413,215,37},OrdersMetal,"M    Metal     "+(d.reserve<0?string("Auto"):num(d.reserve)));
    btn({x+224,y+413,215,37},OrdersPower,"P    Power     "+(d.power<0?string("Auto"):num(d.power)));
    text(x+454,y+431,"Press again to cycle. Pending nukes take priority.",13,muted,1,298);
    box({x,y+467,752,40},panel,.98f,3);
    text(x+13,y+487,panelState.feedback.empty()?"Direct orders take control of units. Ctrl+F8 calls nearby unassigned troops.":panelState.feedback,
        15,panelState.feedback.empty()?white:gold,1,726);
}
