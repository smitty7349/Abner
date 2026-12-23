    // Draw the same battlefield, objective and clock in setup and in the
    // ready room. Only the creator can choose settings, before opening a port.
    void roomLobby(){
        auto& d=a.strategy;auto& room=d.room;auto& peer=d.ally;
        bool setup=room.configuring;
        auto& g=a.game;
        Landscape area=setup?room.preview():Landscape(g.nav.id,g.nav.seed,g.nav.colossal);
        auto rules=setup?room.rules():g.rules;
        auto mode=setup?room.mode():g.mode;
        int sky=setup?room.sky:g.career.weatherMode(),light=setup?room.light:g.career.lightMode;
        float w=a.v.w,h=a.v.h,x=w/2-470,y=h/2-272;
        box({0,0,w,h},deep,.78f);
        box({x,y,940,544},panel,1,5);
        box({x,y,940,3},gold);
        text(x+30,y+34,"PRIVATE LAN     /     1 VS 1     /     "+string(ABNER_BUILD),14,ice,3);
        text(x+30,y+72,setup?"Set up a duel":g.ticks?"Resume duel":"Ready room",30,white,3);
        btn({x+780,y+30,130,40},setup?StrategyClose:g.ticks?DuelExit:FilmHome,setup?"Back    Esc":"Leave room");
        line({x+30,y+104},{x+910,y+104},edge);
        auto chart=area.colossal?Rect{x+106,y+177,250,250}:Rect{x+30,y+177,400,250};
        if(setup){
            btn({x+30,y+121,42,39},DuelPrev,"<","Previous map",false,21);
            btn({x+388,y+121,42,39},DuelNext,">","Next map",false,21);
        }
        center({x+230,y+140},string(area.name())+"    /    "+num(int(area.id)+1)+" of "+num(mapCount),19,white,3,310);
        box({x+30,y+177,400,250},deep);
        dc->DrawBitmap(r.mapPreview(area.id,true,area.colossal),chart.box());
        outline(chart,edge);
        for(int i=0;i<2;++i){
            V p=area.home(i),at{chart.x+chart.w*p.x/area.W,chart.y+chart.h*p.z/area.H};
            ring(at,15,deep,0);ring(at,14,teamColor(i),1.5f);
            mark(at,9,teamColor(i));
        }
        text(x+30,y+448,num(area.W)+" x "+num(area.H)+"   /   "+num(rules.outposts)+" posts   /   "+num(rules.metal)+" metal each",15,muted,1,400);
        text(x+30,y+491,area.route(),15,white,1,400,0,true,52);
        line({x+454,y+126},{x+454,y+515},edge);
        float l=x+480;
        if(setup){
            text(l,y+135,"VICTORY RULE",13,muted,3);
            if(area.frontier())btn({l,y+154,207,41},DuelSize,area.colossal?"Frontier   /   Colossal":"Frontier   /   Standard");
            else btn({l,y+154,207,41},DuelMode,room.title(mode));
            btn({l+218,y+154,212,41},DuelTime,num(rules.minutes)+" minutes");
            text(l,y+225,room.goal(mode),15,ice,1,425,0,true,48);
            text(l,y+269,"CONDITIONS",13,muted,3);
            btn({l,y+286,207,40},DuelSky,"Weather    /    "+string(skyPresetNames[sky]));
            btn({l+218,y+286,212,40},DuelLight,"Light    /    "+string(lightPresetNames[light]));
            text(l,y+353,"HOST ADDRESS",13,muted,3);
            btn({l,y+370,430,40},CoopAdapter,"Change network     /     "+d.address);
            bool local=d.address=="127.0.0.1";
            string warn=local?"This PC only. Switch to a LAN address for a second PC.":"Trusted network only. Game traffic is unencrypted.";
            text(l,y+435,d.note.empty()?warn:d.note,14,local||!d.note.empty()?gold:muted,1,430,0,true,43);
            btn({l,y+468,430,48},DuelHost,"Create private room     Enter","",true,17);
            return;
        }
        text(l,y+136,string(room.title(mode))+"    /    "+num(rules.minutes)+" min    /    "+skyPresetNames[sky]+" weather    /    "+lightPresetNames[light]+" light",16,white,3,425);
        text(l,y+181,room.goal(mode),15,ice,1,425,0,true,54);
        if(peer.hosting){
            text(l,y+228,"ADDRESS                       INVITE",13,muted,3);
            text(l,y+253,peer.ip,16,white,4,151);text(l+156,y+253,peer.code,18,gold,4,119);
            btn({l+285,y+217,145,45},DuelCopy,"Copy invite");
        }else text(l,y+243,"Connected to "+peer.ip+"    /    Unranked",15,green,2,420);
        for(int i=0;i<2;++i){
            float top=y+286+i*53.f;bool me=i==peer.seat();
            box({l,top,430,46},deep);box({l,top,3,46},teamColor(i));
            mark({l+27,top+23},10,teamColor(i));
            text(l+53,top+24,string(i?"Guest HQ":"Host HQ")+(me?"    /    You":""),16,teamColor(i),2,230);
            string status=i&&!peer.joined?"Open seat":peer.ready[i]?"Ready":"Waiting";
            text(l+260,top+24,status,15,peer.ready[i]?green:muted,2,150,2);
        }
        string hint=!peer.joined?(g.ticks?"Clock stopped. Your guest can rejoin with the original invitation.":"Guest opens Join 3D LAN and pastes the invite."):
            "Both players must be ready. No career bonuses or rewards.";
        text(l,y+425,!peer.joined&&!d.note.empty()?d.note:hint,15,muted,1,430,0,true,55);
        if(peer.joined)btn({l,y+468,430,48},DuelReady,peer.ready[peer.seat()]?"Waiting for rival    /    Undo ready":"Ready     Enter","",true,17);
        else center({l+215,y+491},"Waiting for guest",17,gold,3,408);
    }

    string roomScore(int side){
        auto& g=a.game;auto& t=g.team[side];
        if(g.mode==MatchMode::Frontier)return decimal(t.outpostTicks*dt,2);
        if(g.mode==MatchMode::Hill)return duration(t.hillTicks*dt);
        return decimal(t.points,2);
    }
    void roomExitCard(){
        auto& d=a.strategy;auto& peer=d.ally;auto& g=a.game;
        bool finished=g.winner>=0,draw=g.winner>=g.players;
        float w=a.v.w,h=a.v.h,x=w*.5f-290,y=h*.5f-149;
        box({0,0,w,h},deep,.72f);box({x,y,580,298},panel,1,4);
        box({x,y,580,4},gold);
        text(x+26,y+35,d.room.duel?"PRIVATE DUEL    /    UNRANKED":"SHARED ARMY    /    LAN",14,ice,3);
        bool win=g.winner==peer.seat();
        string title=finished?(draw?"Draw":win?"Victory":"Defeat"):peer.hosting?"Close the room?":"Leave this match?";
        text(x+25,y+79,title,33,white,3);
        if(finished&&d.room.duel){
            for(int i=0;i<2;++i){
                string label=i==peer.seat()?"You":"Rival";
                text(x+27+i*274,y+130,label+"    "+roomScore(i),23,teamColor(i),3,257);
            }
            string reason=!g.result.empty()?g.result:g.mode==MatchMode::Hill?"Time holding C":g.mode==MatchMode::Frontier?"Cumulative outpost score":
                g.team[0].points==g.team[1].points?"Tied points. More posts held breaks a tie.":"Points remaining";
            text(x+27,y+179,reason+"    /    "+duration(g.time),16,muted,1,531);
        }else{
            string detail=finished?"Battle complete. The host keeps the result.":peer.hosting?
                "Closing this room ends the duel for both players.":d.room.duel?
                "Leaving pauses the duel. You can rejoin while the host keeps the room open.":
                "Your teammate can continue commanding the army without you.";
            text(x+27,y+151,detail,16,muted,1,517,0,true,81);
        }
        if(finished)btn({x+26,y+222,528,49},FilmHome,"Back to Home    Esc","",true,16);
        else{
            btn({x+26,y+222,252,49},DuelBack,peer.live()?"Keep playing    Esc":"Back to room    Esc","",true,16);
            btn({x+292,y+222,262,49},FilmHome,peer.hosting?"End duel":"Leave");
        }
    }
    void roomBar(){
        auto& d=a.strategy;auto& room=d.room;auto& peer=d.ally;auto& g=a.game;
        int seat=peer.seat();auto& t=g.team[seat];
        float w=a.v.w,h=a.v.h,cx=w/2;
        auto tint=teamColor(seat);
        box({0,0,w,60},deep,.97f);box({0,0,4,60},tint);
        mark({26,29},12,tint);
        text(51,17,"METAL",12,muted,3);
        text(51,40,num(t.metal)+"  +"+decimal(t.income,1),16,gold,2,150);
        text(208,17,"POWER FREE",12,muted,3);
        text(208,40,num(t.freePower()),16,t.freePower()>0?green:gold,2);
        if(room.duel){
            for(int i=0;i<2;++i){
                float at=cx+(i?122:-122);
                center({at,17},i==seat?"YOU":"RIVAL",12,teamColor(i),3,133);
                center({at,40},roomScore(i),21,teamColor(i),3,154);
            }
            center({cx,17},room.title(g.mode),13,white,2,128);
            center({cx,40},duration(max(0.f,g.rules.minutes*60.f-g.time)),19,gold,4,125);
            if((a.v.overview()||(fabsf(a.mouse.x-cx)<90&&a.mouse.z<60))&&!room.compact&&
               !(room.feedbackTime>0&&!peer.feedback.empty())){
                box({cx-327,67,654,31},deep,.93f,3);
                center({cx,82},room.goal(g.mode),14,ice,2,640);
            }
        }else center({cx,30},"CO-OP    /    "+string(g.nav.name())+"    /    "+duration(g.time),17,tint,3,390);
        btn({w-316,11,180,38},DuelHide,room.compact?"Show orders    Space":"Hide orders    Space");
        btn({w-124,11,108,38},DuelExit,"Leave    Esc");
        if(room.feedbackTime>0&&!peer.feedback.empty()){
            box({cx-232,67,464,29},deep,.93f,3);
            center({cx,81},peer.feedback,14,ice,2,450);
        }
        if(room.markerTime>0){
            auto point=room.marker;
            V p=a.v.screen(point,g.nav.height(point));
            ring(p,8+room.markerTime*14,gold,2,room.markerTime+.08f,a.v.pitch);
        }
        if(d.placing>=0){
            auto k=Kind(Mine+d.placing);
            float x=clamp(a.mouse.x,156.f,w-156),y=clamp(a.mouse.z-42,84.f,h-55);
            box({x-145,y-17,290,34},deep,.97f);
            center({x,y},string(spec[k].name)+"    /    Esc cancels",15,gold,2,280);
            cross(a.mouse,9,gold);
        }
        if(room.compact)return;
        auto* e=a.first();
        bool build=e&&e->k==Engineer,train=e&&producer(e->k);
        int n=build?ShieldHub-Mine+1:train?menuSlots(e->k):0;
        float top=h-(n?122.f:84.f);
        box({0,top,w,h-top},panel,.98f);
        line({0,top},{w,top},edge);
        btn({15,top+10,84,35},DuelHQ,"HQ   H");
        btn({105,top+10,124,35},DuelEngineer,"Engineer   E");
        string title=!e?"Select your HQ to train an engineer":a.selected.size()>1?
            num(a.selected.size())+" units selected":string(e->title())+"   /   T"+num(e->tier)+"   /   "+num(e->hp)+" HP";
        if(e){
            if(e->progress<1)title+="    "+num(e->progress*100)+"% built";
            else if(!e->queue.empty()){
                auto& job=e->queue.front();
                title+="     /     "+num(e->queue.size())+" queued     "+job.name()+"  ";
                title+=e->job==Job::Power?"Needs power":e->job==Job::Metal?"Needs metal":
                    e->job==Job::Tech?"Needs tech":e->job==Job::Idle?"Paused":
                    num(min(100.f,100*e->built/job.seconds()))+"%";
            }else if(transport(e->k))title+="    /    "+num(peer.passengers(g,*e))+" aboard";
        }
        text(248,top+27,title,15,white,2,w-697);
        float right=w-15;
        auto tool=[&](float width,int id,string label){
            right-=width;btn({right,top+10,width,35},id,label,"",false,13);right-=6;
        };
        if(n>6)tool(102,DuelPage,room.page?"1 to 6    Tab":"More    Tab");
        if(e&&!e->queue.empty())tool(105,DuelCancel,"Cancel last");
        if(e&&e->mobile())tool(85,DuelStop,"Stop   X");
        if(e&&e->up()&&e->upgradeable()&&e->tier<3)
            tool(145,DuelUpgrade,a.selected.size()>1?"Group tier   U":e->upgradePending?"Cancel tier   U":"Tier up   "+num(e->upgradeCost())+" M   U");
        if(!n){
            string hint=e&&transport(e->k)?"Right-click land to unload. Send land units to your transport to board.":
                "Right-click to move or attack     /     P patrol     /     Ctrl guard     /     Right-drag to pan     /     M map";
            center({cx,h-21},hint,14,muted,1,w-54);return;
        }
        int start=n>6?6*room.page:0;
        float tile=(w-24)/6;
        for(int i=start;i<min(n,start+6);++i){
            auto item=build?TrainingOrder{Kind(Mine+i),0}:menuOrder(e->k,i);
            auto k=item.kind;
            int id=build?CoopPlace+i:(item.loaded?CoopLoaded:CoopProduce)+k;
            Rect cell{15+(i-start)*tile,top+54,tile-6,56};
            bool active=build&&d.placing==i;
            bool hot=cell.has(a.mouse);
            box(cell,active?gold:hot?0x224656:0x142c3c,1,3);
            outline(cell,active?gold:hot?ice:edge);
            text(cell.x+10,cell.y+17,num(i-start+1)+"   "+item.name(),14,active?deep:white,2,cell.w-15);
            int output=supply(k);
            string cost=num(item.cost())+" M    "+(output?"+"+num(output):num(item.power()))+" P";
            text(cell.x+10,cell.y+39,cost,13,active?deep:item.cost()>t.metal?gold:ice,2,cell.w-16);
            a.buttons.push_back({cell,id,spec[k].hint});
            if(hot){
                string tip=item.loaded?"Includes "+num(item.cargo.size())+" vehicles. Right-click land to unload.":spec[k].hint;
                if(!build&&item.needsCore()&&!t.core)tip+="    /    Requires Tech core";
                float mid=clamp(cell.x+cell.w/2,325.f,w-325);
                box({mid-310,top-40,620,34},deep,.96f,3);
                center({mid,top-23},tip,15,white,1,602);
            }
        }
        if(n==1){
            text(40+tile,top+72,"First, train a hover engineer. Select it with E to build a base.",15,tint,2,w-60-tile);
            text(40+tile,top+96,"Expand onto gold deposits, add reactors for power, then train an army at a factory.",14,muted,1,w-60-tile);
        }
    }
