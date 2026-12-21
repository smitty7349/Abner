#pragma once
#include "templates.h"

static void checkSharing(){
    using namespace riven;
    Game g;g.bots[1]=false;
    auto& team=g.team[0];
    auto restart=[&](int reactors=2){
        g.reset(false);
        g.cover.assign(g.cover.size(),{}); // Isolate payments from salvage.
        for(int i=0;i<reactors;++i)g.add(0,Power,{12.f+6*i,106});
        team.metal=1800;g.economy();
    };

    // Build the second line while the first is working on a paid tank.
    restart();
    auto& first=g.add(0,Factory,{40,100});
    auto& rival=g.add(1,Factory,{151,18});
    auto& field=g.add(0,Field,{88,104});
    auto& worker=g.add(0,Engineer,{66,105});
    V site{66,100};
    assert(g.place(worker,Factory,site,true).empty());
    auto& second=g.all.back();
    assert(second.k==Factory&&!second.up());
    assert(g.enqueueBatch({first.id},Tank,10).added==10);
    run(g,1);
    assert(first.queue.size()==10&&second.queue.empty()&&rival.queue.empty()&&field.queue.empty());
    auto ticket=first.ticket;
    float paid=first.built,bank=team.metal;
    second.progress=.999f;
    g.step();g.step();
    assert(second.up()&&g.producing(first)&&g.producing(second));
    assert(first.ticket==ticket&&first.built>paid&&first.queue.size()==5&&second.queue.size()==5);
    assert(team.reserved==2*drain(Tank)&&fabsf(team.metal-bank+spec[Tank].cost-2*dt*team.income)<.01f);
    run(g,36);
    assert(first.queue.empty()&&second.queue.empty()&&team.reserved==0);
    assert(std::count_if(g.all.begin(),g.all.end(),[](auto& e){return !e.side&&e.k==Tank;})==10);
    assert(fabsf(team.metal-(1800-spec[Factory].cost-10*spec[Tank].cost+team.income*g.time))<.2f);

    // A helper cannot spend the main line's reservation or claim unpaid work
    // without the resources to start its own front job.
    for(bool shortPower:{true,false}){
        restart(shortPower?0:1);
        auto& source=g.add(0,Factory,{40,100});
        auto& helper=g.add(0,Factory,{66,100});
        g.economy();
        if(!shortPower)team.metal=spec[Tank].cost;
        assert(g.enqueueBatch({source.id},Tank,2).added==2);
        g.step();
        assert(source.queue.size()==2&&helper.queue.empty()&&team.reserved==drain(Tank));
        if(shortPower)g.add(0,Power,{12,106});
        else team.metal=spec[Tank].cost;
        g.step();
        assert(source.queue.size()==1&&helper.queue.size()==1&&g.producing(helper));
        float before=team.metal;
        g.cancel(helper);
        assert(helper.queue.empty()&&team.reserved==drain(Tank));
        assert(fabsf(team.metal-before-spec[Tank].cost)<.01f);
    }
    restart();
    auto& line=g.add(0,Factory,{40,100});
    auto& idle=g.add(0,Factory,{66,100});
    auto& core=g.add(0,Core,{30,108});
    g.economy();
    assert(g.enqueue(line,Tank).empty()&&g.enqueue(line,Arty).empty());
    core.progress=.5f;g.step();
    assert(g.producing(line)&&line.queue.size()==2&&idle.queue.empty());
    core.progress=1;line.repeat=true;g.step();
    assert(line.queue.size()==2&&idle.queue.empty());
    line.repeat=false;g.step();
    assert(g.producing(idle)&&idle.queue.front()==Arty&&line.queue.front()==Tank);

    // Matching land, naval and air lines can all help concurrently.
    for(Kind kind:{Factory,Yard,Field}){
        restart();
        V start=kind==Yard?g.harbor[0]:V{40,100};
        auto& a=g.add(0,kind,start);
        auto& b=g.add(0,kind,start+V{12,0});
        auto& c=g.add(0,kind,start+V{24,0});
        g.economy();
        Kind unit=product(kind,0);
        assert(g.enqueueBatch({a.id},unit,9).added==9);
        g.step();g.step();
        assert(g.producing(a)&&g.producing(b)&&g.producing(c));
        assert(a.queue.size()==3&&b.queue.size()==3&&c.queue.size()==3&&team.reserved==3*drain(unit));
    }

    // An isolated factory cannot take a mainland order. An opted-out helper
    // or a repeating line cannot claim somebody else's backlog either.
    restart();
    auto& mainland=g.add(0,Factory,{40,100});
    auto& island=g.add(0,Factory,g.nav.middle);
    auto& local=g.add(0,Factory,{66,100});
    local.share=false;
    assert(g.enqueueBatch({mainland.id},Tank,2).added==2);
    g.step();assert(local.queue.empty()&&island.queue.empty());
    local.share=true;local.repeat=true;
    g.step();assert(local.queue.empty()&&island.queue.empty());
    local.repeat=false;g.step();
    assert(local.queue.size()==1&&island.queue.empty());
    // Rally changes at the original building also reach the shared job.
    V rally{100,100};
    assert(g.command(mainland,rally)&&g.command(local,{70,99}));
    local.built=spec[Tank].seconds;g.step();
    auto& child=g.all.back();
    assert(child.k==Tank&&child.orders.size()==1&&dist(child.orders.front().p,rally)<.01f);

    // The regular tank and all six wave members have the same kind. Removing
    // a transferred member must release exactly one slot from that wave.
    restart();
    auto& original=g.add(0,Factory,{40,100});
    auto& partner=g.add(0,Factory,{66,100});
    Order move{{112,105}};
    assert(g.enqueue(original,Tank).empty());
    assert(queueRecipe(g,{original.id},{0,6},&move).added==6);
    g.step();
    assert(partner.queue.size()>=2&&g.waves.size()==1);
    g.cancel(partner);
    assert(g.waves.size()==1&&g.waves.front().total==5);
    for(int i=0;i<900&&!g.waves.empty();++i)g.step();
    assert(g.waves.empty()&&g.sent==5&&team.units==6);
    int moving=0;
    for(auto& e:g.all)if(e.k==Tank&&!e.orders.empty()){
        assert(!e.wave&&dist(e.orders.front().p,move.p)<.01f);
        ++moving;
    }
    assert(moving==5);
    std::cout<<"Matching producers share unpaid work and preserve funding and group orders\n";
}
