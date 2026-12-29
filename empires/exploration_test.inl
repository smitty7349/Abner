// Included by test.cpp. Exercise automatic movement through campaign orders.
static void explorationTests(){
    auto known=[](const World& w){
        int count=0;
        for(const auto& t:w.tiles)count+=t.seen&1;
        return count;
    };
    {
        auto w=opening();
        w.ap=0;
        auto& city=w.tiles[home];
        assert(toggleExplore(w,other,Scout).destination<0&&!w.tiles[other].exploring);
        assert(toggleExplore(w,home,Worker).destination<0&&!city.exploring);
        int before=known(w),area=land(w,0);
        int dst=toggleExplore(w,home,Scout).destination;
        assert(w.inside(dst)&&dst!=home&&distance(home,dst)<=7);
        const auto& scout=w.tiles[dst];
        assert(scout.exploring==(1<<Scout)&&scout.moved[Scout]==1&&!deployable(scout,Scout));
        assert(!city.exploring&&city.army==2&&readyCount(city)==2&&readyCount(city,Worker)==2);
        assert(known(w)>before&&land(w,0)==area&&!w.ap);
        // Cancelling and reissuing after a move can only schedule the next turn.
        assert(toggleExplore(w,dst,Scout).destination==-1&&!scout.exploring);
        assert(toggleExplore(w,dst,Scout).destination==-1&&scout.exploring==(1<<Scout));
        assert(!deployable(scout,Scout));
    }

    // Follow long expeditions on fixed fronts. A remembered border must not
    // draw the party back into an identical position with no discoveries.
    for(int seed:{1,5,12})for(int kind:{int(Scout),-1}){
        World chart;
        start(chart,seed,seed%3,2,2,false,1,seed%3);
        int at=chart.home(0);
        std::array<int,N> progress{};
        for(int j=0;j<80;++j){
            auto& party=chart.tiles[at];
            if(j){
                party.moved={};
                toggleExplore(chart,at,kind); // Stop to issue the next step on the frozen map.
            }
            int next=toggleExplore(chart,at,kind).destination;
            if(next<0)break;
            at=next;
            int seen=known(chart);
            assert(progress[at]<seen&&!chart.links[0][1].war&&land(chart,0)==7);
            progress[at]=seen;
            if(!chart.tiles[at].exploring)break;
        }
    }

    // A single eastbound land route, with only the distant end still unknown.
    World lane;
    lane.players=lane.humans=2;
    for(int i=0;i<N;++i)if(lane.inside(i)){lane.tiles[i].terrain=6;lane.tiles[i].seen=1;}
    for(int i=home+1;lane.inside(i);++i)lane.tiles[i]={};
    for(int s:{0,1}){
        auto& city=lane.tiles[lane.home(s)];
        city={};city.owner=s;city.pop=2;city.army=3;city.specialists={1,1,0,0};city.workers=1;
    }
    sight(lane);
    for(int defenders:{0,1}){
        auto w=lane;
        auto& barrier=w.tiles[home+1];barrier.owner=1;barrier.army=defenders;
        assert(toggleExplore(w,home,-1).destination==-1);
        assert(!w.tiles[home].exploring&&readyCount(w.tiles[home])==3);
        assert(!w.links[0][1].war&&barrier.owner==1&&barrier.army==defenders);
        w.links[0][1].trade=w.links[1][0].trade=w.links[0][1].open=w.links[1][0].open=10;
        int destination=toggleExplore(w,home,-1).destination;
        assert(defenders?destination==-1:destination>home+1);
        assert(!w.links[0][1].war&&barrier.owner==1&&barrier.army==defenders);
    }
    auto w=lane;
    constexpr int group=(1<<Infantry)|(1<<Scout)|(1<<Ranger);
    int first=toggleExplore(w,home,-1).destination;
    assert(first>home&&first<=home+4&&!w.tiles[home].army&&w.tiles[home].workers==1);
    const auto& column=w.tiles[first];
    assert(column.army==3&&column.camp==0&&column.owner<0&&column.exploring==group);
    assert(!deployable(column)&&!readyCount(column));
    // An unseen garrison cannot change the route. Once spotted, it blocks
    // progress without opening a war or sending the party through its lines.
    auto hidden=lane;
    auto& guard=hidden.tiles[home+4];guard.owner=1;guard.army=2;
    sight(hidden);
    assert(!visible(hidden,0,home+4)&&toggleExplore(hidden,home,-1).destination==first);
    assert(visible(hidden,0,home+4));
    advance(hidden);advance(hidden);advance(hidden);
    assert(!hidden.links[0][1].war&&guard.army==2&&guard.owner==1&&!hidden.tiles[first].exploring);

    int before=known(w);
    advance(w);advance(w);
    assert(w.active==0&&known(w)==before&&deployable(column)==3&&!readyCount(column));

    auto manual=w;
    order(manual,March,first,home);
    assert(!manual.tiles[first].exploring&&!manual.tiles[home].exploring);
    auto dugIn=w;
    assert(fortifyGroup(dugIn,first,-1));
    advance(dugIn);
    assert(dugIn.tiles[first].army==3&&dugIn.tiles[first].fortified==group&&!dugIn.tiles[first].exploring);
    auto done=w;
    for(int i=0;i<N;++i)if(done.inside(i))done.tiles[i].seen|=1;
    advance(done);advance(done);
    assert(!done.tiles[first].exploring&&readyCount(done.tiles[first])==3);
    assert(toggleExplore(done,first,-1).destination==-1&&!done.tiles[first].exploring);

    // A later destination in the same scan must not move a second time.
    advance(w);
    int next=-1;
    for(int i=0;i<N;++i)if(w.tiles[i].exploring){assert(next<0);next=i;}
    assert(next>first&&next<=first+4&&known(w)>before);
    assert(w.tiles[next].army==3&&w.tiles[next].exploring==group&&land(w,0)==1);
}
