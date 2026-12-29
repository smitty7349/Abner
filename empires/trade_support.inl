// Support is evaluated at order time. A lost link stops new orders and
// passive income, without invalidating work the city has already accepted.
int projectPopulation(int p){
    if(p==WeatherNet||p==ClimateLab)return 1;
    for(auto& line:buildingLines){
        if(line[1]==p)return 2;
        if(line[2]==p)return 3;
    }
    return 1;
}

CitySupport citySupport(const World& w,int i){
    CitySupport result;
    if(!w.inside(i))return result;
    const auto& town=w.tiles[i];
    int side=town.owner;
    auto operational=[](const Tile& t){return t.pop&&!t.damage&&!t.raid;};
    if(side<0||!operational(town))return result;

    // Follow only domestic roads and navigable port links. Never cross an
    // open border or lend something the supplier is itself borrowing.
    std::array<bool,N> visited{};
    std::vector<int> path{i};
    visited[i]=true;
    bool crossedSea=false;
    for(size_t k=0;k<path.size();++k){
        int at=path[k];
        const auto& t=w.tiles[at];
        if(t.pop&&!operational(t))continue;
        if(at!=i&&t.pop){
            for(auto& line:buildingLines)for(int p:line)
                if(result.source[p]<0&&t.has(p))result.source[p]=at;
        }
        for(int j:w.nearTiles(at)){
            const auto& next=w.tiles[j];
            if(visited[j]||next.owner!=side||next.terrain==6||!roadLink(w,at,j))continue;
            visited[j]=true;path.push_back(j);
        }
        if(!crossedSea&&t.pop&&t.has(Harbor)&&w.civ[side].knows(Sailing)){
            crossedSea=true;
            for(int j=0;j<w.endIndex();++j){
                const auto& port=w.tiles[j];
                if(visited[j]||port.owner!=side||!operational(port)||!port.has(Harbor))continue;
                visited[j]=true;path.push_back(j);
            }
        }
    }
    // Foreign trade is capital-to-capital and limited to civilian services.
    int seat=capital(w,side);
    if(seat<0||!visited[seat]||!operational(w.tiles[seat]))return result;
    for(int other=0;other<w.players;++other){
        if(other==side)continue;
        const auto& a=w.links[side][other];
        const auto& b=w.links[other][side];
        if(!a.trade||!b.trade||a.war||b.war||a.embargo||b.embargo)continue;
        int partner=capital(w,other);
        if(partner<0||!operational(w.tiles[partner]))continue;
        for(auto& line:services)for(int p:{line.first,line.second,line.third}){
            if(result.source[p]<0&&w.tiles[partner].has(p))result.source[p]=partner;
        }
    }
    return result;
}

static void addServiceIncome(const World& w,int i,Yield& y){
    const auto support=citySupport(w,i);
    for(auto& line:services)if(support.next(w.tiles[i],line))y.*(line.yield)+=line.amount;
}
