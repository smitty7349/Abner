{
    r.resize(1024,620,v);
    draw();chooseMap(int(MapId::Badlands));draw();click(PlayerCount+3);draw();click(Start);draw();
    ensure(game.teamSize()==2);
    click(OrdersOpen);ensure(directives.open);
    int before=game.ticks;
    advance(.2f);ensure(game.ticks==before);
    draw();click(OrdersMetal);key('P');
    ensure(game.directives.reserve==0&&game.directives.power==0);
    key('1');ensure(directives.aim==Directive::Hold);
    key('A');ensure(directives.open&&!directives.feedback.empty());
    auto& helpUnit=game.add(0,Gunship,game.nav.home(0));helpUnit.wing=1;
    key('4');key('A');
    auto& job=game.directives.orders[1];
    ensure(!directives.open&&job.task==Directive::Reinforce&&job.contains(helpUnit.id)&&job.beacon==0);
    draw();click(OrdersOpen);
    record="build/allied-orders.bmp";draw();
    for(auto& b:buttons)ensure(b.rect.x>=0&&b.rect.y>=0&&b.rect.x+b.rect.w<=v.w&&b.rect.y+b.rect.h<=v.h);
    click(OrdersChoose+3);draw();
    mouse=v.miniPoint(game.nav.home(1));mouseDown(1,false);mouseUp(1);
    ensure(!directives.open&&job.task==Directive::Raid&&dist(job.point,game.nav.home(1))<1);
    selected={helpUnit.id};freshSelection();
    key('X');ensure(!helpUnit.wing&&helpUnit.orders.empty()&&job.reply==Reply::Released);
    action(OrdersOpen);key('1');key(VK_ESCAPE);ensure(!directives.open);
    action(Reset);draw();click(PlayerCount);draw();chooseMap(0);
    ensure(!game.teams&&!game.directives.changed());
    log<<"Passed allied orders, target selection, spending reserve and direct control.\n";
}
