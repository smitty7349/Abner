#pragma once

static void checkAdaptiveAI(){
    // Same map, economy and production slot. Only profile and enemy intel vary.
    auto recruit=[](Kind site,Kind favorite,Kind threat,int sight=2){
        Game g;g.stationary=true;g.difficulty=Difficulty::Hard;g.reset(false);
        V home=g.nav.home(1);
        auto& line=g.add(1,site,home+V{0,7});
        for(Kind k:{Power,Engineer,Tank,Raider})g.add(1,k,home);
        if(favorite!=MeshCount)g.botStyle.preference[favorite]=100;
        if(threat!=MeshCount)g.add(0,threat,home+V{10,0}).sight=sight;
        g.team[1].metal=1800;g.economy();g.bot(1);
        assert(line.queue.size()==1);
        return line.queue.front().kind;
    };
    assert(recruit(Field,MeshCount,MeshCount)==Jet);
    assert(recruit(Field,Gunship,MeshCount)==Gunship);
    assert(recruit(Field,Gunship,Bomber,1)==Gunship);
    assert(recruit(Field,Gunship,Bomber)==Jet);
    assert(recruit(Field,Jet,Tank)==Gunship);
    assert(recruit(Field,Jet,Sub)==Gunship);
    assert(recruit(Yard,Cruiser,Sub)==Boat);
    assert(recruit(Factory,Tank,Gunship)==Truck);
    {
        Game g;g.stationary=true;g.difficulty=Difficulty::Hard;g.reset(false);
        V home=g.nav.home(1);
        auto& line=g.add(1,Field,home+V{0,7});
        for(Kind k:{Power,Power,Engineer,Tank,Raider})g.add(1,k,home);
        g.botStyle.preference[Gunship]=100;
        auto& contact=g.add(0,Bomber,home+V{10,0});
        auto decide=[&](int seconds,int sight){
            g.ticks=seconds*ticksPerSecond;g.time=float(seconds);
            line.queue.clear();contact.sight=sight;
            g.team[1].metal=1800;g.economy();g.bot(1);
            assert(!line.queue.empty());
            return line.queue.front().kind;
        };
        assert(decide(1,2)==Jet);
        assert(decide(15,1)==Jet);
        assert(g.recon[1].seenAt[Bomber]==ticksPerSecond);
        assert(decide(46,0)==Gunship);
        assert(!g.recon[1].count[Bomber]);
        g.reset(false);
        assert(!g.botStyle.personalized()&&!g.recon[1].count[Bomber]);
    }
    {
        Game g;g.nav.load(MapId::Starfall,4123,true);g.stationary=true;g.lineup(6);
        g.difficulty=Difficulty::Hard;g.reset(MatchMode::Frontier,colossalDefaults);
        auto& contact=g.add(0,Gunship,g.nav.home(0));
        contact.contacts[1]=2;contact.contacts[2]=1;
        g.botStyle.preference[Tank]=100;
        for(int side:{1,2}){
            V home=g.nav.home(g.seat(side));
            auto& line=g.add(side,Factory,home+V{0,7});
            for(Kind k:{Power,Power,Engineer,Tank,Raider})g.add(side,k,home);
            g.team[side].metal=1800;g.economy();g.bot(side);
            assert(g.recon[side].count[Gunship]==(side==1));
            assert(!line.queue.empty());
            assert(line.queue.front().kind==(side==1?Truck:Tank));
        }
    }
    {
        // A teammate's queued interceptor covers the shared sighting.
        Game g;g.nav.load(MapId::Starfall);g.lineup(3);g.stationary=true;
        g.difficulty=Difficulty::Hard;g.reset(MatchMode::Frontier);
        g.botStyle.preference[Tank]=100;
        auto& field=g.add(1,Field,g.nav.home(1));
        auto& line=g.add(1,Factory,g.nav.home(g.seat(1,1)));line.wing=1;
        for(Kind k:{Power,Power,Engineer,Tank,Raider})g.add(1,k,line.p).wing=1;
        g.add(0,Bomber,field.p).sight=2;
        g.team[1].metal=2000;g.economy();assert(g.enqueue(field,Jet).empty());
        g.supportWing(1,1);
        assert(!line.queue.empty()&&line.queue.front().kind==Tank);
        g.team[0].metal=2000;
        for(int wing:{0,1}){
            V p=g.nav.home(g.seat(0,wing));
            g.add(0,Power,p).wing=wing;
            auto& site=g.add(0,Factory,p+V{6,0});site.wing=wing;
            g.economy();assert(g.enqueue(site,Tank).empty());
            site.built=site.queue.front().seconds();
            g.industry(site);
        }
        assert(g.armies[0].trained[Tank]==2&&g.playerTraining[Tank]==1);
    }
    for(int wet:{0,1}){
        // One amphibious carrier seen on the beach vs out at sea.
        Game g;g.stationary=true;g.difficulty=Difficulty::Hard;g.reset(false);
        V home=g.nav.home(1);
        for(Kind k:{Power,Power,Core,Engineer,Tank,Raider})g.add(1,k,home);
        auto& yard=g.add(1,Yard,g.harbor[1]);
        auto& carrier=g.add(0,Leviathan,wet?g.harbor[0]:g.nav.home(0));carrier.sight=2;
        assert(g.targetClass(carrier)==(wet?OnWater:OnLand));
        g.botStyle.preference[Boat]=100;
        g.team[1].metal=750;g.economy();g.bot(1);
        assert(!yard.queue.empty()&&yard.queue.front().kind==(wet?Sub:Boat));
    }
    {
        Game g;g.stationary=true;g.difficulty=Difficulty::Hard;g.reset(false);
        auto home=g.nav.home(1);
        auto& interceptor=g.add(1,Jet,home);
        auto& tank=g.add(1,Tank,home);
        auto& raid=g.add(0,Bomber,home+V{-15,1});raid.sight=2;
        g.bot(1);
        assert(!interceptor.orders.empty()&&interceptor.orders.front().focus==raid.id);
        assert(tank.orders.empty()||tank.orders.front().focus!=raid.id);
    }
    {
        Game g;g.stationary=true;g.reset(false);
        g.botStyle.opening={Engineer,Engineer,Engineer,Mine,Power,Field,Mine,Factory};
        g.team[1].metal=1800;
        run(g,90);
        assert(g.armies[1].trained[Engineer]>=3&&g.find(1,Factory)&&g.find(1,Field));
        assert(g.find(1,Field)->id<g.find(1,Factory)->id);
    }
    {
        Game g;g.stationary=true;g.difficulty=Difficulty::Medium;g.reset(false);
        V home=g.nav.home(1);
        for(Kind k:{Power,Power,Core,Engineer,Raider,Tank})g.add(1,k,home);
        auto& field=g.add(1,Field,home);
        for(Kind k:{Truck,Flak})g.add(0,k,home+V{20,0}).sight=2;
        g.team[1].metal=900;g.economy();g.bot(1);
        assert(!field.queue.empty()&&field.queue.front().kind==Eclipse);
    }
    assert(recruit(Yard,Cruiser,Mole)==Sweeper);
    std::cout<<"Profile-guided openings, scouting memory, counter production, raids and team coverage passed\n";
}
