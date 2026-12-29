#include "app.h"
#include "terrain_ops.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <mmsystem.h>
#include <cstring>
#include <cwchar>
namespace riven {
static bool testing=false;
static bool held(int code){return !testing&&(GetKeyState(code)&0x8000)!=0;}
#include "front.h"
#include "career_front.h"
#include "space_front.h"
#include "command_front.h"
#include "battalion_front.h"
#include "directive_front.h"
#include "diplomacy_front.h"
#include "passenger_front.h"
#include "living_front.h"
#include "type_front.h"
#include "academy_front.h"
#include "challenge_front.h"
#include "film_io.h"
#include "duel_front.h"
#include "strategy_front.h"
void App::audio(int index){
    if(sound&&!testing)soundtrack.cue(index);
}
void App::notify(string s){message=s;notice=2;audio(2);}
void App::saveProfiles(){
    if(!testing&&!profiles.save()){
        profile.note="Session only. Could not save local profiles.";
        if(menu)ruleEdit.note=profile.note;
        if(!profile.open){message=profile.note;notice=5;}
    }
}
void App::saveLibrary(const string& confirmation){
    message=testing||library.save()?confirmation:"Saved for this session only. Cannot write local templates.";
    notice=4;audio(1);
}
Entity* App::first(){
    for(int id:selected)if(auto* e=game.get(id))if(e->active())return e;
    return nullptr;
}
// A loaded transport waiting for a landing order also belongs in the idle
// picker. It stays busy for pairing and automatic passenger assignment.
static bool availableForOrders(const Game& g,const Entity& e){
    if(!transport(e.k)||!e.loading)return g.idle(e);
    if(!e.up()||e.hasDrop||e.wave)return false;
    int aboard=g.cargoCount(e);
    return aboard>0&&aboard==g.cargoCount(e,true);
}
vector<int> App::idleUnits()const{
    vector<int> ids;
    for(auto& e:game.all)if(!e.side&&availableForOrders(game,e))ids.push_back(e.id);
    return ids;
}
vector<Entity*> App::leaders(){
    vector<Entity*> group;
    for(int id:selected)if(auto* e=game.get(id)){
        if(e->escort)e=game.get(e->partner);
        if(e&&!e->side&&std::find(group.begin(),group.end(),e)==group.end())group.push_back(e);
    }
    return group;
}
Reach App::selectionReach(V target,float radius,vector<Approach>* approaches){
    Reach result;
    auto count=[&](Kind k,Access route,int n=1){
        int weight=n*captureWeight(k);
        if(route==Access::Blocked)result.blocked+=n;
        else if(route==Access::Support)result.air+=n;
        else if(route==Access::Ferry){result.lift+=n;result.liftWeight+=weight;}
        else{result.direct+=n;result.directWeight+=weight;}
    };
    if(planner.dispatch){
        if(auto* site=first())for(int i=0;i<menuSlots(site->k);++i)if(planner.mix[i]){
            auto job=menuOrder(site->k,i,planner.cargo);
            if(job.loaded){
                bool valid=game.access(Tank,radius?game.nav.home(0):target,target,radius)!=Access::Blocked;
                for(auto k:job.cargo)count(k,valid?Access::Ferry:Access::Blocked,planner.mix[i]);
            }
            count(job.kind,game.access(job.kind,site->p,target,radius),planner.mix[i]);
        }
        return result;
    }
    for(auto* e:leaders())if(e->mobile()&&e->up()&&!e->reboot){
        if(e->boarding()&&chosen(e->orders.front().focus))continue;
        if(e->loading){
            V landing=target;
            bool valid=game.access(Tank,radius?game.nav.home(0):target,target,radius,&landing)!=Access::Blocked;
            for(auto& p:game.all)if(p.hp>0&&(p.carrier==e->id||
                (p.boarding()&&p.orders.front().focus==e->id))){
                auto route=valid?Access::Ferry:Access::Blocked;
                count(p.k,route);
                if(approaches)approaches->push_back({&p,route,e->p,landing,true});
            }
        }
        bool append=(queueMode||held(VK_SHIFT))&&!e->orders.empty()&&!e->boarding()&&!e->inbound();
        V goal=target,from=append?e->orders.back().p:e->p;
        auto route=game.access(e->k,from,target,radius,&goal);
        count(e->k,route);
        if(approaches)approaches->push_back({e,route,from,goal});
        if(auto* other=game.get(e->partner);other&&other->up()){
            // A paired escort follows its leader's approach rather than
            // independently finding a different bank of the same outpost.
            auto second=route==Access::Blocked?route:game.access(other->k,other->p,goal);
            count(other->k,second);
            if(approaches)approaches->push_back({other,second,other->p,goal});
        }
    }
    return result;
}
int App::hoverBeacon()const{
    if(build||aimingNuke()||aimingSatellite()||(planner.open()&&!planner.dispatch)||drag||help||menu||paused||game.winner>=0)return -1;
    for(auto& b:buttons)if(b.rect.has(mouse)){
        if(b.id>=Jump&&b.id<Jump+int(game.beacons.size()))return b.id-Jump;
        return -1;
    }
    bool panels=!clearField(),mini=panels&&v.mini().has(mouse);
    if(panels&&!mini&&(mouse.z<View::top||mouse.z>v.h-View::bottom))return -1;
    for(int i=0;i<int(game.beacons.size());++i){
        auto p=game.beacons[i].p;
        if(mini?dist(mouse,v.miniPoint(p))<=7:dist(mouse,v.beaconLabel(p))<=16)return i;
    }
    return -1;
}
vector<Entity*> App::producers(){
    auto* e=first();
    if(!e||!producer(e->k))return {};
    vector<Entity*> sites;
    for(int id:selected)if(auto* f=game.get(id)){
        if(!f->up()||f->k!=e->k||f->experimental!=e->experimental||f->side)return {};
        sites.push_back(f);
    }
    return sites;
}
Entity* App::pick(V m,bool own,int followSide){
    float best=1.03f;Entity* hit=nullptr;
    for(auto& e:game.all)if(e.active()){
        if(followSide>=0){
            if(e.side!=followSide||!e.mobile())continue;
        }else if(e.side&&(own||e.sight!=2))continue;
        float h=game.nav.height(e.p)+airY(e.k)+(e.k==HQ?2.24f:e.type().size*.53f);
        float radius=max(v.area.colossal&&v.scale()<4&&e.k!=HQ?5.f:10.f,(e.type().size+.31f)*v.scale());
        float d=dist(m,v.screen(e.p,h))/radius;
        if(d<best){best=d;hit=&e;}
    }
    return hit;
}
void App::reset(MatchMode mode,bool training,const MatchRules* fixedRules){
    sharing={};
    resetControls();
    directives={};diplomacy={};
    conditions=false;
    if(!menu)rememberOpening(true);
    int studioSlot=strategy.slot;
    strategy={};strategy.slot=studioSlot;r.observer=0;
    recent.clear();browsing=false;overwrite=-1;
    timeline={};reward={};report=editingSeed=crewPanel=false;checkpointId=0;careerNote.clear();
    logistics=false;
    showArmy=false;relocating=0;
    leaving=0;options=results=logged=false;celebration=intensity=0;
    maps={};
    profile={};
    r.terrainTime=-1;
    ruleEdit={};
    mode=game.mapMode(mode);
    auto oldCount=game.beacons.size();
    if(fixedRules)game.reset(mode,*fixedRules);
    else if(training)game.reset(mode);
    else game.reset(mode,game.nav.colossal?profiles.current().colossal:profiles.current().matches[int(mode)]);
    if(!training)game.botStyle=learnStyle(profiles.plan(game.mode),commander(),game.mode);
    game.space.drops.enabled=!training;
    game.combatRewards=!training;
    if(game.nav.id==v.area.id&&game.nav.colossal==v.area.colossal&&oldCount!=game.beacons.size())r.bakeScenery(game);
    v.area=game.nav;menu=true;v.intro=true;v.yaw=v.tilt=0;paused=help=build=false;
    v.targetSpan=edgeTime=0;v.savedSpan=48;v.savedCenter=game.nav.home(0);v.savedYaw=v.savedTilt=0;
    restCamera();
    selected.clear();for(auto& s:groups)s.clear();
    ghost=-1;hover=resuming=0;drag=None;notice=acc=pingTime=0;speed=1;batch=1;
    planner={};preview.clear();issue.clear();
    strikePick=StrikePick::Closed;placingPass=false;nextBlastSound=impactReplay=0;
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
    freshSelection();selected={e->id};build=false;ghost=-1;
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
void App::loadPassengers(Entity& ferry,const vector<int>& ids){
    int added=0,skipped=0;
    string error;
    for(int id:ids)if(auto* unit=game.get(id);unit&&unit!=&ferry){
        auto why=game.board(*unit,ferry);
        if(!why.empty()){error=why;++skipped;continue;}
        takeCommand(game,*unit);
        completed.erase(id);++added;
    }
    if(!added){notify(error.empty()?"No eligible idle land vehicles nearby":error);return;}
    takeCommand(game,ferry);
    completed.erase(ferry.id);
    selected={ferry.id};queueMode=false;idleOpen=false;
    message=std::to_string(game.cargoCount(ferry,true))+" / "+std::to_string(ferry.seats())+" seats taken. ";
    if(skipped)message+=std::to_string(skipped)+" left behind. ";
    message+=ferry.hasDrop?"Landing set.":"Right-click land or a base to unload.";
    notice=4;audio(1);
}
bool App::satellitePosition(V& point)const{
    if(v.mini().has(mouse)){point=v.miniWorld(mouse);return true;}
    return strikePosition(point);
}
void App::satelliteAction(int id){
    if(menu||paused||help||profile.open||game.winner>=0)return;
    if(id==CancelPass){placingPass=false;return;}
    if(id==FalloutWatch){
        if(!game.fallout.empty())v.focus(game.fallout.back().p);
        return;
    }
    Satellite kind=id==ReconPass?Satellite::Recon:Satellite::Repair;
    auto& pass=game.team[0].satellites[int(kind)];
    if(pass.until>game.ticks){v.focus(pass.p);return;}
    if(placingPass&&kind==satellitePick){placingPass=false;return;}
    if(auto why=game.satelliteBlock(0,kind);!why.empty()){notify(why);return;}
    if(planner.open()){notify("Close Templates before calling a satellite.");return;}
    strikePick=StrikePick::Closed;
    build=idleOpen=false;ghost=-1;drag=None;hover=0;
    satellitePick=kind;placingPass=true;
}
void App::placeSatellite(){
    V point;
    if(!satellitePosition(point))return;
    // The match continues during preview. Recheck the budget at the click.
    auto error=game.callSatellite(0,satellitePick,point);
    placingPass=false;
    if(!error.empty()){notify(error);return;}
    v.targetSpan=0;
    message=satellitePick==Satellite::Recon?"Recon active. Click Recon to return to the area.":
        "Repair active. Keep damaged units inside the green circle.";
    notice=3;audio(3);
}
bool App::aimingNuke()const{
    auto& n=game.team[0].nuke;
    return strikePick!=StrikePick::Closed&&n.stage==NukeStage::Ready&&selected.size()==1&&selected[0]==n.core;
}
bool App::strikePosition(V& point)const{
    if(mouse.z<View::top||mouse.z>=v.h-View::bottom||v.mini().has(mouse))return false;
    for(auto& b:buttons)if(b.rect.has(mouse))return false;
    point=v.world(mouse);
    return point.x>=0&&point.z>=0&&point.x<game.nav.W&&point.z<game.nav.H;
}
void App::nukeAction(int id){
    if(menu||paused||help||profile.open||game.winner>=0)return;
    auto& n=game.team[0].nuke;
    if(id==NukeBack){strikePick=StrikePick::Closed;return;}
    if(id==NukeWatch){
        for(int s=0;s<game.players;++s)if(game.team[s].nuke.stage==NukeStage::Incoming){
            v.focus(game.team[s].nuke.target);return;
        }
        return;
    }
    if(id==NukeFocus){
        if(n.stage==NukeStage::Incoming){v.focus(n.target);return;}
        Entity* core=game.get(n.core);
        if(!core)for(auto& e:game.all)if(!e.side&&e.k==Core&&e.up()&&(!core||e.tier>core->tier))core=&e;
        if(!core){notify("Build a Tech Core and upgrade it to tier 3.");return;}
        planner={};build=idleOpen=false;ghost=-1;drag=None;
        selected={core->id};v.focus(core->p);return;
    }
    auto* core=first();
    if(!core||core->side||core->k!=Core||selected.size()!=1||!core->up())return;
    string error;
    if(id==NukeBuild){
        error=game.buildNuke(*core);
        if(error.empty())message=n.stage==NukeStage::Pending?
            "Project queued. Construction starts automatically at "+std::to_string(nukeCost)+" metal.":
            "Tactical nuke started. Press N to find the Tech Core.";
    }else if(id==NukeCancel){
        bool pending=n.stage==NukeStage::Pending;
        error=game.cancelNuke(*core);
        if(error.empty())message=pending?"Pending project canceled. No metal spent.":"Project canceled. Unused metal returned.";
    }else if(id==NukeAim&&n.core==core->id&&n.stage==NukeStage::Ready){
        strikePick=StrikePick::Point;drag=None;return;
    }else if(id==NukeConfirm&&aimingNuke()&&strikePick==StrikePick::Confirm){
        error=game.launchNuke(*core,strikePoint);
        if(error.empty()){
            strikePick=StrikePick::Closed;
            audio(6);return;
        }
    }else return;
    if(!error.empty())notify(error);
    else{notice=3;audio(1);}
}
void App::tune(int id){
    auto& t=tuning;t.note.clear();
    if(id==EditControls){t.editing=!t.editing;t.source=-1;buttons.clear();return;}
    if(id==ExportReport){
        std::ostringstream out;
        out<<"Abner "<<ABNER_BUILD<<"\nWindows x64, Direct3D 11 "<<(r.software?"software":"hardware")
            <<"\nResolution "<<r.width<<" x "<<r.heightPx<<"\nQuality "<<t.levels[t.quality]
            <<"\nHigh contrast "<<t.contrast<<"\nReduced motion "<<r.reducedMotion
            <<"\nMap "<<game.nav.name()<<", seed "<<game.nav.seed<<", Colossal "<<game.nav.colossal
            <<"\nMode "<<int(game.mode)<<", lineup "<<game.lineup()<<", difficulty "<<int(game.difficulty)
            <<"\nTick "<<game.ticks<<", entities "<<game.all.size()<<"\nRecent game actions (tick, action code)\n";
        for(auto [tick,actionCode]:recent)out<<tick<<" "<<actionCode<<"\n";
        t.note=(!testing||isolatedSaves)&&t.write(L"diagnostics.txt",out.str())?"Saved to %LOCALAPPDATA%\\Abner\\diagnostics.txt":"Report was not written.";
        return;
    }
    if(id==QualitySetting)t.quality=(t.quality+1)%3;
    if(id==ContrastSetting)t.contrast=!t.contrast;
    if(id==DefaultControls){t.bindings=t.defaults;t.source=-1;}
    if(id>=BindKey&&id<BindKey+t.count)t.swapKey(id-BindKey);
    r.quality=t.quality;r.contrast=t.contrast;r.terrainTime=-1;
    if((!testing||isolatedSaves)&&!t.save())t.note="Could not save these options. Check local storage.";
}
void App::action(int id){
    if(id>=StrategyOpen&&id<7700){strategyAction(id);return;}
    if(id>=ChallengeOpen&&id<EndChallenge){challengeAction(*this,id);return;}
    if(sharing.open)return;
    if(id==Start&&sharing.active&&!menu&&game.winner>=0){
        deployChallenge(*this,Challenge::from(game));return;
    }
    if(options&&id>=QualitySetting&&id<BindKey+FieldSettings::count){tune(id);return;}
    if(!menu&&!paused&&!options&&!profile.open&&game.winner<0&&id>0&&id<10000){
        recent.emplace_back(game.ticks,id);if(recent.size()>16)recent.pop_front();
    }
    if(id>=OrdersOpen&&id<OrdersEnd){directiveAction(*this,id);return;}
    if(id>=DiplomacyOpen&&id<DiplomacyEnd){diplomacyAction(*this,id);return;}
    if(id>=BattalionOpen&&id<BattalionEnd){battalionAction(id);return;}
    if(id>=7200&&id<=7203){logisticsAction(id);return;}
    if(id==RequestLift){
        if(!menu&&!paused&&!help&&!build&&!planner.open()&&game.winner<0&&!passengers.open()){
            message=requestLift(game);notice=4;audio(1);
        }
        return;
    }
    if(browsing||id==BrowseSaves){saveAction(id);return;}
    if(id==ConvoyToggle){
        if(menu&&page==FrontPage::Skirmish&&game.nav.colossal)convoyNext=!convoyNext;
        return;
    }
    if(id==ConvoyFocus){
        if(!menu&&game.convoy.enabled){
            v.focus(game.convoy.position(game));restCamera();
        }
        return;
    }
    if(id==LaunchCarrier){
        if(menu||paused||help||build||planner.open()||passengers.open()||!game.convoy.enabled||game.winner>=0)return;
        auto* worker=selected.size()==1?first():nullptr;
        int idNew=0;
        auto error=coast::launch(game,worker,idNew);
        if(!error.empty()){notify(error);return;}
        takeCommand(game,*worker);
        freshSelection();selected={idNew};
        message="Carrier launched. Press U near idle vehicles, then right-click a beach.";
        notice=4;audio(1);
        return;
    }
    if(passengers.open()||id==CargoOpen){
        passengerAction(id);
        return;
    }
    if(id==AllyAssist&&game.teams&&!menu&&!paused&&!game.practice&&game.winner<0){
        // Only send the allied AI's reachable combat troops. A direct player
        // order clears wing, so calling for help cannot steal them back.
        V dest=game.nav.bounds(!clearField()&&v.mini().has(mouse)?v.miniWorld(mouse):v.world(mouse));
        if(int i=hoverBeacon();i>=0)dest=game.beacons[i].p;
        vector<Entity*> front;
        for(auto& u:game.all)if(!u.side&&u.wing&&u.up()&&trainedUnit(u.k)&&u.type().damage&&
            !transport(u.k)&&!u.wave&&!u.partner&&!u.fetch&&!u.boarding()&&!u.inbound()&&!u.returning&&
            u.disabledUntil<=game.ticks&&!game.directives.orders[u.wing].contains(u.id)){
            auto route=game.access(u.k,u.p,dest,3);
            if(route==Access::Direct||route==Access::Support)front.push_back(&u);
        }
        std::stable_sort(front.begin(),front.end(),[&](auto l,auto other){return sq(l->p-dest)<sq(other->p-dest);});
        int sent=0;
        for(auto* unit:front)if(game.command(*unit,dest)&&++sent==6)break;
        if(sent){ping=dest;pingTime=2;notify(std::to_string(sent)+" allied units responding");}
        else notify("No allied combat units can reach that point");
        return;
    }
    if((id==AllyFocus||id==AllyToggle)&&game.teams&&!menu&&!paused&&!game.practice){
        if(id==AllyToggle){
            game.allyAuto=!game.allyAuto;
            notify(game.allyAuto?"Ally issuing orders":"Ally paused. Current orders will finish.");
        }else{
            allyIndex=allyIndex%(game.teamSize()-1)+1;
            for(auto& h:game.all)if(!h.side&&h.wing==allyIndex&&h.k==HQ){
                freshSelection();selected={h.id};v.focus(h.p);build=idleOpen=false;ghost=-1;planner={};
                notify("Ally "+std::to_string(allyIndex)+"   /   Direct orders take control of allied units");break;
            }
        }
        restCamera();return;
    }
    if(id==GroupPanels){
        if(!drag&&canHidePanels()){
            bool expand=clearField();
            cleanView=!expand&&!mobileGroup()&&!(v.area.colossal&&v.span>=240);
            panelsExpanded=expand;
            idleOpen=false;buttons.clear();restCamera();audio(0);
        }
        return;
    }
    quickTrain=0;objectiveKey=false;
    if(id>=TypeBack&&id<TypeEnd){typeAction(id);return;}
    if(id==Conditions){
        if(menu&&!commitRule())return;
        conditions=!conditions;drag=None;buttons.clear();restCamera();return;
    }
    if(conditions){
        if(menu&&id>=PickLight&&id<=PickLight+cycling)daylight=id-PickLight;
        if(menu&&id>=PickSky&&id<=PickSky+cycling)skies=id-PickSky;
        return;
    }
    if(id>=AcademyOpen&&id<AcademyEnd){schoolAction(id);return;}
    if(school.active()&&(id==Start||id==Reset)){schoolAction(AcademyList);return;}
    if(id>=SetupDeploy&&id<StepEnd){setupAction(id);return;}
    if(id==ArmyPanel)combined=false;
    if(id<0){groupAction(id);return;}
    if(spaceAction(*this,id))return;
    planner.typing=false;
    if(relocating&&id&&id!=Relocate)relocating=0;
    if(id>=Relocate&&id<=OrbitCargo){
        if(paused||menu||help||game.winner>=0||crewPanel)return;
        if(id==Relocate){
            if(relocating){relocating=0;return;}
            auto* e=first();
            if(!e||e->side||selected.size()!=1||e->k==HQ||!e->up()){
                notify("Choose one completed unit or building. HQ stays in place.");return;
            }
            strikePick=StrikePick::Closed;placingPass=false;planner={};ghost=-1;
            build=idleOpen=false;notice=0;relocating=e->id;return;
        }
        if(id==TidalSurge){
            int used=0;
            for(int n:selected)if(auto* sub=game.get(n);sub&&!sub->side&&game.surge(*sub))++used;
            notify(used?"Tidal surge    /    Nearby ships gain speed and repairs for 8 seconds.":"Select a submarine with a charged surge.");
            return;
        }
        int site=game.orbit.site(game);
        if(site<0)return;
        if(id==OrbitFocus){v.focus(game.beacons[site].p);return;}
        game.orbit.science=!game.orbit.science;
        notify(game.orbit.science?"Next delivery    /    4 crystals and 4 biomass":"Next delivery    /    180 metal");
        return;
    }
    audio(0);
    if(id>=TitleScreen&&id<EndFrontPage){
        if(!menu||commitRule())frontAction(id);
        return;
    }
    if(game.career.enabled&&(id==Start||id==Reset)){
        bool again=id==Start&&game.career.province<0;
        leaveCareer();if(again)deployCareer(false);return;
    }
    if(game.voyage.active()&&(id==Start||id==Reset)){
        buttons.clear();
        if(id==Start)campaignStart();else leaveMission();
        return;
    }
    auto* e=first();
    notice=0;
    if(id>=RareResearch&&id<RareResearch+int(rareSpecs.size())){
        if(menu||paused||help||game.winner>=0||!game.rareEnabled()||aimingNuke()||aimingSatellite()||
           !e||e->side||e->k!=Core||!e->up()||selected.size()!=1)return;
        int i=id-RareResearch;
        auto error=game.researchRare(0,i,true);
        if(error.empty()){
            notify(string(rareSpecs[i].name)+" online    /    "+rareSpecs[i].effect+" for your team");
            audio(1);
        }else notify(error);
        buttons.clear();return;
    }
    if(id==ConvertFactory){
        if(!menu&&!paused&&game.winner<0&&e&&!e->side&&selected.size()==1){
            auto error=game.convertFactory(*e,true);
            notify(error.empty()?"Experimental factory online. Select Skyfall or Bastion.":error);
            buttons.clear();
        }
        return;
    }
    if(id>=ReconPass&&id<=FalloutWatch){satelliteAction(id);return;}
    if(id>=NukeBuild&&id<=NukeWatch){placingPass=false;nukeAction(id);return;}
    if(id!=MapView&&id!=EdgePan&&id!=Speed&&id!=Sound&&id!=Help&&id!=Pause&&
       (id<ManualControls||id>ManualCommand)&&id!=SpecialistGuide&&
       (id<Jump||id>=Jump+int(game.beacons.size()))){
        strikePick=StrikePick::Closed;placingPass=false;
    }
    if(menu){
        if(id>=RulesDefault&&id<EndRules){ruleAction(id);return;}
        if(!commitRule())return;
        ruleEdit={};
        if(id==BrowseMaps){
            maps={game.nav.id,mouse};buttons.clear();return;
        }
        if(id==ColossalMap){
            bool giant=!game.nav.colossal;
            MapId map=game.nav.frontier()?game.nav.id:MapId::Delta;
            game.nav.load(map,0,giant);
            reset(game.mode);buttons.clear();
            r.bake(game);r.bakeMap(page==FrontPage::Career?Landscape(map,seed,giant):v.area);
            advance(0);return;
        }
        if(id==CloseMaps||(id>=MapChoice&&id<MapChoice+mapCount)){
            maps={};buttons.clear();
            if(id==CloseMaps)return;
            auto map=MapId(id-MapChoice);
            if(game.nav.id!=map){
                game.nav.load(map,0,game.nav.colossal);reset(game.mode);
                r.bake(game);r.bakeMap(page==FrontPage::Career?Landscape(map,seed,game.nav.colossal):v.area);advance(0);
            }
            return;
        }
    }
    if(id>=ProfilePanel&&id<EndProfile){profileAction(id);return;}
    if(id>=OpenTemplates&&id<EndTemplates){templateAction(id);return;}
    if(id==LaunchAll||(id>=LaunchType&&id<LaunchType+6)){
        if(!e||e->k!=Leviathan||!e->up()||e->side)return;
        auto wing=game.launch(*e,id==LaunchAll?MeshCount:deckTypes[id-LaunchType]);
        if(wing.empty()){notify("No aircraft aboard to launch");return;}
        for(auto unitId:wing)if(auto* plane=game.get(unitId))takeCommand(game,*plane);
        freshSelection();selected=std::move(wing);planner={};idleOpen=build=false;ghost=-1;
        message="Launched "+std::to_string(selected.size())+". Right-click to send the selected aircraft.";
        notice=3;audio(1);return;
    }
    if(id==Build||id==Back||id==All||id==Worker||id==Center||id==Finished||id==LessonFocus||
        id==LessonNext||id==LessonBack||id>=IdleUnit||(id>=Scout+40&&id<Scout+43))planner={};
    switch(id){
    case Upgrade:case UpgradeAll:case CancelUpgrade:case CancelUpgrades:
        if(selected.size()>1&&(id==ConvertFactory||id==Upgrade||id==UpgradeAll)){
            if(!e||!trainedUnit(e->k)||!std::all_of(selected.begin(),selected.end(),[&](int n){
                auto* u=game.get(n);return u&&u->k==e->k&&!u->side;
            })){notify("Choose a single unit type or building first.");break;}
            if(id==Upgrade){typeAction(UpgradeSelected);break;}
        }
        if(e&&!e->side&&(selected.size()==1||id==UpgradeAll)&&!planner.open()&&!build){
            if(id==CancelUpgrade){
                if(!e->upgradePending)break;
                e->upgradePending=false;
                message="Pending upgrade canceled. No metal spent.";
            }else if(id==CancelUpgrades){
                int canceled=game.cancelUpgrades(*e);
                if(!canceled)break;
                message="Canceled "+std::to_string(canceled)+" pending. Completed upgrades kept.";
            }else if(id==UpgradeAll){
                int before=game.team[0].completedUpgrades;
                auto group=game.upgradeGroup(*e,true);
                if(!group.count)break;
                int applied=game.team[0].completedUpgrades-before;
                if(!applied)message=std::to_string(group.pending)+(game.career.enabled?" upgrades waiting for resources":" upgrades waiting for metal");
                else{
                    message=std::to_string(applied)+" upgraded to full HP";
                    if(group.pending)message+="    /    "+std::to_string(group.pending)+" pending";
                }
            }else{
                if(e->upgradePending)break;
                auto error=game.upgrade(*e);
                if(!error.empty()){notify(error);break;}
                message=string(e->title())+(e->upgradePending?(game.career.enabled?" queued. Waiting for metal or crystals.":" upgrade queued. Waiting for metal."):
                    " upgraded to tier "+std::to_string(e->tier)+"    /    Full HP");
            }
            notice=3;audio(1);
        }
        break;
    case LoadNearby:{
        if(!e||!transport(e->k)||!e->up()||e->partner||build||planner.open())break;
        vector<int> nearby;
        for(auto& unit:game.all)if(!unit.side&&unit.type().domain==Land&&unit.k!=Behemoth&&!unit.partner&&
                game.idle(unit)&&dist(unit.p,e->p)<=30)nearby.push_back(unit.id);
        std::stable_sort(nearby.begin(),nearby.end(),[&](int a,int b){
            return sq(game.get(a)->p-e->p)<sq(game.get(b)->p-e->p);
        });
        if(nearby.empty()){notify("No idle ground units nearby. Right-click a land vehicle to collect it.");break;}
        int freeSeats=e->seats()-game.cargoCount(*e,true);
        if(freeSeats<=0){notify("Transport full. Right-click land to unload.");break;}
        if(int(nearby.size())>freeSeats)nearby.resize(freeSeats);
        loadPassengers(*e,nearby);
        break;}
    case LessonFocus:if(game.practice)focusLesson();break;
    case LessonNext:case LessonBack:
        if(game.practice){
            lesson=clamp(lesson+(id==LessonNext?1:-1),int(Orientation),int(Ready));
            focusLesson();
        }
        break;
    case Practice:case Start:{
        fromTitle=menu&&page==FrontPage::Title&&id==Practice;
        page=FrontPage::Skirmish;buttons.clear();audio(Soundtrack::Deploy);
        reset(game.mode,id==Practice);menu=false;v.intro=false;v.center=game.nav.home(0)+V{1,-2};v.span=48;v.adjust();
        selected={game.find(0,HQ)->id};
        if(id==Practice){game.practice=true;break;}
        if(game.nav.colossal&&convoyNext)game.convoy.start();
        game.career.setClimate(skies,daylight);
        timeline.sample(game);
        if(openingSettings().autoStart){startProfile();break;}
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
    case Help:drag=None;help=!help;manual=ManualControls;break;
    case ManualCommand:case ManualControls:case ManualRoles:case ManualField:case ManualModes:case ManualOrders:case ManualKeys:case SpecialistGuide:manual=id;break;
    case Pause:drag=None;crewPanel=false;careerNote.clear();paused=!paused;break;
    case MapView:drag=None;v.toggleMap();restCamera();break;
    case EdgePan:prefs.edge=edgePan=!edgePan;restCamera();storePrefs();break;
    case Sound:sound=!sound;prefs.muted=!sound;storePrefs();break;
    case Reset:page=fromTitle?FrontPage::Title:FrontPage::Skirmish;reset(game.mode);buttons.clear();break;
    case Center:select(HQ);break;
    case Worker:select(Engineer);break;
    case All:
        freshSelection();idleOpen=build=false;ghost=-1;selected.clear();
        for(auto& b:game.all)if(!b.side&&b.up()&&trainedUnit(b.k)&&b.k!=Ferry&&b.k!=Engineer)selected.push_back(b.id);
        break;
    case BatchOne:batch=1;break;
    case BatchFive:batch=5;break;
    case BatchTen:batch=10;break;
    case AllSites:
        if(e&&producer(e->k)){
            selected.clear();
            for(auto& site:game.all)if(!site.side&&site.k==e->k&&site.experimental==e->experimental&&site.up())selected.push_back(site.id);
        }
        break;
    case Repeat:{
        auto sites=producers();
        bool on=std::any_of(sites.begin(),sites.end(),[](auto f){return !f->repeat;});
        for(auto f:sites)if(!f->experimental)f->repeat=on;
        break;}
    case ShareQueue:{
        auto sites=producers();
        if(sites.empty()||!sites.front()->canShare())break;
        bool on=std::any_of(sites.begin(),sites.end(),[](auto f){return !f->share;});
        for(auto* f:sites)f->share=on;
        break;}
    case Cancel:{
        Entity* longest=nullptr;
        for(auto f:producers())if(!longest||f->queue.size()>=longest->queue.size())longest=f;
        if(longest){
            if(!longest->queue.empty()&&longest->queue.back().replacement){
                message="Relief canceled. Automatic retries stopped.";notice=3;
            }
            game.cancel(*longest);
        }
        break;}
    case RepairSite:
        if(e&&!e->side&&!e->mobile()&&e->up()&&e->hp<e->type().hp){
            auto* worker=game.idleEngineer(*e);
            if(!worker||!game.command(*worker,e->p,false,e->id)){notify("No idle engineer available.");break;}
            takeCommand(game,*worker);
            completed.erase(worker->id);
            message=string("Engineer sent to repair ")+e->title()+". No metal needed.";notice=3;audio(1);
        }
        break;
    case ResumeSite:
        if(e&&!e->side&&!e->mobile()&&e->progress<1){
            if(auto* worker=game.resumeSite(*e)){
                takeCommand(game,*worker);
                completed.erase(worker->id);
                message=string("Engineer sent to finish ")+e->title()+". Already paid.";
                notice=3;ping=e->p;pingTime=1;audio(1);
            }else if(game.siteBuilder(*e))notify("Builder already assigned");
            else notify("No free engineer. Select a builder and right-click this site.");
        }
        break;
    case CancelRelief:
        if(e&&!e->side&&e->k==HQ&&!game.buildReserve.empty()){
            game.stopBuildRecovery();
            message="Retries stopped. Unpaid sites released. Foundations can still be resumed.";notice=4;
        }
        break;
    case CancelSite:
        if(e&&!e->mobile()&&e->progress<1){
            game.cancelSite(*e);selected.clear();audio(1);
        }
        break;
    case CancelReactor:
        if(e&&!e->side&&e->fixed&&e->pendingSite()){
            e->orders.pop_front();build=false;ghost=-1;
            message="Pending reactor canceled. No metal spent.";notice=3;
        }
        break;
    case LocalPower:
        if(e&&e->fixed){build=true;ghost=Power;}
        break;
    case Pair:{
        if(!e||planner.open()||build)break;
        if(e->partner&&(selected.size()==1||(selected.size()==2&&chosen(e->partner)))){
            game.unpair(*e);message="Pair released";notice=2;break;
        }
        auto* other=selected.size()==2?game.get(selected[1]):nullptr;
        if(!other){notify("Select two mobile allies. Shift-click to add the second.");break;}
        if(auto why=game.pairUnits(*e,*other);!why.empty()){notify(why);break;}
        takeCommand(game,*e);
        if(e->escort)std::swap(e,other);
        selected={e->id,other->id};
        completed.erase(other->id);
        message=string(other->title())+" escorting "+e->title()+". Order either unit to move both.";
        notice=4;break;}
    case Stop:
        queueMode=false;
        for(auto* b:leaders()){
            takeCommand(game,*b);
            if(b->k==Engineer&&!b->orders.empty()&&b->orders.front().construction){
                b->assist=false;
                message="Construction stopped. This engineer is now Solo.";notice=3;
            }
            if(transport(b->k)&&b->loading)game.cancelLift(*b);
            if(b->boarding()){
                auto* f=game.get(b->orders.front().focus);
                if(f&&game.cargoCount(*f,true)==1)game.cancelLift(*f);
            }
            b->wave=0;
            b->orders.clear();b->rally.clear();b->finishedTick=-1;completed.erase(b->id);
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
            freshSelection();selected=ready;v.focus(first()->p);build=idleOpen=false;ghost=-1;
        }
        completed.clear();
        break;}
    case BalancedMode:case DefenseMode:case AttackMode:{
        Stance mode=id==AttackMode?Stance::Attack:id==DefenseMode?Stance::Defense:Stance::Balanced;
        int skipped=0;
        for(int i:selected)if(auto* b=game.get(i);b&&!b->side&&b->mobile()){
            if(!b->setStance(mode)){++skipped;continue;}
            takeCommand(game,*b);
            if(game.practice&&mode!=Stance::Balanced)practicedStance=true;
            else if(game.teaching()&&trainedUnit(b->k)&&b->type().damage)game.lesson.stance=int(mode);
        }
        if(skipped){message="Support units keep their current stance";notice=2;}
        break;}
    case AssistBuild:
        if(e&&e->k==Engineer){
            bool on=!e->assist;
            for(int i:selected)if(auto* worker=game.get(i);worker&&!worker->side&&worker->k==Engineer)worker->assist=on;
            message=on?"Auto crew on. Builders share sites and replace losses through HQ.":
                "Solo builder. New placements stay with this engineer. No automatic replacements.";
            notice=3;
        }
        break;
    case AutoBuild:
        if(!e||!e->up()||e->side||e->k!=Engineer)break;
        if(e->partner){notify("Press L to unpair this engineer before Auto build");break;}
        planner={};planner.owner=e->id;planner.page=Page::Auto;planner.crew=true;
        planner.brush=ghost>=Mine&&ghost<=ShieldHub?Kind(ghost):Power;
        build=idleOpen=false;ghost=-1;drag=None;selected={e->id};
        break;
    case PlacePulse:
        pulseBatch=1;stasis=false;
        if(placingPulse()){action(Back);break;}
        if(!e||e->side||!e->up()||e->k!=Engineer){notify("Select a hover engineer for mines");break;}
        if(e->escort){notify("Press L to release the escort first");break;}
        planner={};selected={e->id};idleOpen=false;drag=None;
        build=true;ghost=MeshCount;
        break;
    case Build:
        if(!e||!e->builds()||e->escort){
            if(auto* worker=templateBuilder()){
                e=worker; // Keep the intended construction site under the cursor.
            }else if(e&&e->escort){notify("Unpair this builder with L before construction");break;}
            else if(!e||!e->fixed){select(HQ);e=first();}
        }
        if(e&&(e->builds()||e->fixed)){
            selected={e->id};build=true;ghost=-1;
        }
        break;
    case Back:build=false;ghost=-1;drag=None;break;
    case Speed:speed=speed==1?2.f:speed==2?4.f:1.f;break;
    case Exit:PostMessageW(window,WM_CLOSE,0,0);break;
    default:
        if(id>=IdleUnit){
            if(auto* b=game.get(id-IdleUnit);b&&!b->side&&availableForOrders(game,*b)){
                freshSelection();selected={b->id};v.focus(b->p);build=idleOpen=false;ghost=-1;
            }
        }else if(id>=PlayerCount&&id<PlayerCount+(game.nav.colossal?7:4)&&menu&&game.nav.frontier()){
            game.lineup(id-PlayerCount);reset(game.mode);r.bakeScenery(game);advance(0);
        }else if(id>=Level&&id<Level+3&&menu)game.difficulty=Difficulty(id-Level);
        else if(id>=Jump&&id<Jump+int(game.beacons.size()))v.focus(game.beacons[id-Jump].p);
        else if(id>=Suggest&&id<=Suggest+ShieldHub){
            action(Build);
            if(first()&&first()->builds())ghost=id-Suggest;
        }
        else if(id>=Construct&&id<Jump)ghost=id-Construct;
        else if(id>=Buy&&id<Construct&&!producers().empty()){
            bool loaded=id==BuyLoaded;
            if((loaded||id==BuyEmpty)&&e->k!=Field&&e->k!=Yard)return;
            auto k=loaded||id==BuyEmpty?(e->k==Yard?LandingShip:Ferry):Kind(id-Buy);
            if(id==Buy+k&&transport(k)&&(e->k==Field||e->k==Yard)){
                passengerAction(CargoOpen);
                return;
            }
            int count=flagship(k)||e->experimental?1:held(VK_SHIFT)?5:batch;
            auto result=loaded?game.enqueueBatch(selected,k,count,true,library.loadouts[recipeIndex(e->k)]):
                               game.enqueueBatch(selected,k,count);
            if(result.added&&build&&k==Engineer){build=false;ghost=-1;}
            if(!result.error.empty())
                notify((result.added?std::to_string(result.added)+" queued. ":"")+result.error);
            else if(loaded){
                message=string(k==LandingShip?"Loaded carrier":"Loaded dropship")+" queued. Set a dry rally point to unload on arrival.";
                notice=5;
            }
        }else if(id>=Scout+40&&id<Scout+43)select(Kind(Factory+(id-Scout-40)));
    }
}
Entity* App::hoverTarget(){
    if(menu||help||paused||build||aimingNuke()||aimingSatellite()||planner.open()||drag||game.winner>=0||
        (!clearField()&&(mouse.z<View::top||mouse.z>v.h-View::bottom||v.mini().has(mouse))))return nullptr;
    for(auto& b:buttons)if(b.rect.has(mouse))return nullptr;
    for(auto& b:game.beacons)if(dist(v.beaconLabel(b.p),mouse)<=16)return nullptr;
    if(game.mode==MatchMode::Flags&&!game.practice)for(auto& flag:game.flags)
        if(dist(v.flagLabel(flag.p),mouse)<=18)return nullptr;
    return pick(mouse,false);
}
Entity* App::previewTarget(){
    auto* e=selected.empty()?nullptr:hoverTarget();
    return e&&e->side&&e->sight==2?e:nullptr;
}
void MapPicker::step(int key){
    // The two columns preserve roster order, including the original five IDs.
    int column=int(battlefields[int(focus)].frontier),row=0;
    int count[2]{};
    MapId table[2][mapCount]{};
    for(int i=0;i<mapCount;++i){
        int c=int(battlefields[i].frontier);
        if(MapId(i)==focus)row=count[c];
        table[c][count[c]++]=MapId(i);
    }
    if(key==VK_LEFT)column=0;
    if(key==VK_RIGHT)column=1;
    if(key==VK_UP)row=(row+count[column]-1)%count[column];
    if(key==VK_DOWN)row=(row+1)%count[column];
    focus=table[column][min(row,count[column]-1)];
}
void App::key(int code){
    strategy.film.dirty=true;
    if(studioKey(code))return;
    restCamera();
    if(keyboardFocus(code))return;
    if(sharing.open){challengeKey(*this,code);return;}
    if(directives.open){directiveKey(*this,code);return;}
    if(diplomacy.open){diplomacyKey(*this,code);return;}
    if(browsing){
        if(code==VK_ESCAPE)action(CloseSaves);
        else if(code>='1'&&code<='6')action(ChooseSave+code-'1');
        return;
    }
    if((paused||(menu&&page==FrontPage::Title))&&!school.active()&&!options&&!help&&!profile.open&&!combined&&code==VK_F9){action(BrowseSaves);return;}
    if(passengers.open()){passengerKey(code);return;}
    if(conditions){
        if(code==VK_ESCAPE||code==VK_RETURN||code=='W')action(Conditions);
        else if(code>='1'&&code<='5')action(PickLight+code-'1');
        else if(code>='6'&&code<='9')action(PickSky+code-'6');
        else if(code=='0')action(PickSky+cycling);
        return;
    }
    if(schoolKey(code))return;
    if(combined){if(code==VK_ESCAPE||code=='U'||code==VK_RETURN)action(CombinedUse);return;}
    if(link.open){link.key(code);buttons.clear();return;}
    if(regiments||objectiveKey||worksOpen){commandKey(code,held(VK_CONTROL),held(VK_SHIFT));return;}
    if(spacePanel.open){spaceInput(*this,code,held(VK_CONTROL));return;}
    if(showArmy){
        if(code=='U'){action(CombinedUse);return;}
        if(code==VK_ESCAPE||code=='A'||code==VK_RETURN)action(ArmyPanel);
        if(code==VK_TAB)action(ArmyTrends);
        if(code=='E')action(ArmyMetric+4);
        if(code>='1'&&code<='4')action(ArmyMetric+code-'1');
        if(code==VK_LEFT||code==VK_RIGHT){
            int n=commander().history[recordIndex].players;
            action(ArmySide+(armySide+(code==VK_LEFT?n-1:1))%n);
        }
        return;
    }
    if(relocating&&(code==VK_ESCAPE||code=='Y')){relocating=0;return;}
    if(leaving){if(code==VK_ESCAPE)action(Stay);return;}
    if(code==VK_F11){action(FullScreen);return;}
    if(options){
        if(tuning.editing){
            if(code==VK_ESCAPE||code==VK_F10)action(EditControls);
            else if(code>='A'&&code<='Z'){
                auto k=tuning.bindings.find(char(code));
                if(k!=string::npos)action(BindKey+int(k));
            }
        }else if(code==VK_ESCAPE||code==VK_F10)action(OptionsBack);
        return;
    }
    if(menu&&ruleEdit.field>=0){ruleKey(code);return;}
    if(maps.open()){
        if(code==VK_ESCAPE||code=='M')action(CloseMaps);
        else if(code==VK_RETURN||code==VK_SPACE)action(MapChoice+int(maps.focus));
        else{maps.pointer=mouse;maps.step(code);}
        return;
    }
    if(profile.open){
        if(profile.editing){
            if(code==VK_ESCAPE)action(StepCancel);
            else if(code==VK_RETURN)action(StepSave);
            else if(code==VK_BACK)action(StepUndo);
            return;
        }
        if(code==VK_ESCAPE)action(ProfileClose);
        else if(profile.renaming){
            if(code==VK_RETURN)action(ProfileName);
            else if(code==VK_BACK&&!profile.draft.empty())profile.draft.pop_back();
        }else if(code=='O')action(ProfileClose);
        return;
    }
    if(crewPanel){
        if(code==VK_ESCAPE||code=='J')action(CrewClose);
        else if(code>='1'&&code<='9'){crewSize=code-'0';nearestPosts=min(int(game.beacons.size()),crewSize);}
        else if(code=='N')action(NearestSend);
        else if(code=='A')action(CrewCapture);
        else if(code=='E')action(held(VK_CONTROL)?CrewExtractAll:CrewExtract);
        else if(code=='P')action(CrewPower);
        else if(code=='Q')action(CrewAppend);
        return;
    }
    if(report){if(code==VK_ESCAPE||code==VK_RETURN)action(CareerReport);return;}
    if(confirm){if(code==VK_ESCAPE)confirm=0;return;}
    if(code==VK_F1){action(Help);return;}
    if(code==VK_F10&&!help&&game.winner<0){action(Options);return;}
    if(help){
        if(code==VK_ESCAPE||code==VK_SPACE)help=false;
        else if(code==VK_TAB||code==VK_RIGHT)manual=manual==ManualRoles?SpecialistGuide:manual==SpecialistGuide?ManualField:manual==ManualCommand?ManualControls:manual+1;
        else if(code==VK_LEFT)manual=manual==ManualField?SpecialistGuide:manual==SpecialistGuide?ManualRoles:manual==ManualControls?ManualCommand:manual-1;
        return;
    }
    if(!menu&&!paused&&game.winner<0&&spaceInput(*this,code,held(VK_CONTROL)))return;
    if(menu&&page!=FrontPage::Title&&code=='W'&&!editingSeed&&!confirm&&
       (page!=FrontPage::Career||!careerTab)){action(Conditions);return;}
    if(code=='O'&&!paused&&game.winner<0&&(menu||!game.practice)){action(ProfilePanel);return;}
    if(code=='A'&&((menu&&page==FrontPage::Career&&careerTab==4)||
        (!menu&&game.winner>=0&&reward.total()&&impactReplay<=0))){action(ArmyPanel);return;}
    if(menu&&(page==FrontPage::Career||page==FrontPage::Conquest)){careerKey(code);return;}
    if(menu&&page==FrontPage::Title){
        if(code=='A'){action(AcademyOpen);return;}
        if(code==VK_RETURN||code==VK_SPACE||code=='C')action(CampaignScreen);
        else if(code=='S')action(SkirmishScreen);
        else if(code=='R')action(CareerScreen);
        else if(code=='P')action(Practice);
        else if(code=='M')action(Multiplayer);
        else if(code=='U')action(CombinedUse);
        return;
    }
    if(menu&&page==FrontPage::Campaign){
        if(code==VK_ESCAPE)action(TitleScreen);
        else if(code==VK_UP||code==VK_DOWN)mission=clamp(mission+(code==VK_UP?-1:1),0,int(operations.size())-1);
        else if(!eliteNext&&(code==VK_LEFT||code==VK_RIGHT))challenge=Difficulty(clamp(int(challenge)+(code==VK_LEFT?-1:1),0,2));
        else if(code==VK_RETURN||code==VK_SPACE)action(CampaignStart);
        return;
    }
    if(menu&&code==VK_ESCAPE){action(TitleScreen);return;}
    if(menu&&code=='R'){action(CareerScreen);return;}
    if(menu&&code=='M'){action(BrowseMaps);return;}
    if(menu&&page==FrontPage::Skirmish&&code=='X'){action(ColossalMap);return;}
    if(menu&&page==FrontPage::Skirmish&&game.nav.colossal&&code=='V'){action(ConvoyToggle);return;}
    if(!menu&&!paused&&game.winner<0){
        if(code==VK_INSERT&&game.convoy.enabled){action(ConvoyFocus);return;}
        if(code=='Y'&&held(VK_CONTROL)&&game.convoy.enabled){action(LaunchCarrier);return;}
        if(code==VK_DELETE&&game.relay>=0&&game.teams){action(CacheFocus);return;}
    }
    if(code==VK_RETURN&&held(VK_CONTROL)&&!paused&&!school.active()){
        action(menu?SetupDeploy:SetupLive);return;
    }
    if(game.voyage.active()&&game.winner>=0){
        if(code==VK_RETURN||code==VK_SPACE)action(game.winner==0?NextMission:Start);
        if(code==VK_ESCAPE)action(results?RecordDetail:Reset);
        return;
    }
    if(!menu&&!paused&&game.winner<0&&!held(VK_CONTROL)&&!planner.open()&&!worksOpen&&!regiments&&!objectiveKey&&!crewPanel&&!school.active())
        code=tuning.mapKey(code);
    if(!paused&&code=='J'&&held(VK_CONTROL)&&!menu&&game.winner<0&&!planner.counting()){action(7200);return;}
    if(logisticsVisible()&&!held(VK_CONTROL)){
        if(code==VK_ESCAPE){action(7200);return;}
        if(code>='1'&&code<='3'){action(7200+code-'0');return;}
    }
    if(!paused&&code=='J'&&!menu&&game.winner<0&&!planner.counting()){
        for(int n:selected)if(auto* e=game.get(n);e&&e->k==Engineer&&e->up()){action(CrewMenu);return;}
    }
    if(!paused&&code=='F'&&held(VK_CONTROL)&&game.teams&&!game.practice){action(OrdersOpen);return;}
    if(!menu&&!paused&&code=='D'&&held(VK_CONTROL)){action(DiplomacyOpen);return;}
    if(!paused&&code==VK_F8&&game.teams&&!game.practice){action(held(VK_CONTROL)?AllyAssist:held(VK_SHIFT)?AllyToggle:AllyFocus);return;}
    if(!paused&&code==VK_F8&&game.relay>=0){action(CacheFocus);return;}
    if(menu||game.winner>=0){if(code==VK_SPACE||code==VK_RETURN)action(Start);return;}
    if(code==VK_ESCAPE&&quickTrain){quickTrain=0;notice=0;return;}
    if(code==VK_ESCAPE){
        if(paused)action(Pause);
        else if(aimingSatellite())action(CancelPass);
        else if(aimingNuke())action(NukeBack);
        else if(ghost>=0||build||planner.open())action(Back);
        else if(idleOpen)action(IdlePanel);
        else if(queueMode)action(QueueMode);
        else action(Pause);
        return;
    }
    if(code==VK_SPACE){action(Pause);return;}
    if(paused)return;
    if(code==VK_RETURN&&((planner.automatic()&&planner.brush==Mine)||(build&&ghost==Mine&&held(VK_SHIFT)))){
        action(BuildAllOre);return;
    }
    if(planner.counting()&&!held(VK_CONTROL)){
        int digit=code>=VK_NUMPAD0&&code<=VK_NUMPAD9?code-VK_NUMPAD0:code-'0';
        if(digit>=0&&digit<=9){
            int value=(planner.typing?planner.quantity*10:0)+digit;
            if(value>0){planner.quantity=min(maxLayout,value);planner.typing=value<maxLayout;}
            return;
        }
        if(code==VK_BACK){planner.typing=planner.quantity>=10;planner.quantity=max(1,planner.quantity/10);return;}
    }
    if(code>=VK_F3&&code<=VK_F5&&game.rareEnabled()&&!relocating&&!aimingNuke()&&!aimingSatellite()&&
       !planner.open()&&!build&&selected.size()==1){
        auto* core=first();
        if(core&&!core->side&&core->k==Core&&core->up()){action(RareResearch+code-VK_F3);return;}
    }
    if(commandKey(code,held(VK_CONTROL),held(VK_SHIFT)))return;
    switch(code){
    case VK_END:action(GroupPanels);break;
    case VK_TAB:action(All);break;
    case 'E':action(Worker);break;
    case 'H':action(Center);break;
    case 'B':action(Build);break;
    case 'K':action(PlacePulse);break;
    case 'Y':action(Relocate);break;
    case VK_F9:action(TidalSurge);break;
    case 'T':action(OpenTemplates);break;
    case 'L':action(held(VK_CONTROL)?RequestLift:Pair);break;
    case 'J':action(LaunchAll);break;
    case 'U':action(first()&&(first()->k==Field||first()->k==Yard)&&!build?CargoOpen:LoadNearby);break;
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
    case VK_F6:action(ReconPass);break;
    case VK_F7:action(RepairPass);break;
    case 'R':action(Repeat);break;
    case VK_F2:action(EdgePan);break;
    case VK_ADD:case VK_OEM_PLUS:case VK_PRIOR:zoom(.84f);break;
    case VK_SUBTRACT:case VK_OEM_MINUS:case VK_NEXT:zoom(1/.84f);break;
    case VK_HOME:v.yaw=v.tilt=0;v.adjust();break;
    case 'M':action(MapView);break;
    case 'N':action(NukeFocus);break;
    }
}
bool App::dispatchClick(int button){
    if(!planner.dispatch)return false;
    int i=hoverBeacon();
    if(i>=0){dispatchBatch(i);return true;}
    if(v.mini().has(mouse)){dispatchBatch(-1);return true;}
    if(mouse.z<View::top||mouse.z>=v.h-View::bottom)return false;
    for(auto& b:buttons)if(b.rect.has(mouse)){if(button==1)action(b.id);return true;}
    dispatchBatch(-1);return true;
}
void App::mouseDown(int button,bool dbl,bool ctrl,bool patrol){
    strategy.film.dirty=true;
    if(studioMouse(button,false))return;
    restCamera();
    int previousPick=lastGroupPick;lastGroupPick=0;
    if(button==1&&logisticsVisible())for(auto b:buttons)
        if(b.id>=7200&&b.id<=7203&&b.rect.has(mouse)){if(!dbl)action(b.id);return;}
    keysOn=objectiveKey=false;quickTrain=0;
    if(directives.open){directiveClick(*this,button,dbl);return;}
    if(diplomacy.open){
        if(button==2)action(DiplomacyClose);
        if(button==1&&!dbl)for(auto b:buttons)if(b.rect.has(mouse)&&b.id>=DiplomacyOpen&&b.id<DiplomacyEnd){action(b.id);break;}
        return;
    }
    if(passengers.open()){
        if(button==2)action(CargoCancel);
        else if(button==1)for(auto b:buttons)if(b.rect.has(mouse)){
            if(!dbl||b.id>=CargoAdd)action(b.id);
            break;
        }
        return;
    }
    if(school.modal()||conditions||browsing||sharing.open){
        if(button==1&&!dbl)for(auto b:buttons)if(b.rect.has(mouse)){action(b.id);break;}
        return;
    }
    if(combined){
        if(button==2)action(CombinedUse);
        else if(button==1)for(auto b:buttons)if(b.id==CombinedUse&&b.rect.has(mouse)){action(CombinedUse);break;}
        return;
    }
    if(link.open||regiments||spacePanel.open||worksOpen){
        if(button==1)for(auto b:buttons)if(b.rect.has(mouse)){
            if(link.open)link.action(b.id);else action(b.id);
            break;
        }
        if(button==2&&regiments)action(battalion.open?int(BattalionClose):int(Armies));
        if(button==2&&worksOpen)action(Works);
        if(button==2&&spacePanel.open)action(SpaceClose);
        buttons.clear();return;
    }
    if(drag!=None)return;
    if(maps.open()&&button==2){action(CloseMaps);return;}
    if(profile.open){
        if(button==1)for(auto b:buttons)if(((b.id>=ProfilePanel&&b.id<EndProfile)||(b.id>=StepSave&&b.id<StepEnd))&&b.rect.has(mouse)){action(b.id);break;}
        return;
    }
    if(!paused&&!menu&&!help&&!crewPanel&&game.winner<0){
        // The first click may have restored a panel over the clicked unit.
        // Route the Windows double-click to the original terrain hit.
        if(button==1&&dbl&&previousPick){
            if(auto* u=game.get(previousPick))typeAction(TypeEverywhere+u->k);
            else if(previousPick<0&&v.span>85)v.focus(v.world(mouse));
            return;
        }
        if(relocating&&button==2){relocating=0;return;}
        if(button==2){
            // A secondary click is only an order once released without a pan.
            down=mouse;
            v.targetSpan=0;
            if(!clearField()&&(v.mini().has(mouse)||(mouse.z<View::top&&hoverBeacon()>=0)))drag=RightUI;
            else{
                // Latch the modifier on press so releasing P mid-drag never
                // turns a patrol into a camera move or a stationary line.
                bool unit=first()&&first()->mobile();
                bool field=!build&&ghost<0&&!planner.open()&&!aimingSatellite()&&!aimingNuke();
                drag=field&&(unit||selected.size()>1)?(patrol?PatrolLine:ctrl?Formation:RightPress):RightPress;
            }
            return;
        }
        if(button==1&&dispatchClick(button))return;
    }
    if(button==1)for(auto b:buttons)if(b.rect.has(mouse)){
        // Ignore a second click that falls through a closing map picker.
        if(dbl&&menu&&(b.id==Start||b.id==SetupDeploy||b.id==Practice||b.id==Exit||b.id==ColossalMap||b.id==BrowseMaps||b.id==CampaignStart))return;
        if(dbl&&(b.id==ConfirmWorld||b.id==ConfirmLeave||b.id==Upgrade||b.id==UpgradeAll||b.id==CancelUpgrades||b.id==CancelUpgrade||b.id==CancelReactor||(b.id>=TypeBack&&b.id<TypeEnd)))return;
        action(b.id);return;
    }
    if(menu&&ruleEdit.field>=0){
        if(button==1)commitRule();else ruleEdit={};
        return;
    }
    if(paused||menu||help||crewPanel||report||game.winner>=0)return;
    if(button==1&&aimingSatellite()&&!held(VK_MENU)){placeSatellite();return;}
    if(!clearField()){
        if(v.mini().has(mouse)){
            if(button==1){v.focus(v.miniWorld(mouse));drag=Minimap;}
            return;
        }
        if(mouse.z<View::top||mouse.z>v.h-117)return;
    }
    if(button==3||(button==1&&held(VK_MENU))){down=mouse;drag=Panning;v.targetSpan=0;return;}
    if(relocating&&button==1){
        auto* e=first();
        if(e&&e->id==relocating&&selected.size()==1){
            V p=v.world(mouse);
            string error=game.relocate(*e,p,true);
            if(!error.empty()){notify(error);return;}
            takeCommand(game,*e);
            ping=p;pingTime=1;notify("Relocated    /    "+std::to_string(relocateCost(*e))+" metal spent");
        }
        relocating=0;return;
    }
    if(aimingNuke()){
        V point;
        if(strikePosition(point)){
            strikePoint=point;strikePick=StrikePick::Confirm;
            v.targetSpan=0;notice=0;audio(1);
        }
        return;
    }
    if(button==1&&planner.open()){
        if(mouse.z>=v.h-View::bottom-(planner.counting()?Planner::bar:0))return;
        if(planner.page==Page::Copy){down=mouse;drag=Copying;v.targetSpan=0;}
        else if(planner.page==Page::Stamp||planner.counting())printLayout(held(VK_SHIFT));
        else action(Back);
        return;
    }
    if(button==1&&ghost>=0&&first()){
        if(placingPulse()&&ctrl){
            if(game.retirePulse(0,v.world(mouse))){
                message="Mine retired. Slot available.";notice=2;audio(1);
            }else notify("Ctrl-click one of your active mines to retire it");
            return;
        }
        if(placingPulse()&&(pulseBatch>1||stasis)){
            V center=v.world(mouse);
            int placed=game.placeField(*first(),center,pulseBatch,stasis);
            if(!placed){notify("No free sites. Check the field limit and engineer queue.");return;}
            message=std::to_string(placed)+" of "+std::to_string(pulseBatch)+" queued";
            if(stasis&&game.stocks[0].stasis<placed)message+="    /    Waiting for stasis kits at a land factory (Z, K, 2)";
            notice=4;ping=center;pingTime=1;
            if(!held(VK_SHIFT)){ghost=-1;build=false;}
            return;
        }
        bool again=held(VK_SHIFT)&&!first()->fixed;
        V p=v.world(mouse);string why=placeOrResume(*first(),p,true,again||queueMode);
        if(why.empty()){
            takeCommand(game,*first());
            if(!again){ghost=-1;build=false;}
            notice=0;ping=p;pingTime=1;audio(1);
            if(resuming){message="Resume order accepted. No extra metal needed.";notice=3;}
            else if(!first()->orders.empty()&&first()->orders.back().pulse>=0){
                message=string(pulseName(game.waterTile(p)))+" queued    /    "+
                    std::to_string(game.pulseCount(0))+" of "+std::to_string(pulseLimit)+" slots";
                notice=2;
            }
            else if(!first()->orders.empty()&&first()->orders.back().planned!=MeshCount){
                auto kind=first()->orders.back().planned;
                message=string(spec[kind].name)+" queued. Starts automatically when funded.";
                notice=3;
            }
        }
        else notify(why);
        return;
    }
    if(dbl&&button==1){
        auto* e=pick(mouse,true);
        if(e){freshSelection();typeAction(TypeEverywhere+e->k);}
        else if(v.span>85)v.focus(v.world(mouse));
        return;
    }
    down=mouse;drag=Selecting;v.targetSpan=0;
}
void App::trackDrag(){
    if((drag==RightPress||drag==RightUI)&&dist(down,mouse)>=dragThreshold)drag=Panning;
    if(drag!=Panning)return;
    // Update the anchor at the map bounds so reversing direction works immediately.
    V delta=down-mouse;
    v.center+=(v.right*delta.x+perp(v.right)*(delta.z/v.pitch))/v.scale();
    v.adjust();
    down=mouse;
}
void App::mouseUp(int button){
    strategy.film.dirty=true;
    if(studioMouse(button,true))return;
    restCamera();
    if(menu||paused||help||profile.open||game.winner>=0){drag=None;return;}
    trackDrag(); // A quick drag can start and finish between rendered frames.
    Drag released=drag;
    drag=None;
    if(released==Copying){
        if(button==1&&planner.page==Page::Copy)
            copyBuildings({min(mouse.x,down.x),min(mouse.z,down.z),fabsf(mouse.x-down.x),fabsf(mouse.z-down.z)});
        return;
    }
    if(button==2&&(released==RightPress||released==RightUI||released==Formation||released==PatrolLine)){
        bool line=(released==Formation||released==PatrolLine)&&dist(down,mouse)>=dragThreshold;
        if(released==RightUI&&dist(down,mouse)>=dragThreshold)return;
        if(aimingSatellite()){action(CancelPass);return;}
        if(aimingNuke()){action(NukeBack);return;}
        if(dispatchClick(button))return;
        if(build||ghost>=0||planner.open()){action(Back);return;}
        if(line){order(down,mouse,true,false,released==PatrolLine);return;}
        if(released==RightUI){
            if(v.mini().has(down))order(down,down,false,true);
            else if(down.z<View::top){
                int i=hoverBeacon();
                if(i>=0){
                    V p=v.miniPoint(game.beacons[i].p);
                    order(p,p,false,true);
                }
            }
        }else order(down,mouse,false,false,released==PatrolLine||held('P'));
    }
    if(button!=1||released!=Selecting)return;
    bool fromGroup=clearField();
    freshSelection();idleOpen=false;
    bool add=held(VK_SHIFT);
    if(!add)selected.clear();
    build=false;ghost=-1;
    if(dist(down,mouse)<dragThreshold){
        auto* e=pick(mouse,true);
        if(fromGroup)lastGroupPick=e?e->id:-1;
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
void App::order(V from,V to,bool line,bool mini,bool patrol){
    V a=mini?v.miniWorld(from):v.world(from),b=mini?a:v.world(to);
    auto* target=mini||line?nullptr:pick(to,false);
    if(selected.empty())return;
    if(mini)patrol=held('P');
    int rallyBeacon=-1;
    if(!line)for(int index=0;index<int(game.beacons.size());++index){
        auto& beacon=game.beacons[index];
        if(mini?dist(to,v.miniPoint(beacon.p))<=7:dist(to,v.beaconLabel(beacon.p))<=16){
            b=beacon.p;target=nullptr;rallyBeacon=index;break;
        }
    }
    // A strategic-zoom pin can be wider than the pickup area. Give it the
    // same destination as a close-up click without stealing attack orders.
    bool supplyOrder=false;
    if(!line&&!target&&rallyBeacon<0){
        float best=mini?5.f:v.podSize()+6;
        for(const auto& pod:game.space.drops.pods)if(!pod.claimed){
            V point=mini?v.miniPoint(pod.p):v.screen(pod.p,game.nav.height(pod.p));
            float d=dist(to,point);
            if(d<best){best=d;b=pod.p;supplyOrder=true;}
        }
    }
    auto* single=selected.size()==1?first():nullptr;
    if(!line&&single&&!mini&&!target&&!supplyOrder&&rallyBeacon<0&&!game.buildReserve.empty()&&
       game.takeWaitingSite(*single,b)){
        takeCommand(game,*single);completed.erase(single->id);
        ping=single->orders.back().p;pingTime=1;audio(1);
        message=string(spec[single->orders.back().planned].name)+" assigned to this engineer. Solo order.";
        notice=3;return;
    }
    if(!line&&single&&!mini&&!supplyOrder&&rallyBeacon<0&&
       (single->k==Engineer||single->k==Salvager)&&(!target||target->side)&&
       game.recovery.order(game,*single,b,held(VK_SHIFT)||queueMode,target?target->id:0)){
        takeCommand(game,*single);
        ping=b;pingTime=1;completed.erase(single->id);audio(1);
        message=target?"Vehicle takeover ordered":"Recovery ordered";notice=2;return;
    }
    if(!line&&single&&transport(single->k)){
        if(target&&!target->side&&target->type().domain==Land&&target->mobile()&&game.cargoCount(*single,true)<single->seats()){
            loadPassengers(*single,{target->id});return;
        }
        if(single->loading){
            if(auto why=game.deliver(*single,b,rallyBeacon);!why.empty()){notify(why);return;}
            takeCommand(game,*single);
            ping=single->drop;pingTime=1;
            message=game.cargoCount(*single)==game.cargoCount(*single,true)?
                "Landing set. Passengers will unload automatically.":"Landing set. The transport will finish pickup and unload automatically.";
            notice=3;audio(1);return;
        }
    }
    if(target&&transport(target->k)&&!target->side){
        bool boarding=false;
        for(int id:selected)if(auto* e=game.get(id);e&&e->mobile()&&e->type().domain==Land)boarding=true;
        if(boarding){loadPassengers(*target,selected);return;}
    }
    if(target&&target->k==Leviathan&&!target->side){
        string error;
        int accepted=0;
        for(int id:selected)if(auto* plane=game.get(id);plane&&plane->plane()){
            auto why=game.land(*plane,*target);
            if(why.empty()){takeCommand(game,*plane);++accepted;completed.erase(id);}
            else error=why;
        }
        if(accepted||!error.empty()){
            if(!accepted){notify(error);return;}
            if(accepted==int(selected.size()))selected={target->id};
            message=std::to_string(accepted)+" returning to the Leviathan. "+
                (error.empty()?"Press J on the ship to launch.":error);
            notice=4;audio(1);return;
        }
    }
    bool flagOrder=false;
    if(!line&&!game.practice&&game.mode==MatchMode::Flags)for(auto& flag:game.flags){
        if(mini?dist(to,v.miniPoint(flag.p))<=6:dist(to,v.flagLabel(flag.p))<=18){
            b=flag.p;target=nullptr;flagOrder=true;supplyOrder=false;rallyBeacon=-1;break;
        }
    }
    auto group=leaders();
    if(line&&patrol){
        if(dist(a,b)<1.f){notify("Draw a longer patrol line.");return;}
        group.erase(std::remove_if(group.begin(),group.end(),[](Entity* e){
            return !e->mobile()||!e->up()||e->reboot||e->loading||e->boarding()||e->inbound();
        }),group.end());
        if(group.empty()){notify("Select mobile units ready to patrol.");return;}
    }
    // A wide formation, especially a ring, can leave the center empty.
    // Keep the shape and direct one reachable member into the pickup area.
    Entity* collector=nullptr;
    V pickup=b;
    if(supplyOrder)for(auto* u:group){
        if(!u->up()||u->reboot||!captureWeight(u->k,u->fixed)||
           (u->boarding()&&chosen(u->orders.front().focus))||
           (collector&&sq(u->p-b)>=sq(collector->p-b)))continue;
        V spot;
        if(game.access(u->k,u->p,b,SupplyDrops::radius-1,&spot)==Access::Direct){
            collector=u;pickup=spot;
        }
    }
    int n=int(group.size()),i=0;
    int slotIndex=0;
    int cols=int(ceilf(sqrtf(float(n))));
    V origin{};
    for(auto* u:group)origin+=u->p;
    V direction=norm(b-origin/float(max(1,n)));
    if(sq(direction)<.1f)direction=V{0,-1};
    V across=perp(direction);
    int shape=game.officer.formation;
    if(!line&&shape==1)std::stable_sort(group.begin(),group.end(),[&](Entity* u,Entity* other){
        return dot(u->p,across)<dot(other->p,across);
    });
    bool islandTrip=dist(b,game.nav.middle)<9*game.nav.scale;
    int skipped=0,full=0,repairs=0;
    vector<Entity*> selectedRamps;
    Reach reach;
    if(rallyBeacon>=0)reach=selectionReach(b,Beacon::radius);
    else if(!line&&!target)reach=selectionReach(b);
    // Preserve left-to-right order along the line to reduce crossing paths.
    if(line)std::stable_sort(group.begin(),group.end(),[&](Entity* u,Entity* v){
        return dot(u->p,b-a)<dot(v->p,b-a);
    });
    for(auto* e:group){
        if(!e->up()||target==e||(target&&e->partner==target->id))continue;
        if(e->boarding()&&chosen(e->orders.front().focus))continue;
        bool append=held(VK_SHIFT)||(queueMode&&e->mobile());
        if(line&&patrol){
            // Each leader covers a section. Short sectors overlap so a large
            // squad keeps moving even on a narrow bridge.
            float span=max(1.f/n,min(1.f,4.f/dist(a,b)));
            float offset=(1-span)*slotIndex++/max(1,n-1);
            V start=a+(b-a)*offset,end=start+(b-a)*span;
            if(append&&e->orders.size()+2>size_t(e->builds()?maxBuilderOrders:maxOrders)){++full;continue;}
            if(!game.guardLine(*e,start,end,append)){++skipped;continue;}
            takeCommand(game,*e);
            completed.erase(e->id);
            if(game.practice)practicedOrders=true;
            ++i;continue;
        }
        bool groupMove=n>1&&!line&&!target&&!flagOrder&&!supplyOrder;
        if((rallyBeacon>=0||groupMove)&&e->mobile()){
            V start=append&&!e->orders.empty()?e->orders.back().p:e->p;
            if(game.access(e->k,start,b,rallyBeacon>=0?Beacon::radius:0)==Access::Blocked){++skipped;continue;}
        }
        // A box selection may include the transport. Let it collect the
        // passengers before leaving, even on a plain terrain click.
        if(transport(e->k)&&!e->partner&&reach.lift&&!e->loading&&!game.cargoCount(*e)){
            if(!append){
                e->orders.clear();e->returning=false;e->wave=0;e->finishedTick=-1;
                takeCommand(game,*e);
                if(e->k==LandingShip)selectedRamps.push_back(e);
            }
            continue;
        }
        if(transport(e->k)&&e->loading){
            if(game.deliver(*e,b,rallyBeacon).empty()){takeCommand(game,*e);++i;}
            else ++skipped;
            continue;
        }
        if(target&&target->side!=e->side&&(e->mobile()||!producer(e->k))&&!game.canHit(*e,*target)){
            ++skipped;continue;
        }
        V p=b;
        if(line&&n>1)p=a+(b-a)*(i/float(n-1));
        else if(target)p=target->p;
        else if(e==collector)p=pickup;
        else if(flagOrder&&n>1)p+=unit(i*2.39996f)*min(3.f,1.1f*sqrtf(float(i)));
        else if(rallyBeacon>=0&&n>1)p+=unit(i*2.39996f)*min(6.6f,1.44f*sqrtf(float(i)));
        else if(n>1&&(!islandTrip||shape)){
            float slot=i-(n-1)*.5f;
            float spacing=min(2.65f,56.f/n);
            if(shape==1)p+=across*(slot*spacing);
            else if(shape==2)p+=across*(slot*spacing)-direction*(fabsf(slot)*spacing*.8f);
            else if(shape==3)p+=direction*(slot*spacing);
            else if(shape==4)p+=unit(2*pi*i/n)*min(19.f,max(2.4f,n*.45f));
            else p+=V{(i%cols-(cols-1)*.5f)*2.55f,(i/cols-((n-1)/cols)*.5f)*2.55f};
        }
        if(groupMove&&e->mobile())
            p=fitSlot(game,*e,b,p,direction,i,rallyBeacon>=0?Beacon::radius:0);
        bool accepted=line&&e->mobile()?game.guardLine(*e,p,p,append):
            game.command(*e,p,append,target?target->id:0,patrol,rallyBeacon);
        if(!accepted){
            if(e->k==Behemoth&&!target&&rallyBeacon<0&&
               game.access(e->k,e->p,game.nav.snap(p,Land))==Access::Blocked){
                notify("Behemoth needs a connected land route. It cannot board a dropship.");
                continue;
            }
            if(e->mobile()||producer(e->k))++full;
            continue;
        }
        takeCommand(game,*e);
        completed.erase(e->id);
        if(e->k==Engineer&&!e->orders.empty()&&e->orders.back().repair)++repairs;
        if((e->canShare()||(trainedUnit(e->k)&&e->type().damage))&&rallyBeacon>=0)game.recordRally(rallyBeacon);
        if(game.practice&&e->orders.size()>1)practicedOrders=true;
        ++i;
    }
    for(auto* ramp:selectedRamps){
        // An explicitly selected ramp can serve a crossing without the
        // player having to reselect the passengers and reserve seats.
        for(auto* passenger:group){
            V goal;
            if(!crossing(game,*passenger,goal))continue;
            if(std::any_of(game.all.begin(),game.all.end(),[&](const Entity& other){return other.fetch==passenger->id;}))continue;
            ramp->fetch=passenger->id;break;
        }
    }
    if(full){
        notify(std::to_string(full)+(full==1?" queue full":" queues full")+"    /    "+std::to_string(i)+" orders accepted");
        if(!i)return;
    }else if(line){
        if(!i){notify("No compatible route. Previous orders kept.");return;}
        message=std::to_string(i)+(patrol?" patrolling":" holding the line");
        if(skipped)message+="    /    "+std::to_string(skipped)+" kept their orders";
        else message+="    /    Auto-fire in range    /    X to stop";
        notice=3;
    }else if(target&&target->side==0&&target->progress<1&&single&&single->builds()&&i){
        message=string("Finish ")+target->title()+"    /    No extra metal needed";notice=3;
    }else if(repairs){
        message=string("Repair ")+target->title()+"    /    "+std::to_string(repairs*engineerRepairRate)+" HP/s in range";
        notice=3;
    }else if(reach.lift&&i){
        message=std::to_string(reach.lift)+" by lift";
        if(reach.direct)message+="    /    "+std::to_string(reach.direct)+" direct";
        if(reach.blocked)message+="    /    "+std::to_string(reach.blocked)+" blocked";
        message+=planLift(game).shortfall()?"    /    Ctrl+L to request lift":"    /    Pickup arranged";
        notice=4;
    }else if(skipped&&!target&&!supplyOrder&&!line&&rallyBeacon<0){
        notify(std::to_string(skipped)+" cannot reach this terrain. Previous orders kept.");
    }else if(supplyOrder&&reach.count()){
        message=collector?"Moving to the supply pod. Clear the ring to collect.":
            "Send a hover engineer or a surface unit that can reach the ring.";
        notice=3;
    }else if(rallyBeacon>=0&&reach.count()){
        if(!i){notify("No compatible route to this base. Current orders kept.");return;}
        if(!reach.direct&&reach.air)message="Air support only. Aircraft cannot capture or contest a base.";
        else if(reach.blocked)message=std::to_string(reach.blocked)+" cannot reach this base. Their orders were kept.";
        else message="Moving to base "+string(1,char('A'+rallyBeacon))+"    /    Capture strength "+std::to_string(reach.directWeight);
        notice=3;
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
    if(school.modal()||conditions||passengers.open())return;
    if(spacePanel.open||regiments||keysOn||worksOpen)return;
    if(menu||paused||crewPanel||help||profile.open||drag||diplomacy.open||(game.winner>=0&&!strategy.custom()))return;
    restCamera();
    v.wheelPixel=mouse;
    if(!strategy.custom()&&!clearField()&&v.mini().has(mouse))
        v.wheelPixel={v.w*.5f,View::top+v.playHeight()*.5f};
    v.targetSpan=clamp((v.targetSpan?v.targetSpan:v.span)*factor,View::minSpan,v.maxSpan());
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
    bool clear=clearField();
    float top=clear?0:View::top,bottom=clear?v.h:v.h-View::bottom;
    // The active bands start inside the battlefield, ahead of the window
    // frame. Keep the HUD, minimap and interactive overlays steady.
    bool border=mouse.z<8||mouse.z>v.h-8;
    bool blocked=!clear&&((!border&&(mouse.z<top||mouse.z>bottom))||v.mini().has(mouse));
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
        mouse.z<top+.035f*(bottom-top)||mouse.z>bottom-.035f*(bottom-top);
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
    trackDrag();
    panDirection=pointerPan(seconds,inside&&sq(keys)==0);
    if(drag==Panning)return;
    if(drag==Minimap){
        v.center=v.miniWorld(mouse);
    }else{
        keys+=panDirection;
        if(sq(keys)>1)keys=norm(keys);
        float step=seconds*min(250.f,v.span*.78f)*prefs.pan*.01f;
        v.center+=(v.right*keys.x+perp(v.right)*(keys.z/v.pitch))*step;
    }
    v.adjust();
}
void App::combatFeedback(int before,NukeStage previous){
    auto stage=game.team[0].nuke.stage;
    if(previous==NukeStage::Pending&&stage==NukeStage::Building){
        message="Tech Core project funded. Construction started.";notice=4;
    }
    if(previous==NukeStage::Building&&stage==NukeStage::Ready){
        message="Tactical nuke ready. Press N to select the Tech Core.";notice=5;audio(3);
    }
    if((previous==NukeStage::Pending||previous==NukeStage::Ready||previous==NukeStage::Building)&&stage==NukeStage::Idle){
        strikePick=StrikePick::Closed;
        message="Tech Core lost along with its tactical nuke.";notice=4;
    }
    // An advance can contain several simulation ticks. Play only newly created
    // bursts, prioritizing a single sound when many units disappear together.
    int soundId=0;
    Rect visibleField=clearField()?Rect{0,0,v.w,v.h}:Rect{0,View::top,v.w,v.playHeight()};
    for(auto& f:game.fx){
        if(!f.burst||f.ttl-f.time>=(game.ticks-before-.5f)*dt)continue;
        V p=v.screen(f.a,game.nav.height(f.a)+f.y1);
        bool visible=visibleField.has(p);
        if(f.nuclear){
            soundId=5;
            message="Fallout for "+std::to_string(falloutSeconds)+"s. Move units outside the orange boundary.";
            notice=5;
            if(game.winner>=0&&visible)impactReplay=2.4f;
        }else if(visible&&clock>=nextBlastSound&&soundId==0)soundId=4;
    }
    if(soundId){
        audio(soundId);nextBlastSound=clock+(soundId==5?2.1f:.34f);
    }
}
void App::advance(float seconds){
    if(advanceStrategy(seconds))return;
    if(paused||menu||game.winner>=0){directives={};diplomacy={};}
    if(directives.open||diplomacy.open)return;
    if(link.open){link.update(seconds);return;}
    if(paused||game.winner>=0)spacePanel.open=false;
    if(!testing){
        bool audible=sound&&GetForegroundWindow()==window&&!IsIconic(window);
        soundtrack.update(menu||game.winner>=0,paused||help||options||profile.open||passengers.open(),intensity,
                         audible?prefs.music:0,audible?prefs.effects:0);
    }
    if(profile.open||options||crewPanel||regiments||conditions||passengers.open())return;
    if(worksOpen&&(paused||!first()||game.winner>=0))worksOpen=false;
    if(menu&&page==FrontPage::Career&&playing&&recordIndex<int(commander().history.size())){
        int end=int(commander().history[recordIndex].frames.size())-1;
        replayTime+=seconds;
        while(replayTime>=.24f&&frame<end){++frame;replayTime-=.24f;}
        if(frame>=end)playing=false;
    }
    if(game.winner>=0&&reward.total()&&celebration<.65f&&celebration+seconds>=.65f&&impactReplay<=0&&
       commander().level()>1+reward.previous/levelCost)audio(Soundtrack::Objective);
    if(game.winner>=0&&impactReplay<=0)celebration+=seconds;
    if(!paused&&!help)clock+=seconds;
    if(school.modal()&&!menu)return;
    if(menu){
        float t=prefs.reduced?0.f:clock;
        if(page==FrontPage::Title){
            v.span=max(16.f,12.3f*v.w/v.h);v.yaw=.62f+.075f*sinf(t*.12f);v.tilt=-.16f;v.adjust();
            v.center=game.nav.home(0)-v.right*(v.span*.17f)+perp(v.right)*(-5.9f+.3f*sinf(t*.17f));return;
        }
        v.yaw=v.tilt=0;
        v.span=max(20.f,13.f*v.w/v.h);
        // Center the HQ between the deployment choices and the settings column.
        v.center=game.nav.home(0)+V{-86.f/v.scale()+sinf(t*.16f)*.4f,-2.4f+cosf(t*.17f)};v.adjust();return;
    }
    if(impactReplay>0){
        // Show a decisive blast before the result panel. Scores and orders stay frozen.
        impactReplay=max(0.f,impactReplay-seconds);
        for(auto& f:game.fx)f.time=max(0.f,f.time-seconds);
        return;
    }
    if(paused||help||game.winner>=0)return;
    V dir{};bool inside=false;
    bool cameraFree=!keysOn&&!spacePanel.open&&!objectiveKey&&!worksOpen;
    if(!testing&&cameraFree){
        POINT pt{};
        inside=GetForegroundWindow()==window&&GetCursorPos(&pt)&&ScreenToClient(window,&pt)
            &&pt.x>=0&&pt.y>=0&&pt.x<int(r.width)&&pt.y<int(r.heightPx);
        // Captured drags consume the ordered Windows events, including outside
        // the window. Mixing in a newer polled point can make a drag jump back.
        if(inside&&drag==None)mouse=V{float(pt.x),float(pt.y)}/r.dpi;
        if(!held(VK_CONTROL))dir={float(held('D')-held('A')),float(held('S')-held('W'))};
        v.yaw=remainderf(v.yaw+(held(VK_RIGHT)-held(VK_LEFT))*seconds*1.7f,2*pi);
        v.tilt=clamp(v.tilt+seconds*(held(VK_UP)-held(VK_DOWN)),-1.34f,1.1f);
    }
    if(cameraFree)navigate(seconds,dir,inside);
    pingTime-=seconds;notice-=seconds;beaconTimer-=seconds;
    bool hadWorker=game.find(0,Engineer)!=nullptr;
    bool openingActive=game.opener.active;
    int before=game.ticks,oldCache=game.relay;
    auto project=game.team[0].nuke.stage;
    int upgrades=game.team[0].completedUpgrades;
    int lastGroup=game.dispatched;
    int shared=game.sharedOrders,blocked=game.blockedSites;
    int captures=game.team[0].captures-game.team[1].captures;
    acc+=seconds*speed;
    while(acc>=dt){
        std::array<int,maxOutposts> owners;
        int count=int(game.beacons.size());
        for(int i=0;i<count;++i)owners[i]=game.beacons[i].owner;
        int orbitOwner=game.orbit.owner;
        recordFrame();
        game.step();acc-=dt;fieldOfficer();
        if(strategy.drill&&strategy.kit)masteryStep(game,strategy.kit,strategy.rank(commander(),strategy.kit));
        strategy.objective(game);
        if(game.winner>=0)recordFrame(true);
        if(game.recovery.eventTick==game.ticks){message=game.recovery.message;notice=3;}
        if(school.active()){
            updateExercise();
            if(school.modal())return;
        }
        if(game.winner>=0){spacePanel.open=objectiveKey=keysOn=false;quickTrain=0;}
        if(game.orbit.owner>=0&&orbitOwner<0){
            message=game.orbit.owner?"Orbital delivery claimed by AI "+std::to_string(game.orbit.owner):
                game.orbit.science?"Orbital delivery    /    +4 crystals and +4 biomass (up to 99)":"Orbital delivery    /    +180 metal";
            notice=4;audio(Soundtrack::Objective);
        }
        for(int i=0;i<count;++i)if(owners[i]!=game.beacons[i].owner){
            changedBeacon=i;beaconTimer=3;
            if(game.beacons[i].owner==0)audio(Soundtrack::Captured);
            else if(owners[i]==0)audio(Soundtrack::Lost);
        }
    }
    if(worksOpen&&(!first()||game.winner>=0)){worksOpen=false;buttons.clear();}
    if(game.space.drops.eventTick>before){
        message=game.space.drops.message;notice=5;audio(Soundtrack::Objective);
        if(spacePanel.open){spacePanel.feedback=message;spacePanel.until=game.ticks+5*ticksPerSecond;}
    }
    if(!spacePanel.open&&game.space.ports[0].eventTick>before&&notice<=0){
        message=game.space.ports[0].outcome();notice=4;audio(Soundtrack::Objective);
    }
    if(game.team[0].completedUpgrades>upgrades&&notice<=0){
        int n=game.team[0].completedUpgrades-upgrades;
        message=(n==1?"Upgrade complete":std::to_string(n)+" upgrades complete")+string("    /    Full HP restored");
        notice=3;
    }
    if(game.sharedOrders!=shared&&notice<=0){
        int n=game.sharedOrders-shared;
        message=std::to_string(n)+(n==1?" order shared":" orders shared")+"    /    Select all to see the combined queue";
        notice=3;
    }
    if(game.blockedSites!=blocked){
        message="Occupied site skipped. No metal spent.";notice=4;
    }
    if(lastGroup!=game.dispatched){
        message="Group "+std::to_string(game.dispatched)+(game.sent?
            " sent    /    "+std::to_string(game.sent)+" units on the way":" closed    /    No units left to send");
        notice=4;audio(1);
    }
    int change=game.team[0].captures-game.team[1].captures-captures;
    if(change){
        message=change>0?"You captured the flag!":"Rival captured the flag";
        notice=3;audio(change>0?3:2);
    }
    if(game.ticks!=before)for(auto& unit:game.all)
        if(!unit.side&&unit.finishedTick>before){
            bool ready=transport(unit.k)&&unit.loading&&!unit.hasDrop;
            completed[unit.id]=clock+(ready?12:5);
            if(ready&&notice<=0){
                message=string(unit.k==LandingShip?"Carrier":"Dropship")+" ready. Select it from Idle and right-click land or an outpost.";
                notice=5;audio(1);
            }
        }
    for(auto it=completed.begin();it!=completed.end();){
        auto* unit=game.get(it->first);
        if(it->second<=clock||!unit||!unit->up()||unit->finishedTick<0)it=completed.erase(it);
        else ++it;
    }
    if(!hadWorker&&game.find(0,Engineer)&&!openingActive){
        if(build&&first()&&first()->fixed&&ghost<0)action(Build);
        message="Engineer ready. Press B for construction or E to select the engineer.";
        notice=6;audio(1);
    }
    if(openingActive&&!game.opener.active){message=game.opener.status;notice=6;audio(1);}
    if(game.ticks>before){
        if(!school.active()&&!game.practice&&!game.bots[0])timeline.sample(game);
        combatFeedback(before,project);feedback(before,oldCache);
        directiveReport(*this,before);
        diplomacyReport(*this,before);
        constexpr int cadence=120*ticksPerSecond;
        if(before/cadence!=game.ticks/cadence&&game.winner<0)suspendBattle(-1,true);
    }
    if(!school.active()&&(game.time>=300||game.winner>=0)&&openingSettings().remember&&!profile.recorded&&!profile.checked)
        rememberOpening(true);
    selected.erase(std::remove_if(selected.begin(),selected.end(),[&](int i){return !game.get(i);}),selected.end());
    if(!first()){build=false;ghost=-1;quickTrain=0;}
    if(relocating&&(!first()||first()->id!=relocating||selected.size()!=1||game.winner>=0))relocating=0;
    if(planner.open()&&(!first()||planner.owner!=first()->id)){
        planner={};drag=None;notify("Template selection lost");
    }
    auto* obj=aimingNuke()||aimingSatellite()?nullptr:pick(mouse,false);hover=obj?obj->id:0;
}
void App::draw(FrameTimes* times){
    using Timer=std::chrono::steady_clock;
    auto start=times?Timer::now():Timer::time_point{};
    auto measure=[&](){
        auto now=Timer::now();
        double elapsed=std::chrono::duration<double,std::milli>(now-start).count();
        start=now;return elapsed;
    };
    updatePreview();
    r.homeScene=menu&&page==FrontPage::Title;
    r.draw(game,v,clock,menu,preview,issue.empty(),acc);
    if(times)times->scene=measure();
    hud();
    if(times)times->hud=measure();
    if(record){r.save(record);record=nullptr;}
    check(r.swap->Present(testing?0:1,0));
    if(times)times->present=measure();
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
        if(!testing)a->soundtrack.update(a->menu,true,0,0,0);
        if(!testing&&!a->menu&&a->game.winner<0&&!a->passengers.open()&&!a->strategy.custom()&&!a->strategy.ally.wire)a->paused=true;
        a->drag=App::None;return 0;
    case WM_MOUSEMOVE:pointer();a->trackDrag();return 0;
    case WM_CAPTURECHANGED:a->drag=App::None;return 0;
    case WM_MOUSEWHEEL:{
        POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd,&p);a->mouse=V{float(p.x),float(p.y)}/a->r.dpi;
        a->zoom(powf(.84f,GET_WHEEL_DELTA_WPARAM(wp)/120.f));return 0;}
    case WM_LBUTTONDBLCLK:case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        pointer();
        if(!testing)SetCapture(hwnd);
        a->mouseDown(msg==WM_RBUTTONDOWN?2:msg==WM_MBUTTONDOWN?3:1,msg==WM_LBUTTONDBLCLK,(wp&MK_CONTROL)!=0,held('P'));
        return 0;
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:
        pointer();a->mouseUp(msg==WM_LBUTTONUP?1:msg==WM_RBUTTONUP?2:3);
        if(GetCapture()==hwnd)ReleaseCapture();
        return 0;
    case WM_CHAR:
        if(a->battalion.renaming){
            if(a->battalion.edit.size()<20&&BattalionPlan::printable(int(wp)))a->battalion.edit+=char(wp);
            return 0;
        }
        if(a->profile.renaming){a->profileChar(int(wp));return 0;}break;
    case WM_KEYDOWN:if(!(lp&(1LL<<30)))a->key(int(wp));return 0;
    case WM_CLOSE:
        if(!testing&&!a->menu&&!a->game.practice&&a->game.winner<0&&!a->school.modal()&&!a->strategy.custom()&&!a->strategy.drill){
            a->conditions=false;a->passengers={};
            a->frontAction(AskQuit);return 0;
        }
        if(!testing)a->rememberOpening(true);
        break;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show){
    const bool benchmark=wcsstr(args,L"--benchmark")!=nullptr;
    testing=benchmark||wcsstr(args,L"--verify")!=nullptr;
    SetProcessDPIAware();
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    try{
        if(benchmark)std::filesystem::create_directories("build");
        WNDCLASSW wc{};wc.style=CS_DBLCLKS;
        wc.hInstance=instance;wc.lpfnWndProc=process;
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
        wc.lpszClassName=L"AbnerRivenWindow";
        if(!RegisterClassW(&wc))return 1;
        RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
        int w=min(1560L,work.right-work.left-24),h=min(954L,work.bottom-work.top-24);
        HWND window=CreateWindowExW(0,wc.lpszClassName,ABNER_TITLE,WS_OVERLAPPEDWINDOW,
            work.left+(work.right-work.left-w)/2,work.top+(work.bottom-work.top-h)/2,w,h,nullptr,nullptr,instance,nullptr);
        if(!window)throw std::runtime_error("Cannot create window");
        App app;app.window=window;app.r.init(window,app.game);
        SetWindowLongPtrW(window,GWLP_USERDATA,(LONG_PTR)&app);
        if(benchmark){
            if(wcsstr(args,L"--benchmark-performance"))app.tuning.quality=app.r.quality=0;
            app.benchmarkClient();return 0;
        }
        if(testing){app.testClient();return 0;}
        app.library.load();
        app.profiles.load();
        app.saveError=!app.prefs.load();app.edgePan=app.prefs.edge;app.sound=!app.prefs.muted;
        for(int i=0;i<3;++i){
            app.careerError[i]=!app.careers[i].load(i,app.prefs.books[i]);
            app.careers[i].refresh(calendarDay());
            app.scanSaves(i);
        }
        app.tuning.load();app.r.quality=app.tuning.quality;app.r.contrast=app.tuning.contrast;
        app.r.reducedMotion=app.prefs.reduced;
        ShowWindow(window,show);
        if(app.prefs.fullscreen)app.fullscreen(true);
        UpdateWindow(window);
        using Timer=std::chrono::steady_clock;
        auto before=Timer::now();
        for(;;){
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)return 0;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(IsIconic(window)){
                if(app.link.open||app.strategy.ally.wire){
                    auto now=Timer::now();
                    app.advance(min(.15f,std::chrono::duration<float>(now-before).count()));before=now;
                    MsgWaitForMultipleObjects(0,nullptr,FALSE,30,QS_ALLINPUT);
                }else{WaitMessage();before=Timer::now();}
                continue;
            }
            RECT size{};GetClientRect(window,&size);
            app.r.resize(size.right,size.bottom,app.v);
            auto now=Timer::now();
            app.advance(min(.15f,std::chrono::duration<float>(now-before).count()));before=now;app.draw();
            if(app.paused||app.help||app.celebration>3||GetForegroundWindow()!=window){
                MsgWaitForMultipleObjects(0,nullptr,FALSE,(app.link.open||app.strategy.ally.wire)?30:80,QS_ALLINPUT);
                if(!app.link.open&&!app.strategy.ally.wire)before=Timer::now();
            }
        }
    }catch(const std::exception& ex){
        if(testing)std::ofstream(benchmark?"build/benchmark.txt":"build/client.txt")<<"ERROR "<<ex.what();
        else MessageBoxA(nullptr,ex.what(),"Abner",MB_OK|MB_ICONERROR);
        return 1;
    }
}
