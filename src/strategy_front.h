// The command desk owns the transport and replays. No game object holds a
// connection. Disconnecting a guest leaves the host's normal battle intact.
void App::recordFrame(bool final){
    auto& d=strategy;auto& film=d.film;
    if((testing&&!isolatedSaves)||game.practice||school.active()||game.bots[0]||d.drill||d.custom()||film.limited)return;
    if(!final)film.sample(game);
    if(!final&&!film.frames.empty()&&!film.dirty&&game.ticks-film.end()<10*ticksPerSecond)return;
    if(!film.append(game,groups,profiles.active)){
        film.limited=true;notify("Recording stopped. The previous complete film is safe.");return;
    }
    if(final&&!film.save(profiles.active))notify("Could not save this film. Check available space.");
}

void App::studioRestore(bool reframe){
    menu=v.intro=paused=help=build=false;
    ghost=-1;selected.clear();strategy.panel=false;buttons.clear();drag=None;
    v.area=game.nav;r.terrainTime=-1;
    if(reframe){
        v.targetSpan=v.yaw=v.tilt=0;v.span=62;v.center=game.nav.home(0);
        v.savedCenter=v.center;v.savedSpan=v.span;
        r.bake(game);r.bakeMap(v.area);
    }
    v.adjust();
}
bool App::seekFilm(int target){
    auto& f=strategy.film;
    if(f.frames.empty())return false;
    target=clamp(target,f.first(),f.end());
    size_t index=std::upper_bound(f.frames.begin(),f.frames.end(),target,
        [](int tick,auto& frame){return tick<frame.tick;})-f.frames.begin()-1;
    const auto& k=f.frames[index];
    if(!strategy.watching||game.ticks>target||f.cursor!=index){
        if(!restoreFrame(game,k.bytes,&f.baseline)||game.ticks!=k.tick||(!game.ticks&&game.winner>=0))return false;
        f.cursor=index;
        for(int i=0;i<10;++i)groups[i]=k.groups[i];
        r.terrainTime=-1;
    }
    // Replay full 20 Hz combat from the closest frame. Frames are taken
    // after input, before the next step, so scrubbing includes orders too.
    while(game.ticks<target&&game.winner<0){game.step();fieldOfficer();}
    return game.ticks==target;
}

void App::studioPlace(V p){
    auto& d=strategy;
    if(d.undo.size()>=80){d.note="80 placements. Undo a placement first.";return;}
    if(d.brush<0){
        int choice=-1;float nearest=1.e9f;
        for(int i=0;i<int(game.beacons.size());++i){
            float delta=sq(game.beacons[i].p-p);
            if(delta<nearest){nearest=delta;choice=i;}
        }
        if(choice<0||d.stages.size()>=6||(!d.stages.empty()&&choice==d.stages.back())){
            d.note="Choose a different objective. Up to six stages.";return;
        }
        d.stages.push_back(choice);d.undo.emplace_back();
        d.note="Objective added. Hold it for 20 seconds before advancing.";return;
    }
    auto kind=StrategicDesk::brushes[d.brush];
    V point=game.nav.snap(p,spec[kind].domain);
    if(dist(point,p)>5){d.note="Choose terrain this force can cross.";return;}
    for(auto& e:game.all)if(dist(point,e.p)<e.type().size+spec[kind].size+.8f){
        d.note="Leave space around the existing unit or building.";return;
    }
    auto snapshot=battleFrame(game);
    if(snapshot.empty()){d.note="Cannot add another object here.";return;}
    d.undo.push_back(std::move(snapshot));
    auto& u=game.add(d.side,kind,point);
    game.clearGround(u);game.economy();game.scan();
    d.note=string(u.title())+" deployed. Right-drag to pan.";
}
void App::strategyAction(int id){
    auto& d=strategy;auto& f=d.film;auto& a=d.ally;int profileId=profiles.active;
    buttons.clear();drag=None;
    if((id>=DuelSetup&&id<=DuelPage)||(id>=RoomFormat&&id<=RoomRivals)||(d.commanding()&&id>=CoopProduce)){
        roomAction(id);return;
    }
    if(id==StrategyOpen){
        d.panel=true;d.connecting=false;d.note.clear();return;
    }
    if(id==StrategyClose){
        if(d.room.configuring){d.room.configuring=false;d.note.clear();return;}
        if(d.connecting){d.connecting=false;a.close("");d.note.clear();d.code.clear();d.address.clear();return;}
        d.panel=false;return;
    }
    if(id==FilmHome){
        roomExit();return;
    }
    if(id==CoopAdapter){
        auto ips=Partner::adapters();
        if(ips.empty()){d.note="No private IPv4 interface.";return;}
        d.adapter=d.address.empty()?0:(d.adapter+1)%int(ips.size());d.address=ips[d.adapter];return;
    }
    if(id==CoopHost){
        if(menu||game.winner>=0||game.practice||d.drill)return;
        if(d.address.empty())strategyAction(CoopAdapter);
        if(!a.open(true,d.address,""))d.note=a.notice;
        else d.note="Share this private address and invite only with a trusted teammate.";
        return;
    }
    if(id==CoopStop){a.close("");d.note="Room closed. Your army stays under your control.";return;}
    if(id==CoopJoin&&menu&&!a.wire){
        d.panel=true;d.room.configuring=false;
        d.address.clear();d.code.clear();d.connecting=true;d.editCode=false;d.note.clear();return;
    }
    if(id==CoopAddress||id==CoopCode){d.editCode=id==CoopCode;return;}
    if(id==CoopStart&&d.connecting&&!a.wire){
        d.room.remember(game);
        if(!a.open(false,d.address,d.code))d.note="Check the private address and eight-digit code.";
        else d.note="Connecting to "+d.address;
        return;
    }
    if(id==CoopLeave){strategyAction(FilmHome);return;}
    if(id==FilmPlay){
        BattleFilm loaded;
        if(!loaded.read(profileId)){d.note="Finish a battle on this profile and build to record a film.";return;}
        f=std::move(loaded);
        if(!seekFilm(f.first())){d.note="Recording unreadable. Career saves are unchanged.";return;}
        resetControls();d.watching=true;f.play=true;profile.checked=true;acc=0;
        studioRestore(true);return;
    }
    if(id==StudioSlot){d.slot=d.slot%3+1;return;}
    if(id==StudioLoad){
        BattleFilm loaded;string meta;
        if(!loaded.read(profileId,d.slot,&meta)){d.note="No compatible operation in this slot.";return;}
        Game restored;
        if(!restoreFrame(restored,loaded.frames[0].bytes)||restored.ticks||restored.winner>=0){
            d.note="Invalid scenario.";return;
        }
        std::istringstream input(meta);int stage;vector<int> route;
        while(input>>stage){
            if(stage<0||stage>=int(restored.beacons.size())||route.size()>=6){d.note="Invalid objective.";return;}
            route.push_back(stage);
        }
        resetControls();game=std::move(restored);d.stages=std::move(route);d.editing=true;
        d.note="Edit the deployment or start the operation.";studioRestore(true);r.observer=-1;return;
    }
    if(id==StudioCreate){
        reset(game.mode);game.career.setClimate(skies,daylight);
        if(game.nav.colossal&&convoyNext)game.convoy.start();
        d.editing=true;d.note="Pick a force and click terrain. Wheel zooms. Right-drag pans.";
        studioRestore(true);r.observer=-1;return;
    }
    if(d.watching){
        int to=game.ticks;
        if(id==FilmPause){f.play=!f.play&&to<f.end();return;}
        if(id==FilmFaster){f.rate=f.rate>=8?1:f.rate*2;return;}
        if(id==FilmSide){f.side=f.side+1==game.players?-1:f.side+1;r.observer=f.side;return;}
        if(id==FilmReport){f.report=!f.report;return;}
        if(id==FilmHeat){f.heat=!f.heat;return;}
        if(id==FilmPrev)to-=15*ticksPerSecond;
        else if(id==FilmNext)to+=15*ticksPerSecond;
        else if(id==FilmNextLoss){
            int previous=f.frames[f.cursor].losses;
            for(auto& k:f.frames)if(k.tick>to&&k.losses>previous){to=k.tick;break;}
        }else if(id==FilmTrack){
            to=f.first()+int((f.end()-f.first())*clamp((mouse.x-38)/(v.w-76),0.f,1.f));
        }else if(id==FilmFork){
            if(game.winner>=0){d.note="Seek to an earlier point before taking command.";return;}
            d.watching=false;d.drill=true;r.observer=0;f={};reward={};logged=false;checkpointId=0;acc=0;
            impactReplay=0;speed=1;sharing={};timeline={};profile.checked=true;
            notify("Practice branch. No XP, career progress or autosaves.");return;
        }else return;
        f.play=false;f.elapsed=0;
        d.note=seekFilm(to)?"":"Cannot restore this moment.";
        return;
    }
    if(d.editing){
        if(id>=StudioBrush&&id<StudioBrush+int(std::size(d.brushes)))d.brush=id-StudioBrush;
        if(id==StudioStages){d.brush=-1;d.note="Click outposts in order. Each must be held for 20 seconds.";}
        if(id==StudioSide)d.side=1-d.side;
        if(id==StudioUndo&&d.undo.empty()&&!d.stages.empty()){
            d.stages.pop_back();d.note="Last objective removed.";
        }else if(id==StudioUndo&&!d.undo.empty()){
            if(d.undo.back().empty()){if(!d.stages.empty())d.stages.pop_back();}
            else if(!restoreFrame(game,d.undo.back())){d.note="Could not undo.";return;}
            d.undo.pop_back();d.note="Last placement undone.";r.terrainTime=-1;
        }
        if(id==StudioTools)d.tools=!d.tools;
        if(id==StudioMastery){
            d.kit=(d.kit+1)%8;
            d.note=d.kit?string(d.branches[d.kit])+"   /   Train "+spec[d.focus[d.kit]].name+" units in Career to improve this deployment.":"Use standard starting forces.";
        }
        if(id==StudioPreset){
            d.stages.clear();
            d.undo.erase(std::remove(d.undo.begin(),d.undo.end(),string{}),d.undo.end());
            vector<std::pair<float,int>> order;
            for(int i=0;i<int(game.beacons.size());++i)order.emplace_back(dist(game.nav.home(0),game.beacons[i].p),i);
            std::sort(order.begin(),order.end());
            for(size_t i:{size_t(0),order.size()/2,order.size()-1})if(d.stages.empty()||d.stages.back()!=order[i].second)d.stages.push_back(order[i].second);
            d.note="Breakthrough. Secure home, push through center and hold the far post.";
        }
        if(id==StudioSave){
            string meta;for(int i:d.stages)meta+=std::to_string(i)+" ";
            BattleFilm scenario;
            bool ok=scenario.append(game,groups,profileId)&&scenario.save(profileId,d.slot,meta);
            d.note=ok?"Deployment and objectives saved. Select a mastery on each run.":"Could not save this operation.";
        }
        if(id==StudioStart){
            int rank=d.rank(commander(),d.kit);
            if(d.kit){
                V home=game.nav.home(0);
                for(int i=0;i<(rank>=10?3:rank>=5?2:1);++i){
                    auto k=d.packs[d.kit][i];
                    V pos=spec[k].domain==Sea?game.harbor[0]:home;
                    game.add(0,k,pos+V{float(i-1)*4,-7});
                }
            }
            d.editing=false;d.drill=true;r.observer=0;d.undo.clear();
            checkpointId=0;profile.checked=true;
            game.economy();game.scan();v.focus(game.nav.home(0));
            notify("Custom operation. No XP or career saves.");
        }
        return;
    }
}

bool App::studioKey(int key){
    auto& d=strategy;
    if(d.panel){
        if(key==VK_ESCAPE)strategyAction(StrategyClose);
        else if(d.room.configuring){
            if(key==VK_LEFT||key==VK_RIGHT)roomAction(key==VK_LEFT?DuelPrev:DuelNext);
            if(key>='1'&&key<='4')roomAction(RoomFormat+key-'1');
            if(key==VK_RETURN)roomAction(DuelHost);
        }
        else if(d.connecting&&!d.ally.wire){
            if(key=='V'&&held(VK_CONTROL)){roomAction(DuelPaste);return true;}
            if(key==VK_TAB)d.editCode=!d.editCode;
            else if(key==VK_RETURN)strategyAction(CoopStart);
            else{
                auto& field=d.editCode?d.code:d.address;
                if(key==VK_BACK&&!field.empty())field.pop_back();
                if(key>=VK_NUMPAD0&&key<=VK_NUMPAD9)key='0'+key-VK_NUMPAD0;
                if(field.size()<(d.editCode?8u:15u)){
                    if(key>='0'&&key<='9')field+=char(key);
                    if(!d.editCode&&(key==VK_OEM_PERIOD||key==VK_DECIMAL))field+='.';
                }
            }
        }
        return true;
    }
    if(d.commanding()){roomKey(key);return true;}
    if(d.custom()){
        if(key==VK_ESCAPE&&d.placing>=0){d.placing=-1;return true;}
        if(key==VK_ESCAPE)strategyAction(FilmHome);
        else if(key=='M')v.toggleMap();
        else if(key=='H')v.focus(game.nav.home(0));
        else if(d.watching){
            if(key==VK_SPACE)strategyAction(FilmPause);
            if(key==VK_LEFT)strategyAction(FilmPrev);
            if(key==VK_RIGHT)strategyAction(FilmNext);
            if(key=='V')strategyAction(FilmSide);
        }
        return true;
    }
    if(key!=VK_F2||link.open||school.active()||game.practice||options||profile.open||sharing.open||
       browsing||conditions||help||regiments||passengers.open()||directives.open||diplomacy.open||
       crewPanel||logistics||maps.open()||worksOpen||spacePanel.open||confirm||combined||showArmy)return false;
    if(menu?(page==FrontPage::Title||held(VK_CONTROL)):held(VK_CONTROL)){
        strategyAction(StrategyOpen);return true;
    }
    return false;
}
bool App::studioMouse(int button,bool released){
    auto& d=strategy;
    if(!d.panel&&!d.custom())return false;
    if(!released){
        if(button==1)for(auto b:buttons)if(b.rect.has(mouse)){
            if(b.id>=7100&&b.id<7400){d.panel=false;paused=false;action(b.id);}
            else strategyAction(b.id);
            return true;
        }
        if(d.panel||(d.commanding()&&roomBlocked()))return true;
        if(button==1&&d.commanding()&&(mouse.z<60||(!d.room.compact&&mouse.z>v.h-
            (d.ally.spectator()?60.f:first()&&(first()->k==Engineer||producer(first()->k))?122.f:84.f))))return true;
        if(button==2&&d.placing>=0){d.placing=-1;return true;}
        d.moved=false;d.anchor=mouse;d.pan=button==2;d.box=button==1;
        return true;
    }
    bool tap=!d.moved&&dist(d.anchor,mouse)<5;
    bool left=d.box&&button==1,right=d.pan&&button==2;
    d.box=d.pan=false;
    if(d.panel||(!left&&!right))return true;
    V p=game.nav.bounds(v.world(mouse),1.6f);
    if(d.editing&&left){studioPlace(p);return true;}
    if(!d.commanding()||roomBlocked())return true;
    if(d.ally.spectator()){
        if(left&&tap){
            float best=24;
            d.room.following=0;
            for(auto& unit:game.all)if(unit.active()){
                float delta=dist(mouse,v.screen(unit.p,game.nav.height(unit.p)+airY(unit.k)));
                if(delta<best){best=delta;d.room.following=unit.id;p=unit.p;}
            }
            v.focus(p);
        }
        return true;
    }
    if(left&&d.placing>=0){
        roomOrder(10+d.placing,p);
        if(!held(VK_SHIFT))d.placing=-1;
        return true;
    }
    int seat=d.ally.seat();
    Entity* hit=nullptr;
    float best=25.f;
    if(left){selected.clear();d.room.page=0;}
    for(auto& u:game.all)if(u.active()&&(u.side==seat||game.seen(u,seat)==2)){
        auto at=v.screen(u.p,game.nav.height(u.p)+airY(u.k));
        float delta=dist(mouse,at);
        if(tap&&delta<best){hit=&u;best=delta;}
        if(left&&!tap&&u.side==seat&&u.mobile()&&selected.size()<128&&
            (at.x-mouse.x)*(at.x-d.anchor.x)<=0&&(at.z-mouse.z)*(at.z-d.anchor.z)<=0)selected.push_back(u.id);
    }
    if(left&&tap&&hit&&hit->side==seat)selected.push_back(hit->id);
    if(right&&tap)roomOrder(held('P')?1:held(VK_CONTROL)?2:0,p,hit&&!chosen(hit->id)?hit->id:0);
    return true;
}
bool App::advanceStrategy(float seconds){
    auto& d=strategy;auto& a=d.ally;
    if(a.wire){
        bool guest=!a.hosting,was=a.received;
        auto previous=a.issued;
        a.pump(game,seconds);
        if(!guest&&a.issued!=previous)d.film.dirty=true;
        if(guest){
            if(!a.wire){
                string why=a.notice,ip=d.address,code=d.code;
                bool rejoin=d.guest&&game.winner<0;
                if(d.guest&&game.winner>=0){
                    // Keep the final result visible if the host leaves first.
                    a.duel=d.room.duel;return true;
                }
                if(d.room.restore)roomExit();
                d.address=ip;d.code=code;d.panel=d.connecting=true;
                d.note=why+(rejoin?" Press Enter to rejoin the same room.":"");return true;
            }
            if(a.received&&!was){
                d.guest=true;d.connecting=false;d.room.duel=a.duel;d.note.clear();
                resetControls();planner={};studioRestore(true);roomFocus();
            }
        }
    }
    if(d.panel)return true;
    if(!d.custom())return false;
    clock+=seconds;
    if(d.commanding()){roomAdvance(seconds);return true;}
    roomCamera(seconds);
    auto& f=d.film;
    if(d.watching&&f.play){
        f.elapsed+=seconds*f.rate;
        int steps=int(f.elapsed/dt);
        if(steps){
            f.elapsed-=steps*dt;
            if(!seekFilm(game.ticks+steps)){f.play=false;d.note="Playback paused at unreadable frame.";}
            if(game.ticks>=f.end())f.play=false;
        }
    }
    return true;
}
