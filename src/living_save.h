// Appended to the existing checkpoint after units, cover and flow keys.
template<class IO,class G>void recordLiving(IO& io,G& g){
    auto& field=g.field;
    auto inside=[&](V p,int inset=0){
        return p.x>=inset&&p.z>=inset&&p.x<g.nav.W-inset&&p.z<g.nav.H-inset;
    };
    io.list(field.spans,FieldState::spanLimit,[&](auto& s){
        io(s.a,s.b,s.hp,s.until);
        require(inside(s.a,2)&&inside(s.b,2));
        int a=g.nav.cell(s.a),b=g.nav.cell(s.b);
        require(!sq(g.nav.pos(a)-s.a)&&!sq(g.nav.pos(b)-s.b));
        require(a<b&&(s.a.x==s.b.x||s.a.z==s.b.z));
        require(between(int(dist(s.a,s.b)),4,FieldState::spanLength));
        require(g.nav.depth[a]>.58f&&g.nav.depth[b]>.58f);
        require(between(s.hp,0,s.until?100:260));
        require(!s.until||(s.hp&&between(s.until-g.ticks,1,FieldState::pontoonTicks)));
    });
    io.list(field.flames,FieldState::flameLimit,[&](auto& f){
        io(f.cell,f.until,f.source);
        require(between(f.cell,0,g.nav.N-1)&&g.cover[f.cell].spent);
        require(between(f.until-g.ticks,1,FieldState::burnTicks)&&between(f.source,0,g.players-1));
    });
    io.list(field.scars,FieldState::scarLimit,[&](auto& s){
        io(s.p,s.radius);
        require(inside(s.p)&&(s.radius==2.5f||s.radius==nukeRadius));
        if constexpr(!std::is_const_v<G>)field.mark(g,s,1);
    });
    if constexpr(!std::is_const_v<G>){
        if(!field.spans.empty())field.routes(g,true);
        field.supply(g);
    }
}
