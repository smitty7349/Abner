static void sortieTests(){
    World w;
    w.players=w.humans=2;w.ap=0;
    const int target=home+3;
    const auto airfield=buildingBit(Airstrip)|buildingBit(Airbase);
    auto& base=w.tiles[home];base.owner=0;base.pop=2;base.fighters=base.bombers=1;
    w.tiles[other].owner=1;w.tiles[other].pop=2;
    auto& army=w.tiles[target];army.owner=1;army.army=3;army.graduates[Infantry]=1;
    sight(w);
    auto refused=[](World& game,int to,int project){
        const auto before=game.tiles[home];
        auto why=flightCheck(game,home,to,project);
        assert(!why.empty()&&fly(game,home,to,project)==why);
        assert(game.tiles[home].fightersUsed==before.fightersUsed&&game.tiles[home].bombersUsed==before.bombersUsed);
    };
    base.built=airfield;
    refused(w,target,Fighters);refused(w,target,Bombers);
    airAI(w);
    assert(!w.links[0][1].war&&!base.fightersUsed&&!base.bombersUsed&&army.army==3);
    w.links[0][1].war=w.links[1][0].war=true;
    base.built=buildingBit(Airstrip);refused(w,target,Bombers);
    base.built=airfield;base.damage=1;refused(w,target,Fighters);base.damage=0;
    refused(w,target,Workers);refused(w,-1,Bombers);
    assert(!flightCheck(w,other,target,Fighters).empty());
    {
        auto range=w;
        auto& field=range.tiles[home];
        for(int d=5;d<=10;++d){
            auto& t=range.tiles[home+d];t.owner=1;t.army=2;t.seen=17;
        }
        for(int bonus:{0,2}){
            if(bonus)field.built|=buildingBit(AirCommand);
            for(int p:{Fighters,Bombers}){
                int radius=(p==Fighters?5:7)+bonus;
                assert(flightRange(field,p)==radius&&flightCheck(range,home,home+radius,p).empty());
                refused(range,home+radius+1,p);
            }
        }
    }
    {
        auto fog=w;
        fog.tiles[target].seen=1;
        refused(fog,target,Fighters);refused(fog,target,Bombers);
        auto unknown=flightCheck(fog,home,target,Bombers);
        airAI(fog);
        assert(!fog.tiles[home].bombersUsed&&!fog.tiles[home].fightersUsed&&fog.tiles[target].army==3);
        fog.tiles[target].army=0;
        assert(flightCheck(fog,home,target,Bombers)==unknown);
    }
    {
        auto raid=w;
        raid.players=raid.humans=3;
        auto ring=nearTiles(target);
        auto& ship=raid.tiles[ring[0]];ship.terrain=6;ship.ship=1;ship.hull=1;
        auto& ally=raid.tiles[ring[1]];ally.owner=0;ally.army=2;
        auto& peace=raid.tiles[ring[2]];peace.owner=2;peace.army=2;
        auto& hidden=raid.tiles[ring[3]];hidden.owner=1;hidden.army=2;
        auto& sentry=raid.tiles[ring[4]];sentry.owner=1;sentry.army=1;
        auto& escort=raid.tiles[ring[5]];escort.terrain=6;escort.ship=0;escort.hull=2;
        for(int i:ring)raid.tiles[i].seen=17;
        hidden.seen=1;
        assert(fly(raid,home,target,Bombers).empty());
        assert(raid.tiles[target].army==2&&ship.ship<0&&!ship.hull&&hidden.army==2);
        assert(ally.army==2&&peace.army==2&&sentry.army==1&&escort.hull==2);
        assert(!raid.links[0][2].war&&raid.tiles[home].bombersUsed==1);
        refused(raid,target,Bombers);
    }
    {
        auto intercept=w;
        auto& command=intercept.tiles[home];command.built|=buildingBit(AirCommand);command.bombers=2;
        auto& guard=intercept.tiles[target+3];guard.owner=1;guard.pop=2;guard.built=airfield;guard.fighters=1;
        sight(intercept);guard.seen&=~0x110;
        assert(!visible(intercept,0,target+3)&&flightCheck(intercept,home,target,Bombers).empty());
        auto distant=intercept;
        distant.tiles[target+4]=guard;distant.tiles[target+3]={};sight(distant);
        assert(fly(distant,home,target,Bombers).empty()&&distant.tiles[target].army==2);
        assert(!distant.tiles[target+4].intercepted);
        assert(fly(intercept,home,target,Bombers).empty()&&guard.intercepted&&!guard.fightersUsed);
        assert(intercept.tiles[target].army==3&&command.bombersUsed==1&&command.bombers==2);
        assert(fly(intercept,home,target,Bombers).empty()&&intercept.tiles[target].army==2);
        refused(intercept,target,Bombers);
        advance(intercept);
        assert(!guard.intercepted&&!guard.fightersUsed&&!command.bombersUsed);
        advance(intercept);
        assert(fly(intercept,home,target,Bombers).empty()&&guard.intercepted&&intercept.tiles[target].army==2);
    }
    {
        auto ai=w;
        auto& ship=ai.tiles[target-1];ship.terrain=6;ship.ship=1;ship.hull=2;
        sight(ai);airAI(ai);
        assert(ship.ship<0&&!ship.hull&&ai.tiles[target].army==2);
        assert(ai.tiles[home].bombersUsed==1&&ai.tiles[home].fightersUsed==1);
        airAI(ai);assert(ai.tiles[target].army==2);
    }
    int money=w.civ[0].money;
    assert(fly(w,home,target,Fighters).empty()&&army.army==2);
    assert(base.fighters==1&&base.fightersUsed==1&&!base.bombersUsed&&!w.ap&&w.civ[0].money==money);
    refused(w,target,Fighters);
    advance(w);advance(w);
    assert(!base.fightersUsed&&fly(w,home,target,Fighters).empty());
    assert(army.army==1&&army.graduates[Infantry]==1&&army.owner==1);
    refused(w,target,Bombers);
}
