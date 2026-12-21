// Public route markers convey only the column and the state of its cargo.
// Enemy locations continue to come from normal sensors and spotters.
void convoyMarkers(bool mini){
    auto& g=a.game;auto& v=a.v;
    const auto& c=g.convoy;
    if(!c.active()&&!c.storm(g.ticks))return;
    auto point=[&](V p){return mini?v.miniPoint(p):v.screen(p,g.nav.height(p)+.2f);};
    auto area=[&](V p,float radius,Color color){
        if(mini)ring(point(p),radius*v.mini().w/g.nav.W,color,1.4f,.93f);
        else{
            ring(point(p),radius*v.scale(),color,0,.082f,v.pitch);
            field(p,radius,color);
        }
    };
    V end=g.beacons[c.beach].p;
    string site(1,char('A'+c.beach));
    if(c.storm(g.ticks)){
        area(g.nav.middle,Convoy::stormRadius,violet);
        if(c.repairUntil>g.ticks)area(end,Convoy::fieldRadius,teamColor(c.side));
        if(!mini){
            V at=point(g.nav.middle)+V{0,45};
            box({at.x-112,at.z-12,224,24},deep,.95f,3);
            center(at,"STORM    /    LOCAL SIGHT ONLY",13,violet,2,220);
            if(c.repairUntil>g.ticks){
                V post=point(end)+V{0,19};
                box({post.x-59,post.z-11,118,22},deep,.94f,3);
                center(post,site+"   /   REPAIRS",12,teamColor(c.side),2,114);
            }
        }
        return;
    }
    V start=g.harbor[c.side],pos=c.position(g),p=point(pos),q=point(end);
    Color tint=c.side?red:ice;
    if(mini)line(point(start),q,tint,1.7f,.85f);
    else{
        // Project short segments onto the actual terrain across the coast.
        int steps=clamp(int(dist(start,end)*v.scale()/16),12,220);
        for(int n=0;n<steps;++n){
            V from=start+(end-start)*(float(n)/steps);
            V to=start+(end-start)*((n+.67f)/steps);
            line(point(from),point(to),deep,4,.83f);line(point(from),point(to),tint,2);
        }
        area(pos,Convoy::radius,tint);
        ring(q,19+5*pulse(),gold,2,.92f);
        if(dist(p,q)>96){
            box({q.x-62,q.z+25,124,22},deep,.96f,3);
            center(q+V{0,36},"LANDING    /    "+site,13,gold,2,120);
        }
        string label=(c.side?"RAID  ":"ESCORT  ")+site+"    "+duration(ceilf((c.arrival-g.ticks)*dt));
        box({p.x-72,p.z+19,144,28},deep,.97f,4);
        center(p+V{0,32},label,14,tint,2,140);
        box({p.x-69,p.z+43,138,3},edge);
        box({p.x-69,p.z+43,138.f*(Convoy::raidLimit-c.damage)/Convoy::raidLimit,3},c.damage?gold:tint);
    }
    ring(p,mini?5.f:14.f,deep,0);diamond(p,mini?4.f:13.f,tint);
    if(!mini)cross(p,6,white);
}
float convoyCard(float x,float y){
    auto& g=a.game;
    const auto& c=g.convoy;
    string title,note;
    Color tint=gold;
    auto left=[&](int deadline){return duration(ceilf((deadline-g.ticks)*dt));};
    string site(1,char('A'+c.beach));
    if(c.active()){
        tint=c.side?red:ice;
        title=(c.side?"Raid convoy to ":"Escort convoy to ")+site+"   "+left(c.arrival);
        note="Cover "+num(c.cover)+"/12s   /   Raid "+num(c.damage)+"/12s";
    }else if(c.storm(g.ticks)){
        tint=violet;
        title="Island storm   "+left(c.stormUntil);
        if(c.repairUntil>g.ticks)note=playerName(c.side)+" repair at "+site+"   "+left(c.repairUntil);
        else note=c.damage==Convoy::raidLimit?"Raided   /   Remote vision down":
            c.repairUntil?"Repairs ended   /   Scout locally":"No escort   /   Scout locally";
    }else{
        int departure=c.next(g.ticks);
        if(departure>=int(g.limitSeconds())*ticksPerSecond)return y;
        title="Convoy in   "+left(departure);
        note=departure+c.travel(g)>=int(g.limitSeconds())*ticksPerSecond?"May arrive after the bell":"Escort for repairs or raid to deny";
    }
    Rect card{x,y,244,48};
    box(card,card.has(a.mouse)?0x203a4a:deep,.97f,3);box({x,y,3,48},tint);
    text(x+12,y+14,title,14,tint,2,192);text(x+207,y+14,"Ins",14,ice,4);
    text(x+12,y+34,note,13,white,1,225);
    a.buttons.push_back({card,ConvoyFocus,c.storm(g.ticks)?
        "Local sight only. Inside the repair ring, the receiving side restores 4 HP per second to deployed troops.":
        "Armed units inside the ring count. Cover for 12s and guard arrival. Outnumber the escort for 12s to stop delivery."});
    return y+56;
}
float carrierCard(float x,float y,const Entity& worker){
    auto& g=a.game;
    auto left=[&](int deadline){return duration(ceilf((deadline-g.ticks)*dt));};
    V site;
    bool low=coast::low(g.ticks);
    string status=!low?"Low tide in "+left(coast::turn(g.ticks)):
        worker.tideReady>g.ticks?"Next launch in "+left(worker.tideReady):
        !coast::launchSite(g.nav,worker.p,site)?"Move to a shoal":
        "Low tide   "+left(coast::turn(g.ticks));
    Rect card{x,y,244,48};
    box(card,card.has(a.mouse)?0x203a4a:deep,.97f,3);box({x,y,3,48},low?ice:edge);
    text(x+12,y+14,"Launch carrier    Ctrl+Y",14,low?ice:muted,2,222);
    text(x+12,y+34,status+"    /    420 M   3 P",13,white,1,225);
    a.buttons.push_back({card,LaunchCarrier,
        "One carrier per idle engineer per low tide. Costs 420 metal and 3 power. Press U near idle troops to load."});
    return y+56;
}
