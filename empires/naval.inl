// Ships occupy the water independently of the coastal district below them.
int launchWater(const World& w,int city){
    if(!w.inside(city)||!w.tiles[city].pop||w.tiles[city].owner<0)return -1;
    int neutral=-1;
    for(int i:nearTiles(city)){
        const auto& t=w.tiles[i];
        if(!w.inside(i)||t.terrain!=6||t.ship>=0)continue;
        if(t.owner==w.tiles[city].owner)return i;
        if(t.owner<0&&neutral<0)neutral=i;
    }
    return neutral;
}
static bool navalEnemy(const World& w,int side){
    return side>=0&&!w.ally(w.active,side)&&w.links[w.active][side].war;
}
// Each breadth-first layer costs one hex. Check sight before consulting
// occupancy so orders and AI routes cannot probe the fog for ships.
static std::vector<int> sailingRange(const World& w,int from){
    std::array<bool,N> seen{};
    std::vector<int> water{from};seen[from]=true;
    size_t first=0;
    for(int step=0;step<5&&first<water.size();++step){
        const size_t end=water.size();
        for(;first<end;++first)for(int i:nearTiles(water[first])){
            if(seen[i]||!visible(w,w.active,i))continue;
            seen[i]=true;
            const auto& t=w.tiles[i];
            if(t.terrain!=6||t.ship>=0)continue;
            if(t.owner>=0&&!w.ally(w.active,t.owner)&&!w.links[w.active][t.owner].open&&!navalEnemy(w,t.owner))continue;
            water.push_back(i);
        }
    }
    return water;
}
string sailCheck(const World& w,int from,int to){
    if(w.winner>=0)return "Campaign complete";
    if(!w.inside(from)||w.tiles[from].ship!=w.active)return "Choose your ship";
    if(w.tiles[from].sailed)return "Ship already acted this turn";
    if(from==to)return "Choose another hex";
    if(!visible(w,w.active,to))return "Choose a visible hex";
    const auto& target=w.tiles[to];
    if(target.ship>=0){
        if(!navalEnemy(w,target.ship))return "Can only fire on a ship at war with you";
        return distance(from,to)<=2?"":"Enemy ship beyond 2 hexes";
    }
    if(target.terrain!=6){
        if(!navalEnemy(w,target.side())||!target.army)return "Choose water or an enemy army at war with you";
        if(distance(from,to)!=1)return "Bombard only adjacent land";
        return target.army>1?"":"Bombardment must leave one defender";
    }
    if(distance(from,to)>5)return "Sail up to 5 hexes";
    auto water=sailingRange(w,from);
    return std::find(water.begin(),water.end(),to)!=water.end()?"":"No clear sea route. Check ships and borders.";
}
string sail(World& w,int from,int to){
    auto why=sailCheck(w,from,to);
    if(!why.empty())return why;
    auto& a=w.tiles[from];auto& b=w.tiles[to];
    string where=" at hex "+to_string(to+1)+".";
    if(b.ship>=0||b.terrain!=6){
        int defender=b.ship>=0?b.ship:b.side();
        a.sailed=true;
        string event;
        if(b.ship>=0){
            event=hitShip(b);
        }else{
            retain(b,b.army-1);
            if(b.ready>=0&&!troops(b,b.ready))b.ready=-1;
            event="Naval bombardment removed one troop";
        }
        hostilities(w,w.active,defender);
        notify(w,defender,event+where);notify(w,w.active,event+where);
    }else{
        b.ship=a.ship;b.hull=a.hull;b.sailed=true;
        a.ship=-1;a.hull=0;a.sailed=false;
        notify(w,w.active,"Ship arrived"+where);
    }
    sight(w);
    return "";
}
void fleetAI(World& w){
    if(w.winner>=0)return;
    for(int i=0;i<N;++i){
        if(w.tiles[i].ship!=w.active||w.tiles[i].sailed)continue;
        int shot=-1,priority=0,contact=-1;
        for(int j=0;j<N;++j){
            if(!visible(w,w.active,j))continue;
            const auto& t=w.tiles[j];
            bool ship=navalEnemy(w,t.ship);
            if(!ship&&!(t.army>1&&navalEnemy(w,t.side())))continue;
            int d=distance(i,j);
            if(contact<0||d<distance(i,contact))contact=j;
            int score=ship?5-t.hull:1;
            if(d<=(ship?2:1)&&score>priority){shot=j;priority=score;}
        }
        if(shot>=0){sail(w,i,shot);continue;}
        auto range=sailingRange(w,i);
        int dest=i;
        for(int j:range){
            if(contact>=0){
                if(distance(j,contact)<distance(dest,contact))dest=j;
            }else if(j!=i&&w.tiles[j].owner==w.active&&
                     (dest==i||distance(i,j)>distance(i,dest)))dest=j;
        }
        if(dest!=i)sail(w,i,dest);
    }
}
