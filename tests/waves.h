#pragma once
#include "templates.h"

static void checkWaves(){
    using namespace riven;
    Game g;
    g.bots[1]=false;
    auto restart=[&](){
        g.reset(false);
        g.add(0,Power,{12,106});
        g.team[0].metal=5000;
        g.economy();
    };
    // Finish one funded job through a real production tick.
    auto finish=[&](Entity& site)->Entity&{
        g.economy();
        assert(g.producing(site));
        site.built=spec[site.queue.front()].seconds;
        int before=g.serial;
        g.step();
        assert(g.serial==before+1);
        return g.all.back();
    };
    Order move{{112,105}},other{{95,107}};
    V rally{14,99};
    auto heading=[](const Entity& e,V target){
        return e.orders.size()==1&&dist(e.orders.front().p,target)<.01f;
    };
    restart();
    auto& a=g.add(0,Factory,{40,100});
    auto& b=g.add(0,Factory,{66,100});
    assert(g.command(a,rally)&&g.command(b,rally));
    a.repeat=true;
    assert(g.enqueue(a,Tank).empty());
    assert(queueRecipe(g,{a.id,b.id},{1,1,1},&move).added==3);
    int first=g.waves.back().id;
    assert(queueRecipe(g,{a.id},{0,1},&other).added==1);
    int second=g.waves.back().id;
    auto& old=finish(a);
    assert(!old.wave&&heading(old,rally)&&!g.waves.front().ready);
    auto& scout=finish(b);
    auto& tank=finish(a);
    auto& wave=g.waves.front();
    assert(wave.ready==2&&wave.total==3&&!g.dispatched);
    assert(scout.wave==first&&tank.wave==first&&heading(scout,wave.stage)&&heading(tank,wave.stage));
    assert(dist(wave.stage,a.p)<12&&!g.idle(tank));
    auto& truck=finish(b);
    assert(g.dispatched==first&&g.sent==3&&g.waves.size()==1);
    for(auto* member:{&scout,&tank,&truck})assert(!member->wave&&heading(*member,move.p));
    assert(heading(finish(a),other.p)&&g.dispatched==second&&g.sent==1&&g.waves.empty());
    assert(heading(finish(a),rally)&&g.waves.empty()&&g.dispatched==second);

    // Redirect, Stop, death and tail cancellation all release their own slots.
    restart();
    auto& line=g.add(0,Factory,{40,100});
    assert(queueRecipe(g,{line.id},{5},&move).added==5);
    auto& reassigned=finish(line);
    auto& stopped=finish(line);
    auto& lost=finish(line);
    auto& last=finish(line);
    assert(g.command(reassigned,other.p)&&!reassigned.wave);
    stopped.wave=0;stopped.orders.clear();
    g.hit(lost,1000);
    g.cancel(line);
    assert(g.waves.empty()&&g.sent==1&&heading(last,move.p));
    assert(heading(reassigned,other.p)&&stopped.orders.empty());
    assert(g.enqueue(line,Tank).empty());
    assert(finish(line).orders.empty()); // Reusing a canceled position cannot claim its order.

    restart();
    auto& east=g.add(0,Factory,{66,100});
    auto& west=g.add(0,Factory,{40,100});
    assert(queueRecipe(g,{east.id,west.id},{2},&move).added==2);
    int survivor=finish(east).id;
    g.hit(east,10000);g.hit(west,10000);
    g.step();
    assert(g.waves.empty()&&g.sent==1&&heading(*g.get(survivor),move.p));

    // Two tanks exhaust the opening budget. Only the third releases the
    // group, which can then request the ordinary island shuttle.
    g.reset(false);
    auto& f=g.add(0,Factory,{40,100});
    Order island{g.beacons[2].p,0,false,2};
    assert(queueRecipe(g,{f.id},{0,3},&island).added==3);
    auto& one=finish(f);
    auto& two=finish(f);
    for(int i=0;i<120;++i)g.step();
    assert(f.job==Job::Power&&g.waves.front().ready==2&&!g.dispatched);
    assert(!one.waits(g.nav)&&!two.waits(g.nav)&&!g.idle(one)&&one.finishedTick<0);
    g.add(0,Power,{12,106});
    auto& three=finish(f);
    assert(g.sent==3&&g.waves.empty());
    for(auto* unit:{&one,&two,&three})assert(unit->waits(g.nav)&&unit->orders.front().beacon==2);
    auto& ferry=g.add(0,Ferry,one.p);
    for(int i=0;i<600&&g.beacons[2].owner!=0;++i)g.step();
    assert(g.beacons[2].owner==0&&!g.cargoCount(ferry));

    restart();
    auto& yard=g.add(0,Yard,g.harbor[0]);
    Order inland{{20,105}};
    float before=g.team[0].metal;
    assert(!queueRecipe(g,{yard.id},{1},&inland).added);
    inland.beacon=0;
    g.beacons[0].p=inland.p; // Put the entire ring inland, beyond the channel.
    assert(!queueRecipe(g,{yard.id},{1},&inland).added);
    assert(g.waves.empty()&&yard.queue.empty()&&g.team[0].metal==before);
    assert(queueRecipe(g,{yard.id},{1},&island).added==1);
    auto& boat=finish(yard);
    assert(boat.orders.size()==1&&boat.orders.front().beacon==2);
    assert(queueRecipe(g,{yard.id},{1},&island).added==1);
    g.reset(false);
    assert(g.waves.empty()&&!g.dispatched&&!g.sent&&!g.nextWave);
}
