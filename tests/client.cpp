#include "app.h"
#include <chrono>
#include <fstream>
#include <filesystem>

using namespace riven;
#include "convoy_site.h"
#include "benchmark_client.h"
#define ensure(ok) do { if(!(ok))throw std::runtime_error("Client line "+std::to_string(__LINE__)+": "+#ok); } while(false)

void App::testClient(){
    std::ofstream log("build/client.txt");
    log<<"Abner "<<ABNER_BUILD<<"\n";
    wchar_t title[128]{};
    ensure(GetWindowTextW(window,title,128)>0&&std::wstring(title)==ABNER_TITLE);
    ensure(string(ABNER_BUILD).find("v" ABNER_RELEASE " + ")==0);
    constexpr int W=192,H=120; // Original Riven Sound only

    auto click=[&](int id){
        for(auto b:buttons)if(b.id==id){
            mouse={b.rect.x+b.rect.w/2,b.rect.y+b.rect.h/2};mouseDown(1,false);mouseUp(1);return;
        }
        throw std::runtime_error("Expected button "+std::to_string(id));
    };
    auto chooseMap=[&](int index){
        click(BrowseMaps);draw();ensure(menu&&maps.open());
        click(MapChoice+index);
        ensure(!maps.open()&&menu&&int(game.nav.id)==index&&v.area.id==game.nav.id);
    };
    r.resize(1440,850,v);
    #include "campaign_client.h"
    #include "command_client.h"
    #include "academy_client.h"
    #include "diplomacy_client.h"
    #include "types_client.h"
    #include "living_client.h"
    {
        // Verify the same pause, disk, profile and restoration path as play.
        namespace fs=std::filesystem;
        std::wstring previous(32768,L'\0');
        auto len=GetEnvironmentVariableW(L"LOCALAPPDATA",previous.data(),DWORD(previous.size()));
        ensure(len<previous.size());previous.resize(len);
        auto root=fs::temp_directory_path()/(L"Abner-UI-"+std::to_wstring(GetCurrentProcessId())+
            L"-"+std::to_wstring(GetTickCount64()));
        ensure(fs::create_directory(root)&&SetEnvironmentVariableW(L"LOCALAPPDATA",root.c_str()));
        isolatedSaves=true;
        #include "strategic_client.h"
        #include "duel_client.h"
        auto original=game.nav.id;auto before=game.mode;auto diff=game.difficulty;
        auto optionsBefore=prefs;auto oldChallenge=challenge;
        int slot=profiles.active;auto& c=commander();c=Commander{};
        r.resize(1024,620,v);
        action(TitleScreen);advance(.02f);key(VK_F10);ensure(options);
        draw();click(QualitySetting);draw();click(ContrastSetting);
        ensure(tuning.quality==2&&r.quality==2&&r.contrast);
        draw();click(EditControls);key('B');key('Z');
        ensure(tuning.mapKey('Z')=='B'&&tuning.mapKey('B')=='Z');
        FieldSettings savedKeys;savedKeys.load();
        ensure(savedKeys.quality==2&&savedKeys.contrast&&savedKeys.bindings==tuning.bindings);
        record="build/remap.bmp";draw();click(DefaultControls);key(VK_ESCAPE);
        ensure(tuning.mapKey('Z')=='Z'&&!tuning.editing);
        draw();click(ExportReport);
        ensure(fs::exists(root/L"Abner"/L"diagnostics.txt"));
        record="build/options.bmp";draw();click(ContrastSetting);
        draw();click(QualitySetting);ensure(r.quality==0);
        draw();click(QualitySetting);key(VK_ESCAPE);
        ensure(!options&&r.quality==1&&!r.contrast);
        log<<"Display profiles, key swaps, local report and controls reload passed\n";
        draw();click(CareerScreen);
        ensure(page==FrontPage::Career);record="build/career.bmp";draw();
        c.xp=24080;
        click(CareerTab+1);draw();click(SkillChoice);draw();click(NextGift);draw();
        ensure(c.skills[0]==1&&c.gift==1&&!careerError[slot]);
        record="build/skills.bmp";draw();click(CareerTab+2);record="build/challenges.bmp";draw();
        click(CareerTab+3);draw();click(NextPaint);draw();click(NextSkin);
        record="build/armory.bmp";draw();click(CareerTab);draw();click(SeedInput);
        for(char digit:string("42156"))key(digit);key(VK_RETURN);ensure(seed==42156);
        draw();click(CycleRival);draw();click(CareerStart);
        ensure(game.career.enabled&&game.career.rival==1&&game.nav.seed==42156&&game.find(0,Field));
        ensure(game.team[0].crystals==5&&game.find(0,HQ)->tier==2);
        auto pos=game.find(0,Engineer)->p;
        selected={game.find(0,Engineer)->id};
        for(int i=0;i<4;++i)selected.push_back(game.add(0,Engineer,pos+V{1.f+i,-1}).id);
        game.economy();for(int i=0;i<6;++i)game.step();
        ensure(crewBonus(game,*first())==20&&first()->cohesion);
        groups[2]=selected;v.focus(pos);key(VK_END);record="build/engineers.bmp";draw();
        click(CrewMenu);draw();click(CrewSite);draw();click(CrewSite+2);draw();click(CrewSite+4);
        record="build/tasks.bmp";draw();click(CrewCapture);
        int stops=0,route=0;
        for(int n:selected)for(auto& o:game.get(n)->orders){
            ensure(o.beacon==0||o.beacon==2||o.beacon==4);
            route|=1<<o.beacon;++stops;
        }
        ensure(!crewPanel&&stops==3&&route==21);key('J');draw();click(CrewPower);
        ensure(!crewPanel&&first()->hasBuildOrders());
        auto previousSites=first()->orders.size();
        ensure(previousSites&&first()->orders.back().planned==Power);
        auto deposits=freeDeposits(game,*first(),pos,int(game.seams.size()));
        ensure(!deposits.empty());
        key('J');draw();click(CrewExtractAll);
        size_t assigned=0;
        for(int id:selected)for(auto& order:game.get(id)->orders)if(order.planned==Mine)++assigned;
        ensure(!crewPanel&&assigned==deposits.size()&&first()->orders.size()>=previousSites);
        ensure(first()->orders[previousSites-1].planned==Power);
        record="build/crew-orders.bmp";draw();
        key(VK_SPACE);record="build/save.bmp";draw();click(SaveRun);
        ensure(hasSave()&&checkpointId&&hasCheckpoint(slot));draw();click(AskLeave);draw();click(ConfirmLeave);
        ensure(menu&&page==FrontPage::Career);key(VK_ESCAPE);advance(.03f);
        record="build/continue-save.bmp";draw();
        key(VK_F9);ensure(browsing);record="build/save-slots.bmp";draw();click(CloseSaves);draw();click(ResumeRun);
        ensure(!menu&&selected.size()==5&&groups[2]==selected&&game.nav.seed==42156&&first()->hasBuildOrders());
        ensure(game.career.skills[0]==1&&game.ticks==6);
        key(VK_SPACE);draw();click(BrowseSaves);draw();click(ChooseSave+1);
        ensure(!browsing&&hasCheckpoint(slot,1));key(VK_SPACE);
        for(int i=0;i<4;++i)suspendBattle(-1,true);
        for(int i=3;i<6;++i)ensure(hasCheckpoint(slot,i));
        scanSaves(slot);ensure(shelves[slot][4].key==checkpointId);
        // Truncate the newest recovery and verify that all older slots survive.
        int newest=3;
        for(int i=4;i<saveBanks;++i)if(shelves[slot][i].written>shelves[slot][newest].written)newest=i;
        auto file=root/L"Abner"/(L"checkpoint-"+std::to_wstring(slot+1)+L"-"+std::to_wstring(newest)+L".bin");
        std::ofstream(file,std::ios::binary|std::ios::trunc)<<"bad";
        scanSaves(slot);ensure(!shelves[slot][newest].key&&hasSave());
        for(int i=3;i<saveBanks;++i)if(i!=newest)ensure(shelves[slot][i].key==checkpointId);
        suspendBattle(-1,true);ensure(shelves[slot][newest].key==checkpointId);
        log<<"Passed three manual slots, rotating autosaves and shared match identity.\n";
        {
            auto& unit=game.add(0,Engineer,pos);
            selected={unit.id};key('J');draw();click(NearestLess);draw();click(NearestSend);
            ensure(!crewPanel&&unit.orders.size()==2);nearestPosts=5;
            unit.orders.clear();key('K');ensure(placingPulse());
            mouse=v.screen(pos,game.nav.height(pos));updatePreview();
            record="build/defenses.bmp";draw();mouseDown(1,false);mouseUp(1);
            ensure(unit.orders.size()==1&&unit.orders.front().pulse==0);unit.orders.clear();
            auto& field=*game.find(0,Field);
            game.team[0].metal=2500;game.add(0,Power,pos+V{10,-8});game.economy();
            selected={field.id};record="build/airlift.bmp";draw();click(BuyLoaded);
            ensure(field.queue.size()==1&&field.queue.front().loaded);
            field.built=34;game.industry(field);
            auto* cargo=game.find(0,Ferry);
            ensure(cargo&&game.cargoCount(*cargo)==4&&game.armies[0].trained[Tank]==2);
            selected={cargo->id};record="build/ready-drop.bmp";draw();
            selected={unit.id};v.focus(pos);draw();click(Relocate);
            ensure(relocating==unit.id);
            V dest=pos;
            for(int n=0;n<24;++n){
                dest=pos+V{cosf(n*.3f),sinf(n*.3f)}*9;
                if(game.relocate(unit,dest,false).empty())break;
            }
            float metal=game.team[0].metal;
            mouse=v.screen(dest,game.nav.height(dest));record="build/relocate.bmp";draw();
            mouseDown(1,false);mouseUp(1);
            ensure(!relocating&&game.team[0].metal==metal-relocateCost(unit));
            auto& sub=game.add(0,Sub,game.harbor[0]);selected={sub.id};v.focus(sub.p);
            game.ticks=Orbit::first;game.time=game.ticks*dt;
            draw();click(OrbitCargo);ensure(game.orbit.science);
            draw();click(TidalSurge);ensure(surging(sub,game.ticks));
            record="build/tide.bmp";draw();click(OrbitFocus);
            record="build/orbit.bmp";draw();ensure(game.orbit.site(game)>=0);
            game.armies[1].trained[Boat]=4;game.armies[1].trained[Sub]=2;
            game.armies[1].trained[Jet]=3;game.armies[1].trained[Engineer]=3;
        }
        // Crossing all three honor thresholds together pays once. The local
        // test profile is isolated from the player's actual career.
        c.veterans=24;c.salvage=4999;
        auto& boss=game.add(1,Behemoth,pos+V{13,0});
        boss.tier=2;boss.merit=6;boss.sight=2;
        auto prize=game.bountyFor(0,boss);ensure(prize.metal&&prize.xp);
        game.hit(boss,100000,0);
        game.armies[0].combat.salvage+=52;
        game.ticks+=400;timeline.sample(game);game.ticks+=400;game.finish(0,"Verified result");
        feedback(game.ticks,-1);auto xp=c.xp;feedback(game.ticks,-1);
        ensure(c.xp==xp&&xp>24080&&!hasCheckpoint(slot)&&c.history.size()==1);
        advance(.2f);record="build/awards.bmp";draw();click(ArmyPanel);
        ensure(showArmy&&c.history.front().armies[0].trained[Ferry]==1);
        ensure((reward.medals&448)==448&&reward.combat>=prize.xp&&c.history.front().economy);
        record="build/army.bmp";draw();click(ArmyMetric+4);
        ensure(armyMetric==4&&!trends);
        record="build/economy.bmp";draw();key(VK_TAB);ensure(trends);
        key('E');ensure(!trends&&armyMetric==4);key('1');ensure(armyMetric==0);
        draw();click(ArmyMetric+2);draw();click(ArmySide+1);
        ensure(armyMetric==2&&armySide==1);
        key(VK_ESCAPE);ensure(!showArmy);draw();click(CareerReport);
        record="build/rewards.bmp";draw();click(CareerReport);draw();click(Reset);
        ensure(page==FrontPage::Career&&menu);draw();click(CareerTab+4);
        draw();click(CareerTab+2);record="build/honors.bmp";draw();
        click(CareerTab+3);draw();click(NextTitle);ensure(c.title>0);
        for(int i=0;i<medalCount&&c.title!=medalCount;++i)action(NextTitle);
        ensure(c.title==medalCount);action(NextTitle);ensure(c.title==0);
        draw();click(CareerTab+4);
        draw();click(PlayRecord);advance(.33f);ensure(frame==1);record="build/history.bmp";draw();
        click(CareerTab);draw();click(ConquestScreen);
        record="build/world.bmp";draw();click(WorldStart);
        ensure(game.career.province==0&&game.nav.seed==0);game.step();game.finish(0,"First victory");feedback(0,-1);
        draw();click(Start);ensure(menu&&page==FrontPage::Conquest&&c.world.owned()==1);
        key(VK_ESCAPE);c.xp=49000;draw();click(EliteStart);draw();click(CampaignStart);
        ensure(game.career.elite==0&&game.difficulty==Difficulty::Hard&&game.find(1,HQ)->tier==2);
        game.step();game.finish(0,"Elite");feedback(0,-1);ensure(c.elite==1&&reward.elite==600);
        action(Reset);action(TitleScreen);key('R');draw();click(CareerTab+1);draw();click(CareerTab+6);ensure(careerTab==6);
        c.xp=73750;c.ribbons[0]=7;c.ribbons[1]=4;c.tourProgress[0]=1;c.tourProgress[1]=9;
        draw();click(TourTitle);draw();click(CareerTab+3);
        c.paint=5;draw();click(NextPaint);draw();click(NextPaint);ensure(c.paint==7);
        draw();click(CareerTab+6);record="build/tours.bmp";
        draw();ensure(c.level()==74&&c.stars()==4&&c.serviceTitle==1&&!careerError[slot]);
        Commander reloaded;ensure(reloaded.load(slot,{})&&reloaded.world.owned()==1&&reloaded.xp==73750&&reloaded.serviceTitle==1&&reloaded.history.size()==3);
        ensure(c.save(slot));c.paint=2;ensure(c.save(slot)&&!reloaded.save(slot));
        ensure(reloaded.history.back().armies[1].trained[Boat]==4);
        draw();click(CareerTab+4);draw();click(PastBattle+2);
        draw();click(ArmyPanel);draw();key('E');ensure(armyMetric==4);
        ensure(reloaded.history.back().economy&&reloaded.history.back().armies[0].combat.bounty>=prize.metal);
        draw();click(ArmyTrends);
        ensure(showArmy&&trends&&recordIndex==2);
        record="build/trends.bmp";draw();key(VK_RIGHT);ensure(armySide==1);
        key('U');ensure(combined);record="build/combined.bmp";draw();key('U');ensure(!combined);
        key('A');ensure(!showArmy);
        log<<"Expansion UI, nearest, mines, loaded order, relocation, surge, orbit, army reports and trends passed\n";
        isolatedSaves=false;
        ensure(SetEnvironmentVariableW(L"LOCALAPPDATA",previous.empty()?nullptr:previous.c_str()));
        fs::remove(root/L"Abner"/L"controls.txt");fs::remove(root/L"Abner"/L"diagnostics.txt");
        fs::remove(root/L"Abner"/(L"career-"+std::to_wstring(slot+1)+L".txt"));fs::remove(root/L"Abner");fs::remove(root);
        c=Commander{};prefs=optionsBefore;challenge=oldChallenge;rival=seed=0;game.nav.load(original);game.difficulty=diff;
        reset(before);action(TitleScreen);action(SkirmishScreen);
        r.resize(1440,850,v);r.bake(game);r.bakeMap(v.area);advance(.02f);draw();
        log<<"Career UI, disk checkpoint, task crew, mastery, history, world, elite and service tours passed\n";
    }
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
        r.draw(game,overview,0,false,{},false);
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
    action(Start);ensure(!edgePan);mouse={v.w*.5f,v.h*.5f};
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
    navigate(.5f,{},true);ensure(dist(local,v.center)<.01f);
    mouse.x=v.w*.5f;key(VK_F2);ensure(edgePan);mouse.x=v.w-1;
    navigate(.04f,{},true);ensure(dist(local,v.center)<.01f);
    navigate(.12f,{},true);ensure(v.center.x>local.x);
    key(VK_F2);ensure(!edgePan);local=v.center;navigate(.5f,{},true);ensure(dist(local,v.center)<.01f);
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
    key(VK_F2);ensure(!edgePan);
    v.targetSpan=0;v.span=48;v.adjust();
    for(auto p:{V{0,0},V{0,H},V{W,0},V{W,H}}){
        v.focus(p);v.yaw=.55f;v.tilt=-.12f;v.adjust();
        for(auto pixel:{V{0,View::top},V{v.w,View::top},V{0,v.h-View::bottom},V{v.w,v.h-View::bottom}}){
            auto ground=v.world(pixel);
            ensure(ground.x>=-2&&ground.z>=-2&&ground.x<=W+2&&ground.z<=H+2);
        }
    }
    {
        v.yaw=v.tilt=0;v.focus({50,90});
        V grab{v.w*.5f,v.h*.5f};
        selected.clear();local=v.center;
        mouse=grab;mouseDown(2,false);mouse.z+=90;navigate(.02f,{},true);mouseUp(2);
        ensure(v.center.z<local.z-2&&drag==0&&selected.empty());

        // A small hand movement should still send a single order.
        selected={engineer.id};local=v.center;
        mouse=grab;mouseDown(2,false);mouse+=V{3,2};navigate(.02f,{},true);mouseUp(2);
        V destination=v.world(mouse);
        ensure(dist(v.center,local)<.01f&&engineer.orders.size()==1);
        ensure(dist(engineer.orders.front().p,destination)<.01f);

        auto& other=game.add(0,Engineer,{36,97});
        selected.push_back(other.id);
        // A fast drag can finish before the next frame.
        mouse=grab;mouseDown(2,false);mouse.x+=120;mouseUp(2);
        ensure(v.center.x<local.x-2&&drag==0&&selected.size()==2);
        ensure(other.orders.empty()&&engineer.orders.size()==1&&dist(engineer.orders.front().p,destination)<.01f);
        // Crossing the threshold once commits the gesture even if it ends back at the press.
        local=v.center;mouse=grab;mouseDown(2,false);mouse.x-=120;navigate(.02f,{},true);
        ensure(v.center.x>local.x+2);
        mouse=grab;mouseUp(2);
        ensure(dist(v.center,local)<.01f&&drag==0&&selected.size()==2);
        ensure(other.orders.empty()&&engineer.orders.size()==1&&dist(engineer.orders.front().p,destination)<.01f);

        selected={engineer.id};key('B');draw();click(Construct+Power);
        mouse=grab;updatePreview();ensure(ghost==Power&&preview.size()==1);
        mouseDown(2,false);mouse.x+=120;navigate(.02f,{},true);mouseUp(2);updatePreview();
        ensure(v.center.x<local.x-2&&build&&ghost==Power&&preview.size()==1);
        mouseDown(2,false);mouseUp(2);updatePreview();
        ensure(!build&&ghost<0&&preview.empty()&&drag==0);
        ensure(engineer.orders.size()==1&&dist(engineer.orders.front().p,destination)<.01f);

        // Ctrl reserves the same drag for a line and keeps the map stationary.
        selected={engineer.id,other.id};local=v.center;
        mouse=grab-V{220,0};V leftEnd=v.world(mouse);mouseDown(2,false,true);
        mouse=grab+V{220,0};V rightEnd=v.world(mouse);navigate(.02f,{},true);mouseUp(2);
        ensure(dist(v.center,local)<.01f&&drag==0);
        ensure(other.orders.size()==1&&dist(other.orders.front().p,leftEnd)<.01f);
        ensure(engineer.orders.size()==1&&dist(engineer.orders.front().p,rightEnd)<.01f);

        // Exercise the Windows input path, including a complete drag between frames.
        auto pointerEvent=[&](UINT msg,WPARAM keys,int dx){
            SendMessageW(window,msg,keys,MAKELPARAM(int(r.width/2)+dx,r.heightPx/2));
        };
        pointerEvent(WM_RBUTTONDOWN,MK_RBUTTON,0);
        pointerEvent(WM_MOUSEMOVE,MK_RBUTTON,-90);
        ensure(v.center.x>local.x+1);
        pointerEvent(WM_RBUTTONUP,0,0);
        ensure(dist(v.center,local)<.01f&&dist(other.orders.front().p,leftEnd)<.01f);
        pointerEvent(WM_RBUTTONDOWN,MK_RBUTTON|MK_CONTROL,-120);
        V start=v.world(mouse);
        pointerEvent(WM_RBUTTONUP,0,120);
        ensure(dist(v.center,local)<.01f&&dist(other.orders.front().p,start)<.01f);
        ensure(dist(engineer.orders.front().p,v.world(mouse))<.01f);

        // At the western edge, reverse direction without having to undo overshoot.
        v.focus({0,90});local=v.center;
        pointerEvent(WM_RBUTTONDOWN,MK_RBUTTON,0);
        pointerEvent(WM_MOUSEMOVE,MK_RBUTTON,200);
        ensure(dist(v.center,local)<.01f);
        pointerEvent(WM_MOUSEMOVE,MK_RBUTTON,140);
        ensure(v.center.x>local.x+1);
        SendMessageW(window,WM_CAPTURECHANGED,0,0);
        local=v.center;pointerEvent(WM_RBUTTONUP,0,0);
        ensure(dist(v.center,local)<.01f&&dist(other.orders.front().p,start)<.01f);
    }
    log<<"Passed wheel anchor, shore bounds, overhead map, resize, minimap, optional edge pan and unit focus.\n";
    log<<"Passed right-drag pan, order preservation, click tolerance, placement preview and Ctrl-drag formations.\n";
    {
        action(Start);r.resize(1440,850,v);v.span=34;v.focus({39,99});
        selected={game.add(0,Jet,{31,103}).id};
        V anchor=v.center,begin{340,290},end{1100,290};
        mouse=begin;mouseDown(2,false,false,true);
        mouse=end;navigate(.02f,{},true);
        ensure(drag==PatrolLine&&dist(anchor,v.center)<.01f);
        record="build/patrol-preview.bmp";draw();mouseUp(2);
        auto& route=first()->orders;
        ensure(route.size()==2&&route.front().patrol&&route.back().patrol);
        ensure(dist(route.front().p,v.world(begin))<.01f&&dist(route.back().p,v.world(end))<.01f);
        key('X');ensure(route.empty());
        mouse=begin;mouseDown(2,false,false,true);mouseUp(2);
        ensure(route.size()==2&&dist(route.front().p,first()->p)<.01f);
        selected.push_back(game.add(0,Jet,{47,103}).id);
        mouse=begin;mouseDown(2,false,true,true);mouse=end;mouseUp(2);
        auto& otherRoute=game.get(selected.back())->orders;
        ensure(route.size()==2&&otherRoute.size()==2);
        ensure(dist(route.front().p,v.world(begin))<.01f&&dist(otherRoute.back().p,v.world(end))<.01f);
        ensure(dist(route.back().p,otherRoute.front().p)<.01f);
        record="build/patrol-active.bmp";draw();
        key('X');ensure(route.empty()&&otherRoute.empty());
        log<<"Passed single and group patrol drag, point patrol, camera lock and stop.\n";
    }
    {
        // Show the yellow preview and check the interior slots, not just both ends.
        action(Start);r.resize(1440,850,v);v.span=34;v.focus({39,99});
        selected.clear();notice=0;
        for(int i=0;i<6;++i)
            selected.push_back(game.add(0,Raider,{34.f+2*i,102.f+(i%2)*2}).id);
        game.economy();game.scan();
        mouse={333,317};V start=v.world(mouse);mouseDown(2,false,true);
        mouse={1107,279};V finish=v.world(mouse);
        ensure(drag==Formation);record="build/formation.bmp";draw();mouseUp(2);
        for(int i=0;i<6;++i){
            auto& list=game.get(selected[i])->orders;
            ensure(list.size()==1&&dist(list.front().p,start+(finish-start)*(i/5.f))<.01f);
        }
        log<<"Passed six-unit line preview and even spacing from first to last slot.\n";
        #include "group_view_client.h"
    }
    {
        bool wasFixed=game.stationary;
        game.stationary=true;action(Start);game.bots[1]=false;
        auto& t=game.team[0];t.metal=120;
        v.span=46;v.focus({35,100});
        V pad{24,106};
        draw();click(LocalPower);mouse=v.screen(pad,game.nav.height(pad));draw();
        mouseDown(1,false);mouseUp(1);
        ensure(first()->pendingSite()&&!game.find(0,Power,false)&&t.metal==120);
        notice=0;mouse={};record="build/pending-hq.bmp";draw();click(CancelReactor);
        ensure(first()->orders.empty()&&t.metal==120);
        game.cover.assign(game.cover.size(),{});
        auto& worker=game.add(0,Engineer,{35,96});selected={worker.id};t.metal=190;game.economy();
        place(Factory,{40,100});ensure(worker.pendingSite()&&t.metal==190);
        mouse={};record="build/pending-build.bmp";draw();
        key('H');play(120);ensure(first()->fixed&&game.find(0,Factory,false));
        log<<"Passed pending HQ reactor cancellation and automatic funding after changing selection.\n";
        game.stationary=wasFixed;action(Start);game.bots[1]=false;
        first()->tier=2;t.metal=130;
        auto& chosen=game.add(0,Power,{35,98});
        auto& second=game.add(0,Power,{25,103});
        auto& third=game.add(0,Power,{42,100});
        chosen.hp-=100;second.hp-=100;third.hp-=100;
        game.economy();selected={chosen.id};mouse={};notice=0;v.focus({34,100});
        record="build/upgrade-all.bmp";draw();click(UpgradeAll);
        ensure(chosen.tier==2&&chosen.hp==chosen.type().hp&&second.upgradePending&&third.upgradePending&&t.metal==10);
        mouse={};record="build/upgrade-wait.bmp";draw();click(CancelUpgrades);
        ensure(!second.upgradePending&&!third.upgradePending&&t.metal==10);
        selected={second.id};draw();click(Upgrade);ensure(second.upgradePending);
        draw();click(CancelUpgrade);ensure(!second.upgradePending&&second.hp<second.type().hp);
        draw();click(UpgradeAll);key('H');t.metal=240;play(1);
        ensure(second.tier==2&&third.tier==2&&second.hp==second.type().hp&&third.hp==third.type().hp);
        log<<"Passed Upgrade all, partial payment, individual and group cancellations and full HP on completion.\n";
    }
    {
        action(Reset);r.resize(960,624,v);action(Start);game.bots[1]=false;
        auto& t=game.team[0];t.metal=13000;
        auto& project=t.nuke;
        int base=first()->id,core=game.add(0,Core,{41,98}).id;
        game.add(0,Power,{25,106});game.add(0,Power,{34,108});
        game.add(0,Factory,{32,95});game.economy();
        key('N');ensure(first()->id==core);
        draw();click(NukeBuild);ensure(project.stage==NukeStage::Idle);
        selected={base};draw();click(Upgrade);draw();click(Upgrade);
        key('N');draw();click(Upgrade);draw();click(Upgrade);ensure(first()->tier==3);
        float saved=t.metal;t.metal=nukeCost-10;
        draw();click(NukeBuild);ensure(project.stage==NukeStage::Pending&&!t.reserved);
        mouse={};record="build/pending-core.bmp";draw();click(NukeCancel);
        ensure(project.stage==NukeStage::Idle&&t.metal==nukeCost-10);t.metal=saved;
        draw();float bank=t.metal;click(NukeBuild);
        ensure(project.stage==NukeStage::Building&&t.reserved==nukePower&&t.metal==bank-nukeCost);
        draw();click(NukeCancel);ensure(t.metal==bank&&!t.reserved);
        draw();click(NukeBuild);play(500);
        v.span=34;v.focus({35,100});mouse={100,250};record="build/nuke-build.bmp";draw();
        play(702);ensure(project.stage==NukeStage::Ready&&!t.reserved&&notice>0);
        r.resize(1440,850,v);key('H');key('N');draw();click(NukeAim);
        ensure(aimingNuke());
        V at{65,93};
        game.add(0,Tank,at+V{-8,3});game.add(0,Truck,at+V{-6,1});
        int scout=game.add(0,Tank,at+V{-17,1}).id;game.add(0,Engineer,at+V{-11,6});
        game.add(1,Factory,at);game.add(1,Power,at+V{6,4});game.add(1,Tank,at+V{1,5});
        game.add(1,Truck,at+V{-1,-5});game.scan();
        v.span=62;v.focus(at-V{0,4});v.adjust();draw();
        mouse=v.screen(at);mouseDown(2,false);mouse.x+=100;mouseUp(2);
        ensure(aimingNuke()&&strikePick==StrikePick::Point);
        mouse=v.screen(at,game.nav.height(at));mouseDown(1,false);mouseUp(1);
        ensure(strikePick==StrikePick::Confirm&&project.stage==NukeStage::Ready);
        key(VK_ESCAPE);ensure(!aimingNuke()&&project.stage==NukeStage::Ready);
        draw();click(NukeAim);key('M');draw();
        mouse=v.screen(at);mouseDown(1,false);mouseUp(1);
        ensure(strikePick==StrikePick::Confirm&&dist(at,strikePoint)<.1f);
        mouseDown(2,false);mouseUp(2);key('M');ensure(!aimingNuke()&&project.stage==NukeStage::Ready);
        draw();click(NukeAim);mouse=v.screen(at,game.nav.height(at));mouseDown(1,false);mouseUp(1);
        ensure(dist(at,strikePoint)<.1f&&!hoverTarget());record="build/nuke-preview.bmp";draw();click(NukeConfirm);
        ensure(project.stage==NukeStage::Incoming&&dist(at,project.target)<.1f);
        key(VK_SPACE);play(5);ensure(project.remaining==nukeWarning);key(VK_SPACE);
        mouse={100,250};play(55);record="build/nuke-warning.bmp";draw();
        key('M');record="build/nuke-map.bmp";draw();key('M');
        selected={scout};game.command(*first(),at-V{26,0});draw();click(NukeWatch);
        ensure(dist(v.center,at)<1&&first()->id==scout&&!first()->orders.empty());
        selected={core};v.span=62;v.focus(at-V{0,4});mouse={100,250};
        play(67);ensure(project.stage==NukeStage::Idle);
        auto blastLife=[&](){for(auto& f:game.fx)if(f.nuclear)return f.time;return 0.f;};
        ensure(blastLife()>4.6f);record="build/nuke-flash.bmp";draw();
        play(9);record="build/nuke-blast.bmp";draw();
        key('M');draw();play(1);record="build/nuke-map-blast.bmp";draw();key('M');
        float life=blastLife();key(VK_SPACE);play(5);ensure(blastLife()==life);key(VK_SPACE);
        play(42);ensure(blastLife()==0);
        ensure(game.fallout.size()==1);
        auto& arriving=game.add(0,Engineer,at+V{7,0});selected={arriving.id};
        float hp=arriving.hp;
        v.focus(game.nav.home(0));draw();click(FalloutWatch);ensure(dist(v.center,at)<1);
        play(5);ensure(arriving.hp<hp);
        mouse={};notice=0;record="build/fallout.bmp";draw();
        hp=arriving.hp;
        key(VK_SPACE);play(8);ensure(arriving.hp==hp);key(VK_SPACE);
        key(VK_F7);draw();ensure(aimingSatellite());
        mouse=v.screen(at,game.nav.height(at));mouseDown(1,false);mouseUp(1);
        ensure(!aimingSatellite());play(6);ensure(arriving.hp>hp);
        key('M');draw();click(ReconPass);ensure(aimingSatellite());
        mouse=v.screen(at);mouseDown(1,false);mouseUp(1);
        ensure(t.satellites[0].until>game.ticks&&t.satellites[1].until>game.ticks);
        notice=0;mouse={};record="build/fallout-map.bmp";draw();key('M');
        v.span=32;v.focus({35,100});game.hit(*game.find(0,Factory),10000);
        game.hit(game.add(0,Tank,{40,102}),10000);play(4);record="build/explosion.bmp";draw();
        game.rules.recovery=0;
        auto& foeHQ=*game.find(1,HQ);foeHQ.hp=1;v.focus(foeHQ.p);
        project={NukeStage::Incoming,0,dt,false,foeHQ.p};play(1);
        ensure(game.winner==0&&impactReplay>0);
        int finalTick=game.ticks;play(25);ensure(impactReplay==0&&game.ticks==finalTick);
        game.bots[1]=true;
        log<<"Passed tactical nuke controls, preview, warning, pause, blast and final impact.\n";
    }
    {
        action(Reset);r.resize(960,624,v);action(Start);game.bots[1]=false;
        ensure(game.fallout.empty());
        auto& lab=game.add(0,Core,{33,103});game.economy();key('N');
        ensure(first()==&lab&&game.rareEnabled());
        auto& stocks=game.team[0];
        key(VK_F3);
        ensure(!stocks.research[0]&&stocks.rareEarths==0);
        stocks.rareEarths=18;
        key(VK_F4);ensure(stocks.rareEarths==18);
        lab.tier=3;game.economy();
        notice=0;mouse={};record="build/rare-core.bmp";draw();
        click(RareResearch);
        ensure(stocks.research[0]&&stocks.rareEarths==14);
        key(VK_F3);ensure(stocks.rareEarths==14);
        key(VK_F4);ensure(stocks.research[1]&&stocks.rareEarths==8);
        r.resize(1440,850,v);key('M');notice=0;mouse={};record="build/rare-map.bmp";draw();
        click(RareResearch+2);
        ensure(stocks.research[2]&&!stocks.rareEarths);
        log<<"Passed Tech Core selection, Rare Earths costs, mouse, keyboard and research availability.\n";
    }
    {
        action(Reset);r.resize(960,624,v);action(Start);game.bots[1]=false;
        ensure(game.fallout.empty());
        key(VK_F6);ensure(!aimingSatellite());
        auto& t=game.team[0];t.metal=2500;
        auto& core=game.add(0,Core,{33,103});
        game.add(0,Power,{25,106});game.add(0,Power,{34,108});
        auto& ally=game.add(0,Raider,{57,94});ally.hp=45;
        auto& distant=game.add(1,Factory,{128,96});
        game.economy();game.scan();ensure(!distant.sight);
        draw();click(ReconPass);ensure(!aimingSatellite());
        draw();click(Upgrade);selected={core.id};draw();click(Upgrade);
        ensure(core.tier==2);
        game.economy();selected={ally.id};v.focus(ally.p);
        int load=t.load;float bank=t.metal;
        draw();click(RepairPass);ensure(aimingSatellite());
        mouse={v.w*.5f,v.h*.5f};V beforePan=v.center;
        mouseDown(2,false);mouse.x-=90;mouseUp(2);
        ensure(aimingSatellite()&&v.center.x>beforePan.x&&ally.orders.empty());
        mouseDown(2,false);mouseUp(2);ensure(!aimingSatellite()&&t.metal==bank);
        key(VK_F6);key(VK_ESCAPE);ensure(!aimingSatellite()&&!paused);
        key(VK_F6);draw();click(CancelPass);ensure(t.metal==bank&&!aimingSatellite());
        key(VK_F6);key('M');ensure(aimingSatellite()&&v.overview());
        mouse=v.screen(distant.p);record="build/orbital-preview.bmp";draw();
        mouseDown(1,false);mouseUp(1);
        ensure(!aimingSatellite()&&t.load==load+6&&t.metal==bank-250&&distant.sight==2);
        ensure(selected.size()==1&&first()==&ally);
        key(VK_F6);ensure(!aimingSatellite()&&!v.overview()&&t.metal==bank-250);
        notice=0;mouse={};record="build/orbital-recon.bmp";draw();
        key(VK_F7);draw();mouse=v.miniPoint(ally.p);mouseDown(1,false);mouseUp(1);
        ensure(t.load==load+14&&t.metal==bank-650&&dist(ally.p,t.satellites[1].p)<.01f);
        draw();click(RepairPass);ensure(dist(v.center,ally.p)<1);
        int tick=game.ticks;key(VK_SPACE);play(8);ensure(game.ticks==tick);key(VK_SPACE);
        play(12);ensure(ally.hp>60&&ally.orders.empty());
        notice=0;mouse={};record="build/orbital-repair.bmp";draw();
        play(190);ensure(!distant.sight&&t.load==load);
        key(VK_F7);ensure(!aimingSatellite());record="build/orbital-cooldown.bmp";draw();
        play(401);key(VK_F6);ensure(aimingSatellite());
        t.metal=0;draw();mouse=v.miniPoint(distant.p);mouseDown(1,false);mouseUp(1);
        ensure(!aimingSatellite()&&t.metal==0&&!distant.sight&&t.load==load);
        t.metal=500;key(VK_F6);ensure(aimingSatellite());
        action(Start);ensure(!aimingSatellite()&&!t.satellites[0].ready&&!t.satellites[1].ready);
        game.bots[1]=true;
        log<<"Passed fallout, satellite UI, Tech Core gating, preview, cancellation, pan, full map, minimap, camera focus, costs and rematch.\n";
    }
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
    {
        game.bots[1]=false;
        auto& source=game.add(0,Factory,{40,100});
        game.add(0,Power,{23,108});
        game.team[0].metal=1400;game.economy();
        key('Z');draw();click(BatchTen);click(Buy+Tank);play(12);
        ensure(source.queue.size()==10&&source.built>0&&source.share);
        auto& helper=game.add(0,Factory,{52,100});
        game.clearGround(helper);
        v.center={46,100};v.span=52;v.adjust();
        draw();click(ShareQueue);play(2);
        ensure(!source.share&&helper.share&&helper.queue.empty());
        draw();click(ShareQueue);play(2);
        ensure(source.queue.size()==5&&helper.queue.size()==5&&source.built>helper.built);
        ensure(game.sharedOrders==5&&message.find("5 orders shared")!=string::npos);
        mouse={35,295};record="build/sharing.bmp";draw();click(AllSites);draw();
        ensure(selected.size()==2&&game.producing(helper));
        click(ShareQueue);ensure(!source.share&&!helper.share);
        click(ShareQueue);ensure(source.share&&helper.share);
        r.resize(1024,640,v);record="build/sharing-small.bmp";draw();
        click(Cancel);ensure(source.queue.size()+helper.queue.size()==9);
        r.resize(1440,850,v);
        log<<"Passed automatic 5/5 sharing, opt out, combined selection and removal.\n";
    }
    action(Reset);action(Start);
    {
        game.bots[1]=false;game.team[0].metal=0;
        auto& lead=game.add(0,Engineer,{57,100});
        selected={lead.id};v.span=52;v.center={67,96};v.adjust();
        key('T');draw();click(PickBase);ensure(planner.crew);action(Back);
        key('B');draw();ensure(build&&lead.assist);
        key('B');ensure(!lead.assist);draw();click(Construct+Power);
        auto placeAt=[&](V p){
            mouse=v.screen(p,game.nav.height(p));draw();ensure(issue.empty());
            mouseDown(1,false);mouseUp(1);
        };
        placeAt({63,100});ensure(lead.orders.size()==1&&!lead.orders.back().autoBuild);
        key('B');draw();click(AssistBuild);ensure(lead.assist);
        draw();click(Construct+Power);mouse={};notice=0;record="build/crew-place.bmp";draw();
        placeAt({79,100});ensure(lead.orders.size()==2&&lead.orders.back().autoBuild);
        game.hit(lead,10000);play(3);
        ensure(game.buildReserve.size()==1);
        auto* home=game.find(0,HQ);
        ensure(home&&home->queue.size()==1&&home->queue.front().replacement);
        key('H');ensure(first()==home);
        r.resize(960,624,v);notice=0;mouse={};record="build/crew-relief.bmp";draw();
        click(CancelRelief);play(3);
        ensure(game.buildReserve.empty()&&game.find(0,HQ)->queue.empty());
        r.resize(1440,850,v);
        log<<"Passed default Auto crew, Solo placement and stop retries at HQ.\n";
    }
    action(Reset);action(Start);
    {
        game.bots[1]=false;game.team[0].metal=0;
        auto& lead=game.add(0,Engineer,{26,100});
        auto& helper=game.add(0,Engineer,{34,102});
        selected={lead.id};notice=0;v.span=57;v.center=game.nav.home(0)+V{0,2};v.adjust();
        draw();click(AutoBuild);draw();click(GridFour);
        record="build/auto-build.bmp";draw();
        ensure(planner.automatic()&&preview.size()==4&&issue.empty());
        auto positions=preview;
        click(AddGrid);
        ensure(lead.orders.size()==4&&!planner.open()&&game.team[0].metal==0);
        ensure(sq(lead.orders.front().p-positions.front().p)==0);
        play(1);
        ensure(lead.orders.size()==3&&helper.orders.size()==1&&helper.orders.front().autoBuild);
        mouse={70,293};notice=0;record="build/auto-work.bmp";draw();
        selected={helper.id};key('X');play(2);
        ensure(helper.orders.empty()&&!helper.assist&&lead.orders.size()==3);
        draw();click(AssistBuild);play(1);
        ensure(helper.orders.size()==1&&lead.orders.size()==2);
        key('X');selected={lead.id};key('X');
        key('B');draw();click(Construct+Mine);draw();click(AutoBuild);draw();
        ensure(planner.brush==Mine&&preview.size()==1);
        key('5');key('0');draw();
        auto depositCount=preview.size();
        ensure(depositCount>3&&depositCount<50&&depositCount==size_t(planner.deposits)&&issue.empty());
        game.team[0].metal=0; // Remove the passive income from the four helper ticks above.
        record="build/extractor-sweep.bmp";draw();click(AddGrid);
        ensure(lead.orders.size()==depositCount);ensure(!planner.open());ensure(game.team[0].metal==0);
        key('X');key('B');draw();click(Construct+Mine);draw();click(BuildAllOre);
        ensure(lead.orders.size()==depositCount&&!build&&ghost<0);
        key('X');draw();click(AutoBuild);draw();click(PlanKind+Mine);draw();click(BuildAllOre);
        ensure(lead.orders.size()==depositCount&&!planner.open());
        key('X');draw();click(AutoBuild);draw();click(PlanKind+Mine);draw();key(VK_RETURN);
        ensure(lead.orders.size()==depositCount&&!planner.open());
        key('X');draw();click(AutoBuild);draw();click(PlanKind+Mine);draw();
        click(GridOne);mouse=v.screen(game.seams[0]);draw();
        ensure(issue.empty()&&preview.size()==1);
        mouseDown(1,false);mouseUp(1);
        ensure(!planner.open()&&lead.orders.size()==1&&lead.orders.front().planned==Mine);
        key('X');key('T');draw();click(PickBase);draw();click(CrewStamp);
        v.center={78,100};v.adjust();mouse=v.screen({78,100});draw();
        ensure(planner.crew&&issue.empty()&&preview.size()==4);
        mouseDown(1,false);mouseUp(1);
        ensure(lead.orders.size()==4&&lead.orders.back().autoBuild);
        key('X');draw();click(AutoBuild);draw();click(PlanKind+Depot);
        key('2');key('0');ensure(planner.quantity==20&&planner.brush==Depot);
        r.resize(960,624,v);record="build/auto-small.bmp";draw();click(Back);
        ensure(!planner.open()&&lead.orders.empty());
        r.resize(1440,850,v);
        log<<"Passed Auto build near HQ, shared work, Stop, deposits, area orders and layout crews.\n";
    }
    action(Reset);action(Start);
    {
        game.bots[1]=false;game.team[0].metal=spec[Factory].cost;
        auto& builder=game.add(0,Engineer,{36,96});
        V pad{40,100};
        ensure(game.place(builder,Factory,pad,true).empty());
        auto& project=game.all.back();
        v.center={38,99};v.span=42;v.adjust();
        selected={builder.id};mouse={38,250};play(29);
        float started=project.progress;
        ensure(started>0&&started<1);
        key('X');play(5);ensure(!builder.assist&&project.progress==started);
        mouse=v.screen(project.p,game.nav.height(project.p)+project.type().size*.53f);
        mouseDown(1,false);mouseUp(1);ensure(first()==&project);
        notice=0;mouse={32,240};record="build/resume.bmp";draw();
        float bank=game.team[0].metal;
        click(ResumeSite);ensure(game.siteBuilder(project)==&builder&&game.team[0].metal==bank);
        play(10);ensure(project.progress>started);
        selected={builder.id};key('X');
        key('B');draw();click(Construct+Factory);
        mouse=v.screen(pad,game.nav.height(pad));record="build/resume-menu.bmp";draw();
        ensure(resuming==project.id&&issue.empty()&&preview.empty());
        bank=game.team[0].metal;
        mouseDown(1,false);mouseUp(1);
        ensure(!build&&game.siteBuilder(project)==&builder&&game.team[0].metal==bank);
        key('X');
        auto& spare=game.add(0,Engineer,{51,100});spare.assist=false;
        selected={spare.id};draw();
        mouse=v.screen(project.p,game.nav.height(project.p)+project.type().size*.53f);
        mouseDown(2,false);mouseUp(2);
        ensure(game.siteBuilder(project)==&spare&&game.team[0].metal==bank);
        play(180);
        ensure(project.up()&&project.builder==spare.id&&game.idle(spare)&&game.find(0,Factory)==&project);
        log<<"Passed paused project, Resume build, same-footprint placement and engineer right-click to completion.\n";
        project.hp-=90;float damaged=project.hp;
        selected={spare.id};draw();
        mouse=v.screen(project.p,game.nav.height(project.p)+project.type().size*.53f);
        mouseDown(2,false);mouseUp(2);
        ensure(!spare.orders.empty()&&spare.orders.front().repair);
        play(20);ensure(project.hp>damaged&&project.hp<project.type().hp);
        selected={project.id};mouse={};notice=0;record="build/structure-repair.bmp";draw();
        click(RepairSite);ensure(!builder.orders.empty()&&builder.orders.front().repair);
        play(110);ensure(project.hp==project.type().hp&&game.idle(spare)&&game.idle(builder));
        log<<"Passed engineer right-click repair and dispatching a second idle engineer from the building.\n";
    }
    {
        action(Reset);advance(.01f);draw();click(ProfilePanel);
        ensure(menu&&profile.open&&profileLayout()==-1);
        draw();click(ProfileSlot+1);draw();click(ProfileName);
        for(char c:string("River"))profileChar(c);
        key(VK_RETURN);ensure(profiles.current().name=="River"&&!profile.renaming);
        draw();click(ProfilePowerLess);click(ProfileAuto);click(ProfileRemember);
        ensure(profiles.current().reactors==3&&profiles.current().autoStart&&profiles.current().remember);
        click(ProfileSlot);ensure(profiles.current().reactors==4&&!profiles.current().autoStart);
        library.bases[1]=presetBase(1);
        ensure(profileLayout()==1);
        draw();click(ProfileBase);ensure(profileLayout()==0);
        click(ProfileBase);ensure(profileLayout()==1);
        mouse={};record="build/profiles.bmp";draw();
        click(ProfileRun);ensure(!menu&&!profile.open&&game.opener.active&&game.opener.base.size()==4);
        play(90);ensure(game.find(0,Engineer)&&game.openingExample().empty());
        draw();click(ProfilePanel);int tick=game.ticks;
        play(10);key('E');ensure(profile.open&&first()->k==HQ&&tick==game.ticks);
        record="build/profile-auto.bmp";draw();click(ProfileRun);
        ensure(!profile.open&&!game.opener.active);
        play(100);ensure(!game.find(0,Mine));
        action(Reset);key('O');draw();click(ProfileSlot+1);key(VK_ESCAPE);
        action(Practice);ensure(!game.opener.active);key('O');ensure(!profile.open);
        action(Reset);action(Start);
        ensure(game.opener.active&&std::count(game.opener.plan.begin(),game.opener.plan.end(),Power)==3);
        action(Reset);key('O');draw();click(ProfileAuto);key('O');action(Start);
        ensure(!game.opener.active&&profiles.current().history.empty());
        ensure(game.enqueue(*first(),Engineer).empty());play(95);
        auto* builder=game.find(0,Engineer);ensure(builder);
        V deposit=game.seams.front();
        ensure(game.place(*builder,Mine,deposit,true).empty());
        key('O');draw();click(ProfileLearn);
        auto& player=profiles.current();
        ensure(player.useLearned&&player.learned==vector<Kind>({Engineer,Mine})&&player.history.size()==1);
        r.resize(960,624,v);mouse={};record="build/profile-learned.bmp";draw();
        key(VK_ESCAPE);action(Reset);ensure(player.history.size()==1);
        key('O');draw();click(ProfileRun);
        ensure(game.opener.active&&game.opener.plan==player.learned);
        action(Reset);key('O');draw();click(ProfileForget);ensure(!player.history.empty());
        draw();click(ProfileForget);ensure(player.history.empty()&&player.learned.empty()&&!player.useLearned);
        key(VK_ESCAPE);action(Start);
        ensure(player.remember&&!game.opener.active);
        for(int i=0;i<3;++i)ensure(game.enqueue(*first(),Engineer).empty());
        play(230);ensure(game.openingExample().size()==3&&player.history.empty());
        game.ticks=5999;play(2);ensure(player.history.size()==1&&player.useLearned&&profile.recorded);
        action(Reset);ensure(player.history.size()==1&&profiles.slots[0].history.empty());
        profiles=Profiles{};library=Templates{};
        r.resize(1440,850,v);
        log<<"Passed player profiles, saving an example, learned order, saved layout, automatic start, pause, Stop and practice exclusion.\n";
    }
    {
        key('O');draw();click(ProfileQuick);auto& p=profiles.current();
        ensure(p.starter&&p.remember&&p.autoStart&&profile.extras);
        mouse={};record="build/quick-setup.bmp";draw();click(ProfileBuildTab);
        draw();click(ProfileClose);draw();click(Start);game.bots[1]=false;
        ensure(game.opener.active&&game.opener.habits.production==vector<Kind>({Raider,Raider,Tank}));
        game.team[0].metal=3400;play(95);
        auto& line=game.add(0,Factory,{42,99});game.economy();
        selected={line.id};draw();click(Buy+Truck);
        key('H');draw();click(Upgrade);play(90);
        auto* truck=game.find(0,Truck);ensure(truck);
        selected={truck->id};draw();click(DefenseMode);key('O');draw();click(ProfileLearn);
        ensure(p.history.empty()&&p.habits.production==vector<Kind>{Truck}&&p.habits.upgrades.size()==1);
        ensure(p.habits.stance==int(Stance::Defense)&&profile.recorded);
        key('O');action(Reset);key('O');draw();click(ProfileExtrasTab);
        r.resize(960,624,v);mouse={};record="build/assisted.bmp";draw();
        click(ProfileExtras);ensure(!p.useHabits);draw();click(ProfileExtras);
        ensure(p.useHabits);draw();click(ProfileRun);game.bots[1]=false;
        ensure(game.opener.habits.production==vector<Kind>{Truck});
        play(40);key('O');draw();click(ProfileRun);ensure(!game.opener.active);
        action(Reset);profiles=Profiles{};r.resize(1440,850,v);game.bots[1]=true;
        log<<"Passed Quick setup, human choices during Auto, extras preview and one-click replay.\n";
    }
    {
        action(Reset);advance(.01f);draw();
        auto typeSetting=[&](int index,string value){
            draw();click(RuleValue+index);ensure(ruleEdit.field==index);
            for(char c:value)key(c);
            key(VK_RETURN);ensure(menu&&ruleEdit.field<0);
        };
        click(RuleMore+MinutesRule);ensure(menuRules().minutes==10);
        click(RuleLess+MinutesRule);ensure(menuRules().minutes==5&&menuRules().recovery==5);
        click(RulesDefault);ensure(menuRules().minutes==0&&menuRules().recovery==10);
        click(RuleValue+MinutesRule);key('1');key('2');key('1');key(VK_RETURN);
        ensure(ruleEdit.invalid&&menuRules().minutes==0);click(Start);ensure(menu);
        key(VK_ESCAPE);typeSetting(MinutesRule,"25");typeSetting(ScoreRule,"875");
        typeSetting(MetalRule,"1250");typeSetting(PaceRule,"135");
        click(RuleValue+RecoveryRule);key(VK_NUMPAD7);key(VK_RETURN);
        ensure(menuRules().recovery==7);
        click(ProfilePanel);draw();click(ProfileSlot+1);ensure(menuRules().minutes==0);
        click(ProfileSlot);key('O');draw();ensure(menuRules().minutes==25);
        click(Mode+20);ensure(menuRules().minutes==10&&menuRules().pace==200);
        typeSetting(MinutesRule,"15");click(Mode);
        mouse={};record="build/settings.bmp";draw();
        click(Practice);ensure(game.practice&&game.team[0].metal==520&&game.rate()==1);
        action(Start);ensure(game.team[0].metal==1250&&game.team[1].metal==1250&&game.rate()==1.35f);
        ensure(game.limitSeconds()==1500&&game.recoveryLimit()==420&&game.team[0].points==875);
        game.ticks=25*1200-1;game.team[1].points=740;play(1);
        ensure(game.winner==0);draw();click(Start);ensure(game.rules.minutes==25&&game.ticks==0);
        action(Reset);advance(.01f);draw();click(RulesDefault);click(Mode+20);
        ensure(menuRules().minutes==15);draw();click(RulesDefault);
        click(FlagMode);typeSetting(ScoreRule,"3");typeSetting(MinutesRule,"20");
        r.resize(960,624,v);advance(.01f);mouse={};
        record="build/settings-flags.bmp";draw();
        click(RuleValue+ScoreRule);key('4');click(Start);
        ensure(!menu&&game.rules.points==4&&game.rules.minutes==20);
        game.team[0].captures=4;play(1);ensure(game.winner==0);
        action(Reset);draw();click(HillMode);typeSetting(ScoreRule,"120");
        click(RuleMore+MinutesRule);draw();click(Start);
        ensure(game.rules.points==120&&game.rules.minutes==15);
        game.team[1].hillTicks=2400;play(1);ensure(game.winner==1);
        action(Reset);draw();click(SiegeMode);typeSetting(MinutesRule,"5");
        ensure(menuRules().recovery==4);click(RuleLess+RecoveryRule);click(Start);
        play(1);ensure(game.recoveryLimit()==180&&game.limitSeconds()==300);
        record="build/settings-siege.bmp";draw();
        r.resize(1440,850,v);
        action(Reset);draw();chooseMap(3);draw();click(PlayerCount+2);
        typeSetting(MinutesRule,"30");typeSetting(ScoreRule,"500");
        mouse={};record="build/settings-frontier.bmp";draw();click(Start);
        ensure(game.rules.minutes==30&&game.players==4&&game.mode==MatchMode::Frontier);
        for(int i=0;i<2;++i){auto& b=game.beacons[i];b.owner=b.claimant=0;b.claim=1;}
        for(int i=1;i<=5000;++i){
            game.ticks=i;game.time=i*dt;
            if(i==47)game.beacons[1].owner=game.beacons[1].claimant=-1;
            if(i==48)game.beacons[1].owner=game.beacons[1].claimant=0;
            game.score();
        }
        ensure(game.winner<0);game.ticks++;game.time=game.ticks*dt;game.score();
        ensure(game.winner==0&&game.frontierHistory.size()==51&&game.frontierHistory.back()[0]>=10000);
        feedback(game.ticks,-1);record="build/settings-target.bmp";draw();
        for(auto& b:buttons)if(b.id==CareerReport||b.id==ArmyPanel)
            ensure(b.rect.x>=v.w/2+338&&b.rect.x+b.rect.w<=v.w);
        click(Start);ensure(game.rules.minutes==30&&game.rules.points==500&&game.winner<0);
        action(Reset);draw();click(OutpostChoice+2);
        ensure(menuRules().outposts==20&&game.beacons.size()==20);
        typeSetting(ScoreRule,"70000");ensure(menuRules().points==70000);
        draw();click(OutpostChoice+1);ensure(menuRules().points==36000&&game.beacons.size()==10);
        click(RulesDefault);ensure(menuRules().outposts==5&&game.beacons.size()==5);
        draw();click(OutpostChoice+2);draw();click(ProfilePanel);draw();click(ProfileSlot+1);
        ensure(menuRules().outposts==5&&game.beacons.size()==5);
        click(ProfileSlot);key('O');draw();ensure(menuRules().outposts==20&&game.beacons.size()==20);
        click(Practice);ensure(game.practice&&game.beacons.size()==5);
        action(Reset);r.resize(960,624,v);advance(.01f);mouse={};
        record="build/outposts-menu.bmp";draw();click(Start);
        ensure(!game.practice&&game.players==4&&game.beacons.size()==20);
        key('M');notice=0;mouse={};record="build/outposts-map.bmp";draw();
        ensure(v.overview());
        int found=0;
        for(auto button:buttons)if(button.id>=Jump&&button.id<Jump+20){
            mouse={button.rect.x+button.rect.w/2,button.rect.y+button.rect.h/2};
            int i=button.id-Jump;
            ensure(hoverBeacon()==i);
            mouse=v.miniPoint(game.beacons[i].p);ensure(hoverBeacon()==i);
            mouse=v.beaconLabel(game.beacons[i].p);ensure(hoverBeacon()==i);
            found|=1<<i;
        }
        ensure(found==(1<<20)-1);
        click(Jump+19);ensure(!v.overview());
        auto& scout=game.add(0,Raider,game.nav.home(0));
        selected={scout.id};draw();mouseDown(2,false);mouseUp(2);
        ensure(!scout.orders.empty()&&scout.orders.front().beacon==19);
        auto& factory=game.add(0,Factory,game.nav.home(0)+V{10,0});
        game.team[0].metal=2000;game.economy();selected={factory.id};
        key('T');draw();click(ClearBatch);click(AddProduct+1);click(SendBatch);
        draw();click(Jump+19);
        ensure(!planner.open()&&game.waves.size()==1&&game.waves[0].order.beacon==19);
        action(Start);ensure(game.beacons.size()==20);
        for(int tick=1;tick<=24000;++tick){
            game.ticks=tick;game.time=tick*dt;
            for(int j=0;j<20;++j){
                auto& b=game.beacons[j];
                b.owner=b.claimant=tick<2000+j*341?-1:(j+(tick+j*211)/9500)%4;
                b.claim=b.owner<0?0.f:1.f;
            }
            game.score();
        }
        ensure(game.winner>=0&&game.team[1].byOutpost[19]>0);
        // Scoring alone does not create the promotion or the Army report.
        commander().xp=3*levelCost-100;
        game.armies[0].combat={32,6400,847,1120,290,1,7,9};
        game.armies[1].combat={21,4020,423,790,0,0,3,5};
        game.armies[2].combat={15,3450,379,0,0,0,2,3};
        game.armies[3].combat={19,4670,581,1290,0,1,6,8};
        feedback(game.ticks,-1);ensure(reward.total()>0&&commander().level()>=4);
        auto checkRewardLayout=[&](){
            bool paired=game.beacons.size()==20;
            float top=(v.h-(paired?680:594))/2,left=(v.w-(paired?1151:1001))/2;
            auto control=[&](int id){
                auto it=std::find_if(buttons.begin(),buttons.end(),[&](auto& b){return b.id==id;});
                ensure(it!=buttons.end());
                Rect b=it->rect;
                // Keep the first 650 units clear for the result and scoring
                // rule, and keep the whole chart below the header clear.
                ensure(b.x+b.w<=v.w&&b.y>=top&&b.y+b.h<top+139);
                if(b.x<v.w-left)ensure(b.x>=left+650&&b.x+b.w<=v.w-left);
                return b;
            };
            Rect xp=control(CareerReport),army=control(ArmyPanel);
            ensure(xp.y+xp.h<=army.y);
        };
        r.resize(1903,1009,v);mouse={};record="build/outposts-score.bmp";draw();checkRewardLayout();
        r.resize(1920,800,v);draw();checkRewardLayout();
        r.resize(960,624,v);record="build/outposts-small.bmp";draw();checkRewardLayout();
        click(CareerReport);draw();ensure(report);key(VK_ESCAPE);draw();ensure(!report);
        click(ArmyPanel);draw();ensure(showArmy);key('E');draw();
        click(ArmySide+3);ensure(armySide==3&&armyMetric==4);
        record="build/economy-four.bmp";draw();
        key(VK_ESCAPE);draw();ensure(!showArmy);
        click(Start);
        ensure(game.beacons.size()==20&&game.team[1].byOutpost[19]==0);
        action(Reset);r.resize(1366,768,v);draw();chooseMap(4);
        typeSetting(ScoreRule,"25000");draw();click(Start);key('M');
        game.beacons[1].owner=0;changedBeacon=1;beaconTimer=3;game.team[0].powerWait=true;
        notice=0;mouse={};record="build/outposts-alert.bmp";draw();
        for(int i=0;i<20;++i){
            mouse=v.beaconLabel(game.beacons[i].p);
            ensure(hoverBeacon()==i);
        }
        action(Reset);r.resize(1440,850,v);draw();click(RulesDefault);click(OutpostChoice+1);
        draw();click(Start);key('M');notice=0;mouse={};record="build/outposts-delta.bmp";draw();
        ensure(game.beacons.size()==10&&v.overview());
        click(Jump+9);ensure(!v.overview());
        game.ticks=24000;game.time=game.ticks*dt;game.team[3].outpostTicks=312345;
        game.finish(3,"Time limit");feedback(game.ticks,-1);
        record="build/outposts-ten-loss.bmp";draw();checkRewardLayout();
        log<<"Passed Frontier XP header, small-window promotion and both report controls.\n";
        log<<"Passed 5/10/20 outposts, settings, practice, map and minimap labels, orders, group dispatch and four-player report.\n";
        action(Reset);profiles=Profiles{};draw();chooseMap(0);advance(.01f);
        ensure(game.mode==MatchMode::Classic&&game.players==2&&game.rules.minutes==0);
        log<<"Passed custom match settings, input bounds, profiles, practice, all modes, early target graph and rematches.\n";
    }
    action(Reset);action(Start);
    game.bots[1]=false;
    {
        auto& unit=game.add(0,Tank,{30,103});
        auto& escort=game.add(0,Engineer,{24,100});
        selected={unit.id,escort.id};draw();click(GroupPanels);draw();click(DefenseMode);click(AttackMode);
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
    auto odds=game.estimate(selected,contact);
    ensure(odds.chance==0&&odds.addId==aa.id&&odds.improved>0);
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
    selected.clear();draw();ensure(hoverTarget()==&opponent&&!previewTarget());
    opponent.sight=1;ensure(!hoverTarget());opponent.sight=2;
    {
        auto& victim=game.add(1,Tank,beacon.p+V{6,-7});
        victim.sight=2;victim.merit=6;victim.tier=2;
        mouse=v.screen(victim.p,v.area.height(victim.p)+.6f);hover=victim.id;
        ensure(hoverTarget()==&victim);
        record="build/bounty-target.bmp";draw();
        game.damageFrom(ally,victim,9999);ensure(!game.combatNotices.empty());
        mouse={100,20};hover=0;record="build/bounty-paid.bmp";draw();
    }
    mouse=v.screen(ally.p,v.area.height(ally.p)+.53f);hover=ally.id;
    ensure(hoverTarget()==&ally&&!previewTarget()&&!game.counters(ally).empty());
    record="build/counters.bmp";draw();
    for(int i=0;i<47;++i)game.score();
    ensure(beacon.contested&&beacon.balance()==1&&beacon.claim>0);
    selected={aa.id,damaged.id};v.focus(beacon.p);v.span=41;v.adjust();
    mouse=v.beaconLabel(beacon.p);notice=0;hover=0;
    mouseDown(2,false);mouseUp(2);
    for(int id:selected)ensure(dist(game.get(id)->orders.front().p,beacon.p)<Beacon::radius);
    selected={ally.id,damaged.id,aa.id};record="build/capture.bmp";draw();
    opponent.hp=0;
    play(22);ensure(game.beacons[0].owner==0&&changedBeacon==0&&beaconTimer>0);
    mouse={95,168};key(VK_END);record="build/secured.bmp";draw();
    v.focus(game.nav.home(0));click(Jump);ensure(dist(v.center,beacon.p)<8);
    log<<"Passed weighted beacon display and group gathering inside the ring.\n";
    key('Z');draw();click(Buy+Tank);
    log<<"Passed battle estimate, G to add an idle unit, hidden contact and mixed selection targeting.\n";
    game.bots[1]=true;
    log<<"Passed shield construction, carrier production, dome rendering, interception and repair.\n";
    action(Reset);ensure(batch==1);
    advance(.01f);record="build/menu.bmp";draw();
    for(int i:{1,2,0}){
        chooseMap(i);advance(.01f);
        if(i==2)record="build/frost-menu.bmp";
        draw();click(Level+i);draw();click(Start);
        ensure(int(game.nav.id)==i&&int(game.difficulty)==i&&v.area.id==game.nav.id);
        ensure(game.all.size()==2&&game.nav.N==int(game.cover.size()));
        ensure(dist(first()->p,game.nav.home(0))<.1f);
        if(i==0){
            key(VK_SPACE);ensure(paused);record="build/version-pause.bmp";draw();
            key(VK_SPACE);ensure(!paused);
            log<<"Passed title version, deployment and pause captures.\n";
        }
        mouse=v.screen(first()->p);advance(.05f);
        if(i==2)record="build/snow.bmp";draw();
        key('M');checkMap();record=i==1?"build/narrows.bmp":i==2?"build/divide.bmp":"build/sound.bmp";draw();
        mouse=v.miniPoint(game.nav.middle);
        mouseDown(1,false);mouseUp(1);ensure(dist(v.center,game.nav.middle)<1);
        action(Reset);advance(.01f);draw();
    }
    click(Level+1);draw();
    log<<"Passed original duel maps, AI selection, map extents and minimap jumps.\n";
    {
        key('M');draw();ensure(maps.focus==MapId::Sound);
        for(auto& b:buttons)if(b.id==MapChoice+int(MapId::Copper))
            mouse={b.rect.x+24,b.rect.y+20};
        record="build/battlefields.bmp";draw();
        ensure(maps.focus==MapId::Copper&&game.nav.id==MapId::Sound);
        key(VK_ESCAPE);ensure(!maps.open()&&menu&&game.nav.id==MapId::Sound);
        r.resize(960,624,v);advance(.01f);draw();
        click(BrowseMaps);key(VK_UP);key(VK_RIGHT);
        record="build/battlefields-small.bmp";draw();
        ensure(maps.focus==MapId::Starfall&&game.nav.id==MapId::Sound);
        std::array<int,mapCount> listed{};
        for(auto& b:buttons){
            ensure(b.rect.x>=0&&b.rect.y>=0&&b.rect.x+b.rect.w<=v.w&&b.rect.y+b.rect.h<=v.h);
            if(b.id>=MapChoice&&b.id<MapChoice+mapCount)++listed[b.id-MapChoice];
        }
        for(int shown:listed)ensure(shown==1);
        key(VK_RETURN);ensure(menu&&!maps.open()&&game.nav.id==MapId::Starfall);
        r.resize(1440,850,v);advance(.01f);draw();
        for(int i=mapCount-1;i>=int(MapId::Serpent);--i){
            if(i<mapCount-1)chooseMap(i);
            if(i==int(MapId::Starfall)){draw();click(PlayerCount+2);}
            draw();click(Start);
            bool frontier=battlefields[i].frontier;
            ensure(!menu&&game.mode==(frontier?MatchMode::Frontier:MatchMode::Classic));
            ensure(game.all.size()==(frontier?4u:2u)&&game.nav.N==int(game.cover.size()));
            ensure(dist(first()->p,game.nav.home(0))<.1f);
            key('M');checkMap();notice=0;mouse={};
            if(i==int(MapId::Starfall))record="build/new-frontier.bmp";
            if(i==int(MapId::Copper))record="build/new-duel.bmp";
            draw();action(Reset);advance(.01f);draw();
        }
        chooseMap(0);draw();
        log<<"Passed 25 battlefield rows, hover, small window, keyboard, cancel, new maps and overview bounds.\n";
    }
    #include "colossal_client.h"
    #include "directive_client.h"
    for(int map:{1,2,3,4,0})for(bool fixed:{false,true}){
        r.resize(fixed?1024:1440,fixed?640:850,v);
        draw();chooseMap(map);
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
        chooseMap(i);advance(.01f);draw();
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
    // Synthetic late majority. Scores reproduce the reported 481.25 point
    // deficit. The timing is an example, not a replay of the original match.
    click(PlayerCount);draw();click(Start);notice=0;
    for(int tick=1;tick<=24000;++tick){
        game.ticks=tick;game.time=tick*dt;
        auto setOwner=[&](int i,int owner){
            auto& b=game.beacons[i];b.owner=b.claimant=owner;b.claim=owner<0?0.f:1.f;
        };
        setOwner(0,tick>1000?0:-1);
        setOwner(1,tick>1352?1:-1);
        setOwner(2,tick>9000?0:-1);
        setOwner(3,tick>15977?0:tick>2000&&tick<=14100?1:-1);
        setOwner(4,tick>3100?1:-1);
        game.score();
        if(tick==17000){record="build/frontier-pace.bmp";draw();}
    }
    ensure(game.winner==1&&game.team[0].held==3&&game.team[1].held==2);
    ensure(game.team[0].outpostTicks==46023&&game.team[1].outpostTicks==55648);
    ensure(game.team[1].byOutpost[3]==12100&&game.team[0].byOutpost[3]==8023);
    ensure(game.leadTick==2353&&game.clinchedTick==22931&&game.frontierHistory.size()==240);
    log<<"Passed late 3-2 majority, 2301.15 vs 2782.40 cumulative points, lead and catch-up timing.\n";
    record="build/frontier-points.bmp";draw();
    click(Start);ensure(game.leadTick==-1&&game.clinchedTick==-1&&game.frontierHistory.empty());
    {
        V home=game.nav.home(0),island=game.beacons[4].p;
        auto& tank=game.add(0,Tank,home);
        auto& raider=game.add(0,Raider,home);
        auto& jet=game.add(0,Jet,home);
        auto& boat=game.add(0,Boat,game.harbor[0]);
        auto& ship=game.add(0,Ferry,home);
        selected={raider.id,tank.id,jet.id,boat.id,ship.id};
        v.focus(island);v.span=108;v.adjust();mouse=v.beaconLabel(island);
        notice=0;record="build/island-access.bmp";draw();ensure(hoverBeacon()==4);
        auto reach=selectionReach(island,Beacon::radius);
        ensure(reach.directWeight==1&&reach.liftWeight==2&&reach.blocked==1&&reach.air==2);
        key(VK_END);draw();
        mouse=v.miniPoint(island);ensure(hoverBeacon()==4);
        mouse={v.w*.5f+76,30};ensure(hoverBeacon()==4);
        mouseDown(2,false);mouseUp(2);
        ensure(tank.waits(game.nav)&&ship.orders.empty()&&boat.orders.empty());
        ensure(!jet.orders.empty()&&jet.orders.front().beacon<0&&raider.orders.front().beacon==4);
        play(4);ensure(tank.carrier==ship.id);
        for(auto& b:game.beacons){b.owner=b.claimant=0;b.claim=1;}
        game.score();ensure(game.team[0].pointsPerSecond()==10&&game.team[0].bonusTicks==5);
        mouse={460,310};notice=0;record="build/sweep.bmp";draw();
        log<<"Passed island access on map, minimap and top letters, mixed auto pickup and sweep rate.\n";
    }
    action(Reset);advance(.01f);draw();
    chooseMap(0);advance(.01f);draw();ensure(game.players==2&&game.mode==MatchMode::Classic);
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
    key(VK_LEFT);ensure(manual==ManualCommand);record="build/guide-command.bmp";draw();
    key(VK_RIGHT);ensure(manual==ManualControls);draw();
    click(ManualRoles);ensure(manual==ManualRoles);record="build/guide-roles.bmp";draw();
    key(VK_TAB);ensure(manual==SpecialistGuide);record="build/guide-specialists.bmp";draw();
    click(ManualRoles);draw();click(SpecialistGuide);ensure(manual==SpecialistGuide);
    key(VK_TAB);ensure(manual==ManualField);record="build/guide-field.bmp";draw();
    click(ManualOrders);ensure(manual==ManualOrders);record="build/guide-orders.bmp";draw();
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
    {
        game.bots[1]=false;action(Start);
        r.resize(1440,850,v);
        auto ground=[&](V p){return v.screen(p,game.nav.height(p));};
        auto tap=[&](V p){mouse=ground(p);mouseDown(1,false);mouseUp(1);};
        auto& worker=game.add(0,Engineer,{33,96});
        key('E');ensure(first()==&worker);
        v.focus({39,102});v.span=60;v.adjust();
        key('T');draw();click(PickBase);
        game.team[0].metal=0;mouse=ground({40,104});record="build/stamps.bmp";draw();
        ensure(preview.size()==4&&issue.empty());
        tap({40,104});ensure(worker.orders.size()==4&&!planner.open()&&game.team[0].metal==0);
        play(9);record="build/waiting-build.bmp";draw();
        ensure(worker.orders.front().planned==Power&&!game.find(0,Power,false));
        click(OpenTemplates);draw();click(NewBase);draw();click(CopyArea);draw();
        mouse=ground({31,95});mouseDown(1,false);mouse=ground({49,113});mouseUp(1);
        ensure(planner.layout.size()==4);draw();click(SaveBase);
        key(VK_ESCAPE);key('X');ensure(worker.orders.empty()&&library.bases[0].size()==4);
        key('T');draw();click(NewBase+1);draw();
        tap({34,100});click(PlanKind+Factory);tap({42,100});draw();
        click(UndoSite);ensure(planner.layout.size()==1);tap({42,100});
        record="build/sketch.bmp";draw();click(SaveBase);ensure(library.bases[1].size()==2);
        record="build/layouts.bmp";draw();
        action(Start);v.focus({40,102});key('T');draw();click(PickBase+4);
        tap({40,102});ensure(first()->orders.size()==2&&first()->orders.back().planned==Factory);
        key('X');key('T');draw();click(PickBase+1);tap({40,102});
        ensure(first()->orders.size()==4&&first()->orders[1].planned==Factory);
        game.team[0].metal=1600;play(580);ensure(first()->orders.empty()&&game.find(0,Factory));
        key('Z');key('T');draw();click(ClearBatch);click(AddProduct+1);click(AddProduct+1);
        click(AddProduct+2);click(SaveBatch);key('T');key('T');
        ensure(planner.mix[1]==2&&planner.mix[2]==1);
        record="build/mix.bmp";draw();click(PrintBatch);click(PrintBatch);
        ensure(first()->queue.size()==6&&first()->queue[1]==Truck);key(VK_ESCAPE);
        log<<"Passed four-site stamp, sketch, undo, copy, cross-match print, starter base and saved batches.\n";
        action(Start);game.bots[1]=false;
        auto& builder=game.add(0,Engineer,{61,88});
        key('E');ensure(first()==&builder);
        v.span=76;v.focus({78,100});v.adjust();
        key('T');draw();click(NewBase+2);draw();
        click(GridTwenty);click(GridMore);ensure(planner.quantity==21);
        click(GridLess);click(AddGrid);ensure(planner.layout.size()==20);
        click(PlanKind+Factory);click(GridFour);click(AddGrid);
        ensure(planner.layout.size()==24&&planner.layout.back().k==Factory);
        click(UndoSite);ensure(planner.layout.size()==20);click(UndoSite);ensure(planner.layout.empty());
        click(PlanKind+Power);key('3');key('7');ensure(planner.quantity==37);
        click(GridOne);key('1');key('0');key(VK_BACK);key('5');ensure(planner.quantity==15);
        click(GridSpacing);ensure(planner.spaced);click(GridSpacing);
        r.resize(960,624,v);draw();click(GridFifty);record="build/rollout-small.bmp";draw();
        r.resize(1440,850,v);v.span=76;v.focus({78,100});v.adjust();draw();
        click(GridFifty);draw();record="build/rollout.bmp";draw();
        ensure(preview.size()==50&&issue.empty());click(AddGrid);
        ensure(planner.layout.size()==50);record="build/rollout-added.bmp";draw();click(SaveBase);
        ensure(library.bases[2].size()==50);
        action(Start);auto& next=game.add(0,Engineer,{61,88});key('E');
        v.span=76;v.focus({78,100});v.adjust();
        game.team[0].metal=0;key('T');record="build/rollout-saved.bmp";draw();click(PickBase+5);
        mouse=ground({78,100});draw();ensure(preview.size()==50&&issue.empty());
        game.add(0,Power,preview[0].p);draw();ensure(!issue.empty());
        tap({78,100});ensure(next.orders.empty());
        click(FitSites);mouse=ground({78,100});record="build/rollout-fit.bmp";draw();
        ensure(planner.shifted==1&&issue.empty());tap({78,100});
        ensure(next.orders.size()==50&&!planner.open()&&game.team[0].metal==0);
        log<<"Passed quantity presets, typing, mixed grids, undo, saving, fitting and 50 queued sites.\n";
    }
    {
        action(Start);
        auto& tank=game.add(0,Tank,{42,101});auto& worker=game.add(0,Engineer,{45,101});
        selected={worker.id,tank.id};key(VK_END);draw();click(Pair);
        ensure(tank.escort&&worker.partner==tank.id);
        selected={tank.id};v.focus({45,101});v.span=27;v.adjust();draw();
        mouse=v.screen({53,103},game.nav.height({53,103}));mouseDown(2,false);mouseUp(2);
        ensure(worker.orders.size()==1&&tank.orders.empty());
        play(8);mouse={440,145};record="build/pairs.bmp";draw();
        selected={tank.id,worker.id};key('Q');
        order(v.screen({49,109}),v.screen({49,109}),false,false);
        ensure(worker.orders.size()==2&&tank.orders.empty());
        key('X');ensure(worker.orders.empty()&&worker.partner==tank.id);
        key('L');ensure(!tank.partner&&!worker.partner);
        log<<"Passed pairing, directing both via the escort, group append, stop and unpair.\n";
    }
    {
        action(Start);
        game.add(0,Power,{36,110});
        auto& ship=game.add(0,Leviathan,{72,61});ship.face=-1.35f;
        selected.clear();
        for(int i=0;i<4;++i)selected.push_back(game.add(0,Kind(Jet+i),ship.p+V{17.f,3.f*i}).id);
        v.yaw=0;v.tilt=.2f;v.span=48;v.focus(ship.p);draw();
        mouse=v.screen(ship.p,game.nav.height(ship.p)+3);
        mouseDown(2,false);mouseUp(2);ensure(game.deckCount(ship,true)==4);
        play(65);ensure(game.deckCount(ship)==4);
        ensure(first()==&ship);mouse={52,220};record="build/deck.bmp";draw();
        for(int i=0;i<4;++i)ensure(r.batches[Jet+i].size()==1&&r.batches[Jet+i][0].scale<1);
        click(LaunchType);ensure(first()->k==Jet&&game.deckCount(ship)==3);
        selected={ship.id};key('J');ensure(selected.size()==3&&!game.deckCount(ship));
        log<<"Passed right-click recovery, deck selection, single-type launch and launch all.\n";
    }
    {
        #include "specialists_client.h"
        #include "cargo_client.h"
        action(Start);
        auto& factory=game.add(0,Factory,{40,100});
        auto& field=game.add(0,Field,{36,109});
        auto& yard=game.add(0,Yard,game.harbor[0]);
        game.add(0,Core,{16,107});
        for(int i=0;i<3;++i)game.add(0,Power,{50.f+i*6,112});
        game.team[0].metal=5000;game.economy();
        key('Z');draw();click(BatchFive);draw();click(Buy+Behemoth);
        ensure(factory.queue.size()==1&&factory.queue.front()==Behemoth);
        key('V');draw();click(Buy+Tempest);
        key('C');draw();click(Buy+Leviathan);
        ensure(field.queue.size()==1&&yard.queue.size()==1&&game.team[0].reserved==24);
        play(280);
        auto* tank=game.find(0,Behemoth);auto* air=game.find(0,Tempest);
        ensure(tank&&air&&game.find(0,Leviathan)&&game.team[0].units==3);
        tank->p={56,91};air->p={70,94};tank->face=air->face=2.45f;
        v.yaw=0;v.tilt=.12f;v.span=36;v.focus({63,92});v.adjust();
        selected={tank->id};mouse={65,195};notice=0;hover=0;
        record="build/flagships.bmp";draw();
        ensure(r.batches[Behemoth].size()==1&&r.batches[Tempest].size()==1);
        selected={factory.id};record="build/flagship-queue.bmp";draw();
        log<<"Passed visible counter hints, flagship production, quantities and 3D rendering.\n";
    }
    {
        action(Start);game.bots[1]=false;
        auto& worker=game.add(0,Engineer,{50,91});
        selected={worker.id};key('B');draw();click(Construct+Radar);
        v.center={96,60};v.span=v.maxSpan();v.adjust();
        mouse=v.screen({88,59},game.nav.height({88,59}));
        record="build/radar-preview.bmp";draw();
        ensure(preview.size()==1&&preview[0].k==Radar);
        click(Construct+Jammer);mouse=v.screen({85,70},game.nav.height({85,70}));
        draw();ensure(preview.size()==1&&preview[0].k==Jammer);
        key(VK_ESCAPE);
        auto& radar=game.add(0,Radar,{80,62});
        auto& jammer=game.add(0,Jammer,{116,64});
        jammer.tier=2;game.economy();selected={radar.id};hover=jammer.id;
        mouse=v.screen(jammer.p,game.nav.height(jammer.p)+1);notice=0;
        record="build/coverage.bmp";draw();
        action(Start);
        auto& artillery=game.add(0,Arty,{45,96});
        auto& site=game.add(1,Factory,{66,98});
        selected={artillery.id};game.scan();v.center={46,89};v.span=122;v.adjust();
        mouse=v.screen(site.p,game.nav.height(site.p)+1.4f);hover=site.id;draw();
        ensure(previewTarget()==&site);
        order(mouse,mouse,false,false);game.fight(artillery);
        ensure(site.hp<spec[Factory].hp&&artillery.cd>0);
        mouse={58,292};hover=0;notice=0;game.economy();record="build/bombard.bmp";draw();
        log<<"Passed range previews, coverage overlays and siege artillery bombardment.\n";
    }
    {
        action(Start);game.team[0].metal=6000;
        auto& hq=*game.find(0,HQ);
        auto& f=game.add(0,Factory,{42,98});game.add(0,Power,{25,106});game.add(0,Core,{16,107});
        auto& turret=game.add(0,Turret,{34,93});game.economy();
        selected={f.id};draw();click(Upgrade);ensure(f.tier==1);
        selected={hq.id};draw();click(Upgrade);draw();click(Upgrade);ensure(hq.tier==3);
        selected={turret.id};draw();click(Upgrade);draw();ensure(string(turret.title())=="Medium turret");
        click(Upgrade);ensure(string(turret.title())=="Heavy turret");
        selected={f.id};v.span=44;v.focus(f.p);v.adjust();draw();click(Upgrade);ensure(f.tier==2);
        key('T');draw();click(ClearBatch);click(AddProduct+1);click(AddProduct+1);click(AddProduct+2);
        click(SendBatch);draw();ensure(planner.dispatch);
        mouse={v.w*.5f,v.h*.5f};V beforePan=v.center;
        mouseDown(2,false);mouse.x-=100;mouseUp(2);
        ensure(v.center.x>beforePan.x+1&&planner.dispatch&&game.waves.empty()&&f.queue.empty());
        ensure(selectionReach(game.beacons[2].p,Beacon::radius).liftWeight==5);
        click(Jump);ensure(!planner.open()&&game.waves.size()==1&&game.waves[0].order.beacon==0);
        play(28);ensure(game.waves[0].ready==1&&f.queue.size()==2&&game.dispatched==0);
        notice=0;mouse={600,352};record="build/group.bmp";draw();
        play(47);ensure(game.waves.empty()&&game.sent==3&&game.dispatched==1);
        log<<"Passed tier gates, turret upgrades, queue countdown and group departure.\n";
    }
    {
        action(Start);
        auto& ship=game.add(0,Ferry,{36,98});
        auto& tank=game.add(0,Tank,{36,98});
        auto& truck=game.add(0,Truck,{50,98});
        selected={tank.id,truck.id};v.span=57;v.focus({41,98});v.adjust();draw();
        mouse=v.screen(ship.p,game.nav.height(ship.p)+airY(Ferry)+.77f);
        mouseDown(2,false);mouseUp(2);
        ensure(first()==&ship&&game.cargoCount(ship,true)==2);
        play(2);ensure(tank.carrier==ship.id&&truck.boarding());
        selected={ship.id,truck.id};key(VK_END);draw();
        mouse={v.w*.5f,30};mouseDown(2,false);mouseUp(2);
        ensure(ship.hasDrop&&ship.dropBeacon==2&&truck.boarding());
        selected={ship.id};auto reach=selectionReach(game.beacons[2].p,Beacon::radius);
        ensure(reach.liftWeight==3&&reach.air==1);
        mouse={533,236};notice=0;record="build/pickup.bmp";draw();
        play(119);ensure(!ship.loading&&game.nav.island(tank.p)&&game.nav.island(truck.p));
        action(Start);
        auto& lift=game.add(0,Ferry,{37,98});
        for(int i=0;i<5;++i)game.add(0,Tank,{40.f+i*3,98});
        auto& busy=game.add(0,Tank,{37,99});game.command(busy,{39,108});
        selected={lift.id};draw();click(LoadNearby);ensure(game.cargoCount(lift,true)==4&&!busy.boarding());
        key('X');ensure(!lift.loading&&!game.cargoCount(lift,true));
        key('U');ensure(game.cargoCount(lift,true)==4);
        key('X');auto* one=game.find(0,Tank);
        ensure(game.board(*one,lift).empty()&&game.deliver(lift,game.nav.middle,2).empty());
        selected={one->id};key('X');ensure(!lift.loading&&!lift.hasDrop);
        selected={one->id,lift.id};v.span=42;v.focus(game.nav.middle);v.adjust();
        mouse=v.screen(game.nav.middle+V{3,1},game.nav.height(game.nav.middle+V{3,1}));
        mouseDown(2,false);mouseUp(2);
        ensure(one->waits(game.nav)&&lift.orders.empty());
        play(20);ensure(one->carrier==lift.id);
        log<<"Passed targeted boarding, mixed selections, landing before pickup completes and four-seat quick load.\n";
    }
    #include "route_client.h"
    #include "challenge_client.h"
    {
        auto before=profiles;
        auto savedCommander=commander();
        commander()=Commander{};
        Journal j;j.measured=true;j.armies[0].trained[Gunship]=5;
        commander().history.push_front(j);
        auto& p=profiles.plan(game.mode);
        p=OpeningProfile{};p.useSteps=true;p.steps={Engineer,Mine,Field};
        action(Start);
        ensure(game.botStyle.samples==1&&game.botStyle.preference[Gunship]==100&&game.botStyle.opening==p.steps);
        p.steps={Engineer,Mine,Yard};
        ensure(game.botStyle.opening.back()==Field);
        action(Practice);
        ensure(game.practice&&!game.botStyle.personalized());
        commander()=std::move(savedCommander);profiles=std::move(before);
        log<<"Passed deployment profile snapshot, local army mix and practice isolation.\n";
    }
    game.bots[1]=true;action(Start);
    r.resize(1920,1080,v);v.span=v.maxSpan();v.center=game.nav.middle;v.adjust();
    for(int i=0;i<320;++i)game.add(i%2,Kind((i/2)%12),{9.f+float(i%40)*4,15.f+float(i/40)*11}).sight=2;
    draw();ensure(r.overviewTerrain&&r.batches[Tank].empty());
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<18;i++){clock+=.02f;if(i==17)record="build/load.bmp";draw();}
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    log<<"Client checks passed, "<<(r.software?"WARP":"D3D hardware")<<", 18 stress frames including readback in "<<seconds<<" s\n";
}
