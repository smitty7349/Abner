// Included by world.cpp. Plan with a commander's chart, never the full map.
static int exploreDestination(World& w,int from,int range,int radius){
    const int side=w.active,bit=1<<side;
    if(!w.inside(from)||w.tiles[from].side()!=side||range<=0)return -1;

    World chart;
    chart.cols=w.cols;chart.rows=w.rows;chart.active=side;chart.teams=w.teams;
    // Honor reciprocal passage. Auto exploration never chooses a war corridor.
    for(int r=0;r<w.players;++r)chart.links[side][r].open=w.links[side][r].open;
    std::array<bool,N> live{},known{},danger{};
    for(int i=0;i<w.endIndex();++i)if(w.inside(i)){
        auto& t=w.tiles[i];
        live[i]=visible(w,side,i);
        known[i]=live[i]||(t.seen&bit);
        // Don't head back to the same border each time it leaves sight.
        // A fresh observation replaces the report, even if the guard left.
        if(live[i]){
            const bool rival=!w.ally(side,t.side())&&!t.openLand()&&t.terrain!=6;
            t.chartBlocks=(t.chartBlocks&~bit)|(rival?bit:0);
            t.chartGuards=(t.chartGuards&~bit)|(rival&&t.army?bit:0);
        }
        if(known[i]&&(t.chartGuards&bit))
            for(int j:w.nearTiles(i))danger[j]=true;
    }
    // Only currently visible safe land can form this turn's route. Friendly
    // formations allow passage but cannot absorb an exploration party.
    for(int i=0;i<w.endIndex();++i){
        auto& cell=chart.tiles[i];
        cell.terrain=6;
        if(!live[i]||(danger[i]&&i!=from))continue;
        const auto& t=w.tiles[i];
        if(w.ally(side,t.side())||t.openLand()||(t.owner>=0&&w.links[side][t.owner].open))cell=t;
    }
    Routes reach(chart,from,range);
    auto stop=[&](int i){
        const auto& t=chart.tiles[i];
        return i!=from&&reach.previous[i]&&!t.army&&(t.side()==side||t.openLand());
    };
    auto discoveries=[&](int i){
        Tile post=chart.tiles[i];post.army=1;
        const int r=(post.pop?max(3,radius):radius)+ground(post).sight;
        int gain=0;
        for(int y=max(0,i/Cols-r);y<=min(w.rows-1,i/Cols+r);++y)
            for(int x=i%Cols-r;x<=i%Cols+r;++x){
                int j=w.index(x,y);if(j<0)continue;
                if(!known[j]&&w.distance(i,j)<=r)++gain;
            }
        return gain;
    };
    int best=-1,gain=0;
    for(int i=0;i<w.endIndex();++i)if(stop(i)){
        int n=discoveries(i);
        if(n&&(best<0||n>gain||(n==gain&&reach.cost[i]<reach.cost[best]))){best=i;gain=n;}
    }
    if(best>=0)return best;

    // Out of sight, use charted terrain and previous reports. Replan at each turn and approach
    // the nearest useful lookout by the last safe stop along its path.
    for(int i=0;i<w.endIndex();++i)if(known[i]&&!live[i]&&!danger[i]&&!(w.tiles[i].chartBlocks&bit))
        chart.tiles[i].terrain=w.tiles[i].terrain;
    Routes onward(chart,from,N);
    int shortest=2*N+1;
    for(int i=0;i<w.endIndex();++i){
        if(i==from||!onward.previous[i]||onward.cost[i]>shortest)continue;
        const auto& t=chart.tiles[i];
        if(t.army||(t.side()!=side&&!t.openLand()))continue;
        int n=discoveries(i);
        if(!n||(onward.cost[i]==shortest&&n<=gain))continue;
        int step=i;
        while(step!=from&&!stop(step))step=onward.previous[step]-1;
        if(step==from)continue;
        best=step;gain=n;shortest=onward.cost[i];
    }
    return best;
}
