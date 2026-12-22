#pragma once
#include "game.h"
#include <memory>
namespace riven {
// Only the host advances the simulation. Guests have an independent camera
// and selection and receive identified units, never a complete save file.
struct PartnerSocket;
struct Partner {
    std::shared_ptr<PartnerSocket> wire;
    bool hosting=false,joined=false,received=false;
    int lastOrder=-1;
    unsigned issued=0;
    string ip,code,notice;
    bool open(bool host,const string& address,const string& invite);
    void close(string why);
    void pump(Game& game,float seconds);
    void send(const vector<int>& ids,int action,V p={},int focus=0);
    static vector<string> adapters();
};
}
