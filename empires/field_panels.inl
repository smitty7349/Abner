// Included by main.cpp inside namespace empire. All positions are logical pixels.
void Client::selectKind(int k){
    if(!w.inside(selection)||w.tiles[selection].side()!=w.active)return;
    if(k>=0&&!troops(w.tiles[selection],k)){toast("No "+string(unitNames[k])+" here.");return;}
    detachment=k==detachment?-1:k;target=-1;
}
void Client::nextUnit(int kind){
    for(int step=1;step<=N;++step){
        int i=(selection+step)%N;
        if(w.tiles[i].side()!=w.active||!deployable(w.tiles[i],kind))continue;
        focus(i);detachment=kind;return;
    }
    toast(kind==Worker?"Train a worker in a city with T.":"No troops in the field. Train troops with T.");
}
Action Client::mapAction(int to,bool shift,bool ctrl)const{
    auto& t=w.tiles[to];
    if(detachment==Worker)return shift?Pave:MoveWorker;
    if(t.side()==w.active||t.openLand())return shift?MarchOne:ctrl?MarchReserve:March;
    return shift?AssaultOne:ctrl?AssaultReserve:Assault;
}
// A distant order takes one leg. Never trespass, buy land or silently
// merge the moving column into a garrison at an intermediate stop.
int Client::marchStop(int to,const Routes& reach,bool paving)const{
    auto& targetTile=w.tiles[to];
    if(reach.previous[to]||(targetTile.side()!=w.active&&!targetTile.openLand()))return to;
    auto& source=w.tiles[selection];
    if(!paving&&source.has(Harbor)&&w.tiles[to].has(Harbor)&&w.civ[w.active].knows(Sailing))return to;
    auto path=marchPath(w,selection,to,N,detachment==Worker);
    for(auto it=path.rbegin();it!=path.rend();++it){
        auto& t=w.tiles[*it];
        if(*it!=selection&&reach.previous[*it]&&(detachment==Worker?t.owner==w.active&&t.workers<6:
            !t.army&&(t.owner==w.active||t.openLand())))
            return *it;
    }
    return to;
}
void Client::beginGather(){
    if(!w.inside(selection)||w.tiles[selection].side()!=w.active){toast("Select a friendly destination first.");return;}
    if(!w.ap){toast("Gather needs one order. End your turn to refresh orders.");return;}
    if(w.tiles[selection].army>=99){toast("This army is full. Choose a destination below 99 troops.");return;}
    if(detachment==Worker)detachment=-1;
    wheelTarget=0;target=-1;message.clear();gathering=true;
}
Gathering Client::gatherArea(bool commit){
    std::vector<int> candidates;
    if(commit||drag==4){
        if(std::hypot(mouse.x-down.x,mouse.y-down.y)<=5)candidates.push_back(pick(cam,mouse.x,mouse.y));
        else{
            Rect view{0,80,hidden?1440.f:1098.f,737};
            Rect area{min(down.x,mouse.x),min(down.y,mouse.y),fabsf(mouse.x-down.x),fabsf(mouse.y-down.y)};
            for(int i=0;i<N;++i){
                if(!w.inside(i)||w.tiles[i].side()!=w.active||!w.tiles[i].army)continue;
                Pt p=center(cam,i);
                if(view.has(p)&&area.has(p))candidates.push_back(i);
            }
        }
    }
    return gather(w,selection,candidates,detachment,commit);
}
void Client::drawGather(const Gathering& group){
    Pt end=center(cam,selection);
    auto& dest=w.tiles[selection];
    string kind=detachment<0?"All troops":unitNames[detachment];
    routeHint="Gather    /    "+kind+"    /    "+num(dest.army)+" + "+num(group.moved)+" = "+num(group.stack.army)
             +" troops    /    "+num(group.exposed)+" exposed    /    "+num(group.skipped)+" skipped";
    if(drag==4){
        Rect area{min(down.x,mouse.x),min(down.y,mouse.y),fabsf(mouse.x-down.x),fabsf(mouse.y-down.y)};
        box(area,mint,.13f);border(area,bg,4);border(area,mint,2);
        for(int i:group.sources){
            auto p=center(cam,i);
            dot(p.x,p.y,cam.r*.69f,bg,4);
            dot(p.x,p.y,cam.r*.69f,mint,2);
        }
    }
    dot(end.x,end.y,cam.r*.78f,bg,5);dot(end.x,end.y,cam.r*.78f,gold,3);
    float x=clamp(end.x-71,4.f,hidden?1294.f:952.f),y=clamp(end.y-cam.r*.82f-35,84.f,778.f);
    box({x,y,142,32},gold);
    text(x,y+16,142,"Gather here   "+num(group.stack.army),15,ink,1,1);
}
void Client::gatherPanel(const Gathering& group){
    auto& dest=w.tiles[selection];
    box({1098,81,342,736},navy);line(1098,80,1098,817);
    text(1124,120,288,"GATHER    /    1 ORDER",15,gold,1);
    text(1124,166,288,detachment<0?"All troops":unitNames[detachment],30,paper,2);
    text(1124,208,288,"Drag over friendly soldiers. Release to bring them to the gold circle.",17,paper,0,0,81);
    box({1124,309,290,137},bg);
    text(1140,336,258,"COMBINED TROOPS",14,muted,1);
    text(1140,375,258,num(dest.army)+" + "+num(group.moved)+" = "+num(group.stack.army),29,mint,2);
    text(1140,419,258,"Field attack    "+num(fieldAttack(w,dest))+"  to  "+num(fieldAttack(w,group.stack)),17,paper,1);
    text(1124,495,288,num(group.exposed)+" tiles left unguarded",19,group.exposed?gold:paper,1);
    text(1124,531,288,num(group.skipped)+" groups out of reach or full",16,muted);
    line(1124,569,1414,569);
    text(1124,599,288,"Workers stay. You keep your land, but rivals can take exposed tiles without a fight.",16,paper,0,0,91);
    text(1124,700,288,"Nearest troops join first, up to 99. For a safer rally, cancel and press A to leave a guard at each source.",16,muted,0,0,101);
}
void Client::finishGather(){
    gathering=false;
    auto result=gatherArea(true);
    if(!result.moved){toast("No matching troops could reach this tile. No order spent.");return;}
    toast("Gathered "+num(result.moved)+"    /    "+num(result.stack.army)+" troops    /    "+num(result.exposed)+
          " exposed    /    "+num(result.skipped)+" skipped    /    1 order used");
    if(w.winner>=0){enter();saveTurn();}
}
void Client::mapOrders(int hovered){
    if(!w.inside(selection)||w.tiles[selection].side()!=w.active||!w.ap)return;
    auto& origin=w.tiles[selection];
    if(!deployable(origin,detachment))return;
    bool worker=detachment==Worker;
    bool shift=!testing&&(GetKeyState(VK_SHIFT)&0x8000),ctrl=!testing&&(GetKeyState(VK_CONTROL)&0x8000);
    int range=moveRange(w,selection,detachment,mapAction(selection,shift,ctrl));
    Routes reach(w,selection,range,worker);
    auto ring=[&](Pt p,float radius,Color color,float alpha,float thickness){
        for(int k=0;k<6;++k){
            float a=k*pi/3,b=(k+1)*pi/3;
            line(p.x+radius*sinf(a),p.y-radius*cosf(a),p.x+radius*sinf(b),p.y-radius*cosf(b),color,thickness,alpha);
        }
    };
    for(int i=0;i<N;++i){
        if(i==selection||!visible(w,w.active,i)||w.tiles[i].terrain==6||((overview||detachment<0)&&i!=hovered))continue;
        Pt p=center(cam,i);if(p.x< -cam.r||p.x>1440+cam.r||p.y< -cam.r||p.y>900+cam.r)continue;
        int end=i==hovered?marchStop(i,reach,worker&&shift):i;
        auto request=mapAction(end,shift,ctrl),a=baseOrder(request);
        auto why=check(w,request,selection,end,detachment,&reach);
        if(!why.empty()){
            if(i==hovered)routeHint=why;
            continue;
        }
        Color color=a==Assault?red:a==Pave?gold:w.tiles[end].owner<0?paper:mint;
        ring(p,cam.r*.89f,color,hovered==i?1.f:.75f,hovered==i?3.f:1.6f);
        if(i!=hovered)continue;
        auto path=reach.path(end);
        bool port=path.empty();
        if(port)path={selection,end};
        Pt start=center(cam,selection);
        for(size_t k=1;k<path.size();++k){
            Pt next=center(cam,path[k]);
            line(start.x,start.y,next.x,next.y,bg,6,.8f);
            line(start.x,start.y,next.x,next.y,color,2.5f);
            dot(next.x,next.y,k+1==path.size()?5.f:3.f,color);
            start=next;
        }
        if(end!=i)ring(start,cam.r*.78f,gold,1.f,3);
        auto& dest=w.tiles[end];
        if(a==Pave)routeHint="Pave    /    "+num(roadPrice(w,path))+" credits";
        else if(worker)routeHint="Move worker";
        else{
            int sent=sentCount(origin,detachment,request);
            if(a==March)sent=min(sent,99-dest.army);
            routeHint=a==Assault?(dest.army?"Review attack":"Review occupation"):dest.owner<0?"Neutral    /    No claim":"March";
            if(a==March&&dest.army){
                auto stack=reinforcement(w,selection,end,detachment,request);
                routeHint="Merge    "+num(dest.army)+" + "+num(sent)+" = "+num(stack.army)+" troops    /    Attack  "+num(fieldAttack(w,dest))+" to "+num(fieldAttack(w,stack));
            }else routeHint+="    /    "+num(sent)+" moving";
            if(sent==origin.army&&origin.owner==w.active)routeHint+=origin.pop?"    /    Leaves city exposed":"    /    Leaves tile exposed";
        }
        if(end!=i)routeHint+="    /    First leg only";
        else if(port)routeHint+="    /    Port transfer";
        else routeHint+="    /    "+num(reach.cost[end]/2)+(reach.cost[end]%2?".5":"")+" of "+num(range)+" steps";
    }
}
void Client::trainPanel(){
    const auto& town=w.tiles[selection];int s=w.active;
    int rate=output(w,selection).work;
    text(230,232,720,cityName(town)+"    /    "+num(rate)+" work per turn    /    "+num(town.army)+" troops here",17,muted);
    button({957,212,254,40},"City buildings    B",[&]{show(Industry);});
    constexpr int order[]={Worker,Infantry,Scout,Ranger,Gun,Tank};
    for(int id=0;id<Units;++id){
        int k=order[id],project=training[k];
        auto& item=projects[project];
        float x=229+499.f*(id%2),y=262+133.f*(id/2);Rect card{x,y,482,125};
        string why=queueCheck(w,selection,project);bool active=town.project==project;
        int n=batch(w,s,k),work=item.cost;
        bool able=why.empty();
        box(card,active?0x154940:card.has(mouse)&&able?slate:navy);
        box({x,y,4,125},active?mint:able?gold:ed);
        drawFigure(rt,k,s,x+64,y+63,73,time);
        text(x+124,y+25,190,num(n)+"  "+(k==Worker?"Worker":item.name),21,paper,2);
        int eta=max(1,(work+rate-1)/max(1,rate));
        string turns=rate>0?num(eta)+(eta==1?" turn":" turns"):"Stalled";
        text(x+296,y+25,169,why.empty()?turns:why,15,able?gold:active?mint:muted,1,2);
        text(x+124,y+47,339,item.effect,16,muted,0,0,49);
        int supply=k==Worker?0:k==Tank?3:k==Gun?2:1;
        text(x+124,y+106,340,num(item.cost)+" work   /   "+num(supply*n)+" supply per batch",14,active?mint:muted,1);
        hits.push_back({card,able?Fn([=]{addProject(project);}):Fn{},why});
    }

}
void Client::roster(){
    int s=w.active;
    std::vector<int> sites;
    int total[Units]{};
    for(int i=0;i<N;++i){
        auto& t=w.tiles[i];if(t.side()!=s)continue;
        for(int k=0;k<Units;++k)total[k]+=troops(t,k);
        if(t.workers||t.army)sites.push_back(i);
    }
    for(int k=0;k<Units;++k){
        float x=230+k*165.f;
        Rect card{x,225,154,102};
        box(card,card.has(mouse)&&total[k]?slate:navy);
        drawFigure(rt,k,s,x+48,262,49,time);
        text(x+78,263,68,num(total[k]),22,paper,1);
        text(x,304,154,unitNames[k],16,total[k]?mint:muted,1,1);
        if(total[k])hits.push_back({card,[=]{
            panel=None;
            for(int n=1;n<=N;++n){
                int i=(selection+n)%N;
                if(w.tiles[i].side()==s&&troops(w.tiles[i],k)){focus(i);detachment=k;break;}
            }
        },"Find the next group of this type, including guards."});
    }
    text(230,363,973,"Choose a type to locate it. Even a lone soldier can march. Hold Ctrl when ordering to leave a guard.",17,muted);
    const int perPage=6,lastPage=max(0,(int(sites.size())-1)/perPage);
    rosterPage=clamp(rosterPage,0,lastPage);
    for(int row=0;row<perPage&&row+rosterPage*perPage<int(sites.size());++row){
        int i=sites[row+rosterPage*perPage];auto& t=w.tiles[i];
        float y=391+50.f*row;Rect r{230,y,979,45};
        box(r,r.has(mouse)?slate:navy);
        text(247,y+22,235,(t.pop?cityName(t):string(terrainNames[t.terrain]))+"   /   "+num(i+1),17,paper,1);
        for(int k=0;k<Units;++k)if(int n=troops(t,k)){
            float x=516.f+k*102;
            drawFigure(rt,k,s,x,y+22,31,time);text(x+28,y+22,54,num(n),17,mint,1);
        }
        text(1112,y+22,75,"Visit  >",15,gold,1);
        hits.push_back({r,[=]{focus(i);panel=None;},"Jump to this group."});
    }
    button({230,712,143,46},"Previous",rosterPage?Fn([&]{--rosterPage;}):Fn{});
    text(390,735,178,num(rosterPage+1)+" / "+num(lastPage+1),17,muted,3,1);
    button({579,712,143,46},"Next",rosterPage<lastPage?Fn([&]{++rosterPage;}):Fn{});
    text(741,735,464,"Tab   Next group       /       W   Find a worker",16,gold,1,2);
}
void Client::inspector(){
    int i=selection,s=w.active;
    if(!w.inside(i))return;
    auto& t=w.tiles[i];constexpr float l=1120;
    bool current=visible(w,s,i),owned=t.side()==s;
    auto label=current&&t.owner>=0?nations[t.owner]:current?(t.camp>=0?"Neutral camp":t.pop||t.army?"Independent":"Unclaimed"):"Unobserved";
    text(l,106,176,string(label)+"    /    "+num(i+1),14,current&&t.owner>=0?colors[t.owner]:muted,1);
    button({1306,91,108,33},cam.r>=290?"Return  Z":"Inspect  Z",[&]{detail();},0,"Center and zoom into this tile.",14);
    text(l,147,294,current&&t.pop?cityName(t):terrainNames[t.terrain],30,paper,2);
    string tag=terrainNames[t.terrain];
    if(t.resource)tag+=" / "+string(resourceNames[t.resource]);
    if(current&&t.disaster)tag+=" / Crisis "+num(t.disaster);
    else if(current&&t.improvement)tag+=" / "+string(workNames[t.improvement])+(t.paved?" + road":"");
    else if(current&&(t.resource==2||t.resource==4))tag+=" / "+num(42-t.mined)+" left";
    text(l,181,296,tag,15,t.disaster&&current?red:muted);
    if(current&&!t.army&&(t.owner>=0||t.pop)&&!t.workers){
        box({l,212,294,136},navy);box({l,212,3,136},gold);
        text(l+16,237,260,"Exposed   /   No troops",18,gold,1);
        text(l+16,263,262,owned?"Send troops here or use Rally. An enemy can occupy this tile without a fight.":"An army can take this tile without a battle if treaties allow it.",16,paper,0,0,82);
    }
    if(current&&(t.army||t.workers)){
        text(l,215,194,t.army?num(t.army)+(t.army==1?" troop":" troops")+"  /  "+num(fieldAttack(w,t))+" ATK  /  R"+num(t.veteran):"Exposed   /   No troops",14,t.army?paper:gold,1);
        if(t.army)hits.push_back({{l,198,194,35},nullptr,"ATK estimates open-ground attack. R is veteran rank. Terrain and enemy types change actual battle odds."});
        if(owned)button({1316,199,98,32},"All    0",[&]{selectKind(-1);},detachment<0?2:0,"Send every soldier. Ctrl + right-click keeps one guard. Workers stay here.",14);
        for(int k=0;k<Units;++k){
            int n=troops(t,k);if(!owned&&!n)continue;
            float x=l+100.f*(k%3),y=239+66.f*(k/3);Rect r{x,y,94,60};
            bool chosen=owned&&detachment==k;
            box(r,chosen?0x19534d:r.has(mouse)&&n?slate:bg);
            if(chosen)border(r,mint,1.6f);
            if(n)drawFigure(rt,k,t.side(),x+28,y+20,31,time);
            text(x+44,y+20,39,n?num(n):"–",18,n?paper:ed,1,1);
            text(x,y+47,94,unitNames[k],13,n?mint:muted,1,1);
            string hint=projects[training[k]].effect;
            hits.push_back({r,owned&&n?Fn([=]{selectKind(k);}):Fn{},owned?num(k+1)+"   "+hint:hint});
        }
    }
    if(current&&t.owner<0&&!t.pop&&(t.openLand()||t.camp==s)){
        float top=t.camp==s?393.f:229.f;
        text(l,top,294,t.camp==s?"Your army is on neutral land":"Neutral land",18,gold,1);
        text(l,top+27,294,t.camp==s?"Move on freely or acquire this hex for its resources and building rights.":"Acquire a border tile or send troops to stake out a distant site. Marching alone leaves the land neutral.",16,muted,0,0,108);
        action({l,top+140,294,46},"Buy land    L     /    12 credits",BuyLand,i,0,1,"Take ownership without moving your army.");
        action({l,top+197,294,46},"Influence    I     /    10 culture",InfluenceLand,i,0,2,"Expand peacefully by spending culture.");
        text(l,top+272,294,"Each option costs one order.",15,muted);
        if(owned)action({l,716,294,43},"Rally troops    A",Rally,i,0,0,"Bring adjacent reinforcements. One guard stays at each source.");
        else button({l,727,294,44},"Return to capital    H",[&]{focus(capital(w,w.active));});
        return;
    }
    if(!owned){
        text(l,395,292,current?(t.camp>=0?string(nations[t.camp])+" troops on neutral land. Taking their camp by force is an act of war.":"Select your troops and right-click here to review an attack."):"Outside your sight. Survey to reveal nearby troops and terrain.",17,muted,0,0,115);
        action({l,520,294,44},"Survey area    8 cr",Survey,i);
        button({l,580,294,44},"Return to capital    H",[&]{focus(capital(w,w.active));});
        return;
    }
    string instruction=detachment==Worker?"Shift + right-click to pave a route":detachment<0?"All troops   /   Ctrl keeps a guard":string(unitNames[detachment])+"   /   "+num(deployable(t,detachment))+" ready to move";
    if(detachment!=Worker&&!deployable(t,detachment))instruction=t.workers?"Select a worker to move or build":"Unguarded   /   Rally troops here";
    if(t.influence)instruction="Border pressure    "+num(t.influence);
    text(l,391,296,instruction,15,t.influence?red:gold,1);
    line(l,411,1414,411);
    if(!t.pop){
        if(t.workers&&!t.paved){
            text(l,438,295,"Worker projects    /    8 cr",17,paper,1);
            for(int k=Crops;k<=Road;++k){
                float x=l+151.f*((k-1)%2),y=462.f+48*((k-1)/2);
                action({x,y,143,40},workNames[k],Improve,i,k,2,benefits[k]);
            }
            text(l,573,294,t.road()?"Add a project without losing the road.":"Roads can share a tile with a project.",14,muted);
        }else{
            text(l,446,294,t.improvement?string(workNames[t.improvement])+(t.paved?" + road":""):"Frontier",22,paper,2);
            text(l,476,293,t.improvement?string(benefits[t.improvement])+(t.paved?". +2 credits and faster road travel.":". Founding a city replaces this improvement."):"Bring a worker to improve this hex. Found a city at least three hexes from another city.",16,muted,0,0,102);
        }
        action({l,602,294,42},"Found city    45 cr   /   5 ore",Settle,i,0,1);
        action({l,653,294,42},"Fortify   +2 infantry   /   14 cr   2 ore",Fortify,i);
        action({l,704,142,41},"Rally    A",Rally,i,0,0,"Leave one guard on each adjacent tile. Bring the rest here.");
        action({1271,704,143,41},"Survey   8 cr",Survey,i);
        button({l,754,294,41},"Find next worker    W",[&]{nextUnit(Worker);});
        return;
    }
    auto y=output(w,i);
    text(l,437,173,"Population   "+num(t.pop)+" / "+num(capacity(t)),16,paper,1);
    text(l+161,437,133,"Loyalty   "+num(t.loyalty),15,t.loyalty<35?red:mint,1,2);
    meter(l,459,294,t.food,growth(t),mint);
    text(l,483,295,"Food "+sign(y.food)+"     Work "+sign(y.work)+"     Science "+sign(y.science),15,muted,1);
    int turns=t.project?(workCost(w,t.project)-t.works+max(y.work,1)-1)/max(1,y.work):0;
    text(l,524,178,t.project?string(projects[t.project].name)+"   "+num(queueSize(t))+"/5":"Choose a project",16,paper,1);
    string status=t.damage?"Damaged  "+num(t.damage):t.project?(!turns||!y.work?"On hold":num(turns)+(turns==1?" turn":" turns")):t.governor?"Governor":"Idle";
    text(l+175,524,119,status,15,t.damage?red:gold,1,2);
    meter(l,548,294,t.works,workCost(w,t.project));
    button({l,569,142,44},"Train    T",[&]{show(Train);},1);
    button({1271,569,143,44},"Build    B",[&]{show(Industry);});
    if(t.damage)action({l,623,142,40},"Repair 12",Repair,i);
    else action({l,623,142,40},t.project?"Rush "+num(price(w,t)):"Rush",Rush,i,0,0,"Finish production here now.");
    action({1271,623,143,40},"Muster    +"+num(recruit(w,s)),Muster,i,0,0,"Recruit infantry immediately for 24 credits and 3 ore.");
    action({l,673,142,37},"Festival    16 cr",Festival,i,0,0,"Restore 25 loyalty.");
    action({1271,673,143,37},"Rally    A",Rally,i,0,0,"Leave one guard on each adjacent tile. Bring the rest here.");
    button({l,720,294,36},"City jobs    /    "+string(jobs[t.jobs]),[&]{show(Labor);});
    action({l,765,294,36},"Survey nearby land    8 cr",Survey,i);
}

void Client::arrival(){
    for(int step=1;step<=N;++step){
        int i=(newest+step)%N;auto& t=w.tiles[i];
        if(t.owner==w.active&&t.ready>=0){
            newest=i;focus(i);detachment=t.ready;return;
        }
    }
    toast("No new groups this turn. U opens the full roster.");
}
void Client::detailsAt(int hovered){
    if(!overview)for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];if(t.owner!=w.active||t.ready<0)continue;
        auto p=center(cam,i);
        if(p.x<0||p.x>1440||p.y<80||p.y>817)continue;
        float fade=fmodf(time,1.5f)/1.5f;
        dot(p.x,p.y,cam.r*(.57f+fade*.25f),mint,3,1-fade);
    }
    if(cam.r<140||!w.inside(hovered)||!visible(w,w.active,hovered))return;
    auto& t=w.tiles[hovered];auto p=center(cam,hovered);
    float x=(mouse.x-p.x)/cam.r,y=(mouse.y-p.y)/cam.r;
    int k=pickFigure(t,cam,hovered,mouse.x,mouse.y);
    string title,body;
    if(k>=0){
        title=num(troops(t,k))+"  "+(troops(t,k)==1?singleNames[k]:unitNames[k]);body=projects[training[k]].effect;
    }else if(t.resource&&std::hypot(x+.48f,y+.39f)<.14f){
        constexpr const char* notes[]={"","Feeds nearby cities. A worker can add a farm.","Supplies ore. Build a mine for 2 extra ore.","Adds one culture per turn.","Adds science and boosts nearby academies."};
        title=resourceNames[t.resource];body=notes[t.resource];
    }else if(t.road()&&std::hypot(x,y+.18f)<.14f){
        title="Road";body=benefits[Road];
    }else if(t.improvement&&abs(x)<.43f&&abs(y+.46f)<.2f){
        title=string(workNames[t.improvement])+(t.paved?" + road":"");body=string(benefits[t.improvement])+(t.paved?". Road adds 2 credits and faster travel.":"");
    }else if(t.pop&&abs(x)<.38f&&y<-.04f&&y>-.64f){
        title=cityName(t)+"    /    "+num(t.pop)+" residents";
        body=t.project?string("Producing ")+projects[t.project].name:t.owner==w.active?"T to train units. B for city projects.":"No production underway.";
    }else return;
    if(mouse.x<151&&!hidden)return;
    float width=hidden?1440.f:1098.f;
    float anchor=clamp(mouse.x+24,14.f,width-349);
    if(anchor<mouse.x)anchor=mouse.x-357;
    float top=clamp(mouse.y-50,147.f,645.f);
    box({anchor,top,335,96},bg,.97f);box({anchor,top,3,96},gold);
    text(anchor+17,top+22,299,title,18,gold,1);
    text(anchor+17,top+42,302,body,16,paper,0,0,50);
}
