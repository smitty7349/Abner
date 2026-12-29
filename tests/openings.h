#pragma once
#include "templates.h"

static void checkOpenings(){
    using namespace riven;
    Game g;
    auto start=[&](MapId map,bool fixed){
        g.stationary=fixed;
        g.nav.load(map);
        g.players=g.nav.frontier()?4:2;
        g.reset(false);
        for(auto& bot:g.bots)bot=false;
        g.cover.assign(g.cover.size(),{}); // Isolate the opening budget from salvage.
        assert(!g.opener.active&&!g.opener.complete&&int(g.all.size())==g.players);
    };
    auto count=[&](Kind kind,bool finished=true){
        return std::count_if(g.all.begin(),g.all.end(),[&](auto& e){
            return !e.side&&e.k==kind&&(finished?e.up():e.active());
        });
    };
    OpeningProfile profile;
    assert(profile.engineers==3&&profile.extractors==4&&profile.reactors==4);
    // Airfields have an odd depth. Include a depot to distinguish the saved base.
    const Layout base=centerLayout({{Factory,{0,0}},{Field,{10,1}},{Depot,{0,8}}});
    auto built=[&](){return count(Factory)==1&&count(Field)==1&&count(Depot)==1;};
    for(int i=0;i<mapCount;++i)
        for(bool fixed:{false,true}){
            start(MapId(i),fixed);
            auto deposits=g.seams;
            V home=g.nav.home(0);
            std::sort(deposits.begin(),deposits.end(),[&](V a,V b){return sq(a-home)<sq(b-home);});
            double bank=g.team[0].metal;
            size_t next=g.all.size();
            g.beginOpening(profile,base);
            assert(g.opener.active&&g.all.size()==next);
            int mines=0,reactors=0;
            // Check purchases as they happen. Delayed and concurrent builds
            // must still pass the same gates on every map and HQ type.
            // The opening ends at handoff. Engineers still have to finish the layout.
            while((g.opener.active||!built())&&g.winner<0&&g.time<900){
                bank+=g.team[0].income*dt;
                g.step();
                assert(g.team[0].metal>=0);
                if(g.opener.complete)assert(count(Power)==4&&count(Mine)==4);
                while(next<g.all.size()){
                    auto& e=g.all[next++];
                    assert(e.side==0);
                    bank-=e.type().cost;
                    if(e.k==Mine){
                        if(mines<2)assert(sq(e.p-deposits[0])==0||sq(e.p-deposits[1])==0);
                        for(auto& other:g.all)if(other.k==Mine&&other.id!=e.id)assert(sq(other.p-e.p)>0);
                        ++mines;
                    }
                    if(e.k==Power){assert(count(Mine)>=2);++reactors;}
                    if(e.k==Factory||e.k==Field||e.k==Depot)
                        assert(count(Power)==4&&count(Mine)==4);
                }
            }
            if(!g.opener.complete||!built())std::cerr<<g.nav.name()<<" fixed="<<fixed<<" at "<<g.time
                <<"s, "<<mines<<" mines, "<<reactors<<" reactors, "<<g.opener.status<<"\n";
            assert(g.opener.complete&&!g.opener.active&&g.winner<0);
            assert(count(Engineer)==3&&count(Mine)==4&&count(Power)==4);
            assert(built()&&!count(Core,false)&&g.all.size()==size_t(g.players+3+4+4)+base.size());
            assert(g.team[0].cap==supply(HQ)+4*supply(Power));
            assert(std::abs(bank-g.team[0].metal)<1.0);
            g.beginOpening(profile,base);
            run(g,30);
            assert(!g.opener.active&&g.all.size()==next&&g.find(0,HQ)->queue.empty());
        }

    // Without a saved layout, finish the economy and leave base design to the player.
    start(MapId::Sound,true);
    g.beginOpening(profile);
    while(g.opener.active&&g.time<900&&g.winner<0)g.step();
    assert(g.opener.complete&&!g.opener.status.empty());
    run(g,30);
    assert(count(Engineer)==3&&count(Mine)==4&&count(Power)==4&&int(g.all.size())==g.players+3+4+4);

    // A learned sequence pays for its own worker and stops at the depot.
    // No part of the preset base should leak into this opening.
    start(MapId::Sound,true);
    profile.useLearned=true;profile.learned={Engineer,Mine,Power,Depot};
    g.team[0].metal=0;
    g.beginOpening(profile);
    run(g,10);
    assert(g.opener.active&&g.all.size()==2&&fabsf(g.team[0].metal-20)<.01f);
    run(g,190);
    assert(g.opener.complete&&!g.opener.active&&g.all.size()==6);
    assert(count(Engineer)==1&&count(Mine)==1&&count(Power)==1&&count(Depot)==1);

    // Starting and stopping must leave an existing move intact. A delayed
    // job must not fire when that worker later becomes idle.
    start(MapId::Sound,true);
    auto& worker=g.add(0,Engineer,{34,100});
    assert(g.command(worker,{78,100}));
    V destination=worker.orders.front().p;
    g.beginOpening(profile);
    run(g,1);
    assert(worker.orders.size()==1&&sq(worker.orders.front().p-destination)==0);
    g.stopOpening();
    assert(!g.opener.active&&worker.orders.size()==1&&sq(worker.orders.front().p-destination)==0);
    run(g,30);
    assert(g.idle(worker)&&dist(worker.p,destination)<2&&g.all.size()==3);

    // A paid structure can finish after Stop without starting the next phase.
    start(MapId::Sound,false);
    g.beginOpening(profile);
    while(!count(Mine,false)&&g.time<60)g.step();
    assert(count(Mine,false)==1&&!count(Mine));
    g.stopOpening();
    run(g,60);
    assert(!g.opener.active&&count(Mine)==1&&!count(Power,false)&&!count(Depot,false));

    // Distinct manual openings, a late outlier, a tie and a rolling history.
    OpeningProfile personal;
    const vector<Kind> usual={Engineer,Engineer,Mine,Power,Mine};
    const vector<Kind> alternative={Engineer,Power,Factory};
    assert(!learnOpening(personal,{})&&!learnOpening(personal,{Engineer,Tank}));
    assert(!learnOpening(personal,vector<Kind>(maxOpening+1,Mine)));
    assert(learnOpening(personal,usual)&&learnOpening(personal,alternative)&&personal.learned==alternative);
    assert(learnOpening(personal,usual)&&personal.learned==usual);
    assert(learnOpening(personal,{Engineer,Engineer,Mine,Power,Mine,Depot}));
    assert(learnOpening(personal,{Engineer,Yard})&&personal.learned==usual);
    assert(learnOpening(personal,usual)&&personal.history.size()==5&&personal.history.front()==alternative);
    assert(personal.learned==usual);
    personal.useLearned=true;
    personal.learned={Mine,Engineer,Power,Factory,Field};
    assert(openingPlan(personal,true)==vector<Kind>({Engineer,Mine,Power}));
    assert(openingPlan(personal)==vector<Kind>({Engineer,Mine,Power,Factory,Field}));
    personal.learned={Mine,Engineer,Engineer,Engineer,Engineer,Engineer,Engineer,Power};
    auto six=openingPlan(personal);
    assert(six.front()==Engineer&&std::count(six.begin(),six.end(),Engineer)==6);
    start(MapId::Sound,true);
    g.beginOpening(personal);run(g,360);
    assert(g.opener.complete&&count(Engineer)==6&&count(Power)==1);

    // Only manual player orders in the observation window qualify.
    start(MapId::Sound,false);
    auto* mech=g.find(0,HQ);
    V deposit=g.seams.front();
    assert(g.place(*mech,Mine,deposit,true).empty()&&g.openingExample()==vector<Kind>{Mine});
    g.cancelSite(*g.find(0,Mine,false));assert(g.openingExample().empty());
    g.observeOpening(g.add(1,Engineer,g.nav.home(1)));
    assert(g.openingExample().empty());
    g.time=301;g.observeOpening(*mech);assert(g.openingExample().empty());
    g.time=0;g.practice=true;g.beginOpening(profile);g.observeOpening(*mech);
    assert(!g.opener.active&&g.observed.empty());

    // A distant paid extractor can outlive the builder. Recover the same ID
    // without a second charge or an early handoff to the saved layout.
    start(MapId::Sound,true);
    auto& helper=g.add(0,Engineer,g.nav.home(0));
    auto& remote=g.add(0,Mine,{80,54});
    assert(dist(helper.p,remote.p)>autoSiteRadius);
    remote.progress=.2f;
    personal.learned={Engineer,Mine,Factory};
    g.beginOpening(personal,base);
    double paid=g.team[0].metal;
    g.runOpening();
    assert(g.siteBuilder(remote)==&helper&&g.team[0].metal==paid&&!g.openingLayoutSent);
    run(g,120);
    assert(remote.up()&&count(Mine)==1&&g.openingLayoutSent&&built());

    // A layout which cannot fit must not spend metal on a partial replacement.
    start(MapId::Sound,true);
    g.add(0,Engineer,g.nav.home(0));personal.learned={Engineer};
    g.beginOpening(personal,{{Factory,{-500,0}},{Power,{500,0}}});
    g.runOpening();
    assert(!g.opener.active&&!g.opener.complete&&!g.openingLayoutSent&&g.all.size()==3);
    std::cout<<"Personal sequences, examples, interrupted remote construction and blocked layouts passed\n";
    std::cout<<"Profile openings passed on "<<mapCount<<" maps with both HQs, normal costs, manual control and Stop\n";
}
