#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <stdexcept>
#include <map>
#include <tuple>
#include "templates.h"
#include "commander.h"
#include "challenge.h"
#include "academy.h"
#include "link.h"
#include "checkpoint.h"
#include "strategy.h"
#include "field_settings.h"
#include "battalion_panel.h"
#include "crew.h"
#include "route.h"
#include "soundtrack.h"
#include "../build/version.h"

namespace riven {
using Microsoft::WRL::ComPtr;
inline void check(HRESULT hr){ if(FAILED(hr))throw std::runtime_error("Graphics initialization failed ("+std::to_string(hr)+")"); }
struct Rect {
    float x,y,w,h;
    bool has(V m)const{return m.x>=x&&m.x<x+w&&m.z>=y&&m.z<y+h;}
    D2D1_RECT_F box()const{return {x,y,x+w,y+h};}
};
struct View {
    Landscape area;
    float w=1440,h=850,span=62,pitch=.75f,up=.66f;
    V center={25,89};
    float scale()const{return w/span;}
    float yaw=0,tilt=0;
    V right{1,0};
    bool intro=true;
    // Frame the ground between the resource bar and the row of shortcuts.
    static constexpr float top=62,bottom=164,minSpan=8;
    float strategic()const{return area.colossal&&!intro?clamp((span-240)/350,0.f,1.f):0;}
    float playHeight()const{return max(1.f,h-top-bottom+130*strategic());}
    float lift()const{return up*clamp((87-span)*.054f,0.f,3.35f);}
    float offset()const{return intro?0:lift()+(top-bottom+78*strategic())*.5f/scale();}
    V screen(V p,float y=0)const{
        V d=p-center;
        return {w*.5f+dot(d,right)*scale(),h*.5f+(dot(d,perp(right))*pitch-y*up+offset())*scale()};
    }
    V world(V p)const{
        V a=center+right*((p.x-w*.5f)/scale())+perp(right)*(((p.z-h*.5f)/scale()-offset())/pitch);
        if(!up)return a;
        if(area.colossal){
            // Intersect the near face first. Fixed-point iteration jumps between
            // the beach and the ridge with a low camera over steep cliffs.
            V ray=perp(right)*(up/pitch);
            float lo=14;
            while(lo>0&&lo>area.height(a+ray*lo))lo-=.5f;
            float hi=lo+.5f;
            for(int i=0;i<8;++i){
                float mid=(hi+lo)*.5f;
                if(mid>area.height(a+ray*mid))hi=mid;else lo=mid;
            }
            return a+ray*lo;
        }
        V hit=a;
        for(int i=0;i<3;++i)hit=a+perp(right)*(area.height(hit)*up/pitch);
        return hit;
    }
    float maxSpan()const{return max(area.W+4.f,(area.H+2.f)*w/(area.colossal?max(1.f,h-96):playHeight()));}
    bool overview()const{return !intro&&span>=maxSpan()-.01f;}
    V beaconLabel(V p)const{
        V pos=screen(p,area.height(p))-V{0,max(21.f,4*scale()*up+14)};
        if(overview()&&area.frontier()&&!area.colossal)pos.z=max(pos.z,108.f); // Clear the score strip.
        return pos;
    }
    V flagLabel(V p)const{return screen(p,area.height(p))-V{0,max(25.f,3.4f*scale()*up+18)};}
    void adjust(){
        span=clamp(span,minSpan,maxSpan());
        // Ease out of a tilted or rotated view before reaching the full map.
        float orbit=clamp((176-span)/72,0.f,1.f);
        orbit*=orbit*(3-2*orbit);
        right=unit(yaw*orbit);
        float base=asinf(clamp(.56f+.00265f*span,.59f,1.f));
        pitch=sinf(clamp(base+tilt*orbit,.23f,pi*.5f));up=sqrtf(max(0.f,1-pitch*pitch));
        if(intro)return;
        // Clamp the whole projected footprint. Center any axis that fits in full.
        V forward=perp(right);
        float halfX=span*.5f,halfZ=playHeight()/(2*scale()*pitch);
        float dx=min(area.W*.5f,fabsf(right.x)*halfX+fabsf(forward.x)*halfZ);
        float dz=min(area.H*.5f,fabsf(right.z)*halfX+fabsf(forward.z)*halfZ);
        V shift=forward*(lift()/pitch),target=center-shift;
        center=V{clamp(target.x,dx,area.W-dx),clamp(target.z,dz,area.H-dz)}+shift;
    }
    float targetSpan=0;
    V wheelPixel{};
    void zoomStep(float seconds){
        if(!targetSpan)return;
        targetSpan=clamp(targetSpan,minSpan,maxSpan());
        V ground=world(wheelPixel);
        span+=(targetSpan-span)*(1-expf(-19*seconds));
        if(fabsf(span-targetSpan)<.035f){span=targetSpan;targetSpan=0;}
        adjust();
        // Anchor at the picked terrain height, then respect map edges.
        V delta=screen(ground,area.height(ground))-wheelPixel;
        center+=(right*delta.x+perp(right)*(delta.z/pitch))/scale();
        adjust();
    }
    void focus(V p){
        targetSpan=0;span=min(span,73.f);center=p;adjust();
    }
    V savedCenter=area.home(0);
    float savedSpan=48,savedYaw=0,savedTilt=0;
    void toggleMap(){
        targetSpan=0;
        if(overview()){
            center=savedCenter;span=savedSpan;yaw=savedYaw;tilt=savedTilt;
        }else{
            savedCenter=center;savedSpan=span;savedYaw=yaw;savedTilt=tilt;
            span=maxSpan();center=area.middle;yaw=tilt=0;
        }
        adjust();
    }
    Rect mini()const{if(area.colossal)return {63,h-150,130,130};return {24,h-150,208,130};}
    V miniPoint(V p)const{Rect b=mini();return {b.x+p.x*b.w/area.W,b.y+p.z*b.h/area.H};}
    float podSize()const{return clamp(scale()*.6f,8.f,15.f);}
    V miniWorld(V m)const{Rect b=mini();return {(m.x-b.x)*area.W/b.w,(m.z-b.y)*area.H/b.h};}
};
struct Instance {float x,y,z,scale,cs,sn,side,flash,kind,progress,moving,value;};
struct Vertex {float x,y,z,nx,ny,nz,r,g,b,tag;};
struct Piece {UINT start=0,count=0;};
struct Renderer {
    int observer=0;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Texture2D> frame,color,overviewTerrain;
    float terrainTime=-1;
    ComPtr<ID3D11RenderTargetView> rtv,mapTarget;
    ComPtr<ID3D11DepthStencilView> depth,shadow;
    ComPtr<ID3D11ShaderResourceView> shadowTex;
    ComPtr<ID3D11SamplerState> sample;
    ComPtr<ID3D11InputLayout> input;
    ComPtr<ID3D11Buffer> vertices,instances,params;
    size_t instanceCapacity=0;
    ComPtr<ID3D11VertexShader> vs,light,burstVS;
    ComPtr<ID3D11PixelShader> ps,burstPS;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11BlendState> translucent,emissive;
    ComPtr<ID3D11DepthStencilState> readDepth;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1RenderTarget> ui;
    ComPtr<IDWriteFactory> fonts;
    ComPtr<ID2D1SolidColorBrush> ink;
    ComPtr<ID2D1Bitmap> map;
    std::array<ComPtr<ID2D1Bitmap>,mapCount> thumbnails,previews,colossalThumbs,colossalPreviews;
    std::map<int,ComPtr<IDWriteTextFormat>> styles;
    using Label=std::tuple<int,float,float,string>;
    std::map<Label,ComPtr<IDWriteTextLayout>> labels;
    static constexpr int Dome=MeshCount+1;
    static constexpr int Experimental=MeshCount+2;
    static constexpr int SteelSpan=Experimental+3,FloatSpan=SteelSpan+1,Crater=FloatSpan+1,meshSlots=Crater+1;
    std::array<Piece,meshSlots> piece;
    std::array<vector<Instance>,meshSlots> batches;
    vector<Instance> scenery,particles;
    UINT width=0,heightPx=0,samples=1,maxSamples=4,balancedSamples=2;
    float dpi=1;
    bool software=false;
    bool reducedMotion=false;
    int quality=1;
    bool contrast=false;
    bool homeScene=false;
    void init(HWND window,Game& g);
    void bake(Game& g);
    void bakeScenery(const Game& g);
    void bakeMap(const Landscape& area);
    ID2D1Bitmap* mapPreview(MapId id,bool large,bool giant=false);
    void resize(UINT w,UINT h,View& view);
    void reserveInstances(size_t needed);
    void bindGeometry();
    void drawBursts(const Game& g,const View& v,bool overview,float partial);
    void draw(Game& g,const View& v,float clock,bool menu,const Layout& preview,bool valid,float partial=0);
    void save(const char* name);
};
inline constexpr Kind deckTypes[]={Jet,Ferry,Gunship,Bomber,Phantom,Valkyrie};
enum DirectiveAction {OrdersOpen=6000,OrdersClose,OrdersMetal,OrdersPower,OrdersLocate,OrdersResume,
    OrdersWing=6010,OrdersChoose=6020,OrdersEnd=6029};
struct DirectivePanel {
    bool open=false;
    Directive aim=Directive::Free;
    string feedback;
};
enum Action {Start=1,Mode,Help,Pause,Reset,Sound,All,Center,Worker,Repeat,Cancel,Stop,Build,Back,Exit,Speed,Scout,Headquarters,MapView,EdgePan,FixedHQ,
    ManualControls=23,ManualRoles,ManualField,ManualModes,ManualOrders,ManualKeys,ManualCommand,SpecialistGuide=96,GroupPanels,
    BatchOne=30,BatchFive,BatchTen,AllSites,LocalPower,CancelSite,ShareQueue,AutoBuild,AssistBuild,ResumeSite,CancelRelief,Level=45,
    Suggest=60,Buy=100,BuyLoaded=180,BuyEmpty,Construct=200,Jump=300,
    PlacePulse=965,
    Relocate,TidalSurge,OrbitFocus,OrbitCargo,
    QueueMode=Jump+maxOutposts,IdlePanel,IdleNext,IdlePrevPage,IdleNextPage,Finished,
    BalancedMode,DefenseMode,AttackMode,Practice,LessonFocus,LessonBack,LessonNext,
    FlagMode,HillMode,SiegeMode,OurFlag,TheirFlag,PlayerCount=350,
    Pair=360,LaunchAll,LoadNearby,Upgrade,UpgradeAll,CancelUpgrade,CancelUpgrades,CancelReactor,RepairSite,
    LaunchType=370,OpenTemplates=400,BaseTab,UnitTab,UndoSite,CopyArea,SaveBase,PrintBatch,SaveBatch,ClearBatch,DefaultBatch,SendBatch,
    GridOne,GridFour,GridTwenty,GridFifty,GridLess,GridMore,GridSpacing,AddGrid,FitSites,
    PickBase=420,NewBase=430,AddProduct=440,SubProduct=450,PlanKind=460,CrewStamp=490,BuildAllOre,EndTemplates=500,
    ProfilePanel=510,ProfileClose,ProfileRun,ProfileName,ProfileAuto,ProfileRemember,ProfileLearn,ProfileForget,
    ProfilePreset,ProfileLearned,ProfileWorkerLess,ProfileWorkerMore,ProfileOreLess,ProfileOreMore,
    ProfilePowerLess,ProfilePowerMore,ProfileBase,ProfilePrev,ProfileNext,ProfileSlot=530,
    ProfileBuildTab=533,ProfileExtrasTab,ProfileExtras,ProfileQuick,ProfileScope,ProfileEdit,ProfileSteps,EndProfile=540,
    SetupDeploy=1300,SetupLive,StepSave,StepCancel,StepClear,StepUndo,StepPageBack,StepPageNext,StepAppend=1310,StepDelete=1330,StepEnd=1340,
    AcademyOpen=1350,AcademyExit,AcademyRun,AcademyRetry,AcademyNext,AcademyList,AcademyFocus,AcademyStart,
    AcademyChapter=1360,AcademyPick=1370,AcademyEnd=AcademyPick+Academy::count,
    Conditions=1420,PickSky=1430,PickLight=1440,
    RequestLift=6200,
    ChallengeOpen=6250,ChallengeBack,ChallengeCopy,ChallengePaste,ChallengeSeed,ChallengeLaunch,
    ChallengeRetry,ChallengeHistory,JumpEvent=6280,EndChallenge=6290,
    CargoOpen=1600,CargoCancel,CargoConfirm,CargoEmpty,CargoDefault,CargoClear,CargoUndo,
    CargoAdd=1610,CargoMinus=1620,CargoFill=1630,CargoSeat=1640,CargoEnd=1650,
    TypeBack=1450,TypePrev,TypeNext,UpgradeSelected,CancelSelected,TypeOnly=1460,TypeEverywhere=1520,TypeEnd=1580,
    RulesDefault=550,OutpostChoice,RuleLess=560,RuleValue=570,RuleMore=580,EndRules=590,
    NukeBuild=600,NukeCancel,NukeAim,NukeConfirm,NukeBack,NukeFocus,NukeWatch,
    ReconPass=620,RepairPass,CancelPass,FalloutWatch,RareResearch=630,
    BrowseMaps=640,CloseMaps,ColossalMap,AllyFocus,AllyToggle,ConvertFactory,AllyAssist,MapChoice=650,
    TitleScreen=700,SkirmishScreen,CampaignScreen,CampaignStart,CampaignAssist,NextMission,RecordDetail,CacheFocus,
    Options,OptionsBack,MusicDown,MusicUp,EffectsDown,EffectsUp,PanDown,PanUp,Motion,FullScreen,ToggleEdges,
    AskLeave,AskQuit,Stay,ConfirmLeave,MissionLevel=730,MissionChoice=735,CareerScreen=750,ConquestScreen,WorldStart,WorldReset,CareerStart,EliteStart,
    CycleRival,CycleWeather,CycleSeed,ClearSeed,CycleMode,CyclePlayers,SaveRun,ResumeRun,ServiceRank,
    NextPaint,NextSkin,NextGift,NextTitle,PlayRecord,BackFrame,NextFrame,CareerReport,ResetSkills,
    ConfirmWorld,SeedInput,CareerTab=780,TourTitle=790,ProvinceChoice=800,SkillChoice=830,RefundSkill=835,
    PastBattle=850,CrewMenu=865,CrewFewer,CrewMore,CrewCapture,CrewExtract,CrewPower,CrewAppend,CrewClose,CrewExtractAll,CrewSite=880,CrewAll=900,NearestLess,NearestMore,NearestSend,
    ArmyPanel=912,ArmyTrends,ArmyMetric=914,ArmySide=941,EndFrontPage=960,IdleUnit=10000,
    ConvoyToggle=6400,ConvoyFocus,LaunchCarrier,
    Armies=-100,OfficerEconomy,OfficerRepair,Multiplayer,GroupShape=-95,GroupRecall=-90,
    GroupSave=-80,GroupAdd=-70,GroupRefill=-60,GroupClear=-50,
    Works=-39,MakePulse,MakeStasis,MakeFlak,ClearKit,ChooseStasis,StoreTroops,ReleaseTroops,CombinedUse};
enum class FrontPage {Title,Skirmish,Campaign,Career,Conquest};
struct MapPicker {
    MapId focus=MapId::Count;
    V pointer{};
    bool open()const{return focus!=MapId::Count;}
    void step(int key);
};
enum class StrikePick {Closed,Point,Confirm};
struct RuleEditor {
    int field=-1;
    string digits,note;
    bool invalid=false;
};
struct ProfileView {
    bool open=false,renaming=false,confirmForget=false,recorded=false;
    bool extras=false,checked=false;
    string draft,note;
    bool confirmScope=false,editing=false;
    vector<Kind> steps;
    int page=0;
};
enum class Page {Closed,Bases,Units,Draft,Copy,Stamp,Auto};
struct Planner {
    Page page=Page::Closed;
    int owner=0,slot=0;
    Kind brush=Power;
    Layout layout;
    vector<size_t> undo;
    int quantity=1,shifted=0,deposits=0;
    bool spaced=false,fit=false,typing=false,crew=false;
    static constexpr float bar=48;
    void appendGrid(const Layout& sites){
        undo.push_back(layout.size());
        layout.insert(layout.end(),sites.begin(),sites.end());
        quantity=1;typing=false;
    }
    Recipe mix{};
    Cargo cargo;
    bool dispatch=false;
    bool open()const{return page!=Page::Closed;}
    bool drafting()const{return page==Page::Draft||page==Page::Copy;}
    bool automatic()const{return page==Page::Auto;}
    bool counting()const{return page==Page::Draft||automatic();}
    string name()const{
        const char* names[]={"Four reactors","Starter base","Outpost"};
        return slot<3?names[slot]:"Layout "+std::to_string(slot-2);
    }
};
enum Lesson {Orientation,FirstWorker,FirstMine,FirstReactor,FirstFactory,FirstTank,
    FirstOrders,FirstStance,FirstBeacon,Ready};
struct Hot {Rect rect;int id;string hint;};
struct Reach {
    int direct=0,lift=0,air=0,blocked=0,directWeight=0,liftWeight=0;
    int count()const{return direct+lift+air+blocked;}
};
// Same eligibility as manual pickup. The key order stays stable across producers.
inline constexpr Kind passengerMenu[]={Tank,Truck,Arty,Vanguard,Mole,Salvager,Fortress};
struct PassengerPicker {
    int owner=0,count=1;
    Kind vehicle=Ferry;
    Cargo seats;
    bool editingBatch=false;
    string warning;
    bool open()const{return owner!=0;}
};

struct App {
    Academy school;
    bool convoyNext=false;
    bool logistics=false;
    void logisticsAction(int id);
    bool logisticsVisible()const;
    void schoolAction(int id);
    bool schoolKey(int code);
    void startExercise();
    void focusExercise();
    void updateExercise();
    HWND window{};
    const char* record=nullptr;
    Game game;
    Link link;
    StrategicDesk strategy;
    void strategyAction(int id);
    void roomAction(int id);
    void roomSelect(Kind kind);
    void roomOrder(int op,V point={},int focus=0);
    void roomCamera(float seconds);
    void roomAdvance(float seconds);
    void roomExit();
    void roomFocus();
    bool roomBlocked()const;
    void roomKey(int key);
    void studioRestore(bool reframe);
    void studioPlace(V point);
    bool studioKey(int code);
    bool studioMouse(int button,bool released);
    bool advanceStrategy(float seconds);
    bool seekFilm(int target);
    void recordFrame(bool final=false);
    vector<Journal> networkHistory;
    bool historyError=false;
    SpacePanel spacePanel{};
    bool regiments=false,keysOn=false,objectiveKey=false,worksOpen=false,stasis=false,combined=false;
    int quickTrain=0,keyIndex=0,pulseBatch=1;
    vector<int> typeSource,typeSubset;
    int typePage=0;
    void typeAction(int id);
    UpgradeBatch selectedUpgrades(bool commit);
    bool commandKey(int code,bool ctrl,bool shift);
    bool keyboardFocus(int code);
    bool groupAction(int id);
    void fieldOfficer();
    BattalionPanel battalion;
    void battalionAction(int id);
    void battalionKey(int code);
    void resetControls();
    int groupSize(int index,bool readyOnly=false);
    int quota(int index)const;
    void setQuota(int index,bool enabled);
    void selectGroup(int index,bool add);
    void sendToPost(int index,bool append);
    Renderer r;
    View v;
    float clock=0,acc=0,pingTime=0,notice=0,speed=1;
    bool menu=true,paused=false,help=false,sound=true,build=false;
    FrontPage page=FrontPage::Title;
    Preferences prefs;
    FieldSettings tuning;
    std::deque<std::pair<int,int>> recent;
    void tune(int id);
    std::array<Commander,3> careers;
    Commander& commander(){return careers[profiles.active];}
    enum { BrowseSaves=6600, CloseSaves, ChooseSave=6610 };
    struct Entry {long long key=0,written=0;int seconds=0;string name;};
    std::array<std::array<Entry,saveBanks>,3> shelves{};
    bool browsing=false;
    int overwrite=-1;
    void scanSaves(int slot);
    void saveAction(int id);
    bool available[3]{},careerError[3]{};
    bool hasSave()const{return available[profiles.active];}
    bool crewPanel=false,crewAppend=true,isolatedSaves=false;
    int crewSize=4,crewSites=0,nearestPosts=5;
    bool showArmy=false,trends=false;
    int armyMetric=0,armySide=0,relocating=0;
    int province=0,careerTab=0,rival=0,seed=0,recordIndex=0,frame=0,confirm=0;
    int skies=cycling,daylight=cycling;
    bool conditions=false,eliteNext=false,playing=false,report=false,editingSeed=false;
    float replayTime=0;
    long long checkpointId=0;
    Reward reward{};
    string careerNote;
    ChallengePanel sharing;
    Journal timeline;
    void careerAction(int id);
    void deployCareer(bool world);
    void leaveCareer();
    void recordMatch();
    void storeCareer();
    void careerKey(int code);
    void suspendBattle(int bank=-1,bool automatic=false);
    void resumeBattle(int bank=-1);
    void openRecord(int index);
    Logbook& book(){return prefs.books[profiles.active];}
    Soundtrack soundtrack;
    int mission=0;
    Difficulty challenge=Difficulty::Easy;
    struct Setup {MapId map;MatchMode mode;Difficulty difficulty;int players;bool stationary,colossal=false,teams=false,eight=false;} skirmish{};
    Setup beforeSchool{};
    int schoolSeed=0;
    int savedCrewSize=0,savedNearest=0;
    bool savedAppend=false;
    bool previousBot[2]{};
    bool options=false,results=false,fromTitle=false,saveError=false,logged=false;
    int leaving=0;
    float intensity=0,celebration=0;
    WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};
    void storePrefs();
    void fullscreen(bool on);
    void frontAction(int id);
    void campaignStart();
    void leaveMission();
    void feedback(int before,int oldCache);
    MapPicker maps;
    bool edgePan=false;
    int manual=ManualControls;
    int changedBeacon=-1;
    float beaconTimer=0;
    float edgeTime=0;
    V panDirection{},panRest{};
    bool waitForMotion=false;
    void restCamera(){
        waitForMotion=true;panRest=mouse;edgeTime=0;panDirection={};
    }
    V pointerPan(float seconds,bool inside);
    Entity* hoverTarget();
    Entity* previewTarget();
    V mouse{},down{},ping{};
    enum Drag {None,Selecting,RightPress,RightUI,Panning,Minimap,Copying,Formation,PatrolLine};
    Drag drag=None;
    static constexpr float dragThreshold=6;
    int ghost=-1,hover=0,resuming=0;
    bool placingPulse()const{return ghost==MeshCount;}
    int batch=1;
    StrikePick strikePick=StrikePick::Closed;
    V strikePoint{};
    Satellite satellitePick=Satellite::Recon;
    bool placingPass=false;
    bool aimingSatellite()const{return placingPass;}
    bool satellitePosition(V& point)const;
    void satelliteAction(int id);
    void placeSatellite();
    float nextBlastSound=0,impactReplay=0;
    bool aimingNuke()const;
    bool strikePosition(V& point)const;
    void nukeAction(int id);
    void combatFeedback(int before,NukeStage previous);
    Templates library;
    Profiles profiles;
    RuleEditor ruleEdit;
    MatchRules& menuRules(){
        auto& profileRules=profiles.current();
        return game.nav.colossal?profileRules.colossal:profileRules.matches[int(game.mode)];
    }
    void syncOutposts();
    void setRule(int index,int value);
    bool commitRule();
    void ruleAction(int id);
    void ruleKey(int code);
    ProfileView profile;
    MatchMode planMode()const;
    OpeningProfile& openingSettings();
    int profileLayout();
    void setupAction(int id);
    void startProfile();
    void profileAction(int id);
    void profileChar(int code);
    void saveProfiles();
    void rememberOpening(bool automatic);
    Planner planner;
    PassengerPicker passengers;
    void passengerAction(int id);
    void passengerKey(int key);
    Layout preview;
    string issue;
    Entity* templateBuilder();
    void templateAction(int id);
    void dispatchBatch(int beacon);
    void loadPassengers(Entity& ferry,const vector<int>& ids);
    void saveLibrary(const string& confirmation);
    void updatePreview();
    string placeOrResume(Entity& worker,V& at,bool commit,bool append);
    void printLayout(bool again);
    void copyBuildings(Rect area);
    bool queueMode=false,idleOpen=false;
    int allyIndex=0;
    DirectivePanel directives{};
    DiplomacyPanel diplomacy{};
    bool panelsExpanded=false,cleanView=false;
    int lastGroupPick=0;
    bool mobileGroup()const;
    bool canHidePanels()const{
        return !menu&&!game.practice&&!school.active()&&game.winner<0&&!build&&ghost<0&&
               !planner.open()&&!aimingSatellite()&&!aimingNuke()&&!relocating;
    }
    bool clearField()const{
        return !panelsExpanded&&canHidePanels()&&(cleanView||(v.area.colossal&&v.span>=240)||mobileGroup());
    }
    void freshSelection();
    int idlePage=0;
    static constexpr int idleRows=6;
    std::map<int,float> completed;
    int lesson=Orientation;
    bool practicedOrders=false,practicedStance=false;
    bool lessonDone();
    void focusLesson();
    vector<int> idleUnits()const;
    string message;
    vector<int> selected;
    vector<int> groups[10];
    vector<Hot> buttons;
    Entity* first();
    vector<Entity*> leaders();
    RouteChart routeChart;
    Reach selectionReach(V target,float radius=0,vector<Approach>* approaches=nullptr);
    int hoverBeacon()const;
    vector<Entity*> producers();
    Entity* pick(V m,bool own,int followSide=-1);
    void followLeader();
    bool chosen(int i) const{return std::find(selected.begin(),selected.end(),i)!=selected.end();}
    void reset(MatchMode mode,bool training=false,const MatchRules* fixedRules=nullptr);
    void advance(float seconds);
    struct FrameTimes {double scene=0,hud=0,present=0;};
    void draw(FrameTimes* times=nullptr);
    void hud();
    void action(int id);
    void key(int code);
    bool dispatchClick(int button);
    void mouseDown(int button,bool dbl,bool ctrl=false,bool patrol=false);
    void trackDrag();
    void mouseUp(int button);
    void zoom(float factor);
    void navigate(float seconds,V keys,bool inside);
    void notify(string s);
    void audio(int index);
    void order(V from,V to,bool line,bool mini,bool patrol=false);
    void select(Kind k);
    void testClient();
    void benchmarkClient();
};
}
