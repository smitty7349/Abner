// Shared inputs for a guest and for both independent duel seats. No host-only
// skirmish controls run in a duel, even when the guest is disconnected.
void App::roomExit(){
    auto& room=strategy.room;
    strategy.ally.close("");
    menu=true;
    auto mode=game.mode;
    if(room.restore){
        game.nav.load(room.localMap,room.localSeed,room.localGiant);
        game.lineup(room.localLineup);game.stationary=room.localFixed;
        game.difficulty=room.localDifficulty;mode=room.localMode;
        game.privateDuel=false;
        std::copy(room.localBots.begin(),room.localBots.end(),game.bots);
    }
    reset(mode);page=FrontPage::Title;r.bake(game);r.bakeMap(v.area);
}
void App::roomSelect(Kind kind){
    auto& d=strategy;
    const int side=d.ally.seat();
    auto* firstMatch=game.find(side,kind,false);
    if(!firstMatch)return;
    if(auto* current=first();current&&current->k==kind){
        for(auto& unit:game.all)if(unit.side==side&&unit.active()&&unit.k==kind&&unit.id>current->id){
            firstMatch=&unit;break;
        }
    }
    selected={firstMatch->id};d.placing=-1;d.room.page=0;
    v.focus(firstMatch->p);
}
void App::roomFocus(){
    int side=strategy.ally.seat();
    r.observer=side;
    v.savedCenter=v.center=game.nav.home(side);
    v.span=v.savedSpan=48;
    v.adjust();roomSelect(HQ);
}
bool App::roomBlocked()const{
    auto& d=strategy;
    return d.room.leave||game.winner>=0||(d.room.duel&&!d.ally.live());
}
void App::roomOrder(int op,V point,int focus){
    auto& d=strategy;
    if(!d.commanding()||roomBlocked()||selected.empty())return;
    d.ally.order(game,selected,op,point,focus);
    if(op<=2||(op>=10&&op<100)){d.room.marker=point;d.room.markerTime=.9f;}
    audio(1);
}
void App::roomAction(int id){
    auto& d=strategy;auto& a=d.ally;auto& room=d.room;
    if(id==DuelSetup&&menu&&!a.wire){
        d.panel=room.configuring=true;d.connecting=false;
        d.note.clear();d.address.clear();
        room.map=int(game.nav.id);room.giant=game.nav.colossal;
        room.minutes=room.giant?30:battlefields[room.map].frontier?20:10;
        room.hill=game.mode==MatchMode::Hill;
        strategyAction(CoopAdapter);
        return;
    }
    if(id==DuelCopy&&a.hosting&&a.wire){
        d.note=copyChallenge(window,"ABNER-LAN "+a.ip+" "+a.code)?
            "Invite copied. Share it privately with one player.":"Copy failed. Share the address and code manually.";
        return;
    }
    if(id==DuelPaste&&d.connecting&&!a.wire){
        string data,tag,ip,code,extra;
        if(readInviteText(window,data)){
            std::istringstream input(data);
            if(input>>tag>>ip>>code&&!(input>>extra)&&tag=="ABNER-LAN"&&ip.size()<=15&&
               ip.find_first_not_of("0123456789.")==string::npos&&code.size()==8&&
               code.find_first_not_of("0123456789")==string::npos){
                d.address=ip;d.code=code;d.editCode=true;d.note="Invite filled in. Press Enter to join.";return;
            }
        }
        d.note="Copy a complete Abner LAN invite or type the address and eight digits.";return;
    }
    if(room.configuring){
        if(id==DuelPrev||id==DuelNext){
            room.map=(room.map+mapCount+(id==DuelNext?1:-1))%mapCount;
            if(!battlefields[room.map].frontier)room.giant=false;
        }
        if(id==DuelMode)room.hill=!room.hill;
        if(id==DuelSize&&battlefields[room.map].frontier)room.giant=!room.giant;
        if(id==DuelTime)room.minutes=room.minutes==10?20:room.minutes==20?30:room.minutes==30?40:10;
        if(id==DuelSky)room.sky=(room.sky+1)%(cycling+1);
        if(id==DuelLight)room.light=(room.light+1)%(cycling+1);
        if(id!=DuelHost)return;
        Partner host;
        if(!host.open(true,d.address,"",true)){
            d.note="Could not host here. Change network or close an existing room and retry.";return;
        }
        RoomState setup=room;
        setup.remember(game);setup.configuring=false;setup.duel=true;
        game.nav.load(MapId(setup.map),1,setup.giant);
        game.lineup(0);game.stationary=true;game.difficulty=Difficulty::Medium;
        game.bots[0]=game.bots[1]=false;
        auto rules=setup.rules();
        reset(setup.mode(),false,&rules);
        game.configureDuel();
        game.career.setClimate(setup.sky,setup.light);
        d.room=setup;d.ally=std::move(host);
        studioRestore(true);roomFocus();
        return;
    }
    if(!d.commanding())return;
    if(id==DuelExit){
        if(game.winner>=0){roomExit();return;}
        room.leave=true;d.box=d.pan=false;return;
    }
    if(id==DuelBack){room.leave=false;return;}
    if(id==DuelReady&&room.duel&&a.joined&&!a.live()&&!room.leave){
        a.setReady(!a.ready[a.seat()]);return;
    }
    if(roomBlocked())return;
    switch(id){
    case DuelHQ:roomSelect(HQ);break;
    case DuelEngineer:roomSelect(Engineer);break;
    case DuelHide:room.compact=!room.compact;break;
    case DuelStop:roomOrder(3);break;
    case DuelUpgrade:roomOrder(4);break;
    case DuelCancel:roomOrder(5);break;
    case DuelPage:room.page=1-room.page;d.placing=-1;break;
    default:
        if(id>=CoopLoaded&&id<CoopLoaded+MeshCount)roomOrder(200+id-CoopLoaded);
        else if(id>=CoopPlace&&id<=CoopPlace+ShieldHub-Mine)d.placing=id-CoopPlace;
        else if(id>=CoopProduce&&id<CoopProduce+MeshCount)roomOrder(100+id-CoopProduce);
    }
}
void App::roomKey(int key){
    auto& d=strategy;auto& room=d.room;
    if(key==VK_ESCAPE){
        if(game.winner>=0||(room.duel&&!d.ally.live()&&!game.ticks)){roomExit();return;}
        if(d.placing>=0)d.placing=-1;
        else roomAction(room.leave?DuelBack:DuelExit);
        return;
    }
    if(room.leave)return;
    if(key==VK_RETURN&&game.winner<0&&room.duel&&!d.ally.live()){roomAction(DuelReady);return;}
    if(roomBlocked())return;
    if(key==VK_SPACE)roomAction(DuelHide);
    if(key=='M')v.toggleMap();
    if(key=='H')roomSelect(HQ);
    if(key=='E')roomSelect(Engineer);
    if(key=='X')roomOrder(3);
    if(key=='U')roomOrder(4);
    if(key==VK_BACK)roomOrder(5);
    if(key==VK_TAB){
        auto* unit=first();
        if(unit&&(unit->k==Engineer||(producer(unit->k)&&menuSlots(unit->k)>6)))roomAction(DuelPage);
    }
    if(key>='1'&&key<='6'){
        int i=room.page*6+key-'1';
        auto* unit=first();
        if(unit&&unit->k==Engineer&&i<=ShieldHub-Mine)d.placing=i;
        else if(unit&&producer(unit->k)&&i<menuSlots(unit->k)){
            auto order=menuOrder(unit->k,i);
            roomOrder((order.loaded?200:100)+order.kind);
        }
    }
}
void App::roomCamera(float seconds){
    auto& d=strategy;
    if(d.pan&&(d.moved||dist(d.anchor,mouse)>=5)){
        d.moved=true;V change=d.anchor-mouse;
        v.center+=(v.right*change.x+perp(v.right)*(change.z/v.pitch))*(1.f/v.scale());
        d.anchor=mouse;
    }
    if(!testing&&GetForegroundWindow()==window){
        float movement=min(230.f,v.span)*seconds*.65f;
        v.center+=(v.right*float(held('D')-held('A'))+perp(v.right)*float(held('S')-held('W')))*movement;
    }
    v.zoomStep(seconds);v.adjust();
}
void App::roomAdvance(float seconds){
    auto& d=strategy;auto& room=d.room;auto& a=d.ally;
    if(room.lastReply!=a.replies){
        room.lastReply=a.replies;room.feedbackTime=3;
    }
    room.feedbackTime=max(0.f,room.feedbackTime-seconds);
    room.markerTime=max(0.f,room.markerTime-seconds);
    // A confirmation dialog never pauses the other player's battle.
    if(room.duel&&a.hosting&&a.live()&&game.winner<0){
        int before=game.ticks;
        acc+=seconds;
        while(acc>=dt&&game.winner<0){game.step();acc-=dt;}
        if(game.winner>=0)a.publishResult(game);
        combatFeedback(before,NukeStage::Idle);
    }
    if(!testing){
        bool audible=sound&&GetForegroundWindow()==window&&!IsIconic(window);
        soundtrack.update(game.winner>=0,room.duel&&!a.live(),intensity,audible?prefs.music:0,audible?prefs.effects:0);
    }
    selected.erase(std::remove_if(selected.begin(),selected.end(),[&](int id){
        auto* unit=game.get(id);return !unit||!unit->active()||unit->side!=a.seat();
    }),selected.end());
    if(selected.empty()){d.placing=-1;room.page=0;}
    if(roomBlocked()){d.box=d.pan=false;return;}
    roomCamera(seconds);
}
