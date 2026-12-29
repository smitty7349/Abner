#pragma once
#include "world.h"
#include "battalion.h"
#include "adaptation.h"
#include "rules.h"
#include "neighborhood.h"
#include "campaign.h"
#include "convoy.h"
#include "career.h"
#include "space.h"
#include "recovery.h"
#include "living.h"
#include "directives.h"
#include "diplomacy.h"

namespace riven {
inline constexpr int maxOrders=24;
inline constexpr int maxBuilderOrders=256; // Room for all 160 Colossal deposits plus existing jobs.
inline constexpr int autoSiteRadius=60;
inline constexpr int maxBuildReserve=65536; // Safety bound for saved orders across lost workers.
inline constexpr int engineerRepairRate=9;
inline constexpr int maxLayout=100;
inline constexpr int deckCapacity=4;
inline constexpr int cargoCapacity=4;
enum class Stance {Balanced,Defense,Attack};
enum class Access {Direct,Ferry,Support,Blocked};
struct PlannedSite {Kind k; V p;};
// Extractors snap to ore instead of the construction grid.
inline V snapSite(Kind k,V p){
    V size=footprint(k);
    return {roundf((p.x-size.x)*.5f)*2+size.x,roundf((p.z-size.z)*.5f)*2+size.z};
}
inline bool overlaps(PlannedSite a,PlannedSite b){
    V sum=footprint(a.k)+footprint(b.k);
    return fabsf(a.p.x-b.p.x)<sum.x&&fabsf(a.p.z-b.p.z)<sum.z;
}
struct Order {
    V p;
    int focus=0;
    bool patrol=false; // One point holds a post. Consecutive patrol points loop.
    int beacon=-1;
    bool construction=false;
    Kind planned=MeshCount; // Unpaid construction keeps the exact footprint center in p.
    bool landing=false; // The order reserves a slot on the flagship named by focus.
    bool pickup=false; // Reserve one seat on the dropship named by focus.
    bool autoBuild=false; // Only these orders can be handed to idle engineers.
    bool repair=false; // A damaged building gets a finite repair job, not an escort.
    bool fromProfile=false; // Unlike autoBuild, this identifies who requested the site.
    int secure=-1; // Stalled ticks on a crew capture order, -1 otherwise.
    float pulse=-1; // Work seconds for a pulse or echo tile. Other orders use -1.
    bool stasis=false;
    int recover=0,workTicks=0;
};
enum class Job {Idle, Running, Power, Metal, Tech};
inline constexpr std::array<Kind,cargoCapacity> dropSquad{Tank,Tank,Truck,Truck};
using Cargo=vector<Kind>;
inline int transportSeats(Kind k){return k==LandingShip?8:k==Ferry?cargoCapacity:0;}
inline bool passengerKind(Kind k){
    return trainedUnit(k)&&k!=Behemoth&&spec[k].domain==Land;
}
inline bool validCargo(Kind k,const Cargo& cargo){
    return !cargo.empty()&&cargo.size()<=size_t(transportSeats(k))&&
        std::all_of(cargo.begin(),cargo.end(),passengerKind);
}
inline Cargo defaultCargo(Kind k){
    if(k==Ferry)return Cargo(dropSquad.begin(),dropSquad.end());
    if(k==LandingShip)return {Tank,Tank,Tank,Tank,Truck,Truck,Truck,Truck};
    return {};
}
inline bool loadsTransport(Kind line,Kind k){
    return (line==Field&&k==Ferry)||(line==Yard&&k==LandingShip);
}
inline constexpr int conversionCost=1800,conversionPower=8;
inline constexpr Spec skyfall{"Skyfall","Spot targets for a delayed barrage  /  12 radius",Land,1.9f,780,3600,105,2.2f,160,320,16};
inline constexpr Spec bastion{"Bastion","Siege tank  /  mobile shield for nearby allies",Land,1.75f,1550,2800,85,3.2f,22,102,1.7f};
inline constexpr const Spec& prototype(Kind k){return k==Arty?skyfall:bastion;}
inline constexpr int prototypePower(Kind k){return k==Arty?36:28;}
struct TrainingOrder {
    Kind kind;
    int origin; // Shared units still follow the ordering site's rally route.
    bool fromProfile=false;
    int example=0; // Canceled player orders are removed from the lesson.
    bool loaded=false;
    int squad=0;
    Cargo cargo=loaded?defaultCargo(kind):Cargo{};
    bool experimental=false;
    bool replacement=false; // Paid HQ engineer assigned to interrupted construction.
    operator Kind()const{return kind;}
    bool operator==(const TrainingOrder& other)const{
        return replacement==other.replacement&&experimental==other.experimental&&kind==other.kind&&origin==other.origin&&loaded==other.loaded&&squad==other.squad&&cargo==other.cargo;
    }
    const char* name()const{return replacement?"Relief engineer":experimental?prototype(kind).name:loaded?(kind==LandingShip?"Loaded carrier":"Loaded drop"):spec[kind].name;}
    bool needsCore()const{return experimental||heavy(kind)||std::any_of(cargo.begin(),cargo.end(),heavy);}
    // One job pays for the transport and exactly the requested passengers.
    float cost()const{
        if(experimental)return prototype(kind).cost;
        float total=spec[kind].cost;
        for(auto k:cargo)total+=spec[k].cost;
        return total;
    }
    float seconds()const{
        if(experimental)return prototype(kind).seconds;
        float total=spec[kind].seconds;
        for(auto k:cargo)total+=spec[k].seconds;
        return total;
    }
    int power()const{
        if(experimental)return prototypePower(kind);
        int total=drain(kind);
        for(auto k:cargo)total+=drain(k);
        return total;
    }
};
// Keep saved recipe indices intact. The naval yard uses the last free slot.
inline int menuSlots(Kind line){return slotsFor(line)+(line==Field||line==Yard);}
inline int loadedSlot(Kind line){return line==Field?5:line==Yard?9:-1;}
inline TrainingOrder menuOrder(Kind line,int index,const Cargo& cargo={}){
    if(index>=0&&index==loadedSlot(line)){
        Kind k=line==Field?Ferry:LandingShip;
        return {k,0,false,0,true,0,cargo.empty()?defaultCargo(k):cargo};
    }
    return {product(line,index-(line==Field&&index>5)),0};
}
// Upgrades belong to a deployed unit. Keep production recipes on the base
// spec and let combat, repair, forecasts and HUD share the same live stats.
inline constexpr auto mobileSpecs=[]{
    std::array<std::array<Spec,MeshCount>,2> levels{};
    for(int n=1;n<=2;++n)for(int k=0;k<MeshCount;++k){
        auto& s=levels[n-1][k];
        s=spec[k];
        s.hp*=1+.10f*n;
        s.damage*=1+.08f*n;
        if(k==Ferry)s.speed*=1+.12f*n;
    }
    return levels;
}();
enum FormationBonus {NoBonus,Spearhead,SiegeLine,HunterPack,CarrierGroup,Airborne,ConstructionCorps};
inline constexpr const char* formationNames[]={"","Armored spearhead","Siege battalion","Hunter pack","Carrier strike group","Airborne invasion","Construction corps"};
inline constexpr const char* rankNames[]={"Recruit","Corporal","Sergeant","Lieutenant","Captain","Commander","Legendary"};
struct Entity {
    int id,side;
    Kind k;
    V p;
    float face=0,hp=0,cd=0,progress=1,built=0,hit=0,reboot=0;
    float landCd=0,waterCd=0,airCd=0;
    int carrier=0,fetch=0,builder=0;
    float shore=0,shield=0,shieldDelay=0,repairFlash=0,absorbed=0;
    bool repeat=false,moving=false,returning=false,wet=false,fixed=false;
    bool experimental=false;
    int wing=0; // Second headquarters and its forces in shared-command battles.
    int sight=0; // HUD contact quality, also used for two-side matches
    std::array<int,maxSides> contacts{};
    V pickup{},drop{};
    bool loading=false,hasDrop=false;
    int dropBeacon=-1;
    std::deque<TrainingOrder> queue;
    bool share=true;
    bool assist=true;
    Job job=Job::Idle;
    int ticket=0; // order in which this job reached the front of its queue
    std::deque<Order> orders;
    vector<Order> rally;
    Stance stance=Stance::Balanced;
    int finishedTick=-1;
    int wave=0; // A completed unit awaiting the rest of its production group.
    int partner=0;
    bool escort=false;
    int tier=1;
    bool upgradePending=false;
    int merit=0;
    int abilityUntil=0,abilityReady=0,disabledUntil=0,drones=0;
    int idleSince=0,nextDrone=0,serviceReady=0;
    int formation=0,experienceTicks=0,callSign=0,guardUntil=0;
    float inflicted=0;
    bool deployed=false,rebuilt=false,inspired=false;
    int suppliedBy=0; // Recomputed from live depots and flak trucks each simulation step.
    int seats()const{return transportSeats(k);}
    int tideReady=0;
    int slowedUntil=0;
    std::deque<int> fabrication;
    float fabricating=0;
    bool cohesion=false;
    BattalionDuty duty{};
    int droneLimit()const{return k==Kraken?4:k==Swarm?12:k==Sweeper?1:0;}
    void commend(int amount=1){
        if(!trainedUnit(k))return;
        merit=min(18,merit+amount);
        if(merit==18&&!callSign)callSign=id;
    }
    float protection()const{return (merit>=6?.90f:1.f)* (stance==Stance::Defense?.9f:1.f)*(cohesion?.94f:1.f);}
    int upkeep()const{
        return !experimental?drain(k):k==Factory?drain(k)+conversionPower:prototypePower(k);
    }
    const Spec& type()const{
        if(experimental&&k!=Factory)return prototype(k);
        return tier>1&&tier<=3&&trainedUnit(k)?mobileSpecs[tier-2][k]:spec[k];
    }
    bool up()const{return hp>0&&progress>=1&&!carrier;}
    bool screens(int owner,V point,int now)const{
        if(k!=Jammer||side!=owner||!up()||disabledUntil>now)return false;
        const float r=jammerRadius(level());
        return sq(point-p)<r*r;
    }
    bool mobile()const{return trainedUnit(k)||(k==HQ&&!fixed);}
    bool canShare()const{return !experimental&&(k==Factory||k==Yard||k==Field);}
    int level()const{return tier;}
    bool upgradeable()const{return trainedUnit(k)||(k>=HQ&&k<=ShieldHub);}
    int upgradeCost()const;
    int output()const{return supply(k)+(k==HQ?3:k==Power?6:0)*(level()-1);}
    int extraction()const{return k==Mine?(wet?3:2)*(1+level()):0;}
    float shieldLimit()const{return experimental&&k==Tank?620.f:shieldMax(k)*(1+(k==ShieldPack?.2f:.5f)*(level()-1));}
    float shieldReach()const{return experimental&&k==Tank?10.f:shieldRadius(k)+(k==ShieldHub?3.f:k==ShieldPack?1.f:0.f)*(level()-1);}
    float serviceRadius()const{return repairRadius(k)+(k==Depot||k==Field?2.f*(level()-1):0);}
    float serviceRate()const{return 19.f+(k==Leviathan?0.f:7.f*(level()-1));}
    float workRate()const{return k==Engineer?(1+.12f*(level()-1)):1.f;}
    bool setStance(Stance next){
        if(!mobile()||(next==Stance::Attack&&!type().damage))return false;
        stance=next;
        return true;
    }
    bool builds()const{return k==Engineer||(k==HQ&&!fixed);}
    bool hasBuildOrders()const{return (builds()||fixed)&&!orders.empty();}
    bool pendingSite()const{return hasBuildOrders()&&orders.front().planned!=MeshCount;}
    Kind model()const{return appearance(k,shore,fixed);}
    const char* title()const{
        if(experimental)return k==Factory?"Experimental factory":prototype(k).name;
        if(k==Turret&&tier>1){
            if(wet)return tier==2?"Medium torpedo buoy":"Heavy torpedo buoy";
            return tier==2?"Medium turret":"Heavy turret";
        }
        return titleOf(model());
    }
    bool plane()const{return type().domain==Air;}
    bool active()const{return hp>0&&!carrier;}
    bool inbound()const{return !orders.empty()&&orders.front().landing;}
    bool boarding()const{return !orders.empty()&&orders.front().pickup;}
    bool waits(const Navigation& area)const{return type().domain==Land&&!orders.empty()&&!boarding()&&!area.sameLand(p,orders.front().p);}
};
inline constexpr float relocateRange=16.f;
int relocateCost(const Entity& unit);
inline constexpr int nukeCost=5000,nukePower=24;
inline constexpr float nukeSeconds=120,nukeWarning=12,nukeRadius=15;
enum class NukeStage {Idle,Pending,Building,Ready,Incoming};
struct Nuke {
    NukeStage stage=NukeStage::Idle;
    int core=0;
    float remaining=0; // Work seconds when building, match seconds after launch.
    bool paused=false;
    V target{};
};
inline constexpr int falloutSeconds=45,falloutDps=10,orbitalRepairRate=18,satelliteTier=2;
enum class Satellite {Recon,Repair};
struct SatelliteSpec {
    const char* name;
    int cost,power,seconds,cooldown;
    float radius;
};
inline constexpr std::array<SatelliteSpec,2> satelliteSpecs{{
    {"Recon",250,6,20,60,32.f},
    {"Repair",400,8,15,75,18.f}
}};
// Absolute simulation ticks. Both clocks start when the pass is called.
struct Pass {V p;int until=0,ready=0;};
inline constexpr float barrageRadius=12;
inline constexpr int barrageDelay=3*ticksPerSecond;
struct Barrage {V p;int source,side,until;};
struct Fallout {V p;int until;int side=-1;};
inline constexpr int pulseLimit=48,pulseCost=40;
inline constexpr float pulseSeconds=3,pulseRadius=3.5f,pulseDamage=90;
struct PulseTile {V p;int side;bool water;bool stasis=false;};
struct Stocks {int pulse=0,stasis=0;};
inline const char* pulseName(bool water){return water?"Echo mine":"Pulse mine";}
inline constexpr int resourceCap=99,salvageBatch=10,biomassCost=4,boostDuration=30*ticksPerSecond;
inline constexpr float biomassRate=1.25f;
inline constexpr int rareCap=30,rareInterval=45*ticksPerSecond;
struct RareSpec {const char* name;int cost;const char* effect;};
// The index plus one is the minimum active Tech Core tier.
inline constexpr std::array<RareSpec,3> rareSpecs{{
    {"Sensors",4,"+20% radar and sonar range"},
    {"Orbital",6,"-20% satellite cooldown"},
    {"Weapons",8,"-20% experimental reload time"}
}};
inline int crystalCost(const Entity& e){
    if(!e.upgradeable()||e.tier>=3)return 0;
    return (trainedUnit(e.k)&&!flagship(e.k)?2:5)*e.tier;
}
void updateResources(Game& game);
struct Side {
    float metal=520,income=0,think=0;
    double points=500;
    int cap=0,load=0,reserved=0,units=0,held=0,turn=0;
    int trees=0,rocks=0;
    int crystals=5,biomass=0;
    int rareEarths=0,rareTicks=0;
    int rareMines=0; // Derived from active extractors at each economy update.
    std::array<bool,rareSpecs.size()> research{};
    int collectRare(int amount){
        int gained=min(amount,rareCap-rareEarths);
        rareEarths+=gained;
        if(rareEarths==rareCap)rareTicks=0;
        return gained;
    }
    int crystalTicks=0,biomassTicks=0; // Fractional income, saved between ticks.
    int boostTicks=0;
    bool boosting=false;
    int completedUpgrades=0;
    int captures=0,hillTicks=0,outpostTicks=0,bonusTicks=0;
    vector<int> byOutpost;
    int pointsPerSecond()const{return held==int(byOutpost.size())?2*held:held;}
    int recovered()const{return trees+2*rocks;}
    bool core=false;
    bool advancedPower=false;
    int coreTier=0,hqTier=0;
    bool labReady()const{return advancedPower&&coreTier==3&&hqTier==3;}
    bool powerWait=false;
    Nuke nuke;
    std::array<Pass,satelliteSpecs.size()> satellites{};
    int freePower()const{return cap-load-reserved;}
};
struct Beacon {
    V p;
    int owner=-1;
    bool contested=false;
    float claim=0;
    std::array<int,maxSides> weight{};
    int balance()const{return weight[0]-weight[1];}
    bool scoring()const{
        if(owner<0)return false;
        for(int s=0;s<maxSides;++s)if(s!=owner&&weight[s]&&weight[s]>=weight[owner])return false;
        return true;
    }
    int claimant=-1;
    static constexpr float radius=9;
};
struct Effect {
    V a,b;
    float y1,y2,time,ttl;
    int side;
    bool burst;
    bool nuclear=false;
    // Interpolate visuals between 20 Hz simulation steps, including at pause.
    float age(float partial)const{return clamp(1-(time-partial)/ttl,0.f,1.f);}
};
struct Prop {Kind k;V p;float size,yaw;};
struct Cover {
    unsigned short trees=0,rocks=0;
    bool spent=false,cleared=false;
    unsigned short craters=0;
};
struct Pickup {V p;int amount;float until;int crystals=0,biomass=0,rareEarths=0;};
struct BatchResult {int added=0;string error;};
struct UpgradeBatch {
    int count=0,cost=0; // New upgrades only, excluding orders already pending.
    int crystals=0;
    int pending=0; // Total still waiting for this type.
    int sites=0;
};
struct Wave {
    struct Slot {int producer,index,member=0;};
    int id=0,total=0,ready=0;
    Order order;
    V stage;
    vector<Slot> slots;
};
constexpr float dt=1.f/ticksPerSecond;
constexpr float reactorReach=14.f;
inline const char* modeName(MatchMode mode){
    switch(mode){
    case MatchMode::Blitz:return "Blitz";
    case MatchMode::Flags:return "Capture the Flag";
    case MatchMode::Hill:return "King of the Hill";
    case MatchMode::Siege:return "HQ Siege";
    case MatchMode::Frontier:return "Frontier";
    default:return "Classic";
    }
}
struct Flag {
    V home{},p{};
    int carrier=0,returnTick=0;
    bool dropped=false;
    void reset(){p=home;carrier=returnTick=0;dropped=false;}
    static constexpr float radius=4.5f;
};
inline bool runner(const Entity& e){
    return e.up()&&trainedUnit(e.k)&&!e.plane()&&e.type().domain!=Sea;
}
struct BattleEstimate {
    int chance=-1,able=0,nearby=0,addId=0,improved=0;
    Kind extra=MeshCount;
};
float strikeDamage(const Entity& source,const Entity& target);
float salvoScale(Kind k,TargetClass target,bool surface);
enum class Difficulty {Easy,Medium,Hard};
inline const char* levelName(Difficulty d){
    return d==Difficulty::Easy?"Easy":d==Difficulty::Hard?"Hard":"Medium";
}
vector<Kind> openingPlan(const OpeningProfile& profile,bool followedByLayout=false);
bool learnOpening(OpeningProfile& profile,const vector<Kind>& example);
struct OpeningRun {
    vector<Kind> plan;
    vector<PlannedSite> base;
    OpeningHabits habits;
    int layoutAt=0,trained=0,upgraded=0;
    bool stopped=false;
    bool wantLayout=false;
    bool active=false,complete=false,used=false;
    int done=0;
    string status;
    V home{};
};
OpeningRun prepareOpening(const OpeningProfile& profile,const vector<PlannedSite>& base);
struct OpeningChoice {
    int id;
    Kind kind;
    int count;
    bool wet=false;
};
struct OpeningLesson {
    vector<std::pair<int,Kind>> training;
    vector<TierGoal> tiers;
    int next=0,stance=-1,rally=0;
};
// Counters remain private to the simulation until a match is over.
struct CombatEconomy {
    int kills=0,destroyedValue=0,bounty=0,salvage=0,xp=0,flagships=0,veterans=0,upgraded=0;
    bool partial=false;
    bool valid()const{
        for(int n:{kills,destroyedValue,bounty,salvage,xp,flagships,veterans,upgraded})
            if(n<0||n>100000000)return false;
        return xp<=1000&&flagships<=kills&&veterans<=kills&&upgraded<=kills;
    }
};
struct Bounty {int metal=0,xp=0;};
struct CombatNotice {V p;Bounty earned;float until;};
struct ArmyRecord {
    CombatEconomy combat;
    std::array<int,MeshCount> trained{},lost{},defeats{},captures{};
    int landings=0;
    bool includesSpecialists()const{
        for(int i=Vanguard;i<MeshCount;++i)if(trained[i]||lost[i]||defeats[i]||captures[i])return true;
        return false;
    }
};
struct Orbit {
    static constexpr int first=90*ticksPerSecond,cycle=120*ticksPerSecond,window=45*ticksPerSecond,goal=12*ticksPerSecond;
    int link=-1,progress=0,owner=-1;
    std::array<int,maxSides> won{};
    bool science=false;
    int phase(int now)const{return now<first?now-first:(now-first)%cycle;}
    bool active(int now)const{return phase(now)>=0&&phase(now)<window;}
    int site(const Game& g)const;
    void step(Game& g);
};
inline constexpr int tideCycle=40*ticksPerSecond,tideDuration=8*ticksPerSecond;
inline constexpr float tideRadius=12;
inline bool surging(const Entity& e,int now){
    return e.k==Sub&&e.up()&&e.tideReady-now>tideCycle-tideDuration;
}
struct Officer {
    std::array<Battalion,10> battalions{};
    int formation=0;
    bool economy=false,repairs=false;
    std::array<std::array<int,MeshCount>,10> wanted{};
    vector<std::pair<int,int>> arrivals;
};
struct Game {
    Recovery recovery{};
    FieldState field{};
    bool hasLiving()const{return !field.spans.empty()||!field.flames.empty()||!field.scars.empty();}
    void specialists();
    bool evacuate(Entity& plane);
    void damageFrom(Entity& attacker,Entity& victim,float damage);
    void formations();
    bool falseContact(const Entity& ghost,int viewer,V& p)const;
    void veteranFinish();
    Officer officer{};
    bool hasBattalions()const;
    int battalionReserve()const;
    bool deployBattalion(int slot,const BattalionPlan& plan,const vector<int>& members);
    void dismissBattalion(int slot);
    void drillBattalions();
    void reinforceBattalions();
    void muster(Entity& recruit,int slot);
    SpaceLayer space{};
    bool surge(Entity& e);
    bool inSurge(const Entity& e)const;
    Orbit orbit{};
    std::array<ArmyRecord,maxSides> armies{};
    bool completeRecords=true;
    CareerMatch career{};
    int relay=-1; // Optional campaign bonus beacon, visible to all sides.
    Voyage voyage;
    Convoy convoy;
    // Team totals include autonomous wings. Keep personal production separate.
    std::array<int,MeshCount> playerTraining{};
    BotStyle botStyle;
    std::array<ReconMemory,maxSides> recon{};
    OpeningRun opener;
    bool openingLayoutSent=false;
    vector<OpeningChoice> observed;
    OpeningLesson lesson;
    bool teaching()const{return !practice&&!privateDuel&&!bots[0]&&time<=300;}
    bool saveOpening(OpeningProfile& profile,bool automatic)const;
    void recordTier(const Entity& e);
    void recordRally(int beacon);
    void rallyRecruit(Entity& e);
    void beginOpening(const OpeningProfile& profile,const vector<PlannedSite>& base={});
    void stopOpening();
    void runOpening();
    void observeOpening(const Entity& e);
    vector<Kind> openingExample()const;
    Navigation nav;
    Difficulty difficulty=Difficulty::Medium;
    V harbor[maxSides];
    int players=2;
    bool teams=false,allyAuto=true,eight=false;
    Directives directives{};
    Pact pact{};
    bool hasDiplomacy()const{return pact.side!=0;}
    bool ceasefire(int a,int b)const{
        return pact.active(ticks)&&((a==0&&b==pact.side)||(b==0&&a==pact.side));
    }
    int teamSize()const{return teams?(eight?8:4)/players:1;}
    int lineup()const{return eight?(teams?(players==2?4:5):6):teams?3:players-2;}
    void lineup(int index){
        eight=index>=4&&nav.colossal;
        teams=index>=3&&index<6;
        players=index<3?index+2:index==5?4:index==6?8:2;
    }
    int drawCode()const{return players>4?maxSides:4;}
    // Four outside seats retain their classic indices. Group allied starts
    // on one coast for 4v4 and in adjacent pairs for four teams.
    int seat(int side,int wing=0)const{
        if(!wing)return side;
        if(players==4){
            constexpr int partner[]={4,7,6,5};
            return partner[side];
        }
        if(wing==1)return 3-side;
        return side?9-wing:2+wing;
    }
    void supportWing(int side,int wing=1);
    int seamsPerSide=0;
    MatchMode mode=MatchMode::Classic;
    MatchRules rules=defaultMatches()[0];
    bool blitz()const{return mode==MatchMode::Blitz;}
    void load(MapId map){nav.load(map);reset(mode);}
    // Completing a job may append a unit while its producer is still in use.
    std::deque<Entity> all;
    vector<Order> buildReserve; // Player's unassigned automatic jobs survive the loss of their builder.
    void stopBuildRecovery();
    bool takeWaitingSite(Entity& worker,V point);
    Neighborhood nearby;
    vector<Beacon> beacons;
    std::array<Flag,2> flags;
    vector<V> seams;
    vector<V> rareSeams;
    void markRareDeposits();
    bool rareEnabled()const{return combatRewards&&!practice&&!privateDuel;}
    bool rareDeposit(V p)const;
    bool rareExtractor(const Entity& e)const;
    int rareSources(int side)const{return rareEnabled()?team[side].rareMines:0;}
    int rareSalvage(int side,const Wreck& wreck)const;
    string researchRare(int side,int index,bool commit);
    int passCooldown(int side,Satellite kind)const{
        int seconds=satelliteSpecs[int(kind)].cooldown;
        return team[side].research[1]?seconds*4/5:seconds;
    }
    float reloadDelay(const Entity& e)const{
        return e.type().delay*(e.experimental&&team[e.side].research[2]?.8f:1.f)*(e.suppliedBy?.85f:1.f);
    }
    vector<Effect> fx;
    vector<Fallout> fallout;
    vector<Barrage> barrages;
    vector<PulseTile> pulses;
    std::array<Stocks,maxSides> stocks{};
    string fabricate(Entity& site,int recipe);
    void workShop(Entity& site);
    int housed(const Entity& depot)const;
    int shelter(Entity& depot,bool release);
    int placeField(Entity& worker,V center,int count,bool stasis);
    vector<Prop> scenery;
    vector<Cover> cover;
    vector<int> unseenClearings;
    vector<Pickup> pickups;
    vector<Wave> waves;
    int nextWave=0,dispatched=0,sent=0;
    int sharedOrders=0,blockedSites=0;
    Side team[maxSides];
    int serial=0,winner=-1,ticks=0,nextTicket=0;
    int frontierLeader=-1,leadTick=-1,clinchedTick=-1;
    vector<std::array<int,maxSides>> frontierHistory;
    float time=0;
    bool stationary=false,practice=false,privateDuel=false;
    bool bots[maxSides]={false,true,true,true,true,true,true,true};
    string result;
    Game(){reset(false);}
    void reset(bool fast){reset(fast?MatchMode::Blitz:MatchMode::Classic);}
    MatchMode mapMode(MatchMode choice)const{
        return nav.frontier()?MatchMode::Frontier:(choice==MatchMode::Frontier?MatchMode::Classic:choice);
    }
    void reset(MatchMode choice);
    void reset(MatchMode choice,const MatchRules& settings);
    // Private slots list lead HQs first, then the second HQ of each pair.
    int humanSeats=0;
    std::array<bool,maxSides> offlineBots{};
    bool humanWing(int side,int wing)const{
        return privateDuel&&(humanSeats&(1<<(wing*players+side)));
    }
    void configureDuel(int humans=3);
    int rivalPressure(const Beacon& b,int side)const;
    void updateFlags();
    void resetTerrain();
    void clearGround(const Entity& e);
    bool shelter(V p,Kind prop,bool preview=false)const;
    void revealGround();
    Entity* get(int id){
        if(!id)return nullptr;
        for(auto& e:all)if(e.id==id&&e.hp>0)return &e;
        return nullptr;
    }
    Entity* find(int side,Kind k,bool ready=true){
        for(auto& e:all)if(e.side==side&&e.k==k&&e.hp>0&&(!ready||e.up()))return &e;
        return nullptr;
    }
    Entity& add(int side,Kind k,V p);
    bool producing(const Entity& e)const{return e.job==Job::Running&&e.up();}
    string convertFactory(Entity& e,bool commit);
    string upgradeBlock(const Entity& e)const;
    string upgrade(Entity& e,bool fromProfile=false);
    UpgradeBatch upgradeGroup(const Entity& selected,bool commit);
    int cancelUpgrades(const Entity& selected);
    string nukeBlock(const Entity& core)const;
    string buildNuke(Entity& core);
    string launchNuke(Entity& core,V target);
    string cancelNuke(Entity& core);
    string satelliteBlock(int side,Satellite kind,bool prepaid=false)const;
    string callSatellite(int side,Satellite kind,V p,bool prepaid=false);
    float trainingRate(const Entity& e)const;
    float queueSeconds(const Entity& e,int count=30)const;
    float mineBonus(int s,bool wet)const{
        return 1+.05f*career.tech(s,Industry)+(wet?.05f*career.tech(s,Maritime):0);
    }
    float serviceRate(const Entity& e)const{return e.serviceRate()*(e.formation==CarrierGroup?1.5f:1.f)*(1+.10f*career.tech(e.side,Fortification));}
    float buildRate(int s)const{return rate()*(1+.25f*max(0,team[s].coreTier-1))*(1+.08f*career.tech(s,Industry));}
    void schedule();
    void economy();
    void scan();
    float radarReach(int tier,int side=0)const{
        return radarRadius(tier)*(team[side].research[0]?1.2f:1.f)*(career.sky(ticks,nav.seed)==2?.9f:1.f);
    }
    float sonarReach(int tier,int side=0)const{return sonarRadius(tier)*(team[side].research[0]?1.2f:1.f);}
    int seen(const Entity& e,int side)const{return players==2?e.sight:e.contacts[side];}
    void score();
    void step();
    void bot(int s);
    void industry(Entity& e);
    void fight(Entity& e);
    void walk(Entity& e);
    void shuttle(Entity& e);
    int cargoCount(const Entity& ferry,bool includeInbound=false)const;
    string board(Entity& unit,Entity& ferry);
    string deliver(Entity& ferry,V target,int beacon=-1);
    void cancelLift(Entity& ferry);
    void steer(Entity& e,V p,float stop);
    bool idle(const Entity& e)const;
    Entity* following(const Entity& unit);
    bool followLoop(Entity& leader,const vector<int>& ids);
    BatchResult followGroup(int side,int leaderId,const vector<int>& ids);
    string pairUnits(Entity& lead,Entity& escort);
    void unpair(Entity& e);
    int deckCount(const Entity& ship,bool inbound=false)const;
    string land(Entity& plane,Entity& ship);
    vector<int> launch(Entity& ship,Kind filter=MeshCount);
    Access access(Kind k,V from,V target,float radius=0,V* destination=nullptr)const;
    bool command(Entity& e,V p,bool append=false,int focus=0,bool patrol=false,int beacon=-1);
    bool guardLine(Entity& e,V start,V end,bool append);
    string place(Entity& eng,Kind k,V& p,bool commit,bool append=false,bool automatic=false);
    string relocate(Entity& unit,V& p,bool commit);
    bool waterTile(V p)const{return nav.depth[nav.cell(p)]<0;}
    int pulseCount(int side)const;
    bool retirePulse(int side,V p);
    string placePulse(Entity& worker,V p,bool commit,bool append=false);
    string checkSite(const Entity& eng,Kind k,V& p,bool planning=false)const;
    string stamp(Entity& eng,const vector<PlannedSite>& sites,bool commit,bool automatic=false,bool fromProfile=false,bool solo=false);
    void cancelSite(Entity& site);
    Entity* siteBuilder(const Entity& site);
    Entity* idleEngineer(const Entity& site,bool automatic=false);
    Entity* resumeSite(Entity& site,bool automatic=false);
    string canEnqueue(const Entity& f,Kind k);
    string enqueue(Entity& f,Kind k,bool fromProfile=false,bool loaded=false,const Cargo& cargo={});
    BatchResult enqueueBatch(const vector<int>& ids,Kind k,int count,bool loaded=false,const Cargo& cargo={});
    void cancel(Entity& f);
    void hit(Entity& target,float damage,int source=-1);
    bool combatRewards=true;
    vector<CombatNotice> combatNotices;
    int rewardPercent(int side,int enemy)const;
    int scrapValue(const Entity& worker,const Wreck& wreck)const;
    Bounty bountyFor(int side,const Entity& victim)const;
    void awardKill(int side,const Entity& victim,const Entity* transportLoss=nullptr);
    Entity* protector(const Entity& target);
    TargetClass targetClass(const Entity& e)const;
    bool canHit(const Entity& a,const Entity& b) const;
    string counters(const Entity& target)const;
    BattleEstimate estimate(const vector<int>& selected,const Entity& enemy)const;
    float rate()const{return rules.pace/100.f;}
    static constexpr float opening=defaultMatches()[int(MatchMode::Classic)].recovery*60.f;
    static constexpr float frontierLimit=defaultMatches()[int(MatchMode::Frontier)].minutes*60.f;
    float limitSeconds()const{return rules.minutes*60.f;}
    float recoveryLimit()const{return vulnerableHQ(mode)?rules.recovery*60.f:limitSeconds();}
    bool timed()const{return rules.minutes>0;}
    bool timeUp()const{return timed()&&time>=limitSeconds();}
    float drainRate()const{return blitz()||time<recoveryLimit()?.15f:1.f;}
    void finish(int side,const string& why){winner=side;result=why;}
private:
    string checkFootprint(int side,Kind k,V& p,bool planning,const Entity* moving=nullptr)const;
    void updateNukes();
    void updateAreas();
    void updatePulses();
    bool reconCovers(int side,V point)const;
    void shareProduction();
    void shareConstruction();
    void saveBuildOrders(Entity& worker);
    void dispatchBuildReserve();
    void assignBuildReserve(Entity& worker);
    bool stageUnit(const Entity& producer,Entity& child);
    void updateWaves();
    Entity& addAt(int side,Kind k,V p);
    Entity& startSite(const Entity& eng,Kind k,V p,bool fromProfile=false);
    bool fundSite(Entity& builder);
};
}
