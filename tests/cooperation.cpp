#include "partner.h"
#include <cassert>
#include <iostream>
#include <thread>
using namespace riven;
int main(){
    Game g,client;
    Partner room,wing;
    g.stationary=true;g.reset(false);g.bots[1]=false;
    int home=g.find(0,HQ)->id,rival=g.find(1,HQ)->id;
    int unit=g.add(0,Tank,{40,99}).id;
    g.scan();
    g.career.setClimate(2,3);
    g.field.scars.push_back({{40,99},2.5f});
    g.cover[g.nav.cell({40,99})].cleared=true;
    g.fx.push_back({{40,99},{41,99},1,1,.2f,.3f,0,false});
    assert(g.seen(*g.get(rival),0)!=2);
    assert(room.open(true,"127.0.0.1",""));
    auto cycle=[&](int n){
        for(int i=0;i<n;++i){
            room.pump(g,.02f);wing.pump(client,.02f);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };
    assert(wing.open(false,room.ip,room.code=="12345678"?"11111111":"12345678"));
    cycle(50);assert(!wing.wire&&room.wire&&!room.joined);
    assert(wing.open(false,room.ip,room.code));cycle(50);
    assert(wing.received&&room.joined&&client.get(unit)&&!client.get(rival));
    assert(client.field.scars.size()==1&&client.fx.size()==1);
    assert(client.career.lightMode==3&&client.career.weatherMode()==2);
    wing.send({unit},1,{42,98});cycle(20);assert(g.get(unit)->orders.size()==2);
    wing.send({rival},100+Engineer);cycle(20);assert(g.get(rival)->queue.empty());
    wing.send({home},100+Engineer);cycle(20);assert(g.get(home)->queue.size()==1&&room.issued==2);
    for(int n=0;n<400;++n)g.step();
    cycle(40);
    assert(wing.received&&client.ticks==g.ticks&&client.find(0,Engineer));
    wing.close("Leaving");cycle(20);assert(room.wire&&!room.joined);
    assert(wing.open(false,room.ip,room.code));cycle(50);
    assert(wing.received&&client.find(0,Engineer)&&g.get(home)->queue.empty());
    g.winner=0;cycle(32);assert(client.winner==0);
    std::cout<<"3D LAN loopback: invitation, fog, unit patrol, authority, training, reconnection and result passed.\n";
}
