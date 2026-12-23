// Part of the opt-in loopback test. Test invitations through the local
// verification clipboard. No system clipboard or LAN adapter is used.
{
    draw();click(DuelSetup);
    auto& room=strategy.room;
    strategy.address="127.0.0.1";room.map=int(MapId::Sound);
    draw();click(RoomFormat+3);ensure(room.format==3&&room.preview().frontier());
    draw();click(RoomRivals);ensure(room.humans==3);
    draw();click(RoomFriends);ensure(room.humans==5);
    draw();click(RoomAI);draw();click(RoomObserver);
    ensure(room.difficulty==Difficulty::Hard&&room.allowSpectator);
    record="build/team-setup.bmp";draw();
    click(DuelHost);
    ensure(game.teams&&game.players==2&&game.bots[1]&&game.teamSize()==2);
    ensure(game.difficulty==Difficulty::Hard&&host.humans==5);
    draw();click(RoomInvite+2);ensure(room.copyTime>0);
    ensure(remote.open(false,host.ip,host.inviteFor(2)));pump(40);
    ensure(remote.slot==2&&remote.seat()==0&&remote.pairs);
    remote.setReady(true);pump(18);
    record="build/team-ready.bmp";draw();click(DuelReady);pump(40);
    ensure(host.live()&&remote.live()&&game.ticks>0);
    key('H');ensure(first()&&first()->wing==1);
    key('1');pump(12);ensure(other->get(first()->id)->queue.size()==1);
    int then=game.ticks;remote.close("");pump(12);
    ensure(!host.live()&&game.ticks<=then+4);
    draw();click(DuelExit);draw();click(FilmHome);
    ensure(menu&&!strategy.room.duel&&game.lineup()==oldLine);

    // Watch a four-side battle, jump to a start, follow a unit and
    // verify that input cannot enter the build or command paths.
    other->nav.load(MapId::Badlands,1);other->lineup(2);other->stationary=true;
    other->reset(MatchMode::Frontier,MatchRules{20,0,0,700,100,10});other->configureDuel(1);
    ensure(remote.open(true,"127.0.0.1","",true,4,1,false,true));
    remote.setReady(true);ensure(remote.live());
    strategy.ally=remote;action(RoomInvite+4);strategy.ally={};
    draw();click(CoopJoin);draw();click(DuelPaste);
    ensure(strategy.code==remote.inviteFor(4));draw();click(CoopStart);pump(45);
    ensure(strategy.guest&&host.spectator()&&r.observer==-1&&game.players==4&&v.overview());
    for(int i=0;i<4;++i)ensure(game.find(i,HQ));
    record="build/team-watch.bmp";draw();
    click(WatchHQ+3);ensure(!v.overview());
    auto* base=game.find(3,HQ);
    mouse=v.screen(base->p,game.nav.height(base->p));
    int tracked=base->id;
    mouseDown(1,false);mouseUp(1);ensure(room.following==tracked);
    key('H');key('E');key('U');key('X');
    mouseDown(2,false);mouseUp(2);
    pump(18);ensure(!remote.issued&&selected.empty()&&strategy.placing<0);
    record="build/team-follow.bmp";draw();
    key(VK_TAB);ensure(!room.following&&room.post>=0);
    key(VK_SPACE);ensure(room.compact);key(VK_SPACE);
    key(VK_ESCAPE);ensure(room.leave);draw();click(DuelBack);
    other->team[3].outpostTicks=8890;other->finish(3,"Total points at the time limit");
    remote.publishResult(*other);pump(18);ensure(game.winner==3);
    remote.close("");pump(20);
    ensure(host.spectator()&&game.winner==3);
    record="build/team-result.bmp";draw();click(FilmHome);
    ensure(menu&&r.observer==0&&game.nav.id==oldMap&&commander().xp==oldXP);

    // A human on the second allied HQ starts there, keeps a private team
    // view and can train from either HQ without controlling the opposition.
    other->lineup(3);other->reset(MatchMode::Frontier,MatchRules{20,0,0,700,100,10});other->configureDuel(5);
    ensure(remote.open(true,"127.0.0.1","",true,4,5,true,false));
    strategy.ally=remote;action(RoomInvite+2);strategy.ally={};
    draw();click(CoopJoin);draw();click(DuelPaste);draw();click(CoopStart);pump(45);
    ensure(host.slot==2&&host.seat()==0&&first()&&first()->wing==1&&r.observer==0);
    ensure(!game.find(1,HQ));
    remote.setReady(true);key(VK_RETURN);pump(24);
    ensure(host.live()&&remote.live());
    key('1');pump(18);ensure(other->get(first()->id)->queue.size()==1);
    key('H');ensure(first()&&first()->wing==0);
    key('1');pump(18);ensure(other->get(first()->id)->queue.size()==1);
    record="build/team-ally.bmp";draw();
    key(VK_ESCAPE);draw();click(FilmHome);remote.close("");
    ensure(menu&&game.lineup()==oldLine&&game.nav.id==oldMap&&commander().xp==oldXP);
    log<<"Four-seat rooms, team invites, AI allies, shared orders, spectator camera and results passed\n";
}
