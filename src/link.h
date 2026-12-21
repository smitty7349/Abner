#pragma once
#include "commander.h"
#include <memory>

namespace riven {
// A separate private table keeps traffic, clocks, bots and progress out of
// single-player. No Winsock initialization until the user opens this screen.
struct LinkWire;
struct Link {
    enum Stage { Setup, Joining, Lobby, Battle, Review, Playback };
    enum Format { Duel, Coop, Pairs, Free };
    enum AccessMode { Invite, OpenRoom, Competitive };
    enum Control { Leave=1,Host,Join,Watch,NextFormat,NextMap,NextAccess,NextIP,
                   NextGroup,Go,PauseReplay,FastReplay,PlayLast,ResetReplay,CancelLeave,
                   EditAddress,EditCode,Records,Order=100 };
    struct Event { int tick,seat,order,group; };
    static constexpr const char* formats[]={"Duel","Co-op","2 vs 2","Free for all"};
    static constexpr const char* formatsHelp[]={
        "One commander per army. A vacant seat goes to the AI in casual play.",
        "Share one base with up to three friends against an AI commander.",
        "Seats 1 and 3 share cyan. Seats 2 and 4 share red. Bring four players.",
        "Four separate bases. The AI fills empty seats in casual play."};
    static constexpr const char* policies[]={"Invite only","Open LAN","Competitive"};
    static constexpr const char* groups[]={"All forces","Idle forces","Ground","Fleet","Aircraft","Idle engineers","Half force"};
    static constexpr const char* keys="1234567890QWRTYUIOP";
    static constexpr Kind menu[]={Engineer,Mine,Power,Factory,Yard,Field,Core,Depot,Turret,ShieldHub,
                                  Raider,Tank,Truck,Gunship,Jet,Boat,Cruiser,Sub,Ship};
    static constexpr const char* labels[]={"Engineer","Extractor","Reactor","Factory","Shipyard","Airfield","Tech core","Depot","Turret","Shield",
                                          "Raider","Tank","Flak truck","Gunship","Fighter","Gunboat","Cruiser","Submarine","Battleship"};
    static constexpr int targets=20,recall=30,opening=31,depart=32;
    bool open=false,hosting=false,watch=false,confirm=false,paused=false,last=false,saved=false;
    Stage stage=Setup;
    int profile=0,mode=Duel,policy=Invite,map=3,seat=-1,mask=1,observers=0,group=0;
    int field=0,adapter=0,speed=1;
    struct Standing {int played=0,wins=0,draws=0,best=0;};
    std::array<Standing,3> standings{};
    bool records=false;
    string ip,code,notice;
    vector<string> addresses;
    std::shared_ptr<Game> board;
    std::shared_ptr<LinkWire> wire;
    int side(int n)const{return n<0?-1:mode==Coop?0:mode==Pairs?n%2:n;}
    int slots()const{return mode==Duel?2:4;}
    bool viewing()const{return seat<0||stage==Playback||stage==Review;}
    bool automating()const{return !viewing()&&plans[side(seat)]>0;}
    void enter(int slot=0);
    void action(int id);
    void key(int code);
    void update(float seconds);
    static bool readArmies(int slot,vector<Journal>& history);
    // A checksum includes objective scores, ownership, economy and live units.
    unsigned fingerprint()const;
private:
    bool launchable()const;
    void resetRoom(string reason);
    void chooseSeat(bool observe);
    void seatChange();
    void begin();
    void finish();
    void sendOrder(int order);
    void play(Event e);
    void simulate();
    void pump(float seconds);
    void replay();
    void save();
    string perform(int s,int order,int division);
    void automatic(int s);
    std::array<int,4> plans{};
    int initialMask=0,lastTick=0;
    unsigned lastHash=0;
    size_t cursor=0;
    float elapsed=0,exitTime=0;
    vector<Event> events;
};
}
