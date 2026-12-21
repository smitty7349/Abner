#include "academy.h"

namespace riven {
namespace {
// The challenge names describe the problem. The Academy also shows the
// selected unit's roster name, so each instruction can focus on the order.
struct Exercise {Kind unit; Brief brief;};
constexpr Exercise exercises[]={
    {Raider,{"Silence the siege gun",
        "Artillery is shelling your depot. Fast raiders deal 70% extra damage to exposed siege guns.",
        "Right-click the enemy artillery. Close the gap and destroy it before your depot falls.",
        "Speed gets a raider behind a slow gun line. Send tanks first if enemy armor guards the guns."}},
    {Tank,{"Hold the ore road",
        "A raider is cutting your metal supply. A tank has the armor and reach to hold a narrow road.",
        "Right-click the raider attacking your extractor. Destroy it while the extractor still stands.",
        "Keep tanks near key ground routes. Pair them with flak trucks when enemy aircraft arrive."}},
    {Truck,{"Cover the factory",
        "A gunship can dismantle your factory. Mobile flak outranges the gunship and fires only at air.",
        "Right-click the gunship. Bring it down before it destroys the factory.",
        "Move flak with your armor. The tanks can handle ground attackers that the truck cannot hit."}},
    {Arty,{"Break the roadblock",
        "A turret has your depot in range. Artillery hits buildings hard from well beyond turret reach.",
        "Right-click the turret itself. Let the gun stop at range and destroy it before the depot falls.",
        "Target the building to keep your distance. Fast moving units take less damage from these shells."}},
    {ShieldPack,{"Catch the next volley",
        "Your factory is under fire. This carrier absorbs up to 240 damage for allies within 8 units.",
        "Right-click your factory to move into cover range. Absorb two hits on its behalf.",
        "A blue flash means the shield took the hit. Pull back between fights so the shield can recharge."}},
    {Boat,{"Hunt below the surface",
        "A submarine is sinking your yard. Gunboats detect nearby subs and hit them for 70% more damage.",
        "Right-click the submarine. Sink it before the shipyard goes down.",
        "Patrol ahead of bigger ships. A battleship can fire over a submarine without ever hitting it."}},
    {Cruiser,{"Guard the shipyard",
        "A gunship is strafing the yard. Cruisers prioritize aircraft and can reach them from 16 units.",
        "Right-click the gunship to bring the cruiser into firing range. Save the yard.",
        "Keep cruisers with slow battleships. Bring a gunboat too, since a cruiser cannot hit submarines."}},
    {Sub,{"Ambush the blockade",
        "Your damaged sub can heal with Tidal Surge. Its torpedoes deal 70% more damage to cruisers.",
        "Press F9 to start repairs, then right-click the cruiser. Sink it before it wrecks your yard.",
        "Surge also speeds and repairs nearby ships. Ambush heavy hulls away from enemy sonar patrols."}},
    {Ship,{"Open the coastal route",
        "A shore battery is draining your scout's shield. A dreadnought can hit land from 30 units out.",
        "Right-click the flak battery on shore. Destroy it before it shoots down your scout.",
        "Coastal fire clears a route for aircraft. Screen the ship with gunboats against submarines."}},
    {Jet,{"Win the air corridor",
        "An enemy gunship is attacking your runway. Interceptors close fast and fight aircraft only.",
        "Right-click the gunship. Intercept it before you lose the airfield.",
        "Intercept threats before they reach your base. A friendly ground unit must still take the post."}},
    {Ferry,{"Land at the island",
        "Only surface units can claim C. This flight carries two tanks and two flak trucks over the water.",
        "Right-click the letter C above the island. Unload inside the ring and watch your squad take C.",
        "A loaded drop brings its own air cover. Get the squad ashore before enemy fighters arrive."}},
    {Gunship,{"Stop the armored push",
        "A tank is shelling your depot. Gunships hit tanks for 70% extra damage and avoid tank fire.",
        "Right-click the attacking tank. Destroy it before it takes out your depot.",
        "Strike isolated armor or hunt submarines. Scout for flak before committing the gunship."}},
    {Bomber,{"Trigger a chain reaction",
        "A damaged reactor powers a tank position. Its blast can knock out nearby armor in a single pass.",
        "Right-click the reactor. Destroy it and the nearby tank before the tank destroys your airfield.",
        "The bomber flies home to rearm after one strike. Keep a runway available for the next pass."}},
    {Behemoth,{"Push through the beachhead",
        "The land flagship has three weapons. It hits land targets hardest while engaging ships and air.",
        "Right-click the tank on the beach. Get all three weapons firing and destroy the tank.",
        "Lead a coastal push with this fortress. Plan a connected land route since it cannot board a ferry."}},
    {Leviathan,{"Split the coastal defense",
        "The amphibious flagship can cross the beach and fire at three forces. Ships draw its main gun.",
        "Right-click the enemy cruiser. Fire on land, sea and air while sinking it.",
        "The ship also carries four aircraft. Land planes aboard to repair them far from your base."}},
    {Tempest,{"Clear the skies over the bay",
        "Tempest crosses open water and hits aircraft hardest while firing at both surface forces.",
        "Right-click the enemy gunship. Engage all three forces and shoot it down.",
        "This air fortress can cover an island landing. Supply ground forces to capture the island."}},
    {Vanguard,{"Break a raider pack",
        "Two raiders threaten your factory. A Vanguard can jump into the pack and slam both at once.",
        "Right-click the marked raider. Let the mech leap in and finish both attackers.",
        "The jump briefly hardens your armor. Aim for a cluster and bring support for the next wave."}},
    {Mole,{"Silence a pillbox",
        "A turret covers the road. The Mole can burrow past its fire and disable it on contact.",
        "Right-click the turret. Get close enough to strike it and shut down its guns.",
        "The shutdown is temporary. Push your armor through while the turret is silent."}},
    {Salvager,{"Rebuild a fallen tank",
        "A tank lies wrecked beyond the ridge. A tier 3 crawler can restore it before the wreck fades.",
        "Right-click the wreck inside the ring. Let the crawler rebuild your tank.",
        "The tank returns damaged. Repair it before combat. Idle crawlers scrap nearby wrecks for metal."}},
    {Fortress,{"Anchor the defense",
        "A tank is hammering the factory. The mobile fortress needs two seconds at rest to deploy.",
        "Right-click the factory. Hold position and let the fortress deploy and absorb enemy fire.",
        "Your shield protected the factory. Stop in cover to deploy before the next attack reaches you."}},
    {Kraken,{"Overwhelm the cruiser",
        "A cruiser is pounding your yard. The Kraken attacks from below with four smaller subs.",
        "Right-click the cruiser. Keep the Kraken in range until its pack sinks the ship.",
        "The pack replaces lost subs. Give it time to recover before the next attack."}},
    {GhostSub,{"Black out the harbor",
        "A coastal turret is firing on the yard. The Ghost sub can jam it from outside gun range.",
        "Right-click the offshore turret. Move within 14 units to disrupt its guns.",
        "Keep the Ghost nearby while the fleet passes. Enemy sonar patrols can hunt it down."}},
    {LandingShip,{"Land a full platoon",
        "Your landing carrier holds eight troops. It can drive straight out of the water onto island C.",
        "Right-click the letter C. Land all eight troops and take the island.",
        "A carrier moves twice the cargo of a dropship. Escort it on the slower crossing."}},
    {Sweeper,{"Sweep the shipping lane",
        "Two Echo mines block the channel. A minesweeper can clear each from seven units away.",
        "Right-click the gold ring in the water. Sweep both mines before your fleet crosses.",
        "Lead with the sweeper. Its scout drone can also spot an ambush ahead of your convoy."}},
    {Phantom,{"Strike the back line",
        "An exposed siege gun is firing on your factory. A Phantom cloaks during its attack run.",
        "Right-click the artillery. Fly in under cloak and knock out the gun before the factory falls.",
        "Strike isolated guns first. Leave the area before the cloak wears off."}},
    {Valkyrie,{"Rescue the column",
        "Your tank needs repairs. A critically damaged flak truck nearby needs evacuation.",
        "Right-click the tank. Keep the Valkyrie nearby to heal it and evacuate the truck.",
        "One aircraft saved both vehicles. Build forward depots to shorten future evacuations."}},
    {Swarm,{"Swarm the heavy armor",
        "A tank has reached the factory. A swarm carrier can attack it with twelve drones from the air.",
        "Right-click the tank. Keep the carrier in range until the drones destroy it.",
        "The drones regenerate. Keep their carrier clear of flak while they attack ground forces."}},
    {Eclipse,{"Deny the enemy a view",
        "An enemy satellite watches the siege gun. Your Eclipse can cut the pass and fire from orbit.",
        "Right-click the artillery. Intercept the satellite pass and destroy the siege gun.",
        "The pass ended early. Protect the Eclipse with fighters while its beam recharges."}}
};
static_assert(std::size(exercises)+1==std::size(academyUnits));
}
const Brief& unitBrief(Kind kind){
    for(auto& entry:exercises)if(entry.unit==kind)return entry.brief;
    assert(false&&"Missing unit drill");
    return exercises[0].brief;
}

void startDrill(Game& g,Kind kind,Drill& d){
    d={};
    // All stages use Riven Sound's normal shore, vision, power and terrain.
    // The ally spots the threat and draws its fire until the player intervenes.
    auto defend=[&](V start,Kind enemy,V at,Kind ally,V guard){
        d.player=g.add(0,kind,start).id;
        auto& friendUnit=g.add(0,ally,guard);
        auto& rival=g.add(1,enemy,at);
        d.enemy=rival.id;d.ally=friendUnit.id;d.target=rival.p;

    };
    switch(kind){
    case Raider:
        defend({66,102},Arty,{81,102},Depot,{88,102});
        g.get(d.enemy)->cd=spec[Arty].delay;
        break;
    case Tank:
        defend({77,99},Raider,{93,99},Mine,{99,99});
        g.add(0,ShieldPack,{104,99});
        break;
    case Truck:defend({60,100},Gunship,{92,100},Factory,{78,100});break;
    case Arty:defend({55,104},Turret,{86,104},Depot,{78,104});break;
    case ShieldPack:
        defend({62,100},Tank,{96,100},Factory,{82,100});
        d.target=g.get(d.ally)->p;
        d.value=g.get(d.player)->shield;
        break;
    case Boat:defend({34,60},Sub,{48,60},Yard,{58,60});break;
    case Cruiser:defend({33,60},Gunship,{60,60},Yard,{51,60});break;
    case Sub:
        defend({34,60},Cruiser,{49,60},Yard,{60,60});
        g.get(d.player)->hp=90;
        break;
    case Ship:
        defend({60,67},Flak,{88,89},Jet,{86,83});
        g.add(0,ShieldHub,{96,85});
        break;
    case Jet:defend({58,102},Gunship,{93,102},Field,{79,102});break;
    case LandingShip:case Ferry:{
        auto& ferry=g.add(0,kind,{72,60});
        d.player=ferry.id;ferry.loading=true;
        for(int i=0;i<ferry.seats();++i)g.add(0,dropSquad[i%dropSquad.size()],ferry.p).carrier=ferry.id;
        d.target=g.beacons[2].p;
        d.enemy=g.add(1,Raider,d.target+V{3,0}).id;
        // The defenders already control C. Dropping onto shore elsewhere
        // cannot earn credit without actually retaking the island.
        g.beacons[2].owner=1;g.beacons[2].claim=-1;
        break;
    }
    case Gunship:defend({62,102},Tank,{84,102},Depot,{92,102});break;
    case Bomber:{
        defend({65,102},Power,{88,102},Field,{79,102});
        g.get(d.enemy)->hp=165;
        auto& tank=g.add(1,Tank,{88,98});
        d.extra=tank.id;

        break;
    }
    case Behemoth:
        defend({72,85},Tank,{102,84},Factory,{110,84});
        g.add(1,Boat,{95,71});g.add(1,Gunship,{96,88});
        break;
    case Leviathan:
        defend({39,60},Cruiser,{74,60},Yard,{80,60});
        g.add(1,Tank,{66,81});g.add(1,Gunship,{67,67});
        break;
    case Tempest:
        defend({51,66},Gunship,{80,66},Yard,{88,70});
        g.add(1,Boat,{73,61});g.add(1,Tank,{70,81});
        break;
    case Vanguard:{
        defend({62,100},Raider,{85,100},Factory,{91,100});
        auto& second=g.add(1,Raider,{86,103});
        d.extra=second.id;
        break;
    }
    case Mole:defend({60,101},Turret,{82,101},Factory,{90,101});break;
    case Salvager:{
        auto& crawler=g.add(0,Salvager,{60,102});
        crawler.tier=3;d.player=crawler.id;
        d.target=g.nav.snap({83,102},Land);
        d.extra=++g.serial;
        g.recovery.wrecks.push_back({d.extra,Tank,d.target,g.ticks+Recovery::lifetime,0,1});
        break;
    }
    case Fortress:
        defend({58,100},Tank,{90,100},Factory,{82,100});
        d.target=g.get(d.ally)->p;
        break;
    case Kraken:defend({30,60},Cruiser,{59,60},Yard,{68,60});break;
    case GhostSub:defend({30,60},Turret,{56,60},Yard,{64,60});break;
    case Sweeper:
        d.player=g.add(0,Sweeper,{34,60}).id;
        d.target={58,60};
        g.pulses.push_back({{50,60},1,true});
        g.pulses.push_back({d.target,1,true});
        break;
    case Phantom:case Eclipse:
        defend({55,100},Arty,{87,100},Factory,{95,100});
        g.get(d.enemy)->cd=spec[Arty].delay;
        break;
    case Valkyrie:{
        d.player=g.add(0,Valkyrie,{60,102}).id;
        auto& tank=g.add(0,Tank,{84,102});
        d.ally=tank.id;d.target=tank.p;tank.hp=150;
        auto& truck=g.add(0,Truck,{84,106});
        d.extra=truck.id;truck.hp=12;
        g.add(0,Depot,{58,102});
        break;
    }
    case Swarm:defend({58,100},Tank,{86,100},Factory,{94,100});break;
    default:assert(false&&"Missing unit drill");return;
    }
    g.economy();
    if(g.team[0].freePower()<0){g.add(0,Power,{40,99});g.economy();}
    g.scan();
    // Resolve the actual sight picture before assigning the attackers.
    if(auto* guard=g.get(d.ally))for(int id:{d.enemy,d.extra}){
        auto* rival=g.get(id);
        if(rival&&g.canHit(*rival,*guard))
            g.command(*rival,guard->p,false,g.seen(*guard,rival->side)==2?guard->id:0);
    }
    for(auto& e:g.all)g.clearGround(e);
}

int stepDrill(Game& g,Kind kind,Drill& d){
    auto* player=g.get(d.player);
    auto* enemy=g.get(d.enemy);
    auto* ally=g.get(d.ally);
    if(!player||(d.ally&&!ally))return -1;
    if(transport(kind)){
        if(g.armies[0].landings>=player->seats()&&g.beacons[2].owner==0)return 1;
        return g.find(0,Tank,false)||g.find(0,Truck,false)?0:-1;
    }
    if(kind==Salvager){
        for(const auto& unit:g.all)if(!unit.side&&unit.k==Tank&&unit.rebuilt&&unit.up())return 1;
        for(const auto& wreck:g.recovery.wrecks)if(wreck.id==d.extra)return 0;
        return -1;
    }
    if(kind==Mole||kind==GhostSub)return enemy?enemy->disabledUntil>g.ticks:-1;
    if(kind==Fortress){
        if(player->deployed&&ally->absorbed>0)return 1;
        return enemy?0:-1;
    }
    if(kind==Sweeper){
        if(player->hp<player->type().hp)return -1;
        return g.pulses.empty()&&dist(player->p,d.target)<8;
    }
    if(kind==Valkyrie){
        auto* truck=g.get(d.extra);
        if(!truck)return -1;
        return player->abilityReady>0&&truck->up()&&ally->hp>=ally->type().hp&&dist(truck->p,d.target)>12;
    }
    if(kind==Eclipse){
        // Trigger the enemy pass on approach so a late start cannot win by expiry.
        auto& pass=g.team[1].satellites[int(Satellite::Recon)];
        if(!d.stamp&&player->moving){
            d.stamp=g.ticks+satelliteSpecs[0].seconds*ticksPerSecond;
            pass={d.target,d.stamp,g.ticks+satelliteSpecs[0].cooldown*ticksPerSecond};
        }
        if(d.stamp&&pass.until<d.stamp)d.phase=1;
        if(!enemy)return d.phase?1:-1;
        return d.stamp&&g.ticks>=d.stamp&&!d.phase?-1:0;
    }
    if(kind==ShieldPack){
        if(ally->absorbed>0&&player->shield<d.value)++d.phase;
        d.value=player->shield;
        if(d.phase>=2)return 1;
        return enemy?0:-1;
    }
    if(enemy)d.target=enemy->p;
    if(flagship(kind)){
        if(player->landCd>0)d.phase|=1;
        if(player->waterCd>0)d.phase|=2;
        if(player->airCd>0)d.phase|=4;
    }else if(kind==Vanguard||kind==Phantom){
        if(player->abilityUntil>g.ticks)d.phase=1;
        if(kind==Vanguard)if(auto* other=g.get(d.extra)){
            if(!enemy)d.target=other->p;
            return 0;
        }
    }else if(kind==Kraken||kind==Swarm){
        if(player->drones>0&&player->cd>0)d.phase=1;
    }else if(player->cd>0)d.phase=1;
    if(enemy)return 0;
    if(kind==Sub&&player->tideReady==0){d.target=player->p;return 0;}
    if(kind==Bomber&&g.get(d.extra))return -1;
    return d.phase==(flagship(kind)?7:1)?1:-1;
}
}
