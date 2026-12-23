// A separate client state per invitation, all connected through real
// nonblocking loopback sockets. Only the first Game owns the simulation.
static void checkPrivateRoom(int format,int humans){
    constexpr int watcher=4;
    const bool pairs=format==3;
    const int count=std::min(4,format+2);
    std::array<Partner,5> seats;
    auto copies=std::make_unique<Game[]>(5);
    Game& g=copies[0];
    auto& host=seats[0];
    g.nav.load(MapId::Delta,1,format==1);
    g.lineup(format);g.difficulty=Difficulty::Hard;g.stationary=true;
    g.reset(MatchMode::Frontier,MatchRules{10,0,0,700,100,format==1?20:10});
    g.configureDuel(humans);
    g.scan();
    assert(host.open(true,"127.0.0.1","",true,count,humans,pairs,true));
    auto frames=[&](int n){
        for(int step=0;step<n;++step){
            for(int i=0;i<=watcher;++i)seats[i].pump(copies[i],.025f);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };
    auto join=[&](int slot){
        string key=host.inviteFor(slot);
        assert(key.size()==8);
        for(int i=1;i<=watcher;++i)if(slot!=i)assert(key!=host.inviteFor(i));
        assert(seats[slot].open(false,host.ip,key));
    };
    // Reverse order proves the seat comes from the individual invite.
    join(watcher);
    for(int i=count-1;i>0;--i){
        if(humans&(1<<i))join(i);
        else assert(host.inviteFor(i).empty());
    }
    frames(60);
    assert(host.joined&&host.connected==(humans|16));
    auto& viewer=seats[watcher];
    auto& view=copies[watcher];
    assert(viewer.received&&viewer.spectator()&&viewer.seat()==-1&&view.all.size()==size_t(count));
    assert(view.find(0,HQ)&&view.find(1,HQ));
    for(int i=0;i<g.players;++i)assert(view.team[i].metal==0&&view.team[i].crystals==0);
    assert(!host.live());
    for(int i=1;i<count;++i)if(humans&(1<<i)){
        auto& peer=seats[i];auto& client=copies[i];
        int side=pairs?i%2:i;
        assert(peer.slot==i&&peer.seat()==side&&peer.received&&!peer.live());
        assert(peer.humans==humans&&peer.pairs==pairs&&peer.connected==host.connected);
        assert(client.difficulty==g.difficulty&&client.lineup()==format);
        assert(client.find(side,HQ)&&!client.find((side+1)%g.players,HQ));
        assert(client.all.size()==(pairs?2u:1u));
        for(int j=0;j<g.players;++j)if(j!=side)assert(client.team[j].metal==0&&client.team[j].crystals==0);
        peer.setReady(true);
    }
    frames(25);assert(!host.live());
    host.setReady(true);frames(30);
    assert(host.live()&&viewer.live());
    // Viewing never conveys control. Even a public friendly entity ID
    // grants no access to training, movement or the host bank.
    int home=g.find(0,HQ)->id;
    viewer.order(view,{home},100+Engineer);
    viewer.send({home},100+Engineer);
    viewer.setReady(false);frames(14);
    assert(host.live()&&g.get(home)->queue.empty()&&!host.issued);
    for(int i=0;i<count;++i)if(humans&(1<<i)){
        int side=pairs?i%2:i;
        int wing=pairs?i/2:0;
        auto& client=copies[i];
        int own=0;
        for(auto& u:client.all)if(u.k==HQ&&u.side==side&&u.wing==wing)own=u.id;
        assert(own);
        seats[i].order(client,{own},100+Engineer);
    }
    frames(25);
    for(auto& u:g.all)if(u.k==HQ){
        bool human=(humans&(1<<(u.side+u.wing*g.players)))!=0;
        assert(u.queue.size()==(human?1u:0u));
        assert(view.get(u.id)&&view.get(u.id)->queue.empty());
        for(int i=1;i<count;++i)if((humans&(1<<i))&&seats[i].seat()==u.side){
            auto* copy=copies[i].get(u.id);
            assert(copy&&copy->wing==u.wing&&copy->queue.size()==u.queue.size());
        }
    }
    for(int i=1;i<count;++i)if(humans&(1<<i)){
        assert(seats[i].lastOrder==1);
        assert(copies[i].team[seats[i].seat()].metal==g.team[seats[i].seat()].metal);
    }
    if(humans==15){
        Partner duplicate;
        assert(duplicate.open(false,host.ip,host.inviteFor(3)));
        auto spare=std::make_unique<Game>();
        for(int i=0;i<35;++i){frames(1);duplicate.pump(*spare,.025f);}
        assert(!duplicate.wire&&host.live()&&seats[3].live());
        // Simultaneous invalid and valid orders must report to their issuers.
        seats[1].send({home},100+Engineer);
        int source=pairs?home:g.find(2,HQ)->id;
        seats[2].send({source},100+Engineer);frames(22);
        assert(!seats[1].lastOrder&&!seats[1].feedback.empty()&&seats[2].lastOrder==1);
        assert(g.get(source)->queue.size()==2);
        if(pairs)assert(copies[2].get(home)->queue.size()==2);
    }
    viewer.close("");frames(15);
    assert(host.live()&&host.connected==humans);
    join(watcher);frames(40);
    assert(viewer.received&&viewer.live()&&host.live());
    if(humans&(1<<2)){
        seats[2].close("");frames(22);
        assert(!host.live()&&!host.ready[0]&&!viewer.live());
        for(int i=1;i<count;++i)if(i!=2&&(humans&(1<<i)))assert(!seats[i].live());
        auto before=host.issued;
        host.order(g,{home},100+Engineer);
        assert(host.issued==before);
        join(2);frames(38);
        assert(seats[2].slot==2&&!seats[2].live()&&copies[2].find(seats[2].seat(),HQ));
        for(int i=0;i<count;++i)if(humans&(1<<i))seats[i].setReady(true);
        frames(35);assert(host.live()&&seats[2].live()&&viewer.live());
    }
    if(humans==3&&pairs){
        // Exercise snapshots of active mixed armies to the real time limit.
        // Sample several times per simulated second without wall-clock waits.
        for(int i=0;i<10*60&&g.winner<0;++i){
            for(int tick=0;tick<ticksPerSecond;++tick)g.step();
            for(int poll=0;poll<4;++poll)for(int j:{0,1,watcher})seats[j].pump(copies[j],.25f);
            assert(host.live()&&seats[1].live()&&viewer.live());
        }
        assert(g.timeUp()&&g.winner>=0);
        std::cout<<"Mixed 2v2 at time limit with "<<g.all.size()<<" entities."<<std::endl;
    }else{
        int side=g.players-1;
        g.team[side].outpostTicks=3077;
        g.finish(side,"Total points at the time limit");
    }
    host.publishResult(g);frames(10);
    for(int i=1;i<=watcher;++i)if(i==watcher||(humans&(1<<i))){
        auto& copy=copies[i];
        assert(copy.winner==g.winner&&copy.result==g.result);
        for(int side=0;side<g.players;++side)assert(copy.team[side].outpostTicks==g.team[side].outpostTicks);
    }
    std::cout<<"Private match lineup "<<format<<", human mask "<<humans
        <<": seat invites, ready, visibility, observer, orders and results passed."<<std::endl;
}
