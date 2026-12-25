// Included by main.cpp inside namespace empire. All positions are logical pixels.
void Client::selectKind(int k){
    if(!w.inside(selection)||w.tiles[selection].owner!=w.active)return;
    if(k>=0&&!troops(w.tiles[selection],k)){toast("No "+string(unitNames[k])+" here.");return;}
    detachment=k==detachment?-1:k;target=-1;
}
void Client::nextUnit(int kind){
    for(int step=1;step<=N;++step){
        int i=(selection+step)%N;
        if(w.tiles[i].owner!=w.active||!deployable(w.tiles[i],kind))continue;
        focus(i);detachment=kind;return;
    }
    toast(kind==Worker?"Train a worker in a city with T.":"Only guards remain. Train reinforcements with T.");
}
void Client::mapOrders(int hovered){
    if(!w.inside(selection)||w.tiles[selection].owner!=w.active||!w.ap||overview)return;
    // Highlight legal orders for the selected detachment. All checks use the
    // same fog, diplomacy and movement rules as the command itself.
    auto ring=[&](Pt p,float radius,Color color,float alpha,float thickness){
        for(int k=0;k<6;++k){
            float a=k*pi/3,b=(k+1)*pi/3;
            line(p.x+radius*sinf(a),p.y-radius*cosf(a),p.x+radius*sinf(b),p.y-radius*cosf(b),color,thickness,alpha);
        }
    };
    for(int i=0;i<N;++i){
        auto& q=w.tiles[i];
        if(i==selection||!visible(w,w.active,i)||q.terrain==6||(detachment<0&&i!=hovered))continue;
        Pt p=center(cam,i);if(p.x< -cam.r||p.x>1440+cam.r||p.y< -cam.r||p.y>900+cam.r)continue;
        Action actionType=detachment==Worker?MoveWorker:q.owner==w.active?March:q.owner<0&&!q.army?AdvanceLine:Assault;
        if(!check(w,actionType,selection,i,detachment).empty())continue;
        Color color=actionType==Assault?red:actionType==AdvanceLine?gold:mint;
        ring(p,cam.r*.89f,color,hovered==i?1.f:.75f,hovered==i?3.f:1.6f);
        if(i==hovered){
            Pt start=center(cam,selection);
            line(start.x,start.y,p.x,p.y,bg,5,.7f);
            line(start.x,start.y,p.x,p.y,color,2);
            dot(p.x,p.y,5,color);
        }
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
        float x=229+499.f*(id%2),y=270+141.f*(id/2);Rect card{x,y,482,128};
        string why=check(w,Build,selection,project);bool active=town.project==project;
        int n=batch(w,s,k),work=item.cost-(active?town.works:0);
        bool able=why.empty()&&!active;
        box(card,active?0x154940:card.has(mouse)&&able?slate:navy);
        box({x,y,4,128},active?mint:able?gold:ed);
        drawFigure(rt,k,s,x+64,y+63,73,time);
        text(x+124,y+25,190,num(n)+"  "+(k==Worker?"Worker":item.name),21,paper,2);
        int eta=max(1,(work+rate-1)/max(1,rate));
        string turns=rate>0?num(eta)+(eta==1?" turn":" turns"):"Stalled";
        text(x+296,y+25,169,why.empty()?turns:why,15,able?gold:active?mint:muted,1,2);
        text(x+124,y+47,339,item.effect,16,muted,0,0,49);
        int supply=k==Worker?0:k==Tank?3:k==Gun?2:1;
        text(x+124,y+106,340,active?"In training":num(item.cost)+" work   /   "+num(supply*n)+" supply per batch",14,active?mint:muted,1);
        hits.push_back({card,able?Fn([=]{this->order(Build,selection,project);}):Fn{},why});
    }
    text(230,718,975,"Train here, then press N to find new units. Switching projects discards previous work. Rush to finish now.",16,muted);
    text(230,752,975,"Every 6 supply costs 1 credit per turn across the empire. Workers need no military supply.",16,gold);
}
void Client::roster(){
    int s=w.active;
    std::vector<int> sites;
    int total[Units]{};
    for(int i=0;i<N;++i){
        auto& t=w.tiles[i];if(t.owner!=s)continue;
        for(int k=0;k<Units;++k)total[k]+=troops(t,k);
        if(t.workers||t.army>1)sites.push_back(i);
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
                if(w.tiles[i].owner==s&&troops(w.tiles[i],k)){focus(i);detachment=k;break;}
            }
        },"Find the next group of this type, including guards."});
    }
    text(230,363,973,"Choose a type to locate it. Below are groups with workers or reserves. One guard always stays behind.",17,muted);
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
    bool current=visible(w,s,i),owned=t.owner==s;
    auto label=current&&t.owner>=0?nations[t.owner]:current?(t.pop||t.army?"Independent":"Unclaimed"):"Unobserved";
    text(l,106,176,string(label)+"    /    "+num(i+1),14,current&&t.owner>=0?colors[t.owner]:muted,1);
    button({1306,91,108,33},cam.r>=290?"Return  Z":"Inspect  Z",[&]{detail();},0,"Center and zoom into this tile.",14);
    text(l,147,294,current&&t.pop?cityName(t):terrainNames[t.terrain],30,paper,2);
    string tag=terrainNames[t.terrain];
    if(t.resource)tag+=" / "+string(resourceNames[t.resource]);
    if(current&&t.disaster)tag+=" / Crisis "+num(t.disaster);
    else if(current&&t.improvement)tag+=" / "+string(workNames[t.improvement]);
    else if(current&&(t.resource==2||t.resource==4))tag+=" / "+num(42-t.mined)+" left";
    text(l,181,296,tag,15,t.disaster&&current?red:muted);
    if(current&&(t.army||t.workers)){
        text(l,215,194,num(t.army)+(t.army==1?" troop":" troops")+"    /    Rank "+num(t.veteran),15,paper,1);
        if(owned)button({1316,199,98,32},"All    0",[&]{selectKind(-1);},detachment<0?2:0,"Move the whole army except one guard. Workers stay here.",14);
        for(int k=0;k<Units;++k){
            int n=troops(t,k);if(!owned&&!n)continue;
            float x=l+100.f*(k%3),y=239+66.f*(k/3);Rect r{x,y,94,60};
            bool chosen=owned&&detachment==k;
            box(r,chosen?0x19534d:r.has(mouse)&&n?slate:bg);
            if(chosen)border(r,mint,1.6f);
            if(n)drawFigure(rt,k,t.owner,x+28,y+20,31,time);
            text(x+44,y+20,39,n?num(n):"–",18,n?paper:ed,1,1);
            text(x,y+47,94,unitNames[k],13,n?mint:muted,1,1);
            string hint=projects[training[k]].effect;
            hits.push_back({r,owned&&n?Fn([=]{selectKind(k);}):Fn{},owned?num(k+1)+"   "+hint:hint});
        }
    }
    if(!owned){
        text(l,395,292,current?"Select your troops. Right-click here to claim land or challenge a rival.":"Outside your sight. Survey to reveal nearby troops and terrain.",17,muted,0,0,115);
        action({l,520,294,44},"Survey area    8 cr",Survey,i);
        button({l,580,294,44},"Return to capital    H",[&]{focus(capital(w,w.active));});
        return;
    }
    string instruction=detachment==Worker?"Worker   /   Right-click friendly land":detachment<0?"Right-click to move all reserves":string(unitNames[detachment])+"   /   "+num(deployable(t,detachment))+" ready to move";
    if(detachment!=Worker&&!deployable(t,detachment))instruction="Last guard   /   Rally to move";
    if(t.influence)instruction="Border pressure    "+num(t.influence);
    text(l,391,296,instruction,15,t.influence?red:gold,1);
    line(l,411,1414,411);
    if(!t.pop){
        if(t.workers&&!t.improvement){
            text(l,438,295,"Worker projects    /    8 cr",17,paper,1);
            for(int k=Crops;k<=Road;++k){
                float x=l+151.f*((k-1)%2),y=462.f+48*((k-1)/2);
                action({x,y,143,40},workNames[k],Improve,i,k,2,benefits[k]);
            }
            text(l,573,294,"Improvements remain when workers move.",14,muted);
        }else{
            text(l,446,294,t.improvement?workNames[t.improvement]:"Frontier",22,paper,2);
            text(l,476,293,t.improvement?string(benefits[t.improvement])+". Founding a city replaces this improvement.":"Bring a worker to improve this hex. Found a city at least three hexes from another city.",16,muted,0,0,102);
        }
        action({l,602,294,42},"Found city    45 cr   /   5 ore",Settle,i,0,1);
        action({l,653,294,42},"Fortify   +2 infantry   /   14 cr   2 ore",Fortify,i);
        action({l,704,142,41},"Rally troops",Rally,i,0,0,"Pull nearby reserves here.");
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
    text(l,524,176,t.project?projects[t.project].name:"Choose a project",18,paper,1);
    string status=t.damage?"Damaged  "+num(t.damage):t.project?(!turns||!y.work?"On hold":num(turns)+(turns==1?" turn":" turns")):t.governor?"Governor":"Idle";
    text(l+175,524,119,status,15,t.damage?red:gold,1,2);
    meter(l,548,294,t.works,workCost(w,t.project));
    button({l,569,142,44},"Train    T",[&]{show(Train);},1);
    button({1271,569,143,44},"Build    B",[&]{show(Industry);});
    if(t.damage)action({l,623,142,40},"Repair 12",Repair,i);
    else action({l,623,142,40},t.project?"Rush "+num(price(w,t)):"Rush",Rush,i,0,0,"Finish production here now.");
    action({1271,623,143,40},"Muster    +"+num(recruit(w,s)),Muster,i,0,0,"Recruit infantry immediately for 24 credits and 3 ore.");
    action({l,673,142,37},"Festival    16 cr",Festival,i,0,0,"Restore 25 loyalty.");
    action({1271,673,143,37},"Rally troops",Rally,i,0,0,"Collect adjacent reserves here.");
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
    }else if(t.improvement&&abs(x)<.43f&&abs(y+.46f)<.2f){
        title=workNames[t.improvement];body=benefits[t.improvement];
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
