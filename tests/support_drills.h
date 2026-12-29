static void supportDrillTests(){
    Game g;
    g.stationary=true;g.bots[0]=g.bots[1]=false;
    for(int id=17;id<=23;++id){
        const auto& brief=supportBrief(id);
        assert(string(brief.title).size()<=35&&string(brief.why).size()<=100);
        assert(string(brief.action).size()<=100&&string(brief.takeaway).size()<=100);
        g.reset(MatchMode::Classic);g.team[0].metal=8000;
        Drill d;
        startSupport(g,id,d);
        for(int i=0;i<20*ticksPerSecond;++i){
            g.step();
            assert(stepSupport(g,id,d)==0);
        }
        assert(d.phase==0&&g.get(d.player)&&g.get(d.enemy));
        auto& selected=*g.get(d.player);
        V at=d.target;
        switch(id){
        case 17:assert(g.place(selected,Turret,at,true).empty());break;
        case 18:assert(g.placePulse(selected,at,true).empty());break;
        case 19:
            assert(g.seen(*g.get(d.enemy),0)==0);
            assert(g.place(selected,Radar,at,true).empty());
            break;
        case 20:assert(g.command(selected,at,false,d.ally)&&selected.orders.front().repair);break;
        case 21:assert(g.space.order(g,0,SpaceAurora,0).empty());break;
        case 22:assert(g.launchNuke(selected,at).empty());break;
        case 23:
            assert(g.beacons[0].contested&&g.beacons[0].balance()==0);
            assert(g.command(selected,at,false,0,false,0));
            break;
        }
        int outcome=0;
        bool responded=false;
        for(int i=0;i<45*ticksPerSecond&&!outcome;++i){
            g.step();
            outcome=stepSupport(g,id,d);
            if(id==19&&d.phase&&!responded){
                assert(g.seen(*g.get(d.enemy),0)==2);
                assert(g.command(*g.get(d.extra),d.target,false,d.enemy));
                responded=true;
            }
        }
        if(outcome!=1)std::cerr<<"Unfinished support drill "<<id<<" at phase "<<d.phase<<"\n";
        assert(outcome==1);
        if(id==18)assert(g.pulses.empty());
        if(id==19)assert(responded&&g.find(0,Radar));
        if(id==21)assert(d.phase==2);
        if(id==22)assert(!g.fallout.empty());
        if(id==23)assert(g.beacons[0].owner==0&&g.beacons[0].balance()>0);
    }
    std::cout<<"Academy defenses, repair, orbital support, strategic strike and control passed\n";
}
