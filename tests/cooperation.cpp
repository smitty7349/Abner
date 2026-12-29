#include "partner.h"
#include <cassert>
#include <iostream>
#include <thread>
using namespace riven;
#include "multi_room.h"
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
    {
        auto& leader=g.add(0,Ferry,{40,98});
        auto& jet=g.add(0,Jet,{34,99});
        auto& tank=*g.get(unit);
        assert(g.command(leader,{48,96}));
        wing.send({unit,leader.id,jet.id},partnerFollow,leader.p,leader.id);cycle(30);
        assert(wing.lastOrder==2&&!leader.orders.empty()&&!leader.loading);
        assert(g.following(tank)==&leader&&g.following(jet)==&leader&&!tank.boarding());
        for(int i=0;i<150;++i)g.step();
        assert(g.following(jet)==&leader&&dist(jet.p,leader.p)<6);
        assert(g.command(leader,{32,96}));
        for(int i=0;i<150;++i)g.step();
        assert(g.following(jet)==&leader&&dist(jet.p,leader.p)<6);
        assert(!g.followGroup(0,jet.id,{leader.id}).added);
        assert(!g.followGroup(0,rival,{jet.id}).added);
        assert(!g.followGroup(0,home,{jet.id}).added);
        assert(!g.followGroup(0,999999,{jet.id}).added);
        assert(g.command(jet,{60,96})&&!g.following(jet));
    }
    g.winner=0;cycle(32);assert(client.winner==0);
    std::cout<<"3D LAN loopback: invitation, fog, unit patrol, authority, training, reconnection and result passed.\n";

    wing.close("");cycle(10);room.close("");
    g.nav.load(MapId::Sound);g.lineup(0);g.stationary=true;
    g.reset(MatchMode::Blitz,MatchRules{20,900,0,1150,120});
    g.bots[0]=g.bots[1]=false;
    g.team[0].metal=2222;
    home=g.find(0,HQ)->id;rival=g.find(1,HQ)->id;
    auto west=g.nav.home(0),east=g.nav.home(1);
    g.field.scars={{west,2.5f},{east,2.5f}};
    g.cover[g.nav.cell(west)].cleared=true;
    g.fx.push_back({west,west,1,1,.2f,.3f,0,false});
    g.fx.push_back({east,east,1,1,.2f,.3f,1,false});
    assert(room.open(true,"127.0.0.1","",true));
    assert(wing.open(false,room.ip,room.code));cycle(50);
    assert(wing.received&&room.joined&&wing.duel&&room.seat()==0&&wing.seat()==1);
    assert(!wing.live()&&!room.live()&&client.stationary&&client.get(rival)->fixed&&!client.get(home));
    assert(client.field.scars.size()==1&&dist(client.field.scars[0].p,east)<.01f);
    assert(client.fx.size()==1&&client.fx[0].side==1);
    assert(client.team[1].metal==1150&&client.team[0].metal!=2222&&client.rules.points==900);
    assert(client.seams.size()==g.seams.size()&&dist(client.seams.back(),g.seams.back())<.01f);
    wing.setReady(true);cycle(12);
    assert(room.ready[1]&&wing.ready[1]&&!room.live()&&!wing.live());
    room.order(g,{home},100+Engineer);wing.order(client,{rival},100+Engineer);
    assert(g.get(home)->queue.empty()&&g.get(rival)->queue.empty());
    room.setReady(true);cycle(12);
    assert(room.live()&&wing.live());
    wing.setReady(false);room.setReady(false);cycle(12);
    assert(room.live()&&wing.live());

    // Both sides must pass the same ownership, visibility and spending checks.
    room.order(g,{rival},100+Engineer);
    wing.order(client,{home},100+Engineer);cycle(12);
    assert(!room.lastOrder&&!wing.lastOrder&&!wing.feedback.empty());
    assert(g.get(home)->queue.empty()&&g.get(rival)->queue.empty());
    wing.order(client,{rival},0,west,home);cycle(12);
    assert(!wing.lastOrder&&g.get(rival)->rally.empty());
    room.order(g,{home},100+Engineer);
    wing.order(client,{rival},100+Engineer);cycle(12);
    assert(room.lastOrder==1&&wing.lastOrder==1);
    assert(g.get(home)->queue.size()==1&&client.get(rival)->queue.size()==1);
    assert(client.team[1].metal==g.team[1].metal&&client.team[1].freePower()==g.team[1].freePower());
    assert(g.team[1].metal<1150&&g.team[0].metal<2222);
    wing.order(client,{rival},5);cycle(12);
    assert(client.get(rival)->queue.empty()&&g.team[1].metal==1150);
    wing.order(client,{rival},4);cycle(12);
    assert(client.get(rival)->tier==2&&g.get(home)->tier==1);
    g.team[1].metal=0;
    g.add(1,Core,east+V{0,9});g.economy();
    wing.order(client,{rival},4);cycle(12);
    assert(client.get(rival)->upgradePending);
    wing.order(client,{rival},4);cycle(12);
    assert(!client.get(rival)->upgradePending);
    g.team[1].metal=10000;
    wing.order(client,{rival},100+Engineer);cycle(12);
    assert(g.get(rival)->queue.size()==1);
    wing.order(client,{rival},0,east+V{0,14});cycle(12);
    assert(g.get(rival)->rally.size()==1);
    for(int i=0;i<360;++i)g.step();
    cycle(20);
    auto* worker=g.find(1,Engineer);
    assert(worker&&client.get(worker->id)&&g.find(0,Engineer)&&!client.get(home));
    wing.order(client,{worker->id},3);cycle(12);
    assert(worker->orders.empty());
    wing.order(client,{worker->id},10,g.seams[g.seamsPerSide]);cycle(12);
    assert(wing.lastOrder==1&&g.find(1,Mine,false)&&!g.find(0,Mine,false));

    // Unsupported production and loaded payloads never spend metal.
    float protectedMetal=g.team[1].metal;
    wing.order(client,{rival},100+Bomber);
    wing.order(client,{rival},200+Engineer);cycle(12);
    assert(!wing.lastOrder&&!wing.feedback.empty()&&g.get(rival)->queue.empty());
    assert(g.team[1].metal==protectedMetal);
    // Optical identification permits contact, but never discloses enemy queues.
    auto scout=g.add(1,Jet,west+V{3,3}).id;
    room.order(g,{home},100+Engineer);
    g.scan();cycle(12);
    assert(client.get(home)&&client.seen(*client.get(home),1)==2);
    assert(client.get(home)->queue.empty()&&!g.get(home)->queue.empty());
    g.get(scout)->p=east;g.scan();cycle(12);
    assert(!client.get(home));
    auto center=g.beacons[2].p;
    int ship=g.add(1,Boat,center+V{0,14}).id;
    wing.order(client,{ship},0,center);cycle(12);
    assert(wing.lastOrder==1&&g.get(ship)->orders.front().beacon==2);
    auto hangar=g.add(1,Field,east+V{9,9}).id;
    for(int n=1;n<=4;++n)g.add(1,Power,east+V{n*6.f,8});
    g.economy();
    wing.order(client,{hangar},200+Ferry);cycle(12);
    assert(wing.lastOrder==1&&client.get(hangar)->queue.front().loaded);
    assert(client.get(hangar)->queue.front().cargo.size()==4);
    auto& ferry=g.add(1,Ferry,east);
    ferry.loading=true;
    g.add(1,Tank,east).carrier=ferry.id;
    cycle(12);
    assert(wing.passengers(client,*client.get(ferry.id))==1&&room.passengers(g,ferry)==1);
    wing.order(client,{ferry.id},0,center);cycle(12);
    assert(ferry.hasDrop&&ferry.dropBeacon==2&&client.get(ferry.id)->hasDrop);

    // Rapid valid input must not disconnect the guest or exceed production limits.
    for(int i=0;i<80;++i)wing.send({rival},100+Engineer);
    cycle(16);
    assert(wing.live()&&room.live()&&g.get(rival)->queue.size()==30&&client.get(rival)->queue.size()==30);
    float before=g.team[1].metal;
    wing.close("");cycle(12);
    assert(room.wire&&!room.joined&&!room.ready[0]&&!room.ready[1]);
    assert(wing.open(false,room.ip,room.code));cycle(30);
    assert(wing.received&&!wing.live()&&!room.live()&&client.ticks==g.ticks&&client.get(rival)->queue.size()==30);
    assert(g.team[1].metal==before);
    room.setReady(true);wing.setReady(true);cycle(12);
    assert(wing.live()&&room.live());
    g.winner=1;cycle(12);assert(client.winner==1);
    std::cout<<"3D duel: seats, readiness, fog, economy, training, upgrades, capture, transport and reconnect passed.\n";

    for(bool frontier:{false,true}){
        wing.close("");cycle(12);room.close("");
        g.nav.load(frontier?MapId::Delta:MapId::Divide,4132,frontier);
        g.lineup(0);g.stationary=true;
        g.reset(frontier?MatchMode::Frontier:MatchMode::Hill);
        g.bots[1]=false;
        g.team[1].outpostTicks=4882;g.team[1].hillTicks=991;
        g.beacons[2].owner=1;g.beacons[2].contested=true;
        g.beacons[2].claim=frontier?.8f:-.8f;
        assert(room.open(true,"127.0.0.1","",true));
        assert(wing.open(false,room.ip,room.code));cycle(45);
        assert(wing.received&&client.mode==g.mode&&client.players==2&&client.nav.colossal==frontier);
        assert(client.team[1].outpostTicks==4882&&client.team[1].hillTicks==991);
        assert(client.beacons.size()==g.beacons.size()&&client.beacons[2].contested&&client.beacons[2].owner==1);
        assert(client.beacons[2].claim==g.beacons[2].claim&&client.seams.size()==g.seams.size());
        assert(client.find(1,HQ)&&!client.find(0,HQ));
        room.setReady(true);wing.setReady(true);cycle(12);
        assert(wing.live()&&room.live());
        g.winner=frontier?4:2;cycle(12);
        assert(client.winner==g.winner);
    }
    std::cout<<"Hill and Colossal Frontier duel maps, deposits, scores, contacts and draws passed.\n";
    wing.close("");room.close("");
    checkPrivateRoom(2,15);
    checkPrivateRoom(3,15);
    checkPrivateRoom(3,5);
    checkPrivateRoom(3,3);
    checkPrivateRoom(1,5);
    checkPrivateRoom(2,1);
}
