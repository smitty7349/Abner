#pragma once
#include "grand_front.h"

static void checkPrototypes(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    auto& side=g.team[0];
    auto& hq=*g.find(0,HQ);
    auto& core=g.add(0,Core,{18,105});
    auto& power=g.add(0,Power,{12,100});
    auto& line=g.add(0,Factory,{40,100});
    hq.tier=core.tier=power.tier=line.tier=3;
    side.metal=10000;
    for(auto* prerequisite:{&hq,&core,&power,&line}){
        prerequisite->tier=2;g.economy();
        assert(!g.convertFactory(line,true).empty()&&!line.experimental);
        prerequisite->tier=3;
    }
    g.economy();
    assert(!g.convertFactory(core,true).empty());
    line.repeat=true;assert(!g.convertFactory(line,true).empty());line.repeat=false;
    assert(g.enqueue(line,Tank).empty()&&!g.convertFactory(line,true).empty());
    g.cancel(line);assert(side.metal==10000);
    side.reserved=side.freePower();
    assert(!g.convertFactory(line,true).empty());g.economy();
    side.metal=1799;
    assert(!g.convertFactory(line,true).empty()&&side.metal==1799&&!line.experimental);
    side.metal=10000;
    int before=side.load;
    assert(g.convertFactory(line,false).empty()&&!line.experimental&&side.metal==10000);
    assert(g.convertFactory(line,true).empty()&&line.experimental&&!line.canShare()&&!line.share);
    assert(side.metal==8200&&side.load==before+8&&!g.convertFactory(line,true).empty());
    assert(!g.enqueue(line,Truck).empty()&&!g.enqueue(line,Behemoth).empty());

    // Shortfalls pause one order. Losing the top-tier grid later must
    // preserve both its progress and its payment.
    assert(g.enqueue(line,Arty).empty()&&line.job==Job::Power&&!side.reserved&&side.metal==8200);
    assert(!g.enqueue(line,Tank).empty()&&line.queue.size()==1);
    assert(line.queue.front().experimental&&line.queue.front().seconds()==105);
    side.metal=3599;
    for(int i=0;i<3;++i)g.add(0,Power,{16.f+6*i,112}).tier=3;
    g.economy();assert(line.job==Job::Metal&&side.metal==3599);
    side.metal=10000;g.schedule();
    assert(g.producing(line)&&side.reserved==36&&side.metal==6400);
    g.cancel(line);assert(side.metal==10000&&!side.reserved);
    assert(g.enqueue(line,Arty).empty());
    g.industry(line);
    float progress=line.built;
    core.disabledUntil=g.ticks+1;g.economy();g.industry(line);
    assert(line.job==Job::Tech&&!side.reserved&&progress>0&&line.built==progress);
    core.disabledUntil=0;g.economy();
    assert(g.producing(line)&&side.reserved==36&&side.metal==6400);

    auto& second=g.add(0,Factory,{64,100});second.tier=3;g.economy();
    assert(g.convertFactory(second,true).empty()&&g.enqueue(second,Tank).empty());
    assert(side.metal==1800&&side.reserved==64&&second.queue.front().seconds()==85);
    assert(!g.enqueue(line,Arty).empty()&&!g.enqueue(second,Tank).empty());
    int a=line.id,b=second.id,grid=side.load;
    grand_front::resume(g); // The existing isolated checkpoint helper replaces g.
    auto* gunLine=g.get(a);
    auto* armorLine=g.get(b);
    assert(gunLine&&armorLine&&gunLine->experimental&&armorLine->experimental);
    assert(gunLine->built==progress&&gunLine->queue.front().experimental&&armorLine->queue.front().experimental);
    assert(g.team[0].reserved==64&&g.team[0].labReady());
    for(auto* factory:{armorLine,gunLine}){
        int steps=int(ceilf(g.queueSeconds(*factory)/dt));
        for(int i=0;i<steps-1;++i)g.industry(*factory);
        assert(!factory->queue.empty());
        g.industry(*factory);g.industry(*factory);
        assert(factory->queue.empty());
    }
    g.economy();
    assert(g.team[0].load==grid+64&&!g.team[0].reserved&&g.team[0].metal==1800);
    auto* gun=g.find(0,Arty);
    auto* tank=g.find(0,Tank);
    assert(gun&&gun->experimental&&string(gun->title())=="Skyfall"&&gun->hp==780&&gun->upkeep()==36);
    assert(tank&&tank->experimental&&string(tank->title())=="Bastion"&&tank->hp==1550&&tank->upkeep()==28);
    assert(!g.canEnqueue(*gunLine,Tank).empty());
    auto& nearBase=g.add(0,Turret,tank->p+V{8,0});
    auto& farBase=g.add(0,Turret,tank->p+V{12,0});
    assert(tank->shield==620&&tank->shieldReach()==10);
    g.hit(nearBase,80,1);g.hit(farBase,80,1);
    assert(tank->shield==540&&nearBase.hp==nearBase.type().hp&&farBase.hp==farBase.type().hp-80);

    // A distant position needs a spotter. The shell lands on the marked
    // ground three seconds later, even if the gun is destroyed after launch.
    auto& target=g.add(1,Factory,{122,100});
    auto& edge=g.add(1,Factory,target.p-V{8,0});
    auto& plane=g.add(1,Jet,target.p);
    g.scan();g.fight(*gun);
    assert(!g.seen(target,0)&&g.barrages.empty());
    auto& scout=g.add(0,Engineer,target.p+V{0,5});
    auto& closeTarget=g.add(1,Factory,tank->p+V{0,18});
    g.scan();g.fight(*tank);
    assert(closeTarget.hp==spec[Factory].hp-102);
    assert(g.command(*gun,target.p,false,target.id));
    g.fight(*gun);
    assert(g.barrages.size()==1&&dist(g.barrages[0].p,target.p)<.01f&&target.hp==target.type().hp);
    int source=gun->id,shield=tank->id,center=target.id,outer=edge.id,jet=plane.id,friendId=scout.id;
    grand_front::resume(g);
    assert(g.barrages.size()==1&&g.barrages[0].source==source&&g.barrages[0].until==barrageDelay);
    assert(g.get(shield)->experimental&&g.get(shield)->shield==540&&g.get(source)->experimental);
    g.hit(*g.get(source),9999,1);
    assert(g.canEnqueue(*g.get(a),Arty).empty());
    for(int i=1;i<barrageDelay;++i)g.step();
    assert(g.get(center)->hp==spec[Factory].hp&&g.barrages.size()==1);
    g.step();
    assert(g.barrages.empty()&&g.get(center)->hp==spec[Factory].hp-320);
    assert(g.get(outer)->hp==spec[Factory].hp-160);
    assert(g.get(jet)->hp==spec[Jet].hp&&g.get(friendId)->hp==spec[Engineer].hp);
    std::cout<<"Experimental conversion, lab and grid gates, Skyfall, Bastion and mid-salvo saves passed\n";
}
