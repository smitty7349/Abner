// Included by city_land.inl. City switches are saved per seat, so local
// opt-outs and a nationwide order both survive loading a campaign.
bool allWorkersAuto(const World& w,int side){
    bool any=false;
    for(const auto& t:w.tiles)if(t.pop&&t.owner==side){
        if(!t.autoWorkers)return false;
        any=true;
    }
    return any;
}
string toggleAllWorkers(World& w){
    if(w.winner>=0||!towns(w,w.active))return "No cities available";
    bool enable=!allWorkersAuto(w,w.active);
    for(auto& t:w.tiles)if(t.owner==w.active&&t.pop)t.autoWorkers=enable;
    return "";
}

struct WorkSite {
    int tile,city,project=NoWork,priority=0;
    bool assigned=false;
    void refresh(const World& w){
        priority=0;project=NoWork;
        const auto& town=w.tiles[city];
        const auto& field=w.tiles[tile];
        const auto& civ=w.civ[w.active];
        for(int k=Crops;k<ImprovementCount;++k){
            // A player can redevelop dunes. Auto only adds missing layers.
            if(k!=Road&&field.improvement&&field.improvement!=Road)continue;
            if(!siteRule(w,tile,k).empty())continue;
            int value=k==Road?10:k==Quarry?18:k==Sawmill?23:24;
            if(town.jobs==1&&(k==Crops||k==Fishery))value+=40;
            if(town.jobs==2&&(k==Sawmill||k==Quarry))value+=k==Sawmill?45:35;
            if(town.jobs>=3&&k==Road)value+=45;
            if(!town.jobs&&town.project&&k==Sawmill)value+=10;
            if(!town.jobs&&k==Quarry&&civ.ore<8)value+=field.terrain==3?15:10;
            if(k==TradingPost)value=town.jobs>=3?60:civ.money<40?36:26;
            if(k==SolarFarm)value=town.jobs==2?75:30;
            if(field.resource==DuneGold&&k==Quarry)value=85;
            if(field.resource==DuneOasis&&k==Crops)value=80;
            if(value>priority){priority=value;project=k;}
        }
    }
};

// A work site and a legal stopping hex are distinct, especially at sea.
// Return the furthest usable stop this turn. Never camp inside foreign
// borders, or on a disabled district where a crew would drop its order.
static int workStop(const World& w,const Routes& route,int from,int stand,bool nationwide){
    const int budget=2*moveRange(w,from,Worker);
    for(int i=stand;i!=from;i=route.previous[i]-1){
        if(route.cost[i]>budget)continue;
        const auto& t=w.tiles[i];
        if(t.workers>=6||(t.side()!=w.active&&!t.openLand()))continue;
        if(!nationwide){
            int city=workerCity(w,i);
            if(city<0||!w.tiles[city].autoWorkers)continue;
        }
        return i;
    }
    return -1;
}

// The preview and turn commit simulate the same orders, including their
// movement, city assignments, balances and individual worker build slots.
static void runWorkers(World& w,std::vector<WorkerPlan>* actions=nullptr){
    const int s=w.active;
    const bool nationwide=allWorkersAuto(w,s);
    std::vector<int> crews;
    std::vector<WorkSite> sites;
    for(int i=0;i<w.endIndex();++i){
        const auto& t=w.tiles[i];
        if(t.side()!=s)continue;
        if(t.workers&&builder(t,1,false,true)>=0){
            int city=workerCity(w,i);
            if(nationwide||(city>=0&&w.tiles[city].autoWorkers))crews.push_back(i);
        }
    }
    if(crews.empty())return;
    if(w.civ[s].money>=8)for(int j=0;j<w.endIndex();++j){
        const auto& field=w.tiles[j];
        if(field.owner!=s||field.pop||field.disaster)continue;
        int city=workerCity(w,j);
        if(city<0||!w.tiles[city].autoWorkers)continue;
        WorkSite site{j,city};site.refresh(w);
        if(site.project!=NoWork)sites.push_back(site);
    }
    auto improve=[&](int at,int from,WorkSite& site){
        if(!act(w,Improve,at,site.project,site.tile).empty())return false;
        if(actions)actions->push_back({site.city,from,site.tile,site.project});
        site.refresh(w); // A road and a resource improvement can share a hex.
        return true;
    };
    auto nearby=[&](int at,bool movedOnly){
        const auto& crew=w.tiles[at];
        const int home=workerCity(w,at);
        while(w.civ[s].money>=8){
            int idx=builder(crew,1,false,true);
            if(idx<0||(movedOnly&&idx>=crew.moved[Worker]))break;
            WorkSite* best=nullptr;
            int high=0;
            for(auto& job:sites){
                if(!job.priority||w.distance(at,job.tile)>1)continue;
                int score=job.priority+(job.city==home?100:0);
                if(score>high){best=&job;high=score;}
            }
            if(!best||!improve(at,at,*best))break;
        }
    };
    // Give stationary crews first pick. A worker arriving at a lower map
    // index still gets its remaining builds immediately after moving.
    for(int i:crews)nearby(i,false);
    for(int i:crews){
        auto& crew=w.tiles[i];
        if(w.civ[s].money<8||builder(crew,1,true,true)<0)continue;
        if(std::none_of(sites.begin(),sites.end(),[](const WorkSite& j){return j.priority&&!j.assigned;}))break;
        Routes route(w,i,N,true,-1,true);
        while(w.civ[s].money>=8){
            int idx=builder(crew,1,true,true);
            if(idx<0)break;
            WorkSite* best=nullptr;
            int stop=-1,score=-100000;
            for(auto& job:sites){
                if(!job.priority||job.assigned||w.distance(i,job.tile)<=1)continue;
                auto consider=[&](int stand){
                    const auto& destination=w.tiles[stand];
                    if(!route.previous[stand]||destination.workers>=6||(destination.side()!=w.active&&!destination.openLand()))return;
                    int rank=job.priority-3*route.cost[stand];
                    if(rank<=score)return;
                    int step=workStop(w,route,i,stand,nationwide);
                    if(step<0)return;
                    best=&job;score=rank;stop=step;
                };
                consider(job.tile);
                for(int n:w.nearTiles(job.tile))consider(n);
            }
            if(!best)break;
            // Move a ready worker that still has charges, never a held one.
            std::swap(crew.builds[crew.moved[Worker]+crew.held[Worker]],crew.builds[idx]);
            if(!act(w,MoveWorker,i,stop).empty())break;
            if(w.distance(stop,best->tile)>1){
                best->assigned=true;
                if(actions)actions->push_back({best->city,i,best->tile,best->project,stop});
            }else{
                if(!improve(stop,i,*best))break;
                nearby(stop,true);
            }
        }
    }
    // Spare builds can still advance an enabled city's construction for free.
    for(int i=0;i<w.endIndex();++i){
        const auto& crew=w.tiles[i];
        if(!crew.workers||crew.side()!=s)continue;
        int city=workerCity(w,i);
        if(city<0||!w.tiles[city].autoWorkers||w.distance(i,city)>1)continue;
        while(builder(crew,1,false,true)>=0&&act(w,Assist,i,city).empty())
            if(actions)actions->push_back({city,i,city,NoWork});
    }
}
std::vector<WorkerPlan> workerPlans(const World& w){
    std::vector<WorkerPlan> result;
    if(w.winner<0)for(const auto& t:w.tiles)if(t.owner==w.active&&t.autoWorkers){
        World copy=w;runWorkers(copy,&result);break;
    }
    return result;
}

int workerShore(const World& w,int from,int water){
    if(!w.inside(from)||!w.inside(water)||w.tiles[water].terrain!=6||
       !w.tiles[from].workers||w.tiles[from].side()!=w.active)return -1;
    if(w.distance(from,water)==1)return from;
    Routes route(w,from,N,true,-1,true);
    int best=-1,cost=2*N+1;
    for(int n:w.nearTiles(water)){
        if(!route.previous[n]||route.cost[n]>=cost||w.tiles[n].workers>=6)continue;
        if(w.tiles[n].side()!=w.active&&!w.tiles[n].openLand())continue;
        int stop=workStop(w,route,from,n,true);
        if(stop>=0){cost=route.cost[n];best=stop;}
    }
    return best;
}
