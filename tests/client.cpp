#include "app.h"
#include <chrono>
#include <fstream>

using namespace riven;
#define ensure(ok) do { if(!(ok))throw std::runtime_error("Client line "+std::to_string(__LINE__)+": "+#ok); } while(false)

void App::testClient(){
    std::ofstream log("build/client.txt");
    constexpr int W=192,H=120; // Original Riven Sound only

    auto click=[&](int id){
        for(auto b:buttons)if(b.id==id){
            mouse={b.rect.x+b.rect.w/2,b.rect.y+b.rect.h/2};mouseDown(1,false);mouseUp(1);return;
        }
        throw std::runtime_error("Expected button "+std::to_string(id));
    };
    r.resize(1440,850,v);
    // Export the complete starting state to the optional Blender staging scene.
    {
        std::ofstream scene("build/battlefield.txt");
        scene.precision(8);
        scene<<W<<' '<<H<<'\n';
        for(int z=0;z<=H;++z)for(int x=0;x<=W;++x){
            V p{float(x),float(z)};
            scene<<game.nav.height(p)<<' '<<game.nav.coast(p)<<'\n';
        }
        for(auto& unit:game.all)unit.sight=2;
        View overview=v;overview.span=overview.maxSpan();overview.center=game.nav.middle;overview.adjust();
        r.draw(game,overview,0,false,-1,{},false);
        for(int i=0;i<MeshCount;++i)for(auto& o:r.batches[i])
            scene<<i<<' '<<o.x<<' '<<o.z<<' '<<o.y<<' '<<o.scale<<' '<<atan2f(o.sn,o.cs)<<' '<<o.side<<'\n';
        ensure(scene.good());
        game.scan();
    }
    auto play=[&](int tenths){for(int i=0;i<tenths;++i)advance(.1f);};
    auto place=[&](Kind k,V p){
        key('B');draw();click(Construct+k);ensure(ghost==k);
        mouse=v.screen(p,game.nav.height(p));
        if(k==Mine&&game.nav.coast(p)<0){record="build/offshore.bmp";draw();}
        mouseDown(1,false);mouseUp(1);
        if(ghost>=0)throw std::runtime_error(string("Placement failed for ")+spec[k].name+" / "+message);
    };
    // Reproduce scrolling out over the starting shore at the reported window size.
    r.resize(2000,1169,v);
    action(Start);mouse={v.w*.5f,v.h*.5f};
    for(int i=0;i<6;++i){zoom(1/.82f);play(4);}
    record="build/shore-zoom.bmp";draw();
    if(v.screen({0,96}).x>1||v.screen({30,H}).z<v.h-165)
        throw std::runtime_error("Camera drifted past the shore. Left edge at "+
            std::to_string(v.screen({0,96}).x)+" of "+std::to_string(v.w));
    for(int i=0;i<10;++i)zoom(1/.84f);
    play(7);
    auto checkMap=[&](){
        ensure(v.overview()&&dist(v.center,game.nav.middle)<.01f&&v.pitch>.999f);
        V end=game.nav.middle*2;
        for(auto corner:{V{0,0},V{end.x,0},end,V{0,end.z}}){
            auto px=v.screen(corner);
            ensure(px.x>=0&&px.x<=v.w&&px.z>=View::top&&px.z<=v.h-View::bottom);
        }
    };
    checkMap();
    for(auto size:{V{1024,640},V{1920,1080},V{2000,1169}}){
        r.resize(UINT(size.x),UINT(size.z),v);
        navigate(.1f,{1,1},false);checkMap();
    }
    mouse=v.miniPoint({82,57});mouseDown(1,false);mouseUp(1);
    ensure(v.span<75&&dist(v.center,{82,57})<.1f);
    V local=v.center;float oldSpan=v.span;
    key('M');checkMap();key('M');
    ensure(v.span==oldSpan&&dist(local,v.center)<.01f);
    V target{71,61};
    mouse=v.screen(target,game.nav.height(target));zoom(.84f);
    navigate(.016f,{},false);ensure(v.span>oldSpan*.84f&&v.span<oldSpan);
    play(5);
    ensure(dist(v.world(mouse),target)<.03f);
    for(int button:{2,3}){
        mouse={v.w*.5f,v.h*.5f};mouseDown(button,false);local=v.center;
        mouse.x+=90;navigate(.02f,{},false);mouseUp(button);
        ensure(v.center.x<local.x-2&&drag==0&&first()->orders.empty());
    }
    mouse={v.w-1,v.h*.5f};local=v.center;
    navigate(.04f,{},true);ensure(dist(local,v.center)<.01f);
    navigate(.12f,{},true);ensure(v.center.x>local.x);
    key(VK_F2);local=v.center;navigate(.5f,{},true);ensure(dist(local,v.center)<.01f);
    key(VK_F2);navigate(.1f,{-1,0},false);ensure(v.center.x<local.x);
    // The mouse starts steering well before the physical edge. It freezes
    // over a clickable unit, while dragging, on the HUD and after map toggles.
    auto steerMouse=[&](float x,float z){
        mouse={x*v.w,View::top+z*v.playHeight()};
        for(int i=0;i<12;++i)navigate(.02f,{},true);
    };
    v.center={92,62};v.span=48;v.adjust();local=v.center;
    steerMouse(.13f,.5f);ensure(v.center.x<local.x-2);local=v.center;
    steerMouse(.87f,.5f);ensure(v.center.x>local.x+2);local=v.center;
    steerMouse(.5f,.11f);ensure(v.center.z<local.z-2);local=v.center;
    steerMouse(.12f,.89f);ensure(v.center.z>local.z+2&&v.center.x<local.x-2);
    record="build/mouse-pan.bmp";draw();
    local=v.center;steerMouse(.5f,.5f);
    mouse=v.miniPoint({5,15});navigate(.5f,{},true);ensure(dist(local,v.center)<.01f);
    auto& engineer=game.add(0,Engineer,v.center+V{18,0});
    mouse=v.screen(engineer.p,v.area.height(engineer.p)+engineer.type().size*.53f);
    navigate(.5f,{},true);ensure(dist(local,v.center)<.01f);
    mouseDown(1,false);mouseUp(1);ensure(first()==&engineer);
    key('M');navigate(.5f,{},true);checkMap();
    mouse=v.screen(engineer.p,v.area.height(engineer.p)+engineer.type().size*.53f);
    mouseDown(1,false);mouseUp(1);ensure(first()==&engineer&&!v.overview()&&dist(v.center,engineer.p)<.1f);
    key('M');steerMouse(.99f,.5f);checkMap();
    steerMouse(.99f,.5f);ensure(!v.overview()&&v.center.x>v.area.middle.x);
    v.targetSpan=0;v.span=48;v.adjust();
    for(auto p:{V{0,0},V{0,H},V{W,0},V{W,H}}){
        v.focus(p);v.yaw=.55f;v.tilt=-.12f;v.adjust();
        for(auto pixel:{V{0,View::top},V{v.w,View::top},V{0,v.h-View::bottom},V{v.w,v.h-View::bottom}}){
            auto ground=v.world(pixel);
            ensure(ground.x>=-2&&ground.z>=-2&&ground.x<=W+2&&ground.z<=H+2);
        }
    }
    log<<"Passed wheel anchor, shore bounds, overhead map, resize, minimap, mouse pan, unit focus and drag controls.\n";
    action(Reset);r.resize(1440,850,v);
    action(Start);
    game.command(*first(),{46,95});
    for(int i=0;i<50&&game.pickups.empty();i++)play(1);
    ensure(!game.pickups.empty());
    int gains=game.team[0].recovered();
    mouse={96,27};record="build/harvest.bmp";draw();draw();
    ensure(gains>0&&game.team[0].recovered()==gains);
    game.add(0,Factory,{40,100});game.add(0,Factory,{26,100});
    game.add(0,Power,{12,106});game.economy();
    key('Z');draw();click(AllSites);ensure(selected.size()==2);
    draw();click(BatchFive);click(Buy+Tank);play(30);
    auto sites=producers();
    ensure(sites.size()==2&&sites[0]->queue.size()==3&&sites[1]->queue.size()==2);
    ensure(game.producing(*sites[0])&&game.producing(*sites[1]));
    v.center={32,100};v.adjust();mouse={50,130};record="build/parallel.bmp";draw();
    click(Cancel);ensure(sites[0]->queue.size()==2);click(Repeat);
    ensure(sites[0]->repeat&&sites[1]->repeat);click(BatchTen);click(Buy+Raider);
    ensure(sites[0]->queue.size()==7&&sites[1]->queue.size()==7);
    log<<"Passed salvage and parallel orders across two powered factories.\n";
    action(Reset);action(Start);
    game.bots[1]=false;
    {
        auto& unit=game.add(0,Tank,{30,103});
        auto& escort=game.add(0,Engineer,{24,100});
        selected={unit.id,escort.id};draw();click(DefenseMode);click(AttackMode);
        ensure(unit.stance==Stance::Attack&&escort.stance==Stance::Defense);
        key(VK_F3);ensure(unit.stance==Stance::Balanced&&escort.stance==Stance::Balanced);
        selected={unit.id};key(VK_F4);draw();click(QueueMode);
        ensure(queueMode&&unit.stance==Stance::Defense);
        for(V at:{V{37,103},V{43,98},V{37,89},V{26,89},V{18,95}}){
            mouse=v.screen(at,v.area.height(at));mouseDown(2,false);mouseUp(2);
        }
        ensure(unit.orders.size()==5);
        game.economy();play(3);record="build/orders.bmp";draw();
        key('Q');ensure(!queueMode&&!idleOpen);
        click(IdlePanel);ensure(idleOpen);
        for(int i=0;i<7;++i)game.add(0,Raider,{9.f+i*3,108});
        game.economy();draw();click(IdleNextPage);draw();ensure(idlePage==1);
        click(IdlePrevPage);draw();click(IdleUnit+escort.id);ensure(first()==&escort&&!idleOpen);
        for(int i=0;i<200&&completed.empty();++i)play(1);
        ensure(completed.count(unit.id)&&game.idle(unit));
        draw();click(IdlePanel);mouse={55,84};record="build/idle.bmp";draw();
        click(Finished);ensure(first()==&unit&&!idleOpen&&completed.empty());
        key('I');ensure(first()==&escort);
        key('Q');place(Power,{40,100});ensure(escort.orders.size()==1);
        key('X');play(1);ensure(!queueMode&&completed.empty()&&escort.orders.empty());
        mouse={660,358};v.focus(game.seams[0]);v.span=15;v.tilt=-.23f;v.adjust();
        record="build/sculta.bmp";draw();ensure(!r.batches[Ore].empty());
    }
    log<<"Passed queued orders, stance controls, idle paging, completion, stop and resource model.\n";
    action(Reset);action(Start);
    game.bots[1]=false;
    game.add(0,Power,{20,105});game.add(0,Factory,{40,100});game.economy();
    game.team[0].metal=1200;key('B');draw();click(Construct+ShieldHub);
    V hubSite{34,96};
    mouse=v.screen(hubSite,v.area.height(hubSite));mouseDown(1,false);mouseUp(1);
    ensure(!build&&game.find(0,ShieldHub,false));play(155);
    key('Z');draw();click(Buy+ShieldPack);play(105);
    auto* carrier=game.find(0,ShieldPack);auto* hub=game.find(0,ShieldHub);
    ensure(hub&&carrier&&carrier->mobile());
    auto& damaged=game.add(0,Tank,{24,90});auto& service=game.add(0,Depot,{19,90});
    damaged.hp-=95;
    selected={hub->id};v.center={33,94};v.span=58;v.adjust();
    mouse={42,165};play(3);
    game.hit(damaged,170);play(1);ensure(hub->shield<600&&damaged.repairFlash>0);
    record="build/shield.bmp";draw();ensure(r.batches[Renderer::Dome].size()==2);
    selected={service.id};record="build/repair.bmp";draw();
    selected={carrier->id};v.focus(carrier->p);v.span=22;v.adjust();record="build/pack.bmp";draw();
    auto& aa=game.add(0,Truck,{27,87});
    auto& contact=game.add(1,Jet,{30,89});contact.sight=2;
    v.focus({30,94});v.span=55;v.adjust();
    mouse=v.screen(contact.p,v.area.height(contact.p)+airY(Jet)+.53f);hover=contact.id;
    selected={damaged.id};game.command(damaged,{55,94});
    order(mouse,mouse,false,false);
    ensure(damaged.orders.front().focus==0&&notice>0);
    record="build/forecast.bmp";draw();
    ensure(previewTarget()==&contact);
    auto preview=game.estimate(selected,contact);
    ensure(preview.chance==0&&preview.addId==aa.id&&preview.improved>0);
    key('G');ensure(selected.size()==2&&selected.back()==aa.id&&aa.orders.empty());
    contact.sight=1;ensure(!previewTarget());contact.sight=2;
    notice=0;
    record="build/roles.bmp";draw();order(mouse,mouse,false,false);
    ensure(damaged.orders.front().focus==0&&aa.orders.front().focus==contact.id);
    auto& beacon=game.beacons[0];
    auto& ally=game.add(0,Tank,beacon.p+V{-3,0});
    auto& opponent=game.add(1,Raider,beacon.p+V{4,2});opponent.sight=2;
    selected={ally.id};v.focus(beacon.p);v.span=46;v.adjust();
    mouse=v.screen(opponent.p,v.area.height(opponent.p)+.6f);hover=opponent.id;
    ensure(previewTarget()==&opponent);
    record="build/forecast-land.bmp";draw();
    for(int i=0;i<47;++i)game.score();
    ensure(beacon.contested&&beacon.balance()==1&&beacon.claim>0);
    selected={aa.id,damaged.id};v.focus(beacon.p);v.span=41;v.adjust();
    mouse=v.beaconLabel(beacon.p);notice=0;hover=0;
    mouseDown(2,false);mouseUp(2);
    for(int id:selected)ensure(dist(game.get(id)->orders.front().p,beacon.p)<Beacon::radius);
    selected={ally.id,damaged.id,aa.id};record="build/capture.bmp";draw();
    opponent.hp=0;
    play(22);ensure(game.beacons[0].owner==0&&changedBeacon==0&&beaconTimer>0);
    mouse={95,168};record="build/secured.bmp";draw();
    v.focus(game.nav.home(0));click(Jump);ensure(dist(v.center,beacon.p)<8);
    log<<"Passed weighted beacon display and group gathering inside the ring.\n";
    key('Z');draw();click(Buy+Tank);
    log<<"Passed battle estimate, G to add an idle unit, hidden contact and mixed selection targeting.\n";
    game.bots[1]=true;
    log<<"Passed shield construction, carrier production, dome rendering, interception and repair.\n";
    action(Reset);ensure(batch==1);
    advance(.01f);record="build/menu.bmp";draw();
    for(int i:{1,2,0}){
        click(MapChoice+i);advance(.01f);
        if(i==2)record="build/frost-menu.bmp";
        draw();click(Level+i);draw();click(Start);
        ensure(int(game.nav.id)==i&&int(game.difficulty)==i&&v.area.id==game.nav.id);
        ensure(game.all.size()==2&&game.nav.N==int(game.cover.size()));
        ensure(dist(first()->p,game.nav.home(0))<.1f);
        mouse=v.screen(first()->p);advance(.05f);
        if(i==2)record="build/snow.bmp";draw();
        key('M');checkMap();record=i==1?"build/narrows.bmp":i==2?"build/divide.bmp":"build/sound.bmp";draw();
        mouse=v.miniPoint(game.nav.middle);
        mouseDown(1,false);mouseUp(1);ensure(dist(v.center,game.nav.middle)<1);
        action(Reset);advance(.01f);draw();
    }
    click(Level+1);draw();
    log<<"Passed all three map choices, AI selection, map extents and minimap jumps.\n";
    for(int map:{1,2,3,4,0})for(bool fixed:{false,true}){
        r.resize(fixed?1024:1440,fixed?640:850,v);
        draw();click(MapChoice+map);
        draw();click(fixed?FixedHQ:Headquarters);advance(.01f);draw();click(Practice);
        ensure(game.practice&&game.bots[1]&&lesson==Orientation&&game.stationary==fixed);
        auto next=[&](Lesson step){
            if(!lessonDone())throw std::runtime_error(string(game.nav.name())+
                (fixed?" fixed":" mech")+" incomplete lesson "+std::to_string(lesson)+" / "+message);
            draw();click(LessonNext);ensure(lesson==step);
        };
        next(FirstWorker);draw();click(LessonBack);ensure(lesson==Orientation);
        next(FirstWorker);draw();click(Buy+Engineer);play(105);
        next(FirstMine);ensure(first()->k==Engineer);
        key('B');mouse={562,371};record=fixed?"build/learn-small.bmp":"build/learn.bmp";draw();
        click(Construct+Mine);mouse=v.screen(game.seams[0],v.area.height(game.seams[0]));
        mouseDown(1,false);mouseUp(1);play(155);
        next(FirstReactor);place(Power,game.nav.local({24,106},0));play(190);
        next(FirstFactory);place(Factory,game.nav.local({40,100},0));play(255);
        next(FirstTank);ensure(first()->k==Factory);draw();click(Buy+Tank);play(120);
        next(FirstOrders);ensure(first()->k==Tank);
        draw();click(QueueMode);
        for(V at:{game.nav.local({36,91},0),game.nav.local({31,90},0)}){
            mouse=v.screen(at,v.area.height(at));mouseDown(2,false);mouseUp(2);
        }
        key('Q');ensure(first()->orders.size()==2);
        next(FirstStance);draw();click(DefenseMode);ensure(first()->stance==Stance::Defense);
        next(FirstBeacon);ensure(first()->k==Tank);
        mouse=v.beaconLabel(game.beacons[0].p);mouseDown(2,false);mouseUp(2);
        ensure(first()->orders.front().beacon==0);
        play(1050);record="build/learn-beacon.bmp";draw();
        next(Ready);ensure(!game.team[1].units&&game.team[0].points==500&&game.team[1].points==500);
        draw();click(Start);ensure(!game.practice&&game.bots[1]&&game.stationary==fixed);
        ensure(game.time==0&&game.all.size()==2&&!practicedOrders&&!practicedStance);
        play(250);ensure(game.all.size()>2);
        action(Reset);advance(.01f);draw();
    }
    r.resize(1440,850,v);draw();click(Practice);draw();click(Reset);
    ensure(menu&&!game.practice);advance(.01f);draw();
    log<<"Completed practice on five maps with both HQ types, fresh deployment and AI restart.\n";
    for(int option:{FlagMode,HillMode,SiegeMode}){
        click(option);draw();click(Start);
        if(option==FlagMode){
            ensure(game.mode==MatchMode::Flags);
            auto& runner=game.add(0,Raider,game.flags[1].home+V{-10,0});
            selected={runner.id};draw();click(TheirFlag);
            mouse=v.flagLabel(game.flags[1].p);mouseDown(2,false);mouseUp(2);
            play(10);ensure(game.flags[1].carrier==runner.id);
            notice=0;mouse={400,370};record="build/flags.bmp";draw();
            click(OurFlag);ensure(dist(v.center,game.flags[0].p)<8);
            key(VK_F1);draw();click(ManualModes);record="build/modes.bmp";draw();key(VK_F1);
        }else if(option==HillMode){
            ensure(game.mode==MatchMode::Hill);
            auto& leader=game.add(0,Raider,game.beacons[2].p);selected={leader.id};
            v.focus(leader.p);play(80);ensure(game.team[0].hillTicks>0);
            notice=0;record="build/hill.bmp";draw();
        }else{
            ensure(game.mode==MatchMode::Siege);
            game.hit(*first(),200);record="build/siege.bmp";draw();
        }
        MatchMode chosen=game.mode;
        game.ticks=chosen==MatchMode::Siege?17999:11999;play(1);
        ensure(game.winner>=0);draw();click(Start);
        ensure(game.mode==chosen&&!game.ticks&&game.all.size()==2&&!game.team[0].captures&&!game.team[0].hillTicks);
        action(Reset);advance(.01f);draw();
    }
    log<<"Passed flag navigation, hill timer, siege HUD, mode endings and rematches.\n";
    for(int i:{3,4}){
        click(MapChoice+i);advance(.01f);draw();
        click(PlayerCount+1);draw();ensure(game.players==3);
        click(PlayerCount+2);advance(.01f);
        record=i==3?"build/badlands-menu.bmp":"build/delta-menu.bmp";draw();
        click(Start);
        ensure(game.players==4&&game.mode==MatchMode::Frontier&&game.all.size()==4);
        v.focus(game.beacons[0].p);v.span=51;v.adjust();
        game.add(0,Raider,game.beacons[0].p+V{2,1});play(95);
        ensure(game.team[0].outpostTicks>0);
        mouse={100,140};record=i==3?"build/badlands.bmp":"build/delta.bmp";draw();
        key('M');checkMap();record=i==3?"build/badlands-map.bmp":"build/delta-map.bmp";draw();
        game.team[2].outpostTicks=21000;game.ticks=23999;play(1);
        ensure(game.winner==2);record="build/frontier-end.bmp";draw();
        click(Start);ensure(game.players==4&&game.winner<0&&!game.team[2].outpostTicks);
        action(Reset);advance(.01f);draw();
    }
    click(MapChoice);advance(.01f);draw();ensure(game.players==2&&game.mode==MatchMode::Classic);
    log<<"Passed Frontier selection, scoring, map bounds, third-side victory and rematch.\n";
    click(Mode);draw();
    click(FixedHQ);advance(.01f);draw();click(Start);
    ensure(game.all.size()==2&&first()&&first()->fixed&&!first()->mobile());
    v.span=29;v.tilt=-.19f;v.adjust();record="build/anchor.bmp";draw();
    click(Buy+Engineer);ensure(first()->job==Job::Running&&game.team[0].reserved==1);
    play(63);record="build/engineer-ready.bmp";draw();key('E');ensure(first()&&first()->k==Engineer);
    key('H');key('B');ensure(first()->k==Engineer&&build&&ghost==-1);draw();
    click(Construct+Mine);ensure(ghost==Mine);mouse=v.screen(game.seams[0]);record="build/build-menu.bmp";draw();key(VK_ESCAPE);
    key('H');draw();click(LocalPower);ensure(ghost==Power&&first()->fixed);
    v.span=60;v.tilt=0;v.adjust();V reactor{24,106};
    mouse=v.screen(reactor,game.nav.height(reactor));mouseDown(1,false);mouseUp(1);play(84);
    ensure(game.find(0,Power)&&game.team[0].cap==18);
    action(Reset);advance(.01f);draw();click(Headquarters);advance(.01f);draw();
    // No opponent in this scripted tour. A contest can validly block the capture
    // while testing boat selection. Separate scenarios cover contested beacons.
    game.bots[1]=false;
    click(Start);record="build/play.bmp";draw();
    ensure(game.all.size()==2&&first()&&first()->k==HQ&&first()->mobile());
    key(VK_SPACE);advance(.5f);ensure(game.time==0);key(VK_SPACE);
    place(Mine,game.seams[0]);play(110);
    ensure(game.find(0,Mine)&&game.team[0].income==6);
    place(Factory,{40,100});play(195);
    ensure(game.find(0,Factory)&&game.team[0].freePower()==4);
    key('Z');draw();click(Buy+Tank);click(Repeat);ensure(first()->queue.size()==1&&first()->repeat);
    play(36);mouse={50,120};record="build/queue.bmp";draw();
    v.span=23;v.tilt=-.17f;v.yaw=2.42f;v.adjust();
    auto cursor=v.screen(first()->p,game.nav.height(first()->p));
    ensure(dist(v.world(cursor),first()->p)<.02f);
    record="build/assembly.bmp";draw();
    ensure(game.producing(*first())&&r.batches[Tank].size()==1);
    v.span=48;v.tilt=v.yaw=0;v.center={31,94};v.adjust();
    play(114);mouse={188,29};record="build/power.bmp";draw();
    ensure(first()->job==Job::Power&&game.team[0].units==2&&game.team[0].freePower()==0);
    click(Repeat);key('H');v.span=60;v.center={31,98};v.adjust();
    place(Power,{24,106});play(140);
    ensure(game.find(0,Power)&&game.producing(*game.find(0,Factory)));
    play(80);ensure(game.team[0].units==3&&game.team[0].freePower()==10);
    key('M');selected.clear();
    for(auto& unit:game.all)if(unit.k==Tank&&unit.side==0)selected.push_back(unit.id);
    ensure(selected.size()==3);
    order(v.screen({54,95},game.nav.height({54,95})),v.screen({67,92},game.nav.height({67,92})),true,false);
    float lineLength=0;
    for(int i:selected)for(int j:selected)
        lineLength=max(lineLength,dist(game.get(i)->orders.front().p,game.get(j)->orders.front().p));
    ensure(lineLength>12);
    key('X');ensure(first()->orders.empty());
    key('H');draw();click(Buy+Engineer);play(65);key('E');
    ensure(first()&&first()->k==Engineer);
    v.center={38,90};v.span=68;v.adjust();place(Mine,game.seams[1]);play(155);
    Entity* rig=nullptr;
    for(auto& mine:game.all)if(mine.k==Mine&&!mine.side&&mine.wet)rig=&mine;
    ensure(rig&&rig->up()&&rig->model()==Rig&&game.team[0].income==12);
    mouse={50,120};hover=0;
    v.center=rig->p;v.span=23;v.tilt=-.21f;v.yaw=.66f;v.adjust();
    selected={rig->id};record="build/rig.bmp";draw();
    key('E');key(VK_HOME);v.span=52;v.adjust();
    for(int i=0;i<200&&game.team[0].metal<spec[Yard].cost;++i)advance(.1f);
    place(Yard,{34,75});play(160);
    ensure(game.find(0,Yard));key('C');draw();click(Buy+Boat);play(55);
    auto* boat=game.find(0,Boat);ensure(boat);
    mouse=v.screen(boat->p,game.nav.height(boat->p));mouseDown(1,false);mouseUp(1);
    ensure(first()==boat);
    mouse=v.screen(game.beacons[1].p);mouseDown(2,false);mouseUp(2);ensure(!boat->orders.empty());
    key('M');play(110);
    ensure(game.team[0].held>0&&game.team[0].income>=13);
    record="build/map.bmp";draw();
    r.resize(1024,640,v);key(VK_F1);record="build/help.bmp";draw();
    auto pausedTick=game.ticks;
    click(ManualRoles);ensure(manual==ManualRoles);record="build/guide-roles.bmp";draw();
    key(VK_TAB);ensure(manual==ManualField);record="build/guide-field.bmp";draw();
    play(3);ensure(game.ticks==pausedTick);click(ManualControls);ensure(manual==ManualControls);key(VK_F1);
    key('H');v.span=21;v.tilt=-.26f;v.yaw=-1.88f;v.adjust();record="build/mech.bmp";draw();
    game.hit(*game.find(1,HQ),5000);advance(.1f);ensure(game.winner<0);
    game.ticks=12000;advance(.1f);
    game.hit(*game.find(1,HQ),5000);advance(.1f);ensure(game.winner==0);draw();
    game.bots[1]=true;
    click(Start);ensure(game.winner<0&&game.time==0&&game.all.size()==2&&first()==game.find(0,HQ));
    action(Reset);advance(.01f);draw();click(Mode+20);click(Start);
    ensure(game.blitz()&&game.winner<0&&!game.stationary&&game.all.size()==2);
    log<<"Passed both HQ starts, first engineer, power wait and restart, three tanks, rig, patrol, rematch and Blitz.\n";
    r.resize(1920,1080,v);v.span=v.maxSpan();v.center=game.nav.middle;v.adjust();
    for(int i=0;i<320;++i)game.add(i%2,Kind((i/2)%12),{9.f+float(i%40)*4,15.f+float(i/40)*11}).sight=2;
    draw();ensure(r.overviewTerrain&&r.batches[Tank].empty());
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<18;i++){clock+=.02f;if(i==17)record="build/load.bmp";draw();}
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    log<<"Client checks passed, "<<(r.software?"WARP":"D3D hardware")<<", 18 stress frames including readback in "<<seconds<<" s\n";
}
