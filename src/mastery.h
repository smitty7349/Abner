#pragma once
// Included inside namespace riven after StrategicDesk. The scenario runner
// owns the kit and rank. A standard skirmish never invokes the perks.
inline const char* masteryPerk(int kit){
    constexpr const char* labels[]={
        "Standard forces. No mastery bonus.",
        "A deployed salvage crawler delivers bonus metal every 15s.",
        "Engineers repair nearby structures every 5s.",
        "Moving warships repair their hulls every 3s.",
        "Aircraft reload faster in flight.",
        "Forward raider calls prepaid recon. Needs tier 2 Core and 6 power.",
        "Stationary artillery reloads faster, including Skyfall.",
        "Troops at posts gain temporary damage protection every 12s."
    };
    static_assert(std::size(labels)==std::size(StrategicDesk::branches));
    return labels[kit>=0&&kit<int(std::size(labels))?kit:0];
}

inline void masteryStep(Game& g,int kit,int rank){
    // Integer simulation intervals make a pause or a change in game speed
    // independent of the bonus schedule. No rank or profile fields are written.
    if(g.ticks<=0||g.ticks%ticksPerSecond||rank<1||rank>10||g.winner>=0||g.practice||g.bots[0])return;
    int seconds=g.ticks/ticksPerSecond;
    auto ready=[&](const Entity& u){
        return u.side==0&&u.wing==0&&u.up()&&!u.reboot&&u.disabledUntil<=g.ticks;
    };
    auto repair=[](Entity& u,int amount){
        if(u.hp>=u.type().hp)return;
        u.hp=min(u.type().hp,u.hp+amount);
        u.repairFlash=.5f;
    };
    switch(kit){
    case 1:
        if(seconds%15)return;
        for(auto& u:g.all)if(u.k==Salvager&&ready(u)){
            int amount=5+rank*2;
            g.team[0].metal+=amount;
            g.pickups.push_back({u.p,amount,g.time+1.5f});
            break; // One delivery per side regardless of crawler count.
        }
        break;
    case 2:
        if(seconds%5)return;
        for(auto& site:g.all){
            if(site.mobile()||!ready(site)||site.hp>=site.type().hp)continue;
            for(auto& worker:g.all)if(worker.k==Engineer&&ready(worker)&&sq(site.p-worker.p)<=12*12){
                repair(site,6+rank*2);
                break;
            }
        }
        break;
    case 3:
        if(seconds%3)return;
        for(auto& ship:g.all)if(ship.moving&&ready(ship)&&
            (ship.type().domain==Sea||((ship.k==Leviathan||ship.k==LandingShip)&&g.targetClass(ship)==OnWater)))
            repair(ship,2+rank);
        break;
    case 4:
        for(auto& plane:g.all)if(plane.plane()&&ready(plane)&&!plane.returning){
            auto reload=[&](float& cd){if(cd>0)cd=max(0.f,cd-.02f*rank);};
            reload(plane.cd);
            if(plane.k==Tempest){reload(plane.landCd);reload(plane.waterCd);reload(plane.airCd);}
        }
        break;
    case 5:{
        // Use only a friendly position. A normal prepaid satellite honors
        // active passes, jammers, submarine concealment and orbital cooldown.
        if(seconds%15)return;
        const Entity* scout=nullptr;
        float farthest=0;
        V home=g.nav.home(0);
        for(const auto& u:g.all)if(u.k==Raider&&ready(u)){
            float distance=sq(u.p-home);
            if(distance>farthest){scout=&u;farthest=distance;}
        }
        if(scout&&g.callSatellite(0,Satellite::Recon,scout->p,true).empty())
            g.team[0].satellites[int(Satellite::Recon)].until+=rank*ticksPerSecond;
        break;
    }
    case 6:
        for(auto& gun:g.all)if(gun.k==Arty&&!gun.moving&&ready(gun)&&gun.cd>0)
            gun.cd=max(0.f,gun.cd-.03f*rank);
        break;
    case 7:
        if(seconds%12)return;
        for(auto& u:g.all)if(ready(u)&&captureWeight(u.k,u.fixed)&&trainedUnit(u.k)){
            for(auto& post:g.beacons)if(sq(post.p-u.p)<=Beacon::radius*Beacon::radius){
                u.guardUntil=max(u.guardUntil,g.ticks+(2+rank)*ticksPerSecond/2);
                u.absorbed=.4f;
                break;
            }
        }
        break;
    }
}
