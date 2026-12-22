// Included inside Paint. Show the actual upstream link, not just proximity.
void logisticsMarks(){
    auto& g=a.game;auto& v=a.v;
    bool open=a.logisticsVisible();
    auto project=[&](V p){return v.screen(p,g.nav.height(p)+.45f);};
    for(auto& span:g.field.spans){
        Color tint=span.hp?(span.until?gold:ice):red;
        V p=project(span.center());
        if(open||v.overview()||v.scale()<6)line(project(span.a),project(span.b),tint,3,.88f);
        if(open||dist(a.mouse,p)<36){
            string status=span.hp?num(span.hp)+" HP":"Broken";
            if(span.until)status+="  /  "+num(ceilf((span.until-g.ticks)*dt))+"s";
            box({p.x-62,p.z-34,124,22},deep,.94f,3);
            center({p.x,p.z-23},status,13,tint,2,120);
        }
    }
    if(!open)return;
    for(auto& e:g.all)if(!e.side&&e.up()){
        V p=project(e.p);
        if(e.k==Truck){
            auto* base=g.get(e.suppliedBy);
            if(base){
                V from=project(base->p);
                line(from,p,deep,4,.85f);line(from,p,green,2);
                ring(p,FieldState::serviceRange*v.scale(),green,1,.54f,v.pitch);
            }
            diamond(p,6,base?green:gold);
        }else if(e.k==Depot&&!e.wet){
            ring(p,FieldState::linkRange*v.scale(),ice,1,.45f,v.pitch);
            ring(p,7,ice,2);
        }else if(e.suppliedBy)ring(p,5,green,2);
    }
    auto* e=a.first();
    if(!e||a.selected.size()!=1)return;
    if(e->k==Engineer&&g.field.nearbySpan(e->p,7)<0){
        auto s=g.field.survey(g.nav,e->p);
        if(sq(s.b-s.a)>0){
            V start=project(s.a),end=project(s.b);
            line(start,end,green,5,.8f);diamond(start,6,green);diamond(end,6,green);
        }
    }
    if(e->k==Arty&&!e->experimental){
        int index=g.field.nearbySpan(e->p,e->type().range,true);
        if(index>=0)line(project(e->p),project(g.field.spans[index].center()),red,2);
    }
}
void logisticsCard(){
    auto& g=a.game;
    int linked=0,trucks=0,supplied=0;
    for(auto& e:g.all)if(!e.side&&e.up()){
        if(e.k==Truck){++trucks;if(e.suppliedBy)++linked;}
        if(e.suppliedBy)++supplied;
    }
    static constexpr const char* wind[]={"E","SE","S","SW","W","NW","N","NE"};
    float x=14,y=156;
    box({x,y,348,174},deep,1,5);box({x,y,3,174},ice);
    text(x+14,y+20,"Field logistics",17,white,2,143);
    text(x+161,y+20,string("Wind  ")+wind[g.field.wind(g)],13,gold,2,78);
    btn({x+242,y+6,96,28},7200,"Close   Esc","Toggle with Ctrl+J",false,13);
    text(x+14,y+47,"Trucks linked   "+num(linked)+" / "+num(trucks)+"      Supplied   "+num(supplied),14,
         linked==trucks&&trucks?green:gold,2,322);
    text(x+14,y+68,"Land depot to flak truck    /    42 per link",13,white,1,322);
    text(x+14,y+87,"Armor within 18 of a linked truck reloads 15% sooner.",13,white,1,322);
    auto* e=a.first();
    int index=e?g.field.nearbySpan(e->p,7):-1;
    bool reinforce=index>=0&&g.field.spans[index].until;
    string hint=e&&e->k==Arty?"Siege artillery targets the closest bridge within 27.":
        "Stop one engineer at a channel up to 48 units wide.";
    text(x+14,y+111,hint,13,ice,1,322);
    btn({x+12,y+128,113,34},7201,"1  Pontoon 100","Deploy a pontoon for 90 seconds",false,13);
    btn({x+130,y+128,111,34},7202,reinforce?"2  Brace 140":"2  Steel 240",
        "Build or rebuild a permanent bridge. Reinforce an active pontoon for 140.",false,13);
    btn({x+246,y+128,92,34},7203,"3  Shell","Fire on the closest bridge in range",false,13);
}
