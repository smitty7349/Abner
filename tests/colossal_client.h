// Cover real menu/input paths, including a right press on former HUD dead zones.
{
    r.resize(1440,850,v);
    key('X');advance(.01f);draw();
    ensure(game.nav.colossal&&game.nav.id==MapId::Delta);
    click(PlayerCount+4);draw();
    ensure(game.teams&&game.teamSize()==4&&game.all.size()==8);
    mouse={};record="build/colossal-deploy.bmp";draw();click(Start);
    ensure(!menu&&game.rules.outposts==20&&game.rules.minutes==40);
    notice=0;record="build/colossal-team.bmp";draw();
    key(VK_F8);ensure(first()&&first()->wing==1);
    key(VK_F8);ensure(first()&&first()->wing==2);
    draw();click(AllyToggle);ensure(!game.allyAuto);
    draw();click(AllyToggle);ensure(game.allyAuto);
    V base=game.nav.home(0);
    auto& pilot=game.add(0,Jet,base+V{6,6});
    pilot.wing=2;selected={pilot.id};freshSelection();v.focus(base);draw();
    ensure(!clearField());
    for(V corner:{V{7,9},V{v.w-10,10},V{v.w-10,v.h-10}}){
        mouse=corner;auto destination=v.world(mouse);
        mouseDown(2,false);mouseUp(2);
        ensure(!pilot.wing&&!pilot.orders.empty()&&dist(pilot.orders.front().p,destination)<1);
    }
    auto destination=pilot.orders.front().p;
    auto& reserve=game.add(0,Jet,base+V{10,10});reserve.wing=3;
    mouse=v.screen(base+V{2,2});action(AllyAssist);
    ensure(!reserve.orders.empty()&&reserve.wing==3&&dist(destination,pilot.orders.front().p)<.01f);
    auto center=v.center;
    mouse={4,10};mouseDown(2,false);mouse={137,61};mouseUp(2);
    ensure(dist(v.center,center)>2&&dist(pilot.orders.front().p,destination)<.01f);
    key(VK_END);draw();ensure(clearField());
    mouse=v.miniPoint(game.nav.home(3));auto corner=v.world(mouse);
    mouseDown(2,false);mouseUp(2);ensure(dist(pilot.orders.front().p,corner)<1);
    key(VK_END);draw();ensure(!clearField());
    v.focus(base);mouse=v.screen(base,v.area.height(base));
    zoom(.01f);for(int j=0;j<80;++j)v.zoomStep(.02f);
    ensure(v.span==View::minSpan&&dist(v.world(mouse),base)<.05f);
    v.span=20;v.center=base;v.adjust();notice=0;mouse={};
    record="build/colossal-close.bmp";draw();
    // Test fixtures grant prerequisites without shortening an actual deployment.
    auto& lab=game.add(0,Factory,base+V{12,-2});lab.tier=3;
    game.find(0,HQ)->tier=3;
    game.add(0,Core,base+V{0,-10}).tier=3;
    game.add(0,Power,base+V{-8,-7}).tier=3;
    game.add(0,Power,base+V{-12,-6}).tier=3;
    game.team[0].metal=10000;game.economy();
    selected={lab.id};freshSelection();v.focus(lab.p);v.span=48;v.adjust();draw();
    record="build/colossal-convert.bmp";draw();click(ConvertFactory);ensure(lab.experimental);draw();
    click(Buy+Arty);ensure(!lab.queue.empty()&&lab.queue.front().experimental&&lab.queue.front().power()==36);
    auto& regular=game.add(0,Factory,base+V{28,10});
    key('Z');ensure(quickTrain==lab.id);key(VK_BACK);ensure(lab.queue.empty());
    key('Z');key('2');
    ensure(regular.queue.empty()&&lab.queue.size()==1&&lab.queue.front().experimental&&lab.queue.front().kind==Tank);
    key(VK_BACK);key('Z');key('1');ensure(lab.queue.size()==1&&lab.queue.front().kind==Arty);
    auto& gun=game.add(0,Arty,lab.p+V{1,-8});
    auto& tank=game.add(0,Tank,lab.p+V{-7,-6});
    for(auto u:{&gun,&tank}){u->experimental=true;u->tier=3;u->hp=u->type().hp;u->shield=u->shieldLimit();}
    v.span=31;v.center=lab.p+V{-3,-4};v.adjust();mouse={};notice=0;
    record="build/colossal-lab.bmp";draw();
    selected={gun.id};freshSelection();v.span=85;v.adjust();
    game.barrages.push_back({base+V{18,2},gun.id,gun.side,game.ticks+60});
    record="build/colossal-warning.bmp";draw();
    action(Reset);draw();click(PlayerCount+5);draw();
    ensure(game.players==4&&game.teams&&game.teamSize()==2);
    click(PlayerCount+6);draw();click(Start);
    ensure(game.players==8&&!game.teams&&game.all.size()==8);
    selected.clear();freshSelection();key('M');draw();ensure(v.overview()&&clearField());
    for(V p:{V{},V{1152,1152}}){
        V edge=v.screen(p);
        ensure(edge.x>0&&edge.x<v.w&&edge.z>30&&edge.z<v.h-52);
    }
    // A synthetic visibility fixture exercises rendering only. The simulation
    // checks for genuine fog contacts, production and income are separate.
    for(int s=0;s<game.players;++s){
        V start=game.nav.home(s);
        game.team[s].outpostTicks=200*(s+1);
        for(int i=0;i<100;++i){
            V at=start+V{float((i%10-5)*12+(i%3)*3),float((i/10-5)*13)};
            if(i>59)at+=(game.beacons[(s*2+i/20)%20].p-start)*.72f;
            Kind kind=i%5==0?Jet:game.nav.coast(at)<0?Boat:i%6==0?Arty:i%7==0?Truck:Tank;
            game.add(s,kind,at);
        }
    }
    for(auto& unit:game.all)unit.sight=2;
    mouse={};notice=0;record="build/colossal-map.bmp";draw();
    ensure(game.all.size()==808);
    key(VK_END);record="build/colossal-score.bmp";draw();
    ensure(!clearField());
    game.winner=7;game.time=2400;game.ticks=48000;
    for(int j=0;j<=480;++j){
        std::array<int,maxSides> line{};
        for(int side=0;side<8;++side)line[side]=j*(side+1)*36;
        game.frontierHistory.push_back(line);
    }
    for(int side=0;side<8;++side){
        auto& t=game.team[side];t.outpostTicks=game.frontierHistory.back()[side];
        for(int i=0;i<=side;++i)t.byOutpost[(side+i*3)%20]=17280;
    }
    record="build/colossal-results.bmp";draw();
    action(Reset);draw();click(PlayerCount);draw();click(ColossalMap);draw();chooseMap(0);
    ensure(!game.nav.colossal&&!game.eight&&!game.teams);
    log<<"Passed Colossal deployment, controls, experimental conversion, corner orders and 800-unit rendering.\n";
}
