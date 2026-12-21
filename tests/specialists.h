#pragma once
#include "../src/crew.h"
#include "../src/dominion.h"
#include <sstream>

static void checkSpecialists(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    const V land{58,96},sea=g.harbor[0];
    auto closeEnough=[](float a,float b){return fabsf(a-b)<.001f;};
    auto allies=[&](Kind k,int count,V p){
        for(int i=0;i<count;++i)g.add(0,k,p);
    };
    // A distant fifth tank or an enemy fifth tank cannot complete a group.
    // Drain the shield so the front and rear hits exercise the armor itself.
    {
        allies(Tank,4,land);allies(Truck,2,land);
        auto& shield=g.add(0,ShieldPack,land);
        auto& flank=g.add(0,Tank,land+V{20,0});
        auto& enemy=g.add(1,Tank,land-V{0,5});
        auto& line=*g.find(0,Tank);
        g.formations();
        assert(!line.formation);
        flank.p=land;
        g.formations();
        assert(line.formation==Spearhead&&shield.formation==Spearhead);
        shield.shield=0;line.face=0;
        float before=line.hp;
        g.damageFrom(enemy,line,20);
        float front=before-line.hp;
        before=line.hp;enemy.p=land+V{0,5};
        g.damageFrom(enemy,line,20);
        assert(front>0&&closeEnough(front,(before-line.hp)*.8f));
        flank.hp=0;g.formations();
        assert(!line.formation);
    }
    {
        g.reset(false);
        allies(Arty,3,land);allies(Tank,2,land);allies(Engineer,2,land);
        auto& gun=*g.find(0,Arty);
        auto& target=g.add(1,Tank,land+V{10,0});
        g.formations();g.scan();g.fight(gun);
        assert(gun.formation==SiegeLine&&closeEnough(gun.cd,.8f*gun.type().delay)&&target.hit>0);
        auto& builder=*g.find(0,Engineer);
        float alone=repairRate(g,builder);
        allies(Engineer,3,land);g.formations();
        assert(builder.formation==ConstructionCorps&&closeEnough(repairRate(g,builder),1.2f*alone));
        g.all.back().p=land+V{14,0};g.formations();
        assert(!builder.formation&&closeEnough(repairRate(g,builder),1.1f*alone));
    }
    {
        g.reset(false);
        auto& sub=g.add(0,Sub,sea);
        auto& close=g.add(1,Boat,sea);
        auto& weak=g.add(1,Boat,sea+V{3,0});
        weak.hp=85;
        float solo=strikeDamage(sub,weak);
        allies(Sub,1,sea);allies(Kraken,1,sea);allies(GhostSub,1,sea);
        g.formations();g.scan();g.fight(sub);
        assert(sub.formation==HunterPack&&closeEnough(85-weak.hp,solo*1.15f)&&!close.hit);
    }
    {
        g.reset(false);
        auto& ship=g.add(0,Leviathan,sea);
        float base=g.serviceRate(ship);
        allies(Cruiser,2,sea);allies(Jet,3,sea);
        g.formations();
        assert(ship.formation==CarrierGroup&&closeEnough(g.serviceRate(ship),1.5f*base));
        auto& jet=*g.find(0,Jet);
        assert(g.land(jet,ship).empty());
        g.walk(jet);g.formations();
        assert(jet.carrier==ship.id&&!ship.formation&&closeEnough(g.serviceRate(ship),base));
    }
    {
        g.reset(false);
        allies(Gunship,2,land);
        for(int i=0;i<3;++i){
            auto& transport=g.add(0,Ferry,land);
            auto& cargo=g.add(0,Tank,land);
            assert(g.board(cargo,transport).empty());
            g.shuttle(transport);
            assert(cargo.carrier==transport.id);
        }
        auto& ferry=*g.find(0,Ferry);
        auto& tank=*g.find(0,Tank,false);
        g.formations();
        assert(ferry.formation==Airborne&&g.find(0,Gunship)->formation==Airborne);
        assert(g.deliver(ferry,land+V{3,0}).empty());
        g.shuttle(ferry);
        assert(!tank.carrier&&tank.guardUntil==5*ticksPerSecond&&g.armies[0].landings==1);
        g.formations();
        assert(!ferry.formation&&!g.find(0,Gunship)->formation);
    }

    // A Mole interrupts the grid, and a second hit after its cooldown
    // can interrupt a project. Paid work survives both outages.
    {
        g.reset(false);
        auto& mole=g.add(0,Mole,land);
        auto& reactor=g.add(1,Power,land+V{3,0});
        auto& factory=g.add(1,Factory,land+V{21,0});
        auto& core=g.add(1,Core,land+V{30,0});core.tier=3;
        g.economy();g.scan();
        assert(g.enqueue(factory,Tank).empty());
        int cap=g.team[1].cap;
        float paid=g.team[1].metal;
        g.fight(mole);g.economy();
        assert(reactor.disabledUntil==6*ticksPerSecond);
        assert(g.team[1].cap==cap-reactor.output()&&factory.job==Job::Power);
        g.ticks=reactor.disabledUntil;g.economy();
        assert(g.team[1].cap==cap&&factory.job==Job::Running&&g.team[1].metal==paid);
        g.ticks=mole.abilityReady;mole.cd=0;mole.p=core.p+V{2,0};
        g.team[1].nuke={NukeStage::Building,core.id,nukeSeconds};
        g.scan();g.fight(mole);g.economy();
        assert(!g.team[1].core&&g.team[1].nuke.paused);
        assert(!g.satelliteBlock(1,Satellite::Recon,true).empty());
        g.ticks=core.disabledUntil;g.economy();
        assert(g.team[1].core&&g.team[1].nuke.stage==NukeStage::Building);
    }

    // Multiple hits strip distinct drones. An empty carrier cannot fire,
    // and its first replacement restores only a single drone's damage.
    for(Kind kind:{Kraken,Swarm}){
        g.reset(false);
        auto& carrier=g.add(0,kind,sea);
        auto& boat=g.add(1,Boat,sea);
        g.scan();
        int count=kind==Kraken?4:12;
        int interval=(kind==Kraken?5:3)*ticksPerSecond;
        float single=carrier.type().damage;
        assert(carrier.drones==count&&closeEnough(strikeDamage(carrier,boat),single*count));
        g.hit(carrier,9);
        assert(carrier.drones==count);
        for(int n=count;n>0;--n){
            g.hit(carrier,12);
            assert(carrier.drones==n-1&&closeEnough(strikeDamage(carrier,boat),single*(n-1)));
        }
        g.fight(carrier);
        assert(!boat.hit&&carrier.cd==0);
        g.ticks=interval-1;g.specialists();
        assert(!carrier.drones);
        ++g.ticks;g.specialists();g.fight(carrier);
        assert(carrier.drones==1&&closeEnough(boat.type().hp-boat.hp,single));
        g.ticks+=interval;g.specialists();
        assert(carrier.drones==2);
    }
    {
        g.reset(false);
        auto& ghost=g.add(1,GhostSub,{65,60});
        // Radar can see the decoy, but the real hull is outside sonar.
        g.add(0,Radar,ghost.p+unit(ghost.id*1.9f)*40);
        g.add(0,Core,land).tier=2;
        allies(Power,2,land);
        g.economy();g.scan();
        V contact;
        assert(g.falseContact(ghost,0,contact)&&!g.falseContact(ghost,1,contact));
        auto& screen=g.add(1,Jammer,ghost.p);
        assert(!g.falseContact(ghost,0,contact));
        screen.disabledUntil=g.ticks+100;
        assert(g.falseContact(ghost,0,contact));
        assert(g.callSatellite(0,Satellite::Recon,contact,true).empty());
        assert(!g.falseContact(ghost,0,contact)&&g.seen(ghost,0)<2);
        assert(g.callSatellite(0,Satellite::Repair,contact,true).empty());
        auto& passes=g.team[0].satellites;
        const int ready=passes[0].ready,load=g.team[0].load;
        auto& eclipse=g.add(1,Eclipse,contact+V{30,0});
        g.step();
        assert(passes[0].until>g.ticks);
        eclipse.p=contact;g.step();
        assert(passes[0].until==g.ticks&&passes[0].ready==ready&&eclipse.abilityReady>g.ticks);
        assert(g.team[0].load==load-satelliteSpecs[0].power&&g.falseContact(ghost,0,contact));
        g.step();
        assert(passes[1].until>g.ticks&&eclipse.merit==1);
        g.add(0,Sweeper,contact);g.scan();
        assert(!g.falseContact(ghost,0,contact));
    }
    for(bool intercepted:{false,true}){
        g.reset(false);
        auto& aircraft=g.add(0,Valkyrie,land);
        auto& casualty=g.add(0,Tank,land);
        casualty.hp=20;
        g.step();
        assert(aircraft.fetch==casualty.id&&casualty.carrier==aircraft.id&&!casualty.active());
        if(intercepted){
            g.hit(aircraft,5000);g.step();
            assert(!g.find(0,Tank,false)&&g.armies[0].lost[Tank]==1&&g.armies[0].lost[Valkyrie]==1);
        }else{
            run(g,6);
            assert(casualty.up()&&casualty.hp>20+.25f*spec[Tank].hp&&aircraft.merit==1);
            assert(dist(casualty.p,g.find(0,HQ)->p)<6&&!aircraft.fetch&&aircraft.abilityReady>g.ticks);
        }
    }

    // Merit comes from play too. Threshold damage, a direct victory and
    // two minutes in the field should take a fresh crew to Corporal.
    {
        g.reset(false);
        auto& recruit=g.add(0,Tank,land);
        auto& target=g.add(1,Factory,land+V{6,0});
        g.damageFrom(recruit,target,300);
        assert(recruit.merit==1&&recruit.inflicted==0);
        target.hp=1;
        g.damageFrom(recruit,target,1);
        assert(recruit.merit==2&&g.armies[0].defeats[Tank]==0);
        recruit.experienceTicks=120*ticksPerSecond-1;
        g.specialists();
        assert(recruit.merit==3&&veteran(recruit)==1&&recruit.experienceTicks==0);
        auto& opponent=g.add(1,Tank,land+V{6,0});
        recruit.commend(6);
        g.scan();g.fight(recruit);
        assert(closeEnough(recruit.cd,spec[Tank].delay*.92f));
        recruit.commend(6);
        recruit.hp=40;
        auto& guard=g.add(0,Truck,land);
        ++g.ticks;g.specialists();
        assert(recruit.hp>40&&recruit.guardUntil>g.ticks&&!guard.guardUntil&&opponent.hp<opponent.type().hp);
    }
    {
        Dominion world;
        g.reset(world.mode(0),world.rules(0));
        auto& leader=g.add(0,Vanguard,land);
        auto& wing=g.add(0,Tank,land+V{5,0});
        auto& pilot=g.add(0,Jet,land);
        auto& opponent=g.add(1,Truck,land+V{30,0});
        for(int n=0;n<=18;++n){
            if(n)leader.commend();
            assert(veteran(leader)==n/3&&(leader.callSign!=0)==(n==18));
            g.formations();
            assert(closeEnough(strikeDamage(leader,opponent),spec[Vanguard].damage*(n<3?1.f:1.05f)));
            assert(closeEnough(leader.protection(),n<6?1.f:.9f));
            assert(wing.inspired==(n>=12)&&!leader.inspired&&!opponent.inspired);
            assert(closeEnough(strikeDamage(wing,opponent),spec[Tank].damage*(n<12?1.f:1.06f)));
        }
        leader.commend();leader.hp=90;
        g.specialists();
        assert(leader.hp>90&&leader.guardUntil>g.ticks&&wing.guardUntil==leader.guardUntil&&!pilot.guardUntil);
        float rallied=leader.hp;
        g.specialists();
        assert(leader.hp==rallied&&leader.merit==18);
        int sign=leader.callSign;
        wing.merit=1;
        g.ticks=int(g.limitSeconds())*ticksPerSecond-1;
        g.team[1].points=10;
        g.step();
        assert(g.winner==0&&wing.merit==3&&opponent.merit==0);
        g.step();
        assert(wing.merit==3);
        world.finish(0,true,&g);
        assert(world.veterans.size()==2&&world.veterans.front().callSign==sign);
        std::ostringstream out;world.write(out);
        Dominion saved;
        std::istringstream in(out.str());
        assert(saved.read(in));
        int next=saved.next();
        g.nav.load(MapId(next),saved.seed(next));g.players=saved.sides(next);
        g.reset(saved.mode(next),saved.rules(next));saved.apply(g,next);
        auto* veteranUnit=g.find(0,Vanguard);
        assert(veteranUnit&&veteranUnit->callSign==sign&&veteran(*veteranUnit)==6);
        assert(g.find(0,Tank)&&veteran(*g.find(0,Tank))==1);
    }
    std::cout<<"Six field formations, drone attrition, decoys, Eclipse, evacuation and veteran expeditions passed\n";
}
