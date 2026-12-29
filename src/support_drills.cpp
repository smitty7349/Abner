#include "academy.h"

namespace riven {
namespace {
enum Support { Guard=17,Ambush,Sounding,Restore,Aurora,Strike,Reinforce };
constexpr Brief lessons[]={
    {"Hold the reactor",
     "Two raiders are waiting to rush your power grid. A turret can hold this narrow road.",
     "Press B then 0. Click the gold ring to build a turret. Keep the reactor standing.",
     "The turret held the road without tying down a tank. Cover the sky separately with flak."},
    {"Trap the next raider",
     "A scout is about to rush your reactor. A single Pulse mine can stop it on the approach.",
     "Press K and click the gold ring. Watch the mine trigger when the raider crosses it.",
     "Pulse is spent after one blast. Replace it for the next wave. Water placements become Echo mines."},
    {"Find the silent hunter",
     "A submarine threatens the yard. Sonar can reveal it before your gunship gets close.",
     "B then 7. Build sonar on the ring. When complete, press Ctrl+V and right-click the revealed sub.",
     "Sonar located the sub. The strike gunship could hit it without taking torpedo fire."},
    {"Save the damaged turret",
     "An engineer can mend a damaged defense in place, even as it fights the next raider.",
     "Right-click the damaged turret with your engineer. Stay until it reaches full health.",
     "Repairs kept the turret firing. Send an engineer back after raids to save rebuilding costs."},
    {"Shield an exposed outpost",
     "Two tanks face off at A. The station has enough charge for a shield over your defender.",
     "Press Ctrl+O, A, then 8 for Aurora. Press Enter to return to A. Hold the line against the tank.",
     "Aurora cut incoming damage by 25% for 20 seconds. It needs a post you control and four charges."},
    {"Break the blockade",
     "Enemy flak and a turret guard the road. Your tier 3 Tech Core has a tactical nuke ready.",
     "Click Choose target, click the gold ring, then Confirm launch. Keep the friendly scout clear.",
     "The blast hit both defenses. Wait out 45 seconds of fallout before moving troops through."},
    {"Tip the balance at A",
     "Your engineer and their shield carrier each count for one. A tank adds two and breaks the tie.",
     "Right-click the A marker with the selected tank. Keep it inside the ring until A turns cyan.",
     "Extra capture weight flipped A. Aircraft can protect the ring but cannot claim it."}
};
static_assert(sizeof(lessons)/sizeof(*lessons)==Reinforce-Guard+1);
}

const Brief& supportBrief(int id){
    assert(id>=Guard&&id<=Reinforce);
    return lessons[id-Guard];
}

void startSupport(Game& g,int id,Drill& d){
    d={};
    auto& post=g.beacons[0];
    switch(id){
    case Guard:case Ambush:case Restore:
        d.target={55,101};
        d.player=g.add(0,Engineer,{51,105}).id;
        d.enemy=g.add(1,Raider,{68,101}).id;
        if(id==Restore){
            auto& turret=g.add(0,Turret,d.target);
            turret.hp=167;
            d.ally=turret.id;
        }else{
            d.ally=g.add(0,Power,{46,100}).id;
            if(id==Guard)d.extra=g.add(1,Raider,{69,104}).id;
        }
        break;
    case Sounding:
        d.target={32,66};
        d.player=g.add(0,Engineer,{30,71}).id;
        d.ally=g.add(0,Yard,{40,66}).id;
        d.extra=g.add(0,Gunship,{34,60}).id;
        d.enemy=g.add(1,Sub,{56,65}).id;
        break;
    case Aurora:
        d.target=post.p;
        post.owner=0;post.claim=1;
        g.add(0,Core,{44,98});
        g.space.ports[0].collectors=1;
        g.space.ports[0].charge=4;
        d.player=g.add(0,Tank,post.p).id;
        d.enemy=g.add(1,Tank,post.p-V{15,0}).id;
        break;
    case Strike:
        d.target={64,100};
        g.add(0,Power,{20,108});g.add(0,Power,{30,108});
        d.player=g.add(0,Core,{43,99}).id;
        g.get(d.player)->tier=3;
        g.team[0].nuke={NukeStage::Ready,d.player};
        d.enemy=g.add(1,Flak,{60,100}).id;
        d.extra=g.add(1,Turret,{67,101}).id;
        d.ally=g.add(0,Jet,{51,85}).id;
        break;
    case Reinforce:
        d.target=post.p;
        post.owner=1;post.claim=-1;
        d.player=g.add(0,Tank,post.p-V{15,0}).id;
        d.ally=g.add(0,Engineer,post.p-V{4,0}).id;
        d.enemy=g.add(1,ShieldPack,post.p+V{4,0}).id;
        break;
    }
    g.economy();g.scan();
}

int stepSupport(Game& g,int id,Drill& d){
    auto* player=g.get(d.player);
    auto* enemy=g.get(d.enemy);
    auto* ally=g.get(d.ally);
    if(!player||(d.ally&&!ally))return -1;
    // Launch the drill's counterattack only once the player has acted.
    // From here the normal movement, visibility and combat rules decide it.
    auto attack=[&](Entity& target){
        if(enemy)g.command(*enemy,target.p,false,g.seen(target,enemy->side)==2?target.id:0);
        d.phase=1;
    };
    switch(id){
    case Guard:
        if(!d.phase){
            for(auto& e:g.all)if(!e.side&&e.k==Turret&&e.up()&&dist(e.p,d.target)<5){
                attack(*ally);
                if(auto* other=g.get(d.extra))g.command(*other,ally->p,false,g.seen(*ally,other->side)==2?ally->id:0);
                break;
            }
        }
        return d.phase&&!enemy&&!g.get(d.extra);
    case Ambush:
        if(!d.phase){
            for(auto& tile:g.pulses)if(!tile.side&&!tile.stasis&&dist(tile.p,d.target)<4){
                attack(*ally);
                break;
            }
        }
        if(!enemy){
            for(auto& fx:g.fx)if(d.phase&&fx.burst&&!fx.side&&fx.y2==pulseRadius&&
                    dist(fx.a,d.target)<4)return 1;
            return -1;
        }
        break;
    case Sounding:
        if(!g.get(d.extra))return -1;
        if(!enemy)return d.phase?1:-1;
        if(!d.phase&&g.seen(*enemy,0)==2){
            for(auto& e:g.all)if(!e.side&&e.k==Radar&&e.up()&&dist(e.p,d.target)<5){
                attack(*ally);
                break;
            }
        }
        if(d.phase)d.target=enemy->p;
        break;
    case Restore:
        if(!d.phase&&ally->repairFlash>0)attack(*ally);
        return d.phase&&!enemy&&ally->hp==ally->type().hp;
    case Aurora:
        if(!d.phase&&g.space.protectedAt(g,0,player->p))attack(*player);
        if(d.phase&&player->absorbed>0)d.phase=2;
        if(!enemy)return d.phase==2&&g.beacons[0].owner==0?1:-1;
        break;
    case Strike:
        if(g.team[0].nuke.stage==NukeStage::Incoming)d.phase=1;
        if(d.phase&&g.team[0].nuke.stage==NukeStage::Idle){
            if(!d.stamp)d.stamp=g.ticks;
            if(g.ticks-d.stamp>=2*ticksPerSecond)return !enemy&&!g.get(d.extra)?1:-1;
        }
        break;
    case Reinforce:
        return g.beacons[0].owner==0&&dist(player->p,d.target)<=Beacon::radius;
    }
    return 0;
}
}
