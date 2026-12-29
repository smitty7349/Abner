static void storage14Tests(){
    const auto dir=fs::path("tmp")/("empire-v14-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    assert(fs::create_directories(dir));
    const auto file=dir/"campaign.sav";
    World w,copy;
    auto restore=[&](const World& source,bool asV13=false){
        assert(save(source,file.wstring()));
        if(asV13){
            auto data=bytes(file);
            assert(data.find("EMPIRES-14 ")==0);
            data.replace(8,2,"13");
            std::ofstream(file,std::ios::binary)<<data;
        }
        return load(copy,file.wstring());
    };
    for(int size=0;size<MapSizes;++size){
        start(w,7283,1,3,2,false,1,size,true);
        assert(restore(w)&&copy.uncharted&&copy.origins==w.origins);
        assert(!copy.met(0,1)&&!copy.met(1,2));
        // The contact outlasts direct sight. Use a nonconsecutive pair.
        w.contacts[0]=1<<2;w.contacts[2]=1;
        assert(restore(w)&&copy.contacts==w.contacts&&copy.met(0,2)&&copy.met(2,0)&&!copy.met(1,2));
        for(int a=0;a<w.players;++a){
            assert(copy.home(a)==w.home(a)&&copy.tiles[copy.home(a)].owner==a);
            assert(copy.tiles[copy.home(a)].seen==w.tiles[w.home(a)].seen);
        }
    }
    assert(!restore(w,true)); // v13 has no tagged record.
    auto reject=[&](const World& bad){
        assert(!restore(bad));
        assert(copy.uncharted&&copy.origins==w.origins&&copy.contacts==w.contacts);
    };
    for(int origin:{-1,N,w.origins[1]}){
        auto bad=w;bad.origins[0]=origin;reject(bad);
    }
    for(int mask:{-1,0,5,8}){
        auto bad=w;bad.contacts[0]=mask;reject(bad);
    }
    auto leaked=w;leaked.links[0][1].intel=2;reject(leaked);
    auto absent=w;absent.contacts[3]=1;reject(absent);
    start(w,2197,0,4,1,true,1,0,true);
    assert(restore(w)&&copy.met(0,1)&&!copy.met(0,2));
    auto allies=w;allies.contacts[0]=2;allies.contacts[1]=1;reject(allies);
    // Reopening an old campaign preserves familiar positions and relations.
    start(w,2197,0,4,1,false,1,0,false);
    assert(restore(w,true)&&!copy.uncharted&&copy.home(0)==home&&copy.met(0,3));
    w=copy;
    assert(restore(w)&&!copy.uncharted&&copy.home(0)==home&&copy.met(0,3));
    fs::remove(file);fs::remove(dir);
}
