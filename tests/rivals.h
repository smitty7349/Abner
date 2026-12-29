#pragma once

static void checkRivals(){
    using namespace riven;
    // Same opening and production slot, changing only difficulty and contacts.
    auto recruit=[](Difficulty level,int sight,int planes,int factories=1){
        Game g;g.stationary=true;g.difficulty=level;g.reset(false);
        V home=g.nav.home(1);
        for(int n=0;n<factories;++n)g.add(1,Factory,home+V{8.f*n,7});
        g.add(1,Power,home+V{6,-6});
        g.add(1,Engineer,home);
        g.add(1,Tank,home);
        g.add(1,Raider,home);
        for(int n=0;n<planes;++n)g.add(0,Gunship,home+V{10,float(n)}).sight=sight;
        g.team[1].metal=1800;g.economy();g.bot(1);
        int trucks=0,orders=0;
        for(const auto& site:g.all)if(site.side==1&&site.k==Factory){
            assert(site.queue.size()==1);
            trucks+=site.queue.front().kind==Truck;
            ++orders;
        }
        assert(orders==factories);
        return trucks;
    };
    assert(recruit(Difficulty::Easy,2,2)==0);
    assert(recruit(Difficulty::Medium,2,1)==0);
    assert(recruit(Difficulty::Medium,2,2,2)==1);
    assert(recruit(Difficulty::Hard,0,3)==0);
    assert(recruit(Difficulty::Hard,1,3)==0);
    assert(recruit(Difficulty::Hard,2,1)==1);
    {
        // A lost engineer and remote half-built reactor cannot permanently
        // lock the HQ out of restoring power and training its replacement.
        Game g;g.stationary=true;g.reset(false);
        V home=g.nav.home(1);
        auto& lost=g.add(1,Power,home+V{-40,0});lost.progress=.3f;
        for(int n=0;n<3;++n)g.add(1,Factory,home+V{-18,float(6*n)});
        g.team[1].metal=1200;g.economy();
        assert(g.team[1].freePower()==0);
        g.bot(1);
        assert(!g.siteBuilder(lost));
        auto* hq=g.find(1,HQ);
        assert(hq&&!hq->queue.empty()&&hq->queue.front().kind==Engineer);
        assert(std::any_of(g.all.begin(),g.all.end(),[&](const Entity& e){
            return e.side==1&&e.k==Power&&e.progress<1&&g.siteBuilder(e)==hq;
        }));
    }
    {
        Game g;g.stationary=true;g.reset(false);
        V home=g.nav.home(1);
        for(int n=0;n<3;++n)g.add(1,Mine,g.seams[g.seamsPerSide+n]);
        g.add(1,Yard,g.harbor[1]);
        for(Kind k:{Power,Power,Field,Core,Radar,Flak,ShieldHub})g.add(1,k,home);
        auto& factory=g.add(1,Factory,home+V{6,0});
        factory.hp*=.5f;
        auto& first=g.add(1,Engineer,factory.p);
        auto& second=g.add(1,Engineer,home);
        g.economy();g.bot(1);g.bot(1);
        assert(!first.orders.empty()&&first.orders.front().repair&&first.orders.front().focus==factory.id);
        assert(second.orders.empty());
    }
    {
        Game g;g.stationary=true;g.reset(false);g.relay=4;
        V home=g.nav.home(1);
        auto& first=g.add(1,Tank,home);
        auto& next=g.add(1,Tank,home);
        g.economy();g.bot(1);
        assert(!first.orders.empty()&&first.orders.front().beacon==g.relay);
        assert(!next.orders.empty()&&next.orders.front().beacon!=g.relay);
    }
    {
        Game g;g.stationary=true;g.reset(MatchMode::Siege);g.relay=3;
        V home=g.nav.home(1);
        auto& guard=g.add(1,Tank,home);
        auto& cruiser=g.add(1,Cruiser,g.harbor[1]);
        g.economy();g.bot(1);
        assert(!guard.orders.empty()&&guard.orders.front().beacon!=g.relay);
        assert(!cruiser.orders.empty()&&cruiser.orders.front().beacon==g.relay);
    }
    {
        // A tie must not select a rival. A clear lead should draw a
        // response toward the publicly marked scoring base.
        Game g;g.players=4;g.nav.load(MapId::Badlands);g.reset(MatchMode::Frontier);
        auto& unit=g.add(0,Tank,g.nav.home(0));
        g.beacons[2].owner=2;
        g.frontierLeader=4;
        g.economy();g.bot(0);
        assert(!unit.orders.empty()&&unit.orders.front().beacon==0);
        g.frontierLeader=2;g.team[2].outpostTicks=60*ticksPerSecond;
        g.bot(0);
        assert(!unit.orders.empty()&&unit.orders.front().beacon==2);
    }
    for(auto level:{Difficulty::Medium,Difficulty::Hard}){
        Game g;g.players=3;g.difficulty=level;g.nav.load(MapId::Badlands);g.reset(MatchMode::Frontier);
        V home=g.nav.home(0);
        auto& guard=g.add(0,Tank,home);
        auto& scout=g.add(0,Raider,home);
        g.economy();g.bot(0);
        assert(!guard.orders.empty()&&guard.orders.front().beacon==0);
        assert(!scout.orders.empty()&&scout.orders.front().beacon==3);
    }
    std::cout<<"Adaptive rivals, contact visibility, repairs, power recovery and campaign caches passed\n";
}
