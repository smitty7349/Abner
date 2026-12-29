{
    auto previous=commander();auto before=profiles;
    commander()=Commander{};
    auto runFor=[&](int seconds){
        for(int i=0;i<seconds*10&&!school.modal();++i)advance(.1f);
    };
    action(TitleScreen);
    // A returning graduate should start at the first unplayed specialist.
    commander().academy=(1ULL<<30)-1;
    draw();click(AcademyOpen);ensure(school.unit()==Vanguard);
    key('8');ensure(school.unit()==Fortress);
    key(VK_ESCAPE);commander().academy=0;
    draw();click(AcademyOpen);ensure(school.phase==Academy::Directory);
    record="build/academy.bmp";draw();
    click(AcademyStart);ensure(school.phase==Academy::Briefing);
    record="build/briefing.bmp";draw();advance(.1f);ensure(game.ticks==0);
    key(VK_RETURN);key('H');key('1');runFor(10);
    ensure(game.find(0,Engineer));key('E');key('B');
    record="build/academy-base.bmp";draw();key('1');key(VK_RETURN);runFor(35);ensure(game.find(0,Mine));
    key('E');key('B');key('2');key(VK_RETURN);runFor(35);
    ensure(school.phase==Academy::Won&&school.xp==100);
    record="build/academy-win.bmp";draw();click(AcademyNext);key(VK_RETURN);
    ensure(school.id()==24);key('B');key('3');key(VK_RETURN);runFor(40);
    ensure(game.find(0,Factory));key('Z');key('2');key('2');runFor(50);
    ensure(school.phase==Academy::Won);key(VK_ESCAPE);
    key('0');ensure(school.id()==29);key(VK_RIGHT);ensure(school.id()==0);
    key(VK_LEFT);ensure(school.id()==29);key(VK_DOWN);ensure(school.id()==0);
    key('4');draw();click(AcademyPick+18);ensure(school.unit()==Sweeper);
    for(int cursor=2;cursor<school.count;++cursor){
        action(AcademyPick+cursor);key(VK_RETURN);
        auto k=school.unit();int drill=school.id();
        if(k==Leviathan){record="build/academy-flag.bmp";draw();}
        key(VK_RETURN);ensure(!menu&&school.phase==Academy::Live);
        draw();auto& d=school.drill;
        if(k!=MeshCount){
            if(k==Sub)key(VK_F9);
            if(transport(k))mouse=v.beaconLabel(game.beacons[2].p);
            else if(k==Salvager||k==Sweeper)mouse=v.screen(d.target,game.nav.height(d.target));
            else{
                auto* target=game.get(k==ShieldPack||k==Fortress||k==Valkyrie?d.ally:d.enemy);ensure(target);
                mouse=v.screen(target->p,game.nav.height(target->p)+airY(target->k)+target->type().size*.53f);
            }
            if(k==Tank||k==Ferry){record=k==Tank?"build/academy-tank.bmp":"build/academy-ferry.bmp";draw();}
            mouseDown(2,false);mouseUp(2);runFor(35);
            if(school.phase!=Academy::Won)throw std::runtime_error(string("Academy order failed for ")+spec[k].name);
        }
        if(k==MeshCount&&drill!=29){
            auto order=[&](V location,int button){
                mouse=v.screen(location,game.nav.height(location));draw();
                mouseDown(button,false);mouseUp(button);
            };
            switch(drill){
            case 17:key('B');key('0');order(d.target,1);break;
            case 18:key('K');order(d.target,1);break;
            case 19:
                key('B');key('7');order(d.target,1);
                for(int i=0;i<250&&!d.phase;++i)advance(.1f);
                ensure(d.phase&&game.get(d.enemy));commandKey('V',true,false);order(d.target,2);break;
            case 20:order(d.target,2);break;
            case 21:click(SpaceOpen);key('A');key('8');key(VK_RETURN);break;
            case 22:click(NukeAim);order(d.target,1);draw();click(NukeConfirm);break;
            case 23:mouse=v.beaconLabel(game.beacons[0].p);mouseDown(2,false);mouseUp(2);break;
            case 25:key('H');commandKey('U',true,false);order(d.target,1);commandKey('U',true,false);break;
            case 26:key(VK_TAB);commandKey('1',true,false);key('F');key(VK_RIGHT);key('F');order(d.target,2);break;
            case 27:key('F');key('R');key('F');break;
            case 28:commandKey('E',true,false);key('J');key('2');key('N');break;
            case 42:ensure(first()&&first()->k==Jet);record="build/academy-skyfall.bmp";order(d.target,2);break;
            case 43:ensure(first()&&first()->experimental);record="build/academy-bastion.bmp";order(d.target,2);break;
            }
            runFor(90);
            if(school.phase!=Academy::Won)throw std::runtime_error("Academy support order failed "+std::to_string(drill)+" "+message);
        }
        if(drill==29){
            ensure(game.bots[1]&&game.mode==MatchMode::Blitz&&bitCount(commander().academy)==school.count-1);
            runFor(45);ensure(game.find(1,Engineer)&&school.phase==Academy::Live);
            // Force the final tick to exercise the graduation reward and replay path.
            game.ticks=game.rules.minutes*60*ticksPerSecond-1;game.time=game.ticks*dt;
            game.team[1].points=1;
            runFor(1);ensure(school.phase==Academy::Won&&school.xp==500&&commander().xp==4800);
            key('R');key(VK_RETURN);ensure(game.ticks==0&&school.phase==Academy::Live);
            game.winner=1;updateExercise();ensure(school.phase==Academy::Lost&&commander().xp==4800);
        }
        action(AcademyList);
    }
    key(VK_ESCAPE);ensure(!school.active()&&menu);
    commander()=previous;
    key('S');key('W');ensure(conditions);
    record="build/conditions.bmp";draw();click(PickLight+2);key('8');key(VK_RETURN);
    key('O');draw();click(ProfileScope);draw();click(ProfileEdit);draw();
    click(StepClear);draw();click(StepAppend+1);draw();click(StepAppend+2);
    record="build/steps.bmp";draw();key(VK_RETURN);
    ensure(openingSettings().steps.size()==3&&profiles.current().steps.empty());
    key(VK_ESCAPE);draw();click(SetupDeploy);
    ensure(!menu&&game.opener.active&&game.opener.plan.size()==3);
    ensure(game.career.lightMode==2&&game.career.weatherMode()==2);
    record="build/rain-night.bmp";draw();click(Conditions);int then=game.ticks;
    advance(.1f);ensure(conditions&&game.ticks==then);key(VK_ESCAPE);action(Reset);
    key('W');key('4');key('7');key(VK_RETURN);
    action(Start);draw();click(SetupLive);ensure(game.opener.active);
    record="build/fog-dawn.bmp";draw();action(Reset);
    key('W');key('2');key('9');key(VK_RETURN);
    action(Start);record="build/snow-dusk.bmp";draw();action(Reset);
    skies=daylight=cycling;profiles=before;reset(game.mode);
    log<<"Academy input, deploy with setup, opening steps and forecast passed\n";
}
