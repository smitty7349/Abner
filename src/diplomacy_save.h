// Included inside checkpoint.cpp. Validate both directions before committing a record.
template<class IO,class G>
void recordDiplomacy(IO& io,G& g){
    auto& p=g.pact;
    io(p.side,p.until,p.objective,p.squad);
    if(!p.side){
        require(!p.until&&p.objective==-1&&p.squad==Pact{}.squad);
        return;
    }
    require(between(p.side,1,g.players-1)&&g.bots[p.side]&&
            between(p.until,Pact::duration,g.ticks+Pact::duration)&&p.until+Pact::cooldown>g.ticks);
    require(between(p.objective,-1,int(g.beacons.size())-1));
    if(p.sent())require(g.players>2&&p.active(g.ticks));
    else require(p.objective==-1);
    for(size_t i=0;i<p.squad.size();++i){
        int id=p.squad[i];
        if(!id)continue;
        require(between(id,1,g.serial)&&(!i||p.squad[i-1]));
        for(size_t j=0;j<i;++j)require(p.squad[j]!=id);
        // Dead responders may already have left the live entity list.
        for(const auto& u:g.all)if(u.id==id)require(u.side==p.side&&trainedUnit(u.k)&&u.type().damage&&!transport(u.k));
    }
}
