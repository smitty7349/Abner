#pragma once
#include "templates.h"

static void checkAssisted(){
    using namespace riven;
    Game g;g.stationary=true;g.bots[1]=false;
    auto& side=g.team[0];
    auto reset=[&](){
        g.reset(false);g.cover.assign(g.cover.size(),{});
        side.metal=2000;
    };
    auto count=[&](Kind k){
        return std::count_if(g.all.begin(),g.all.end(),[&](auto& e){return !e.side&&e.up()&&e.k==k;});
    };
    auto trainUntil=[&](Kind k){
        while(!g.find(0,k)&&g.winner<0&&g.time<120)g.step();
        auto* unit=g.find(0,k);
        assert(unit);
        return unit;
    };
    OpeningProfile basic;
    basic.useLearned=basic.remember=true;basic.learned={Engineer};

    // Teach alongside Auto. The automatic engineer and canceled orders must
    // leave the original opening intact and only human choices in the lesson.
    reset();
    auto p=basic;
    auto& factory=g.add(0,Factory,{40,100});g.economy();
    g.beginOpening(p);
    assert(g.enqueue(factory,Raider).empty()&&g.enqueue(factory,Tank).empty());
    g.cancel(factory);
    assert(g.upgrade(*g.find(0,HQ)).empty()&&g.upgrade(factory).empty());
    auto* worker=trainUntil(Engineer);
    V pad{24,106},another{34,108},ore=g.seams[1];
    assert(g.place(*worker,Power,pad,true).empty()&&g.place(*worker,Power,another,true).empty());
    g.cancelSite(*g.find(0,Power,false));
    assert(g.place(*worker,Mine,ore,true).empty());
    g.recordRally(2);g.lesson.stance=int(Stance::Defense);
    p.remember=false;assert(!g.saveOpening(p,true)&&p.habits.empty());
    p.remember=true;assert(g.saveOpening(p,true));
    auto& h=p.habits;
    assert(p.history.empty()&&p.learned==basic.learned&&h.additions==vector<Kind>({Power,Mine})&&h.ore==2);
    assert(h.production==vector<Kind>{Raider}&&h.upgrades.size()==2);
    assert(h.upgrades[0].kind==HQ&&h.upgrades[1].kind==Factory&&h.rally==2);
    p.useHabits=false;assert(prepareOpening(p,{}).plan==basic.learned);p.useHabits=true;

    // Replay with no prebuilt factory. Reuse the chosen deposit type, pay for
    // both upgrades, and send the first raider to the island with its stance.
    reset();g.beginOpening(p);
    auto* scout=trainUntil(Raider);
    assert(g.find(0,Mine)&&g.find(0,Mine)->wet&&g.find(0,HQ)->tier==2&&g.find(0,Factory)->tier==2);
    assert(scout->stance==Stance::Defense&&!scout->orders.empty()&&scout->orders.front().beacon==2);
    run(g,1);
    assert(g.opener.complete&&!g.saveOpening(p,true)&&g.observed.empty());

    auto advanced=basic;advanced.habits.production={Bomber,Sub,Arty};
    auto plan=prepareOpening(advanced,{}).plan;
    for(Kind k:{Field,Yard,Factory,Core})assert(std::count(plan.begin(),plan.end(),k)==1);

    // A starter with a saved factory must build only one production line.
    // The initial six power cannot sustain its final tank without a reactor.
    reset();side.metal=0;
    auto starter=basic;starter.starter=true;
    g.beginOpening(starter,{{Factory,{0,0}}});
    run(g,2);assert(!count(Engineer)&&g.find(0,HQ)->queue.empty()&&fabsf(side.metal-4)<.01f);
    side.metal+=1000;
    scout=trainUntil(Raider);
    assert(!scout->orders.empty());
    int nearSite=scout->orders.front().beacon;
    assert(nearSite>=0&&nearSite!=2);
    V home=g.nav.home(0);
    for(auto& b:g.beacons)if(g.access(Raider,scout->p,b.p,Beacon::radius)==Access::Direct)
        assert(sq(home-g.beacons[nearSite].p)<=sq(home-b.p));
    trainUntil(Tank);run(g,1);
    assert(g.opener.complete&&g.openingLayoutSent&&count(Factory)==1&&count(Power)==1);
    assert(count(Raider)==2&&count(Tank)==1&&side.load<=side.cap&&!g.saveOpening(starter,true));

    // A reactor in the layout meets a learned goal, even when the economy
    // order ends in a reactor and two engineers are idle.
    reset();
    auto power=basic;
    power.learned={Engineer,Engineer,Power};
    power.habits.additions={Power,Power};
    g.beginOpening(power,{{Power,{0,0}}});
    run(g,100);
    assert(g.opener.complete&&count(Power)==2&&!g.saveOpening(power,true));

    // A full power grid with no engineer left must not stall a fixed HQ.
    reset();
    for(int i=0;i<3;++i)g.add(0,Factory,{40.f+10*i,100});
    g.economy();assert(!side.freePower());
    g.beginOpening(basic);
    trainUntil(Engineer);run(g,1);
    assert(g.opener.complete&&count(Power)==1&&!g.saveOpening(basic,true));

    // A player's paid queue and rally route outrank automated assignments.
    reset();g.add(0,Engineer,{35,96});g.add(0,Power,{24,106});
    auto& line=g.add(0,Factory,{40,100});g.economy();
    auto mixed=basic;mixed.habits.production={Tank,Raider};mixed.habits.rally=2;
    V rally{78,100};
    assert(g.command(line,rally)&&g.enqueue(line,Tank).empty());
    g.beginOpening(mixed);run(g,1);
    assert(line.queue.size()==1&&line.queue.front()==Tank&&!line.queue.front().fromProfile);
    scout=trainUntil(Raider);
    assert(count(Tank)==1&&line.rally.size()==1&&!scout->orders.empty()&&sq(scout->orders.front().p-rally)<1);
    assert(g.saveOpening(mixed,true)&&mixed.habits.production==vector<Kind>{Tank});

    // Stop preserves the already charged recruit without assigning a route
    // or ordering any more units. Practice never writes an assisted lesson.
    reset();g.add(0,Engineer,{35,96});g.add(0,Factory,{40,100});g.economy();
    g.beginOpening(starter);g.runOpening();
    assert(side.metal==2000-spec[Raider].cost&&side.reserved==drain(Raider));
    g.stopOpening();run(g,25);
    assert(count(Raider)==1&&g.find(0,Raider)->orders.empty()&&!count(Tank)&&!g.saveOpening(starter,true));
    reset();g.practice=true;g.beginOpening(starter);
    auto& practiceSite=g.add(0,Factory,{40,100});g.economy();
    assert(g.enqueue(practiceSite,Raider).empty());g.recordRally(2);
    assert(!g.opener.used&&!g.saveOpening(starter,false));
    std::cout<<"Assisted opening lessons, offshore expansion, tiers, starter funding, rally choice, overrides and Stop passed\n";
}
