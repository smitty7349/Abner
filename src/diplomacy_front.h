// Included inside namespace riven in main.cpp.
static void diplomacyAction(App& a,int id){
    auto& panel=a.diplomacy;
    auto& g=a.game;
    a.buttons.clear();
    if(id==DiplomacyClose){panel={};return;}
    if(a.menu||a.paused||a.help||a.school.active()||a.strategy.custom()||g.winner>=0||g.practice||g.bots[0])return;
    if(id==DiplomacyOpen){
        if(a.planner.open()||a.build||a.aimingNuke()||a.aimingSatellite()||a.relocating||a.drag){
            a.notify("Finish the current order or press Esc first.");return;
        }
        a.restCamera();a.idleOpen=a.keysOn=a.objectiveKey=false;a.quickTrain=0;
        panel={};panel.open=true;
        if(g.hasDiplomacy())panel.side=g.pact.side;
    }
    if(!panel.open)return;
    panel.feedback.clear();
    if(id==DiplomacyAllies&&g.teams){
        panel={};directiveAction(a,OrdersOpen);return;
    }
    int count=int(g.beacons.size());
    if(id>=DiplomacySide+1&&id<DiplomacySide+g.players)panel.side=id-DiplomacySide;
    if(id==DiplomacyOpen||id>=DiplomacySide){
        for(int i=0;i<count;++i)if(g.beacons[i].owner>0&&g.beacons[i].owner!=panel.side){
            panel.post=i;break;
        }
    }
    if(id==PrevPost||id==NextPost)panel.post=(panel.post+count+(id==PrevPost?-1:1))%count;
    if(id<DiplomacyProposal||id>DiplomacyProposal+int(Parley::Joint))return;
    auto action=Parley(id-DiplomacyProposal);
    panel.feedback=negotiate(g,panel.side,action,panel.post,a.selected);
    if(!panel.feedback.empty()){a.audio(2);return;}
    a.audio(1);
    switch(action){
    case Parley::Ceasefire:panel.feedback="Ceasefire accepted. Combat resumes in 90 seconds.";break;
    case Parley::Gift:panel.feedback="Shipment delivered. 100 metal transferred.";break;
    case Parley::Reinforce:panel.feedback="Reinforcements dispatched to your starting position.";break;
    case Parley::Joint:panel.feedback="Joint attack launched. Both forces have the same objective.";break;
    }
    if(g.pact.sent()){
        a.ping=g.pact.objective<0?g.nav.home(0):g.beacons[g.pact.objective].p;a.pingTime=3;
    }
}
static void diplomacyKey(App& a,int key){
    if(key==VK_ESCAPE||(key=='D'&&held(VK_CONTROL)))a.action(DiplomacyClose);
    else if(key==VK_TAB)a.action(DiplomacySide+1+a.diplomacy.side%(a.game.players-1));
    else if(key==VK_LEFT||key==VK_RIGHT)a.action(key==VK_LEFT?PrevPost:NextPost);
    else if(key=='F'&&a.game.teams)a.action(DiplomacyAllies);
    else if(key>='1'&&key<='4')a.action(DiplomacyProposal+key-'1');
}
static void diplomacyReport(App& a,int before){
    auto& p=a.game.pact;
    if(!p.side)return;
    if(before<p.until&&a.game.ticks>=p.until){
        a.message="Ceasefire ended. Weapons free.";a.notice=5;a.audio(Soundtrack::Lost);
    }else if(before<p.until-10*ticksPerSecond&&a.game.ticks>=p.until-10*ticksPerSecond){
        a.message="Ceasefire ends in 10 seconds. Pull back any exposed units.";a.notice=5;
    }
}
