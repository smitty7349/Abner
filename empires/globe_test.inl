// Cross-check the distance formula against the actual shortest paths on
// both row parities. These checks run alongside the seeded geography sweep.
void globeTests(){
    for(int size=3;size<MapSizes;++size){
        World w;start(w,11377,0,2,2,false,1,size);
        for(int row:{0,1,w.rows/2,w.rows-1}){
            int from=w.index(0,row);
            std::vector<int> queue{from},cost(N,-1);
            cost[from]=0;
            for(size_t p=0;p<queue.size();++p){
                int i=queue[p];
                assert(w.distance(from,i)==cost[i]&&w.distance(i,from)==cost[i]);
                for(int j:w.nearTiles(i)){
                    assert(w.inside(j)&&w.distance(i,j)==1);
                    if(cost[j]<0){cost[j]=cost[i]+1;queue.push_back(j);}
                }
            }
            assert(queue.size()==size_t(w.cols*w.rows));
            assert(w.nearTiles(from).size()==size_t(row==0||row==w.rows-1?4:6));
        }
        assert(w.index(w.cols,0)==0&&w.index(-1,0)==w.cols-1&&w.index(0,-1)<0&&w.index(0,w.rows)<0);
        Camera c{635,48,37,w.cols,549};
        for(int y=0;y<w.rows;++y)for(int x=0;x<w.cols;++x){
            int i=w.index(x,y);
            auto p=center(c,i);
            assert(pick(c,p.x,p.y)==i);
        }
        const int a=w.index(0,18),b=w.index(-1,18);
        for(int i:{a,b}){
            auto& t=w.tiles[i];t={};t.owner=0;t.district=w.home(0);t.improvement=Road;
        }
        auto& source=w.tiles[a];auto& dest=w.tiles[b];
        source.army=2;source.workers=1;sight(w);
        assert(roadLink(w,a,b)&&Routes(w,a,1,false).cost[b]==1);
        order(w,MoveWorker,a,b);assert(dest.workers==1);
        order(w,Improve,b,Crops);assert(dest.road()&&dest.improvement==Crops);
        dest={};dest.camp=1;dest.workers=2;dest.settlers=1;
        sight(w);
        assert(visible(w,0,b)&&visible(w,1,a));
        w.teams=true;blocked(w,Assault,a,b);w.teams=false;
        auto& treaty=w.links[0][1];
        treaty.peace=2;blocked(w,Assault,a,b);treaty.peace=0;
        treaty.open=treaty.trade=5;w.links[1][0]=treaty;
        blocked(w,March,a,b);blocked(w,Delegate,a,b);
        auto rng=w.rng;
        order(w,Assault,a,b);
        assert(treaty.war&&w.links[1][0].war&&!treaty.open&&!treaty.trade);
        assert(w.rng==rng&&dest.army==2&&!dest.veteran&&dest.side()==0);
        assert(dest.workers==2&&dest.settlers==1&&!buildsLeft(dest)&&!deployable(dest,Settler));
        advance(w);advance(w);
        assert(buildsLeft(dest)==6&&deployable(dest,Settler)==1);
        // A full lap in the open polar sea, including east-to-west travel.
        auto& boat=w.tiles[0];boat.ship=0;boat.hull=hullMax(Destroyer);boat.vessel=Destroyer;
        sight(w);
        for(int x=0;x<w.cols;++x){
            int next=w.index(x+1,0);
            assert(visible(w,0,next)&&sail(w,x,next).empty()&&w.tiles[next].ship==0);
            w.tiles[next].sailed=false;
        }
        auto& hidden=w.tiles[w.index(-2,0)];hidden.ship=1;hidden.vessel=Submarine;hidden.submerged=true;
        sight(w);assert(shipVisible(w,0,w.index(-2,0)));
        w.tiles[0].vessel=Galley;assert(!shipVisible(w,0,w.index(-2,0)));
    }
    std::cout<<"Wrapped geography, distances, picking, supply, civilian capture, sailing and sonar passed.\n";
}
