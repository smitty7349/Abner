{
    auto oldMap=game.nav.id;
    auto oldSeed=game.nav.seed,oldLine=game.lineup();
    auto oldXP=commander().xp;
    auto oldMode=game.mode;
    bool oldBot=game.bots[1],oldFixed=game.stationary;
    action(TitleScreen);r.resize(1280,720,v);advance(.02f);
    record="build/room-home.bmp";draw();click(DuelSetup);
    ensure(strategy.panel&&strategy.room.configuring);
    draw();click(DuelNext);key(VK_LEFT);
    ensure(strategy.room.map==int(oldMap));
    strategy.room.map=int(MapId::Sound);strategy.room.giant=false;strategy.room.hill=false;
    strategy.address="127.0.0.1";
    draw();click(DuelTime);draw();click(DuelMode);
    ensure(strategy.room.mode()==MatchMode::Hill);
    record="build/room-setup.bmp";draw();
    key(VK_ESCAPE);draw();click(CoopJoin);
    ensure(strategy.connecting);
    draw();click(DuelPaste);ensure(strategy.code.empty());
    key(VK_ESCAPE);key(VK_ESCAPE);ensure(!strategy.panel);
    log<<"Private room setup, controls and invalid paste passed\n";

    // Normal --verify stays offline. The opt-in check only binds loopback,
    // never opens a LAN interface and uses the isolated verification profile.
    wchar_t opt[4]{};
    if(GetEnvironmentVariableW(L"ABNER_TEST_3D_LAN",opt,4)==1&&opt[0]=='1'){
        auto other=std::make_unique<Game>();
        Partner remote;
        auto pump=[&](int n){
            for(int i=0;i<n;++i){
                advance(.025f);remote.pump(*other,.025f);Sleep(1);
            }
        };
        draw();click(DuelSetup);
        strategy.room.map=int(MapId::Sound);strategy.room.hill=false;strategy.room.giant=false;
        strategy.address="127.0.0.1";draw();click(DuelHost);
        ensure(strategy.ally.hosting&&strategy.room.duel&&game.privateDuel&&!game.bots[1]&&!menu);
        ensure(game.stationary&&game.players==2&&game.ticks==0);
        advance(.2f);ensure(game.ticks==0);draw();click(DuelCopy);
        auto& host=strategy.ally;
        ensure(remote.open(false,host.ip,host.code));pump(42);
        ensure(remote.received&&host.joined&&game.ticks==0);
        remote.setReady(true);pump(24);ensure(host.ready[1]&&!host.live()&&!game.ticks);
        record="build/room-ready.bmp";draw();click(DuelReady);pump(18);
        ensure(host.live()&&remote.live()&&game.ticks>0);
        ensure(first()&&first()->k==HQ&&first()->side==0);
        draw();click(CoopProduce+Engineer);ensure(first()->queue.size()==1);
        key('1');ensure(first()->queue.size()==2);
        draw();click(DuelCancel);ensure(first()->queue.size()==1);
        pump(155);ensure(game.find(0,Engineer));
        key('E');ensure(first()->k==Engineer);
        draw();click(DuelPage);draw();click(CoopPlace+ShieldHub-Mine);
        ensure(strategy.placing==ShieldHub-Mine);key(VK_ESCAPE);key(VK_TAB);
        record="build/room-field.bmp";draw();
        key(VK_SPACE);ensure(strategy.room.compact);key(VK_SPACE);
        auto previousOrders=host.issued;
        mouse={v.w/2,v.h/2};mouseDown(2,false);mouse.x+=60;advance(.025f);mouseUp(2);
        ensure(host.issued==previousOrders);
        remote.close("");pump(24);int freeze=game.ticks;
        pump(15);ensure(game.ticks==freeze&&!host.live()&&!host.ready[0]);
        ensure(remote.open(false,host.ip,host.code));pump(36);
        key(VK_RETURN);remote.setReady(true);pump(25);
        ensure(game.ticks>freeze&&game.find(0,Engineer));
        // Cross the actual time limit and deliver the same verdict to both seats.
        game.ticks=game.rules.minutes*60*ticksPerSecond-1;game.time=game.ticks*dt;
        game.team[1].points-=20;
        pump(18);
        ensure(game.winner==0&&other->winner==0&&game.result=="Blitz time limit"&&other->result==game.result);
        record="build/room-result.bmp";draw();click(FilmHome);remote.close("");
        ensure(menu&&!strategy.custom()&&!game.privateDuel&&game.bots[1]==oldBot);
        ensure(game.nav.id==oldMap&&game.nav.seed==oldSeed&&game.lineup()==oldLine&&game.stationary==oldFixed);
        // Join through the other side of the real UI, including clipboard paste.
        other->nav.load(MapId::Narrows,1);other->stationary=true;other->lineup(0);
        other->reset(MatchMode::Hill);other->configureDuel();
        ensure(remote.open(true,"127.0.0.1","",true));
        strategy.ally=remote;action(DuelCopy);strategy.ally={};
        draw();click(CoopJoin);draw();click(DuelPaste);
        ensure(strategy.address==remote.ip&&strategy.code==remote.code);
        record="build/room-join.bmp";draw();click(CoopStart);pump(42);
        ensure(strategy.guest&&strategy.room.duel&&r.observer==1&&first()&&first()->side==1);
        ensure(game.nav.id==MapId::Narrows&&!game.find(0,HQ));
        remote.setReady(true);key(VK_RETURN);pump(20);
        ensure(remote.live()&&!roomBlocked());draw();click(CoopProduce+Engineer);pump(18);
        ensure(other->find(1,HQ)->queue.size()==1&&other->find(0,HQ)->queue.empty());
        ensure(first()->queue.size()==1);
        record="build/room-guest.bmp";draw();
        key(VK_ESCAPE);ensure(strategy.room.leave);draw();click(DuelBack);
        ensure(!strategy.room.leave);remote.close("");pump(22);
        ensure(menu&&strategy.connecting&&!strategy.guest&&r.observer==0);
        ensure(game.nav.id==oldMap&&game.mode==oldMode&&game.bots[1]==oldBot&&game.stationary==oldFixed);
        ensure(commander().xp==oldXP);
        key(VK_ESCAPE);key(VK_ESCAPE);draw();
        #include "team_client.h"
        log<<"Private 3D dual-seat UI, join, production, pause, reconnect, results and isolation passed\n";
    }
}
