#pragma once
#include "game.h"
#include "dominion.h"

namespace riven {
inline constexpr int careerCap=50,levelCost=1000;
// Keep the battlefield bonus ceiling independent of the profile display level.
inline constexpr long long serviceLimit=1999999999000LL;
inline constexpr int serviceLevel(long long n){return int(n/levelCost)+1;}
struct TourGoal {const char* goal; int count;};
inline constexpr const char* tourNames[]={"Pathfinder","Quartermaster","Vanguard"};
inline constexpr TourGoal tours[3][4]={
    {{"Capture outposts",8},{"Take island outposts",2},{"Capture outposts",12},{"Win after capturing a post",2}},
    {{"Complete structures",18},{"Build extractors",6},{"Train units",50},{"Recover wreck metal",300}},
    {{"Defeat hostile units",20},{"Defeat veterans",3},{"Win with a ship trained",1},{"Destroy enemy units",32}}
};
enum LegacyAction {FactionPick=923,PathPick=929,PlanetNext=932,OrderShipment,MakeTruce};
struct Rank {int level;const char* name;const char* reward;};
inline constexpr Rank ranks[]={
    {1,"Cadet","Career deployments"},{3,"Lieutenant","+120 starting metal"},
    {5,"Captain","Extra Hover engineer"},{8,"Major","+3 HQ power"},
    {10,"Commander","Tier 2 headquarters"},{15,"Colonel","Extractor and reactor"},
    {20,"General","Choose a free facility"},{25,"Fleet Admiral","Obsidian flagships"},
    {30,"Grand Admiral","Elite campaign"},{50,"Supreme Commander","Orchid and service tours"}
};
inline constexpr Kind grants[]={Factory,Field,Depot,Radar,Power};
inline constexpr const char* medalNames[]={
    "Industrial Titan","Master Builder","Island Hopper","Unbreakable","Comeback King","World Conqueror",
    "Flagship Hunter","Veteran Hunter","Salvage Tycoon"
};
inline constexpr const char* medalGoals[]={
    "Earn 1,000,000 metal","Build 1,000 structures","Take 100 island posts","Win with HQ below 5%","Win from 1,000 points down","Win on all 25 maps",
    "Destroy 1 flagship","Defeat 25 veteran units","Recover 5,000 wreck metal"
};
inline constexpr int medalCount=int(std::size(medalNames));
static_assert(std::size(medalNames)==std::size(medalGoals));
inline constexpr const char* objectiveNames[]={"Capture 5 sites","Build 10 extractors","Win without losing HQ","Win after training a ship","Win 3 games on Hard","Win on 5 different maps"};
inline constexpr int objectiveGoal[]={5,10,1,1,3,5},objectiveXP[]={250,200,500,750,1500,2500};
int calendarDay();
int bitCount(uint64_t mask);
struct Snapshot {
    int ticks=0;
    std::array<int,maxSides> score{};
    vector<int> marks;
};
struct Journal {
    bool measured=false,economy=false;
    int firstRival=0;
    std::array<ArmyRecord,maxSides> armies{};
    // Team results aggregate all wings. Only newer team games can also
    // identify the player's production separately from the allied AI.
    std::array<int,MeshCount> playerTraining{};
    std::array<int,maxSides> uplinks{};
    int rival(int side)const{return rivalAt(firstRival,side);}
    bool colossal=false,teams=false,eight=false;
    int map=0,mode=0,seed=0,players=2,winner=0,xp=0,period=200;
    string challengeCode;
    vector<Snapshot> frames;
    void sample(const Game& game,bool force=false);
    void writeArmy(std::ostream& out)const;
    bool readArmy(std::istream& in,bool allowEconomy=true);
    void write(std::ostream& out)const;
    bool read(std::istream& in);
};
struct Reward {
    long long previous=0;
    int ribbons=0;
    int base=0,objectives=0,medals=0,mastered=0,elite=0,combat=0;
    int total()const{return base+objectives+bitCount(medals)*500+mastered*100+elite+combat+ribbons*500;}
};
struct Commander {
    // Stable exercise IDs, independent of the order of cards in the Academy.
    static constexpr int exerciseCount=44;
    uint64_t academy=0;
    int completeExercise(int id);
    long long xp=0;
    std::array<int,3> ribbons{},tourProgress{};
    int serviceTitle=0;
    int prestige=0,paint=0,skin=0,gift=0,medals=0,title=0,elite=0;
    int metal=0,structures=0,islands=0,wonMaps=0,army=0,endurance=0,earnings=0;
    int flagships=0,veterans=0,salvage=0;
    int today=0,weekly=0,weekMaps=0;
    long long lastCheckpoint=0; // Legacy one-slot completion watermark
    std::array<long long,16> retired{};
    bool finishedSave(long long key)const{
        return key<=lastCheckpoint||std::find(retired.begin(),retired.end(),key)!=retired.end();
    }
    void retire(long long key){
        std::rotate(retired.begin(),retired.end()-1,retired.end());
        retired[0]=key;
    }
    std::array<int,6> progress{};
    std::array<int,5> skills{};
    std::array<int,MeshCount> mastery{};
    int faction=0;
    // Each leader retains a separate service record and perk, even after prestige.
    std::array<int,factionCount+1> service{},paths{};
    Dominion world;
    std::array<Dominion,planetCount-1> other{Dominion(1),Dominion(2)};
    const Dominion* planetState(int id)const;
    void visit(int id);
    bool choosePath(int n);
    std::deque<Journal> history;
    int level()const{return serviceLevel(xp);}
    int colors()const{
        int n=0;while(n<paintCount&&level()>=paintUnlock[n])++n;
        return n;
    }
    int stars()const{return max(0,(level()-careerCap)/5);}
    TourGoal tour(int track)const{return tours[track][ribbons[track]%4];}
    string designation()const{
        if(serviceTitle)return string(tourNames[serviceTitle-1])+"  /  "+std::to_string(ribbons[serviceTitle-1]);
        if(title)return medalNames[title-1];
        return stars()?string("Star Command  /  ")+std::to_string(stars()):rank().name;
    }
    const Rank& rank()const;
    int points()const;
    bool adjustSkill(int branch,int delta);
    bool unlocked(int lv)const{return prestige||level()>=lv;}
    bool active(int id)const{return id>=4||id!=(today%4);}
    void refresh(int day);
    void deploy(Game& game)const;
    Reward finish(Game& game,Journal journal,int day);
    void write(std::ostream& out)const;
    bool read(std::istream& in);
    bool load(int slot,const Logbook& old);
    bool save(int slot);
private:
    string lastSaved;
};
}
