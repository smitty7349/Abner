// Paused native officer panel, drawn inside Paint.
void battalionDesk(){
    const auto& ui=a.battalion;
    const auto& b=ui.draft;
    const auto& g=a.game;
    const auto& live=g.officer.battalions[ui.slot];
    const float x=a.v.w/2-532,y=a.v.h/2-332,right=x+536;
    std::array<int,MeshCount> present{},queued{};
    int joining=0,repairs=0,blocked=0,noService=0,ready=0,training=0;
    for(auto& e:g.all)if(!e.side&&e.hp>0){
        if(e.duty.slot==ui.slot){
            ++ready;++present[e.k];joining+=e.duty.joining;repairs+=e.duty.withdrawn;
            blocked+=e.duty.move==Maneuver::Blocked;
            noService+=e.duty.move==Maneuver::NoService;
        }
        for(auto& job:e.queue)if(job.squad==ui.slot){++queued[job.kind];++training;}
    }
    box({0,0,a.v.w,a.v.h},deep,.76f);
    box({x,y,1064,664},panel,1,5);box({x,y,1064,4},ice);
    text(x+28,y+38,"Battalions",29,white,3);
    text(x+203,y+39,"GROUP",13,muted,2);
    btn({x+894,y+18,140,37},BattalionClose,"Return    Esc");
    for(int i=1;i<=9;++i){
        float left=x+266+46.f*(i-1);
        btn({left,y+20,40,35},BattalionSlot+i,num(i),g.officer.battalions[i].name,ui.slot==i,16);
        if(g.officer.battalions[i].active())box({left,y+59,40,3},green);
    }
    text(x+706,y+39,"Orders paused",15,muted);
    line({x+28,y+72},{x+1035,y+72},edge);
    text(x+28,y+103,ui.renaming?ui.edit+"_":b.name,20,ui.renaming?gold:white,3,288);
    btn({x+320,y+85,92,36},BattalionRename,ui.renaming?"Accept":"Rename");
    btn({x+420,y+85,94,36},BattalionCopy,"Use group","Copy the surviving group's composition");
    const bool changed=live.active()&&(b.goal!=live.goal||b.name!=live.name||b.rule!=live.rule||
        b.patrol!=live.patrol||b.priority!=live.priority||b.reserve!=live.reserve||b.withdraw!=live.withdraw);
    text(right,y+103,changed?"EDITING":live.active()?"ACTIVE":"DRAFT",14,live.active()&&!changed?green:gold,2);
    text(right+84,y+103,num(ready)+" alive     /     "+num(training)+" training     /     "+num(joining)+" joining     /     "+num(repairs)+" repairing",14,white,2,411);
    line({x+525,y+134},{x+525,y+541},edge);
    const char* pages[]={"Ground","Armor + sea","Sea + air"};
    for(int i=0;i<3;++i)btn({x+28+i*163.f,y+138,159,33},BattalionPage+i,pages[i],"Arrows change page",ui.page==i);
    text(x+36,y+193,"UNIT",13,muted,2);
    center({x+269,y+193},"ALIVE",13,muted,2);
    center({x+335,y+193},"TRAINING",13,muted,2);
    center({x+447,y+193},"TARGET",13,muted,2);
    for(int i=0;i<8;++i){
        int index=i+ui.page*8;
        auto k=battalionMenu[index];
        float row=y+209+38.f*i;
        if(i%2==0)box({x+28,row,486,37},deep,.8f);
        text(x+36,row+18,spec[k].name,15,b.goal[k]?white:muted,1,195);
        center({x+269,row+18},num(present[k]),15,present[k]?green:muted);
        center({x+335,row+18},num(queued[k]),15,queued[k]?ice:muted);
        btn({x+382,row+3,36,31},BattalionDecrease+index,"−","Shift changes five",false,17);
        center({x+446,row+18},num(b.goal[k]),17,b.goal[k]?gold:white,3);
        btn({x+475,row+3,36,31},BattalionIncrease+index,"+","Shift changes five",false,17);
    }
    text(x+31,y+534,num(b.total())+" requested across all pages     /     Shift changes five",14,ice,2);
    text(right,y+151,"RULES OF ENGAGEMENT",13,ice,2);
    for(int i=0;i<5;++i)btn({right+100.f*i,y+170,96,36},BattalionRule+i,engagementNames[i],"",int(b.rule)==i);
    const char* detail[]={"Engage near your post. Return when the threat clears.",
        "Advance up to 14 units beyond weapon range to attack.",
        "Fire in range and stay on your post or patrol line.",
        "Chase identified contacts within 32 units beyond range.",
        "Fall back to repairs or HQ until you change this rule."};
    text(right,y+225,detail[int(b.rule)],14,white,1,500);
    text(right,y+261,"PATROL SECTOR",13,ice,2);
    for(int i=0;i<5;++i)btn({right+100.f*i,y+279,96,36},BattalionRoute+i,patrolNames[i],"",b.patrol==i);
    text(right,y+341,"REPLACEMENT PRIORITY",13,ice,2);
    for(int i=0;i<3;++i)btn({right+167.f*i,y+360,162,33},BattalionRank+i,refillNames[i],"",b.priority==i);
    auto adjust=[&](float left,int less,int more,const string& label,const string& value){
        text(left,y+420,label,13,ice,2);
        btn({left,y+440,41,34},less,"−","",false,18);
        center({left+113,y+457},value,18,white,3);
        btn({left+185,y+440,41,34},more,"+","",false,18);
    };
    adjust(right,BattalionLower,BattalionRaise,"WITHDRAW BELOW",b.withdraw?num(b.withdraw)+"% HP":"Off");
    adjust(right+268,BattalionSpend,BattalionProtect,"PROTECT METAL",num(b.reserve)+" M");
    text(right,y+501,"Rejoin at 95% HP. The highest active reserve applies to all refills.",14,muted,1,499);
    string status=num(g.team[0].metal)+" M available    /    "+num(g.team[0].freePower())+" free power    /    "+num(g.battalionReserve())+" M protected";
    if(live.active()&&!changed)for(auto k:battalionMenu)if(present[k]+queued[k]<live.goal[k]){
        string need;
        const auto& t=g.team[0];
        if(heavy(k)&&!t.core)need="Tech Core";
        else if(t.freePower()<drain(k))need=num(drain(k))+" free power";
        else if(t.metal<g.battalionReserve()+spec[k].cost)
            need=num(int(ceilf(g.battalionReserve()+spec[k].cost-t.metal)))+" more metal";
        else{
            for(Kind lineKind:{HQ,Factory,Yard,Field})for(int i=0;i<slotsFor(lineKind);++i)
                if(product(lineKind,i)==k)need=string("idle ")+(lineKind==HQ?"HQ":spec[lineKind].name);
        }
        status=string(spec[k].name)+"    /    Waiting for "+need;
        break;
    }
    if(g.opener.active)status="Training waits for the automatic opening to finish.";
    if(blocked)status=num(blocked)+" cannot reach the route. Move them to the same shore.";
    if(noService)status=num(noService)+" without service. Build a reachable depot or airfield.";
    text(right,y+534,status,14,blocked||noService?gold:ice,2,500);
    line({x+28,y+555},{x+1036,y+555},edge);
    btn({x+28,y+572,151,38},BattalionSample,"North guard","Try 15 tanks, 5 flak and 3 engineers");
    btn({x+187,y+572,117,38},BattalionReset,"Zero targets");
    btn({x+317,y+572,119,38},BattalionLoad,"Load plan");
    btn({x+444,y+572,119,38},BattalionSave,"Save plan");
    btn({x+709,y+572,144,38},BattalionStop,"Stand down");
    btn({x+861,y+572,173,38},BattalionApply,"Deploy    Enter","Start or update standing orders",true,16);
    text(x+30,y+635,ui.note,15,ui.renaming?gold:white,1,1006);
}
