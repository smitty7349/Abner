#pragma once
#include "game.h"
#include <memory>
namespace riven {
// Only the host advances the simulation. Commanders receive their team's
// contacts. A separate, read-only spectator can see the entire battlefield.
struct PartnerWire;
inline constexpr int partnerFollow=6;
struct Partner {
    std::shared_ptr<PartnerWire> wire;
    bool hosting=false,joined=false,received=false,duel=false;
    // Slot zero is local to the host. Slots 0-3 command, 4 observes.
    // In pairs, slots 2 and 3 share control with 0 and 1 respectively.
    int seats=2,humans=3,slot=0,connected=1;
    bool pairs=false,allowSpectator=false;
    std::array<bool,4> ready{};
    int lastOrder=-1;
    unsigned issued=0,replies=0;
    string ip,code,notice,feedback;
    bool open(bool host,const string& address,const string& invite,bool headToHead=false,
              int count=2,int mask=3,bool teams=false,bool watch=false);
    void close(string why);
    string inviteFor(int index)const;
    bool spectator()const{return slot==4;}
    int sideFor(int index)const{return index==4?-1:!duel?0:pairs?index%2:index;}
    int seat()const{return sideFor(slot);}
    bool live()const{
        if(!duel)return joined;
        if(!(hosting||joined)||(connected&humans)!=humans)return false;
        for(int i=0;i<seats;++i)if((humans&(1<<i))&&!ready[i])return false;
        return true;
    }
    void setReady(bool value);
    void pump(Game& game,float seconds);
    void publishResult(const Game& game);
    int passengers(const Game& game,const Entity& unit)const;
    void order(Game& game,const vector<int>& ids,int action,V p={},int focus=0);
    void send(const vector<int>& ids,int action,V p={},int focus=0);
    static vector<string> adapters();
};
}
