{
        const auto settings=prefs;
        auto initial=game.nav.id;
        auto difficulty=game.difficulty;
        auto mode=game.mode;
        int sides=game.players;
        bool fixed=game.stationary;game.stationary=true;
        ensure(page==FrontPage::Title&&menu);
        advance(2.92f);record="build/title.bmp";draw();ensure(r.homeScene&&r.batches[Jet].size()==3);
        key(VK_F11);ensure(prefs.fullscreen&&!(GetWindowLongW(window,GWL_STYLE)&WS_CAPTION));
        key(VK_F11);ensure(!prefs.fullscreen&&(GetWindowLongW(window,GWL_STYLE)&WS_CAPTION)&&!IsWindowVisible(window));
        draw();click(Options);draw();click(Motion);draw();click(MusicDown);draw();click(EffectsUp);
        draw();click(PanDown);draw();click(ToggleEdges);
        ensure(edgePan&&r.reducedMotion&&prefs.music==30&&prefs.pan==75&&prefs.effects==90&&r.batches[Jet].empty());
        record="build/options.bmp";draw();key(VK_ESCAPE);ensure(!options);
        key('O');draw();click(ProfileSlot+1);draw();click(ProfileRun);ensure(menu&&!profile.open);
        r.resize(960,624,v);
        advance(.01f);draw();click(CampaignScreen);advance(.01f);draw();
        click(MissionChoice+operationCount-1);draw();key(VK_RETURN);ensure(menu&&mission==operationCount-1);
        draw();click(MissionChoice);draw();click(MissionLevel+1);
        record="build/briefing.bmp";draw();click(CampaignStart);
        ensure(!menu&&game.voyage.index==0&&game.opener.active&&game.relay>=0&&!game.stationary);
        advance(.15f);draw();click(CacheFocus);ensure(v.span<=73&&dist(v.center,game.beacons[game.relay].p)<5);
        record="build/tide.bmp";draw();key(VK_F10);ensure(options&&paused);
        auto ticks=game.ticks;advance(.1f);ensure(game.ticks==ticks);
        key(VK_ESCAPE);record="build/mission-pause.bmp";draw();click(AskLeave);draw();
        ensure(leaving&&paused);key(VK_ESCAPE);draw();click(Pause);ensure(!paused&&!leaving);
        auto& ship=game.add(0,Cruiser,game.harbor[0]);ship.moving=true;ship.face=1.4f;
        v.span=21;v.focus(ship.p);notice=0;selected={ship.id};draw();
        ensure(r.particles.empty());
        action(Motion);record="build/fleet.bmp";draw();ensure(!r.particles.empty());
        key('M');draw();ensure(v.overview()&&r.particles.empty());key('M');
        action(Motion);
        game.finish(1,"Territorial dominance");feedback(0,game.relay);
        ensure(book().played==1&&!book().wins&&!book().open(1));
        draw();click(Start);ensure(!menu&&game.voyage.index==0);
        for(int i=0;i<operationCount;++i){
            ensure(game.voyage.index==i&&game.nav.id==operations[i].map&&game.difficulty==Difficulty::Medium);
            ensure(game.players==operations[i].sides&&game.mode==operations[i].mode);
            ensure(game.teams==operations[i].teams&&game.convoy.enabled==operations[i].teams);
            if(i==teamCampaign){
                ensure(game.find(0,LandingShip)->wing==1);
                auto& engineer=game.add(0,Engineer,tidalBank(game.nav));
                game.economy();selected={engineer.id};v.focus(engineer.p);
                draw();click(LaunchCarrier);
                ensure(first()&&first()->k==LandingShip&&!first()->wing&&engineer.tideReady>game.ticks);
                key(VK_DELETE);ensure(dist(v.center,game.beacons[game.relay].p)<6);
                game.ticks=Convoy::first-1;game.time=game.ticks*dt;
                advance(.1f);draw();ensure(game.convoy.active());click(ConvoyFocus);
                ensure(dist(v.center,game.convoy.position(game))<6);
                key('M');record="build/campaign-convoy.bmp";draw();key('M');
            }
            if(i==teamCampaign+1)ensure(game.find(0,LandingShip)&&!game.find(0,LandingShip)->wing);
            if(i==teamCampaign+2)ensure(game.find(0,Gunship)&&game.find(0,Tank)->experimental);
            ensure(game.beacons.size()==size_t(operations[i].rules.outposts));
            game.voyage.caches=operations[i].cacheTarget;game.voyage.achieved=i!=2;
            game.finish(0,"Objective reached");feedback(0,game.relay);feedback(0,game.relay);
            advance(.1f);ensure(book().wins==i+1);
            if(i==operationCount-1){action(Motion);advance(.73f);record="build/mission-results.bmp";}
            draw();
            if(game.nav.frontier()){click(RecordDetail);draw();click(RecordDetail);draw();}
            click(NextMission);advance(.01f);draw();
            ensure(menu&&game.nav.id==initial&&game.difficulty==difficulty&&game.mode==mode&&game.players==sides&&game.stationary);
            if(i+1<operationCount)click(CampaignStart);
        }
        ensure(book().stars()==campaignStars-1&&book().played==operationCount+1&&!prefs.books[0].played);
        record="build/campaign.bmp";draw();key('O');draw();click(ProfileSlot);key(VK_ESCAPE);
        ensure(!book().stars()&&!mission);key(VK_ESCAPE);key('P');ensure(game.practice);action(Reset);
        ensure(menu&&page==FrontPage::Title);game.stationary=fixed;reset(mode);
        prefs=settings;edgePan=prefs.edge;r.reducedMotion=prefs.reduced;
        r.resize(1440,850,v);advance(.01f);draw();click(SkirmishScreen);advance(.01f);draw();
        ensure(page==FrontPage::Skirmish&&!game.practice&&!game.voyage.active());
        key('X');draw();click(ConvoyToggle);ensure(convoyNext);
        key('V');ensure(!convoyNext);key('V');action(Start);
        ensure(game.convoy.enabled&&!game.voyage.active());action(Reset);key('V');key('X');
        ensure(!game.nav.colossal&&!convoyNext&&!game.convoy.enabled);
        if(game.nav.id!=initial){draw();chooseMap(int(initial));}
        log<<"Campaign UI passed, thirteen operations, convoy focus, rewards, stars, retry, profile isolation and return to skirmish\n";
    }
