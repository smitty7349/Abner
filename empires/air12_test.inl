// Air operations on both sides of a front. All contacts in these fixtures
// are revealed by normal sight unless a test explicitly changes visibility.
static void air12Tests(){
    constexpr int target=home+3;
    constexpr auto strip=buildingBit(Airstrip),field=strip|buildingBit(Airbase);
    constexpr auto command=field|buildingBit(AirCommand);
    World setup;
    setup.players=setup.humans=2;
    setup.links[0][1].war=setup.links[1][0].war=true;
    setup.links[0][1].warStart=setup.links[1][0].warStart=1;
    setup.tiles[home].owner=0;setup.tiles[home].pop=2;setup.tiles[home].built=field;
    setup.tiles[other].owner=1;setup.tiles[other].pop=2;
    sight(setup);
    auto deploy=[](Tile& t,int p){++t.planes[p-Spotter];};
    {
        auto w=setup;
        auto& base=w.tiles[home];base.built=strip;deploy(base,Spotter);
        assert(flightReady(base,Spotter)&&flightRange(base,Spotter)==6);
        assert(!visible(w,0,home+6)&&!flightCheck(w,home,home+7,Spotter).empty());
        assert(fly(w,home,home+6,Spotter).empty());
        assert(visible(w,0,home+8)&&!visible(w,0,home+9)&&!flightReady(base,Spotter));
        sight(w);
        assert(visible(w,0,home+6));
        advance(w);
        assert(!visible(w,0,home+6)&&(w.tiles[home+6].seen&1));
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,Airlift);
        base.army=5;base.specialists[Tank-1]=base.specialists[Rifle-1]=1;
        base.graduates[Rifle]=1;base.moved[Infantry]=1;
        auto& city=w.tiles[target];city.pop=2;city.owner=0;city.built=strip;
        city.army=3;
        assert(!fly(w,home,target,Airlift).empty());
        city.army=0;city.damage=1;
        assert(!fly(w,home,target,Airlift).empty());
        city.damage=0;
        assert(fly(w,home,target,Airlift).empty());
        assert(base.army==2&&troops(base,Tank)==1&&troops(base,Infantry)==1);
        assert(city.army==3&&city.graduates[Rifle]==1&&city.movedGrads[Rifle]==1&&!deployable(city));
        assert(!flightReady(base,Airlift)&&base.planes[Airlift-Spotter]==1);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,Airlift);
        base.army=2;base.specialists[Airborne-1]=1;base.veteran=1;base.traits=Vanguard;
        auto& zone=w.tiles[target];zone.workers=1;zone.owner=1;
        assert(!fly(w,home,target,Airlift).empty());
        zone.workers=0;w.links[0][1].war=false;
        assert(!fly(w,home,target,Airlift).empty());
        w.links[0][1].war=true;
        auto neutral=w;neutral.tiles[target].owner=-1;
        assert(fly(neutral,home,target,Airlift).empty()&&neutral.tiles[target].camp==0&&neutral.tiles[target].owner<0);
        assert(fly(w,home,target,Airlift).empty());
        assert(zone.owner==0&&zone.army==1&&troops(zone,Airborne)&&!deployable(zone));
        assert(zone.veteran==1&&zone.traits==Vanguard&&base.army==1);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,Airlift);base.army=2;
        auto& city=w.tiles[home+7];city.owner=0;city.pop=1;city.built=strip;
        auto& gun=w.tiles[target];gun.army=1;gun.owner=1;gun.specialists[Flak-1]=1;
        sight(w);
        assert(fly(w,home,home+7,Airlift).empty()&&gun.aaSpent);
        assert(!city.army&&base.army==2&&!flightReady(base,Airlift));
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,Gunship);deploy(base,Electronic);base.built=command;
        auto& army=w.tiles[target];army.owner=1;army.army=3;army.specialists[Tank-1]=1;
        army.graduates[Tank]=1;army.fortified=1<<Tank;
        auto& gun=w.tiles[target+3];gun.owner=1;gun.army=1;gun.specialists[Flak-1]=1;gun.radarBoost=2;
        assert(!visible(w,0,target+3));
        assert(!flightCheck(w,home,target+3,Electronic).empty());
        auto covered=w;
        assert(fly(covered,home,target,Gunship).empty()&&covered.tiles[target+3].aaSpent);
        assert(covered.tiles[target].army==3);
        gun.seen=17;
        assert(fly(w,home,target+3,Electronic).empty()&&gun.jammed);
        assert(fly(w,home,target,Gunship).empty()&&!gun.aaSpent);
        assert(army.army==2&&!troops(army,Tank)&&!army.graduates[Tank]&&!army.fortified);
        advance(w);assert(!gun.jammed);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,Electronic);base.built=command;base.fighters=1;
        auto& guard=w.tiles[target+5];guard.owner=1;guard.pop=1;guard.built=command;deploy(guard,Interceptor);
        auto& army=w.tiles[target];army.owner=1;army.army=3;army.specialists[Flak-1]=1;
        assert(!fly(w,home,target,Interceptor).empty());
        assert(flightRange(guard,Interceptor)==8);
        assert(fly(w,home,target,Electronic).empty()&&!army.jammed&&!army.aaSpent);
        assert(flown(guard,Interceptor)==1&&!flightReady(guard,Interceptor));
        assert(fly(w,home,target,Fighters).empty()&&army.army==3&&army.aaSpent);
        advance(w);assert(flightReady(guard,Interceptor)&&!army.aaSpent);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];base.bombers=1;
        auto& army=w.tiles[target];army.owner=1;army.army=3;army.specialists[Flak-1]=1;
        auto& flank=w.tiles[target-1];flank.owner=1;flank.army=3;
        assert(fly(w,home,target,Bombers).empty());
        assert(army.aaSpent&&army.army==3&&flank.army==2);
    }
    {
        auto w=setup;
        auto& deck=w.tiles[home+1];deck.terrain=6;deck.ship=0;deck.hull=5;deck.vessel=Carrier;
        deck.deckTorpedoes=deck.deckFighters=1;
        auto& enemy=w.tiles[target];enemy.ship=1;enemy.terrain=6;enemy.hull=3;enemy.vessel=Cruiser;
        assert(!flightReady(deck,Bombers)&&flightReady(deck,TorpedoBomber));
        assert(fly(w,home+1,target,Fighters).empty()&&enemy.hull==3&&enemy.aaSpent);
        assert(!sailCheck(w,home+1,target).empty());
        assert(fly(w,home+1,target,TorpedoBomber).empty()&&enemy.hull==1);
        assert(deck.usedDeckTorpedoes==1&&deck.usedDeckFighters==1);
        assert(!flightReady(deck,TorpedoBomber)&&!flightReady(deck,Fighters));
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,TorpedoBomber);
        auto& sub=w.tiles[target];sub.ship=1;sub.terrain=6;sub.vessel=Submarine;sub.hull=2;sub.submerged=true;
        auto empty=w;empty.tiles[target].ship=-1;
        assert(!flightCheck(w,home,target,TorpedoBomber).empty());
        assert(flightCheck(w,home,target,TorpedoBomber)==flightCheck(empty,home,target,TorpedoBomber));
        airAI(w);assert(flightReady(base,TorpedoBomber)&&sub.hull==2);
        sub.submerged=false;
        airAI(w);assert(!flightReady(base,TorpedoBomber)&&sub.ship<0&&!sub.hull);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];base.built=command;deploy(base,Electronic);deploy(base,Gunship);
        auto& enemy=w.tiles[target];enemy.army=3;enemy.owner=1;
        enemy.specialists[Flak-1]=enemy.specialists[Walker-1]=1;
        airAI(w);
        assert(enemy.jammed&&!enemy.aaSpent&&!troops(enemy,Walker)&&enemy.army==2);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];deploy(base,Airlift);base.army=3;
        auto& frontier=w.tiles[target];frontier.pop=1;frontier.owner=0;frontier.built=strip;frontier.army=2;
        auto& rival=w.tiles[target+1];rival.owner=1;rival.army=3;
        sight(w);
        airAI(w);
        assert(frontier.army==3&&base.army==2&&frontier.moved[Infantry]==1);
    }
    {
        auto w=setup;
        auto& base=w.tiles[home];base.built=command;deploy(base,Electronic);deploy(base,TorpedoBomber);
        auto& ship=w.tiles[target];ship.terrain=6;ship.ship=1;ship.vessel=Cruiser;ship.hull=3;
        airAI(w);
        assert(ship.jammed&&!ship.aaSpent&&ship.hull==1);
    }
}
