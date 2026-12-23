#pragma once
#include "game.h"
#include <memory>
namespace riven {
// Only the host advances the simulation. Guests have an independent camera
// and selection and receive identified units, never a complete save file.
struct PartnerSocket;
struct Partner {
    std::shared_ptr<PartnerSocket> wire;
    bool hosting=false,joined=false,received=false,duel=false;
    std::array<bool,2> ready{};
    int lastOrder=-1;
    unsigned issued=0,replies=0;
    string ip,code,notice,feedback;
    bool open(bool host,const string& address,const string& invite,bool headToHead=false);
    void close(string why);
    int seat()const{return duel&&!hosting?1:0;}
    bool live()const{return joined&&(!duel||(ready[0]&&ready[1]));}
    void setReady(bool value);
    void pump(Game& game,float seconds);
    void publishResult(const Game& game);
    int passengers(const Game& game,const Entity& unit)const;
    void order(Game& game,const vector<int>& ids,int action,V p={},int focus=0);
    void send(const vector<int>& ids,int action,V p={},int focus=0);
    static vector<string> adapters();
};
}
