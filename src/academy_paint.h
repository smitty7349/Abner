void stepEditor(const OpeningProfile& player){
    auto& ui=a.profile;
    float x=(a.v.w-916)/2,y=(a.v.h-630)/2,l=x+33,q=x+474;
    box({0,0,a.v.w,a.v.h},deep,.82f);
    box({x,y,916,630},panel);box({x,y,916,4},ice);
    text(l,y+44,"Opening steps",31,white,3);
    text(l,y+83,"Choose in build order. Repeat a choice for more.",16,muted);
    string scope=a.menu&&a.page==FrontPage::Title?"Shared":a.profiles.customized(a.planMode())?modeName(a.planMode()):"Shared";
    text(q,y+44,player.name+"    /    "+scope,17,ice,2,405,2);
    btn({l,y+112,401,43},StepAppend,"+  Hover engineer");
    for(int i=0;i<12;++i){
        auto kind=Kind(Mine+i);
        btn({l+205*(i%2),y+165+(i/2)*47,196,39},StepAppend+1+i,spec[kind].name);
    }
    btn({l,y+459,194,39},StepUndo,"Undo last    Backspace");
    btn({l+204,y+459,197,39},StepClear,"Start with one engineer");
    int cost=0;
    for(auto k:ui.steps)cost+=int(spec[k].cost);
    text(q,y+83,num(ui.steps.size())+" / 100 steps     /     "+num(cost)+" metal",16,gold,2);
    for(int j=0;j<10;++j){
        int i=ui.page*10+j;
        if(i>=int(ui.steps.size()))break;
        float t=y+112+34*j;
        box({q,t,407,32},deep);
        text(q+13,t+16,num(i+1),14,ice,4);
        text(q+55,t+16,spec[ui.steps[i]].name,15,white,1,202);
        if(i)btn({q+306,t+3,95,26},StepDelete+j,"Remove","",false,13);
        else text(q+307,t+16,"First builder",13,muted);
    }
    if(ui.page)btn({q,y+459,100,39},StepPageBack,"Previous");
    if((ui.page+1)*10<int(ui.steps.size()))btn({q+307,y+459,100,39},StepPageNext,"Next");
    center({q+204,y+478},num(ui.page+1)+" / "+num((ui.steps.size()+9)/10),14,muted);
    text(l,y+530,ui.note.empty()?"Existing sites count. The setup waits for metal, then adds your chosen layout and enabled extras.":ui.note,15,ui.note.empty()?muted:gold,1,849);
    btn({l,y+564,192,42},StepCancel,"Discard edits   Esc");
    btn({q+155,y+564,252,42},StepSave,"Save and use steps   Enter","",true,16);
}
void academyDirectory(){
    auto& s=a.school;auto& c=a.commander();
    int chapter=s.chapter(),total=bitCount(c.academy);
    float w=a.v.w,h=a.v.h,x=w/2-520,y=h/2-333,q=x+392;
    box({0,0,w,h},deep,.86f);
    box({x,y,1040,666},panel);box({x,y,1040,4},ice);
    mark({x+53,y+54},24,gold);
    text(x+96,y+48,"Commander Academy",33,white,3);
    text(x+96,y+81,num(s.chapters)+" chapters     /     "+num(std::size(academyUnits))+" units     /     Unlimited retries",15,muted);
    text(q+150,y+51,num(total)+" / "+num(s.count)+" completed",15,white,2,269,2);
    box({q+192,y+76,227,5},edge);
    box({q+192,y+76,227.f*total/s.count,5},green);
    btn({x+862,y+32,146,44},AcademyExit,"Home    Esc");
    for(int i=0;i<s.chapters;++i){
        int n=0,first=courses[i].start,last=s.limit(i);
        for(int j=first;j<last;++j)n+=int((c.academy>>syllabus[j])&1);
        Rect rect{x+30,y+117+49.f*i,332,44};
        bool sel=i==chapter;
        box(rect,sel?0x1d4052:rect.has(a.mouse)?0x193445:deep);
        if(sel)box({rect.x,rect.y,3,44},ice);
        text(rect.x+16,rect.y+22,operationNumber(i),14,sel?ice:muted,4);
        text(rect.x+53,rect.y+22,courses[i].name,16,sel?white:muted,2,223);
        text(rect.x+277,rect.y+22,num(n)+"/"+num(last-first),14,n==last-first?green:muted,4,39,2);
        a.buttons.push_back({rect,AcademyChapter+i,{}});
    }
    text(q,y+138,courses[chapter].name,26,white,3);
    int start=courses[chapter].start;
    float stride=min(47.f,280.f/(s.limit(chapter)-start));
    for(int i=start;i<s.limit(chapter);++i){
        Academy item=s;item.cursor=i;
        Rect rect{q,y+165+stride*(i-start),616,stride-4};
        float mid=rect.y+rect.h*.5f;
        bool done=(c.academy&(1ULL<<item.id()))!=0;
        box(rect,rect.has(a.mouse)||s.cursor==i?0x193445:deep);
        if(s.cursor==i)outline(rect,ice);
        text(q+15,mid,done?"DONE":"+"+num(item.id()==29?500:100),13,done?green:gold,4);
        string label=item.id()==42?"Skyfall":item.id()==43?"Bastion":
            item.unit()!=MeshCount?spec[item.unit()].name:"Drill "+num(i+1);
        text(q+76,mid,label,15,white,2,188);
        text(q+267,mid,item.brief().title,15,muted,1,343);
        a.buttons.push_back({rect,AcademyPick+i,{}});
    }
    line({q,y+450},{q+616,y+450},edge);
    text(q,y+471,"FIELD PROBLEM",13,ice,2);
    text(q,y+518,s.brief().why,19,white,1,612,0,true,68);
    btn({q,y+556,616,50},AcademyStart,"View briefing     /     Enter","",true,17);
    text(x+32,y+636,"Up / down   Chapter       Left / right   Drill",14,muted);
    text(q,y+636,"Earn XP on the first success. Drills do not change your learned opening.",14,muted);
}
void academyCard(){
    auto& s=a.school;
    auto& b=s.brief();
    float w=a.v.w,h=a.v.h;
    if(s.phase==Academy::Briefing){
        float x=w*.062f,y=h*.5f-250;
        for(int i=0;i<160;++i)box({w*i/160.f,0,w/160+1,h},deep,clamp(1.8f-2.9f*i/160.f,.04f,.86f));
        box({x,y,496,500},panel,.97f);box({x,y,496,4},ice);
        text(x+30,y+45,"ACADEMY    /    "+operationNumber(s.cursor)+" OF "+num(s.count)+"    /    "+courses[s.chapter()].name,14,ice,2);
        text(x+30,y+100,b.title,27,white,3,442);
        text(x+30,y+172,b.why,18,white,1,434,0,true,96);
        text(x+30,y+253,"YOUR ORDERS",14,gold,2);
        text(x+30,y+310,b.action,18,white,1,434,0,true,90);
        text(x+30,y+387,s.id()==29?"Live opponent   /   500 XP":"Clock stopped   /   Real-time exercise   /   100 XP",14,muted);
        btn({x+30,y+422,163,48},AcademyList,"Lessons    Esc");
        btn({x+204,y+422,262,48},AcademyRun,"Begin    Enter","",true,17);
        auto& u=*a.game.get(s.drill.player);
        float mid=.69f*w;
        box({mid-260,h-142,520,89},deep,.9f);
        center({mid,h-111},u.title(),24,white,3,495);
        center({mid,h-77},u.fixed?"Train an engineer to start building":u.type().hint,15,ice,1,495);
        return;
    }
    bool win=s.phase==Academy::Won;
    float x=w/2-341,y=h-276;
    box({0,0,w,h},deep,.24f);
    box({x,y,682,248},panel,.98f);box({x,y,682,4},win?green:red);
    string headline=win?(s.id()==29?"Graduation complete":"Drill complete"):"Try again";
    text(x+28,y+43,headline,27,white,3,334);
    text(x+360,y+43,win?(s.xp?"+"+num(s.xp)+" XP":"Previously completed"):b.title,16,win?green:gold,2,290,2);
    text(x+28,y+99,win?b.takeaway:s.id()==29?"Claim nearby posts early. Send flak with your tanks and hold more posts than your rival.":b.action,18,white,1,622,0,true,80);
    bool error=a.careerError[a.profiles.active];
    text(x+28,y+154,error?"Career save failed. Progress is available for this session only.":win?"Replay to try a different strategy.":"Retry to reset this exercise. There is no penalty.",14,error?red:muted);
    btn({x+28,y+182,164,42},AcademyList,"Academy    Esc");
    if(win)btn({x+204,y+182,154,42},AcademyRetry,"Replay    R");
    btn({x+376,y+182,278,42},win?AcademyNext:AcademyRetry,win?s.id()==29?"Finish    Enter":"Next briefing    Enter":"Retry    Enter","",true,16);
}
void academyCoach(){
    auto& s=a.school;
    auto& d=s.drill;
    if(s.id()!=29&&s.id()!=28&&s.id()!=24&&!(s.id()==0&&a.game.find(0,Mine))){
        V dest=d.target;
        float level=a.v.area.height(dest);
        if(auto* e=a.game.get(d.enemy);e&&dist(dest,e->p)<.1f)level+=airY(e->k)+.45f*e->type().size;
        V marker=a.v.screen(dest,level);
        if(marker.z>100&&marker.z<a.v.h-156){
            ring(marker,25,gold,2,1);ring(marker,27+pulse()*9,gold,1,.65f);
        }
    }
    float x=a.v.w*.5f-239,y=104;
    bool final=s.id()==29;
    int prompt=0;
    switch(s.id()){
    case 0:
        if(!a.game.find(0,Engineer))prompt=Buy+Engineer;
        else if(!a.first()||a.first()->k!=Engineer)prompt=Worker;
        else prompt=a.build?Construct+(a.game.find(0,Mine)?Power:Mine):Build;
        if(auto* site=a.game.find(0,a.game.find(0,Mine)?Power:Mine,false);site&&!site->up())prompt=0;
        break;
    case 24:prompt=a.game.find(0,Factory)?Buy+Tank:a.build?Construct+Factory:Build;break;
    case 25:prompt=Upgrade;break;
    case 26:case 27:prompt=Armies;break;
    case 28:prompt=CrewMenu;break;
    case 8:prompt=TidalSurge;break;
    case 17:prompt=a.build?Construct+Turret:Build;break;
    case 18:prompt=PlacePulse;break;
    case 19:prompt=a.build?Construct+Radar:Build;break;
    case 21:prompt=SpaceOpen;break;
    case 22:prompt=a.aimingNuke()?NukeConfirm:NukeAim;break;
    }
    if(prompt)for(const auto& b:a.buttons)if(b.id==prompt)outline(b.rect,gold,.85f,2+(a.prefs.reduced?0:pulse()));
    if(!final&&!a.aimingNuke()&&!a.aimingSatellite()){
        box({x,y,478,105},panel,.96f);box({x,y,3,105},gold);
        text(x+15,y+19,s.brief().title,16,gold,2,440);
        text(x+15,y+62,s.instruction(a.game),15,white,1,448,0,true,69);
    }
    if(!final){
        text(x+16,83,"ACADEMY   "+operationNumber(s.cursor)+" / "+num(s.count),13,ice,2);
        btn({x+171,68,120,31},AcademyFocus,"Find unit");
        btn({x+297,68,94,31},AcademyList,"Lessons");
        btn({x+397,68,81,31},AcademyRetry,"Retry");
    }
}
