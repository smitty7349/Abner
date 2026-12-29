// Included from main.cpp inside namespace riven.
static void sendDirective(App& a,Directive task,V point={},int beacon=-1,int focus=0){
    auto& panel=a.directives;
    auto& g=a.game;
    string why=assignWing(g,a.allyIndex,task,point,beacon,focus);
    a.buttons.clear();
    if(!why.empty()){
        panel.feedback=why;panel.aim=Directive::Free;
        a.audio(2);return;
    }
    const auto& order=g.directives.orders[a.allyIndex];
    if(order.active()&&!order.project()){a.ping=order.point;a.pingTime=2;}
    a.message=directiveStatus(g,a.allyIndex);
    if(task==Directive::Joint)a.message+=" / All wings";
    a.notice=5;a.audio(1);
    panel={};a.restCamera();
}
static void directiveAction(App& a,int id){
    auto& g=a.game;
    auto& panel=a.directives;
    if(!g.teams||g.practice||a.menu||a.paused||a.help||g.winner>=0)return;
    a.buttons.clear();a.restCamera();
    if(id==OrdersClose){panel={};return;}
    if(id==OrdersOpen){
        if(a.planner.open()||a.build||a.aimingNuke()||a.aimingSatellite()||a.relocating||a.drag){
            a.notify("Finish the current order or press Esc first.");return;
        }
        a.allyIndex=clamp(a.allyIndex,1,g.teamSize()-1);
        a.idleOpen=a.keysOn=a.objectiveKey=false;
        a.quickTrain=0;a.notice=0;
        panel={};panel.open=true;
        return;
    }
    if(!panel.open)return;
    panel.feedback.clear();
    if(id>=OrdersWing+1&&id<OrdersWing+g.teamSize())a.allyIndex=id-OrdersWing;
    if(id==OrdersResume)g.allyAuto=!g.allyAuto;
    if(id==OrdersLocate){
        auto& job=g.directives.orders[a.allyIndex];
        a.v.focus(job.task==Directive::Free||job.project()?g.nav.home(g.seat(0,a.allyIndex)):job.point);
        panel={};
    }
    auto cycle=[](int& current,const auto& values){
        auto next=std::upper_bound(std::begin(values),std::end(values),current);
        current=next==std::end(values)?-1:*next;
    };
    constexpr int metal[]={0,500,1000,1800,2800,3600,5000,5400};
    constexpr int power[]={0,6,8,16,24,28,36,44};
    if(id==OrdersMetal)cycle(g.directives.reserve,metal);
    if(id==OrdersPower)cycle(g.directives.power,power);
    if(id>=OrdersChoose&&id<OrdersEnd){
        Directive task=Directive(id-OrdersChoose);
        if(task==Directive::Free||task>=Directive::Skyfall)sendDirective(a,task);
        else if(!g.allyAuto)panel.feedback="Resume allied AI before assigning a job.";
        else panel.aim=task;
    }
}
static void directiveKey(App& a,int key){
    auto& panel=a.directives;
    if(key==VK_ESCAPE||(key=='F'&&held(VK_CONTROL))){directiveAction(a,OrdersClose);return;}
    if(panel.aim!=Directive::Free){
        if(key==VK_TAB){a.v.toggleMap();return;}
        if(panel.aim==Directive::Escort){
            if(key==VK_RETURN&&a.first())sendDirective(a,panel.aim,{},-1,a.first()->id);
        }else if(key>='A'&&key<='T')sendDirective(a,panel.aim,{},key-'A');
        return;
    }
    if(key==VK_TAB)directiveAction(a,OrdersWing+1+a.allyIndex%(a.game.teamSize()-1));
    if(key>=VK_NUMPAD0&&key<=VK_NUMPAD8)key=key-VK_NUMPAD0+'0';
    if(key>='0'&&key<='8')directiveAction(a,OrdersChoose+key-'0');
    if(key=='M')directiveAction(a,OrdersMetal);
    if(key=='P')directiveAction(a,OrdersPower);
    if(key=='R')directiveAction(a,OrdersResume);
    if(key==VK_RETURN)directiveAction(a,OrdersLocate);
}
static void directiveClick(App& a,int button,bool dbl){
    if(button==2){directiveAction(a,OrdersClose);return;}
    if(button!=1||dbl)return;
    auto task=a.directives.aim;
    for(const auto& b:a.buttons)if(b.rect.has(a.mouse)&&b.id>=OrdersOpen&&b.id<OrdersEnd){
        directiveAction(a,b.id);return;
    }
    if(task==Directive::Free)return;
    bool mini=!a.clearField()&&a.v.mini().has(a.mouse);
    int site=a.hoverBeacon();
    if(!mini&&site<0&&!a.clearField()&&(a.mouse.z<View::top||a.mouse.z>a.v.h-View::bottom))return;
    if(task==Directive::Escort){
        auto* u=mini?nullptr:a.pick(a.mouse,true);
        sendDirective(a,task,{},-1,u?u->id:0);
    }else sendDirective(a,task,mini?a.v.miniWorld(a.mouse):a.v.world(a.mouse),site);
}
static void directiveReport(App& a,int before){
    auto& g=a.game;
    if(!g.teams)return;
    for(int w=1;w<g.teamSize();++w){
        const auto& job=g.directives.orders[w];
        if(job.since<=before||job.reply==Reply::Moving)continue;
        bool lost=job.reply==Reply::Lost||job.reply==Reply::Depleted||job.reply==Reply::Blocked;
        if(!lost&&a.notice>0)continue;
        a.message=directiveStatus(g,w);a.notice=5;
        a.audio(lost?Soundtrack::Lost:Soundtrack::Objective);
        if(!job.project()){a.ping=job.point;a.pingTime=2;}
    }
}
