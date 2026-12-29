#pragma once

static void checkRareEarths(){
    Game g;
    for(int layout:{0,1,2})for(int i=0;i<mapCount;++i){
        if(layout&&!battlefields[i].frontier)continue;
        g.nav.load(MapId(i),314159,layout!=0);g.lineup(layout==2?6:2);
        bool wide=g.nav.frontier();
        g.reset(wide?MatchMode::Frontier:MatchMode::Classic,layout?colossalDefaults:defaultMatches()[wide?5:0]);
        const int seats=int(g.seams.size())/g.seamsPerSide;
        assert(int(g.rareSeams.size())==(layout?16:wide?8:g.nav.id==MapId::Sound?2:4));
        for(int s=0;s<seats;++s)for(int j=0;j<3;++j)assert(!g.rareDeposit(g.seams[s*g.seamsPerSide+j]));
        auto& worker=g.add(0,Engineer,g.nav.home(0));
        for(V p:g.rareSeams){
            V exact=p;
            assert(g.checkSite(worker,Mine,p).empty()&&sq(p-exact)==0);
            assert(g.rareDeposit(p)&&std::count_if(g.rareSeams.begin(),g.rareSeams.end(),
                [&](V v){return sq(p-v)<.01f;})==1);
        }
    }

    g.nav.load(MapId::Sound);g.lineup(0);g.stationary=true;g.reset(false);
    g.bots[0]=g.bots[1]=false;
    auto& t=g.team[0];
    assert(!t.rareEarths&&!g.rareSources(0));
    auto& worker=g.add(0,Engineer,g.rareSeams[0]);
    V p=g.rareSeams[0];
    float bank=t.metal;
    assert(g.place(worker,Mine,p,true).empty()&&t.metal==bank-spec[Mine].cost);
    g.economy();assert(!g.rareSources(0));
    run(g,25);
    auto* mine=g.find(0,Mine);
    assert(mine&&g.rareSources(0)==1&&t.rareTicks>0);
    float income=t.income;
    mine->disabledUntil=g.ticks+5;
    int before=t.rareTicks;g.step();
    assert(!g.rareSources(0)&&t.rareTicks==before&&t.income<income);
    mine->disabledUntil=0;t.rareTicks=0;
    for(int i=1;i<rareInterval;++i)g.step();
    assert(!t.rareEarths&&t.income==income);
    g.step();assert(t.rareEarths==1&&!t.rareTicks&&!g.team[1].rareEarths);
    auto& second=g.add(0,Mine,g.rareSeams[1]);second.p=g.rareSeams[1];
    run(g,22.5f);assert(t.rareEarths==2&&g.rareSources(0)==2);
    t.rareEarths=rareCap-1;t.rareTicks=rareInterval-1;
    g.step();g.step();assert(t.rareEarths==rareCap&&!t.rareTicks);
    g.practice=true;
    assert(!g.rareDeposit(p)&&!g.rareSources(0)&&!g.researchRare(0,0,true).empty());
    g.practice=false;g.combatRewards=false;
    assert(!g.rareEnabled()&&!g.rareSalvage(0,{1,Arty,p,1000,1,3}));

    // A purchase requires a functioning Core. Duplicate or invalid orders
    // must not spend resources. Each project is independent.
    g.reset(false);assert(!t.rareEarths&&!t.rareTicks);
    assert(!g.researchRare(-1,0,true).empty()&&!g.researchRare(0,3,true).empty());
    t.rareEarths=3;
    assert(!g.researchRare(0,0,true).empty());
    auto& core=g.add(0,Core,g.nav.home(0));
    assert(!g.researchRare(0,0,true).empty()&&t.rareEarths==3);
    t.rareEarths=18;bank=t.metal;core.disabledUntil=1;
    assert(!g.researchRare(0,0,true).empty());
    core.disabledUntil=0;
    assert(!g.researchRare(0,1,true).empty()&&g.researchRare(0,0,false).empty()&&t.rareEarths==18);
    V base{40,60};
    g.add(0,Radar,base).p=base;
    auto& plane=g.add(1,Bomber,base+V{53,0});
    auto& sub=g.add(1,Sub,base+V{37,0});sub.p=base+V{37,0};
    g.scan();assert(!g.seen(plane,0)&&g.seen(sub,0)==1);
    assert(g.researchRare(0,0,true).empty()&&t.rareEarths==14);
    assert(g.seen(plane,0)==1&&g.seen(sub,0)==2);
    assert(g.radarReach(1,1)==radarRadius(1)&&g.sonarReach(1,1)==sonarRadius(1));
    assert(!g.researchRare(0,0,true).empty()&&t.rareEarths==14&&t.metal==bank);
    g.add(1,Jammer,sub.p).p=sub.p;g.scan();
    assert(!g.seen(plane,0)&&!g.seen(sub,0));

    core.tier=2;g.add(0,Power,g.nav.home(0));g.economy();
    assert(g.researchRare(0,1,true).empty()&&t.rareEarths==8);
    assert(g.callSatellite(0,Satellite::Recon,base,true).empty());
    assert(t.satellites[0].ready-g.ticks==48*ticksPerSecond&&t.satellites[0].until==20*ticksPerSecond);
    assert(g.passCooldown(0,Satellite::Repair)==60&&g.passCooldown(1,Satellite::Repair)==75);
    assert(!g.researchRare(0,2,true).empty());
    core.tier=3;assert(g.researchRare(0,2,true).empty()&&!t.rareEarths);
    core.hp=0;g.economy();
    assert(t.research[0]&&t.research[1]&&t.research[2]&&!t.core);
    auto& gun=g.add(0,Arty,{60,98});
    assert(g.reloadDelay(gun)==spec[Arty].delay);
    gun.experimental=true;
    assert(g.reloadDelay(gun)==.8f*prototype(Arty).delay);
    g.add(0,Engineer,{75,98});g.add(1,Power,{82,98});g.scan();g.fight(gun);
    assert(!g.barrages.empty()&&gun.cd>0&&gun.cd<=.8f*prototype(Arty).delay);
    g.reset(false);assert(!t.research[0]&&!t.research[1]&&!t.research[2]);
    {
        g.bots[1]=true;g.difficulty=Difficulty::Medium;
        auto home=g.nav.home(1);
        for(auto k:{Engineer,Engineer,Factory,Yard,Field,Core,Radar,Flak,ShieldHub,Power,Power,Power,Power})
            g.add(1,k,home);
        for(int j=0;j<3;++j)g.add(1,Mine,g.seams[g.seamsPerSide+j]);
        auto& bot=g.team[1];bot.rareEarths=4;bot.metal=1400;
        g.economy();g.scan();g.bot(1);
        assert(bot.research[0]&&!bot.rareEarths&&!t.research[0]);
        int orders=0;
        for(const auto& e:g.all)if(e.k==Engineer&&e.side==1)
            for(const auto& o:e.orders)if(o.planned==Mine&&g.rareDeposit(o.p))++orders;
        assert(orders==1);
        g.find(1,Core)->tier=2;g.space.ports[1].collectors=1;
        bot.rareEarths=6;g.economy();g.bot(1);
        assert(bot.research[1]&&!bot.rareEarths);
        g.find(1,Core)->tier=3;g.find(1,Factory)->experimental=true;
        bot.rareEarths=8;g.economy();g.bot(1);
        assert(bot.research[2]&&!bot.rareEarths);
    }
    g.nav.load(MapId::Starfall);g.lineup(3);g.reset(MatchMode::Frontier);
    g.add(0,Core,g.nav.home(0)).tier=3;t.rareEarths=18;g.economy();
    g.supportWing(0,1);
    assert(t.rareEarths==18&&!t.research[0]);
    std::cout<<"Rare Earths deposits, extraction, research, concealment and cooldowns passed\n";
}
