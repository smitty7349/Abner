// Session state stays separate from saved opening profiles and authored operations.
void App::storeCareer(){
    if(!testing||isolatedSaves)careerError[profiles.active]=!commander().save(profiles.active);
}
void App::recordMatch(){
    if(game.ticks<=0)return;
    auto& c=commander();
    if(!game.career.enabled&&!game.voyage.active()&&!game.practice)
        timeline.challengeCode=Challenge::from(game).encode();
    reward=c.finish(game,std::move(timeline),calendarDay());
    if(checkpointId)c.retire(checkpointId);
    storeCareer();
    if(checkpointId&&!careerError[profiles.active]){
        auto slot=profiles.active;
        if(!testing||isolatedSaves){
            for(int i=0;i<saveBanks;++i)if(shelves[slot][i].key==checkpointId){
                clearCheckpoint(slot,i);shelves[slot][i]={};
            }
            scanSaves(slot);
        }
    }
}
void App::deployCareer(bool world){
    auto& c=commander();auto& d=c.world;
    if(world&&!d.playable(province))return;
    skirmish={game.nav.id,game.mode,game.difficulty,game.players,game.stationary,game.nav.colossal,game.teams,game.eight};
    if(world){
        game.nav.load(MapId(province),d.seed(province));game.teams=false;game.players=d.sides(province);game.stationary=false;
    }else game.nav.load(skirmish.map,seed,skirmish.colossal);
    game.difficulty=challenge;
    if(world){auto rules=d.rules(province);reset(d.mode(province),false,&rules);}
    else reset(skirmish.mode);
    c.deploy(game);game.career.setClimate(skies,daylight);game.career.rival=rival;
    if(world)d.apply(game,province);
    r.bake(game);r.bakeMap(v.area);
    v.center=game.nav.home(0)+V{1,-2};v.span=48;
    menu=v.intro=false;v.adjust();fromTitle=false;
    selected={game.find(0,HQ)->id};
    if(openingSettings().autoStart)startProfile();
    timeline.sample(game);
    message="Gather rocks for upgrades and trees for faster training. Select engineers and press J for tasks.";
    if(c.faction){
        const auto& f=factions[c.faction];
        message=string(f.leader)+"   /   "+f.title+" starts veteran. "+f.benefit+".";
    }
    if(world&&(!d.veterans.empty()||!d.bases[province].empty())){
        int crew=0,sites=0;
        for(auto& e:game.all)if(!e.side){
            if(e.merit)++crew;
            for(auto& b:d.bases[province])if(e.k==b.kind&&dist(e.p,b.p)<.1f)++sites;
        }
        message=string(d.name())+"   /   Veterans deployed "+std::to_string(crew)+"   /   Garrison sites "+std::to_string(sites);
    }
    notice=9;audio(Soundtrack::Deploy);
}
void App::leaveCareer(){
    bool world=game.career.province>=0;
    game.nav.load(skirmish.map,0,skirmish.colossal);game.players=skirmish.players;game.teams=skirmish.teams;game.eight=skirmish.eight;
    game.difficulty=skirmish.difficulty;game.stationary=skirmish.stationary;
    reset(skirmish.mode);r.bake(game);r.bakeMap(v.area);
    page=world?FrontPage::Conquest:FrontPage::Career;
    if(world)careerAction(ConquestScreen);else if(seed)r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));
    careerTab=0;buttons.clear();
}
void App::openRecord(int index){
    auto& h=commander().history;
    if(index<0||index>=int(h.size()))return;
    recordIndex=index;frame=0;playing=false;replayTime=0;
    r.bakeMap(Landscape(MapId(h[index].map),h[index].seed,h[index].colossal));
}
void App::careerAction(int id){
    auto& c=commander();auto& d=c.world;
    careerNote.clear();
    if(editingSeed&&id!=SeedInput)r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));
    if(id!=SeedInput)editingSeed=false;
    if(id!=ConfirmWorld)confirm=0;
    if((id>=ArmyPanel&&id<ArmyMetric+5)||(id>=ArmySide&&id<ArmySide+maxSides)){
        if(id==ArmyPanel){
            if(!menu)recordIndex=0;
            if(recordIndex<0||recordIndex>=int(c.history.size())||!c.history[recordIndex].measured)return;
            showArmy=!showArmy;playing=false;trends=false;armySide=armyMetric=0;
        }else if(id==ArmyTrends){
            if(armyMetric==4)armyMetric=0;
            trends=!trends;
        }else if(id>=ArmySide)armySide=id-ArmySide;
        else if(id>=ArmyMetric&&id<ArmyMetric+5){
            if(id==ArmyMetric+4&&(recordIndex<0||recordIndex>=int(c.history.size())||!c.history[recordIndex].economy))return;
            armyMetric=id-ArmyMetric;trends=false;
        }
        buttons.clear();return;
    }
    if(crewPanel&&id>=NearestLess&&id<=NearestSend){
        int n=int(game.beacons.size());
        nearestPosts=min(n,nearestPosts);
        if(id==NearestSend){
            message=assignCrew(game,selected,Engineer,1,crewAppend||held(VK_SHIFT),crewSites,nearestPosts);
            notice=6;crewPanel=false;
        }else nearestPosts=clamp(nearestPosts+(id==NearestMore?1:-1),1,n);
        return;
    }
    if(id>=CrewSite&&id<=CrewAll&&crewPanel){
        if(id==CrewAll)crewSites=0;
        else if(id-CrewSite<int(game.beacons.size()))crewSites^=1<<(id-CrewSite);
        return;
    }
    if(id>=CrewMenu&&id<=CrewExtractAll){
        if(id==CrewClose){crewPanel=false;return;}
        if(menu||game.winner>=0||paused)return;
        if(id==CrewMenu){
            bool any=false;
            for(int n:selected)if(auto* e=game.get(n);e&&e->k==Engineer&&e->up()&&!e->side)any=true;
            if(!any){notify("Select at least one Hover engineer.");return;}
            planner={};build=idleOpen=queueMode=false;ghost=-1;
            crewPanel=!crewPanel;crewSites=0;return;
        }
        if(id==CrewFewer||id==CrewMore)crewSize=clamp(crewSize+(id==CrewMore?1:-1)*(held(VK_SHIFT)?5:1),1,50);
        else if(id==CrewAppend)crewAppend=!crewAppend;
        else{
            int quantity=id==CrewExtractAll?allExtractors:crewSize;
            message=assignCrew(game,selected,id==CrewCapture?Engineer:id==CrewPower?Power:Mine,quantity,crewAppend||held(VK_SHIFT),crewSites);
            notice=6;crewPanel=false;
        }
        return;
    }
    auto selectProvince=[&](int i){
        province=i;
        if(d.planet)r.bakeMap(Landscape(MapId(i),d.seed(i)));
    };
    if(id>=ProvinceChoice&&id<ProvinceChoice+mapCount){selectProvince(id-ProvinceChoice);return;}
    if(id>=FactionPick&&id<=FactionPick+factionCount){
        c.faction=id-FactionPick;storeCareer();return;
    }
    if(id>=PathPick&&id<=PathPick+2){
        if(c.choosePath(id-PathPick))storeCareer();
        else careerNote="Finish a battle of at least one minute with this leader to unlock a second specialty.";
        return;
    }
    if(id>=TourTitle&&id<TourTitle+3){
        if(c.ribbons[id-TourTitle]){c.serviceTitle=id-TourTitle+1;c.title=0;storeCareer();}
        return;
    }
    if(id>=CareerTab&&id<CareerTab+7){
        if(careerTab==4)r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));
        careerTab=id-CareerTab;playing=false;c.refresh(calendarDay());
        if(careerTab==4)openRecord(0);
        return;
    }
    if(id>=PastBattle&&id<PastBattle+10){openRecord(id-PastBattle);return;}
    if(id>=SkillChoice&&id<RefundSkill+5){
        int branch=(id-SkillChoice)%5;
        bool refund=id>=RefundSkill;
        if(!c.adjustSkill(branch,(refund?-1:1)*(held(VK_SHIFT)?5:1))){
            careerNote=refund?"No points to refund.":c.skills[branch]==careerSkillLimit?
                "Branch complete.":"Earn a level or refund another point.";
            return;
        }
        storeCareer();return;
    }
    switch(id){
    case CareerScreen:
        if(page!=FrontPage::Conquest)challenge=game.difficulty;
        c.refresh(calendarDay());r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));page=FrontPage::Career;careerTab=0;eliteNext=false;
        break;
    case CareerStart:deployCareer(false);break;
    case ConquestScreen:selectProvince(d.next());page=FrontPage::Conquest;break;
    case PlanetNext:c.visit((d.planet+1)%planetCount);selectProvince(d.next());storeCareer();break;
    case OrderShipment:
        if(d.buyShipment()){storeCareer();careerNote="Shipment ready for the next battle.";}
        else if(!d.shipment)careerNote="You need 6 credits for a shipment.";
        break;
    case MakeTruce:
        if(d.makeTruce()){selectProvince(d.next());storeCareer();careerNote="Truce secured. Your frontier is safe this turn.";}
        else if(d.threat>=0)careerNote="You need 12 credits for a truce.";
        break;
    case WorldStart:deployCareer(true);break;
    case WorldReset:if(d.complete())confirm=ConfirmWorld;break;
    case ConfirmWorld:
        if(confirm==id&&d.complete()){d=Dominion(d.planet);selectProvince(d.next());storeCareer();}
        confirm=0;break;
    case EliteStart:
        if(c.unlocked(30)){frontAction(CampaignScreen);eliteNext=true;challenge=Difficulty::Hard;}
        break;
    case CycleRival:rival=(rival+1)%4;break;
    case SeedInput:editingSeed=true;break;
    case CycleSeed:seed=int((GetTickCount64()+seed*48271ULL)%999999)+1;r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));break;
    case ClearSeed:seed=0;r.bakeMap(v.area);break;
    case CycleMode:if(!game.nav.frontier()){reset(MatchMode((int(game.mode)+1)%5));r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));}break;
    case CyclePlayers:if(game.nav.frontier()){
        game.lineup((game.lineup()+1)%(game.nav.colossal?7:4));
        reset(game.mode);r.bakeScenery(game);}break;
    case ServiceRank:c.serviceTitle=c.title=0;storeCareer();break;
    case ResetSkills:c.skills={};storeCareer();break;
    case NextPaint:c.paint=(c.paint+1)%c.colors();storeCareer();break;
    case NextSkin:c.skin=(c.skin+1)%(c.unlocked(25)?4:c.unlocked(15)?3:c.unlocked(5)?2:1);storeCareer();break;
    case NextGift:c.gift=(c.gift+1)%5;storeCareer();break;
    case NextTitle:
        c.serviceTitle=0;
        do{c.title=(c.title+1)%(medalCount+1);}while(c.title&&!(c.medals&(1<<(c.title-1))));
        storeCareer();break;
    case BackFrame:case NextFrame:case PlayRecord:
        if(recordIndex<int(c.history.size())){
            int end=int(c.history[recordIndex].frames.size())-1;
            if(id==PlayRecord){if(frame==end)frame=0;playing=!playing;replayTime=0;}
            else{playing=false;frame=clamp(frame+(id==BackFrame?-1:1),0,end);}
        }
        break;
    case CareerReport:report=!report;break;
    case SaveRun:suspendBattle();break;
    case ResumeRun:resumeBattle();break;
    }
}
void App::careerKey(int code){
    if(confirm){if(code==VK_ESCAPE)confirm=0;return;}
    if(page==FrontPage::Conquest){
        if(code==VK_ESCAPE){action(CareerScreen);return;}
        if(code==VK_RETURN){action(WorldStart);return;}
        if(code=='P'){action(PlanetNext);return;}
        if(code=='S'){action(OrderShipment);return;}
        if(code=='T'){action(MakeTruce);return;}
        int step=Dominion::neighbor(province,(code==VK_RIGHT)-(code==VK_LEFT),(code==VK_DOWN)-(code==VK_UP));
        if(step>=0&&step!=province)action(ProvinceChoice+step);
        return;
    }
    if(editingSeed){
        int key=code>=VK_NUMPAD0&&code<=VK_NUMPAD9?code-VK_NUMPAD0:code-'0';
        if(key>=0&&key<=9){if(seed<100000)seed=seed*10+key;}
        else if(code==VK_BACK)seed/=10;else{editingSeed=false;r.bakeMap(Landscape(game.nav.id,seed,game.nav.colossal));}
        return;
    }
    if(code==VK_ESCAPE)action(TitleScreen);
    else if(code==VK_TAB)action(CareerTab+(careerTab+(held(VK_SHIFT)?6:1))%7);
    else if(code=='F')action(CareerTab+5);
    else if(code=='T')action(CareerTab+6);
    else if(code=='C')action(ConquestScreen);
    else if(careerTab==5){
        if(code>='0'&&code<='5')action(FactionPick+code-'0');
        else if(code=='Q'||code=='W')action(PathPick+(code=='Q'?1:2));
        else if(code==VK_RETURN)action(CareerTab);
    }
    else if(code=='M'&&!careerTab)action(BrowseMaps);
    else if(code=='X'&&!careerTab)action(ColossalMap);
    else if(code==VK_RETURN&&!careerTab)action(CareerStart);
    else if(careerTab==4){
        if(code==VK_SPACE)action(PlayRecord);
        if(code==VK_LEFT||code==VK_RIGHT)action(code==VK_LEFT?BackFrame:NextFrame);
    }
}
// A match keeps its identity across manual and rotating saves. Finishing one
// match retires only its records, including older autosaves of the same run.
void App::scanSaves(int slot){
    if(testing&&!isolatedSaves)return;
    available[slot]=false;
    for(int i=0;i<saveBanks;++i){
        auto& card=shelves[slot][i];card={};
        auto g=std::make_unique<Game>();string data;
        if(!loadCheckpoint(*g,slot,data,i))continue;
        std::istringstream in(data);
        string magic;bool big=false,paired=false,eight=false;long long stamp=0,key;
        if(!(in>>magic)||(magic=="SESSION3"&&!(in>>stamp))||
           ((magic=="SESSION2"||magic=="SESSION3")&&!(in>>big>>paired>>eight))||
           (magic!="SESSION1"&&magic!="SESSION2"&&magic!="SESSION3")||
           !(in>>key)||careers[slot].finishedSave(key))continue;
        card={key,stamp?stamp:key,g->ticks/ticksPerSecond,g->nav.name()};
        available[slot]=true;
    }
}
void App::saveAction(int id){
    if(id==CloseSaves){browsing=false;buttons.clear();return;}
    if(id==BrowseSaves){
        if((!menu&&(!paused||game.practice||game.bots[0]||school.active()))||(menu&&page!=FrontPage::Title))return;
        scanSaves(profiles.active);browsing=true;overwrite=-1;careerNote.clear();buttons.clear();return;
    }
    int bank=id-ChooseSave;
    if(!browsing||bank<0||bank>=saveBanks)return;
    auto& card=shelves[profiles.active][bank];
    if(menu){
        if(card.key)resumeBattle(bank);
        return;
    }
    if(bank>=manualBanks)return;
    if(card.key&&card.key!=checkpointId&&overwrite!=bank){
        overwrite=bank;careerNote="Choose slot "+std::to_string(bank+1)+" again to replace this battle.";return;
    }
    suspendBattle(bank);
}
void App::suspendBattle(int bank,bool automatic){
    if(strategy.drill||strategy.custom()){careerNote="Unranked session. Career saves are unchanged.";return;}
    if(game.winner>=0||menu||(!automatic&&!paused)||game.practice||game.bots[0]||school.active()||(testing&&!isolatedSaves))return;
    auto& cards=shelves[profiles.active];
    if(automatic){
        bank=manualBanks;
        for(int i=bank+1;i<saveBanks;++i)if(cards[i].written<cards[bank].written)bank=i;
    }else if(bank<0){
        for(int i=0;i<manualBanks;++i)if(checkpointId&&cards[i].key==checkpointId&&
            (bank<0||cards[i].written>cards[bank].written))bank=i;
        for(int i=0;bank<0&&i<manualBanks;++i)if(!cards[i].key)bank=i;
        if(bank<0){saveAction(BrowseSaves);return;}
    }
    Setup restore=(game.career.enabled||game.voyage.active())?skirmish:
        Setup{game.nav.id,game.mode,game.difficulty,game.players,game.stationary,game.nav.colossal,game.teams,game.eight};
    long long written=std::chrono::system_clock::now().time_since_epoch().count();
    long long key=checkpointId?checkpointId:written;
    std::ostringstream out;
    out<<"SESSION3 "<<written<<' '<<restore.colossal<<' '<<restore.teams<<' '<<restore.eight<<' '<<key<<' '<<commander().world.turns<<' '<<int(restore.map)<<' '<<int(restore.mode)
       <<' '<<int(restore.difficulty)<<' '<<restore.players<<' '<<restore.stationary<<' '
       <<v.center.x<<' '<<v.center.z<<' '<<v.span<<' '<<v.yaw<<' '<<v.tilt<<' '<<speed<<'\n';
    auto group=[&](const vector<int>& ids){out<<ids.size();for(int n:ids)out<<' '<<n;out<<'\n';};
    group(selected);for(auto& ids:groups)group(ids);
    timeline.sample(game,true);timeline.write(out);
    if(sharing.active)out<<"CHALLENGE\n";
    if(out&&saveCheckpoint(game,profiles.active,out.str(),bank)){
        available[profiles.active]=true;checkpointId=key;
        cards[bank]={key,written,game.ticks/ticksPerSecond,game.nav.name()};
        if(!automatic){
            careerNote="Saved in slot "+std::to_string(bank+1);browsing=false;buttons.clear();
        }
    }else if(automatic)notify("Autosave failed. Check local storage.");
    else careerNote="Save failed. Check local storage.";
}
void App::resumeBattle(int bank){
    if(bank<0){
        scanSaves(profiles.active);
        auto& cards=shelves[profiles.active];
        for(int i=0;i<saveBanks;++i)if(cards[i].key&&(bank<0||cards[i].written>cards[bank].written))bank=i;
    }
    if(bank<0){careerNote="No readable save. Open Saves to check the other slots.";return;}
    if((testing&&!isolatedSaves)||!menu||!hasSave())return;
    Game saved;string data;
    careerNote="Save unavailable or out of date.";
    if(!loadCheckpoint(saved,profiles.active,data,bank))return;
    std::istringstream in(data);
    string magic;long long key;int turn,map,mode,difficulty,players;bool fixed;
    V p;float span,yaw,tilt,pace;
    bool big=false,paired=false,eight=false;
    long long stamp=0;
    if(!(in>>magic)||(magic=="SESSION3"&&!(in>>stamp))||
        ((magic=="SESSION2"||magic=="SESSION3")&&!(in>>big>>paired>>eight)))return;
    if(!(in>>key>>turn>>map>>mode>>difficulty>>players>>fixed>>p.x>>p.z>>span>>yaw>>tilt>>pace)
       ||(magic!="SESSION1"&&magic!="SESSION2"&&magic!="SESSION3")||commander().finishedSave(key)||map<0||map>=mapCount||mode<0||mode>5||
       difficulty<0||difficulty>2||players<2||players>(eight?8:4)||(eight&&(!big||(paired?(players!=2&&players!=4):players!=8)))||!(span>0&&span<20000&&fabsf(yaw)<100000&&fabsf(tilt)<10&&
       fabsf(p.x)<10000&&fabsf(p.z)<10000&&pace>=.25f&&pace<=10))return;
    auto& c=saved.career;
    if(c.province>=0){
        const auto* d=commander().planetState(c.planet);
        if(!d||turn!=d->turns||!d->playable(c.province)||c.province!=int(saved.nav.id)||
            d->seed(c.province)!=saved.nav.seed)return;
    }
    vector<int> ids[11];
    for(auto& set:ids){
        int size;if(!(in>>size)||size<0||size>100000)return;
        for(int i=0;i<size;++i){
            int n;if(!(in>>n))return;
            if(auto* e=saved.get(n);e&&!e->side)set.push_back(n);
        }
    }
    Journal log;
    if(!log.read(in)||log.map!=int(saved.nav.id)||log.seed!=saved.nav.seed||log.mode!=int(saved.mode)||
        log.players!=saved.players||log.frames.back().ticks!=saved.ticks)return;
    string marker;
    bool shared=magic=="SESSION3"&&(in>>std::setw(12)>>marker)&&marker=="CHALLENGE"&&
        !saved.voyage.active()&&!saved.career.enabled;
    reset(game.mode);
    if(shared){sharing.active=true;profile.checked=true;}
    skirmish={MapId(map),MatchMode(mode),Difficulty(difficulty),players,fixed,big&&battlefields[map].frontier,paired&&battlefields[map].frontier&&(players==2||eight),eight};
    log.colossal=saved.nav.colossal;log.teams=saved.teams;log.eight=saved.eight;
    checkpointId=key;game=std::move(saved);timeline=std::move(log);
    if(game.career.province>=0)commander().visit(game.career.planet);
    selected=std::move(ids[0]);for(int i=0;i<10;++i)groups[i]=std::move(ids[i+1]);
    challenge=game.difficulty;eliteNext=game.career.elite>=0;
    if(game.voyage.active())mission=game.voyage.index;
    else if(game.nav.colossal&&!game.career.enabled)convoyNext=game.convoy.enabled;
    skies=game.career.weatherMode();daylight=game.career.lightMode;
    if(game.career.enabled&&game.career.province<0){seed=game.nav.seed;rival=game.career.rival;}
    v.area=game.nav;v.center=p;v.span=span;v.yaw=yaw;v.tilt=tilt;
    menu=v.intro=fromTitle=false;speed=pace;v.adjust();
    r.bake(game);r.bakeMap(v.area);restCamera();buttons.clear();
    message="Battle resumed";notice=3;careerNote.clear();
}
