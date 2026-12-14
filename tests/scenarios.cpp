#include "game.h"
#include <iostream>
#include <chrono>
#include <cstdlib>
// Console-only failures keep the automated Windows checks noninteractive.
#undef assert
#define assert(test) do { if(!(test)){std::cerr<<"Line "<<__LINE__<<" failed "<<#test<<"\n";std::exit(1);} } while(false)
using namespace riven;
static void run(Game& g,float t){
    int ticks=int(t/dt+.5f);
    for(int i=0;i<ticks&&g.winner<0;++i)g.step();
}
static void checkClearing(){
    Game g;g.bots[1]=false;
    // A real route through the first stand of trees on the starting shore.
    g.command(*g.find(0,HQ),{46,95});
    run(g,5);
    assert(g.team[0].metal>530.1f);
    int gained=g.team[0].recovered();
    assert(gained>0&&fabsf(g.team[0].metal-530-gained)<.03f);
    for(bool fast:{false,true}){
        g.reset(fast);
        assert(!g.team[0].recovered()&&g.pickups.empty());
        g.cover.assign(g.cover.size(),{});
        V tip{58,96};
        auto& tile=g.cover[g.nav.cell(tip)];tile.trees=3;tile.rocks=2;
        auto& test=g.add(1,Engineer,tip);test.moving=true;
        auto& jet=g.add(0,Jet,tip);jet.moving=true;
        g.clearGround(jet);assert(!tile.spent);
        g.clearGround(test);g.clearGround(test);
        assert(tile.spent&&!tile.cleared&&g.team[1].metal==527&&g.pickups.empty());
        auto& other=g.add(0,Tank,tip);other.moving=true;
        g.clearGround(other);assert(tile.cleared&&g.team[0].metal==520);
        auto& next=g.cover[g.nav.cell({65,96})];next.rocks=4;
        other.p={65,96};g.clearGround(other);g.clearGround(other);
        assert(g.team[0].metal==528&&g.pickups.size()==1&&g.pickups[0].amount==8);
        run(g,2);assert(g.pickups.empty());
    }
}
static void checkBatches(){
    Game g;g.bots[1]=false;
    for(bool powered:{false,true}){
        g.reset(false);
        auto& a=g.add(0,Factory,{40,100});auto& b=g.add(0,Factory,{66,100});
        if(powered)g.add(0,Power,{12,106});
        auto& enemy=g.add(1,Factory,{166,24});
        auto& site=g.add(0,Factory,{90,90});site.progress=.5f;
        g.economy();
        vector<int> ids={a.id,b.id,enemy.id,site.id};
        auto result=g.enqueueBatch(ids,Tank,5);
        assert(result.added==5&&result.error.empty());
        assert(a.queue.size()==3&&b.queue.size()==2&&site.queue.empty()&&enemy.queue.empty());
        assert(g.team[0].metal==(powered?310:415)&&g.team[0].reserved==(powered?4:2));
        run(g,7.2f);
        assert(g.team[0].units==(powered?2:1));
        auto full=g.enqueueBatch(ids,Tank,60);
        assert(full.added==(powered?57:56)&&!full.error.empty());
        assert(a.queue.size()==30&&b.queue.size()==30);
    }
}
static void checkTerrain(){
    for(MapId id:{MapId::Sound,MapId::Narrows,MapId::Divide}){
        Game g;g.bots[1]=false;g.load(id);auto& map=g.nav;
        assert(map.N==int(g.cover.size())&&map.N==int(map.tiles.size()));
        assert(map.scale==1.f+.5f*int(id)&&map.island(map.middle));
        assert(g.seams.size()==size_t(12+6*int(id)));
        for(int side:{0,1}){
            assert(map.coast(map.home(side))>4&&map.coast(g.harbor[side])<-2.1f);
            V site=g.harbor[side];
            auto& eng=g.add(side,Engineer,map.home(side));
            assert(g.place(eng,Yard,site,false).empty());
            assert(map.coast(g.seams[side*g.seamsPerSide])>2);
            assert(map.coast(g.seams[side*g.seamsPerSide+1])<-1);
        }
        for(int j=0;j<map.N;j++)assert(map.cell(map.pos(j))==j);
        for(auto kind:{Tank,Raider,Boat}){
            g.reset(false);
            V from=kind==Boat?g.harbor[0]:map.home(0);
            V to=kind==Boat?g.harbor[1]:kind==Raider?map.middle:map.home(1);
            auto& traveler=g.add(0,kind,from);
            // Isolate navigation from the other HQ's local defense.
            g.find(1,HQ)->cd=200;
            g.command(traveler,to);run(g,175);
            assert(g.find(0,kind));
            if(dist(traveler.p,to)>6)std::cerr<<"Route failed on "<<map.name()<<" "<<spec[kind].name<<" at "<<traveler.p.x<<","<<traveler.p.z<<"\n";
            assert(dist(traveler.p,to)<6);
        }
        g.reset(false);
        for(auto terrain:{Surface::Plain,Surface::Road,Surface::Marsh,Surface::Ridge,Surface::Shoal,Surface::Water}){
            bool wet=terrain==Surface::Water||terrain==Surface::Shoal;
            auto k=wet?Boat:Tank;
            int cell=-1;
            for(int j=0;j<map.N;++j)if(map.tiles[j]==terrain&&map.ok(j,spec[k].domain)
                &&map.ok(j+1,spec[k].domain)&&j%map.W>3&&j/map.W>3){cell=j;break;}
            assert(cell>=0);
            auto& e=g.add(0,k,map.pos(cell));V before=e.p;
            g.steer(e,before+V{1,0},.1f);
            assert(fabsf(dist(e.p,before)-spec[k].speed*rule(terrain).speed*dt)<.001f);
            e.p=before;g.hit(e,10);
            assert(fabsf(e.hp-(spec[k].hp-10*rule(terrain).damage))<.01f);
        }
    }
    std::cout<<"Map routes, build sites, terrain speed and protection passed\n";
}
static void checkFormation(){
    Game g;g.load(MapId::Divide);g.bots[1]=false;g.find(1,HQ)->cd=240;
    for(int k=0;k<128;k++){
        V offset{(k%16-8)*2.f,(k/16-4)*2.f};
        auto& u=g.add(0,Tank,g.nav.home(0)+offset);
        g.command(u,g.nav.home(1)+offset);
    }
    run(g,.2f);
    // A single formation may have 128 different final slots. Its long-distance
    // routes must fit in cache together, including cells past the 16-bit limit.
    assert(g.nav.cache.size()<24);
    auto first=g.nav.cache.size();
    run(g,1);
    assert(g.nav.cache.size()==first);
    for(auto& e:g.all)if(e.k==Tank)assert(e.moving&&g.nav.ok(g.nav.cell(e.p),Land));
}
static void checkLevels(){
    for(bool fixed:{false,true})for(bool blitz:{false,true}){
        int last=0;
        for(auto level:{Difficulty::Easy,Difficulty::Medium,Difficulty::Hard}){
            Game g;g.difficulty=level;g.stationary=fixed;g.reset(blitz);
            assert(g.all.size()==2&&g.team[1].cap==6&&g.team[1].metal==g.team[0].metal);
            run(g,10/g.rate());
            assert((g.team[1].turn==0)==(level==Difficulty::Easy));
            run(g,85/g.rate());
            assert(g.team[1].turn>last&&g.find(1,Mine)&&g.find(1,Factory));
            last=g.team[1].turn;
            int workers=0;
            for(auto& e:g.all)if(e.k==Engineer&&e.side==1&&e.up())workers++;
            assert(workers==(level==Difficulty::Hard?2:1));
        }
    }
    std::cout<<"Three AI levels on both presets and both HQs passed\n";
}
static void checkSupport(){
    Game g;g.bots[1]=false;
    auto& hub=g.add(0,ShieldHub,{34,96});
    auto& pack=g.add(0,ShieldPack,{30,101});
    auto& store=g.add(0,Factory,{31,101});
    auto& far=g.add(0,Field,{65,98});
    auto& enemy=g.add(1,Radar,{37,95});
    enemy.progress=.5f;
    assert(g.protector(store)==&hub&&!g.protector(far)&&!g.protector(enemy));
    g.hit(store,690);
    assert(store.hp==spec[Factory].hp-90&&hub.shield==0&&pack.shield==240);
    g.hit(store,60);assert(pack.shield==180&&g.protector(store)==&pack);
    hub.progress=.5f;pack.carrier=77;
    assert(!g.protector(store));
    hub.progress=1;pack.carrier=0;
    enemy.hp=0;
    run(g,5.9f);
    assert(g.find(0,ShieldHub)->shield==0&&g.find(0,ShieldPack)->shield==180);
    run(g,2.1f);assert(g.find(0,ShieldHub)->shield>75&&g.find(0,ShieldPack)->shield>215);
    run(g,20);assert(g.find(0,ShieldHub)->shield==600&&g.find(0,ShieldPack)->shield==240);
    g.reset(false);
    auto& builder=g.add(0,Engineer,{42,92});
    auto& f=g.add(0,Factory,{40,100});
    g.add(0,Power,{12,106});g.economy();
    assert(g.enqueue(*g.find(0,HQ),ShieldPack)=="Wrong producer");
    assert(g.enqueue(f,ShieldPack).empty());
    V p{46,92};
    assert(g.place(builder,ShieldHub,p,true).empty());
    run(g,17);
    assert(g.find(0,ShieldHub)&&g.find(0,ShieldPack)&&g.team[0].load==10&&g.team[0].units==2);
    g.reset(false);
    auto& depot=g.add(0,Depot,{40,96});
    auto& unit=g.add(0,Tank,{44,96});
    auto& ground=g.add(0,Tank,{62,96});
    auto& plane=g.add(0,Jet,{64,97});
    g.add(0,Field,{60,97});
    unit.hp-=100;ground.hp-=100;plane.hp-=80;
    auto& dock=g.add(0,Depot,{46,68});auto& boat=g.add(0,Boat,{49,68});boat.hp-=55;
    run(g,2);
    assert(depot.repairFlash>0&&dock.model()==Drydock&&dock.repairFlash>0);
    assert(fabsf(unit.hp-spec[Tank].hp+62)<.02f&&ground.hp==spec[Tank].hp-100);
    assert(fabsf(plane.hp-spec[Jet].hp+42)<.02f&&fabsf(boat.hp-spec[Boat].hp+17)<.02f);
    run(g,8);
    assert(unit.hp==spec[Tank].hp&&boat.hp==spec[Boat].hp&&!depot.repairFlash);
    std::cout<<"Shield production, overlap, overflow, recharge and land, sea and air repairs passed\n";
}
static void checkBuilders(){
    Game g;g.bots[1]=false;
    g.team[0].metal=1200;
    auto& worker=g.add(0,Engineer,{35,96});
    V a{40,100},b{34,100},c{26,106};
    assert(g.place(worker,Factory,a,true).empty());
    assert(g.place(worker,Power,b,true,true).empty());
    assert(g.place(worker,Depot,c,true,true).empty());
    assert(worker.orders.size()==3);
    run(g,4);auto* site=g.find(0,Depot,false);
    assert(site&&site->progress==0&&g.find(0,Power,false)->progress==0);
    float before=g.team[0].metal;
    g.cancelSite(*site);
    assert(worker.orders.size()==2&&g.team[0].metal==before+150);
    g.cancelSite(*site);assert(g.team[0].metal==before+150);
    run(g,25);
    assert(g.find(0,Factory)&&g.find(0,Power)&&!g.find(0,Depot,false));
    auto& ally=g.add(0,Tank,worker.p+V{-4,0});
    ally.hp-=50;g.command(worker,ally.p,false,ally.id);
    run(g,2);assert(ally.repairFlash>0&&ally.hp>spec[Tank].hp-40);
    g.command(worker,{22,108},true);run(g,9);
    assert(ally.hp==spec[Tank].hp&&worker.orders.empty());
    std::cout<<"Successive builds, cancellation and engineer repairs passed\n";
}
static void checkOrders(){
    Game g;g.bots[1]=false;
    auto& worker=g.add(0,Engineer,{35,96});
    auto& ally=g.add(0,Tank,{47,99});
    ally.hp-=40;
    g.beacons[0]=Beacon{{62,99}};
    V pad{40,100};
    assert(g.idle(worker)&&g.command(worker,{35,102}));
    assert(g.place(worker,Power,pad,true,true).empty());
    assert(g.command(worker,ally.p,true,ally.id));
    assert(g.command(worker,g.beacons[0].p,true,0,false,0));
    assert(g.command(worker,{78,100},true));
    assert(worker.orders.size()==5&&!g.idle(worker));
    for(int i=0;i<1200&&!worker.orders.empty();++i){
        if(worker.orders.size()==1)assert(g.beacons[0].owner==0);
        assert(worker.finishedTick<0);
        g.step();
    }
    assert(g.find(0,Power)&&ally.hp==ally.type().hp&&dist(worker.p,{78,100})<2);
    assert(worker.finishedTick==g.ticks&&g.idle(worker));
    assert(g.command(worker,{56,95})&&worker.finishedTick<0);
    for(int i=1;i<maxOrders;++i)assert(g.command(worker,{45,97},true));
    assert(!g.command(worker,{49,97},true)&&worker.orders.size()==maxOrders);
    worker.orders.clear();g.step();assert(worker.finishedTick<0);
    g.command(worker,{68,95});g.command(worker,{58,95},true,0,true);
    run(g,12);assert(worker.orders.size()==2&&worker.finishedTick<0&&!g.idle(worker));
    g.command(worker,{50,100},true);run(g,12);assert(g.idle(worker));
    g.command(ally,worker.p,false,worker.id);g.command(ally,{64,95},true);
    run(g,12);assert(g.idle(ally)&&dist(ally.p,{64,95})<2);
    auto& spare=g.add(0,Engineer,{38,103});
    V site{35,100};assert(g.place(spare,Depot,site,true).empty());
    auto* depot=g.find(0,Depot,false);assert(depot);
    g.command(spare,{25,98});g.command(worker,site,false,depot->id);
    run(g,20);assert(g.find(0,Depot)&&g.idle(worker));
    auto& ferry=g.add(0,Ferry,{34,89});ally.carrier=ferry.id;
    assert(!g.idle(ally)&&!g.idle(ferry));ally.carrier=0;
    auto& enemy=g.add(1,Tank,{74,95});
    g.command(ally,enemy.p,false,enemy.id);enemy.hp=0;
    g.step();assert(ally.orders.empty()&&!ally.moving);
    std::cout<<"Mixed orders, completion, patrol, replacement builders and busy units passed\n";
}
static void checkOrderHandoffs(){
    Game g;g.bots[1]=false;
    auto& original=g.add(0,Engineer,{35,96});
    auto& other=g.add(0,Engineer,{38,102});
    g.beacons[0]=Beacon{{55,96}};
    g.command(original,g.beacons[0].p,false,0,false,0);
    V site{40,100};
    assert(g.place(original,Depot,site,true,true).empty());
    auto* depot=g.find(0,Depot,false);assert(depot);
    int depotId=depot->id;
    auto& rival=g.add(1,ShieldPack,g.beacons[0].p);
    g.command(other,site,false,depotId);
    run(g,10);assert(depot->up()&&depot->builder==other.id&&g.idle(other)&&original.orders.size()==2);
    rival.p={136,34};
    run(g,30);assert(g.idle(original));
    original.hp-=110;
    g.command(original,site,false,depotId);g.command(original,{18,102},true);
    run(g,15);assert(g.idle(original)&&original.hp==original.type().hp&&dist(original.p,{18,102})<2);
    auto& f=g.add(0,Factory,{54,98});
    g.add(0,Power,{64,104});
    g.economy();g.command(f,{66,92},false,0,true);
    assert(g.enqueue(f,Tank).empty());run(g,8);
    auto* child=g.find(0,Tank);
    assert(child&&child->orders.size()==2&&child->orders.front().patrol&&child->orders.back().patrol);
    run(g,22);assert(child->orders.size()==2&&!g.idle(*child));
    // Cross-domain movement must reach the actual target rather than just
    // the edge of range around a projected route endpoint.
    auto& ship=g.add(0,Cruiser,{52,62});
    auto& goal=g.add(1,Depot,{52,90});goal.sight=2;
    assert(dist(goal.p,g.nav.snap(goal.p,Sea))<ship.type().range);
    g.command(ship,goal.p,false,goal.id);g.command(ship,{46,63},true);
    for(int tick=0;tick<320&&ship.orders.size()>1;++tick){
        g.walk(ship);g.fight(ship);if(ship.cd>0)break;
    }
    assert(goal.hp<goal.type().hp);
    std::cout<<"Builder handoff, service visits, factory patrols and coastal orders passed\n";
}
static void checkStances(){
    Game g;g.bots[1]=false;
    auto& a=g.add(0,Jet,{40,90});
    auto& b=g.add(1,Jet,{44,90});b.sight=2;
    auto checkDamage=[&](float ratio){
        float hp=b.hp;a.cd=0;g.fight(a);
        assert(fabsf(hp-b.hp-a.type().damage*ratio)<.001f);
    };
    checkDamage(1);
    assert(a.setStance(Stance::Attack)&&a.setStance(Stance::Attack));
    checkDamage(1.1f);
    assert(a.setStance(Stance::Balanced)&&b.setStance(Stance::Defense));
    checkDamage(.9f);
    auto& shield=g.add(1,ShieldHub,b.p);shield.shield=8;
    float hp=b.hp;g.hit(b,18);
    assert(shield.shield==0&&fabsf(hp-b.hp-9)<.001f);
    auto& helper=g.add(0,Engineer,{52,96});
    assert(helper.setStance(Stance::Defense)&&!helper.setStance(Stance::Attack));
    assert(helper.stance==Stance::Defense&&!shield.setStance(Stance::Defense));
    std::cout<<"Stance changes, shield overflow and support eligibility passed\n";
}
static void checkBattleEstimate(){
    Game g;g.players=4;g.load(MapId::Badlands);
    V p=g.beacons[0].p;
    auto& unit=g.add(0,Tank,p-V{8,0});
    auto& target=g.add(1,Tank,p);
    auto estimate=[&](){return g.estimate({unit.id},target);};
    auto reveal=[](Entity& e,int sight){e.sight=e.contacts[0]=sight;};
    assert(estimate().chance==-1);
    reveal(target,1);assert(estimate().chance==-1);
    reveal(target,2);
    assert(g.estimate({},target).chance==-1&&g.estimate({unit.id},unit).chance==-1);
    auto& factory=g.add(0,Factory,p-V{20,0});
    assert(g.estimate({factory.id},target).chance==-1);
    unit.hp=0;assert(estimate().chance==-1);unit.hp=unit.type().hp;
    target.hp=0;assert(estimate().chance==-1);target.hp=target.type().hp;
    auto even=estimate();
    assert(even.able==1&&even.nearby==0&&even.chance>0&&even.chance<100);
    target.setStance(Stance::Defense);assert(estimate().chance<even.chance);
    target.setStance(Stance::Balanced);
    unit.setStance(Stance::Attack);assert(estimate().chance>even.chance);
    unit.setStance(Stance::Balanced);
    auto& wing=g.add(0,Tank,p-V{7,1});
    auto pair=g.estimate({unit.id,wing.id},target);
    assert(pair.able==2&&pair.chance>even.chance&&pair.chance<=99);

    // A third faction, radar-only contacts and distant support must not
    // influence the prediction or the suggested reinforcement.
    auto lone=estimate();
    auto& other=g.add(2,Tank,p+V{2,0});reveal(other,2);
    auto& backup=g.add(1,Tank,p+V{16,0});reveal(backup,2);
    auto& shield=g.add(1,ShieldHub,p+V{0,4});reveal(shield,1);
    auto unchanged=[&](){
        auto r=estimate();
        assert(r.nearby==0&&r.chance==lone.chance&&r.able==lone.able);
        assert(r.addId==lone.addId&&r.extra==lone.extra&&r.improved==lone.improved);
    };
    unchanged();
    backup.p=p+V{5,0};reveal(backup,0);unchanged();
    reveal(backup,2);auto supported=estimate();
    assert(supported.nearby==1&&supported.chance<lone.chance);
    reveal(backup,0);reveal(shield,2);
    assert(g.command(unit,p+V{0,6}));
    auto route=unit.orders.front();
    auto protectedTarget=estimate();
    assert(protectedTarget.chance<lone.chance);
    assert(g.ticks==0&&g.fx.empty()&&unit.cd==0&&target.cd==0);
    assert(target.hp==target.type().hp&&unit.hp==unit.type().hp&&shield.shield==shieldMax(shield.k));
    assert(unit.orders.size()==1&&dist(unit.orders.front().p,route.p)==0&&wing.orders.empty());

    g.reset(MatchMode::Frontier);
    auto& tank=g.add(0,Tank,p-V{6,0});
    auto& enemy=g.add(1,Gunship,p);reveal(enemy,2);
    auto& aa=g.add(0,Truck,p+V{4,0});
    auto suggestion=[&](){return g.estimate({tank.id},enemy);};
    auto fallback=[&](){
        auto r=suggestion();
        assert(r.chance==0&&!r.able&&!r.addId&&r.extra!=MeshCount&&r.improved>0);
        assert(targets(r.extra)&InAir);
    };
    aa.cd=1;fallback();aa.cd=0;
    aa.progress=.5f;fallback();aa.progress=1;
    aa.p=p+V{46,0};fallback();aa.p=p+V{4,0};
    g.command(aa,p+V{9,0});fallback();aa.orders.clear();
    auto ready=suggestion();
    assert(!ready.chance&&ready.addId==aa.id&&ready.improved>0&&ready.improved<=99);
    assert(g.idle(aa)&&tank.orders.empty());
    std::cout<<"Battle estimate, visible support, stances, shields and eligible reinforcements passed\n";
}
static void checkTechCoreBackup(){
    Game g;g.bots[1]=false;
    g.cover.assign(g.cover.size(),{}); // Keep salvage out of the construction price.
    g.add(0,Power,{24,106});
    g.add(0,Factory,{40,100});
    g.add(0,Core,{17,107});
    auto& fighter=g.add(0,Jet,{60,96});
    auto& worker=g.add(0,Engineer,{51,106});
    g.economy();
    auto& team=g.team[0];team.metal=1200;
    int oneCoreLoad=team.load;
    V site{55,107};
    assert(g.place(worker,Core,site,true).empty()&&team.metal==1200-spec[Core].cost);
    run(g,25);
    assert(team.core&&team.load==oneCoreLoad+drain(Core));
    auto& rival=g.add(1,Jet,{63,96});rival.sight=2;
    g.fight(fighter);
    assert(fighter.hp==spec[Jet].hp&&rival.hp==spec[Jet].hp-spec[Jet].damage);
    rival.hp=0;
    auto factory=[&]()->Entity&{return *g.find(0,Factory);};
    assert(g.enqueue(factory(),Arty).empty());
    run(g,2);
    assert(g.producing(factory())&&fabsf(factory().built-2)<.001f);
    g.hit(*g.find(0,Core),1000);run(g,2);
    assert(team.core&&team.load==oneCoreLoad&&g.producing(factory()));
    assert(fabsf(factory().built-4)<.001f);
    float paidProgress=factory().built;
    g.hit(*g.find(0,Core),1000);run(g,2);
    assert(!team.core&&factory().job==Job::Tech&&factory().built==paidProgress);
    assert(factory().queue.size()==1&&!team.reserved);
    float metal=team.metal;
    g.add(0,Core,site);g.economy();
    assert(g.producing(factory())&&factory().built==paidProgress&&team.metal==metal);
    run(g,9);assert(g.find(0,Arty)&&factory().queue.empty());
    std::cout<<"Tech Core redundancy, normal production rate and paid job recovery passed\n";
}
static void checkTargets(){
    Game g;g.bots[1]=false;
    auto& land=g.add(1,Tank,{38,98});auto& sea=g.add(1,Ship,{44,68});
    auto& air=g.add(1,Jet,{39,98});auto& sub=g.add(1,Sub,{38,68});
    auto& rig=g.add(1,Mine,{46,79});auto& carrier=g.add(1,ShieldPack,{43,68});
    assert(g.targetClass(rig)==OnWater&&g.targetClass(carrier)==OnWater);
    carrier.p={38,98};assert(g.targetClass(carrier)==OnLand);
    const char* expected[]={"1100","1000","0010","1100","0101","1110","0100","1100",
        "0010","0000","1101","1000","0000","1110","1100","0000","0000","0000",
        "0000","0000","0000","0000","0000","0000","1000","0010","0000","0000"};
    static_assert(sizeof(expected)/sizeof(*expected)==ShieldPack+1);
    for(int k=0;k<=ShieldPack;k++){
        auto& source=g.add(0,Kind(k),{30,96});
        int j=0;
        for(auto* obj:{&land,&sea,&air,&sub}){
            assert(g.canHit(source,*obj)==(expected[k][j]=='1'));
            ++j;
        }
        assert(g.canHit(source,rig)==(expected[k][1]=='1'));
        assert(!g.canHit(source,*g.find(0,HQ)));
        assert(bool(targets(source.k))==bool(source.type().damage));
    }
    auto& buoy=g.add(0,Turret,{44,68});
    assert(g.canHit(buoy,sea)&&!g.canHit(buoy,land)&&!g.canHit(buoy,air));
    auto& tank=*g.find(0,Tank);
    g.command(tank,{25,96});auto prior=tank.orders.front().p;
    g.command(tank,air.p,false,air.id);
    assert(!tank.orders.front().focus&&sq(tank.orders.front().p-prior)==0);
    g.command(tank,land.p,false,land.id);assert(tank.orders.front().focus==land.id);
    g.reset(false);
    auto& aa=g.add(0,Truck,{62,96});auto& surface=g.add(1,Tank,{64,96});
    auto& flyer=g.add(1,Jet,{69,96});
    g.scan();g.fight(aa);
    assert(flyer.hp<spec[Jet].hp&&surface.hp==spec[Tank].hp);
    std::cout<<"All target roles, buoy, mobile water transitions and incompatible orders passed\n";
}
static void checkGrid(){
    Game g;g.bots[1]=false;
    for(Kind k=Raider;k<HQ;k=Kind(k+1))assert(drain(k)>0);
    for(bool fixed:{false,true})for(bool fast:{false,true}){
        g.stationary=fixed;g.reset(fast);
        assert(g.all.size()==2);
        for(int s:{0,1}){
            auto& t=g.team[s];auto* h=g.find(s,HQ);
            assert(h&&h->fixed==fixed&&h->queue.empty()&&dist(h->p,g.nav.home(s))<.01f);
            assert(t.metal==520&&t.units==0&&t.income==2*g.rate()&&t.points==500);
            assert(t.cap==6&&t.load==0&&t.freePower()==6&&!t.powerWait);
        }
        auto& f=g.add(0,Factory,{40,100});
        g.economy();
        auto& t=g.team[0];
        f.repeat=true;
        assert(g.enqueue(f,Tank).empty()&&t.reserved==2&&t.freePower()==2);
        run(g,15/g.rate());
        assert(t.units==2&&t.load==6&&t.reserved==0&&t.powerWait);
        assert(f.job==Job::Power&&f.queue.size()==1&&f.built<0);
        float before=t.metal;
        run(g,8/g.rate());
        assert(t.units==2&&fabsf(t.metal-before-16)<.05f);
        g.cancel(f);
        assert(!t.powerWait&&fabsf(t.metal-before-16)<.05f);
        f.repeat=false;
        assert(g.enqueue(f,Tank).empty()&&f.job==Job::Power);
        V site{24,106};auto& hq=*g.find(0,HQ);
        if(fixed){
            V far{70,100};
            assert(!g.place(hq,Power,far,false).empty());
            assert(!g.place(hq,Factory,far,false).empty());
        }
        assert(g.place(hq,Power,site,true).empty());
        assert(t.cap==6&&fabsf(t.metal-before-16+spec[Power].cost)<.05f);
        run(g,21/g.rate());
        assert(t.cap==18&&t.load==8&&t.units==3&&f.queue.empty()&&!t.powerWait);
    }
    g.stationary=false;g.reset(false);
    auto& t=g.team[0];
    auto& first=g.add(0,Factory,{40,100});
    auto& second=g.add(0,Factory,{66,100});
    g.economy();
    second.repeat=true;
    assert(g.enqueue(second,Tank).empty()&&g.enqueue(first,Tank).empty());
    assert(t.freePower()==0&&second.job==Job::Running&&first.job==Job::Power&&t.metal==415);
    run(g,8);
    assert(t.units==1&&t.powerWait&&t.reserved==0);
    g.hit(*g.find(0,Tank),1000);
    run(g,.1f);
    assert(g.find(0,Factory)->job==Job::Running&&t.reserved==2&&t.powerWait);
    run(g,8);
    assert(t.units==1&&g.find(0,Factory)->queue.empty());

    g.reset(false);
    // Isolate the prepaid job's accounting from the moving tank's salvage income.
    std::fill(g.cover.begin(),g.cover.end(),Cover{});
    g.add(0,Factory,{40,100});
    g.add(0,Tank,{42,94});g.add(0,Tank,{48,94});
    g.add(0,Power,{12,106});g.economy();
    assert(g.enqueue(*g.find(0,Factory),Tank).empty());
    run(g,3);
    g.hit(*g.find(0,Power),1000);run(g,.1f);
    auto& paused=*g.find(0,Factory);
    float saved=paused.built;
    assert(saved>=2.9f&&paused.job==Job::Power&&t.reserved==0);
    auto& ferry=g.add(0,Ferry,{60,100});
    auto& tank=*g.find(0,Tank);V start=tank.p;
    auto& passenger=g.all[4];
    assert(passenger.k==Tank&&passenger.id!=tank.id);
    g.command(tank,{65,94});
    passenger.carrier=ferry.id;
    ferry.drop={155,24};
    run(g,2);
    assert(dist(start,tank.p)>4&&passenger.carrier==ferry.id);
    assert(t.units==3&&t.load==8&&t.freePower()==-2&&paused.built==saved);
    float bank=t.metal;
    g.add(0,Power,{12,106});g.economy();
    assert(t.metal==bank&&g.producing(paused)&&t.reserved==2);
    run(g,4.2f);
    assert(paused.queue.empty()&&t.units==4&&fabsf(t.metal-bank-8.4f)<.05f);
    bank=t.metal;
    assert(g.enqueue(paused,Tank).empty());
    g.hit(*g.find(0,Power),1000);g.economy();
    assert(paused.job==Job::Power);
    g.cancel(paused);
    assert(t.metal==bank&&!t.powerWait&&paused.queue.empty());

    // Affordability, cancellation and power are independent across queues.
    g.reset(false);
    auto& waiting=g.add(0,Factory,{40,100});
    auto& next=g.add(0,Factory,{60,100});
    g.economy();t.metal=100;
    assert(g.enqueue(waiting,Tank).empty()&&waiting.job==Job::Metal&&t.reserved==0);
    run(g,3);
    assert(g.producing(waiting)&&t.reserved==2&&fabsf(t.metal-1)<.01f);
    assert(g.enqueue(next,Tank).empty()&&next.job==Job::Power);
    g.cancel(waiting);
    assert(g.producing(next)&&t.reserved==2&&fabsf(t.metal-1)<.01f);
    g.cancel(next);
    assert(t.freePower()==2&&fabsf(t.metal-106)<.01f);
    assert(g.enqueue(waiting,Tank).empty());
    assert(g.enqueue(waiting,Truck).empty());
    g.cancel(waiting);
    assert(waiting.queue.size()==1&&t.reserved==2&&fabsf(t.metal-1)<.01f);

    g.stationary=true;g.reset(false);
    g.add(0,Factory,{40,100});g.add(0,Field,{36,107});g.add(0,Raider,{52,96});g.economy();
    auto& hq=*g.find(0,HQ);
    assert(g.enqueue(hq,Engineer).empty()&&hq.job==Job::Power);
    V recovery{24,106};
    assert(g.place(hq,Power,recovery,true).empty());
    run(g,15);
    assert(g.find(0,Engineer)&&t.load==7&&t.cap==18&&t.freePower()==11);

    g.reset(false);
    auto& factory=g.add(0,Factory,{40,100});
    for(int i=0;i<18;++i)g.add(0,Power,{float(8+4*i),110});
    for(int i=0;i<200;++i)g.add(0,Raider,{float(10+i%50),float(94+i/50)});
    g.economy();
    assert(g.enqueue(factory,Raider).empty());run(g,4.2f);
    assert(t.units==201&&t.load==203);
    // A large powered force can complete another unit beyond the old storage size.
    g.reset(false);
    auto& largeFactory=g.add(0,Factory,{40,100});
    for(int i=0;i<86;++i)g.add(0,Power,{float(8+4*(i%32)),float(108+4*(i/32))});
    for(int i=0;i<1024;++i)g.add(0,Raider,{float(4+i%128),float(86+i/128)});
    g.economy();
    assert(g.enqueue(largeFactory,Raider).empty());
    largeFactory.built=spec[Raider].seconds-dt;
    g.step();
    assert(t.units==1025&&largeFactory.queue.empty()&&t.load==1027&&t.reserved==0);
    std::cout<<"HQ openings, grid, concurrent queues, recovery, cargo and powered growth passed\n";
}
static void checkCapture(){
    Game g;g.bots[1]=false;
    auto& b=g.beacons[0];V p=b.p;
    g.add(0,Jet,p);g.add(0,Turret,p);g.add(0,Tank,p).carrier=123;
    g.add(1,Tank,p).progress=.25f;g.add(1,Engineer,p).hp=0;
    g.add(1,HQ,p).reboot=1;g.add(1,HQ,p).fixed=true;
    g.score();assert(!b.weight[0]&&!b.weight[1]&&!b.claim);
    g.add(0,Tank,p);g.score();float tankStep=b.claim;
    g.add(1,Raider,p);g.score();float lightStep=b.claim-tankStep;
    assert(b.contested&&b.balance()==1&&tankStep>lightStep&&lightStep>0);
    g.add(1,Engineer,p);float hold=b.claim;
    for(int i=0;i<40;++i)g.score();
    assert(b.balance()==0&&b.claim==hold&&!b.scoring());
    auto& ally=g.add(0,Truck,p);
    for(int i=0;i<100;++i)g.score();
    assert(b.owner==0&&b.scoring()&&g.team[0].held==1&&g.team[0].income==3);
    ally.p=p+V{10,0};g.score();
    assert(b.owner==0&&!b.scoring()&&g.team[0].income==2);
    g.add(1,Raider,p);
    for(int i=0;i<100;++i)g.score();
    assert(b.owner==-1&&!b.claim);
    for(int i=0;i<100;++i)g.score();
    assert(b.owner==1&&b.scoring()&&g.team[1].held==1);
    g.reset(false);auto& sea=g.beacons[1];
    for(int i=0;i<10;++i)g.add(0,Ship,sea.p);
    g.add(1,Cruiser,sea.p);g.score();
    assert(sea.balance()==28&&fabsf(sea.claim-3*lightStep)<.0001f);
    assert(captureWeight(Leviathan)==4&&captureWeight(HQ)==3);
    std::cout<<"Weighted capture, ties, reversals, income and rate cap passed\n";
}
static void checkModes(){
    Game g;g.bots[1]=false;
    g.reset(MatchMode::Flags);
    auto& own=g.flags[0];auto& red=g.flags[1];
    V site=own.home;
    assert(!g.place(*g.find(0,HQ),Factory,site,false).empty());
    g.add(0,Jet,red.home);
    g.step();assert(!red.carrier);
    auto& ours=g.add(0,Raider,red.home);
    auto& theirs=g.add(1,Raider,own.home);
    g.step();assert(own.carrier==theirs.id&&red.carrier==ours.id);
    assert(ours.orders.size()==1&&dist(ours.orders.front().p,own.home)<1);
    ours.p=own.home;theirs.p={42,97};
    g.step();assert(!g.team[0].captures&&red.carrier==ours.id);
    int chaserId=ours.id;
    theirs.hp=0;g.step();
    assert(own.dropped&&!own.carrier&&own.returnTick>g.ticks);
    auto& friendUnit=g.add(0,Tank,own.p);
    g.step();assert(!own.dropped&&!red.carrier&&g.team[0].captures==1);
    assert(dist(own.p,own.home)==0&&dist(red.p,red.home)==0);
    friendUnit.p=red.home;g.step();assert(red.carrier==friendUnit.id);
    friendUnit.p={73,96};g.step();friendUnit.hp=0;g.step();
    assert(red.dropped&&g.get(chaserId));
    run(g,19);assert(red.dropped);
    run(g,1);assert(!red.dropped&&red.p.x==red.home.x);
    g.ticks=11999;g.step();assert(g.winner==0);
    g.reset(MatchMode::Hill);
    auto& hill=g.beacons[2];g.add(0,Tank,hill.p);
    g.beacons[0].owner=1;g.beacons[0].claim=-1;
    run(g,6);assert(g.team[0].hillTicks>0&&!g.team[1].hillTicks);
    int total=g.team[0].hillTicks;
    g.add(1,Tank,hill.p);g.step();assert(g.team[0].hillTicks==total);
    g.ticks=11999;g.step();assert(g.winner==0);
    g.reset(MatchMode::Siege);g.ticks=11998;g.step();
    g.hit(*g.find(1,HQ),5000);assert(g.find(1,HQ));
    g.step();assert(g.winner<0);
    g.hit(*g.find(1,HQ),5000);g.step();assert(g.winner==0);
    g.reset(MatchMode::Siege);g.ticks=17999;g.step();assert(g.winner==2);
    g.reset(MatchMode::Siege);g.ticks=17999;g.hit(*g.find(0,HQ),100);g.step();assert(g.winner==1);
    std::cout<<"Flag races, drops, recoveries, hill contests and siege outcomes passed\n";
}
int main(){
    checkModes();
    {
        Game practice;practice.reset(true);practice.practice=true;
        run(practice,610);
        assert(practice.winner<0&&practice.all.size()==2&&practice.time>Game::opening);
        practice.reset(true);assert(!practice.practice);
    }
    checkOrders();
    checkOrderHandoffs();
    checkStances();
    checkBattleEstimate();
    checkTechCoreBackup();
    checkCapture();
    checkClearing();
    checkBatches();
    checkTerrain();
    checkFormation();
    checkLevels();
    checkSupport();
    checkBuilders();
    checkTargets();
    checkGrid();
    Game g;g.bots[1]=false;
    assert(g.find(0,HQ)->mobile());
    assert(g.nav.model(Mine,{46,79})==Rig&&g.nav.model(Mine,{20,98})==Mine);
    for(auto [k,version]:std::array<std::pair<Kind,Kind>,4>{{{Radar,Sonar},{Turret,Buoy},{Flak,Barge},{Depot,Drydock}}}){
        assert(g.nav.model(k,{40,68})==version);
        assert(g.nav.model(k,{30,96})==k);
        assert(titleOf(version)!=nullptr);
    }
    g.add(0,Mine,{20,98});
    g.add(0,Power,{24,106});
    g.add(0,Factory,{40,100});
    g.add(0,Engineer,{24,91});
    g.economy();
    auto& f=*g.find(0,Factory);
    assert(!g.enqueue(f,Arty).empty());
    auto& eng=*g.find(0,Engineer);
    V water{46,79};
    assert(g.place(eng,Mine,water,true).empty());
    run(g,14);
    assert(g.team[0].income==12);
    V p{16,107};
    assert(g.place(eng,Core,p,true).empty());
    run(g,33);assert(g.team[0].core);
    assert(g.enqueue(f,Arty).empty());
    run(g,3);
    g.hit(*g.find(0,Core),1000);run(g,.1f);
    float prev=f.built;
    run(g,14);assert(f.built==prev&&!g.find(0,Arty)&&!g.producing(f));
    g.add(0,Core,{16,107});run(g,14);
    assert(g.find(0,Arty));
    g.command(f,{63,98});
    f.repeat=true;g.enqueue(f,Tank);
    int n=g.team[0].units;
    run(g,17);assert(g.team[0].units>=n+2&&f.queue.size()==1);
    g.reset(false);
    g.add(0,Tank,{43,94});g.add(0,Tank,{47,95});g.add(0,Tank,{45,99});
    g.add(0,Ferry,{36,101});
    for(auto& a:g.all)if(a.k==Tank&&!a.side)g.command(a,g.nav.middle);
    run(g,20);
    for(auto& a:g.all)if(a.k==Tank&&!a.side)assert(!a.carrier&&g.nav.island(a.p));
    assert(g.beacons[2].owner==0&&g.team[1].points<500);
    g.add(1,Truck,g.nav.middle);g.score();
    assert(g.beacons[2].contested&&g.beacons[2].balance()==5&&g.team[0].held==1);
    g.reset(true);
    g.add(0,Mine,{20,98});
    g.add(0,Boat,g.beacons[1].p);
    run(g,4);
    assert(g.team[0].held==1&&g.team[0].income==14);
    run(g,595.9f);assert(g.winner<0);
    run(g,.1f);assert(g.winner==0&&g.time==600);
    g.reset(true);
    g.team[0].points=100;g.time=Game::opening;
    g.hit(*g.find(1,HQ),4000);g.score();
    assert(g.winner==1&&g.result=="Blitz time limit");
    g.reset(false);
    g.hit(*g.find(0,HQ),4000);g.step();assert(g.winner<0);
    run(g,599.9f);assert(g.winner<0&&g.find(0,HQ));
    run(g,.1f);
    g.hit(*g.find(0,HQ),4000);g.step();assert(g.winner==1);
    g.reset(false);
    auto& scout=g.add(0,Raider,{36,89});
    g.command(scout,g.nav.middle);
    run(g,22);assert(dist(scout.p,g.nav.middle)<6);
    g.reset(false);
    auto& a=g.add(0,Tank,{51,100});
    g.command(a,{54,31});run(g,45);
    assert(dist(a.p,{54,31})<5);
    g.reset(false);
    g.stationary=true;g.reset(false);
    auto& base=*g.find(0,HQ);
    assert(base.fixed&&!base.mobile()&&!base.builds()&&base.model()==Anchor);
    assert(g.find(1,HQ)->fixed);
    g.command(base,{42,95});
    assert(base.orders.empty()&&base.rally.size()==1);
    int startCount=g.team[0].units;
    assert(g.enqueue(base,Engineer).empty()&&g.producing(base));
    run(g,7);
    assert(dist(base.p,g.nav.home(0))<.1f&&g.team[0].units==startCount+1);
    g.add(0,Factory,{40,100});g.add(0,Power,{24,106});g.add(0,Power,{12,102});
    g.add(0,Yard,{34,75});g.economy();
    auto& yard=*g.find(0,Yard);
    assert(!g.enqueue(yard,Leviathan).empty());
    g.add(0,Core,{16,107});g.economy();
    g.team[0].metal=3000;
    assert(g.enqueue(yard,Leviathan).empty()&&!g.enqueue(yard,Leviathan).empty());
    run(g,54);
    assert(g.find(0,Leviathan)&&!g.enqueue(yard,Leviathan).empty());
    auto& pilot=*g.find(0,Leviathan);
    assert(g.enqueue(pilot,Jet).empty());
    g.command(pilot,{70,99});run(g,24);
    assert(g.nav.coast(pilot.p)>0&&pilot.queue.empty());
    auto& worker=*g.find(0,Engineer);
    V test{69.5f,98.5f};
    assert(g.place(worker,Factory,test,false).empty()&&test.x==70&&test.z==98);
    test={44,102};
    assert(g.place(worker,Field,test,false)=="Site occupied");
    g.ticks=12000;g.step();g.hit(base,9000);g.step();assert(g.winner==1);
    g.stationary=false;g.reset(false);
    for(int s:{0,1})for(int i=0;i<150;++i){
        auto& u=g.add(s,Kind(i%12),g.nav.mirror({7.f+float(i%25)*2,96.f+float(i/25)*3},s));
        g.command(u,g.beacons[i%5].p);
    }
    auto start=std::chrono::steady_clock::now();
    run(g,12);
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"Initial 300+ mobiles, 240 simulation steps in "<<elapsed<<"s. Remaining "<<g.all.size()<<" entities\n";
    for(auto& u:g.all)assert(std::isfinite(u.p.x)&&std::isfinite(u.p.z)&&u.p.x>=0&&u.p.x<g.nav.W&&u.p.z>=0&&u.p.z<g.nav.H);
    for(bool fixed:{false,true})for(int mode:{0,1}){
        g.stationary=fixed;
        g.reset(mode!=0);g.bots[1]=true;
        run(g,195/g.rate());
        std::cout<<"Fixed HQ "<<fixed<<" blitz "<<mode<<" AI units "<<g.team[1].units<<" power "<<g.team[1].load<<"/"<<g.team[1].cap<<" income "<<g.team[1].income<<"\n";
        for(auto k:{Engineer,Mine,Power,Factory,Yard,Field,Core}){
            if(!g.find(1,k))std::cerr<<"Missing "<<spec[k].name<<" bank "<<g.team[1].metal<<" site "<<(g.find(1,k,false)?g.find(1,k,false)->progress:-1)<<"\n";
            assert(g.find(1,k));
        }
        assert(g.team[1].units>1&&g.team[1].cap>6);
        run(g,700);
        std::cout<<"Idle player test, blitz "<<mode<<" winner "<<g.winner<<" after "<<g.time<<"s: "<<g.result<<"\n";
        assert(g.winner==1&&g.time>=600);
        g.reset(mode!=0);g.bots[0]=true;
        run(g,1000);
        std::cout<<"AI vs AI, blitz "<<mode<<" winner "<<g.winner<<" after "<<g.time<<"s: "<<g.result<<"\n";
        assert(g.winner>=0&&g.time>=600);g.bots[0]=false;
    }
    std::cout<<"Scenarios passed\n";
}
