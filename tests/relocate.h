#pragma once
#include "../src/game.h"

static void relocateTests(){
    using namespace riven;
    {
        Game g;
        auto& tank=g.add(0,Tank,{48,100});
        auto& companion=g.add(0,Truck,{52,100});
        auto& enemy=g.add(1,Tank,{58,100});
        V from=tank.p,at=from+V{0,6};
        tank.hp=23;tank.moving=true;
        assert(g.command(tank,{70,100}));
        assert(relocateCost(tank)==27);
        assert(!g.relocate(*g.find(0,HQ),at,true).empty()&&!g.relocate(enemy,at,true).empty());
        auto blocked=[&](V p){assert(!g.relocate(tank,p,true).empty());};
        blocked(from);blocked(from+V{17,0});blocked(companion.p);
        tank.wave=3;blocked(at);tank.wave=0;
        assert(g.pairUnits(tank,companion).empty());
        blocked(at);g.unpair(tank);
        assert(g.command(tank,{68,100})&&g.command(companion,{72,100}));
        g.team[0].metal=26;blocked(at);
        g.team[0].metal=27;
        assert(g.relocate(tank,at,false).empty()&&tank.orders.size()==1&&sq(tank.p-from)==0);
        assert(g.relocate(tank,at,true).empty()&&sq(tank.p-at)==0&&g.team[0].metal==0);
        assert(tank.hp==23&&!tank.moving&&tank.orders.empty()&&companion.orders.size()==1);
        assert(!g.team[0].recovered());
    }
    {
        Game g;g.seams.clear();
        auto& factory=g.add(0,Factory,{54,104});
        auto& engineer=g.add(0,Engineer,{40,102});
        g.economy();
        assert(g.enqueue(factory,Tank).empty()&&g.command(factory,{64,108}));
        factory.tier=2;factory.built=2.5f;factory.hp=234;
        // The shifted footprint overlaps the old site, but nothing else.
        V p{56.4f,104.4f};
        int power=g.team[0].reserved;
        float metal=g.team[0].metal;
        assert(g.relocate(factory,p,false).empty()&&p.x==56&&p.z==104);
        assert(g.team[0].metal==metal&&factory.p.x==54);
        assert(g.relocate(factory,p,true).empty()&&factory.p.x==56&&g.team[0].metal==metal-53);
        assert(factory.hp==234&&factory.tier==2&&factory.built==2.5f&&factory.queue.size()==1);
        assert(factory.rally.size()==1&&g.team[0].reserved==power);
        V other{66,104};
        engineer.orders.push_back({other,0,false,-1,true,Power});
        assert(!g.relocate(factory,other,true).empty());
        V spot{44,106};
        assert(!g.relocate(engineer,spot,true).empty()&&engineer.orders.size()==1);
        engineer.orders.clear();
        auto& hidden=g.add(1,Power,other);hidden.sight=0;
        assert(g.relocate(factory,other,false).empty());
        assert(!g.relocate(factory,other,true).empty()&&g.team[0].metal==metal-53);
        hidden.sight=2;assert(!g.relocate(factory,other,false).empty());
        factory.progress=.8f;assert(!g.relocate(factory,p,true).empty());
    }
    {
        Game g;g.reset(MatchMode::Flags);
        auto& tank=g.add(0,Tank,{48,100});
        auto& ferry=g.add(0,Ferry,tank.p);
        V p{50,104};
        g.flags[1].carrier=tank.id;assert(!g.relocate(tank,p,true).empty());
        g.flags[1].reset();assert(g.board(tank,ferry).empty());
        assert(!g.relocate(tank,p,true).empty()&&!g.relocate(ferry,p,true).empty());
        g.shuttle(ferry);
        assert(tank.carrier==ferry.id&&!g.relocate(tank,p,true).empty()&&!g.relocate(ferry,p,true).empty());
        auto& ship=g.add(0,Leviathan,g.harbor[0]);
        auto& jet=g.add(0,Jet,ship.p);
        p=ship.p+V{4,0};
        assert(g.land(jet,ship).empty());
        assert(!g.relocate(ship,p,true).empty()&&!g.relocate(jet,p,true).empty());
    }
    {
        Game g;
        // Two clear sites either side of Riven Sound's southwest shoreline.
        V land{46,96},sea{46,81};
        assert(g.nav.coast(land)>3&&g.nav.coast(sea)<-3);
        auto& scout=g.add(0,Boat,sea);
        auto& tank=g.add(0,Tank,land);
        assert(relocateCost(scout)==20);
        V p=land;assert(!g.relocate(scout,p,true).empty());
        p=sea;assert(!g.relocate(tank,p,true).empty());
        scout.hp=tank.hp=0;
        g.seams={land,sea};
        auto& mine=g.add(0,Mine,land);g.economy();
        float income=g.team[0].income;
        p=sea+V{.5f,0};
        assert(g.relocate(mine,p,true).empty()&&sq(p-sea)==0&&mine.wet);
        assert(mine.model()==Rig&&g.team[0].income==income+2);
    }
    std::cout<<"Paid relocation, footprints, dropship and deck reservations, queues and terrain passed\n";
}
