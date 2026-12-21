// Member functions of Paint. Fronts uses its own strategic map so the
// single-player camera, side ownership and save slot remain untouched.
void linkLobby(){
    auto& l=a.link;
    float x=(a.v.w-1192)*.5f,y=(a.v.h-680)*.5f;
    auto& area=battlefields[l.map];
    bool setup=l.stage==Link::Setup;
    mark({x+21,y+31},19,gold);
    text(x+62,y+31,"Fronts",36,white,3);
    text(x+215,y+34,setup?"MULTIPLAYER   /   LOCAL NETWORK":l.stage==Link::Joining?"CONNECTING":"MATCH ROOM",
         14,ice,2);
    text(x+726,y+31,ABNER_BUILD,15,muted,4,296,2);
    btn({x+1040,y+10,152,42},Link::Leave,setup?"Home    Esc":"Leave    Esc");
    box({x,y+71,682,489},panel);
    box({x+700,y+71,492,489},panel);
    Rect crop{x+18,y+89,646,232};
    dc->DrawBitmap(r.mapPreview(MapId(l.map),true),crop.box(),1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                   D2D1::RectF(0,45,352,171));
    box({crop.x,crop.y+150,crop.w,82},deep,.88f);
    text(x+37,y+266,area.name,25,white,3);
    text(x+37,y+298,area.route,14,muted,1,605);
    text(x+22,y+346,"10 MINUTES    /    10 OUTPOSTS    /    1 POINT PER SECOND EACH    /    FULL SWEEP ×2",
         13,ice,2,640);
    if(setup){
        btn({x+20,y+370,188,49},Link::NextFormat,string("F     ")+Link::formats[l.mode]);
        btn({x+217,y+370,140,49},Link::NextMap,"M     Next map");
        btn({x+366,y+370,168,49},Link::NextAccess,string("P     ")+Link::policies[l.policy]);
        btn({x+543,y+370,119,49},Link::Host,"H    Host","",true);
        text(x+22,y+443,Link::formatsHelp[l.mode],14,white,1,640);
        btn({x+20,y+475,227,55},Link::NextIP,"N     "+l.addresses[l.adapter]);
        text(x+263,y+503,l.addresses[l.adapter]=="127.0.0.1"?"This PC only. Press N to switch adapters.":
            l.policy==Link::Competitive?"Invite required. Fill every seat for a local result.":
            l.policy==Link::OpenRoom?"Open to anyone on this network.":"Invite required. Share it from the room.",
            14,l.policy==Link::OpenRoom?gold:muted,1,394,0,true);
    }else if(l.stage==Link::Lobby){
        text(x+22,y+391,string(Link::formats[l.mode])+"    /    "+Link::policies[l.policy],23,white,3);
        text(x+22,y+426,Link::formatsHelp[l.mode],14,muted,1,640);
        line({x+22,y+452},{x+660,y+452},edge);
        text(x+22,y+480,"HOST ADDRESS",12,muted,2);
        text(x+22,y+513,l.hosting?l.addresses[l.adapter]:l.ip,24,ice,4);
        text(x+339,y+480,"INVITE",12,muted,2);
        text(x+339,y+513,l.code.empty()?"Open LAN":l.code,24,gold,4);
    }
    float right=x+727;
    if(setup){
        text(right,y+114,"Join a room",25,white,3);
        text(right,y+144,"Use the host’s address and invite. Same build required.",14,muted,1,439);
        for(int i=0;i<2;++i){
            float top=y+198+i*95.f;
            Rect input{right,top,438,51};
            bool focused=l.field==i+1;
            auto entry=i?l.code:l.ip;
            text(right,top-20,i?"INVITE     /     LEAVE BLANK FOR OPEN LAN":"HOST IPv4",13,muted,2,439);
            box(input,deep);outline(input,focused?gold:input.has(a.mouse)?ice:edge);
            text(right+13,top+25,entry.empty()&&!focused?(i?"8 digits":"192.168.1.10"):entry+(focused?"_":""),
                21,entry.empty()&&!focused?dim:white,4,416);
            a.buttons.push_back({input,i?Link::EditCode:Link::EditAddress,{}});
        }
        text(right,y+369,"Tab switches fields. Delete clears the current field.",13,muted,1,437);
        btn({right,y+397,214,54},Link::Join,"J     Join as player","",true,16);
        btn({right+225,y+397,213,54},Link::Watch,"S     Spectate","",false,16);
        text(right,y+499,"Trusted private networks only. Match data is unencrypted. Hosting listens on TCP port 37431.",
             14,muted,1,437,0,true,66);
    }else if(l.stage==Link::Joining){
        text(right,y+124,"Waiting for the host",25,white,3);
        text(right,y+174,l.ip,22,ice,4);
        text(right,y+226,"Press Esc to cancel.",15,muted);
    }else{
        text(right,y+116,"Commander seats",23,white,3);
        text(right+279,y+117,num(float(l.observers))+" watching",14,muted,1,155,2);
        for(int i=0;i<l.slots();++i){
            float row=y+148+62.f*i;
            bool filled=l.mask&(1<<i);
            auto tint=teamColor(l.side(i));
            box({right,row,438,55},deep,.88f);
            box({right,row,4,55},tint,filled?1.f:.35f);
            text(right+20,row+27,"SEAT "+std::to_string(i+1),14,filled?tint:muted,2);
            string label=filled?(i?"Connected":"Host"):(l.mode==Link::Pairs||l.policy==Link::Competitive)?
                "Required":l.mode==Link::Coop?"Available":"AI if empty";
            if(i==l.seat)label+="     /     You";
            text(right+125,row+27,label,16,filled?white:muted,1,288);
        }
        if(l.hosting)btn({right,y+461,438,62},Link::Go,"Start match     Enter","",true,17);
        else text(right,y+483,l.watch?"Spectating":"Your seat    "+std::to_string(l.seat+1),19,ice,2);
    }
    box({x,y+577,1192,63},panel);
    if(setup)btn({x+12,y+588,210,41},Link::Records,"L     Local leaderboard");
    else text(x+19,y+608,"COMPETITIVE RECORD",13,muted,2);
    auto& current=l.standings[l.profile];
    text(x+259,y+608,std::to_string(current.wins)+" wins      "+std::to_string(current.played-current.wins-current.draws)+" losses      "+
         std::to_string(current.draws)+" draws       /       Best score   "+std::to_string(current.best),17,white,1,643);
    if(setup&&l.last)btn({x+949,y+588,231,41},Link::PlayLast,"R     Watch last match");
    text(x+4,y+664,l.notice.empty()?"Choose a map and host, or type the host’s IPv4 to join.":l.notice,
         15,l.notice.empty()?muted:gold,1,1176);
    if(l.records){
        a.buttons.clear();
        float left=x+206,top=y+122;
        box({0,0,a.v.w,a.v.h},deep,.8f);
        box({left,top,780,420},panel);
        box({left,top,780,4},gold);
        text(left+30,top+49,"Local leaderboard",28,white,3);
        text(left+30,top+89,"Competitive matches on this PC. Most wins first, then highest score.",15,muted);
        text(left+53,top+131,"PROFILE",13,muted,2);
        const char* columns[]={"WINS","DRAWS","LOSSES","BEST"};
        for(int i=0;i<4;++i)center({left+371+i*111.f,top+131},columns[i],13,muted,2,106);
        std::array<int,3> rank{0,1,2};
        std::stable_sort(rank.begin(),rank.end(),[&](int i,int j){
            auto& first=l.standings[i];auto& second=l.standings[j];
            return first.wins==second.wins?first.best>second.best:first.wins>second.wins;
        });
        for(int row=0;row<3;++row){
            int i=rank[row];float y0=top+176+row*61.f;
            auto& stats=l.standings[i];
            box({left+25,y0-27,730,54},i==l.profile?0x193749:deep);
            text(left+43,y0,std::to_string(row+1)+"    "+a.profiles.slots[i].name,17,i==l.profile?ice:white,2,242);
            int values[]={stats.wins,stats.draws,stats.played-stats.wins-stats.draws,stats.best};
            for(int j=0;j<4;++j)center({left+371+j*111.f,y0},std::to_string(values[j]),19,white,4,105);
        }
        btn({left+294,top+350,192,45},Link::Records,"Back    Esc","",true);
    }
}

void linkMap(Rect bounds){
    auto& l=a.link;
    auto& g=*l.board;
    dc->DrawBitmap(r.mapPreview(MapId(l.map),true),bounds.box());
    box(bounds,deep,.18f);
    outline(bounds,edge);
    auto point=[&](V p){return V{bounds.x+bounds.w*p.x/g.nav.W,bounds.y+bounds.h*p.z/g.nav.H};};
    for(auto p:g.seams)ring(point(p),2,gold,0,.8f);
    for(auto& e:g.all)if(e.active()){
        V at=point(e.p);
        auto color=teamColor(e.side);
        if(e.k==HQ){ring(at,12,deep,0);mark(at,8,color);}
        else if(!e.mobile()){
            box({at.x-4,at.z-4,8,8},deep);
            box({at.x-3,at.z-3,6,6},color,e.up()?1.f:.55f);
        }else{
            if(!e.orders.empty()&&e.side==l.side(l.seat)&&!l.viewing())
                line(at,point(e.orders.front().p),color,1,.2f);
            ring(at,5,deep,0,.92f);
            if(e.plane())diamond(at,4,color);
            else if(e.k==Engineer)cross(at,2.5f,color);
            else ring(at,3,color,0);
        }
    }
    for(auto& effect:g.fx){
        if(effect.burst)ring(point(effect.a),6+effect.age(0)*12,gold,2,.8f);
        else line(point(effect.a),point(effect.b),teamColor(effect.side),1.6f,.9f);
    }
    for(int i=0;i<int(g.beacons.size());++i){
        auto& b=g.beacons[i];V at=point(b.p);
        auto color=teamColor(b.owner);
        Rect target{at.x-19,at.z-19,38,38};
        bool hot=!l.viewing()&&target.has(a.mouse);
        ring(at,16,hot?color:deep,0,.95f);
        ring(at,16,color,hot?3.f:1.75f);
        if(b.contested)ring(at,20,white,1.5f);
        center(at,string(1,char('A'+i)),18,hot?deep:color,3,32);
        if(b.claimant>=0){
            box({at.x-14,at.z+20,28,4},deep);
            box({at.x-14,at.z+20,28*clamp(b.claim,0.f,1.f),4},teamColor(b.claimant));
        }
        if(!l.viewing())a.buttons.push_back({target,Link::Order+Link::targets+i,{}});
    }
}

void linkBoard(){
    auto& l=a.link;
    auto& g=*l.board;
    float w=a.v.w,h=a.v.h;
    float col=w-380,room=col-52;
    int own=l.side(l.seat);
    bool replay=l.stage==Link::Playback;
    bool finished=g.winner>=0;
    float space=h-166;
    float width=min(room,space*1.6f),height=width/1.6f;
    Rect chart{24+(room-width)*.5f,90+(space-height)*.5f,width,height};
    box({0,0,w,72},panel);
    mark({37,35},15,gold);
    text(73,23,replay?"REPLAY":finished?"FINAL":l.watch?"SPECTATOR":"FRONTS",14,ice,2);
    text(73,47,battlefields[l.map].name,16,white,2,193);
    text(261,35,duration(max(0.f,600-g.time)),27,white,4);
    for(int s=0;s<g.players;++s){
        float start=400+(col-405)*s/g.players;
        auto& team=g.team[s];
        string tag="ARMY "+std::to_string(s+1);
        if(g.bots[s])tag+="    AI";
        if(s==own)tag+="    YOU";
        text(start,22,tag,13,teamColor(s),2);
        text(start,48,scoreText(team.outpostTicks),19,white,3);
        text(start+91,48,"+"+std::to_string(team.pointsPerSecond())+"/s",14,teamColor(s),2);
    }
    text(col,35,Link::formats[l.mode],17,muted,2,186);
    btn({w-181,15,154,42},Link::Leave,"Leave    Esc");
    linkMap(chart);
    box({col,90,354,space},panel);
    float x=col+14;
    if(!l.viewing()){
        auto& team=g.team[own];
        int queued=0;
        for(auto& e:g.all)if(e.side==own&&e.active())queued+=int(e.queue.size());
        text(x,116,"METAL   "+num(team.metal),15,gold,2);
        text(x+146,116,"POWER   "+num(float(team.load+team.reserved))+" / "+num(float(team.cap)),15,
             team.powerWait?red:green,2,180);
        text(x,143,"UNITS   "+num(float(team.units))+"     /     "+num(float(queued))+" queued",
             14,muted,2);
        btn({x,164,326,40},Link::Order+Link::opening,l.automating()?"V     Stop opening":"V     Automate opening");
        for(int i=0;i<int(std::size(Link::menu));++i){
            Rect cell{x+i%2*167.f,216+i/2*34.f,159,30};
            btn(cell,Link::Order+i,string(1,Link::keys[i])+"    "+Link::labels[i]+"    "+num(spec[Link::menu[i]].cost),
                "",false,13);
        }
        btn({x+167,522,159,30},Link::Order+Link::recall,"Space    Recall","",false,13);
        btn({x,565,326,40},Link::NextGroup,string("Tab     ")+Link::groups[l.group],"",true);
        text(x,627,"A–J or click a post to send this group.",14,muted,1,326);
        text(x,653,"Aircraft support. Surface units capture.",13,dim,1,326);
    }else{
        string title=finished?(g.winner>=g.players?"Draw":"Army "+std::to_string(g.winner+1)+" wins"):
                     replay?"Match replay":"Live match";
        text(x,128,title,24,finished&&g.winner<g.players?teamColor(g.winner):white,3,326);
        text(x,164,"POINTS   /   OUTPOSTS   /   UNITS",13,muted,2);
        std::array<int,4> rank{0,1,2,3};
        std::stable_sort(rank.begin(),rank.begin()+g.players,[&](int i,int j){
            return g.team[i].outpostTicks>g.team[j].outpostTicks;
        });
        for(int i=0;i<g.players;++i){
            int s=rank[i];float top=189+i*62.f;auto& team=g.team[s];
            box({x,top,326,54},deep,.8f);box({x,top,5,54},teamColor(s));
            text(x+14,top+26,"Army "+std::to_string(s+1),15,teamColor(s),2);
            string row=scoreText(team.outpostTicks)+"    /    "+std::to_string(team.held)+"    /    "+std::to_string(team.units);
            text(x+100,top+26,row,16,white,4,210,2);
        }
        text(x,474,"Hold each outpost for one point per second. Control all ten to earn double.",15,muted,1,326,0,true,65);
        if(replay){
            if(!finished)btn({x,531,182,45},Link::PauseReplay,l.paused?"Play    Space":"Pause    Space");
            btn({x+190,531,136,45},Link::FastReplay,"F     "+std::to_string(l.speed)+"×");
            btn({x,589,326,47},Link::ResetReplay,"R     Restart replay");
        }else if(finished&&l.saved)btn({x,546,326,55},Link::PlayLast,"R     Watch replay","",true);
    }
    box({24,h-58,w-51,44},panel);
    text(39,h-36,l.notice,15,gold,1,w-85);
    if(l.confirm){
        a.buttons.clear();
        float left=w*.5f-262,top=h*.5f-98;
        box({0,0,w,h},deep,.74f);box({left,top,524,196},panel);box({left,top,524,4},gold);
        text(left+23,top+45,"Leave this match?",23,white,3);
        text(left+23,top+85,l.hosting?"Leaving ends this match for everyone.":"You cannot rejoin a running match.",15,muted);
        btn({left+23,top+121,229,49},Link::CancelLeave,"Stay    Enter","",true);
        btn({left+266,top+121,235,49},Link::Leave,"Leave    Esc");
    }
}

void linkScreen(){
    box({0,0,a.v.w,a.v.h},deep);
    if(a.link.board)linkBoard();
    else linkLobby();
}
