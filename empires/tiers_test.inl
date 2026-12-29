static void tierTests(){
    {
        static_assert(std::size(buildingLines)==10);
        constexpr int town=home+5;
        auto w=coastalVillage(town);
        auto& nation=w.civ[0];
        nation.tech=(1<<TechCount)-1;nation.research=-1;nation.money=12000;
        auto& city=w.tiles[town];
        city.pop=3; // Exercise all three tiers in a self-sufficient town.
        const auto original=city;
        const auto base=output(w,town);
        auto rush=[&](int site){
            // Refill orders without advancing time so population and yields stay comparable.
            if(!w.ap)w.ap=actionCount(w,0);
            const int balance=nation.money-price(w,w.tiles[site]);
            order(w,Rush,site);
            assert(nation.money==balance&&!queueSize(w.tiles[site]));
        };
        for(const auto& line:buildingLines)for(int level=0;level<3;++level){
            const int p=line[level],tech=projects[p].need;
            assert(projectPrerequisite(p)==(level?line[level-1]:Idle));
            if(tech>=0){
                nation.tech&=~(1<<tech);
                assert(!enqueue(w,town,p).empty());
                nation.tech|=1<<tech;
            }
            assert(enqueue(w,town,p).empty()&&validProduction(w));
            assert(!enqueue(w,town,p).empty());
            if(level<2){
                // A job in the queue is not yet a completed prerequisite.
                blocked(w,Build,town,line[level+1]);
                assert(!enqueue(w,town,line[level+1]).empty());
            }
            rush(town);
            assert(city.has(p)&&!enqueue(w,town,p).empty());
            if(p==Airstrip||p==Airbase||p==AirCommand){
                assert(hangarCapacity(city)==level);
                for(int type:{Fighters,Bombers}){
                    if(!level){blocked(w,Build,town,type);continue;}
                    assert(enqueue(w,town,type).empty()&&!enqueue(w,town,type).empty());
                    rush(town);
                    assert(!enqueue(w,town,type).empty()&&!city.has(type));
                }
                assert(city.fighters==level&&city.bombers==level);
            }
        }
        // Cumulative benefits in a city with no rare deposits or trade routes.
        const auto full=output(w,town);
        assert(full.food==base.food+14&&full.work==base.work+22&&full.ore==base.ore+1);
        assert(full.money==base.money+31&&full.science==base.science+28&&full.culture==base.culture+20);
        assert(capacity(city)==capacity(original)+7);
        w.links[0][1].trade=w.links[1][0].trade=5;
        assert(output(w,town).money==full.money+5);
        auto plain=w;plain.civ[0].tech=0; // Compare defense before the Steel multiplier.
        assert(positionDefense(plain,city)==positionDefense(plain,original)+14);
        city.damage=1;
        assert(positionDefense(plain,city)==positionDefense(plain,original));
        const auto paused=output(w,town);
        assert(paused.food==base.food&&paused.work==base.work&&paused.ore==base.ore);
        assert(paused.money==base.money&&paused.science==base.science&&paused.culture==base.culture);
        city.damage=0;

        // A second city needs its own school. Existing troops never graduate retroactively.
        assert(nation.officers&&armyLimit(w,0)==12&&!enqueue(w,home,WarCollege).empty());
        for(int p:{Scouts,Barracks,Garrison,WarCollege}){
            assert(enqueue(w,home,p).empty()&&validProduction(w));
            rush(home);
        }
        assert(activeBuildings(w,0,WarCollege)==2&&!w.tiles[home].graduates[Scout]);
        for(int i:{home,town}){
            assert(enqueue(w,i,Scouts).empty());rush(i);
            assert(w.tiles[i].graduates[Scout]==1);
        }
        const int loyalty=city.loyalty;advance(w);
        assert(city.loyalty==loyalty+7);
    }

    for(int size=0;size<3;++size){
        World w;start(w,51703,0,4,4,false,1,size);
        const int seat=w.home(0),cities=prosperityCities(w);
        assert(cities==4+size);
        settlements(w,cities);
        std::vector<int> sites{seat};
        for(int i=0;i<N;++i)if(i!=seat&&w.tiles[i].owner==0&&w.tiles[i].pop)sites.push_back(i);
        assert(int(sites.size())==cities&&capitalsHeld(w,0)==1&&goal(w,0,Domination)==25);
        {
            auto rich=w;
            rich.civ[0].money=50000;
            assert(!thrivingCities(rich,0));
            for(int i:sites){
                auto& t=rich.tiles[i];t.pop=4;t.loyalty=60;
                t.built=buildingBit(Market)|buildingBit(Bank);
            }
            assert(thrivingCities(rich,0)==cities);
            rich.tiles[seat].damage=1;
            assert(thrivingCities(rich,0)==cities-1);
            rich.tiles[seat].damage=0;
            --rich.tiles[seat].loyalty;
            assert(thrivingCities(rich,0)==cities-1);
            ++rich.tiles[seat].loyalty;
            rich.tiles[sites.back()].owner=1;
            assert(thrivingCities(rich,0)==cities-1);
            rich.tiles[sites.back()].owner=0;
            order(rich,Workforce,seat,1);
            assert(goal(rich,0,Wealth)<100&&rich.winner<0);
        }
        auto team=w;team.teams=true;
        team.tiles[team.home(2)].owner=1;
        assert(goal(team,0,Domination)==75&&goal(team,1,Domination)==75);
        team.tiles[team.home(3)].owner=0;
        assert(capitalsHeld(team,1)==4);
        order(team,Workforce,seat,1);ended(team,0,Domination);

        // The enemy still has a regular town when the last original seat is retaken.
        w.tiles[sites.back()].owner=1;
        w.tiles[seat].owner=1;
        for(int s=1;s<w.players;++s)w.tiles[w.home(s)].owner=0;
        sight(w);
        assert(capital(w,0)!=seat&&towns(w,0)>w.players&&goal(w,0,Domination)==75);
        assert(check(w,Assault,seat+1,seat).empty());
        battleResult(w,forecast(w,seat+1,seat),true,100,100);
        assert(capital(w,0)==seat&&towns(w,1)==1);
        ended(w,0,Domination);
    }
}
