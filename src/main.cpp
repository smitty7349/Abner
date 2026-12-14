#include "app.h"
#include <chrono>
#include <fstream>
#include <mmsystem.h>
#include <cstring>
#include <cwchar>
namespace riven {
static bool testing=false;
static bool held(int code){return !testing&&(GetKeyState(code)&0x8000)!=0;}
void App::audio(int index){
    if(!sound||testing)return;
    static std::array<vector<char>,4> sounds;
    auto& wave=sounds[index];
    if(wave.empty()){
        constexpr int count=6400;
        wave.resize(44+count*2);
        auto put=[&](int off,int val,int n=4){memcpy(wave.data()+off,&val,n);};
        memcpy(wave.data(),"RIFF",4);put(4,36+count*2);memcpy(wave.data()+8,"WAVEfmt ",8);
        put(16,16);put(20,1,2);put(22,1,2);put(24,24000);put(28,48000);put(32,2,2);put(34,16,2);
        memcpy(wave.data()+36,"data",4);put(40,count*2);
        float freq[]={594,386,134,778};
        for(int i=0;i<count;++i){
            float t=i/24000.f;
            float s=sinf(2*pi*t*(freq[index]+t*(index==2?-230.f:320.f)));
            put(44+i*2,int(3700*s*expf(-t*22)*min(1.f,t*400)),2);
        }
    }
    PlaySoundA(wave.data(),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
void App::notify(string s){message=s;notice=2;audio(2);}
Entity* App::first(){
    for(int id:selected)if(auto* e=game.get(id))if(e->active())return e;
    return nullptr;
}
vector<int> App::idleUnits()const{
    vector<int> ids;
    for(auto& e:game.all)if(!e.side&&game.idle(e))ids.push_back(e.id);
    return ids;
}
vector<Entity*> App::producers(){
    auto* e=first();
    if(!e||!producer(e->k))return {};
    vector<Entity*> sites;
    for(int id:selected)if(auto* f=game.get(id)){
        if(!f->up()||f->k!=e->k||f->side)return {};
        sites.push_back(f);
    }
    return sites;
}
Entity* App::pick(V m,bool own){
    float best=1.03f;Entity* hit=nullptr;
    for(auto& e:game.all)if(e.active()&&(!e.side||(!own&&e.sight==2))){
        float h=game.nav.height(e.p)+airY(e.k)+(e.k==HQ?2.24f:e.type().size*.53f);
        float radius=max(10.f,(e.type().size+.31f)*v.scale());
        float d=dist(m,v.screen(e.p,h))/radius;
        if(d<best){best=d;hit=&e;}
    }
    return hit;
}
void App::reset(MatchMode mode){
    r.terrainTime=-1;
    game.reset(mode);v.area=game.nav;menu=true;v.intro=true;v.yaw=v.tilt=0;paused=help=build=false;
    v.targetSpan=edgeTime=0;v.savedSpan=48;v.savedCenter=game.nav.home(0);v.savedYaw=v.savedTilt=0;
    restCamera();
    selected.clear();for(auto& s:groups)s.clear();
    ghost=-1;hover=0;drag=0;notice=acc=pingTime=0;speed=1;batch=1;
    changedBeacon=-1;beaconTimer=0;
    queueMode=idleOpen=false;idlePage=0;completed.clear();
    lesson=Orientation;practicedOrders=practicedStance=false;
}
void App::select(Kind k){
    Entity* e=game.find(0,k);
    if(!e){
        if(k==Engineer)notify("Select your HQ with H and train a hover engineer.");
        else if(k>=Factory&&k<=Field)notify(string("Build a ")+spec[k].name+" first. Press B for construction.");
        else notify("None available");
        return;
    }
    if(auto* current=first();current&&current->k==k)
        for(auto& b:game.all)if(b.k==k&&!b.side&&b.up()&&b.id>current->id){e=&b;break;}
    selected={e->id};build=false;ghost=-1;
    v.focus(e->p);
    audio(0);
}
bool App::lessonDone(){
    switch(lesson){
    case FirstWorker:return game.find(0,Engineer)!=nullptr;
    case FirstMine:return game.find(0,Mine)!=nullptr;
    case FirstReactor:return game.find(0,Power)!=nullptr;
    case FirstFactory:return game.find(0,Factory)!=nullptr;
    case FirstTank:return game.find(0,Tank)!=nullptr;
    case FirstOrders:return practicedOrders;
    case FirstStance:return practicedStance;
    case FirstBeacon:return game.beacons[0].owner==0;
    default:return true;
    }
}
void App::focusLesson(){
    build=idleOpen=false;ghost=-1;
    v.yaw=v.tilt=0;v.span=48;
    auto focus=[&](Kind k){
        auto* unit=game.find(0,k);
        if(!unit)return false;
        selected={unit->id};v.focus(unit->p);return true;
    };
    if(lesson>=FirstOrders&&lesson<=FirstBeacon&&focus(Tank)){
        if(lesson==FirstBeacon)v.focus(game.beacons[0].p);
        return;
    }
    if(lesson>=FirstTank&&lesson<=FirstBeacon&&focus(Factory))return;
    if(lesson>=FirstMine&&lesson<=FirstBeacon&&focus(Engineer)){
        v.focus(game.nav.home(0));
        return;
    }
    focus(HQ);
}
void App::action(int id){
    audio(0);
    auto* e=first();
    notice=0;
    switch(id){
    case LessonFocus:if(game.practice)focusLesson();break;
    case LessonNext:case LessonBack:
        if(game.practice){
            lesson=clamp(lesson+(id==LessonNext?1:-1),int(Orientation),int(Ready));
            focusLesson();
        }
        break;
    case Practice:case Start:{
        reset(game.mode);menu=false;v.intro=false;v.center=game.nav.home(0)+V{1,-2};v.span=48;v.adjust();
        selected={game.find(0,HQ)->id};
        if(id==Practice){game.practice=true;break;}
        message=game.stationary?"Train a Hover engineer below. When ready, press B for all buildings.":
            "Choose Extractor below, then click the gold deposit to earn more metal.";
        notice=9;break;}
    case Mode:game.mode=MatchMode::Classic;break;
    case Mode+20:game.mode=MatchMode::Blitz;break;
    case FlagMode:game.mode=MatchMode::Flags;break;
    case HillMode:game.mode=MatchMode::Hill;break;
    case SiegeMode:game.mode=MatchMode::Siege;break;
    case OurFlag:case TheirFlag:v.focus(game.flags[id-OurFlag].p);break;
    case Headquarters:case FixedHQ:game.stationary=id==FixedHQ;reset(game.mode);advance(0);break;
    case Help:drag=0;help=!help;manual=ManualControls;break;
    case ManualControls:case ManualRoles:case ManualField:case ManualModes:manual=id;break;
    case Pause:drag=0;paused=!paused;break;
    case MapView:drag=0;v.toggleMap();restCamera();break;
    case EdgePan:edgePan=!edgePan;restCamera();break;
    case Sound:sound=!sound;break;
    case Reset:reset(game.mode);break;
    case Center:select(HQ);break;
    case Worker:select(Engineer);break;
    case All:
        build=false;ghost=-1;selected.clear();
        for(auto& b:game.all)if(!b.side&&b.up()&&trainedUnit(b.k)&&b.k!=Ferry&&b.k!=Engineer)selected.push_back(b.id);
        break;
    case BatchOne:batch=1;break;
    case BatchFive:batch=5;break;
    case BatchTen:batch=10;break;
    case AllSites:
        if(e&&producer(e->k)){
            selected.clear();
            for(auto& site:game.all)if(!site.side&&site.k==e->k&&site.up())selected.push_back(site.id);
        }
        break;
    case Repeat:{
        auto sites=producers();
        bool on=std::any_of(sites.begin(),sites.end(),[](auto f){return !f->repeat;});
        for(auto f:sites)f->repeat=on;
        break;}
    case Cancel:{
        Entity* longest=nullptr;
        for(auto f:producers())if(!longest||f->queue.size()>=longest->queue.size())longest=f;
        if(longest)game.cancel(*longest);
        break;}
    case CancelSite:
        if(e&&!e->mobile()&&e->progress<1){
            game.cancelSite(*e);selected.clear();audio(1);
        }
        break;
    case LocalPower:
        if(e&&e->fixed){build=true;ghost=Power;}
        break;
    case Stop:
        queueMode=false;
        for(int i:selected)if(auto b=game.get(i)){
            b->orders.clear();b->rally.clear();b->finishedTick=-1;completed.erase(i);
        }
        break;
    case QueueMode:queueMode=!queueMode;break;
    case IdlePanel:idleOpen=!idleOpen;idlePage=0;break;
    case IdlePrevPage:idlePage=max(0,idlePage-1);break;
    case IdleNextPage:++idlePage;break;
    case IdleNext:{
        auto ids=idleUnits();
        if(ids.empty()){notify("No idle units");break;}
        auto next=std::upper_bound(ids.begin(),ids.end(),e?e->id:0);
        action(IdleUnit+(next==ids.end()?ids.front():*next));
        break;}
    case Finished:{
        vector<int> ready;
        for(auto& entry:completed)if(auto* b=game.get(entry.first);b&&b->up()&&b->finishedTick>=0)ready.push_back(b->id);
        if(!ready.empty()){
            selected=ready;v.focus(first()->p);build=idleOpen=false;ghost=-1;
        }
        completed.clear();
        break;}
    case BalancedMode:case DefenseMode:case AttackMode:{
        Stance mode=id==AttackMode?Stance::Attack:id==DefenseMode?Stance::Defense:Stance::Balanced;
        int skipped=0;
        for(int i:selected)if(auto* b=game.get(i);b&&!b->side&&b->mobile()){
            if(!b->setStance(mode))++skipped;
            else if(game.practice&&mode!=Stance::Balanced)practicedStance=true;
        }
        if(skipped){message="Support units keep their current stance";notice=2;}
        break;}
    case Build:
        if(!e||!e->builds()){
            auto* worker=game.find(0,Engineer);
            if(worker){
                for(auto& b:game.all)if(b.side==0&&b.k==Engineer&&b.up()&&b.orders.empty()){worker=&b;break;}
                e=worker;v.span=max(v.span,48.f);v.focus(e->p);
            }else if(!e||!e->fixed){select(HQ);e=first();}
        }
        if(e&&(e->builds()||e->fixed)){
            selected={e->id};build=true;ghost=-1;
        }
        break;
    case Back:build=false;ghost=-1;break;
    case Speed:speed=speed==1?2.f:speed==2?4.f:1.f;break;
    case Exit:PostMessageW(window,WM_CLOSE,0,0);break;
    default:
        if(id>=IdleUnit){
            if(auto* b=game.get(id-IdleUnit);b&&!b->side&&game.idle(*b)){
                selected={b->id};v.focus(b->p);build=idleOpen=false;ghost=-1;
            }
        }else if(id>=PlayerCount&&id<PlayerCount+3&&menu&&game.nav.frontier()){
            game.players=2+id-PlayerCount;reset(game.mode);advance(0);
        }else if(id>=MapChoice&&id<MapChoice+5&&menu){
            auto map=MapId(id-MapChoice);
            if(game.nav.id!=map){
                game.nav.load(map);reset(game.mode);
                r.bake(game);r.bakeMap(v.area);advance(0);
            }
        }else if(id>=Level&&id<Level+3&&menu)game.difficulty=Difficulty(id-Level);
        else if(id>=Jump&&id<Jump+5)v.focus(game.beacons[id-Jump].p);
        else if(id>=Suggest&&id<=Suggest+ShieldHub){
            action(Build);
            if(first()&&first()->builds())ghost=id-Suggest;
        }
        else if(id>=Construct&&id<Jump)ghost=id-Construct;
        else if(id>=Buy&&id<Construct&&!producers().empty()){
            auto k=Kind(id-Buy);
            int count=k==Leviathan?1:held(VK_SHIFT)?5:batch;
            auto result=game.enqueueBatch(selected,k,count);
            if(result.added&&build&&k==Engineer){build=false;ghost=-1;}
            if(!result.error.empty())
                notify((result.added?std::to_string(result.added)+" queued. ":"")+result.error);
        }else if(id>=Scout+40&&id<Scout+43)select(Kind(Factory+(id-Scout-40)));
    }
}
Entity* App::previewTarget(){
    if(menu||help||paused||build||drag||game.winner>=0||selected.empty()||
        mouse.z<View::top||mouse.z>v.h-View::bottom||v.mini().has(mouse))return nullptr;
    for(auto& b:buttons)if(b.rect.has(mouse))return nullptr;
    for(auto& b:game.beacons)if(dist(v.beaconLabel(b.p),mouse)<=16)return nullptr;
    if(game.mode==MatchMode::Flags&&!game.practice)for(auto& flag:game.flags)
        if(dist(v.flagLabel(flag.p),mouse)<=18)return nullptr;
    auto* e=pick(mouse,false);
    return e&&e->side&&e->sight==2?e:nullptr;
}
void App::key(int code){
    restCamera();
    if(code==VK_F1){action(Help);return;}
    if(help){
        if(code==VK_ESCAPE||code==VK_SPACE)help=false;
        else if(code==VK_TAB||code==VK_RIGHT)manual=manual==ManualModes?ManualControls:manual+1;
        else if(code==VK_LEFT)manual=manual==ManualControls?ManualModes:manual-1;
        return;
    }
    if(menu||game.winner>=0){if(code==VK_SPACE||code==VK_RETURN)action(Start);return;}
    if(code==VK_ESCAPE){
        if(paused)action(Pause);
        else if(ghost>=0||build)action(Back);
        else if(idleOpen)action(IdlePanel);
        else if(queueMode)action(QueueMode);
        else action(Pause);
        return;
    }
    if(code==VK_SPACE){action(Pause);return;}
    if(paused)return;
    if(code>='1'&&code<='9'){
        auto& group=groups[code-'0'];
        if(held(VK_CONTROL))group=selected;
        else{selected=group;build=false;ghost=-1;if(auto b=first())v.focus(b->p);}
        return;
    }
    switch(code){
    case VK_TAB:action(All);break;
    case 'E':action(Worker);break;
    case 'H':action(Center);break;
    case 'B':action(Build);break;
    case 'Z':action(Scout+40);break;
    case 'C':action(Scout+41);break;
    case 'V':action(Scout+42);break;
    case 'X':action(Stop);break;
    case 'Q':action(QueueMode);break;
    case 'I':action(IdleNext);break;
    case 'G':
        if(auto* enemy=previewTarget()){
            auto odds=game.estimate(selected,*enemy);
            if(auto* ally=game.get(odds.addId)){
                selected.push_back(ally->id);notice=0;audio(0);
            }
        }
        break;
    case VK_F3:action(BalancedMode);break;
    case VK_F4:action(DefenseMode);break;
    case VK_F5:action(AttackMode);break;
    case 'R':action(Repeat);break;
    case VK_F2:action(EdgePan);break;
    case VK_ADD:case VK_OEM_PLUS:case VK_PRIOR:zoom(.84f);break;
    case VK_SUBTRACT:case VK_OEM_MINUS:case VK_NEXT:zoom(1/.84f);break;
    case VK_HOME:v.yaw=v.tilt=0;v.adjust();break;
    case 'M':action(MapView);break;
    }
}
void App::mouseDown(int button,bool dbl){
    restCamera();
    if(button==1)for(auto b:buttons)if(b.rect.has(mouse)){action(b.id);return;}
    if(paused||menu||help||game.winner>=0)return;
    if(button==2&&(build||ghost>=0)){action(Back);return;}
    if(v.mini().has(mouse)){
        if(button==1){v.focus(v.miniWorld(mouse));drag=4;}
        if(button==2)order(mouse,mouse,false,true);
        return;
    }
    if(mouse.z<62||mouse.z>v.h-117)return;
    if(button==1&&held(VK_MENU)){down=mouse;pan=v.center;drag=5;v.targetSpan=0;return;}
    if(button==1&&ghost>=0&&first()){
        bool again=held(VK_SHIFT)&&!first()->fixed;
        V p=v.world(mouse);string why=game.place(*first(),Kind(ghost),p,true,again||queueMode);
        if(why.empty()){
            if(!again){ghost=-1;build=false;}
            notice=0;ping=p;pingTime=1;audio(1);
        }
        else notify(why);
        return;
    }
    if(dbl&&button==1){
        auto* e=pick(mouse,true);
        if(e){selected.clear();for(auto& b:game.all)if(b.up()&&!b.side&&b.k==e->k)selected.push_back(b.id);}
        else if(v.span>85)v.focus(v.world(mouse));
        return;
    }
    down=mouse;pan=v.center;drag=button;v.targetSpan=0;
}
void App::mouseUp(int button){
    restCamera();
    if(drag==5){drag=0;return;}
    if(drag==button&&!menu&&!help&&!paused&&game.winner<0){
        if(button==1){
            bool add=held(VK_SHIFT);
            if(!add)selected.clear();
            build=false;ghost=-1;
            if(dist(down,mouse)<6){
                auto* e=pick(mouse,true);
                if(e){
                    if(chosen(e->id))selected.erase(std::remove(selected.begin(),selected.end(),e->id),selected.end());
                    else selected.push_back(e->id);
                    if(!add&&v.overview())v.focus(e->p);
                }
            }else{
                Rect b{min(mouse.x,down.x),min(mouse.z,down.z),fabsf(mouse.x-down.x),fabsf(mouse.z-down.z)};
                for(auto& e:game.all)if(e.up()&&e.mobile()&&!e.side&&!chosen(e.id)&&b.has(v.screen(e.p,game.nav.height(e.p)+airY(e.k))))selected.push_back(e.id);
            }
            if(!selected.empty())audio(0);
        }
        if(button==2){
            if(selected.size()<=1&&dist(mouse,down)>8)navigate(0,{},false);
            else order(down,mouse,dist(mouse,down)>10,false);
        }
    }
    drag=0;
}
void App::order(V from,V to,bool line,bool mini){
    V a=mini?v.miniWorld(from):v.world(from),b=mini?a:v.world(to);
    auto* target=mini||line?nullptr:pick(to,false);
    if(selected.empty())return;
    int rallyBeacon=-1;
    if(!line)for(int index=0;index<int(game.beacons.size());++index){
        auto& beacon=game.beacons[index];
        if(mini?dist(to,v.miniPoint(beacon.p))<=7:dist(to,v.beaconLabel(beacon.p))<=16){
            b=beacon.p;target=nullptr;rallyBeacon=index;break;
        }
    }
    bool flagOrder=false;
    if(!line&&!game.practice&&game.mode==MatchMode::Flags)for(auto& flag:game.flags){
        if(mini?dist(to,v.miniPoint(flag.p))<=6:dist(to,v.flagLabel(flag.p))<=18){
            b=flag.p;target=nullptr;flagOrder=true;rallyBeacon=-1;break;
        }
    }
    int n=int(selected.size()),i=0;
    int cols=int(ceilf(sqrtf(float(n))));
    bool islandTrip=dist(b,game.nav.middle)<9*game.nav.scale;
    int skipped=0,full=0;
    vector<Entity*> group;
    for(int id:selected)if(auto* e=game.get(id))group.push_back(e);
    // Preserve left-to-right order along the line to reduce crossing paths.
    if(line)std::stable_sort(group.begin(),group.end(),[&](Entity* u,Entity* v){
        return dot(u->p,b-a)<dot(v->p,b-a);
    });
    for(auto* e:group){
        if(!e->up()||target==e)continue;
        if(target&&target->side!=e->side&&(e->mobile()||!producer(e->k))&&!game.canHit(*e,*target)){
            ++skipped;continue;
        }
        V p=b;
        if(line&&n>1)p=a+(b-a)*(i/float(n-1));
        else if(target)p=target->p;
        else if(flagOrder&&n>1)p+=unit(i*2.39996f)*min(3.f,1.1f*sqrtf(float(i)));
        else if(rallyBeacon>=0&&n>1)p+=unit(i*2.39996f)*min(6.6f,1.44f*sqrtf(float(i)));
        else if(n>1&&!islandTrip)p+=V{(i%cols-(cols-1)*.5f)*2.55f,(i/cols-((n-1)/cols)*.5f)*2.55f};
        bool patrol=held('P'),append=held(VK_SHIFT)||(queueMode&&e->mobile());
        if(!game.command(*e,p,append,target?target->id:0,patrol,rallyBeacon)){
            if(e->mobile()||producer(e->k))++full;
            continue;
        }
        completed.erase(e->id);
        if(game.practice&&e->orders.size()>1)practicedOrders=true;
        if(e->waits(game.nav)&&!game.find(0,Ferry))notify("Island order queued. Train a dropship at an airfield.");
        ++i;
    }
    if(full){
        notify(std::to_string(full)+(full==1?" queue full":" queues full")+"    /    "+std::to_string(i)+" orders accepted");
        if(!i)return;
    }else if(skipped&&target){
        string type=domainLabel(game.targetClass(*target));
        if(!i){
            notify(target->reboot>0?"HQ is recovering":type+" target    /    Select a unit with "+type+" in its target list");
            return;
        }
        message=std::to_string(i)+" responding    /    "+std::to_string(skipped)+" kept their orders";
        notice=2;
    }
    ping=b;pingTime=.82f;audio(1);
}
void App::zoom(float factor){
    if(menu||paused||help||drag||game.winner>=0)return;
    restCamera();
    v.wheelPixel=mouse;
    if(mouse.z<View::top||mouse.z>v.h-117||v.mini().has(mouse))
        v.wheelPixel={v.w*.5f,View::top+v.playHeight()*.5f};
    v.targetSpan=clamp((v.targetSpan?v.targetSpan:v.span)*factor,15.f,v.maxSpan());
    if(factor>1&&v.span<100){
        v.savedCenter=v.center;v.savedSpan=v.span;v.savedTilt=v.tilt;v.savedYaw=v.yaw;
    }
}
V App::pointerPan(float seconds,bool inside){
    if(!edgePan||!inside||drag||v.targetSpan||held(VK_CONTROL)){
        edgeTime=0;return {};
    }
    if(waitForMotion&&sq(mouse-panRest)<16)return {};
    waitForMotion=false;
    float top=View::top,bottom=v.h-View::bottom;
    // The active bands start inside the battlefield, ahead of the window
    // frame. Keep the HUD, minimap and interactive overlays steady.
    bool border=mouse.z<8||mouse.z>v.h-8;
    bool blocked=(!border&&(mouse.z<top||mouse.z>bottom))||v.mini().has(mouse);
    for(auto& button:buttons)if(button.rect.has(mouse)){blocked=true;break;}
    auto axis=[](float at,float extent){
        float toward=at/extent-.5f;
        float depth=clamp((fabsf(toward)-.27f)/.21f,0.f,1.f);
        return copysignf(depth*depth*(3-2*depth),toward);
    };
    V drive{axis(mouse.x,v.w),axis(mouse.z-top,bottom-top)};
    if(blocked||sq(drive)<.0001f){edgeTime=0;return {};}
    // Let the player pick a passing unit without chasing it. The very rim
    // remains available for an uninterrupted sweep through a crowd.
    bool rim=mouse.x<v.w*.035f||mouse.x>v.w*.965f||
        mouse.z<top+.035f*v.playHeight()||mouse.z>bottom-.035f*v.playHeight();
    if(!rim){
        if(pick(mouse,false)){edgeTime=0;return {};}
        for(auto& b:game.beacons)if(dist(mouse,v.beaconLabel(b.p))<19){edgeTime=0;return {};}
    }
    if(dot(drive,panDirection)<0)edgeTime=0;
    edgeTime+=seconds;
    // When the entire map fits, intentional pressure at its rim moves
    // smoothly into the selected region. A parked cursor after M never zooms.
    if(v.overview()||(v.span>=v.area.W&&fabsf(drive.x)>.9f)){
        if(!rim)edgeTime=0;
        if(edgeTime>.35f){
            v.wheelPixel=mouse;v.targetSpan=v.area.W*.63f;
            edgeTime=0;
        }
        return {};
    }
    return drive*clamp((edgeTime-.06f)/.14f,0.f,1.f);
}
void App::navigate(float seconds,V keys,bool inside){
    v.zoomStep(seconds);
    if(drag==2&&selected.size()<=1&&dist(down,mouse)>8)drag=5;
    panDirection=pointerPan(seconds,inside&&sq(keys)==0);
    if(drag==3||drag==5){
        v.center=pan+(v.right*(down.x-mouse.x)+perp(v.right)*((down.z-mouse.z)/v.pitch))/v.scale();
    }else if(drag==4){
        v.center=v.miniWorld(mouse);
    }else{
        keys+=panDirection;
        if(sq(keys)>1)keys=norm(keys);
        float step=seconds*min(250.f,v.span*.78f);
        v.center+=(v.right*keys.x+perp(v.right)*(keys.z/v.pitch))*step;
    }
    v.adjust();
}
void App::advance(float seconds){
    if(!paused&&!help)clock+=seconds;
    if(menu){
        v.span=max(20.f,13.f*v.w/v.h);
        v.center=game.nav.home(0)+V{-v.span*.2f+sinf(clock*.16f)*.7f,-2.4f+cosf(clock*.17f)};v.adjust();return;
    }
    if(paused||help||game.winner>=0)return;
    V dir{};bool inside=false;
    if(!testing){
        POINT pt{};
        inside=GetForegroundWindow()==window&&GetCursorPos(&pt)&&ScreenToClient(window,&pt)
            &&pt.x>=0&&pt.y>=0&&pt.x<int(r.width)&&pt.y<int(r.heightPx);
        if(inside)mouse=V{float(pt.x),float(pt.y)}/r.dpi;
        dir={float(held('D')-held('A')),float(held('S')-held('W'))};
        v.yaw=remainderf(v.yaw+(held(VK_RIGHT)-held(VK_LEFT))*seconds*1.7f,2*pi);
        v.tilt=clamp(v.tilt+seconds*(held(VK_UP)-held(VK_DOWN)),-1.34f,1.1f);
    }
    navigate(seconds,dir,inside);
    pingTime-=seconds;notice-=seconds;beaconTimer-=seconds;
    bool hadWorker=game.find(0,Engineer)!=nullptr;
    int before=game.ticks;
    int captures=game.team[0].captures-game.team[1].captures;
    acc+=seconds*speed;
    while(acc>=dt){
        std::array<int,5> owners;
        for(int i=0;i<5;++i)owners[i]=game.beacons[i].owner;
        game.step();acc-=dt;
        for(int i=0;i<5;++i)if(owners[i]!=game.beacons[i].owner){
            changedBeacon=i;beaconTimer=3;
        }
    }
    int change=game.team[0].captures-game.team[1].captures-captures;
    if(change){
        message=change>0?"You captured the flag!":"Rival captured the flag";
        notice=3;audio(change>0?3:2);
    }
    if(game.ticks!=before)for(auto& unit:game.all)
        if(!unit.side&&unit.finishedTick>before)completed[unit.id]=clock+5;
    for(auto it=completed.begin();it!=completed.end();){
        auto* unit=game.get(it->first);
        if(it->second<=clock||!unit||!unit->up()||unit->finishedTick<0)it=completed.erase(it);
        else ++it;
    }
    if(!hadWorker&&game.find(0,Engineer)){
        if(build&&first()&&first()->fixed&&ghost<0)action(Build);
        message="Engineer ready. Press B for construction or E to select the engineer.";
        notice=6;audio(1);
    }
    selected.erase(std::remove_if(selected.begin(),selected.end(),[&](int i){return !game.get(i);}),selected.end());
    if(!first()){build=false;ghost=-1;}
    auto* obj=pick(mouse,false);hover=obj?obj->id:0;
}
void App::draw(){
    V site=v.world(mouse);bool good=false;
    if(ghost>=0&&first())good=game.place(*first(),Kind(ghost),site,false,queueMode||held(VK_SHIFT)).empty();
    r.draw(game,v,clock,menu,ghost,site,good);
    hud();
    if(record){r.save(record);record=nullptr;}
    check(r.swap->Present(testing?0:1,0));
}
}

using namespace riven;
static LRESULT CALLBACK process(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    App* a=reinterpret_cast<App*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(!a)return DefWindowProcW(hwnd,msg,wp,lp);
    auto pointer=[&](){a->mouse=V{float(GET_X_LPARAM(lp)),float(GET_Y_LPARAM(lp))}/a->r.dpi;};
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={960,624};return 0;
    case WM_KILLFOCUS:
        if(!testing&&!a->menu&&a->game.winner<0)a->paused=true;
        a->drag=0;return 0;
    case WM_MOUSEMOVE:pointer();return 0;
    case WM_CAPTURECHANGED:a->drag=0;return 0;
    case WM_MOUSEWHEEL:{
        POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd,&p);a->mouse=V{float(p.x),float(p.y)}/a->r.dpi;
        a->zoom(powf(.84f,GET_WHEEL_DELTA_WPARAM(wp)/120.f));return 0;}
    case WM_LBUTTONDBLCLK:case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        pointer();SetCapture(hwnd);a->mouseDown(msg==WM_RBUTTONDOWN?2:msg==WM_MBUTTONDOWN?3:1,msg==WM_LBUTTONDBLCLK);return 0;
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:
        pointer();a->mouseUp(msg==WM_LBUTTONUP?1:msg==WM_RBUTTONUP?2:3);ReleaseCapture();return 0;
    case WM_KEYDOWN:if(!(lp&(1LL<<30)))a->key(int(wp));return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
    testing=wcsstr(args,L"--verify")!=nullptr;
    SetProcessDPIAware();
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    try{
        WNDCLASSW wc{};wc.style=CS_DBLCLKS;
        wc.hInstance=instance;wc.lpfnWndProc=process;
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
        wc.lpszClassName=L"AbnerRivenWindow";
        if(!RegisterClassW(&wc))return 1;
        RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
        int w=min(1560L,work.right-work.left-24),h=min(954L,work.bottom-work.top-24);
        HWND window=CreateWindowExW(0,wc.lpszClassName,L"Abner  |  Skirmish",WS_OVERLAPPEDWINDOW,
            work.left+(work.right-work.left-w)/2,work.top+(work.bottom-work.top-h)/2,w,h,nullptr,nullptr,instance,nullptr);
        if(!window)throw std::runtime_error("Cannot create window");
        App app;app.window=window;app.r.init(window,app.game);
        SetWindowLongPtrW(window,GWLP_USERDATA,(LONG_PTR)&app);
        if(testing){app.testClient();return 0;}
        ShowWindow(window,show);UpdateWindow(window);
        using Timer=std::chrono::steady_clock;
        auto before=Timer::now();
        for(;;){
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)return 0;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(IsIconic(window)){WaitMessage();before=Timer::now();continue;}
            RECT size{};GetClientRect(window,&size);
            app.r.resize(size.right,size.bottom,app.v);
            auto now=Timer::now();
            app.advance(min(.15f,std::chrono::duration<float>(now-before).count()));before=now;app.draw();
            if(app.paused||app.help||app.game.winner>=0||GetForegroundWindow()!=window){
                MsgWaitForMultipleObjects(0,nullptr,FALSE,80,QS_ALLINPUT);before=Timer::now();
            }
        }
    }catch(const std::exception& ex){
        if(testing)std::ofstream("build/client.txt")<<"ERROR "<<ex.what();
        else MessageBoxA(nullptr,ex.what(),"Abner",MB_OK|MB_ICONERROR);
        return 1;
    }
}
