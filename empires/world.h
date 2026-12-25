#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
namespace empire {
// Fixed stride keeps tile IDs local to a world and allows games of different sizes in memory.
constexpr int Cols=47, Rows=31, N=Cols*Rows, Players=4, Limit=120;
constexpr int widths[]={19,31,47}, heights[]={13,21,31};
constexpr const char* sizes[]={"Classic","Large","Vast"};
constexpr int starts[]={3*Cols+3,9*Cols+3,9*Cols+15,3*Cols+15};
constexpr unsigned colors[]={0x54e4dd,0xffbf57,0xff7868,0xb6a4ff};
constexpr const char* nations[]={"Tideborn","Verdant","Dominion","Meridian"};
constexpr const char* terrainNames[]={"Grassland","Forest","Highlands","Dunes","Coast","Tundra","Ocean"};
constexpr const char* resourceNames[]={"","Grain","Iron","Relics","Rare earths"};
enum Project { Idle, Farm, Mill, Market, School, Fort, Temple, House, Harbor, Grid, Army, Station, Moon, Colony, Scouts, Rangers, Tanks, Guns, Workers, Projects };
enum Tech { Irrigation, Tools, Writing, Sailing, Steel, Philosophy, Banking, Electricity, Engines, Computing, Rocketry, Fusion, Stars, TechCount };
enum Action { Claim, Settle, March, Assault, Delegate, Muster, Festival, Build, Research, Trade, Peace, Aid, Sanction, Spy, Sabotage, Government, Belief, Taxes, Fortify, Rally, Survey, Convert, Rush, Repair, Workforce, MoveWorker, Improve, AdvanceLine,
    MarchReserve, AdvanceReserve, AssaultReserve, DelegateReserve, MarchOne, AssaultOne, DelegateOne, Pave, BuyLand, InfluenceLand };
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
enum Unit { Infantry, Scout, Ranger, Tank, Gun, Worker, Units };
constexpr const char* unitNames[]={"Infantry","Scouts","Rangers","Tanks","Artillery","Workers"};
constexpr const char* singleNames[]={"Infantry","Scout","Ranger","Tank","Artillery","Worker"};
constexpr int training[]={Army,Scouts,Rangers,Tanks,Guns,Workers};
enum Improvement { NoWork, Crops, Quarry, Sawmill, Road };
constexpr const char* workNames[]={"Open land","Farm","Mine","Sawmill","Road"};
constexpr const char* benefits[]={"","+2 food in adjacent cities","+2 ore per turn","+2 work in adjacent cities","+2 credits. Linked roads and city entrances cost half a step"};
enum Ending { Domination, Wealth, Science, Culture, Council, Space, Legacy };
constexpr const char* wins[]={"Dominion","Prosperity","Discovery","Influence","Concord","Starfarer","Legacy"};
struct Tile {
    int terrain=0,resource=0,owner=-1,army=0,pop=0; // pop > 0 is a city
    bool governor=false;
    int jobs=0,mined=0;
    // Infantry fill the remaining military ranks. Civilians never count as guards.
    std::array<int,4> specialists{}; // Scout through Gun
    int workers=0,improvement=NoWork,ready=-1; // recent deployment for the owner's next turn
    int camp=-1; // Military presence on neutral ground, independent of title.
    int side()const{return camp>=0?camp:owner;}
    bool openLand()const{return owner<0&&!pop&&!army&&terrain!=6;}
    bool paved=false; // Road overlay on a farm, mine or sawmill.
    bool road()const{return improvement==Road||paved;}
    int food=0,works=0,project=0,built=0,loyalty=70,name=0,damage=0,veteran=0;
    std::array<int,4> pending{}; // Ordered after project. Idle marks the first free slot.
    int seen=0,disaster=0,influence=0,pressure=-1;
    bool has(int p)const{return (built&(1<<p))!=0;}
};
struct Nation {
    int money=115,ore=16,culture=0,favor=0,research=Irrigation,studied=0,tech=0;
    int govt=0,faith=0,tax=1,stage=0,era=0,focus=0;
    bool knows(int k)const{return (tech&(1<<k))!=0;}
};
struct Treaty {int trade=0,peace=0,embargo=0,intel=0,opinion=0,offer=0;}; // turns remaining, intel directional
struct World {
    int seed=1,climate=0,players=4,humans=1,difficulty=1,round=1,active=0,ap=4,winner=-1,ending=-1;
    bool teams=false;
    int first=0;
    int seat(int side)const{return (side+players-first)%players;}
    bool human(int side)const{return seat(side)<humans;}
    uint32_t rng=1;
    std::vector<Tile> tiles=std::vector<Tile>(N);
    int cols=widths[0],rows=heights[0];
    int scaled(int target)const{return target*(cols==47?9:cols==31?7:5)/5;}
    void layout(int size){cols=widths[size];rows=heights[size];}
    bool inside(int i)const{return i>=0&&i/Cols<rows&&i%Cols<cols;}
    int home(int s)const{
        int inset=cols==47?5:cols==31?4:3;
        return ((s==1||s==2)?rows-1-inset:inset)*Cols+(s>=2?cols-1-inset:inset);
    }
    std::array<Nation,4> civ{};
    std::array<std::array<Treaty,4>,4> links{};
    std::array<std::vector<std::string>,4> log{};
    bool ally(int a,int b)const{return a>=0&&b>=0&&(a==b||(teams&&a/2==b/2));}
};
struct Yield {int food=0,work=0,money=0,ore=0,science=0,culture=0;};
struct Fight {int from=-1,to=-1,attack=0,defense=0,odds=0,kind=-1;bool reserve=false,one=false;};
struct Item {const char* name;const char* effect;int cost,need;}; // production or research cost, tech prereq (-1 none)
extern const Item projects[Projects],techs[TechCount];
extern const char* governments[4],*beliefs[4];
std::vector<int> nearTiles(int i);
int distance(int i,int j);
bool visible(const World&,int side,int tile);
int towns(const World&,int side);
int land(const World&,int side);
int score(const World&,int side);
std::string cityName(const Tile&);
Yield output(const World&,int i);
Yield income(const World&,int side);
void generate(World&);
void start(World&,int seed,int climate,int players,int humans,bool teams,int difficulty,int size=0);
int troops(const Tile&,int kind);
int batch(const World&,int side,int kind);
int trainedKind(int project);
int queueSize(const Tile&);
int queuedProject(const Tile&,int slot); // Slot zero is the current project.
std::string queueCheck(const World&,int city,int project);
std::string enqueue(World&,int city,int project);
std::string cancelProject(World&,int city,int slot);
bool validProduction(const World&); // Validate an entire loaded campaign before accepting it.
int moveRange(const World&,int from,int kind,Action a=March);
bool roadLink(const World&,int i,int j);
struct Routes {
    std::array<int,N> previous{},cost{};
    Routes(const World&,int start,int range,bool worker=false,int stop=-1);
    std::vector<int> path(int end)const;
};
std::vector<int> marchPath(const World&,int from,int to,int range,bool worker=false);
int roadPrice(const World&,const std::vector<int>&);
int deployable(const Tile&,int kind=-1);
int sentCount(const Tile&,int kind,Action);
int fieldAttack(const World&,const Tile&);
Tile reinforcement(const World&,int from,int to,int kind,Action);
struct Gathering {
    Tile stack;
    std::vector<int> sources;
    int moved=0,exposed=0,skipped=0;
};
Gathering gather(World&,int destination,const std::vector<int>& candidates,int kind,bool commit);
Fight forecast(const World&,int from,int to,int kind=-1,bool reserve=false,bool one=false);
void battleResult(World&,Fight f,bool won,int survivors,int damage);
std::string check(const World&,Action,int i,int j=0,int kind=-1,const Routes* preview=nullptr); // empty if legal
std::string act(World&,Action,int i,int j=0,int kind=-1); // empty if success
int growth(const Tile&);
int capacity(const Tile&);
int recruit(const World&,int);
int actionCount(const World&,int);
int price(const World&,const Tile&);
inline int workCost(const World& w,int p){return p==Colony?w.scaled(projects[p].cost):projects[p].cost;}
inline int scienceCost(const World& w,int p){return p==Stars?w.scaled(techs[p].cost):techs[p].cost;}
int capital(const World&,int);
void advance(World&); // end current seat and go to next living seat, AI explicitly via computer()
void computer(World&); // play active seat without advancing
int goal(const World&,int side,int ending); // percent toward each goal
void notify(World&,int side,const std::string&);
bool save(const World&,const std::wstring&);
bool load(World&,const std::wstring&);
}
