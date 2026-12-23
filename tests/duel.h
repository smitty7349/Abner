#pragma once
// Socket tests verify access to each seat. Here the real simulation must
// leave every human HQ untouched and advance each independent AI.
static void checkRoomSeats(Game& g){
    g.nav.load(MapId::Badlands,1);
    g.stationary=true;
    g.bots[2]=false; // Simulate a non-default local lineup for restoration.
    auto start=[&](int format,int humans){
        g.lineup(format);
        auto rules=defaultMatches()[int(MatchMode::Frontier)];
        rules.outposts=10;rules.metal=700;rules.pace=100;
        g.reset(MatchMode::Frontier,rules);
        g.configureDuel(humans);
        assert(!g.rareEnabled()&&!g.teaching()&&!g.space.drops.enabled);
        assert(int(g.all.size())==g.players*g.teamSize());
        for(int s=0;s<g.players;++s){
            assert(g.bots[s]==!(humans&(1<<s)));
            assert(g.team[s].metal==rules.metal*g.teamSize()&&g.team[s].cap==6*g.teamSize());
        }
        for(auto& h:g.all){
            assert(h.fixed&&h.k==HQ&&dist(h.p,g.nav.home(g.seat(h.side,h.wing)))<1);
            int slot=h.side+h.wing*g.players;
            assert(g.humanWing(h.side,h.wing)==bool(humans&(1<<slot)));
        }
    };
    auto activity=[&](){
        run(g,14);
        for(auto& h:g.all)if(h.k==HQ){
            bool started=false;
            for(auto& u:g.all)if(u.side==h.side&&u.wing==h.wing&&u.k!=HQ)started=true;
            assert(started!=g.humanWing(h.side,h.wing));
            if(!started)assert(h.orders.empty()&&h.queue.empty());
        }
    };
    for(int format:{0,1,2})for(int humans=1;humans<(1<<(format+2));humans+=2){
        start(format,humans);activity();
    }
    for(int humans:{1,3,5,7,11,15}){
        start(3,humans);activity();
        for(int s:{0,1})if(!g.bots[s]){
            // An autonomous partner leaves the human's opening budget
            // available, even on the opponent's side of the map.
            assert(g.team[s].metal>=g.rules.metal&&g.team[s].freePower()>=6);
            auto& u=g.add(s,Tank,g.nav.home(g.seat(s,1)));u.wing=1;
            assert(g.command(u,g.beacons[0].p));takeCommand(g,u);
            assert(u.wing==int(g.humanWing(s,1)));
            auto target=u.orders.front().p;
            g.supportWing(s);
            assert(!u.orders.empty()&&sq(u.orders.front().p-target)<.01f);
        }
    }
    start(2,15);
    auto& site=g.beacons[2];
    auto& worker=g.add(3,Engineer,site.p);
    g.scan();g.score();
    assert(site.weight[3]>0&&g.rivalPressure(site,0)==0&&g.rivalPressure(site,1)==0);
    g.add(1,Engineer,worker.p+V{2,0});g.scan();
    assert(g.rivalPressure(site,1)==site.weight[3]&&g.rivalPressure(site,0)==0);
    g.ticks=g.rules.minutes*60*ticksPerSecond-1;g.team[3].outpostTicks=100;
    g.step();assert(g.winner==3);
    start(3,15);
    for(auto& h:g.all)if(h.side==1)assert(g.enqueue(h,Engineer).empty());
    assert(g.team[1].metal==1400-2*spec[Engineer].cost&&g.team[0].metal==1400);
    run(g,7);assert(g.armies[1].trained[Engineer]==2&&g.armies[0].trained[Engineer]==0);
    g.reset(MatchMode::Frontier);
    assert(!g.privateDuel&&!g.humanSeats&&!g.bots[0]&&g.bots[1]&&!g.bots[2]&&g.bots[3]);
    std::cout<<"Private rooms: FFA, paired human/AI seats, reserves, fog, direct control and restoration passed\n";
}
static void checkDuel(){
    Game g;
    auto start=[&](MatchMode mode){
        g.nav.load(mode==MatchMode::Frontier?MapId::Badlands:MapId::Sound,1);
        g.lineup(0);g.stationary=true;
        auto rules=defaultMatches()[int(mode)];
        rules.minutes=2;rules.points=mode==MatchMode::Blitz?1:3;
        g.reset(mode,rules);
        g.space.drops.enabled=true; // Applied by App::reset before the room opens.
        g.configureDuel();
        assert(!g.practice&&!g.career.enabled&&!g.space.drops.enabled&&!g.teaching());
        assert(g.players==2&&!g.teams&&!g.bots[0]&&!g.bots[1]&&g.all.size()==2);
        for(int s:{0,1}){
            auto* h=g.find(s,HQ);
            assert(h&&h->fixed&&g.seen(*h,!s)==0&&g.team[s].metal==rules.metal);
        }
    };

    // A cancel refunds only its issuer. A new job can run on each grid
    // without touching the other player's funds or production queue.
    start(MatchMode::Blitz);
    for(int s:{0,1}){
        auto& h=*g.find(s,HQ);
        assert(g.enqueue(h,Engineer).empty());
        assert(g.team[s].metal==g.rules.metal-spec[Engineer].cost);
        assert(g.team[!s].metal==g.rules.metal&&!g.team[!s].reserved);
        g.cancel(h);
        assert(g.team[s].metal==g.rules.metal&&!g.team[s].reserved);
    }
    for(int s:{0,1})assert(g.enqueue(*g.find(s,HQ),Engineer).empty());
    run(g,5);
    for(int s:{0,1}){
        auto* worker=g.find(s,Engineer);
        assert(worker&&g.armies[s].trained[Engineer]==1);
        V mine=g.seams[s*g.seamsPerSide],factory=g.nav.local({42,98},s);
        assert(g.place(*worker,Mine,mine,true).empty());
        assert(g.place(*worker,Factory,factory,true,true).empty());
    }
    run(g,24);
    for(int s:{0,1}){
        auto* factory=g.find(s,Factory);
        assert(factory&&g.find(s,Mine)&&g.team[s].income>2*g.rate());
        assert(g.enqueue(*factory,Tank).empty());
    }
    run(g,6);
    V destinations[2];
    for(int s:{0,1}){
        auto* armor=g.find(s,Tank);
        assert(armor&&g.armies[s].trained[Tank]==1);
        destinations[s]=g.nav.local({58,98},s);
        assert(dist(armor->p,destinations[s])>10);
        assert(g.command(*armor,destinations[s]));
    }
    run(g,10);
    assert(g.all.size()==10&&g.observed.empty()&&g.lesson.training.empty());
    for(int s:{0,1}){
        auto& armor=*g.find(s,Tank);
        assert(dist(armor.p,destinations[s])<3);
        auto bounty=g.bountyFor(!s,armor);
        assert(bounty.metal>0&&!bounty.xp);
        auto& worker=*g.find(s,Engineer);
        V p=g.nav.local({36,108},s);
        assert(g.place(worker,Power,p,true,true,true).empty());
        g.hit(worker,10000,!s);
    }
    run(g,1);
    assert(g.buildReserve.empty()&&g.find(0,HQ)->queue.empty()&&g.find(1,HQ)->queue.empty());

    for(auto mode:{MatchMode::Blitz,MatchMode::Hill,MatchMode::Frontier}){
        for(int s:{0,1}){
            start(mode);
            auto& b=g.beacons[2];
            auto& worker=g.add(s,Engineer,b.p+V{13,0});
            assert(g.command(worker,b.p,false,0,false,2));
            run(g,30);
            assert(b.owner==s&&g.winner==s&&g.ticks<30*ticksPerSecond);
            if(mode==MatchMode::Blitz)assert(g.team[s].points==1&&g.team[!s].points==0);
            if(mode==MatchMode::Hill)assert(g.team[s].hillTicks==3*ticksPerSecond&&!g.team[!s].hillTicks);
            if(mode==MatchMode::Frontier)assert(g.team[s].outpostTicks==3*ticksPerSecond&&!g.team[!s].outpostTicks);
        }
        start(mode);
        g.ticks=g.rules.minutes*60*ticksPerSecond-1;g.step();
        assert(g.winner==(mode==MatchMode::Frontier?g.drawCode():2));
    }
    g.reset(MatchMode::Frontier);
    assert(!g.privateDuel&&!g.bots[0]&&g.bots[1]&&g.teaching());
    checkRoomSeats(g);
    std::cout<<"Human duels, independent production, deployment, objective wins, draws and exit passed\n";
}
