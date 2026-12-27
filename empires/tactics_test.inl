// Included by test.cpp. Exercise the same public orders used by the client.
static void tacticsChecks(){
    World base;
    start(base,51703,0,2,2,false,1);
    for(int side:{0,1})trainOfficers(base,side,9);
    const int capitalHex=base.home(0),source=capitalHex+5;
    auto force=[&](int kind,int n){
        World w=base;
        w.ap=0; // A special is a unit action even with no civic orders left.
        auto& unit=w.tiles[source];
        unit={};unit.owner=0;unit.seen=17;unit.army=n;
        if(kind>Infantry)unit.specialists[kind-1]=n;
        for(int i:nearTiles(source)){w.tiles[i]={};w.tiles[i].seen=17;}
        w.tiles[source+1].owner=0;
        assert(check(w,March,source,source+1,kind).empty());
        return w;
    };
    auto use=[&](World& w,int kind,int target){
        auto& unit=w.tiles[source];
        int ap=w.ap,n=troops(unit,kind);
        assert(check(w,Special,source,target,kind).empty());
        assert(act(w,Special,source,target,kind).empty());
        assert(w.ap==ap&&troops(unit,kind)==n&&unit.moved[kind]==n&&!unit.held[kind]);
        assert(!deployable(unit,kind)&&!readyCount(unit,kind));
        assert(!check(w,Special,source,target,kind).empty()&&!act(w,Special,source,target,kind).empty());
        assert(!act(w,March,source,source+1,kind).empty()&&w.ap==ap);
    };
    for(int n:{3,7}){
        auto w=force(Infantry,n);
        auto& unit=w.tiles[source];
        ++unit.army;unit.specialists[Scout-1]=1;
        unit.moved[Infantry]=1;unit.held[Infantry]=1;
        use(w,Infantry,source);
        assert(unit.guard==std::min(10,2*(n-1))&&readyCount(unit,Scout)==1);
        advance(w);
        assert(w.active==1&&unit.guard>0);
        auto unguarded=w;
        unguarded.tiles[source].guard=0;
        int attacker=source-1;
        w.tiles[attacker].owner=unguarded.tiles[attacker].owner=1;
        w.tiles[attacker].army=unguarded.tiles[attacker].army=5;
        assert(forecast(w,attacker,source).defense>forecast(unguarded,attacker,source).defense);
        advance(w);
        assert(w.active==0&&!unit.guard&&readyCount(unit,Infantry)==n);
    }
    {
        auto w=force(Scout,2);
        int edge=source+5,beyond=source+6;
        w.tiles[edge].seen=w.tiles[beyond].seen=0;
        assert(holdPosition(w,source,Scout));
        use(w,Scout,source);
        assert(visible(w,0,edge)&&!visible(w,0,beyond));
        advance(w);
        assert(!visible(w,0,edge));
    }
    for(int terrain:{0,1,4}){
        int n=terrain==0?2:4;
        auto w=force(Ranger,n);
        w.tiles[source].terrain=terrain;
        auto& closest=w.tiles[source+2];
        closest={};closest.owner=0;closest.pop=3;closest.food=1;
        int original=w.tiles[capitalHex].food;
        use(w,Ranger,source);
        assert(closest.food==1+std::min(6,n*2)&&w.tiles[capitalHex].food==original);
    }
    {
        auto w=force(Ranger,2);
        w.tiles[source].terrain=2;
        assert(!act(w,Special,source,source,Ranger).empty()&&readyCount(w.tiles[source],Ranger)==2);
    }
    for(int n:{2,4}){
        auto w=force(Tank,n);
        auto& front=w.tiles[source+1];front.army=4;
        auto& rear=w.tiles[source-1];rear.owner=0;rear.army=2;
        auto& foe=w.tiles[source+Cols];foe.owner=1;foe.army=3;
        auto& distant=w.tiles[source+2];distant={};distant.owner=0;distant.army=1;
        use(w,Tank,source);
        assert(front.guard==std::min(10,3*n)&&rear.guard==front.guard);
        assert(!foe.guard&&!distant.guard);
        advance(w);assert(front.guard&&rear.guard);
        advance(w);assert(!front.guard&&!rear.guard);
    }
    for(int defenders:{2,7}){
        auto w=force(Gun,3);
        int target=source+2;
        auto& foe=w.tiles[target];foe={};foe.owner=1;foe.army=defenders;
        assert(!act(w,Special,source,target,Gun).empty()); // Hidden.
        foe.seen=17;w.links[0][1].peace=w.links[1][0].peace=3;
        assert(!act(w,Special,source,target,Gun).empty());
        w.links[0][1].peace=w.links[1][0].peace=0;
        w.links[0][1].war=w.links[1][0].war=true;
        w.tiles[source+4]=foe;
        assert(!act(w,Special,source,source+4,Gun).empty());
        assert(foe.army==defenders&&readyCount(w.tiles[source],Gun)==3);
        use(w,Gun,target);
        assert(foe.owner==1&&foe.army==std::max(1,defenders-3));
    }
    {
        // Both ports are coastal. The only land link runs through the center.
        auto w=base;
        int dest=capitalHex+4,gap=capitalHex+2;
        for(int i=capitalHex+1;i<=dest;++i){w.tiles[i]={};w.tiles[i].owner=0;}
        auto& a=w.tiles[capitalHex];auto& b=w.tiles[dest];
        a.terrain=b.terrain=4;b.pop=3;a.food=12;b.food=1;
        auto denied=[&]{
            int before=a.food,after=b.food,ap=w.ap;
            assert(!check(w,SendFood,capitalHex,dest).empty()&&!act(w,SendFood,capitalHex,dest).empty());
            assert(a.food==before&&b.food==after&&w.ap==ap);
        };
        auto ship=[&]{
            int before=a.food,after=b.food,ap=w.ap;
            assert(check(w,SendFood,capitalHex,dest).empty()&&act(w,SendFood,capitalHex,dest).empty());
            assert(a.food==before-5&&b.food==after+5&&w.ap==ap-1);
        };
        w.ap=0;denied();w.ap=4;
        b.owner=1;denied();b.owner=0;
        ship();
        w.tiles[gap].owner=-1;denied();
        a.built|=1<<Harbor;b.built|=1<<Harbor;denied();
        w.civ[0].tech|=1<<Sailing;b.damage=2;denied();
        b.damage=0;ship();
        assert(a.food==2&&b.food==11);denied();
    }
}
