#pragma once
#include "game.h"

static void checkSweepLayout(riven::Game& g,int count){
    using namespace riven;
    auto settings=defaultMatches()[int(MatchMode::Frontier)];
    settings.outposts=count;
    int fullRate=2*count,partialRate=count-1;
    auto sweep=[&](int owner){
        g.reset(MatchMode::Frontier,settings);
        assert(int(g.beacons.size())==count);
        for(auto& base:g.beacons){
            base.owner=base.claimant=owner;
            base.claim=1;
        }
    };
    sweep(0);
    auto& side=g.team[0];
    for(int i=0;i<20;++i)g.step();
    assert(side.pointsPerSecond()==fullRate&&side.outpostTicks==20*fullRate&&side.bonusTicks==20*count);
    for(auto t:side.byOutpost)assert(t==20);
    assert(side.income==(count+2)*g.rate()); // The sweep doubles points only.

    auto& base=g.beacons.back();
    g.add(0,Engineer,base.p);
    g.add(1,Engineer,base.p);
    g.score();
    assert(base.owner==0&&!base.scoring()&&side.pointsPerSecond()==partialRate);
    assert(side.outpostTicks==20*fullRate+partialRate&&side.bonusTicks==20*count&&side.byOutpost.back()==20);
    g.add(2,Tank,base.p);
    g.score();
    assert(base.owner==0&&!base.scoring()&&side.outpostTicks==20*fullRate+2*partialRate&&side.bonusTicks==20*count);
    g.add(0,Tank,base.p);
    g.score();
    assert(base.contested&&base.scoring()&&side.outpostTicks==21*fullRate+2*partialRate&&side.bonusTicks==21*count);

    // Two ticks remain after the first step. A trailing side with a sweep
    // can only tie a lead of twice the full rate. Check both sides of that line.
    constexpr int end=int(Game::frontierLimit/dt);
    for(int margin:{-1,0,1}){
        sweep(2);
        assert(!side.outpostTicks&&!side.bonusTicks&&g.clinchedTick<0);
        g.team[3].outpostTicks=3*fullRate+margin;
        g.ticks=end-3;
        g.step();
        assert(g.frontierLeader==3&&g.clinchedTick==(margin>0?end-2:-1));
        g.step();g.step();
        assert(g.winner==(margin<0?2:margin==0?4:3));
        assert(g.clinchedTick==(margin<0?end:margin==0?-1:end-2));
        assert(!g.frontierHistory.empty()&&g.frontierHistory.back()[2]==3*fullRate&&g.team[2].bonusTicks==3*count);
    }
    // A sweep reaches a target of one point per base in exactly half a second.
    settings.points=count;
    sweep(3);
    for(int i=0;i<9;++i)g.step();
    assert(g.winner<0&&g.team[3].outpostTicks==9*fullRate);
    g.step();
    assert(g.winner==3&&g.ticks==10&&g.frontierHistory.size()==1&&g.frontierHistory.back()[3]==20*count);

    if(count==5)return;
    // The first five alone must not trigger the bonus. Contest J or T with
    // a tied pair, then leave one engineer to claim it through a queued order.
    settings.points=0;settings.pace=100;
    g.reset(MatchMode::Frontier,settings);
    for(int i=0;i<5;++i){
        auto& b=g.beacons[i];b.owner=b.claimant=0;b.claim=1;
    }
    auto& last=g.beacons.back();
    auto& builder=g.add(0,Engineer,last.p);
    auto& visitor=g.add(1,Engineer,last.p+V{4,0});
    assert(g.command(builder,last.p,false,0,false,count-1));
    g.step();
    assert(side.held==5&&side.outpostTicks==5&&side.bonusTicks==0);
    assert(last.contested&&last.owner==-1&&last.claim==0);
    assert(!builder.orders.empty()&&builder.orders.front().beacon==count-1);
    visitor.p=g.nav.home(1);
    for(int i=0;i<100;++i)g.step();
    assert(last.owner==0&&last.scoring()&&side.byOutpost.back()==1&&side.pointsPerSecond()==6);
    g.step();
    assert(builder.orders.empty()&&side.byOutpost.back()==2&&!side.bonusTicks);
}

static void checkSweep(){
    using namespace riven;
    Game g;
    for(auto& bot:g.bots)bot=false;
    g.players=4;
    for(auto map:{MapId::Badlands,MapId::Delta}){
        g.nav.load(map);
        for(int count:{5,10,20})checkSweepLayout(g,count);
    }
    g.load(MapId::Sound);
    auto& side=g.team[0];
    for(auto& b:g.beacons){b.owner=0;b.claim=1;}
    g.step();
    assert(g.mode==MatchMode::Classic&&side.held==5&&!side.outpostTicks&&!side.bonusTicks);
}
