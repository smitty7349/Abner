#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
namespace empire {
constexpr int Cols=19, Rows=13, N=Cols*Rows, Players=4, Limit=120;
constexpr int starts[]={60,174,186,72}; // upper left, lower left, lower right, upper right
constexpr unsigned colors[]={0x54e4dd,0xffbf57,0xff7868,0xb6a4ff};
constexpr const char* nations[]={"Tideborn","Verdant","Dominion","Meridian"};
constexpr const char* terrainNames[]={"Grassland","Forest","Highlands","Dunes","Coast","Tundra","Ocean"};
constexpr const char* resourceNames[]={"","Grain","Iron","Relics","Rare earths"};
enum Project { Idle, Farm, Mill, Market, School, Fort, Temple, House, Harbor, Grid, Army, Station, Moon, Colony, Projects };
enum Tech { Irrigation, Tools, Writing, Sailing, Steel, Philosophy, Banking, Electricity, Engines, Computing, Rocketry, Fusion, Stars, TechCount };
enum Action { Claim, Settle, March, Assault, Delegate, Muster, Festival, Build, Research, Trade, Peace, Aid, Sanction, Spy, Sabotage, Government, Belief, Taxes, Fortify, Rally, Survey, Convert, Rush, Repair, Workforce };
enum Ending { Domination, Wealth, Science, Culture, Council, Space, Legacy };
constexpr const char* wins[]={"Dominion","Prosperity","Discovery","Influence","Concord","Starfarer","Legacy"};
struct Tile {
    int terrain=0,resource=0,owner=-1,army=0,pop=0; // pop > 0 is a city
    bool governor=false;
    int jobs=0,mined=0;
    int food=0,works=0,project=0,built=0,loyalty=70,name=0,damage=0,veteran=0;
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
    std::array<Tile,N> tiles{};
    std::array<Nation,4> civ{};
    std::array<std::array<Treaty,4>,4> links{};
    std::array<std::vector<std::string>,4> log{};
    bool ally(int a,int b)const{return a>=0&&b>=0&&(a==b||(teams&&a/2==b/2));}
};
struct Yield {int food=0,work=0,money=0,ore=0,science=0,culture=0;};
struct Fight {int from=-1,to=-1,attack=0,defense=0,odds=0;};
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
void start(World&,int seed,int climate,int players,int humans,bool teams,int difficulty);
Fight forecast(const World&,int from,int to);
void battleResult(World&,Fight f,bool won,int survivors,int damage);
std::string check(const World&,Action,int i,int j=0); // empty if legal
std::string act(World&,Action,int i,int j=0); // empty if success
int growth(const Tile&);
int capacity(const Tile&);
int recruit(const World&,int);
int actionCount(const World&,int);
int price(const Tile&);
int capital(const World&,int);
void advance(World&); // end current seat and go to next living seat, AI explicitly via computer()
void computer(World&); // play active seat without advancing
int goal(const World&,int side,int ending); // percent toward each goal
void notify(World&,int side,const std::string&);
bool save(const World&,const std::wstring&);
bool load(World&,const std::wstring&);
}
