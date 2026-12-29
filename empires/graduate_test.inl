static void graduateTests(){
    using Counts=std::array<int,Worker>;
    const Counts none{},trained{2,1};
    const int field=home+1;
    auto w=opening();
    w.civ[0].tech|=1<<Writing;w.civ[0].money=800;
    auto& city=w.tiles[home];
    city.built|=buildingBit(Barracks)|buildingBit(Garrison);
    for(int p:{WarCollege,Army,Scouts})assert(enqueue(w,home,p).empty());
    order(w,Rush,home);
    assert(armyLimit(w,0)==6&&city.army==3&&city.graduates==none);
    {
        // The nationwide cap also applies elsewhere, but training is local.
        auto local=w;
        const int second=home+4;
        auto& post=local.tiles[second];post={};post.owner=0;post.pop=2;
        order(local,Build,second,Army);order(local,Rush,second);
        order(local,Muster,home);
        assert(post.army==2&&post.graduates==none);
        const Counts mustered{2};
        assert(local.tiles[home].army==5&&local.tiles[home].graduates==mustered);
    }
    order(w,Rush,home);
    city.works=workCost(w,Scouts)-1;
    advance(w);advance(w);
    assert(city.army==6&&city.graduates==trained&&city.movedGrads==none);
    assert(troops(city,Infantry)==3&&troops(city,Scout)==2);
    {
        // Add flat points after technology, veteran, doctrine and terrain bonuses.
        auto veteran=w;
        trainOfficers(veteran);
        auto& force=veteran.tiles[home];
        force.veteran=2;force.traits=Vanguard|Bulwark;force.terrain=2;
        auto ordinary=force;ordinary.graduates={};
        assert(fieldAttack(veteran,force)==fieldAttack(veteran,ordinary)+3);
        assert(fieldDefense(veteran,force)==fieldDefense(veteran,ordinary)+3);
        assert(positionDefense(veteran,force)==positionDefense(veteran,ordinary)+3);
    }
    {
        auto march=w;
        auto& base=march.tiles[home];auto& line=march.tiles[field];
        auto preview=reinforcement(march,home,field,Infantry,MarchOne);
        assert(preview.graduates[Infantry]==1&&line.graduates==none&&base.graduates==trained);
        assert(act(march,MarchOne,home,field,Infantry).empty());
        assert(line.graduates==preview.graduates&&line.movedGrads==line.graduates);
        assert(base.graduates[Infantry]==1&&readyCount(line,Infantry)==1);
        // Only the original guard is free to attack or march back this turn.
        auto& target=march.tiles[field+1];target={};target.owner=1;target.army=1;target.seen=17;
        assert(forecast(march,field,field+1,Infantry).attack==unitAttack[Infantry]+1);
        assert(act(march,MarchOne,field,home,Infantry).empty());
        assert(line.army==1&&line.graduates[Infantry]==1&&base.movedGrads==none);
        for(int k:{Infantry,Scout})assert(act(march,MarchOne,home,field,k).empty());
        assert(line.army==3&&line.graduates==trained&&line.movedGrads==trained);
        assert(!deployable(line)&&base.graduates==none);
        advance(march);
        assert(line.graduates==trained&&line.movedGrads==none);
        advance(march);
        order(march,Rally,home);
        const Counts rallied{1,1},guard{1};
        assert(base.army==6&&base.graduates==rallied&&base.movedGrads==rallied);
        assert(line.army==1&&line.graduates==guard&&line.movedGrads==none);
        trainOfficers(march,0,9); // Steel opens space for the remaining guard.
        auto group=gather(march,home,{field,field},Infantry,false);
        assert(group.stack.graduates==trained&&line.graduates==guard);
        assert(gather(march,home,{field,field},Infantry,true).moved==1);
        assert(base.graduates==trained&&base.movedGrads==trained&&line.graduates==none);
    }
    // Attack with infantry only. Each side retains graduates before regulars
    // of the same kind, and a captured tile loses its old defenders' bonuses.
    trainOfficers(w,1,6);
    auto& enemy=w.tiles[field];
    enemy.owner=1;enemy.district=other;enemy.army=4;enemy.specialists={0,2};
    enemy.graduates={1,0,2};
    auto fight=forecast(w,home,field,Infantry);
    auto ordinary=w;
    ordinary.tiles[home].graduates={};ordinary.tiles[field].graduates={};
    auto plain=forecast(ordinary,home,field,Infantry);
    assert(fight.attack==plain.attack+2&&fight.defense==plain.defense+3);
    auto win=w;
    battleResult(win,fight,true,67,100);
    const Counts survivors{2},scout{0,1};
    assert(win.tiles[home].graduates==scout&&win.tiles[field].owner==0);
    assert(win.tiles[field].army==2&&win.tiles[field].graduates==survivors);
    assert(win.tiles[field].movedGrads==survivors);
    battleResult(w,fight,false,34,50);
    const Counts retreat{1,1},spent{1},defenders{1,0,1};
    assert(city.army==4&&city.graduates==retreat&&city.movedGrads==spent);
    assert(enemy.army==2&&enemy.graduates==defenders&&enemy.movedGrads==none);
}
