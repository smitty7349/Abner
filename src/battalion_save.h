// Included by checkpoint.cpp in the archive's anonymous namespace.
template<class IO,class G>
void recordBattalions(IO& io,G& g){
    auto& plans=g.officer.battalions;
    auto onMap=[&](V p){return p.x>=0&&p.z>=0&&p.x<g.nav.W&&p.z<g.nav.H;};
    for(int i=1;i<=9;++i){
        auto& b=plans[i];
        io.blob(b.name,20);
        if(!b.active())continue;
        io(b.goal,b.rule,b.patrol,b.withdraw,b.reserve,b.priority,b.rally,b.rallied);
        require(b.valid()&&onMap(b.rally));
        for(int n:g.officer.wanted[i])require(!n);
    }
    for(auto& e:g.all){
        auto& d=e.duty;
        io(d.slot);
        if(!d.slot)continue;
        require(between(d.slot,1,9)&&plans[d.slot].active()&&!e.side&&!e.wing&&!e.experimental&&battalionKind(e.k));
        io(d.post,d.destination,d.joining,d.withdrawn,d.reverse,d.move,d.target);
        require(onMap(d.post)&&onMap(d.destination));
        require(between(d.target,0,g.serial)&&d.move>=Maneuver::None&&d.move<=Maneuver::Repair);
    }
}
