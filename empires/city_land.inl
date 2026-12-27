// Local works, civilian travel and city support. Included in world.cpp.
int closestCity(const World& w,int tile,int side){
    if(side<0||!w.inside(tile))return -1;
    int best=-1,range=N;
    for(int i=0;i<N;++i)if(w.tiles[i].pop&&w.tiles[i].owner==side){
        int d=distance(tile,i);
        if(d<range){range=d;best=i;}
    }
    return best;
}
int workerCity(const World& w,int tile){
    if(!w.inside(tile)||w.tiles[tile].owner!=w.active)return -1;
    const auto& t=w.tiles[tile];
    if(t.pop)return tile;
    return t.district>=0?t.district:closestCity(w,tile,w.active);
}
string toggleWorkers(World& w,int tile){
    int city=workerCity(w,tile);
    if(w.winner>=0||city<0||(!w.tiles[tile].workers&&!w.tiles[tile].pop))return "Select a city or its workers";
    w.tiles[city].autoWorkers=!w.tiles[city].autoWorkers;
    return "";
}
bool connected(const World& w,int from,int to){
    if(!w.inside(from)||!w.inside(to)||from==to)return false;
    auto& a=w.tiles[from];auto& b=w.tiles[to];
    if(!a.pop||!b.pop||a.owner<0||b.owner!=a.owner)return false;
    if(a.has(Harbor)&&b.has(Harbor)&&!a.damage&&!b.damage&&w.civ[a.owner].knows(Sailing))return true;
    std::array<bool,N> seen{};
    std::vector<int> path{from};seen[from]=true;
    for(size_t n=0;n<path.size();++n)for(int j:nearTiles(path[n])){
        if(j==to)return true;
        if(!seen[j]&&w.tiles[j].owner==a.owner&&w.tiles[j].terrain!=6){seen[j]=true;path.push_back(j);}
    }
    return false;
}
int buildsLeft(const Tile& t){
    int n=0;for(int k=0;k<t.workers;++k)n+=3-t.builds[k];return n;
}
// Spend moved workers first for stationary tasks. An automated task never
// borrows charges from a held worker. A road order travels with one builder.
static int builder(const Tile& t,int need,bool moving,bool automatic=false){
    int moved=t.moved[Worker],end=moved+t.held[Worker];
    for(int k=moving?moved:0;k<t.workers;++k)
        if((k<moved||k>=end)&&t.builds[k]+need<=3)return k;
    if(!automatic)for(int k=moved;k<end;++k)if(t.builds[k]+need<=3)return k;
    return -1;
}
static void moveCivilian(Tile& a,Tile& b,int kind,int charge,int s){
    if(kind==Worker){
        int idx=builder(a,charge,true);
        int used=a.builds[idx]+charge;
        for(int k=idx+1;k<a.workers;++k)a.builds[k-1]=a.builds[k];
        a.builds[--a.workers]=0;
        for(int k=b.workers;k>b.moved[Worker];--k)b.builds[k]=b.builds[k-1];
        b.builds[b.moved[Worker]]=used;++b.workers;
    }else{--a.settlers;++b.settlers;}
    a.held[kind]=min(a.held[kind],deployable(a,kind));++b.moved[kind];
    if(a.ready==kind&&!troops(a,kind))a.ready=-1;
    if(!a.workers&&!a.settlers&&!a.army)a.camp=-1;
    if(b.owner<0)b.camp=s;
}
static string siteRule(const World& w,int i,int p){
    if(!w.inside(i)||w.tiles[i].owner!=w.active)return "Buy this land before building";
    auto& t=w.tiles[i];
    if(t.terrain==6){
        if(p!=Fishery)return "Only fisheries can be built here";
        if(t.improvement!=NoWork)return "Fishery already built";
        if(t.disaster)return "Wait for calmer water";
        return cost(w.civ[w.active],8);
    }
    if(t.pop)return "Choose land outside a city";
    if(t.disaster)return "Wait for the storm to end";
    if(p<Crops||p>Road)return "Choose an improvement";
    if(p==Road&&t.road())return "Road already built";
    if(p!=Road&&t.improvement&&t.improvement!=Road)return "One resource project per tile";
    if(p==Crops&&t.terrain!=0&&t.terrain!=4&&t.resource!=1)return "Needs grass, coast or grain";
    if(p==Quarry&&t.terrain!=2&&t.terrain!=3&&t.resource!=2&&t.resource!=4)return "Needs hills, dunes or ore";
    if(p==Sawmill&&t.terrain!=1)return "Needs forest";
    if((p==Crops||p==Sawmill)&&t.district<0){
        bool city=false;
        for(int h:nearTiles(i))if(w.tiles[h].owner==w.active&&w.tiles[h].pop)city=true;
        if(!city)return "Needs an assigned city";
    }
    return cost(w.civ[w.active],8);
}
static string tacticalCheck(const World& w,int i,int j,int k){
    auto& t=w.tiles[i];
    if(k<0||k>=Worker||!deployable(t,k))return "Select a military type with moves left";
    if(k==Infantry&&t.guard>=10)return "Already at maximum defense";
    if(k==Tank){
        for(int n:nearTiles(i))if(w.tiles[n].side()==w.active&&w.tiles[n].army&&w.tiles[n].guard<10)return "";
        return "Need an adjacent friendly army to protect";
    }
    if(k==Ranger&&t.terrain!=0&&t.terrain!=1&&t.terrain!=4)return "Forage on grass, forest or coast";
    if(k==Gun){
        if(!w.inside(j)||!visible(w,w.active,j)||distance(i,j)>2)return "Select a visible target within 2 hexes";
        auto& b=w.tiles[j];
        if(w.ally(w.active,b.side())||b.army<2)return "Choose a rival army with at least two troops";
        if(b.side()>=0&&w.links[w.active][b.side()].peace)return "Peace pact active";
    }
    return "";
}
static void hostilities(World& w,int attacker,int defender,bool attack=true){
    auto& p=w.links[attacker][defender];auto& q=w.links[defender][attacker];
    if(!p.war){
        p.warStart=q.warStart=w.round;
        news(w,string(nations[attacker])+" declared war on "+nations[defender]+(attack?".":" after repeated provocations."));
    }
    p.war=q.war=true;
    p.open=q.open=p.trade=q.trade=p.offer=q.offer=0;
    if(attack)p.opinion=q.opinion=max(-50,p.opinion-grievance(Assault));
}
static void provoke(World& w,int target,Action a){
    auto& p=w.links[w.active][target];
    p.opinion=w.links[target][w.active].opinion=max(-50,p.opinion-grievance(a));
    if(!w.human(target)&&!p.war&&!p.peace&&p.opinion<=outrage)
        hostilities(w,target,w.active,false);
}
static void tactical(World& w,int i,int j,int k){
    auto& t=w.tiles[i];int s=w.active,n=deployable(t,k);
    t.moved[k]+=n;t.held[k]=0;t.fortified&=~(1<<k);t.exploring&=~(1<<k);
    string effect;
    switch(k){
    case Infantry:t.guard=min(10,t.guard+n*2);effect="Defense +"+to_string(t.guard);break;
    case Scout:
        for(int h=0;h<N;++h)if(w.inside(h)&&distance(i,h)<=5)w.tiles[h].seen|=mask(w,s)|(1<<(8+s));
        effect="Radius 5 revealed this turn";break;
    case Ranger:{
        int town=closestCity(w,i,s);
        if(town>=0){int amount=min(6,n*2);w.tiles[town].food+=amount;effect=cityName(w.tiles[town])+" +"+to_string(amount)+" food";}
        break;}
    case Tank:
        for(int h:nearTiles(i)){auto& b=w.tiles[h];if(b.side()==s&&b.army)b.guard=min(10,b.guard+3*n);}
        effect="Adjacent troops protected";break;
    case Gun:{
        auto& b=w.tiles[j];int loss=min(b.army-1,n),d=b.side();
        retain(b,b.army-loss);
        if(b.ready>=0&&!troops(b,b.ready))b.ready=-1;
        if(d>=0){
            hostilities(w,s,d);
            notify(w,d,"Artillery at hex "+to_string(j+1)+" cost you "+to_string(loss)+" troops.");
        }
        effect=to_string(loss)+" enemy troops lost";sight(w);break;}
    }
    notify(w,s,string(skills[k])+"  /  "+effect+".");
}

// The preview and the turn commit share a deterministic simulation. No land
// purchases, training, or queue edits are issued by the automatic planner.
static void runWorkers(World& w,std::vector<WorkerPlan>* actions=nullptr){
    for(int i=0;i<N;++i){
        auto& crew=w.tiles[i];
        if(!crew.workers||crew.owner!=w.active)continue;
        int city=workerCity(w,i);if(city<0||!w.tiles[city].autoWorkers)continue;
        auto& town=w.tiles[city];
        for(int step=0;step<18;++step){
            if(builder(crew,1,false,true)<0)break;
            int best=0,dest=-1,project=NoWork;
            for(int j=0;j<N;++j){
                const auto& land=w.tiles[j];
                if(land.owner!=w.active||land.pop||(land.district!=city&&(land.district>=0||distance(j,city)>1)))continue;
                if(distance(i,j)>1&&!readyCount(crew,Worker))continue;
                if(distance(i,j)>1&&(!check(w,MoveWorker,i,j).empty()||builder(crew,1,true,true)<0))continue;
                for(int k=Crops;k<=Fishery;++k){
                    if(!siteRule(w,j,k).empty())continue;
                    int value=k==Road?10:k==Quarry?18:k==Sawmill?23:24;
                    if(town.jobs==1&&(k==Crops||k==Fishery))value+=40;
                    if(town.jobs==2&&(k==Sawmill||k==Quarry))value+=k==Sawmill?45:35;
                    if(town.jobs>=3&&k==Road)value+=45;
                    if(!town.jobs&&town.project&&k==Sawmill)value+=10;
                    if(!town.jobs&&k==Quarry&&w.civ[w.active].ore<8)value+=10;
                    if(distance(i,j)>1)value-=6;
                    if(value>best){best=value;project=k;dest=j;}
                }
            }
            if(dest<0&&check(w,Assist,i,city).empty())dest=city;
            if(dest<0)break;
            int at=i;
            if(distance(i,dest)>1){
                // A ready worker with a charge travels to the site.
                int idx=builder(crew,1,true,true);
                std::swap(crew.builds[crew.moved[Worker]+crew.held[Worker]],crew.builds[idx]);
                if(!act(w,MoveWorker,i,dest).empty())break;
                at=dest;
            }
            string error=project==NoWork?act(w,Assist,at,city):act(w,Improve,at,project,dest);
            if(!error.empty())break;
            if(actions)actions->push_back({city,i,dest,project});
        }
    }
}
std::vector<WorkerPlan> workerPlans(const World& w){
    std::vector<WorkerPlan> result;
    if(w.winner<0)for(auto& t:w.tiles)if(t.owner==w.active&&t.autoWorkers){
        World copy=w;runWorkers(copy,&result);break;
    }
    return result;
}
