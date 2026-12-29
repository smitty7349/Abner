#pragma once

static void checkCampaign(){
    using namespace riven;
    Game g;
    Preferences preferences;
    preferences.music=30;preferences.effects=70;preferences.pan=125;
    preferences.reduced=preferences.fullscreen=preferences.edge=true;
    preferences.assist=false;
    auto& book=preferences.books[2];
    assert(book.open(0)&&!book.open(1)&&!book.open(-1));
    assert(operationNumber(0)=="01"&&operationNumber(9)=="10");
    for(int i=0;i<int(operations.size());++i){
        const auto& op=operations[i];
        assert(validRules(op.mode,op.rules));
        g.nav.load(op.map);g.players=op.sides;g.teams=op.teams;g.reset(op.mode,op.rules);
        assert(g.relay==-1&&!g.voyage.active()&&g.mode==op.mode);
        assert(g.players==op.sides&&g.beacons.size()==size_t(op.rules.outposts));
        auto& trip=g.voyage;
        trip.start(g,i);
        g.difficulty=Difficulty::Medium;
        assert(book.open(i)&&book.open(i+1)==(i+1==teamCampaign));
        assert(g.teams==op.teams&&g.convoy.enabled==op.teams);
        std::array<int,maxOutposts> visits{};
        int waves=g.rules.minutes*60*ticksPerSecond/Voyage::interval;
        for(int n=1;n<=waves;++n){
            assert(g.relay>=0&&g.relay<int(g.beacons.size()));
            if(n<=int(g.beacons.size()))assert(++visits[g.relay]==1);
            auto& b=g.beacons[g.relay];
            g.ticks=n*Voyage::interval;
            b.weight={};
            b.owner=n==1?-1:n==2?1:n==3?op.sides-1:0;
            if(n==2)b.weight[0]=b.weight[1]=1;
            int owner=n<=2?-1:b.owner;
            int price=n==1?180:n==2?240:n==3?300:180;
            assert(trip.value==price);
            float before[4]{};
            for(int s=0;s<op.sides;++s)before[s]=g.team[s].metal;
            trip.step(g);
            assert(trip.lastOwner==owner&&trip.lastValue==price);
            for(int s=0;s<op.sides;++s)assert(g.team[s].metal==before[s]+(owner==s?price:0));
        }
        assert(g.relay==-1&&trip.caches==waves-3&&!trip.achieved);
        g.winner=1;book.finish(g);assert(!book.awards[i]);
        g.winner=0;book.finish(g);
        assert(book.awards[i]==5&&book.bestLevel[i]==2);
        trip.caches=0;
        auto& side=g.team[0];
        V home=g.nav.home(0);
        auto secure=[&](int count){
            for(auto& b:g.beacons)b.owner=-1;
            for(int b=0;b<count;++b){
                g.beacons[b].owner=0;
                g.beacons[b].weight={1,0,0,0};
            }
            g.economy();
        };
        auto incomplete=[&]{++g.ticks;trip.step(g);assert(!trip.achieved);};
        switch(op.feat){
        case Feat::Mines:for(int k=0;k<3;++k)g.add(0,Mine,home);break;
        case Feat::Air:g.add(0,Field,home);break;
        case Feat::Hold:side.held=3;break;
        case Feat::Upgrade:side.hqTier=3;break;
        case Feat::Ports:for(auto k:{Factory,Yard,Field})g.add(0,k,home);break;
        case Feat::Sweep:side.held=6;break;
        case Feat::Airlift:{
            secure(3);
            auto& tank=g.add(0,Tank,g.beacons[2].p);
            g.armies[0].landings=3;incomplete();
            g.armies[0].landings=4;
            tank.carrier=g.add(0,Ferry,tank.p).id;incomplete();
            tank.carrier=0;
            break;
        }
        case Feat::Screen:{
            g.add(0,ShieldHub,home+V{7,0});
            auto& flak=g.add(0,Flak,home+V{25,0});incomplete();
            flak.p=home+V{12,0};flak.progress=.5f;incomplete();
            flak.progress=1;
            break;
        }
        case Feat::Supply:
            secure(4);g.space.ports[0].trips=1;incomplete();
            g.space.ports[0].trips=2;
            g.beacons[2].weight[1]=1;incomplete();g.beacons[2].weight[1]=0;
            break;
        case Feat::Coalition:
            secure(7);g.add(0,Tank,home);g.add(0,Cruiser,g.harbor[0]);incomplete();
            g.add(0,Jet,home);
            break;
        case Feat::Escort:
            assert(g.find(0,LandingShip)&&g.find(0,LandingShip)->wing==1);
            g.convoy.raided=1;incomplete();g.convoy.escorted=1;
            break;
        case Feat::Raid:
            assert(!g.find(0,LandingShip));
            g.convoy.escorted=1;incomplete();g.convoy.raided=1;
            break;
        case Feat::Beachhead:
            assert(g.find(0,Tank)->experimental&&g.find(1,Arty)->experimental);
            secure(6);g.armies[0].landings=3;incomplete();
            g.armies[0].landings=4;g.beacons[5].weight[1]=1;incomplete();g.beacons[5].weight[1]=0;
            break;
        }
        ++g.ticks;trip.step(g);
        assert(trip.achieved&&trip.awards()==3);
        g.difficulty=Difficulty::Easy;book.finish(g);
        assert(book.awards[i]==7&&book.bestLevel[i]==2);
    }
    assert(book.stars()==campaignStars&&book.wins==2*operationCount&&book.played==3*operationCount);
    assert(book.next()==operationCount&&!book.open(operationCount));
    g.practice=true;book.finish(g);assert(book.played==3*operationCount);
    std::ostringstream saved;preferences.write(saved);
    Preferences restored;std::istringstream input(saved.str());
    assert(restored.read(input)&&restored.reduced&&restored.fullscreen&&restored.edge&&!restored.assist);
    assert(!restored.books[0].stars()&&restored.books[2].stars()==campaignStars);
    std::ostringstream roundTrip;restored.write(roundTrip);assert(saved.str()==roundTrip.str());
    for(auto bad:{saved.str().substr(0,31),saved.str()+"trailing",string("ABNER_LOG 1 101 0 100")}){
        std::istringstream invalid(bad);assert(!restored.read(invalid)&&restored.books[2].stars()==campaignStars);
    }
    std::istringstream legacy("ABNER_LOG 1 40 80 100 0 0 0 0 1\n"
        "7 6 7 2 1 1 3 2 5 3 7 1 7 2\n"
        "3 1 5 3 0 0 0 0 0 0 0 0 0 0\n"
        "0 0 0 0 0 0 0 0 0 0 0 0 0 0\n");
    assert(restored.read(legacy)&&restored.books[0].next()==6&&restored.books[0].open(6));
    assert(!restored.books[0].open(7)&&restored.books[0].bestLevel[5]==2);
    assert(restored.books[1].stars()==2&&restored.books[1].bestLevel[0]==3&&!restored.books[2].played);
    std::ostringstream upgraded;restored.write(upgraded);
    std::istringstream converted(upgraded.str());
    assert(restored.read(converted)&&restored.books[0].next()==6&&restored.books[1].stars()==2);
    std::istringstream previous("ABNER_LOG 2 40 80 100 0 0 0 0 1\n"
        "10 10 7 2 1 1 3 2 5 3 7 1 7 2 7 3 1 2 1 1 5 3\n"
        "1 1 3 2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n"
        "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n");
    assert(restored.read(previous)&&restored.books[0].next()==teamCampaign&&restored.books[0].bestLevel[9]==3);
    assert(restored.books[1].stars()==2&&restored.books[2].open(teamCampaign)&&!restored.books[2].open(teamCampaign+1));
    auto& team=restored.books[2];team.awards[teamCampaign]=3;team.bestLevel[teamCampaign]=1;
    std::ostringstream invalidArc;restored.write(invalidArc);std::istringstream invalidArcData(invalidArc.str());
    assert(!restored.read(invalidArcData));
    team.played=team.wins=1;
    std::ostringstream validArc;restored.write(validArc);std::istringstream validArcData(validArc.str());
    assert(restored.read(validArcData)&&team.reinforcement(teamCampaign+1)&&team.open(teamCampaign+1));
    assert(team.next()==teamCampaign+1);
    team.awards[teamCampaign+1]=1;assert(team.next()==teamCampaign+2);
    team.awards[teamCampaign+2]=1;assert(team.next()==0);
    auto& first=operations.front();g.nav.load(first.map);g.reset(first.mode,first.rules);
    for(auto& bot:g.bots)bot=false;
    g.voyage.start(g,0);
    auto& post=g.beacons[g.relay];
    post.owner=0;post.claim=1;
    g.ticks=Voyage::interval-2;
    g.step();assert(!g.voyage.caches);
    float before=g.team[0].metal;
    g.step();assert(g.voyage.caches==1&&g.team[0].metal>=before+180);
    g.reset(false);assert(!g.voyage.active()&&g.relay<0);
    std::cout<<"Breakwater objectives, awards, cache ticks and local records passed\n";
}
