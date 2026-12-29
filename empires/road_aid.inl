// A connected component shares this turn's production, never its stockpiles.
// Split one unit at a time so the lowest surplus is served first.
static void shareByRoad(const World& w,const std::vector<int>& cities,RoadPlan& plan){
    struct Stock {int city,food,work,spareFood,spareWork,needFood,needWork;};
    std::vector<Stock> stocks;
    for(int i:cities){
        const auto& t=w.tiles[i];
        auto y=localOutput(w,i);
        plan[i].partners=int(cities.size())-1;
        int foodRoom=t.pop<capacity(t)?3:max(0,growth(t)-t.food-y.food);
        int spareWork=0,needWork=0;
        if(!t.damage){
            int project=activeProject(w,t);
            int left=workCost(w,project)-activeWork(w,t);
            if(!project||(inWarMode(w,t)&&left<=0))spareWork=y.work;
            else if(left>0){
                // Reserve enough to keep the donor's current completion date.
                if(y.work>=8){
                    int turns=(left+y.work-1)/y.work;
                    spareWork=y.work-(left+turns-1)/turns;
                }
                needWork=min(6-y.work,left-y.work);
            }
        }
        stocks.push_back({i,y.food,y.work,clamp(y.food-2,0,3),clamp(spareWork,0,3),
                          clamp(2-y.food,0,foodRoom),clamp(needWork,0,3)});
    }
    auto share=[&](int Stock::*rate,int Stock::*spare,int Stock::*need,int RoadAid::*delta){
        for(auto& donor:stocks)while(donor.*spare>0){
            Stock* target=nullptr;
            for(auto& town:stocks){
                if(town.*need<=0)continue;
                if(!target||town.*rate<target->*rate)target=&town;
            }
            if(!target)return;
            --(donor.*spare);--(plan[donor.city].*delta);
            --(target->*need);++(target->*rate);++(plan[target->city].*delta);
        }
    };
    share(&Stock::food,&Stock::spareFood,&Stock::needFood,&RoadAid::food);
    share(&Stock::work,&Stock::spareWork,&Stock::needWork,&RoadAid::work);
}

RoadPlan roadPlan(const World& w,int side){
    RoadPlan plan{};
    std::array<bool,N> seen{};
    std::vector<int> path,cities;
    for(int i=0;i<w.endIndex();++i){
        if(seen[i]||w.tiles[i].owner!=side||!w.tiles[i].pop)continue;
        path.clear();cities.clear();path.push_back(i);seen[i]=true;
        for(size_t k=0;k<path.size();++k){
            int j=path[k];
            if(w.tiles[j].pop)cities.push_back(j);
            for(int next:w.nearTiles(j)){
                auto& t=w.tiles[next];
                if(seen[next]||t.owner!=side||t.terrain==6||!roadLink(w,j,next))continue;
                path.push_back(next);seen[next]=true;
            }
        }
        if(cities.size()>1)shareByRoad(w,cities,plan);
    }
    return plan;
}
