#pragma once

static void checkPatrolLine(){
    Game g;g.bots[1]=false;
    auto& jet=g.add(0,Jet,{35,100});
    V left{57,100},right{76,100};
    assert(g.guardLine(jet,left,right,false));
    int turns=0;
    for(int i=0;i<12*ticksPerSecond;++i){
        V next=jet.orders.front().p;
        g.step();
        assert(jet.orders.size()==2&&jet.orders.front().patrol&&jet.orders.back().patrol);
        if(dist(jet.orders.front().p,next)>1)++turns;
        if(turns)assert(jet.p.x>=left.x-.6f&&jet.p.x<=right.x+.6f);
    }
    assert(turns>=4&&!g.idle(jet));

    // Enemy ground units and radar-only blips cannot trigger an interceptor.
    // As soon as it identifies an aircraft it fires without diverting.
    auto& enemy=g.add(1,Ferry,jet.p+V{0,-8});
    auto& land=g.add(1,Engineer,jet.p+V{0,-4});
    g.scan();
    V next=jet.orders.front().p;
    float health=enemy.hp;
    enemy.sight=1;land.sight=2;g.fight(jet);
    assert(jet.cd<=0&&enemy.hp==health);
    enemy.sight=2;g.fight(jet);
    assert(enemy.hp<health&&jet.cd>0&&jet.orders.size()==2);
    assert(!jet.orders.front().focus&&dist(jet.orders.front().p,next)<.01f);

    assert(g.guardLine(jet,right,right,false));
    run(g,4);
    assert(jet.orders.size()==1&&jet.orders.front().patrol&&!g.idle(jet));
    assert(dist(jet.p,right)<.6f);
    jet.p.x+=3;run(g,1);
    assert(dist(jet.p,right)<.6f);
    auto& intruder=g.add(1,Jet,right+V{6,0});
    g.scan();jet.cd=0;g.fight(jet);
    assert(intruder.hp<intruder.type().hp&&dist(jet.p,right)<.6f);
    assert(g.command(jet,left,true));
    run(g,4);assert(jet.orders.empty());

    // An earlier queued patrol finishes one pass before the new endpoints
    // take over. Reject an incomplete or unreachable pair atomically.
    assert(g.command(jet,{42,100},false,0,true));
    assert(g.guardLine(jet,left,right,true)&&jet.orders.size()==4);
    run(g,6);assert(jet.orders.size()==2);
    assert(jet.orders.front().p.x>=left.x&&jet.orders.back().p.x>=left.x);
    for(int i=2;i<maxOrders-1;++i)assert(g.command(jet,left,true));
    assert(!g.guardLine(jet,left,right,true)&&jet.orders.size()==maxOrders-1);
    auto& tank=g.add(0,Tank,{38,100});
    assert(g.command(tank,{47,100}));
    V prior=tank.orders.front().p;
    assert(!g.guardLine(tank,prior,{48,60},false));
    assert(tank.orders.size()==1&&dist(tank.orders.front().p,prior)<.01f);
    std::cout<<"Patrol turns, sentry posts, contact gating, fire, queued routes and atomic rejection passed\n";
}
