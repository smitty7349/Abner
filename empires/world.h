#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
namespace empire {
// Fixed stride keeps tile IDs local to a world and allows games of different sizes in memory.
constexpr int Cols=96, Rows=61, N=Cols*Rows, Players=4, Limit=120;
constexpr int MapSizes=5;
constexpr int widths[MapSizes]={19,31,47,72,Cols}, heights[MapSizes]={13,21,31,45,Rows};
constexpr const char* sizes[]={"Classic","Large","Vast","Grand","Epic"};
constexpr int starts[]={3*Cols+3,9*Cols+3,9*Cols+15,3*Cols+15};
constexpr unsigned colors[]={0x54e4dd,0xffbf57,0xff7868,0xb6a4ff};
constexpr const char* nations[]={"Tideborn","Verdant","Dominion","Meridian"};
constexpr const char* terrainNames[]={"Grassland","Forest","Highlands","Dunes","Coast","Tundra","Ocean"};
constexpr int DuneGold=5, DuneOasis=6;
constexpr const char* resourceNames[]={"","Grain","Iron","Relics","Rare earths","Gold","Oasis"};
enum Project { Idle, Farm, Mill, Market, School, Fort, Temple, House, Harbor, Grid, Army, Station, Moon, Colony, Scouts, Rangers, Tanks, Guns, Workers, Settlers, WarCollege, Bank, Factory, Shelter, WeatherNet,
    Garden, ExchangeHall, University, Institute, Bastion, Citadel, Cathedral, Monument,
    DeepHarbor, NavalStation, Barracks, Garrison, ClimateLab, Airstrip, Airbase, AirCommand, PatrolBoat, Fighters, Bombers,
    Spears, Horsemen, ShieldGuards, Rams, Marines, Engineers, Rifles, AntiTanks, MobileFlak, Cars, Supplies, Paratroops, Rockets, Radars, Walkers,
    Galley,Transport,Frigate,Privateer,Tender,Destroyer,Submarine,Cruiser,Battleship,Carrier,Minelayer,
    Spotter,Airlift,TorpedoBomber,Gunship,Electronic,Interceptor, Projects };
constexpr bool isShip(int p){return p==PatrolBoat||(p>=Galley&&p<=Minelayer);}
constexpr bool isAir(int p){return p==Fighters||p==Bombers||(p>=Spotter&&p<=Interceptor);}
constexpr int shipSpeed(int p){
    return p==PatrolBoat?5:p==Destroyer||p==Privateer?6:p==Frigate||p==Tender||p==Carrier||p==Battleship?3:4;
}
constexpr int hullMax(int p){
    return p==Battleship||p==Carrier?5:p==Galley||p==Privateer||p==Transport||p==Submarine||p==Tender||p==Minelayer?2:3;
}
constexpr int buildingLines[][3]={
    {Farm,House,Garden}, {Mill,Factory,Grid}, {Market,Bank,ExchangeHall},
    {School,University,Institute}, {Fort,Bastion,Citadel}, {Temple,Cathedral,Monument},
    {Harbor,DeepHarbor,NavalStation}, {Barracks,Garrison,WarCollege}, {Shelter,WeatherNet,ClimateLab},
    {Airstrip,Airbase,AirCommand}
};
constexpr int projectPrerequisite(int p){
    if(p==Spears||p==Horsemen||p==ShieldGuards||p==Marines)return Barracks;
    if(p==Rams||p==Engineers||p==Rifles||p==AntiTanks||p==MobileFlak)return Garrison;
    if(p==Radars||p==Rockets||p==Supplies)return Factory;
    if(p==Cars)return Mill;
    if(p==Walkers||p==Paratroops)return WarCollege;
    if(p==Galley)return Harbor;
    if(p>=Transport&&p<=Tender)return DeepHarbor;
    if(isShip(p))return NavalStation;
    if(p==Spotter)return Airstrip;
    if(p==Electronic||p==Interceptor)return AirCommand;
    if(isAir(p))return Airbase;
    if(p==Fighters||p==Bombers)return Airbase;
    for(auto& line:buildingLines)for(int k=1;k<3;++k)if(line[k]==p)return line[k-1];
    return Idle;
}
constexpr uint64_t buildingBit(int p){return p>=0&&p<64?uint64_t{1}<<p:uint64_t{1}<<63;}
enum Tech { Irrigation, Tools, Writing, Sailing, Steel, Philosophy, Banking, Electricity, Engines, Computing, Rocketry, Fusion, Stars, TechCount };
enum Action { Claim, Settle, March, Assault, Delegate, Muster, Festival, Build, Research, Trade, Peace, Aid, Sanction, Spy, Sabotage, Government, Belief, Taxes, Rally, Survey, Convert, Rush, Repair, Workforce, MoveWorker, Improve, AdvanceLine,
    MarchReserve, AdvanceReserve, AssaultReserve, DelegateReserve, MarchOne, AssaultOne, DelegateOne, Pave, BuyLand, InfluenceLand, MoveSettler, Assist, Special, SendFood, DeclareWar, OpenBorders, DeclineOffer };
inline bool reserveOrder(Action a){return a==MarchReserve||a==AdvanceReserve||a==AssaultReserve||a==DelegateReserve;}
inline bool singleOrder(Action a){return a==Claim||a==MarchOne||a==AssaultOne||a==DelegateOne;}
inline Action baseOrder(Action a){
    switch(a){
    case MarchReserve:case MarchOne:return March;
    case AdvanceReserve:case Claim:return AdvanceLine;
    case AssaultReserve:case AssaultOne:return Assault;
    case DelegateReserve:case DelegateOne:return Delegate;
    default:return a;
    }
}
// Movement is paid by the units taking part. AdvanceLine also buys land.
inline bool usesCivicOrder(Action request){
    switch(baseOrder(request)){
    case DeclineOffer:case Research:case Build:case March:case MoveWorker:case Pave:case MoveSettler:case Improve:case Assist:case Special:
    case Assault:case Delegate:case Rally:return false;
    default:return true;
    }
}
enum Unit { Infantry, Scout, Ranger, Tank, Gun, Spear,Cavalry,ShieldGuard,Ram,Marine,Engineer,Rifle,AntiTank,Flak,Car,Supply,Airborne,Rocket,Radar,Walker, Worker, Settler, Units };
constexpr bool footUnit(int k){
    return k==Infantry||k==Scout||k==Ranger||k==Spear||k==ShieldGuard||k==Marine||k==Engineer||k==Rifle||k==Airborne;
}
constexpr bool targetedSkill(int k){
    return k==Ranger||k==Gun||k==Engineer||k==Car||k==Supply||k==Rocket||k==Radar;
}
constexpr bool passiveSkill(int k){
    return k==Cavalry||k==Ram||k==Marine||k==Flak||k==Airborne||k==Walker;
}
constexpr int supplyCost(int k){
    return k==Walker?5:k==Tank||k==Rocket?3:footUnit(k)?1:2;
}
constexpr const char* unitNames[]={"Infantry","Scouts","Archers","Tanks","Artillery","Spearmen","Cavalry","Shield guard","Battering ram","Marines","Combat engineers","Riflemen","Anti-tank gun","Mobile flak","Armored car","Supply column","Airborne infantry","Rocket battery","Mobile radar","Siege walker","Workers","Settlers"};
constexpr const char* singleNames[]={"Infantry","Scout","Archer","Tank","Artillery","Spearmen","Cavalry","Shield guard","Battering ram","Marines","Combat engineers","Riflemen","Anti-tank gun","Mobile flak","Armored car","Supply column","Airborne infantry","Rocket battery","Mobile radar","Siege walker","Worker","Settler"};
// Open-ground ratings before matchups, terrain and command bonuses.
constexpr int unitAttack[]={3,3,4,8,4,3,5,2,1,4,2,5,3,2,4,1,4,3,1,9,0,0};
constexpr int unitDefense[]={4,2,3,6,2,4,3,5,1,4,3,4,3,3,3,2,3,2,3,6,0,0};
constexpr int training[]={Army,Scouts,Rangers,Tanks,Guns,Spears,Horsemen,ShieldGuards,Rams,Marines,Engineers,Rifles,AntiTanks,MobileFlak,Cars,Supplies,Paratroops,Rockets,Radars,Walkers,Workers,Settlers};
constexpr const char* skills[]={"Entrench","Recon","Forage","Screen","Bombard","Brace","Charge","Shield wall","Breach","Beachhead","Clear / Trail","Overwatch","Dig in","Air cover","Cut road","Resupply","Airdrop","Salvo","Link radar","Heavy breach"};
constexpr const char* skillHelp[]={
    "Dig in for +2 defense per infantry here, up to +10 until your next turn.",
    "Reveal all tiles within 5 hexes until your turn ends.",
    "Fire at range 2, or 3 with Steel. Shift+Q for 2 food per archer on grass, forest or coast.",
    "Give adjacent friendly armies +3 defense per tank, up to +10 until your next turn.",
    "Shell without moving. Range 3, 4 with Engines, 5 with Computing. Leave one defender.",
    "Brace against a cavalry charge until used or your next turn. +3 defense.",
    "March two extra steps. Attack bows and guns on open terrain for +2 automatically.",
    "Stop one archer casualty before your next turn.",
    "Attack a city with an escort to ignore up to 4 wall defense automatically.",
    "Gain +2 defense automatically on landing from a troop transport.",
    "Clear a raid on a nearby road or fishery, or cut a temporary trail through rough terrain.",
    "Prepare +3 defense against the next ground assault.",
    "Cancel the armor advantage and gain +4 against the next armored attack.",
    "Automatically protects this tile and neighbors against one hostile flight.",
    "Raid an adjacent hostile road for one turn. See farther on roads.",
    "Grant a nearby army two extra steps from a connected friendly road.",
    "Use an Air transport to drop on an empty, visible tile within four hexes.",
    "Strike at range 4-6 with splash to two neighbors. Cool down for one turn.",
    "Add two hexes to a nearby fighter or flak reaction.",
    "Attack with an escort to bypass 6 wall defense. Vulnerable to anti-tank guns."
};
enum Improvement { NoWork, Crops, Quarry, Sawmill, Road, Fishery, TradingPost, SolarFarm, ImprovementCount };
constexpr const char* workNames[ImprovementCount]={"Open land","Farm","Mine","Sawmill","Road","Fishery","Trading post","Solar farm"};
constexpr const char* benefits[ImprovementCount]={"","+2 food for the assigned city","+2 ore per turn","+2 work for the assigned city","+2 credits. Linked roads and city entrances cost half a step","+2 food for the coastal district",
    "+2 credits and +1 per trade route (up to +4 total)","+3 work for the assigned city"};
// Keep historical result IDs stable. Only the entries in victoryPaths can win.
enum Ending { Domination, Wealth, Science, Culture, Council, Space, Legacy, Draw, Elimination };
constexpr std::array<int,5> victoryPaths{Domination,Wealth,Culture,Council,Space};
constexpr const char* wins[]={"Dominion","Prosperity","Discovery","Influence","Concord","Starfarer","Legacy","Draw","Last human empire fell"};
struct Tile {
    int terrain=0,resource=0,owner=-1,army=0,pop=0; // pop > 0 is a city
    bool cultural=false; // Acquired by influence and still held by the same owner.
    bool governor=false;
    int jobs=0,mined=0;
    // Infantry fill the remaining military ranks. Civilians never count as guards.
    std::array<int,Worker-1> specialists{}; // Scout through Walker
    // Military academy training follows its soldiers through mixed formations.
    std::array<int,Worker> graduates{},movedGrads{};
    int workers=0,improvement=NoWork,ready=-1; // recent deployment for the owner's next turn
    // Only the active nation has turn marks. Held units can receive manual orders.
    std::array<int,Units> moved{},held{};
    int settlers=0,district=-1,guard=0,fortified=0,exploring=0;
    bool autoWorkers=false;
    // Worker slots in order of movement state: moved, held, ready.
    std::array<int,6> builds{};
    int camp=-1; // Military presence on neutral ground, independent of title.
    int side()const{return camp>=0?camp:owner;}
    bool openLand()const{return owner<0&&!pop&&!army&&!workers&&!settlers&&terrain!=6;}
    bool paved=false; // Road overlay on a farm, mine or sawmill.
    bool road()const{return improvement==Road||paved;}
    uint64_t built=0;
    int ship=-1,hull=0;
    bool sailed=false;
    int vessel=PatrolBoat,mine=-1,mineParent=-1,raid=0,cargoRank=0,cargoTraits=0;
    bool submerged=false;
    std::array<int,Worker> cargo{},cargoGrads{};
    int deckFighters=0,deckTorpedoes=0,usedDeckFighters=0,usedDeckTorpedoes=0;
    bool aaSpent=false,jammed=false;
    int radarBoost=0,surveyed=0,reactions=0,reload=0;
    bool supplied=false,trail=false;
    std::array<int,6> planes{},planesUsed{};
    int fighters=0,bombers=0,fightersUsed=0,bombersUsed=0;
    bool intercepted=false;
    int food=0,works=0,project=0,loyalty=70,name=0,damage=0,veteran=0,traits=0;
    int wallLoss=0; // Spent layers, so finishing an upgrade adds one intact layer.
    bool wallHit=false; // Locks further assaults until the owner's turn ends.
    int warProject=Idle,warWorks=0; // Separate from the saved five-slot queue.
    std::array<int,4> pending{}; // Ordered after project. Idle marks the first free slot.
    // Explorer charts remember blocked land and nearby guards separately per nation.
    int chartBlocks=0,chartGuards=0;
    int seen=0,disaster=0,influence=0,pressure=-1;
    bool has(int p)const{return (built&buildingBit(p))!=0;}
};
inline int wallTier(const Tile& t){
    return t.pop&&t.owner>=0&&t.has(Fort)?1+t.has(Bastion)+t.has(Citadel):0;
}
inline int wallLayers(const Tile& t){return wallTier(t)-t.wallLoss;}
inline bool wallHolds(const Tile& t){return t.wallHit||wallLayers(t)>0;}
inline int hangarCapacity(const Tile& t){return t.has(AirCommand)?2:t.has(Airbase)?1:0;}
inline int aircraft(const Tile& t,int p){
    return p==Fighters?t.fighters:p==Bombers?t.bombers:isAir(p)?t.planes[p-Spotter]:0;
}
inline int flown(const Tile& t,int p){
    return p==Fighters?t.fightersUsed:p==Bombers?t.bombersUsed:isAir(p)?t.planesUsed[p-Spotter]:0;
}
inline int utilityBays(const Tile& t){return t.has(AirCommand)?4:t.has(Airbase)?2:t.has(Airstrip)?1:0;}
struct Nation {
    // The last city can fall long before a different opponent wins the match.
    int lostRound=0,lostTo=-1,lostCity=-1;
    int money=115,ore=16,culture=0,favor=0,research=Irrigation,studied=0,tech=0;
    bool officers=false,mobilized=false;
    int prosperityTurns=0,influenceTurns=0,concordTurns=0,voyage=0;
    int govt=0,faith=0,tax=1,stage=0,era=0,focus=0;
    std::array<int,4> researchQueue{-1,-1,-1,-1}; // Upcoming topics after research. Irrigation is ID zero.
    bool knows(int k)const{return (tech&(1<<k))!=0;}
};
struct Treaty {int trade=0,peace=0,embargo=0,intel=0,opinion=0,offer=0;bool war=false;int warStart=0,open=0;bool brokered=false;}; // offer 1 trade, 2 peace, 3 trade with reciprocal passage
constexpr int truceDelay=3,warFatigue=6,truceOpinion=-10,outrage=-30;
constexpr int grievance(Action a){return a==Sanction?12:a==Sabotage?20:a==Convert?6:22;}
struct World {
    int seed=1,climate=0,players=4,humans=1,difficulty=1,round=1,active=0,ap=4,winner=-1,ending=-1;
    int roundLimit=Limit;
    bool teams=false; // A completed draw uses winner == players, outside the seat range.
    int first=0;
    // Older campaigns used fixed capitals and open diplomatic channels.
    bool uncharted=false;
    std::array<int,Players> origins{},contacts{};
    bool met(int a,int b)const{
        return a>=0&&b>=0&&a<players&&b<players&&(!uncharted||ally(a,b)||(contacts[a]&(1<<b)));
    }
    int seat(int side)const{return (side+players-first)%players;}
    bool human(int side)const{return seat(side)<humans;}
    uint32_t rng=1;
    std::vector<Tile> tiles=std::vector<Tile>(N);
    int cols=widths[0],rows=heights[0];
    int bySize(int classic,int large,int vast)const{
        return cols>=widths[2]?vast:cols==widths[1]?large:classic;
    }
    int bySize(int classic,int large,int vast,int grand,int epic)const{
        return cols==widths[4]?epic:cols==widths[3]?grand:bySize(classic,large,vast);
    }
    bool wraps()const{return cols>=widths[3];}
    int endIndex()const{return rows*Cols;}
    // Preserve the coordinates recorded in older campaign journals.
    int hexNumber(int i)const{return i/Cols*(wraps()?cols:widths[2])+i%Cols+1;}
    int sizeIndex()const{
        for(int i=0;i<MapSizes;++i)if(cols==widths[i])return i;
        return 0;
    }
    int index(int x,int y)const{
        if(y<0||y>=rows)return -1;
        if(x<0||x>=cols){
            if(!wraps())return -1;
            x=(x%cols+cols)%cols;
        }
        return y*Cols+x;
    }
    // Doubled horizontal coordinates account for the half-hex odd-row stagger.
    int deltaX2(int a,int b)const{
        int dx=2*(b%Cols-a%Cols)+(b/Cols&1)-(a/Cols&1);
        if(wraps()){
            if(dx>cols)dx-=2*cols;
            if(dx<-cols)dx+=2*cols;
        }
        return dx;
    }
    int distance(int a,int b)const{
        int dx=deltaX2(a,b),dy=b/Cols-a/Cols;
        if(dx<0)dx=-dx;
        if(dy<0)dy=-dy;
        return dx<dy?dy:(dx+dy)/2;
    }
    std::vector<int> nearTiles(int i)const;
    void layout(int size){cols=widths[size];rows=heights[size];}
    bool inside(int i)const{return i>=0&&i/Cols<rows&&i%Cols<cols;}
    int home(int s)const{
        if(uncharted)return origins[s];
        if(wraps()){
            int y=rows/5;
            return ((s==1||s==2)?rows-1-y:y)*Cols+cols/4+(s>=2?cols/2:0);
        }
        int inset=cols==47?5:cols==31?4:3;
        return ((s==1||s==2)?rows-1-inset:inset)*Cols+(s>=2?cols-1-inset:inset);
    }
    std::array<Nation,4> civ{};
    std::array<std::array<Treaty,4>,4> links{};
    std::array<std::vector<std::string>,4> log{};
    bool ally(int a,int b)const{return a>=0&&b>=0&&(a==b||(teams&&a/2==b/2));}
};
// Per occupied hex, independent of troop count. Never stored in saves.
struct Ground {int attack=0,defense=0,sight=0,food=0,credits=0;};
Ground ground(const Tile&);
// A single formation bonus, independent of stack size and technology.
inline int homePride(const Tile& t){
    return t.army>0&&t.terrain!=6&&t.owner>=0&&t.owner==t.side()?1:0;
}
// Return a copy with the city's starting crew. Keep escorts and their orders.
Tile foundingCrew(const Nation&,Tile);
void sight(World&);
int launchWater(const World&,int city);
std::string sailCheck(const World&,int from,int to);
std::string sail(World&,int from,int to);
void fleetAI(World&);
bool shipVisible(const World&,int side,int tile);
std::string fleetSpecialCheck(const World&,int from,int to,int kind=-1);
std::string fleetSpecial(World&,int from,int to,int kind=-1);
std::string fleetHint(const Tile&);
bool flightReady(const Tile&,int p);
int fireRange(const World&,int side,int kind);
int flightRange(const Tile&,int project);
std::string flightCheck(const World&,int from,int to,int project);
std::string fly(World&,int from,int to,int project);
void airAI(World&);
int workerShore(const World&,int from,int water);
struct Yield {int food=0,work=0,money=0,ore=0,science=0,culture=0;};
// Only service buildings can export yields. Routes never install a tier.
struct TradeService { int first,second,third; int Yield::*yield; int amount; const char* label; };
inline constexpr TradeService services[]={
    {Market,Bank,ExchangeHall,&Yield::money,2,"credits"},
    {School,University,Institute,&Yield::science,2,"science"},
    {Temple,Cathedral,Monument,&Yield::culture,1,"culture"}
};
struct CitySupport {
    std::array<int,PatrolBoat> source;
    CitySupport(){source.fill(-1);}
    int next(const Tile& t,const TradeService& line)const{
        for(int p:{line.first,line.second,line.third})if(!t.has(p))return source[p]>=0?p:Idle;
        return Idle;
    }
};
CitySupport citySupport(const World&,int city);
int projectPopulation(int project);
struct Fight {int from=-1,to=-1,attack=0,defense=0,odds=0,kind=-1;bool reserve=false,one=false;};
struct Item {const char* name;const char* effect;int cost,need;}; // production or research cost, tech prereq (-1 none)
extern const Item projects[Projects],techs[TechCount];
extern const char* governments[4],*beliefs[4];
bool visible(const World&,int side,int tile);
int towns(const World&,int side);
int land(const World&,int side);

std::string cityName(const Tile&);
std::string civilianNames(const Tile&);
Yield output(const World&,int i);
struct RoadAid {int partners=0,food=0,work=0;};
using RoadPlan=std::array<RoadAid,N>;
RoadPlan roadPlan(const World&,int side);
Yield income(const World&,int side);
void generate(World&);
void start(World&,int seed,int climate,int players,int humans,bool teams,int difficulty,int size=0,bool uncharted=false);
int troops(const Tile&,int kind);
int batch(const World&,int side,int kind);
int trainedKind(int project);
inline bool inWarMode(const World& w,const Tile& t){
    return t.pop&&t.owner>=0&&w.civ[t.owner].mobilized;
}
void toggleWarMode(World&);
bool warDefense(const World&,const Tile&);
int activeProject(const World&,const Tile&);
inline int activeWork(const World& w,const Tile& t){return inWarMode(w,t)?t.warWorks:t.works;}
int deploymentShortfall(const World&,int city); // Slots to clear for the active batch, including unfinished orders.
bool deploymentReady(const World&,int city); // Fully trained, possibly waiting for room or repairs.
int queueSize(const Tile&);
int queuedProject(const Tile&,int slot); // Slot zero is the current project.
std::string queueCheck(const World&,int city,int project);
std::string enqueue(World&,int city,int project);
std::string cancelProject(World&,int city,int slot);
bool validProduction(const World&); // Validate an entire loaded campaign before accepting it.
int researchSize(const Nation&);
int queuedTech(const Nation&,int slot); // Slot zero is active. -1 means empty.
std::string queueTechCheck(const World&,int tech);
std::string enqueueTech(World&,int tech);
std::string cancelTech(World&,int slot);
bool validResearch(const Nation&);
int buildsLeft(const Tile&);
int workerCity(const World&,int tile);
int closestCity(const World&,int tile,int side);
std::string toggleWorkers(World&,int tile);
bool allWorkersAuto(const World&,int side);
std::string toggleAllWorkers(World&);
// travel >= 0 means a free intermediate move toward the job at 'to'.
struct WorkerPlan {int city,from,to,project;int travel=-1;};
std::vector<WorkerPlan> workerPlans(const World&);
bool connected(const World&,int from,int to);
int moveRange(const World&,int from,int kind,Action a=March);
bool roadLink(const World&,int i,int j);
struct Routes {
    std::array<int,N> previous{},cost{};
    Routes(const World&,int start,int range,bool worker=false,int stop=-1,bool tour=false);
    std::vector<int> path(int end)const;
};
std::vector<int> marchPath(const World&,int from,int to,int range,bool worker=false);
int roadPrice(const World&,const std::vector<int>&);
int deployable(const Tile&,int kind=-1); // includes units on hold, -1 selects the entire army
int readyCount(const Tile&,int kind=-1); // awaiting orders, excludes holds
bool holdPosition(World&,int tile,int kind=-1);
int sentCount(const Tile&,int kind,Action);
enum Trait { Vanguard=1, Bulwark=2, Medics=4 };
inline constexpr int maxVeteranRank=10;
inline int veteranPercent(int rank){return rank<=3?rank*10:30+2*(rank-3);}
inline int veteranAttack(int rank){return (rank>=5)+(rank>=10);}
inline int veteranDefense(int rank){return (rank>=7)+(rank>=10);}
inline int choicesLeft(const Tile& t){
    return (t.veteran<3?t.veteran:3)-!!(t.traits&Vanguard)-!!(t.traits&Bulwark)-!!(t.traits&Medics);
}
std::string promote(World&,int tile,int trait);
int armyLimit(const World&,int side);
bool hasGeneral(const World&,const Tile&);
int fieldAttack(const World&,const Tile&);
int fieldDefense(const World&,const Tile&);
int positionDefense(const World&,const Tile&);
Tile reinforcement(const World&,int from,int to,int kind,Action);
struct Gathering {
    Tile stack;
    std::vector<int> sources;
    int moved=0,exposed=0,skipped=0;
};
Gathering gather(World&,int destination,const std::vector<int>& candidates,int kind,bool commit);
Fight forecast(const World&,int from,int to,int kind=-1,bool reserve=false,bool one=false,bool boostDefense=false);
void battleResult(World&,Fight f,bool won,int survivors,int damage);
std::string check(const World&,Action,int i,int j=0,int kind=-1,const Routes* preview=nullptr); // empty if legal
std::string act(World&,Action,int i,int j=0,int kind=-1); // empty if success
int growth(const Tile&);
int capacity(const Tile&);
int recruit(const World&,int);
int actionCount(const World&,int);
int price(const World&,const Tile&);
inline int workCost(const World& w,int p){return p==Colony?w.bySize(projects[p].cost,800,1200,1600,2100):projects[p].cost;}
inline int scienceCost(const World& w,int p){return p==Stars?w.bySize(techs[p].cost,3250,4550,6200,8100):techs[p].cost;}
int capital(const World&,int);
void advance(World&); // end current seat and go to next living seat, AI explicitly via computer()
struct Threat {Action action;int from,to,kind;int reserve=0,maneuvers=0,conversions=0;};
bool computerUntilAttack(World&,Threat&,bool resume=false);
int militaryMask(const Tile&,int kind);
bool fortifyGroup(World&,int tile,int kind);
struct Exploration {int destination=-1;std::string message;};
Exploration toggleExplore(World&,int tile,int kind);
void computer(World&); // play active seat without advancing
int goal(const World&,int side,int ending); // percent toward each goal
int leadingGoal(const World&,int side); // strongest public path, or -1 after elimination
inline int prosperityCities(const World& w){return 4+w.sizeIndex();}
constexpr int sustainTurns=3, voyageDistance=6;
inline int prosperityIncome(const World& w){return w.bySize(230,310,390,470,550);}
inline int influenceTarget(const World& w){return 10+2*w.sizeIndex();}
inline int influenceRate(const World& w){return w.bySize(36,46,60,72,84);}
inline int concordTarget(const World& w){return 32+4*w.sizeIndex();}
int thrivingCities(const World&,int);
int influencedTiles(const World&,int);
int concordPartners(const World&,int);
int concordNeeded(const World&,int);
bool atWar(const World&,int);
bool leadsPact(const World&,int);
bool controlsHome(const World&,int);
inline bool originalCapital(const World& w,int tile){
    for(int s=0;s<w.players;++s)if(w.home(s)==tile)return true;
    return false;
}
int activeBuildings(const World&,int side,int project);
int capitalsHeld(const World&,int side);
struct RaceAlert {int side=-1,path=-1,percent=0;};
RaceAlert raceAlert(const World&,int viewer);
void notify(World&,int side,const std::string&);
bool save(const World&,const std::wstring&);
bool load(World&,const std::wstring&);
}
