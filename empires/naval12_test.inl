static void naval12Tests(){
    constexpr int quay=starts[0],bay=quay+1;
    auto channel=[=](){
        World w;
        w.players=w.humans=2;
        for(int s=0;s<2;++s){
            auto& city=w.tiles[w.home(s)];
            city.pop=3;city.owner=s;
        }
        for(int i=bay;i<=bay+7;++i)w.tiles[i].terrain=6;
        w.links[0][1].war=w.links[1][0].war=true;
        w.links[0][1].warStart=w.links[1][0].warStart=1;
        return w;
    };
    auto launch=[](World& w,int at,int side,int type)->Tile&{
        auto& t=w.tiles[at];
        t.ship=side;t.hull=hullMax(type);t.vessel=type;
        sight(w);return t;
    };
    auto next=[](World& w){advance(w);advance(w);assert(!w.active&&w.winner<0);};
    {
        auto w=channel();
        launch(w,bay,0,Galley);
        assert(visible(w,0,bay+3)&&!visible(w,0,bay+4));
        for(int i:nearTiles(bay+2))w.tiles[i].terrain=6;
        assert(!sailCheck(w,bay,bay+2).empty());
        auto& foe=launch(w,bay+1,1,Frigate);
        assert(sail(w,bay,bay+1).empty()&&foe.hull==2);
        w.active=1;
        assert(!sailCheck(w,bay+1,bay).empty());
        auto& distantShip=launch(w,bay+4,0,PatrolBoat);
        assert(sail(w,bay+1,bay+4).empty()&&distantShip.hull==2);
    }
    {
        auto w=channel();
        auto& city=w.tiles[quay];
        city.army=3;city.specialists[Marine-1]=2;city.specialists[Ranger-1]=1;
        city.veteran=2;city.traits=Vanguard|Medics;city.graduates[Marine]=1;
        auto& boat=launch(w,bay,0,Transport);
        assert(!fleetSpecial(w,bay,quay,Worker).empty()&&!boat.sailed);
        assert(fleetSpecial(w,bay,quay).empty());
        assert(!city.army&&!city.veteran&&!city.graduates[Marine]);
        assert(boat.cargo[Marine]==2&&boat.cargo[Ranger]==1&&boat.cargoGrads[Marine]==1);
        assert(!sail(w,bay,bay+1).empty());
        next(w);
        assert(sail(w,bay,bay+3).empty());
        assert(boat.ship<0&&!boat.cargo[Marine]&&w.tiles[bay+3].cargo[Marine]==2);
        next(w);
        int beach=bay+3+Cols;
        auto& land=w.tiles[beach];land.owner=1;land.army=1;
        assert(!fleetSpecial(w,bay+3,beach).empty());
        land.army=0;land.pop=1;
        assert(!fleetSpecial(w,bay+3,beach).empty());
        land.pop=0;
        assert(fleetSpecial(w,bay+3,beach).empty());
        assert(land.owner==0&&land.army==3&&land.guard==2&&land.veteran==2);
        assert(land.traits==(Vanguard|Medics)&&land.graduates[Marine]==1);
        assert(land.movedGrads[Marine]==1&&!deployable(land)&&troops(land,Marine)==2);
        assert(!w.tiles[bay+3].cargo[Ranger]&&!w.tiles[bay+3].cargo[Marine]);
    }
    {
        auto w=channel();
        auto& boat=launch(w,bay,0,Transport);
        auto& gun=launch(w,bay+4,1,Battleship);
        boat.cargo[Gun]=2;boat.cargoRank=2;boat.cargoGrads[Gun]=1;
        w.active=1;
        assert(sail(w,bay+4,bay).empty()&&gun.sailed);
        assert(boat.ship<0&&!boat.cargo[Gun]&&!boat.cargoGrads[Gun]&&!boat.cargoRank);
        gun.sailed=false;
        auto& beach=w.tiles[bay+4+Cols];beach.owner=0;beach.army=2;
        assert(sail(w,bay+4,bay+4+Cols).empty()&&beach.army==1&&beach.owner==0);
    }
    {
        auto w=channel();launch(w,bay,0,Privateer);
        auto& sea=w.tiles[bay+1];sea.owner=1;sea.improvement=Fishery;sea.district=w.home(1);
        w.links[0][1].war=w.links[1][0].war=false;
        assert(!fleetSpecial(w,bay,bay+1).empty()&&!sea.raid);
        w.links[0][1].war=w.links[1][0].war=true;
        assert(fleetSpecial(w,bay,bay+1).empty()&&sea.raid==1);
        next(w);
        assert(!sea.raid&&sea.improvement==Fishery);
        launch(w,bay+2,0,Tender);
        auto& escort=launch(w,bay+3,0,Cruiser);escort.hull=1;escort.aaSpent=true;
        fleetAI(w);
        assert(escort.hull==2&&w.tiles[bay+2].sailed);
        assert(sail(w,bay+3,bay+4).empty()&&w.tiles[bay+4].aaSpent&&!escort.aaSpent);
    }
    {
        auto w=channel();launch(w,bay,0,PatrolBoat);
        auto& sub=launch(w,bay+3,1,Submarine);sub.submerged=true;
        auto empty=w;empty.tiles[bay+3].ship=-1;
        assert(!shipVisible(w,0,bay+3)&&shipVisible(w,1,bay+3));
        assert(sailCheck(w,bay,bay+3)==sailCheck(empty,bay,bay+3));
        assert(sail(w,bay,bay+4).empty());
        assert(!sub.submerged&&sub.ship==1&&w.tiles[bay+2].ship==0&&w.tiles[bay+2].sailed);
        assert(w.tiles[bay+4].ship<0);
        w.active=1;
        assert(sail(w,bay+3,bay+2).empty()&&w.tiles[bay+2].hull==1);
    }
    {
        auto w=channel();launch(w,bay,0,Destroyer);
        auto& sub=launch(w,bay+2,1,Submarine);
        w.active=1;
        assert(fleetSpecial(w,bay+2,bay+2).empty()&&sub.submerged);
        w.active=0;
        assert(shipVisible(w,0,bay+2)&&!sailCheck(w,bay,bay+2).empty());
        assert(sail(w,bay,bay+1).empty());
        next(w);
        assert(sail(w,bay+1,bay+2).empty()&&sub.ship<0&&!sub.submerged);
    }
    {
        auto w=channel();launch(w,bay+1,0,Minelayer);
        for(int i=bay;i<=bay+2;++i){w.tiles[i].owner=0;w.tiles[i].district=quay;}
        auto& mine=w.tiles[bay+2];
        assert(fleetSpecial(w,bay+1,bay+2).empty()&&mine.mine==0&&mine.mineParent==bay+1);
        next(w);
        assert(sail(w,bay+1,bay).empty()&&mine.mineParent==bay);
        auto cleared=w;
        cleared.active=1;launch(cleared,bay+3,1,Destroyer);
        assert(fleetSpecial(cleared,bay+3,bay+2).empty()&&cleared.tiles[bay+2].mine<0);
        auto sunk=w;
        sunk.active=1;launch(sunk,bay+4,1,Battleship);
        assert(sail(sunk,bay+4,bay).empty()&&sunk.tiles[bay+2].mine<0);
        w.active=1;
        launch(w,bay+3,1,PatrolBoat);
        assert(!sailCheck(w,bay+3,bay+1).empty());
        assert(sail(w,bay+3,bay+2).empty()&&mine.ship==1&&mine.hull==2&&mine.mine<0);
    }
    {
        auto w=channel();
        auto& air=w.tiles[quay];
        air.built=buildingBit(Airstrip)|buildingBit(Airbase);
        air.fighters=1;air.planes[TorpedoBomber-Spotter]=1;
        auto& carrier=launch(w,bay,0,Carrier);
        assert(fleetSpecial(w,bay,quay).empty()&&!air.fighters&&!air.planes[TorpedoBomber-Spotter]);
        assert(carrier.deckFighters==1&&carrier.deckTorpedoes==1&&carrier.usedDeckTorpedoes==1);
        assert(!flightReady(carrier,Fighters)&&!sail(w,bay,bay+1).empty());
        next(w);
        assert(flightReady(carrier,Fighters)&&flightReady(carrier,TorpedoBomber));
        const auto& target=launch(w,bay+3,1,Frigate);
        assert(fly(w,bay,bay+3,TorpedoBomber).empty()&&target.hull==1);
        assert(!sail(w,bay,bay+1).empty()&&flightReady(carrier,Fighters));
    }
}
