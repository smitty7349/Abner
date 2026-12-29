// Local works, civilian travel and city support. Included in world.cpp.
int closestCity(const World& w,int tile,int side){
    if(side<0||!w.inside(tile))return -1;
    int best=-1,range=N;
    for(int i=0;i<w.endIndex();++i)if(w.tiles[i].pop&&w.tiles[i].owner==side){
        int d=w.distance(tile,i);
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
    for(size_t n=0;n<path.size();++n)for(int j:w.nearTiles(path[n])){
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
    if(p<Crops||p==Fishery||p>=ImprovementCount)return "Choose an improvement";
    if(p==Road&&t.road())return "Road already built";
    if(p==t.improvement)return "Already built";
    // A manual order can redevelop a dune when a new technology arrives.
    // Automated crews only choose projects on vacant or road-only sites.
    if(p!=Road&&t.improvement&&t.improvement!=Road&&t.terrain!=3)return "One resource project per tile";
    if(p==TradingPost||p==SolarFarm){
        if(t.terrain!=3)return "Needs dunes";
        int tech=p==TradingPost?Writing:Electricity;
        if(!w.civ[w.active].knows(tech))return missing(w.civ[w.active],tech);
    }
    if(p==Crops&&t.terrain!=0&&t.terrain!=4&&t.resource!=1&&t.resource!=DuneOasis)return "Needs grass, coast, grain or an oasis";
    if(p==Quarry&&t.terrain!=2&&t.terrain!=3&&t.resource!=2&&t.resource!=4)return "Needs hills, dunes or ore";
    if(p==Sawmill&&t.terrain!=1)return "Needs forest";
    if((p==Crops||p==Sawmill||p==SolarFarm)&&t.district<0&&closestCity(w,i,w.active)<0)return "Needs an assigned city";
    return cost(w.civ[w.active],8);
}
int fireRange(const World& w,int side,int kind){
    if(side<0||side>=w.players)return 0;
    const auto& c=w.civ[side];
    if(kind==Rocket)return 6;
    if(targetedSkill(kind)&&kind!=Ranger&&kind!=Gun)return 1;
    if(kind==Ranger)return c.knows(Steel)?3:2;
    if(kind==Gun)return c.knows(Computing)?5:c.knows(Engines)?4:3;
    return 0;
}
// A self-targeted archer order is Forage. Hex zero is a valid shot.
static bool rangedOrder(int i,int j,int k){
    return k==Gun||k==Rocket||(k==Ranger&&j!=i);
}
static string tacticalCheck(const World& w,int i,int j,int k){
    auto& t=w.tiles[i];
    if(k<0||k>=Worker||!deployable(t,k))return "Select a military type with moves left";
    if(passiveSkill(k))return skillHelp[k];
    if(targetedSkill(k)&&!w.inside(j))return "Choose a target on the map";
    if(k==Engineer||k==Car||k==Supply||k==Radar){
        if(w.distance(i,j)>1||!visible(w,w.active,j))return "Choose a visible tile within one step";
        const auto& b=w.tiles[j];
        if(k==Engineer){
            if(b.raid&&b.owner==w.active)return "";
            if((b.terrain==1||b.terrain==2)&&!b.trail)return "";
            return "Choose rough terrain or a disrupted friendly route";
        }
        if(k==Car)return b.road()&&!b.raid&&b.owner>=0&&w.links[w.active][b.owner].war?"":"Choose an enemy road at war";
        if(b.side()!=w.active)return "Select a friendly target";
        if(k==Radar)return !b.radarBoost&&(troops(b,Flak)||b.fighters)?"":"Link a flak gun or fighter base";
        if(b.supplied||!deployable(b)||i==j)return "Select another ready army";
        if(t.owner!=w.active||t.raid||(!t.road()&&!t.pop))return "Resupply from a friendly city or road";
        bool linked=t.pop>0;
        if(!linked){
            std::array<bool,N> visited{};std::vector<int> path{i};visited[i]=true;
            for(size_t n=0;n<path.size()&&!linked;++n)for(int h:w.nearTiles(path[n])){
                if(visited[h]||w.tiles[h].owner!=w.active||!roadLink(w,path[n],h))continue;
                visited[h]=true;path.push_back(h);linked|=w.tiles[h].pop>0;
            }
        }
        return linked?"":"Connect this road to a city";
    }
    if(k==Rocket&&(t.reload||w.distance(i,j)<4))return t.reload?"Reloading this turn":"Minimum salvo range is 4";
    if(k==Infantry&&t.guard>=10)return "Already at maximum defense";
    if(k==Tank){
        for(int n:w.nearTiles(i))if(w.tiles[n].side()==w.active&&w.tiles[n].army&&w.tiles[n].guard<10)return "";
        return "Need an adjacent friendly army to protect";
    }
    if(rangedOrder(i,j,k)){
        const int range=fireRange(w,w.active,k);
        if(i==j||!visible(w,w.active,j)||w.distance(i,j)>range)
            return "Select a visible target within "+to_string(range)+" hexes";
        const auto& b=w.tiles[j];
        if(b.ship>=0&&!shipVisible(w,w.active,j))return "Choose an army with at least two troops";
        if(b.ship>=0&&k!=Gun)return "Only artillery can fire at ships from land";
        if(b.ship<0&&b.army<2)return "Choose an army with at least two troops";
        // A ship can be in another nation's waters, just as a camp can
        // occupy neutral territory. Check the force, not the land title.
        const int d=b.ship>=0?b.ship:b.side();
        if(w.ally(w.active,d))return "Cannot fire on friendly forces";
        if(d>=0&&w.links[w.active][d].peace)return "Peace pact active";
        if(d>=0&&!w.links[w.active][d].war)return "Declare war before firing";
    }else if(k==Ranger&&t.terrain!=0&&t.terrain!=1&&t.terrain!=4)return "Forage on grass, forest or coast";
    return "";
}
static void hostilities(World& w,int attacker,int defender,bool attack=true){
    discover(w,attacker,defender);
    auto& p=w.links[attacker][defender];auto& q=w.links[defender][attacker];
    if(!p.war){
        p.warStart=q.warStart=w.round;
        news(w,attacker,string(nations[attacker])+" declared war on "+nations[defender]+(attack?".":" after repeated provocations."),defender);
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
static string hitShip(World&,Tile&);
static void tactical(World& w,int i,int j,int k){
    auto& t=w.tiles[i];int s=w.active,n=deployable(t,k);
    t.moved[k]+=n;t.movedGrads[k]=t.graduates[k];t.held[k]=0;t.fortified&=~(1<<k);t.exploring&=~(1<<k);
    string effect;
    if(rangedOrder(i,j,k)){
        auto& b=w.tiles[j];
        const int defender=b.ship>=0?b.ship:b.side();
        if(b.ship>=0)effect=hitShip(w,b);
        else{
            int damage=k==Gun?n:k==Rocket?2:(n>=3?2:1);
            if(k==Ranger&&(b.reactions&(1<<ShieldGuard))&&troops(b,ShieldGuard)){
                --damage;b.reactions&=~(1<<ShieldGuard);
            }
            if(k==Rocket){
                t.reload=2;
                int hit=0;
                for(int h:w.nearTiles(j)){
                    auto& flank=w.tiles[h];int enemy=flank.side();
                    if(hit>=2||flank.army<2||enemy<0||!visible(w,s,h)||!w.links[s][enemy].war)continue;
                    retain(flank,flank.army-1);++hit;
                    if(flank.ready>=0&&!troops(flank,flank.ready))flank.ready=-1;
                    notify(w,enemy,"Rocket splash at hex "+to_string(w.hexNumber(h))+".");
                }
                effect=" + "+to_string(hit)+" splash";
            }
            const int loss=min(b.army-1,damage);
            retain(b,b.army-loss);
            if(b.ready>=0&&!troops(b,b.ready))b.ready=-1;
            effect=to_string(loss)+(loss==1?" troop lost":" troops lost")+effect;
        }
        if(defender>=0)hostilities(w,s,defender);
        string report=string(k==Gun?"Bombardment":k==Rocket?"Rocket salvo":"Archer volley")+" at hex "+to_string(w.hexNumber(j))+"  /  "+effect+".";
        notify(w,defender,report);notify(w,s,report);
        sight(w);
        return;
    }
    switch(k){
    case Spear:case AntiTank:case Rifle:case ShieldGuard:
        t.reactions|=1<<k;effect="Ready until the next turn";break;
    case Supply:w.tiles[j].supplied=true;effect="March +2 this turn";break;
    case Radar:w.tiles[j].radarBoost=2;effect="Air cover +2";break;
    case Engineer:{
        auto& dst=w.tiles[j];
        if(dst.raid&&dst.owner==s){dst.raid=0;effect="Route restored";}
        else {dst.trail=true;effect="Temporary trail open";}
        break;}
    case Car:w.tiles[j].raid=1;hostilities(w,s,w.tiles[j].owner);
        notify(w,w.tiles[j].owner,"Road disrupted at hex "+to_string(w.hexNumber(j)));effect="Road disrupted";break;
    case Infantry:t.guard=min(10,t.guard+n*2);effect="Defense +"+to_string(t.guard);break;
    case Scout:
        for(int h=0;h<w.endIndex();++h)if(w.inside(h)&&w.distance(i,h)<=5)w.tiles[h].seen|=mask(w,s)|(1<<(8+s));
        sight(w);effect="Radius 5 revealed this turn";break;
    case Ranger:{
        int town=closestCity(w,i,s);
        if(town>=0){int amount=min(6,n*2);w.tiles[town].food+=amount;effect=cityName(w.tiles[town])+" +"+to_string(amount)+" food";}
        break;}
    case Tank:
        for(int h:w.nearTiles(i)){auto& b=w.tiles[h];if(b.side()==s&&b.army)b.guard=min(10,b.guard+3*n);}
        effect="Adjacent troops protected";break;
    }
    notify(w,s,string(skills[k])+"  /  "+effect+".");
}

#include "worker_auto.inl"
