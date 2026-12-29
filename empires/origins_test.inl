static void originsTests(){
    for(int size=0;size<MapSizes;++size){
        std::array<int,Players> quadrants{};
        bool used[N]{};
        int unique=0;
        for(int seed=1;seed<=48;++seed){
            const int players=2+seed%3;
            const bool teams=players==4&&seed%2;
            World w,replay;
            start(w,seed,seed/3%3,players,1,teams,1,size,true);
            start(replay,seed,seed/3%3,players,1,teams,1,size,true);
            assert(w.uncharted&&w.origins==replay.origins);
            for(int i=0;i<w.endIndex();++i){
                assert(w.tiles[i].terrain==replay.tiles[i].terrain);
                assert(w.tiles[i].resource==replay.tiles[i].resource);
            }
            const auto flood=[&](int first,bool sea){
                std::array<bool,N> reached{};
                std::vector<int> frontier{first};
                assert(w.inside(first)&&(w.tiles[first].terrain==6)==sea);
                reached[first]=true;
                for(size_t k=0;k<frontier.size();++k)for(int j:w.nearTiles(frontier[k])){
                    if(reached[j]||(w.tiles[j].terrain==6)!=sea)continue;
                    reached[j]=true;
                    frontier.push_back(j);
                }
                return reached;
            };
            auto continent=flood(w.home(0),false),ocean=flood(0,true);
            for(int i=0;i<w.endIndex();++i)if(w.inside(i)){
                assert(continent[i]==(w.tiles[i].terrain!=6));
                if(w.wraps())assert(ocean[i]||continent[i]);
            }
            for(int s=0;s<Players;++s){
                const int h=w.home(s);
                assert(w.inside(h)&&continent[h]);
                quadrants[s]|=1<<((h%Cols>=w.cols/2)+2*(h/Cols>=w.rows/2));
                if(!s&&!used[h]){++unique;used[h]=true;}
                for(int r=0;r<s;++r)assert(w.distance(h,w.home(r))>=6);
                const int out=h%Cols<w.cols/2?-1:1;
                assert(w.tiles[h+out].terrain==4&&ocean[h+2*out]);
                if(s>=players)continue;
                assert(land(w,s)==7&&capital(w,s)==h);
                bool grain=false,iron=false;
                for(int j:w.nearTiles(h)){
                    grain|=w.tiles[j].resource==1;
                    iron|=w.tiles[j].resource==2;
                }
                assert(grain&&iron);
                for(int r=0;r<players;++r)if(!w.ally(s,r)){
                    assert(!w.met(s,r));
                    assert(!visible(w,r,h)&&!(w.tiles[h].seen&(1<<r)));
                    for(int j:w.nearTiles(h))assert(!visible(w,r,j)&&!(w.tiles[j].seen&(1<<r)));
                }
            }
        }
        assert(unique>=12);
        for(int mask:quadrants)assert(mask==15);
    }
}
