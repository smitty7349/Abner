// Aircraft stay at their home airbase. Only the sortie is spent.
int flightRange(const Tile& base,int project){
    if(project!=Fighters&&project!=Bombers)return 0;
    return (project==Fighters?5:7)+(base.has(AirCommand)?2:0);
}
static bool flightReady(const Tile& base,int project){
    if(!base.pop||!base.has(Airbase)||base.damage)return false;
    int slots=hangarCapacity(base);
    return project==Fighters?base.fightersUsed<min(slots,base.fighters):
           project==Bombers&&base.bombersUsed<min(slots,base.bombers);
}
// Check sight before looking at the forces. This also applies to the
// bomber's surrounding hexes and the AI's estimate of a strike's value.
static int strikeValue(const World& w,int i){
    if(!visible(w,w.active,i))return 0;
    const auto& t=w.tiles[i];
    if(t.ship>=0)return navalEnemy(w,t.ship)?(t.hull==1?4:2):0;
    return t.army>1&&navalEnemy(w,t.side())?(t.pop?2:1):0;
}
string flightCheck(const World& w,int from,int to,int project){
    if(w.winner>=0)return "Campaign complete";
    if(!w.inside(from)||w.tiles[from].owner!=w.active||!w.tiles[from].pop)return "Choose your airbase";
    const auto& base=w.tiles[from];
    const int range=flightRange(base,project);
    if(!range)return "Choose fighters or bombers";
    if(!base.has(Airbase))return "Build an airbase first";
    if(base.damage)return "Repair the airbase first";
    if(!flightReady(base,project))return project==Fighters?"No fighter ready":"No bomber ready";
    if(!visible(w,w.active,to))return "Scout the target first";
    if(distance(from,to)>range)return "Flight range is "+to_string(range)+" hexes";
    if(!strikeValue(w,to)){
        const auto& t=w.tiles[to];
        if(t.ship<0&&t.army==1&&navalEnemy(w,t.side()))return "Air strikes must leave one defender";
        return "Choose a ship or army belonging to a nation at war with you";
    }
    return "";
}
string fly(World& w,int from,int to,int project){
    auto why=flightCheck(w,from,to,project);
    if(!why.empty())return why;
    auto& base=w.tiles[from];
    const bool bombing=project==Bombers;
    if(bombing){
        ++base.bombersUsed;
        // Only resolution can reveal an interception. Do not expose the
        // interceptor's location or spend its owner's next offensive action.
        for(int i=0;i<N;++i){
            auto& guard=w.tiles[i];
            if(!navalEnemy(w,guard.owner)||guard.intercepted||!flightReady(guard,Fighters)||distance(i,to)>3)continue;
            guard.intercepted=true;
            notify(w,guard.owner,"Fighters intercepted a bomber near hex "+to_string(to+1)+".");
            notify(w,w.active,"Bomber intercepted. It returned to base without striking.");
            return "";
        }
    }else ++base.fightersUsed;
    int losses=0,hits=0,sunk=0;
    std::array<bool,Players> struck{};
    auto strike=[&](int i){
        if(!strikeValue(w,i))return;
        auto& t=w.tiles[i];
        int side=t.ship>=0?t.ship:t.side();
        if(!struck[side]){hostilities(w,w.active,side);struck[side]=true;}
        string result;
        if(t.ship>=0){
            ++hits;
            if(--t.hull==0){++sunk;t.ship=-1;t.sailed=false;result="Ship sunk";}
            else result="Ship lost 1 hull";
        }else{
            ++losses;retain(t,t.army-1);
            if(t.ready>=0&&!troops(t,t.ready))t.ready=-1;
            result="One troop lost";
        }
        notify(w,side,result+" in air strike at hex "+to_string(i+1)+".");
    };
    strike(to);
    if(bombing)for(int i:nearTiles(to))strike(i);
    sight(w);
    string report=string(bombing?"Bomber":"Fighter")+" returned. Enemy losses";
    if(losses)report+="  /  "+to_string(losses)+(losses==1?" troop":" troops");
    if(hits)report+="  /  "+to_string(hits)+" hull";
    if(sunk)report+="  /  "+to_string(sunk)+(sunk==1?" ship sunk":" ships sunk");
    notify(w,w.active,report);
    return "";
}
void airAI(World& w){
    if(w.winner>=0)return;
    for(int from=0;from<N;++from){
        const auto& base=w.tiles[from];
        if(base.owner!=w.active||!base.pop)continue;
        for(int project:{Bombers,Fighters})while(flightReady(base,project)){
            int best=-1,score=0;
            for(int i=0;i<N;++i){
                if(distance(from,i)>flightRange(base,project))continue;
                int value=strikeValue(w,i);
                if(!value)continue;
                if(project==Bombers)for(int j:nearTiles(i))value+=strikeValue(w,j);
                if(value>score){score=value;best=i;}
            }
            if(best<0||!fly(w,from,best,project).empty())break;
        }
    }
}
