#pragma once
#include "partner.h"
#include <filesystem>
#include <fstream>
namespace riven {
enum StrategyAction {StrategyOpen=7400,StrategyClose,FilmPlay,FilmPause,FilmNext,FilmPrev,FilmFaster,
    FilmSide,FilmHeat,FilmFork,FilmTrack,FilmHome,FilmNextLoss,StudioCreate,StudioLoad,StudioSave,
    StudioSide,StudioStart,StudioUndo,StudioStages,StudioSlot,StudioTools,StudioPreset,StudioMastery,
    CoopHost,CoopJoin,CoopCode,CoopAddress,CoopAdapter,CoopStart,CoopLeave,CoopStop,CoopStandard,FilmReport,
    DuelSetup,DuelPrev,DuelNext,DuelMode,DuelSize,DuelTime,DuelSky,DuelLight,DuelHost,
    DuelReady,DuelCopy,DuelPaste,DuelExit,DuelBack,DuelHQ,DuelEngineer,DuelStop,DuelUpgrade,DuelCancel,DuelHide,DuelPage,
    StudioBrush=7460,CoopProduce=7500,CoopPlace=7570,CoopLoaded=7610,
    RoomFormat=7650,RoomController=7654,RoomAI=7658,RoomObserver,RoomInvite=7660,
    WatchHQ=7665,WatchPost=7669,WatchFree,RoomFriends,RoomRivals};
#include "duel.h"
struct BattleFilm {
    struct Key {
        int tick=0,losses=0;
        string bytes;
        std::array<vector<int>,10> groups;
    };
    vector<Key> frames;
    std::shared_ptr<const Game> baseline;
    static constexpr int columns=28, rows=18;
    using Density=std::array<std::array<uint32_t,columns*rows>,maxSides>;
    Density density{};
    void sample(const Game& g){
        if(g.ticks%ticksPerSecond||limited)return;
        for(auto& u:g.all)if(u.active()&&u.mobile()&&u.up()){
            int x=clamp(int(u.p.x*columns/g.nav.W),0,columns-1);
            int z=clamp(int(u.p.z*rows/g.nav.H),0,rows-1);
            ++density[u.side][z*columns+x];
        }
    }
    bool dirty=true,limited=false;
    size_t bytes=0,cursor=0;
    int side=0,rate=1,slot=-1;
    bool play=false,heat=false,report=false;
    float elapsed=0;
    static constexpr size_t cap=256u*1024*1024;
    int first()const{return frames.front().tick;}
    int end()const{return frames.back().tick;}
    bool append(const Game& g,const vector<int>* groups,int profile){
        if(limited||g.practice||g.bots[0])return false;
        if(!frames.empty()&&(frames.back().tick>g.ticks||profile!=slot))return false;
        auto snap=battleFrame(g);
        if(snap.empty()){limited=true;return false;}
        if(!frames.empty()&&frames.back().tick==g.ticks){
            bytes-=frames.back().bytes.size();frames.pop_back();
        }
        if(bytes+snap.size()>cap||frames.size()>=20000){limited=true;return false;}
        Key key;key.bytes=std::move(snap);key.tick=g.ticks;
        for(int n:g.armies[0].lost)key.losses+=n;
        for(int i=1;i<=9;++i)key.groups[i]=groups[i];
        bytes+=key.bytes.size();frames.push_back(std::move(key));
        dirty=false;slot=profile;return true;
    }
    bool save(int profile,int scenario=0,const string& meta="")const;
    bool read(int profile,int scenario=0,string* meta=nullptr);
};

struct StrategicDesk {
    BattleFilm film;
    Partner ally;
    RoomState room;
    bool panel=false,watching=false,guest=false,drill=false,editing=false,tools=true;
    bool connecting=false,editCode=false;
    int adapter=0,slot=1,brush=0,side=0,kit=0,placing=-1;
    string address,code,note;
    V anchor{};
    bool box=false,pan=false,moved=false;
    int phase=0,hold=0;
    vector<int> stages;
    vector<string> undo;
    bool custom()const{return watching||guest||editing||room.duel;}
    bool commanding()const{return guest||room.duel;}
    static constexpr Kind brushes[]={Tank,Truck,Arty,Engineer,Boat,Cruiser,Jet,Gunship,Power,Factory,Depot,Turret,Flak,ShieldHub};
    static constexpr const char* branches[]={"None","Logistics","Engineering","Naval","Aerospace","Intelligence","Experimental","Command"};
    static constexpr const char* options[]={"Standard start","Recovery team","Field crew","Patrol screen","Air cover","Forward scout","Siege group","Combined arms"};
    static constexpr Kind focus[]={Tank,Salvager,Engineer,Boat,Jet,Raider,Arty,Tank};
    static constexpr Kind packs[][3]={{Tank,Tank,Tank},{Salvager,Truck,ShieldPack},{Engineer,Engineer,Salvager},
        {Boat,Boat,Cruiser},{Jet,Jet,Gunship},{Raider,Raider,Phantom},{Arty,Truck,Arty},{Tank,Truck,Engineer}};
    int rank(const Commander& c,int i)const{
        if(!i)return 0;
        return min(10,c.mastery[focus[i]]/5);
    }
    void objective(Game& g){
        if(!drill||phase>=int(stages.size())||g.winner>=0)return;
        auto& b=g.beacons[stages[phase]];
        if(b.owner||b.contested)hold=0;
        else if(++hold==ticksPerSecond*20){
            ++phase;hold=0;
            if(phase==int(stages.size())){g.winner=0;g.result="Operation complete";}
            else{
                auto& next=g.beacons[stages[phase]];
                for(auto& u:g.all)if(u.side==1&&u.up()&&u.mobile()&&!u.carrier&&u.k!=Engineer)
                    g.command(u,next.p,false,0,false,stages[phase]);
            }
        }
    }
};
#include "mastery.h"
}
