// Front-end actions and the transition between free play and authored operations.
void App::storePrefs(){
    if(!testing)saveError=!prefs.save();
}
void App::fullscreen(bool on){
    DWORD style=GetWindowLongW(window,GWL_STYLE);
    const UINT flags=SWP_FRAMECHANGED|SWP_NOOWNERZORDER|SWP_NOZORDER|SWP_NOACTIVATE;
    if(on){
        MONITORINFO monitor{sizeof(MONITORINFO)};
        if(!GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor)||
           !GetWindowPlacement(window,&placement))return;
        RECT area=monitor.rcMonitor;
        SetWindowLongW(window,GWL_STYLE,style&~WS_OVERLAPPEDWINDOW);
        SetWindowPos(window,nullptr,area.left,area.top,area.right-area.left,area.bottom-area.top,flags);
    }else{
        SetWindowLongW(window,GWL_STYLE,style|WS_OVERLAPPEDWINDOW);
        if(testing)placement.showCmd=SW_HIDE;
        SetWindowPlacement(window,&placement);
        SetWindowPos(window,nullptr,0,0,0,0,flags|SWP_NOSIZE|SWP_NOMOVE);
    }
    prefs.fullscreen=on;
}
void App::campaignStart(){
    if(!book().open(mission))return;
    if(!game.voyage.active())skirmish={game.nav.id,game.mode,game.difficulty,game.players,game.stationary,game.nav.colossal,game.teams,game.eight};
    const auto& op=operations[mission];
    game.nav.load(op.map);game.teams=op.teams;game.players=op.sides;game.difficulty=challenge;game.stationary=false;
    reset(op.mode,false,&op.rules);
    game.voyage.start(game,mission,book().reinforcement(mission));
    game.career.setClimate(skies,daylight);
    if(eliteNext&&commander().unlocked(30)){
        game.career.elite=mission;game.difficulty=Difficulty::Hard;
        for(int s=1;s<game.players;++s){
            game.team[s].metal+=320;
            for(auto& hq:game.all)if(hq.k==HQ&&hq.side==s)hq.tier=2;
        }
        game.economy();
    }
    timeline.sample(game);
    r.bake(game);r.bakeMap(v.area);
    menu=v.intro=false;page=FrontPage::Campaign;
    v.center=game.nav.home(0)+V{1,-2};v.span=48;v.adjust();
    selected={game.find(0,HQ)->id};
    if(prefs.assist){
        auto opening=openingSettings();
        if(!opening.autoStart)opening.starter=true;
        int slot=profileLayout();
        game.beginOpening(opening,slot<0?Layout{}:library.bases[slot]);
    }
    message=string(op.name)+"    /    "+op.goal;notice=8;
    audio(Soundtrack::Deploy);
}
void App::leaveMission(){
    if(!game.voyage.active())return;
    game.nav.load(skirmish.map,0,skirmish.colossal);game.players=skirmish.players;game.teams=skirmish.teams;game.eight=skirmish.eight;
    game.difficulty=skirmish.difficulty;game.stationary=skirmish.stationary;
    reset(skirmish.mode);r.bake(game);r.bakeMap(v.area);
    page=FrontPage::Campaign;
}
void App::frontAction(int id){
    buttons.clear();drag=None;
    if(id>=CareerScreen){careerAction(id);return;}
    if(menu&&page==FrontPage::Career&&id==TitleScreen){playing=false;r.bakeMap(v.area);}
    if(id>=MissionChoice&&id<MissionChoice+int(operations.size())){mission=id-MissionChoice;return;}
    if(id>=MissionLevel&&id<MissionLevel+3){if(!eliteNext)challenge=Difficulty(id-MissionLevel);return;}
    switch(id){
    case AskLeave:case AskQuit:
        options=help=profile.open=profile.renaming=false;
        paused=true;leaving=id;break;
    case Stay:leaving=0;break;
    case ConfirmLeave:
        if(leaving==AskQuit){rememberOpening(true);DestroyWindow(window);}
        else if(leaving==AskLeave)action(Reset);
        break;
    case TitleScreen:leaveMission();careerNote.clear();eliteNext=false;page=FrontPage::Title;break;
    case SkirmishScreen:leaveMission();page=FrontPage::Skirmish;break;
    case CampaignScreen:
        leaveMission();page=FrontPage::Campaign;mission=min(book().next(),int(operations.size())-1);break;
    case CampaignStart:campaignStart();break;
    case CampaignAssist:prefs.assist=!prefs.assist;storePrefs();break;
    case NextMission:
        if(game.winner==0&&book().open(mission+1))++mission;
        leaveMission();break;
    case RecordDetail:results=!results;break;
    case CacheFocus:
        if(game.relay>=0){v.focus(game.beacons[game.relay].p);restCamera();}
        break;
    case Options:
        if(!menu&&!paused)paused=true;
        options=true;break;
    case OptionsBack:options=false;tuning.editing=false;tuning.source=-1;tuning.note.clear();break;
    case MusicDown:case MusicUp:prefs.music=clamp(prefs.music+(id==MusicDown?-10:10),0,100);storePrefs();break;
    case EffectsDown:case EffectsUp:prefs.effects=clamp(prefs.effects+(id==EffectsDown?-10:10),0,100);storePrefs();break;
    case PanDown:case PanUp:prefs.pan=clamp(prefs.pan+(id==PanDown?-25:25),50,200);storePrefs();break;
    case Motion:r.reducedMotion=prefs.reduced=!prefs.reduced;storePrefs();break;
    case FullScreen:fullscreen(!prefs.fullscreen);storePrefs();break;
    case ToggleEdges:action(EdgePan);break;
    }
}
void App::feedback(int before,int oldCache){
    intensity=max(0.f,intensity-(game.ticks-before)*dt*.115f);
    if(!game.fx.empty())intensity=max(intensity,min(1.f,float(game.fx.size())*.055f));
    auto& trip=game.voyage;
    if(trip.active()&&oldCache>=0&&game.relay!=oldCache){
        string amount=" +"+std::to_string(trip.lastValue)+" metal";
        if(trip.lastOwner<0)message=game.relay<0?"Final cache unclaimed":
            "Unclaimed cargo    /    Next cache worth "+std::to_string(trip.value)+" metal";
        else if(trip.lastOwner==0){message="Tide Cache secured   "+amount;audio(Soundtrack::Objective);}
        else message="AI "+std::to_string(trip.lastOwner)+" secured the cache   "+amount;
        notice=4;
    }
    const auto& column=game.convoy;
    if(column.enabled&&game.winner<0){
        int departure=column.next(before);
        if(departure<=game.ticks){
            message=column.side?"Raid the convoy. Outnumber its guard for 12 seconds. Insert to focus.":
                "Escort the convoy for 12 seconds and cover the landing. Insert to focus.";
            notice=7;audio(Soundtrack::Objective);
        }else if(column.stormUntil-Convoy::stormTime>before){
            message=column.repairUntil?(column.side?"Rivals secured field repairs.":"Field repairs online for 75 seconds."):
                column.damage==Convoy::raidLimit?"Raid stopped the convoy.":"The convoy lost its escort.";
            message+=" Island storm cuts remote vision for 90 seconds.";
            notice=7;audio(Soundtrack::Objective);
        }
    }
    if(game.winner>=0&&!logged){
        logged=true;
        if(!strategy.drill&&!game.practice&&!game.bots[0]){recordMatch();book().finish(game);storePrefs();}
        audio(game.winner==0?Soundtrack::Victory:game.winner>=game.players?Soundtrack::Objective:Soundtrack::Defeat);
    }
}
