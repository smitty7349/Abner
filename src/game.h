#pragma once
#include "world.h"

namespace riven {
inline constexpr int maxOrders=24;
enum class Stance {Balanced,Defense,Attack};
struct Order {
    V p;
    int focus=0;
    bool patrol=false;
    int beacon=-1;
    bool construction=false;
};
enum class Job {Idle, Running, Power, Metal, Tech};
struct Entity {
    int id,side;
    Kind k;
    V p;
    float face=0,hp=0,cd=0,progress=1,built=0,hit=0,reboot=0;
    int carrier=0,fetch=0,builder=0;
    float shore=0,shield=0,shieldDelay=0,repairFlash=0,absorbed=0;
    bool repeat=false,moving=false,returning=false,wet=false,fixed=false;
    int sight=0; // HUD contact quality, also used for two-side matches
    std::array<int,4> contacts{};
    V pickup{},drop{};
    std::deque<Kind> queue;
    Job job=Job::Idle;
    int ticket=0; // order in which this job reached the front of its queue
    std::deque<Order> orders;
    vector<Order> rally;
    Stance stance=Stance::Balanced;
    int finishedTick=-1;
    const Spec& type()const{return spec[k];}
    bool up()const{return hp>0&&progress>=1&&!carrier;}
    bool mobile()const{return trainedUnit(k)||(k==HQ&&!fixed);}
    bool setStance(Stance next){
        if(!mobile()||(next==Stance::Attack&&!type().damage))return false;
        stance=next;
        return true;
    }
    bool builds()const{return k==Engineer||(k==HQ&&!fixed);}
    Kind model()const{return appearance(k,shore,fixed);}
    const char* title()const{return titleOf(model());}
    bool plane()const{return type().domain==Air;}
    bool active()const{return hp>0&&!carrier;}
    bool waits(const Landscape& area)const{return type().domain==Land&&!orders.empty()&&area.island(p)!=area.island(orders.front().p);}
};
struct Side {
    float metal=520,points=500,income=0,think=0;
    int cap=0,load=0,reserved=0,units=0,held=0,turn=0;
    int trees=0,rocks=0;
    int captures=0,hillTicks=0,outpostTicks=0;
    int recovered()const{return trees+2*rocks;}
    bool core=false;
    bool powerWait=false;
    int freePower()const{return cap-load-reserved;}
};
struct Beacon {
    V p;
    int owner=-1;
    bool contested=false;
    float claim=0;
    std::array<int,4> weight{};
    int balance()const{return weight[0]-weight[1];}
    bool scoring()const{
        if(owner<0)return false;
        for(int s=0;s<4;++s)if(s!=owner&&weight[s]&&weight[s]>=weight[owner])return false;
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
};
struct Prop {Kind k;V p;float size,yaw;};
struct Cover {
    unsigned short trees=0,rocks=0;
    bool spent=false,cleared=false;
};
struct Pickup {V p;int amount;float until;};
struct BatchResult {int added=0;string error;};
constexpr float dt=.05f;
constexpr float reactorReach=14.f;
enum class MatchMode {Classic,Blitz,Flags,Hill,Siege,Frontier};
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
enum class Difficulty {Easy,Medium,Hard};
inline const char* levelName(Difficulty d){
    return d==Difficulty::Easy?"Easy":d==Difficulty::Hard?"Hard":"Medium";
}
struct Game {
    Navigation nav;
    Difficulty difficulty=Difficulty::Medium;
    V harbor[4];
    int players=2;
    int seamsPerSide=0;
    MatchMode mode=MatchMode::Classic;
    bool blitz()const{return mode==MatchMode::Blitz;}
    void load(MapId map){nav.load(map);reset(mode);}
    // Completing a job may append a unit while its producer is still in use.
    std::deque<Entity> all;
    std::array<Beacon,5> beacons;
    std::array<Flag,2> flags;
    vector<V> seams;
    vector<Effect> fx;
    vector<Prop> scenery;
    vector<Cover> cover;
    vector<int> unseenClearings;
    vector<Pickup> pickups;
    Side team[4];
    int serial=0,winner=-1,ticks=0,nextTicket=0;
    float time=0;
    bool stationary=false,practice=false;
    bool bots[4]={false,true,true,true};
    string result;
    Game(){reset(false);}
    void reset(bool fast){reset(fast?MatchMode::Blitz:MatchMode::Classic);}
    void reset(MatchMode choice);
    void updateFlags();
    void resetTerrain();
    void clearGround(const Entity& e);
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
    void schedule();
    void economy();
    void scan();
    int seen(const Entity& e,int side)const{return players==2?e.sight:e.contacts[side];}
    void score();
    void step();
    void bot(int s);
    void industry(Entity& e);
    void fight(Entity& e);
    void walk(Entity& e);
    void shuttle(Entity& e);
    void steer(Entity& e,V p,float stop);
    bool idle(const Entity& e)const;
    bool command(Entity& e,V p,bool append=false,int focus=0,bool patrol=false,int beacon=-1);
    string place(Entity& eng,Kind k,V& p,bool commit,bool append=false);
    void cancelSite(Entity& site);
    string enqueue(Entity& f,Kind k);
    BatchResult enqueueBatch(const vector<int>& ids,Kind k,int count);
    void cancel(Entity& f);
    void hit(Entity& target,float damage);
    Entity* protector(const Entity& target);
    TargetClass targetClass(const Entity& e)const;
    bool canHit(const Entity& a,const Entity& b) const;
    BattleEstimate estimate(const vector<int>& selected,const Entity& enemy)const;
    float rate()const{return mode==MatchMode::Frontier?.65f:blitz()?2.f:1.f;}
    static constexpr float opening=600.f;
    static constexpr float frontierLimit=1200.f;
    static constexpr float siegeLimit=900.f;
    float recoveryLimit()const{return mode==MatchMode::Frontier?frontierLimit:opening;}
    bool timed()const{return mode!=MatchMode::Classic&&mode!=MatchMode::Siege;}
    // Even a perfect sweep cannot drain 500 points in the opening.
    float drainRate()const{return time<opening?.15f:1.f;}
    void finish(int side,const string& why){winner=side;result=why;}
};
}
