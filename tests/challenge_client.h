{
    action(Reset);action(SkirmishScreen);
    auto savedCommander=commander();
    auto oldNav=game.nav.id;
    int oldSeed=game.nav.seed;
    auto oldMode=game.mode;
    game.nav.load(MapId::Sound);game.lineup(0);reset(MatchMode::Classic);
    r.resize(960,620,v);r.bake(game);r.bakeMap(v.area);advance(0);
    int metal=menuRules().metal;
    draw();click(ChallengeOpen);draw();ensure(sharing.open);
    click(ChallengeSeed);key('7');key('0');key('4');key('1');key(VK_RETURN);
    ensure(sharing.setup.seed==7041&&!sharing.editing&&game.nav.seed==0);
    sharing.setup.rules.metal=metal==730?740:730;sharing.setup.sky=2;sharing.setup.light=3;
    auto code=sharing.setup.encode();
    record="build/challenge-code.bmp";draw();click(ChallengeCopy);
    key(VK_ESCAPE);ensure(!sharing.open&&game.nav.seed==0);
    draw();click(ChallengeOpen);draw();click(ChallengePaste);draw();
    ensure(sharing.setup.encode()==code&&menuRules().metal==metal);
    click(ChallengeLaunch);
    ensure(!menu&&!sharing.open&&!game.career.enabled&&game.nav.seed==7041);
    ensure(Challenge::from(game).encode()==code&&menuRules().metal==metal);
    {
        namespace fs=std::filesystem;
        std::wstring previous(32768,L'\0');
        auto size=GetEnvironmentVariableW(L"LOCALAPPDATA",previous.data(),DWORD(previous.size()));
        ensure(size<previous.size());previous.resize(size);
        auto directory=fs::temp_directory_path()/(L"Abner-Challenge-"+std::to_wstring(GetCurrentProcessId())+
            L"-"+std::to_wstring(GetTickCount64()));
        ensure(fs::create_directory(directory)&&SetEnvironmentVariableW(L"LOCALAPPDATA",directory.c_str()));
        isolatedSaves=true;
        int slot=profiles.active;
        game.step();action(Pause);suspendBattle(0);
        ensure(checkpointId);action(Reset);resumeBattle(0);
        ensure(!menu&&sharing.active&&profile.checked&&Challenge::from(game).encode()==code);
        clearCheckpoint(slot,0);scanSaves(slot);
        isolatedSaves=false;
        ensure(SetEnvironmentVariableW(L"LOCALAPPDATA",previous.empty()?nullptr:previous.c_str()));
        fs::remove(directory/L"Abner");fs::remove(directory);
    }
    game.ticks=200;game.beacons[0].owner=0;timeline.sample(game,true);
    game.ticks=400;game.team[0].points=0;game.winner=1;
    recordMatch();
    ensure(!commander().history.empty()&&commander().history.front().challengeCode==code);
    draw();click(CareerReport);draw();click(ChallengeHistory);draw();
    ensure(menu&&page==FrontPage::Career&&careerTab==4);
    click(PlayRecord);draw();click(JumpEvent);
    ensure(!playing&&commander().history.front().frames[frame].ticks==200);
    record="build/challenge-history.bmp";draw();click(ChallengeRetry);draw();
    ensure(sharing.open&&sharing.setup.encode()==code);
    click(ChallengeLaunch);
    ensure(!menu&&game.ticks==0&&Challenge::from(game).encode()==code);
    game.winner=0;action(Start);
    ensure(!menu&&sharing.active&&game.winner<0&&Challenge::from(game).encode()==code);
    action(Reset);game.nav.load(oldNav,oldSeed);reset(oldMode);r.bake(game);r.bakeMap(v.area);
    commander()=std::move(savedCommander);
    log<<"Passed challenge seed input, code transfer, manual deployment, timeline jump and repeat\n";
}
