static void rangedTests(){
    const int from=home+3,nearby=from+2;
    auto w=opening(4,true);
    trainOfficers(w,0,6);
    auto& force=w.tiles[from];
    force={};force.owner=0;force.terrain=2;force.army=6;
    force.specialists={0,3,0,3};force.graduates[Ranger]=1;
    for(int d=2;d<=6;++d){
        auto& foe=w.tiles[from+d];
        foe={};foe.owner=2;foe.army=5;foe.seen=17;
    }
    auto refuse=[&](World& game,int to,int kind){
        const auto before=game.tiles[to];
        const auto moved=game.tiles[from].moved;
        auto why=check(game,Special,from,to,kind);
        assert(!why.empty()&&act(game,Special,from,to,kind)==why);
        assert(game.tiles[from].moved==moved&&game.tiles[to].army==before.army&&game.tiles[to].hull==before.hull);
        return why;
    };
    for(int k:{Ranger,Gun})refuse(w,nearby,k);
    assert(!w.links[0][2].war);
    order(w,DeclareWar,2);
    w.ap=0;
    assert(!fireRange(w,0,Scout)&&fireRange(w,0,Ranger)==2);
    {
        auto fog=w;
        auto& target=fog.tiles[nearby];
        target.seen=1;
        for(int k:{Ranger,Gun}){
            target.owner=2;target.army=5;
            auto hidden=refuse(fog,nearby,k);
            target.owner=-1;target.army=0;
            assert(refuse(fog,nearby,k)==hidden);
        }
        target.army=3;target.seen=17;
        for(int owner:{0,1,3}){
            target.owner=owner;
            for(int k:{Ranger,Gun})refuse(fog,nearby,k);
        }
        target.owner=-1;target.camp=3; // Neutral land, peaceful army.
        refuse(fog,nearby,Gun);
    }
    {
        auto volley=w;
        auto& archers=volley.tiles[from];
        refuse(volley,from,Ranger); // Highlands forbid forage but permit shots.
        refuse(volley,from+3,Ranger);
        assert(act(volley,Special,from,nearby,Ranger).empty());
        assert(volley.tiles[nearby].army==3&&volley.tiles[nearby].owner==2);
        assert(!volley.ap&&archers.army==6&&archers.movedGrads[Ranger]==1);
        assert(!deployable(archers,Ranger)&&readyCount(archers,Gun)==3);
        refuse(volley,nearby,Ranger);
        assert(volley.links[0][2].opinion<w.links[0][2].opinion);
    }
    w.civ[0].tech|=(1<<Tools)|(1<<Steel);
    assert(fireRange(w,0,Ranger)==3);
    {
        auto volley=w;
        volley.tiles[from].moved[Ranger]=1; // Only two archers can shoot.
        assert(act(volley,Special,from,from+3,Ranger).empty());
        assert(volley.tiles[from+3].army==4);
    }
    for(int range:{3,4,5}){
        auto guns=w;
        if(range==4)guns.civ[0].tech|=1<<Engines;
        if(range==5)guns.civ[0].tech|=(1<<Electricity)|(1<<Computing);
        assert(fireRange(guns,0,Gun)==range);
        refuse(guns,from+range+1,Gun);
        auto& post=guns.tiles[from+range];
        post.pop=2;post.ready=Scout;post.specialists[Scout-1]=1;
        assert(act(guns,Special,from,from+range,Gun).empty());
        assert(post.army==2&&post.ready<0&&post.owner==2&&post.pop==2);
        assert(guns.tiles[from].army==6&&!deployable(guns.tiles[from],Gun));
    }
    for(int hull:{1,3}){
        auto coast=w;
        auto& bay=coast.tiles[nearby];
        bay={};bay.owner=0;bay.district=home;bay.terrain=6;bay.improvement=Fishery;
        bay.ship=2;bay.hull=hull;bay.seen=1;
        refuse(coast,nearby,Gun);
        bay.seen=17;bay.ship=3;
        refuse(coast,nearby,Gun);
        bay.ship=2;
        refuse(coast,nearby,Ranger);
        assert(act(coast,Special,from,nearby,Gun).empty());
        assert(bay.hull==hull-1&&bay.ship==(hull==1?-1:2));
        assert(bay.owner==0&&bay.improvement==Fishery&&coast.tiles[from].army==6);
    }
    // Tile zero is a real target. Independent troops need no declaration.
    auto& source=w.tiles[1];source=force;source.terrain=0;
    auto& independent=w.tiles[0];independent={};independent.army=2;independent.seen=17;
    assert(act(w,Special,1,0,Ranger).empty());
    assert(independent.army==1&&independent.owner<0&&source.army==6);
    assert(!act(w,Special,1,0,Gun).empty()&&deployable(source,Gun)==3);
}
