// Included in Paint. The legend is passive. Only the dedicated requisition
// button takes a left click and right-clicks still pass through to terrain.
bool showRoutes()const{
    return !a.selected.empty()&&!a.drag&&!a.paused&&!a.help&&!a.build&&!a.planner.open()&&
        !a.crewPanel&&!a.spacePanel.open&&!a.passengers.open()&&!a.regiments&&!a.worksOpen&&
        !a.aimingNuke()&&!a.aimingSatellite()&&!a.relocating&&!a.profile.open&&
        !a.options&&!a.conditions&&!a.showArmy&&!a.combined&&!a.confirm&&a.game.winner<0;
}
void routePreview(){
    if(!showRoutes())return;
    auto& v=a.v;auto& g=a.game;
    int beacon=a.hoverBeacon();
    bool mini=!openField&&v.mini().has(a.mouse);
    if(!openField&&!mini&&(a.mouse.z<View::top||a.mouse.z>v.h-View::bottom))return;
    if(beacon<0&&a.hoverTarget())return;
    V target=beacon>=0?g.beacons[beacon].p:mini?v.miniWorld(a.mouse):v.world(a.mouse);
    if(sq(g.nav.bounds(target,1.5f)-target)>.0001f)return;
    if(auto* worker=a.first();worker&&worker->k==Engineer&&a.selected.size()==1&&!mini){
        for(auto& tile:g.pulses)if(tile.side&&sq(tile.p-target)<2.25f){
            V at=v.screen(tile.p,g.nav.height(tile.p));
            at.x=clamp(at.x,128.f,v.w-128);at.z=clamp(at.z+36,98.f,v.h-200);
            box({at.x-124,at.z-15,248,30},deep,.96f,3);
            center(at,"Right-click to disarm   /   4s recharge",13,gold,2,240);
            return;
        }
    }
    vector<Approach> members;
    auto reach=a.selectionReach(target,beacon<0?0:Beacon::radius,&members);
    if(members.empty()||(reach.count()==1&&!reach.lift&&!reach.blocked&&beacon<0))return;
    // One representative track per movement domain avoids hundreds of
    // overlapping strokes. Every member still gets an individual marker.
    struct Row {int count=0;string first,reason;Kind kind=MeshCount;bool mixed=false;float eta=0;};
    Row rows[4];
    bool traced[Reef+1]{};
    float detour[Reef+1]{};
    const Color colors[]={green,gold,ice,red};
    const char* labels[]={"Direct","Lift","Air only","Blocked"};
    auto point=[&](V p){return v.screen(p,g.nav.height(p)+.12f);};
    for(const auto& item:members){
        const auto& e=*item.unit;
        auto domain=e.type().domain;
        int index=int(item.route);
        Row& row=rows[index];++row.count;
        if(row.kind==MeshCount){row.kind=e.k;row.first=e.title();}
        else if(e.k!=row.kind||row.first!=e.title())row.mixed=true;
        V start=point(item.from);
        Color tint=colors[index];
        if(!item.aboard){
            ring(start,6,deep,0,.88f);
            if(item.route==Access::Blocked){
                line(start-V{3,3},start+V{3,3},red,2);
                line(start-V{3,-3},start+V{3,-3},red,2);
            }else if(item.route==Access::Ferry)diamond(start,4,gold);
            else ring(start,3,tint,0);
        }
        if(item.route==Access::Blocked){
            string reason=e.k==Behemoth?"Too heavy to lift":domain==Sea?"Needs connected water":
                domain==Shallow?"Deep water":domain==Reef?"No reef crossing":"Needs dry land";
            if(row.reason.empty())row.reason=reason;
            else if(row.reason!=reason)row.reason="Incompatible terrain";
            continue;
        }
        bool flight=item.route==Access::Ferry;
        // A lift and a flyover each need an independent line even though
        // both can go directly over water.
        if(flight?row.count==1:!traced[domain]){
            auto path=a.routeChart.trace(g.nav,flight?Air:domain,item.from,item.goal);
            float length=0;
            for(size_t i=1;i<path.size();++i){
                V from=point(path[i-1]),to=point(path[i]);
                length+=dist(path[i-1],path[i]);
                line(from,to,deep,3.8f,.7f);
                line(from,to,tint,1.8f,.95f);
                if(i+1<path.size()&&dist(from,to)>14)ring(to,2.6f,tint,0);
            }
            if(!flight){
                traced[domain]=true;
                detour[domain]=max(1.f,length/max(1.f,dist(item.from,item.goal)));
            }
            ring(point(item.goal),7,tint,2);
        }
        float speed=flight?spec[Ferry].speed:e.type().speed;
        row.eta=max(row.eta,dist(item.from,item.goal)*(flight?1.f:detour[domain])/max(1.f,speed));
    }
    // Expanded outpost help already has the breakdown. Keep the map
    // visible behind it, including the actual terrain tracks.
    if(!openField&&beacon>=0)return;
    int lines=0;
    for(auto& row:rows)if(row.count)++lines;
    float height=36+lines*23.f;
    float x=openField?14.f:v.w*.5f-178,y=v.h-(openField?91.f:306.f)-height;
    if(openField&&Rect{x,y,356,height}.has(a.mouse))y=48;
    box({x,y,356,height},deep,.94f,4);outline({x,y,356,height},edge);
    text(x+12,y+16,beacon<0?"ROUTE":"POST   "+string(1,char('A'+beacon)),12,white,2);
    text(x+116,y+16,reach.lift?"TRAVEL   /   EXCLUDES WAIT":"EST. TRAVEL TIME",12,muted,2,227,2);
    line({x+12,y+30},{x+344,y+30},edge);
    float at=y+44;
    for(int i=0;i<4;++i){
        const Row& row=rows[i];
        if(!row.count)continue;
        string label=row.first;
        if(row.mixed)label+=" + others";
        text(x+12,at,num(row.count)+"  "+labels[i],13,colors[i],2,88);
        text(x+103,at,label,13,white,1,i==3?112.f:186.f);
        text(x+214,at,i==3?row.reason:"~"+duration(ceilf(row.eta)),i==3?12:14,colors[i],i==3?1:4,130,2);
        at+=23;
    }
}
void liftDispatch(){
    if(a.drag||a.paused||a.help||a.build||a.school.active()||a.planner.open()||a.crewPanel||
       a.aimingNuke()||a.aimingSatellite()||a.relocating||a.game.winner>=0)return;
    auto& g=a.game;
    auto plan=planLift(g);
    if(plan.passengers.empty())return;
    float x=openField?a.v.w-388:a.v.w*.5f-187;
    float y=a.v.h-(openField?69.f:301.f);
    box({x,y,374,58},deep,.96f,4);box({x,y,3,58},gold);
    text(x+14,y+17,num(plan.passengers.size())+" awaiting pickup",15,white,2,183);
    string line2=num(plan.seats)+" seats   /   "+num(plan.queued)+" queued";
    if(plan.shortfall()&&(!plan.ramps.empty()||!plan.lines.empty())){
        int ships=plan.lines.empty()?0:plan.flights();
        int cost=ships*int(spec[Ferry].cost);
        int seats=transportSeats(LandingShip);
        int ramps=min(int(plan.ramps.size()),(plan.shortfall()+seats-1)/seats);
        if(cost)line2=num(ships)+" aircraft   /   "+num(cost)+" M";
        else line2=num(ramps)+" landing carrier"+string(ramps==1?"":"s")+"   /   Free";
        btn({x+191,y+10,173,38},RequestLift,"Request lift    Ctrl+L",
            "Send idle landing carriers first, then queue missing dropships at normal cost",true);
    }else{
        string status=plan.shortfall()||plan.eta<0?plan.obstacle:"First ETA  ~"+duration(ceilf(plan.eta));
        text(x+184,y+29,status,14,plan.shortfall()?gold:ice,2,178,2);
    }
    text(x+14,y+40,line2,13,gold,1,177);
}
