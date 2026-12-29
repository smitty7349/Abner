#pragma once
#include "convoy_site.h"

static void checkTerrainOrders(Game& g){
    auto& nav=g.nav;
    V bank=tidalBank(nav);
    assert(nav.tiles[nav.cell(bank)]==Surface::Shoal);
    auto& engineer=g.add(0,Engineer,bank);
    auto& grid=g.team[0];g.economy();
    int id=0;
    float money=grid.metal;int power=grid.freePower();
    assert(!coast::launch(g,g.find(0,HQ),id).empty());
    g.ticks=coast::phase;
    assert(!coast::launch(g,&engineer,id).empty()&&grid.metal==money&&!id);
    g.ticks=2*coast::phase;
    grid.metal=coast::ferryCost-1;
    assert(!coast::launch(g,&engineer,id).empty()&&!engineer.tideReady);
    grid.metal=money;grid.reserved=power;
    assert(!coast::launch(g,&engineer,id).empty()&&grid.metal==money);
    grid.reserved=0;
    assert(coast::launch(g,&engineer,id).empty());
    assert(grid.metal==money-coast::ferryCost&&grid.freePower()==power-drain(LandingShip));
    assert(g.armies[0].trained[LandingShip]==1&&g.career.made[LandingShip]==1);
    auto* ferry=g.get(id);
    assert(ferry&&ferry->seats()==8&&nav.tiles[nav.cell(ferry->p)]==Surface::Shoal);
    assert(!coast::launch(g,&engineer,id).empty()&&engineer.tideReady==4*coast::phase);
    V ramp=ferry->p;
    auto sail=[&](){
        ferry->p=ramp;
        g.steer(*ferry,ramp+V{0,6},0);
        return dist(ferry->p,ramp);
    };
    float ebb=sail();
    g.ticks=3*coast::phase;
    assert(fabsf(ebb-sail()*1.25f)<.001f);
    auto& passenger=g.add(0,Tank,bank);
    assert(g.board(passenger,*ferry).empty()&&g.cargoCount(*ferry,true)==1);
    g.ticks=4*coast::phase;
    assert(coast::launch(g,&engineer,id).empty()&&g.get(id)!=ferry);

    g.all.clear();
    V wood=nav.home(0),spot=wood+V{12,0};
    auto& hidden=g.add(1,Raider,wood);
    auto& scout=g.add(0,Tank,spot);
    auto& trees=g.cover[nav.cell(hidden.p+V{3,0})];
    trees.spent=false;trees.trees=2;
    nav.tiles[nav.cell(scout.p)]=Surface::Plain;
    g.add(0,Radar,spot+V{8,0});
    g.scan();assert(g.seen(hidden,0)==0);
    hidden.moving=true;g.scan();assert(g.seen(hidden,0)==2);
    hidden.moving=false;hidden.cd=.4f;g.scan();assert(g.seen(hidden,0)==2);
    hidden.cd=0;nav.tiles[nav.cell(scout.p)]=Surface::Ridge;
    g.scan();assert(g.seen(hidden,0)==2);
    nav.tiles[nav.cell(scout.p)]=Surface::Plain;
    auto& plane=g.add(0,Jet,spot);
    g.scan();assert(g.seen(hidden,0)==2);
    plane.p=nav.middle;g.scan();assert(g.seen(hidden,0)==0);
    trees.spent=true;nav.tiles[nav.cell(hidden.p)]=Surface::Plain;
    g.scan();assert(g.seen(hidden,0)==2);
    auto& gun=g.add(0,Arty,spot);
    nav.tiles[nav.cell(gun.p)]=Surface::Ridge;
    g.scan();g.fight(gun);assert(fabsf(gun.cd-gun.type().delay*.85f)<.001f);
    gun.experimental=true;assert(!coast::battery(g,gun));
    gun.experimental=false;g.convoy={};gun.cd=0;
    g.fight(gun);assert(fabsf(gun.cd-gun.type().delay)<.001f);
    std::cout<<"Tidal ferry launch, terrain speed, ambush detection and elevated artillery passed\n";
}

static void checkConvoys(){
    Game g;
    auto start=[&](int index,bool reinforcement){
        const auto& op=operations[index];
        g.nav.load(op.map);g.players=op.sides;g.teams=op.teams;g.reset(op.mode,op.rules);
        g.voyage.start(g,index,reinforcement);
        assert(g.teams&&g.teamSize()==2&&g.convoy.valid(g));
        for(auto& bot:g.bots)bot=false;
    };
    start(teamCampaign,false);
    auto& c=g.convoy;
    assert(c.enabled&&!c.active()&&c.next(0)==8*60*ticksPerSecond);
    g.step();
    auto* ship=g.find(0,LandingShip);
    assert(ship&&ship->wing==1&&ship->loading&&ship->hasDrop&&ship->dropBeacon==4&&g.cargoCount(*ship)==4);
    g.allyAuto=false;
    for(int tick=0;tick<130*ticksPerSecond&&!g.armies[0].landings;++tick)g.step();
    assert(g.armies[0].landings==4);
    g.ticks=Convoy::first-2;g.step();assert(!c.active());
    g.step();assert(c.active()&&!c.side&&c.beach==4&&dist(c.position(g),g.harbor[0])<.01f);
    assert(c.valid(g)&&c.arrival==g.ticks+90*ticksPerSecond);
    int eta=c.arrival;
    g.all.clear();
    auto& escort=g.add(0,Jet,g.harbor[0]);
    V beach=g.beacons[4].p;
    auto& wounded=g.add(0,Tank,beach);wounded.hp=90;
    auto& distant=g.add(0,Jet,g.nav.home(0));distant.hp=90;
    auto& hidden=g.add(0,Jet,beach);hidden.hp=90;hidden.carrier=42;
    auto& rival=g.add(1,Tank,beach);rival.hp=90;
    while(g.ticks<eta){
        g.ticks+=ticksPerSecond;
        escort.p=c.position(g);
        c.step(g);
        assert(c.valid(g));
    }
    g.voyage.step(g);
    assert(g.voyage.achieved&&c.escorted==1&&!c.active()&&c.storm(g.ticks));
    assert(wounded.hp==94&&distant.hp==90&&hidden.hp==90&&rival.hp==90);
    assert(c.repairUntil==eta+75*ticksPerSecond);
    g.ticks=c.repairUntil;c.step(g);assert(wounded.hp==94&&c.storm(g.ticks));

    // A blackout suppresses remote reconnaissance, leaving local sight intact.
    g.all.clear();
    auto& target=g.add(1,Jet,g.nav.middle);
    g.add(0,Radar,g.nav.middle+V{34,0});
    auto& pass=g.team[0].satellites[int(Satellite::Recon)];
    pass.p=g.nav.middle;pass.until=c.stormUntil+30;
    g.scan();assert(g.seen(target,0)==0);
    auto& local=g.add(0,Jet,g.nav.middle+V{6,0});
    g.scan();assert(g.seen(target,0)==2);
    local.p=g.nav.home(0);
    g.ticks=c.stormUntil;g.scan();assert(!c.storm(g.ticks)&&g.seen(target,0)==2);
    pass.until=0;g.scan();assert(g.seen(target,0)==1);

    g.ticks=Convoy::first+Convoy::cycle;c.step(g);
    assert(c.active()&&c.side==1&&c.beach==5&&c.valid(g));
    g.ticks=c.arrival;c.step(g);
    assert(!c.active()&&!c.repairUntil&&!c.raided&&c.valid(g));

    start(teamCampaign+1,true);
    ship=g.find(0,LandingShip);assert(ship&&!ship->wing&&ship->loading&&g.cargoCount(*ship)==4);
    g.ticks=Convoy::first;c.step(g);
    assert(c.active()&&c.side==1&&c.beach==5);
    g.all.clear();
    auto& raider=g.add(0,Gunship,c.position(g));
    for(int i=1;i<=Convoy::raidLimit;++i){
        g.ticks+=ticksPerSecond;
        raider.p=c.position(g);c.step(g);
        assert(c.damage==i&&c.active()==(i<Convoy::raidLimit)&&c.valid(g));
    }
    g.voyage.step(g);
    assert(!c.repairUntil&&c.raided==1&&g.voyage.achieved);
    ++c.damage;assert(!c.valid(g));
    start(teamCampaign+2,false);
    assert(!g.find(0,Gunship)&&g.find(0,LandingShip)&&g.find(1,Arty)->experimental);
    start(teamCampaign+2,true);
    assert(std::count_if(g.all.begin(),g.all.end(),[](auto& e){return !e.side&&e.k==Gunship;})==2);
    assert(g.team[0].freePower()>0&&g.team[1].freePower()>0);
    checkTerrainOrders(g);
    g.nav.load(MapId::Delta,4132,true);g.lineup(6);g.reset(MatchMode::Frontier);
    assert(!c.enabled&&!c.active()&&c.valid(g));
    c.start();g.ticks=Convoy::first;
    for(int s=0;s<8;++s)g.team[s].outpostTicks=7-s;
    c.step(g);assert(c.active()&&c.side==7&&c.arrival==g.ticks+150*ticksPerSecond&&c.valid(g));
    c.beach=20;assert(!c.valid(g));
    std::cout<<"Convoy launch, landing, escort, raid, field repairs, storms and linked operations passed\n";
}

static void experimentalDrills(){
    Game g;g.stationary=true;g.bots[0]=g.bots[1]=false;
    for(int id:{42,43}){
        Academy academy;
        academy.cursor=int(std::find(std::begin(syllabus),std::end(syllabus),id)-std::begin(syllabus));
        assert(academy.cursor<Academy::count&&academy.chapter()==7);
        auto& d=academy.drill;
        for(int delay:{0,10}){
            g.reset(MatchMode::Classic);academy.setup(g);
            assert(g.get(d.player)->experimental&&g.team[0].freePower()>=0);
            for(int tick=0;tick<delay*ticksPerSecond;++tick){g.step();assert(academy.result(g,{})==0);}
            if(id==42){
                assert(g.seen(*g.get(d.enemy),0)==0);
                assert(g.command(*g.get(d.ally),d.target));
            }else assert(g.command(*g.get(d.player),d.target,false,d.ally));
            int status=0;
            for(int tick=0;tick<15*ticksPerSecond&&!status;++tick){g.step();status=academy.result(g,{});}
            assert(status==1);
            if(id==42)assert(d.phase&&!g.get(d.enemy));
            else assert(g.get(d.ally)->absorbed>0&&g.get(d.player)->shield<620);
        }
        g.reset(MatchMode::Classic);academy.setup(g);
        g.hit(*g.get(d.player),50000);
        assert(academy.result(g,{})<0);
    }
    std::cout<<"Skyfall spotting and Bastion protection drills passed\n";
}
