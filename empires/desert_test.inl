// The player pays for one economic layer plus an independent road.
// Verify through orders and real turn processing, including the Auto preview.
static void desertTests(){
    constexpr int plot=home+1;
    auto district=[plot](int resource=0){
        auto w=opening(4);
        auto& p=w.tiles[plot];
        p={};p.terrain=3;p.owner=0;p.seen=17;p.district=home;p.resource=resource;
        return w;
    };
    int goldMaps=0,oasisMaps=0;
    for(int size=0;size<3;++size)for(int climate=0;climate<3;++climate)for(int seed=1;seed<=80;++seed){
        World w;start(w,seed,climate,4,1,false,1,size);
        int eligible=0,gold=0,oases=0;
        for(int i=0;i<N;++i){
            auto& t=w.tiles[i];
            if(t.terrain!=3||!w.inside(i)){assert(t.resource<DuneGold);continue;}
            bool ring=false;
            for(int s=0;s<Players;++s)ring|=distance(w.home(s),i)<=1;
            if(ring){assert(t.resource<DuneGold);continue;}
            eligible+=!t.resource||t.resource>=DuneGold;
            gold+=t.resource==DuneGold;oases+=t.resource==DuneOasis;
        }
        if(eligible>=2)assert(gold&&oases);
        if(size==2&&climate==1)assert(gold&&oases);
        goldMaps+=gold>0;oasisMaps+=oases>0;
    }
    {
        auto w=district(DuneGold);auto& p=w.tiles[plot];
        auto start=income(w,0);
        assert(output(w,plot).money==2&&!output(w,plot).ore);
        assert(act(w,Improve,home,Quarry,plot).empty());
        assert(act(w,Improve,home,Road,plot).empty());
        auto mined=income(w,0);
        assert(mined.money==start.money+5&&mined.ore==start.ore+2);
        p.disaster=1;p.mined=41;
        assert(output(w,plot).money==0&&output(w,plot).ore==0);
        auto final=w;
        advance(w);assert(p.mined==41&&p.resource==DuneGold);
        final.tiles[plot].disaster=0;
        int expected=final.civ[0].money+income(final,0).money;
        advance(final);
        assert(final.civ[0].money==expected&&final.tiles[plot].resource==0);
        assert(output(final,plot).money==2&&output(final,plot).ore==2);
    }
    {
        auto w=district();
        int city=home+5;
        auto& second=w.tiles[city];second={};second.owner=0;second.pop=1;
        auto& p=w.tiles[plot];p.district=city;
        auto before=output(w,city);int cap=output(w,home).food;
        p.resource=DuneOasis;
        assert(output(w,city).food==before.food+2&&output(w,home).food==cap);
        assert(act(w,Improve,home,Crops,plot).empty());
        assert(output(w,city).food==before.food+4&&output(w,home).food==cap);
        p.disaster=1;assert(output(w,city).food==before.food);
        p.disaster=0;
        auto& town=w.tiles[home];town.terrain=3;town.resource=0;
        auto plain=output(w,home);
        town.resource=DuneOasis;assert(output(w,home).food==plain.food+2);
        town.resource=DuneGold;assert(output(w,home).money==plain.money+2);
    }
    for(bool roadFirst:{false,true}){
        auto w=district();auto& p=w.tiles[plot];auto& c=w.civ[0];
        int work=output(w,home).work,cash=c.money;
        assert(!act(w,Improve,home,TradingPost,plot).empty());
        assert(!act(w,Improve,home,SolarFarm,plot).empty());
        c.tech|=1<<Writing;
        assert(!act(w,Improve,home,SolarFarm,plot).empty());
        assert(act(w,Improve,home,roadFirst?Road:TradingPost,plot).empty());
        assert(act(w,Improve,home,roadFirst?TradingPost:Road,plot).empty());
        assert(!act(w,Improve,home,TradingPost,plot).empty());
        assert(p.paved&&output(w,plot).money==4&&c.money==cash-16);
        for(int s=1;s<4;++s){
            w.links[0][s].trade=w.links[s][0].trade=3;
            assert(output(w,plot).money==(s==1?5:6));
        }
        p.raid=1;assert(!output(w,plot).money);p.raid=0;
        c.tech|=1<<Electricity;
        assert(act(w,Improve,home,SolarFarm,plot).empty()&&p.paved);
        assert(c.money==cash-24&&output(w,plot).money==2&&output(w,home).work==work+3);
        p.disaster=1;assert(output(w,home).work==work);
        p={};p.owner=0;
        for(int k:{TradingPost,SolarFarm})assert(!act(w,Improve,home,k,plot).empty());
    }
    for(int k:{Quarry,Crops,TradingPost,SolarFarm}){
        auto w=district(k==Quarry?DuneGold:k==Crops?DuneOasis:0);
        for(int i:nearTiles(home))if(i!=plot)w.tiles[i].owner=-1;
        w.civ[0].tech=(1<<TechCount)-1;w.civ[0].research=-1;
        auto& city=w.tiles[home];
        city.jobs=k==TradingPost?3:2;city.workers=1;
        city.autoWorkers=true;
        auto plan=workerPlans(w);
        assert(plan.size()==2&&plan[0].project==k&&plan[1].project==Road);
        advance(w);
        auto& p=w.tiles[plot];assert(p.improvement==k&&p.paved);
        city.jobs=city.jobs==2?3:2;
        w.active=0;assert(workerPlans(w).empty());
    }
    const auto dir=fs::path("tmp")/("empire-dunes-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));auto file=dir/"desert.sav";
    auto w=district(DuneGold);auto& p=w.tiles[plot];p.mined=14;
    auto& q=w.tiles[home-1];q.terrain=3;q.resource=DuneOasis;
    auto& c=w.civ[0];c.tech=(1<<TechCount)-1;c.research=-1;
    assert(act(w,Improve,home,SolarFarm,plot).empty()&&act(w,Improve,home,Road,plot).empty());
    assert(act(w,Improve,home,Road,home-1).empty()&&act(w,Improve,home,TradingPost,home-1).empty());
    World copy;
    assert(save(w,file.wstring())&&load(copy,file.wstring()));
    assert(copy.tiles[plot].mined==14&&copy.tiles[plot].resource==DuneGold&&copy.tiles[plot].paved);
    assert(copy.tiles[home-1].resource==DuneOasis&&copy.tiles[home-1].improvement==TradingPost&&copy.tiles[home-1].paved);
    auto data=bytes(file);assert(data.find("EMPIRES-14 ")==0);
    for(auto label:{"9","10","15","01","12x"}){
        auto bad=data;bad.replace(8,2,label);std::ofstream(file,std::ios::binary)<<bad;
        assert(!load(copy,file.wstring()));
    }
    for(int variant=0;variant<4;++variant){
        auto bad=w;auto& t=bad.tiles[plot];
        if(variant==0)t.mined=42;
        if(variant==1)t.resource=DuneOasis+1;
        if(variant==2)t.improvement=ImprovementCount;
        if(variant==3){t.resource=0;t.terrain=1;}
        assert(save(bad,file.wstring())&&!load(copy,file.wstring())&&copy.tiles[plot].mined==14);
    }
    fs::remove(file);fs::remove(dir);
    std::cout<<"Dune orders, yields, automation and saves passed. Gold on "<<goldMaps<<" maps and oases on "<<oasisMaps<<" of 720.\n";
}
