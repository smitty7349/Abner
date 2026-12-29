#pragma once
#pragma push_macro("assert")
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <filesystem>
#include <fstream>
#include "../src/checkpoint.h"
#include "../src/game.h"
#include "../src/templates.h"
#pragma pop_macro("assert")

static void checkCheckpoints(){
    using namespace riven;
    namespace fs=std::filesystem;
    // Isolate the process before the first file operation. Never use the
    // player's profile, including when setup of the test directory fails.
    std::wstring old(32768,L'\0');
    auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",old.data(),DWORD(old.size()));
    assert(n<old.size());
    old.resize(n);
    auto temp=fs::temp_directory_path()/(L"Abner-test-"+std::to_wstring(GetCurrentProcessId())+
                                         L"-"+std::to_wstring(GetTickCount64()));
    if(!fs::create_directory(temp)||!SetEnvironmentVariableW(L"LOCALAPPDATA",temp.c_str())){
        std::cerr<<"Cannot isolate checkpoint tests\n";std::exit(1);
    }
    auto path=temp/L"Abner"/L"checkpoint-1.bin";
    auto read=[&](){
        std::ifstream f(path,std::ios::binary);
        assert(f);
        return string(std::istreambuf_iterator<char>(f),{});
    };
    auto write=[&](const string& data){
        std::ofstream f(path,std::ios::binary|std::ios::trunc);
        assert(f.write(data.data(),std::streamsize(data.size())));
    };
    auto withChecksum=[](string payload){
        uint64_t hash=14695981039346656037ULL;
        for(unsigned char c:payload){hash^=c;hash*=1099511628211ULL;}
        payload.append(reinterpret_cast<const char*>(&hash),sizeof(hash));
        return payload;
    };
    Game g,resumed;
    string session("camera\0selection",16),out="unchanged";
    assert(!hasCheckpoint(0)&&!loadCheckpoint(resumed,0,out)&&out=="unchanged");
    assert(!saveCheckpoint(g,-1,"")&&!saveCheckpoint(g,3,""));
    {
        // A Colossal sweep exceeds the old 128-order limit. Reservations and
        // order ownership must still be present after a save and reload.
        Game large;
        large.nav.load(MapId::Starfall,4123,true);large.stationary=true;large.lineup(6);
        large.reset(MatchMode::Frontier,colossalDefaults);
        auto& eng=large.add(0,Engineer,large.nav.home(0)+V{7,0});
        large.team[0].metal=0;
        auto deposits=freeDeposits(large,eng,eng.p,int(large.seams.size()));
        assert(deposits.size()==160&&large.stamp(eng,deposits,true,true).empty());
        large.team[7].rareEarths=7;
        assert(saveCheckpoint(large,2,session,2)&&loadCheckpoint(resumed,2,out,2)&&out==session);
        assert(resumed.team[7].rareEarths==7&&!resumed.team[0].rareEarths);
        auto* restored=resumed.get(eng.id);
        assert(restored&&restored->orders.size()==deposits.size());
        for(size_t j=0;j<deposits.size();++j){
            auto& order=restored->orders[j];
            assert(order.autoBuild&&order.planned==Mine&&sq(order.p-deposits[j].p)==0);
        }
        assert(freeDeposits(resumed,*restored,restored->p,160).empty());
        clearCheckpoint(2,2);out="unchanged";
    }
    {
        // Format 3 ended immediately after the session and navigation cache.
        // Create that layout with a queued ferry and a pending capture.
        Game legacy;
        auto& field=legacy.add(0,Field,{40,100});
        auto& engineer=legacy.add(0,Engineer,{52,92});
        engineer.orders.push_back({legacy.beacons[0].p,0,false,0});
        engineer.orders.front().secure=30;
        legacy.economy();
        assert(legacy.enqueue(field,Ferry).empty());
        legacy.nav.cache.clear();
        assert(saveCheckpoint(legacy,0,session));
        auto bytes=read();
        size_t end=bytes.rfind(session);
        assert(end!=string::npos&&bytes[8]==5);
        auto previousFormat=bytes.substr(0,bytes.rfind("CMD5"));
        previousFormat[8]=4;
        write(withChecksum(previousFormat));
        assert(loadCheckpoint(resumed,0,out)&&out==session&&resumed.completeRecords);
        assert(!resumed.officer.economy&&!resumed.space.ports[0].ready()&&!resumed.stocks[0].pulse);
        bytes.resize(end+session.size()+sizeof(uint32_t)); // zero cache entries
        bytes[8]=4;write(withChecksum(bytes));
        assert(!loadCheckpoint(resumed,0,out)); // truncated v4, even with a valid checksum
        bytes[8]=3;
        write(withChecksum(bytes));
        assert(hasCheckpoint(0)&&loadCheckpoint(resumed,0,out)&&out==session);
        assert(!resumed.completeRecords&&resumed.armies[0].trained[Ferry]==0);
        assert(!resumed.get(field.id)->queue.front().loaded&&resumed.pulses.empty());
        assert(resumed.get(engineer.id)->orders.front().pulse==-1&&resumed.orbit.link==-1);
        assert(resumed.get(engineer.id)->orders.front().secure==30);
        resumed.step();
        assert(saveCheckpoint(resumed,0,out)&&read()[8]==10);
        assert(loadCheckpoint(resumed,0,out)&&!resumed.completeRecords&&resumed.armies[0].combat.partial);
    }
    {
        // A pending hull upgrade cannot be replayed by an older simulation.
        Game mobile;
        mobile.find(0,HQ)->tier=3;
        mobile.add(0,Core,{24,97});
        auto& unit=mobile.add(0,ShieldPack,{43,93});
        mobile.economy();
        mobile.team[0].metal=0;
        assert(mobile.upgrade(unit).empty()&&unit.upgradePending);
        assert(saveCheckpoint(mobile,0,session)&&read()[8]==6);
        assert(loadCheckpoint(resumed,0,out)&&resumed.get(unit.id)->upgradePending);
        assert(!resumed.space.drops.enabled);
        resumed.team[0].metal=500;
        resumed.step();
        auto* carrier=resumed.get(unit.id);
        assert(carrier->tier==2&&carrier->hp==carrier->type().hp&&!carrier->upgradePending);
        assert(saveCheckpoint(resumed,0,session)&&loadCheckpoint(mobile,0,out));
        auto* restored=mobile.get(carrier->id);
        assert(restored->tier==2&&restored->hp==carrier->hp&&restored->shieldLimit()==carrier->shieldLimit());
        restored->tier=3;restored->upgradePending=true;
        assert(!saveCheckpoint(mobile,0,session));
    }
    {
        Game supply;
        supply.bots[1]=false;
        auto& drops=supply.space.drops;
        drops.enabled=true;
        assert(saveCheckpoint(supply,0,session)&&read()[8]==7);
        assert(loadCheckpoint(resumed,0,out)&&resumed.space.drops.enabled&&resumed.space.drops.pods.empty());
        supply.ticks=SupplyDrops::first-1;
        supply.step();
        assert(drops.pods.size()==4);
        supply.add(0,Engineer,drops.pods[0].p);
        supply.add(0,Engineer,drops.pods[2].p);
        supply.step();
        assert(drops.pods[0].claimed&&drops.pods[2].claimed&&supply.find(0,Tank));
        assert(saveCheckpoint(supply,0,session)&&loadCheckpoint(resumed,0,out));
        auto& after=resumed.space.drops;
        assert(after.enabled&&after.pods.size()==4&&!after.eventTick);
        assert(after.pods[0].claimed&&!after.pods[1].claimed&&after.pods[2].claimed);
        assert(after.pods[3].cargo==Tank&&dist(after.pods[3].p,drops.pods[3].p)==0);
        resumed.step();supply.step();
        assert(resumed.team[0].metal==supply.team[0].metal&&resumed.team[0].units==3);
        after.pods[3].cargo=HQ;
        assert(!saveCheckpoint(resumed,0,session));
        assert(loadCheckpoint(resumed,0,out)&&resumed.space.drops.pods[3].cargo==Tank);
    }
    {
        // A saved squad or opening can reference an untrained specialist on tick zero.
        Game fresh;
        fresh.officer.wanted[2][Eclipse]=2;
        fresh.opener.habits.production={Mole,Swarm};
        assert(saveCheckpoint(fresh,0,session)&&read()[8]==8);
        assert(loadCheckpoint(resumed,0,out)&&resumed.officer.wanted[2][Eclipse]==2);
        assert(resumed.opener.habits.production==fresh.opener.habits.production);
        auto& carrier=fresh.add(0,Swarm,{41,96});
        carrier.commend(18);carrier.drones=4;carrier.nextDrone=80;
        carrier.guardUntil=100;carrier.inflicted=123;
        auto& crawler=fresh.add(0,Salvager,{42,96});
        crawler.tier=3;
        fresh.recovery.wrecks.push_back({++fresh.serial,Vanguard,{43,96},Recovery::lifetime,0,1});
        crawler.orders.push_back({{43,96}});
        crawler.orders.front().recover=fresh.serial;
        crawler.orders.front().workTicks=12;
        fresh.armies[0].lost[Vanguard]=1;
        auto& oldField=fresh.add(0,Field,{16,100});
        fresh.economy();
        assert(fresh.enqueue(oldField,Ferry,false,true).empty());
        assert(saveCheckpoint(fresh,0,session)&&read()[8]==8&&loadCheckpoint(resumed,0,out));
        assert(resumed.get(oldField.id)->queue.front().cargo==defaultCargo(Ferry));
        auto* loaded=resumed.get(carrier.id);
        assert(loaded&&loaded->merit==18&&loaded->callSign==carrier.callSign);
        assert(loaded->drones==4&&loaded->nextDrone==80&&loaded->guardUntil==100&&loaded->inflicted==123);
        assert(resumed.recovery.wrecks.size()==1&&resumed.armies[0].lost[Vanguard]==1);
        assert(resumed.get(crawler.id)->orders.front().workTicks==12);
        assert(resumed.get(crawler.id)->orders.front().recover==resumed.recovery.wrecks[0].id);
        loaded->drones=13;
        assert(!saveCheckpoint(resumed,0,session));
    }
    {
        // Paid orders retain exact passenger lists rather than consulting
        // the user's current production menu when loading the game.
        Game custom;custom.bots[1]=false;
        const Cargo flight{Arty,Mole},ramp{Tank,Salvager,Truck,Fortress,Mole,Truck,Tank,Vanguard};
        auto& field=custom.add(0,Field,{42,100});
        auto& yard=custom.add(0,Yard,custom.harbor[0]);
        custom.add(0,Core,{32,108});
        for(int i=0;i<4;++i)custom.add(0,Power,{12.f+6*i,106});
        custom.team[0].metal=5000;custom.economy();
        assert(custom.enqueue(field,Ferry,false,true,flight).empty());
        assert(custom.enqueue(yard,LandingShip,false,true,ramp).empty());
        assert(custom.producing(field)&&custom.producing(yard));
        field.built=field.queue.front().seconds()-.01f;
        yard.built=yard.queue.front().seconds()-.01f;
        assert(saveCheckpoint(custom,0,session));
        auto original=read();
        assert(original[8]==9&&loadCheckpoint(resumed,0,out));
        assert(resumed.get(field.id)->queue.front().cargo==flight);
        assert(resumed.get(yard.id)->queue.front().cargo==ramp);
        assert(saveCheckpoint(resumed,0,out)&&read()==original);
        auto& job=custom.get(field.id)->queue.front();
        job.loaded=false;
        assert(!saveCheckpoint(custom,0,session)); // No hidden passengers.
        job.loaded=true;
        for(const Cargo& invalid:{Cargo{},Cargo{Behemoth},Cargo{MeshCount},Cargo(5,Tank)}){
            job.cargo=invalid;
            assert(!saveCheckpoint(custom,0,session));
        }
        assert(read()==original);
        // A corrected checksum cannot grant illegal units or extra seats.
        auto data=original.substr(0,original.size()-sizeof(uint64_t));
        auto pos=data.find(string(reinterpret_cast<const char*>(ramp.data()),ramp.size()*sizeof(Kind)));
        assert(pos!=string::npos&&pos>=sizeof(uint32_t));
        for(auto change:{std::make_pair(pos,char(Jet)),std::make_pair(pos-sizeof(uint32_t),char(9))}){
            auto bad=data;bad[change.first]=change.second;
            write(withChecksum(bad));
            assert(!loadCheckpoint(resumed,0,out));
        }
        write(original);
        resumed.step();
        for(auto k:{Ferry,LandingShip}){
            auto* ship=resumed.find(0,k);
            assert(ship&&ship->loading);
            Cargo aboard;
            for(auto& u:resumed.all)if(u.carrier==ship->id)aboard.push_back(u.k);
            assert(aboard==(k==Ferry?flight:ramp));
        }
    }
    g.stationary=true;
    g.difficulty=Difficulty::Hard;
    g.nav.load(MapId::Sound,5931);
    g.reset(false);
    g.career.enabled=g.career.weather=true;
    g.career.rank=14;g.career.skills={1,3,2,3,0};
    g.team[0].metal=5000;
    g.team[0].biomass=4;
    g.add(0,Power,{12,106});
    auto& factory=g.add(0,Factory,{40,100});
    auto& tank=g.add(0,Tank,{42,95});
    int id=tank.id;
    tank.merit=4;tank.setStance(Stance::Defense);
    g.economy();
    assert(g.command(tank,{60,95})&&g.command(tank,{68,92},true));
    assert(g.command(factory,{30,100}));
    Order move{{112,105}};
    assert(queueRecipe(g,{factory.id},{1,1,1},&move).added==3);
    g.beginOpening(OpeningProfile{});
    for(int i=0;i<55;++i)g.step();
    g.nav.cacheFlow(g.nav.cell(tank.p),Land);
    g.fx.push_back({tank.p,tank.p,1,2,.2f,.3f,0,true});
    g.fallout.push_back({g.nav.middle,g.ticks+500,1});
    g.team[0].satellites[0]={g.nav.middle,g.ticks+100,g.ticks+500};
    auto& crew=g.add(0,Engineer,{63,92});
    crew.orders.push_back({g.beacons[0].p,0,false,0});
    crew.orders.front().secure=120;
    auto& airfield=g.add(0,Field,{24,105});
    auto& builder=g.add(0,Engineer,{58,95});
    auto& submarine=g.add(0,Sub,g.harbor[0]);
    submarine.tideReady=g.ticks+200;
    g.add(0,Power,{30,112});g.add(0,Power,{36,112});
    g.economy();
    assert(g.enqueue(airfield,Ferry,false,true).empty()&&airfield.built>=0);
    airfield.built=airfield.queue.front().seconds()-1;
    assert(g.placePulse(builder,builder.p,true).empty());
    builder.orders.front().pulse=1.25f;
    g.pulses.push_back({g.harbor[0],0,g.waterTile(g.harbor[0])});
    g.orbit={1,25,0,{3,1,0,0},true};
    g.armies[0].trained[Tank]=8;
    g.armies[0].lost[Truck]=3;
    g.armies[1].captures[Engineer]=2;
    g.armies[1].defeats[Boat]=5;
    g.armies[1].landings=4;
    auto& rewards=g.armies[0].combat;
    rewards.kills=5;rewards.destroyedValue=3000;rewards.bounty=347;rewards.salvage=272;
    rewards.xp=1000;rewards.flagships=1;rewards.veterans=2;rewards.upgraded=3;
    g.armies[1].combat.salvage=35;
    assert(!g.waves.empty()&&!factory.queue.empty()&&g.opener.used);
    g.officer.economy=true;g.officer.formation=4;g.officer.wanted[3][Tank]=7;
    g.stocks[0]={6,8};g.pulses.front().stasis=true;
    factory.fabrication={0,1};factory.fabricating=2.f;
    g.career.planet=1;g.career.faction=1;g.career.path=2;
    g.space.ports[0].collectors=1;g.space.ports[0].charge=3;
    assert(saveCheckpoint(g,0,session)&&hasCheckpoint(0)&&!hasCheckpoint(1));
    auto original=read();
    assert(original[8]==10);
    // Strip the appended counters and fallout attribution to reproduce a
    // mid-battle v9 save. Old defeats and fallout must never award new credit.
    size_t ledger=original.size()-sizeof(uint64_t)-4*(8*sizeof(int)+1) /* v10 stored four armies */-g.fallout.size()*sizeof(int);
    auto legacyBattle=original.substr(0,ledger);
    legacyBattle[8]=9;
    write(withChecksum(legacyBattle));
    assert(loadCheckpoint(resumed,0,out)&&resumed.armies[1].defeats[Boat]==5);
    assert(resumed.fallout.front().side==-1&&resumed.team[0].metal==g.team[0].metal);
    for(auto& army:resumed.armies){
        auto& c=army.combat;
        assert(c.partial&&!c.kills&&!c.destroyedValue&&!c.bounty&&!c.salvage&&!c.xp);
    }
    resumed.armies[1].combat.salvage=52;
    assert(saveCheckpoint(resumed,0,out)&&read()[8]==10&&loadCheckpoint(resumed,0,out));
    assert(resumed.armies[1].combat.partial&&resumed.armies[1].combat.salvage==52);
    assert(resumed.fallout.front().side==-1);
    auto crossFallout=[&](bool attributed){
        auto& earned=resumed.armies[1].combat;
        int losses=resumed.armies[0].lost[Jet];
        resumed.add(0,Jet,resumed.fallout.front().p).hp=.01f;
        resumed.step();
        assert(resumed.armies[0].lost[Jet]==losses+1);
        assert(earned.kills==(attributed?1:0)&&earned.bounty==(attributed?int(spec[Jet].cost)/10:0));
    };
    crossFallout(false);
    write(original);
    assert(loadCheckpoint(resumed,0,out)&&out==session);
    crossFallout(true);
    assert(loadCheckpoint(resumed,0,out)&&out==session);
    const auto& loadedRewards=resumed.armies[0].combat;
    assert(!loadedRewards.partial&&loadedRewards.kills==5&&loadedRewards.destroyedValue==3000);
    assert(loadedRewards.bounty==347&&loadedRewards.salvage==272&&loadedRewards.xp==1000);
    assert(loadedRewards.flagships==1&&loadedRewards.veterans==2&&loadedRewards.upgraded==3);
    assert(resumed.armies[1].combat.salvage==35&&resumed.fallout.front().side==1);
    assert(resumed.nav.seed==5931&&resumed.ticks==g.ticks&&resumed.time==g.time&&resumed.stationary);
    assert(resumed.get(id)->merit==4&&resumed.get(id)->stance==Stance::Defense);
    assert(resumed.officer.wanted[3][Tank]==7&&resumed.officer.economy&&resumed.officer.formation==4);
    assert(resumed.stocks[0].stasis==8&&resumed.pulses.front().stasis);
    assert(resumed.get(factory.id)->fabrication==factory.fabrication&&resumed.career.planet==1);
    assert(resumed.space.ports[0].charge==3&&resumed.career.faction==1&&resumed.career.path==2);
    assert(resumed.career.skills==g.career.skills&&resumed.opener.status==g.opener.status);
    assert(resumed.get(crew.id)->orders.front().secure==120);
    assert(resumed.get(airfield.id)->queue.front().cargo==defaultCargo(Ferry));
    assert(resumed.get(airfield.id)->queue.front().loaded&&resumed.get(airfield.id)->built==airfield.built);
    assert(resumed.get(builder.id)->orders.front().pulse==1.25f);
    assert(resumed.pulses.size()==1&&resumed.pulses.front().water==g.waterTile(g.harbor[0]));
    assert(resumed.get(submarine.id)->tideReady==g.ticks+200);
    assert(resumed.orbit.link==1&&resumed.orbit.progress==25&&resumed.orbit.owner==0);
    assert(resumed.orbit.won==g.orbit.won&&resumed.orbit.science&&resumed.completeRecords);
    assert(resumed.armies[0].trained[Tank]==8&&resumed.armies[0].lost[Truck]==3);
    assert(resumed.armies[1].captures[Engineer]==2&&resumed.armies[1].defeats[Boat]==5&&resumed.armies[1].landings==4);
    assert(resumed.team[0].boostTicks==g.team[0].boostTicks&&resumed.team[0].boosting);
    assert(resumed.team[0].crystalTicks==g.team[0].crystalTicks&&resumed.team[0].biomass==g.team[0].biomass);
    assert(resumed.nav.cache.back().next==g.nav.cache.back().next&&resumed.scenery.size()==g.scenery.size());
    assert(saveCheckpoint(resumed,0,out)&&read()==original);

    auto invalid=[&](auto& field,auto value){
        auto before=field;
        field=value;
        assert(!saveCheckpoint(g,0,session));
        field=before;
    };
    invalid(g.armies[0].lost[Tank],-1);
    invalid(rewards.bounty,-1);
    invalid(rewards.salvage,-1);
    invalid(rewards.destroyedValue,-1);
    invalid(rewards.xp,1001);
    invalid(rewards.flagships,rewards.kills+1);
    invalid(rewards.veterans,rewards.kills+1);
    invalid(rewards.upgraded,rewards.kills+1);
    invalid(g.fallout.front().side,g.players);
    invalid(g.fallout.front().side,-2);
    invalid(g.orbit.link,g.players);
    invalid(g.orbit.progress,Orbit::goal+1);
    invalid(builder.tideReady,1);
    invalid(builder.orders.front().pulse,pulseSeconds+1);
    invalid(crew.orders.front().pulse,0.f);
    invalid(factory.queue.front().loaded,true);
    invalid(g.pulses.front().water,!g.pulses.front().water);
    assert(read()==original);

    // Crossing job completions and bot decisions after load must not change
    // the match, even if one active queue runs short of metal or power.
    for(int i=0;i<560;++i){g.step();resumed.step();}
    auto* flight=resumed.find(0,Ferry);
    assert(flight&&resumed.cargoCount(*flight)==cargoCapacity&&resumed.pulses.size()==2);
    assert(saveCheckpoint(g,0,session));
    auto later=read();
    assert(later!=original&&saveCheckpoint(resumed,0,out)&&read()==later);
    g.practice=true;assert(!saveCheckpoint(g,0,""));g.practice=false;
    g.bots[0]=true;assert(!saveCheckpoint(g,0,""));g.bots[0]=false;
    g.winner=1;assert(!saveCheckpoint(g,0,""));g.winner=-1;
    auto savedCrystals=g.team[0].crystals;
    g.team[0].crystals=resourceCap+1;assert(!saveCheckpoint(g,0,""));g.team[0].crystals=savedCrystals;
    assert(!saveCheckpoint(g,0,string((4u<<20)+1,'x'))&&read()==later);

    // Preserve another session's newer save, and leave the destination and
    // caller-owned bytes alone on truncation, corruption or bad metadata.
    assert(saveCheckpoint(g,0,"different"));
    write(later);
    clearCheckpoint(0);
    assert(read()==later);
    auto reject=[&](string data){
        write(data);
        out="unchanged";
        int ticks=resumed.ticks;
        assert(!loadCheckpoint(resumed,0,out)&&out=="unchanged"&&resumed.ticks==ticks);
    };
    reject(original.substr(0,original.size()/2));
    string bad=original;bad.back()^=1;reject(bad);
    assert(!hasCheckpoint(0));
    // Valid checksum, invalid field. Exercise validation beyond file damage.
    auto alter=[&](size_t offset,unsigned char value){
        auto data=original.substr(0,original.size()-sizeof(uint64_t));
        data.at(offset)=char(value);
        reject(withChecksum(data));
    };
    alter(8,0xff); // unsupported version
    alter(12,1);   // wrong profile
    alter(16,255); // invalid map
    alter(36,2);   // non-boolean fixed HQ
    alter(ledger+4*sizeof(int)+1,4); // combat XP past its cap
    alter(ledger+5*sizeof(int),6); // more flagships than kills
    alter(ledger+8*sizeof(int),2); // non-boolean partial marker
    alter(original.size()-sizeof(uint64_t)-sizeof(int),2); // unknown attacker in a two-side match
    reject(withChecksum(original.substr(0,ledger))); // missing v10 ledger
    assert(saveCheckpoint(g,0,session));

    {
        // Resume must use the deployment snapshot even if the player's
        // learned preferences have changed since the save.
        Game adaptive;
        adaptive.career.paint=6;
        adaptive.ticks=100;
        assert(saveCheckpoint(adaptive,0,session));
        auto prior=read();
        assert(prior[8]==12);
        auto& style=adaptive.botStyle;
        style.opening={Engineer,Mine,Power,Yard};
        style.samples=10;style.stance=2;style.rally=1;
        style.preference[Cruiser]=100;style.upgrades={{Power,2}};
        adaptive.recon[1].count[Leviathan]=adaptive.recon[1].water[Leviathan]=1;
        adaptive.recon[1].count[Bomber]=4;
        adaptive.recon[1].seenAt[Bomber]=95;
        assert(saveCheckpoint(adaptive,0,session));
        auto snapshot=read();
        assert(snapshot[8]==13&&loadCheckpoint(resumed,0,out)&&out==session);
        assert(resumed.botStyle.opening==style.opening&&resumed.botStyle.preference==style.preference);
        assert(resumed.botStyle.samples==10&&resumed.botStyle.stance==2&&resumed.botStyle.rally==1);
        assert(resumed.recon[1].count[Bomber]==4&&resumed.recon[1].seenAt[Bomber]==95);
        assert(!resumed.recon[0].count[Bomber]&&resumed.recon[1].water[Leviathan]==1);
        assert(resumed.botStyle.upgrades.size()==1&&resumed.botStyle.upgrades[0].kind==Power);
        assert(saveCheckpoint(resumed,0,out)&&read()==snapshot);

        // An older strategy is frozen into a saved match, even if a
        // subsequent result changes this commander on the next deployment.
        style.lessons[1][Jet]=85;style.lessons[7][Tank]=100;
        assert(saveCheckpoint(adaptive,0,session)&&read()[8]==14);
        assert(loadCheckpoint(resumed,0,out)&&resumed.botStyle.lessons==style.lessons);
        style.lessons[1][Jet]=101;
        assert(!saveCheckpoint(adaptive,0,session));
        style.lessons={};
        assert(saveCheckpoint(adaptive,0,session)&&read()==snapshot);

        // Version 13 appends to version 12. A valid checksum must not
        // allow an invalid opening or a sighting from a future tick.
        const size_t start=prior.size()-sizeof(uint64_t);
        auto rejectField=[&](size_t offset,unsigned char value){
            auto data=snapshot.substr(0,snapshot.size()-sizeof(uint64_t));
            data.at(offset)=char(value);
            reject(withChecksum(data));
        };
        rejectField(start,25);
        rejectField(start+sizeof(uint32_t),Tank);
        const size_t samples=start+sizeof(uint32_t)+style.opening.size()*sizeof(int);
        rejectField(samples,11);
        rejectField(samples+(3+Cruiser)*sizeof(int),101);
        rejectField(samples+(3+MeshCount+Tank)*sizeof(int),1); // no allied wing
        rejectField(samples+(3+6*MeshCount+Bomber)*sizeof(int),101);
        write(prior);
        assert(loadCheckpoint(resumed,0,out)&&!resumed.botStyle.personalized()&&!resumed.botStyle.samples);
        assert(!resumed.recon[1].count[Bomber]&&!resumed.recon[1].seenAt[Bomber]);
        style={};
        assert(saveCheckpoint(adaptive,0,session)&&read()[8]==13); // Recon only
        adaptive.recon[1].count[Bomber]=-1;
        assert(!saveCheckpoint(adaptive,0,session));
        adaptive.recon={};
        style.preference[Tank]=-1;
        assert(!saveCheckpoint(adaptive,0,session));
        assert(saveCheckpoint(g,0,session));
    }
    {
        // Format 15 appends only the stockpiles, production fractions,
        // research flags and current pickup amounts to a complete v14 image.
        Game ore;
        ore.bots[1]=false;
        ore.botStyle.lessons[1][Tank]=70;
        auto at=std::find_if(ore.seams.begin(),ore.seams.end(),[&](V p){return ore.rareDeposit(p);});
        assert(at!=ore.seams.end());
        ore.add(0,Mine,*at);
        ore.pickups.push_back({*at,35,1.5f});
        ore.economy();
        assert(saveCheckpoint(ore,0,session));
        const auto previous=read();
        assert(previous[8]==14);
        auto& mine=ore.team[0];
        mine.rareTicks=rareInterval-1;
        assert(saveCheckpoint(ore,0,session)&&read()[8]==15);
        mine.rareTicks=0;mine.research={true,false,true};
        assert(saveCheckpoint(ore,0,session)&&read()[8]==15);
        mine.rareTicks=rareInterval-1;
        ore.team[1].rareEarths=rareCap;
        ore.pickups[0].rareEarths=2;
        assert(saveCheckpoint(ore,0,session));
        auto image=read();
        assert(loadCheckpoint(resumed,0,out)&&out==session);
        assert(resumed.team[0].rareMines==1&&resumed.team[0].rareTicks==rareInterval-1);
        assert(resumed.team[0].research==mine.research&&resumed.team[1].rareEarths==rareCap);
        assert(resumed.pickups[0].rareEarths==2&&resumed.botStyle.lessons==ore.botStyle.lessons);
        assert(saveCheckpoint(resumed,0,out)&&read()==image);
        ore.step();resumed.step();
        assert(resumed.team[0].rareEarths==1&&!resumed.team[0].rareTicks);
        assert(saveCheckpoint(ore,0,session));
        auto next=read();
        assert(saveCheckpoint(resumed,0,out)&&read()==next);

        // A corrected checksum cannot bypass field validation.
        const size_t start=previous.size()-sizeof(uint64_t);
        auto corrupt=[&](size_t offset,int value){
            auto data=image.substr(0,image.size()-sizeof(uint64_t));
            data.at(start+offset)=char(value);
            reject(withChecksum(data));
        };
        corrupt(0,rareCap+1);
        corrupt(0,rareCap); // fraction behind a full stockpile
        corrupt(2*sizeof(int)-1,1); // out-of-range production fraction
        corrupt(2*sizeof(int),2); // invalid research flag
        corrupt(image.size()-previous.size()-sizeof(int),3); // oversized pickup
        write(previous);
        assert(loadCheckpoint(resumed,0,out)&&out==session);
        auto& legacy=resumed.team[0];
        assert(legacy.rareMines==1&&!legacy.rareEarths&&!legacy.rareTicks&&!resumed.team[1].rareEarths);
        assert(!legacy.research[0]&&!legacy.research[2]&&!resumed.pickups[0].rareEarths);
        assert(saveCheckpoint(resumed,0,out)&&read()==previous);
        assert(saveCheckpoint(g,0,session));
    }
    {
        // Format 16 appends the suspended construction queue and marks
        // the actual HQ job so reloading cannot order a second engineer.
        Game recovery;
        recovery.bots[1]=false;
        recovery.team[0].rareEarths=3;
        auto& foundation=recovery.add(0,Power,{44,100});
        foundation.progress=.375f;
        auto& home=*recovery.find(0,HQ);
        assert(recovery.enqueue(home,Engineer).empty());
        assert(saveCheckpoint(recovery,0,session));
        auto previous=read();
        assert(previous[8]==15);
        home.queue.front().replacement=true;
        assert(saveCheckpoint(recovery,0,session)&&read()[8]==16);
        assert(loadCheckpoint(resumed,0,out)&&resumed.buildReserve.empty());
        assert(resumed.get(home.id)->queue.front().replacement);
        home.queue.front().replacement=false;
        Order paid{foundation.p,foundation.id,false,-1,true};
        Order unpaid{recovery.seams.front(),0,false,-1,true,Mine};
        paid.autoBuild=unpaid.autoBuild=unpaid.fromProfile=true;
        recovery.buildReserve={paid,unpaid};
        assert(saveCheckpoint(recovery,0,session)&&read()[8]==16);
        home.queue.front().replacement=true;
        assert(saveCheckpoint(recovery,0,session));
        auto image=read();
        assert(loadCheckpoint(resumed,0,out)&&out==session);
        assert(resumed.team[0].rareEarths==3&&resumed.team[0].metal==recovery.team[0].metal);
        assert(resumed.buildReserve.size()==2&&resumed.get(foundation.id)->progress==foundation.progress);
        const auto& a=resumed.buildReserve[0];
        const auto& b=resumed.buildReserve[1];
        assert(a.autoBuild&&a.construction&&!a.fromProfile&&a.focus==foundation.id&&a.planned==MeshCount);
        assert(b.autoBuild&&b.construction&&b.fromProfile&&!b.focus&&b.planned==Mine&&sq(b.p-unpaid.p)==0);
        assert(resumed.get(home.id)->queue.size()==1&&resumed.get(home.id)->queue.front().replacement);
        assert(saveCheckpoint(resumed,0,out)&&read()==image);

        // A valid checksum cannot make an invalid order safe to run.
        auto corrupt=[&](size_t offset,int value){
            auto data=image.substr(0,image.size()-sizeof(uint64_t));
            data.at(previous.size()-sizeof(uint64_t)+offset)=char(value);
            reject(withChecksum(data));
        };
        corrupt(3,1); // Oversized reserve count
        corrupt(sizeof(uint32_t)+2*sizeof(float),Mine); // Paid and unpaid at once
        corrupt(sizeof(uint32_t)+2*sizeof(float)+sizeof(int),home.id); // HQ as a construction target
        corrupt(image.size()-previous.size()-1,2); // Invalid replacement flag
        recovery.buildReserve.back().p.x=-1;
        assert(!saveCheckpoint(recovery,0,session));
        recovery.buildReserve.back()=unpaid;
        assert(recovery.enqueue(home,Engineer).empty());
        home.queue.back().replacement=true;
        assert(!saveCheckpoint(recovery,0,session));
        home.queue.pop_back();
        foundation.progress=1;
        assert(saveCheckpoint(recovery,0,session)&&loadCheckpoint(resumed,0,out));
        assert(resumed.buildReserve.size()==1&&resumed.buildReserve.front().planned==Mine);
        write(previous);
        assert(loadCheckpoint(resumed,0,out)&&resumed.buildReserve.empty());
        assert(!resumed.get(home.id)->queue.front().replacement);
        assert(saveCheckpoint(resumed,0,out)&&read()==previous);
        assert(saveCheckpoint(g,0,session));
    }
    // A second profile can suspend a completely different campaign match.
    const auto& op=operations[9]; // Crown of Tides, the four-way campaign finale.
    g.players=op.sides;g.nav.load(op.map);g.reset(op.mode,op.rules);
    g.voyage.start(g,9);
    for(int i=0;i<102;++i)g.step();
    g.armies[3].combat.salvage=174;
    g.fallout.push_back({g.nav.middle,g.ticks+250,3});
    assert(saveCheckpoint(g,2,"campaign")&&loadCheckpoint(resumed,2,out));
    assert(resumed.armies[3].combat.salvage==174&&resumed.fallout.back().side==3);
    assert(resumed.players==4&&resumed.beacons.size()==20&&resumed.voyage.active());
    assert(resumed.relay==g.relay&&resumed.frontierHistory==g.frontierHistory&&out=="campaign");
    assert(loadCheckpoint(resumed,0,out)&&out==session&&resumed.players==2);
    clearCheckpoint(0);assert(!hasCheckpoint(0)&&hasCheckpoint(2));
    clearCheckpoint(2);assert(!hasCheckpoint(2));
    {
        Game linked;
        const auto& crossing=operations[teamCampaign];
        linked.nav.load(crossing.map);linked.teams=true;
        linked.reset(crossing.mode,crossing.rules);linked.voyage.start(linked,teamCampaign);
        linked.ticks=Convoy::first;linked.convoy.step(linked);
        linked.ticks+=16*ticksPerSecond;linked.convoy.cover=7;linked.convoy.damage=3;
        auto& crewman=linked.add(0,Engineer,linked.nav.home(0));
        crewman.tideReady=Convoy::first+120*ticksPerSecond;
        assert(saveCheckpoint(linked,2,"convoy")&&loadCheckpoint(resumed,2,out));
        assert(resumed.get(crewman.id)->tideReady==crewman.tideReady);
        ++crewman.tideReady;
        assert(!saveCheckpoint(linked,2,"bad tide"));
        --crewman.tideReady;
        assert(resumed.voyage.index==teamCampaign&&resumed.teams&&out=="convoy");
        assert(resumed.convoy.active()&&resumed.convoy.cover==7&&resumed.convoy.damage==3);
        assert(dist(resumed.convoy.position(resumed),linked.convoy.position(linked))<.001f);
        linked.convoy.beach=-1;
        assert(!saveCheckpoint(linked,2,"invalid")&&loadCheckpoint(resumed,2,out)&&out=="convoy");
        clearCheckpoint(2);
    }
    // Independent files for three manual saves and three autosaves per profile.
    for(int b=0;b<saveBanks;++b)assert(saveCheckpoint(g,1,"seat"+std::to_string(b),b));
    assert(!saveCheckpoint(g,1,"invalid",saveBanks)&&!hasCheckpoint(1,-1));
    std::ofstream(temp/L"Abner"/L"checkpoint-2-5.bin",std::ios::binary|std::ios::trunc)<<"incomplete";
    assert(!hasCheckpoint(1,5)&&!loadCheckpoint(resumed,1,out,5));
    assert(saveCheckpoint(g,1,"seat5",5));
    for(int b=saveBanks-1;b>=0;--b){
        assert(!hasCheckpoint(0,b)&&hasCheckpoint(1,b));
        assert(loadCheckpoint(resumed,1,out,b)&&out=="seat"+std::to_string(b));
        clearCheckpoint(1,b);assert(!hasCheckpoint(1,b));
    }
    assert(SetEnvironmentVariableW(L"LOCALAPPDATA",old.empty()?nullptr:old.c_str()));
    assert(fs::remove(path.parent_path())&&fs::remove(temp));
}
