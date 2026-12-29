    // The numbered map, invitations and spectator shortcuts all use the same
    // physical seat order. Pairs share a color, controls and score.
    void roomLobby(){
        auto& d=a.strategy;auto& room=d.room;auto& peer=d.ally;auto& g=a.game;
        bool setup=room.configuring;
        Landscape area=setup?room.preview():Landscape(g.nav.id,g.nav.seed,g.nav.colossal);
        auto rules=setup?room.rules():g.rules;
        auto mode=setup?room.mode():g.mode;
        int sky=setup?room.sky:g.career.weatherMode(),light=setup?room.light:g.career.lightMode;
        int format=setup?room.format:g.lineup(),count=setup?room.count():peer.seats;
        int humans=setup?room.humans:peer.humans;
        bool paired=format==3,watching=setup?room.allowSpectator:peer.allowSpectator;
        float w=a.v.w,h=a.v.h,x=w/2-512,y=h/2-316;
        float l=x+30,rgt=x+484;
        box({0,0,w,h},deep,.78f);
        box({x,y,1024,632},panel,1,5);box({x,y,1024,3},gold);
        text(l,y+30,"PRIVATE LAN    /    3D MATCH    /    "+string(ABNER_BUILD),13,ice,3);
        text(l,y+64,setup?"Host a match":g.ticks?"Match paused":"Ready room",29,white,3);
        btn({x+866,y+25,128,40},setup?StrategyClose:g.ticks?DuelExit:FilmHome,setup?"Back    Esc":"Leave room");
        line({l,y+93},{x+994,y+93},edge);line({x+452,y+112},{x+452,y+530},edge);
        if(setup){
            btn({l,y+109,40,36},DuelPrev,"<","Previous map",false,19);
            btn({l+354,y+109,40,36},DuelNext,">","Next map",false,19);
        }
        center({l+197,y+126},area.name(),20,white,3,307);
        Rect chart=area.colossal?Rect{l+74,y+157,246,246}:Rect{l,y+157,394,246};
        box({l,y+157,394,246},deep);
        dc->DrawBitmap(r.mapPreview(area.id,true,area.colossal),chart.box());outline(chart,edge);
        for(int i=0;i<count;++i){
            auto tint=teamColor(paired?i%2:i);
            V p=area.home(room.start(i,paired)),at{chart.x+chart.w*p.x/area.W,chart.y+chart.h*p.z/area.H};
            ring(at,14,deep,0);ring(at,13,tint,2);
            center(at,num(i+1),15,tint,3,24);
        }
        text(l,y+423,num(area.W)+" x "+num(area.H)+"    /    "+num(rules.outposts)+" posts    /    "+
            num(rules.metal)+" metal per HQ",15,muted,1,397);
        if(setup){
            if(area.frontier())btn({l,y+447,192,37},DuelSize,area.colossal?"Frontier   /   Colossal":"Frontier   /   Standard");
            else btn({l,y+447,192,37},DuelMode,room.title(mode));
            btn({l+202,y+447,192,37},DuelTime,num(rules.minutes)+" minutes");
            btn({l,y+493,192,37},DuelSky,"Weather    /    "+string(skyPresetNames[sky]));
            btn({l+202,y+493,192,37},DuelLight,"Light    /    "+string(lightPresetNames[light]));
            for(int i=0;i<4;++i)
                btn({rgt+130*i,y+109,120,36},RoomFormat+i,i==1?"3 solo":i==2?"4 solo":lineupLabel(i),"",format==i,15);
            text(rgt,y+174,"COMMANDERS",13,muted,3);
            if(paired){
                btn({rgt+130,y+158,185,32},RoomFriends,"Friends vs AI","",humans==5,14);
                btn({rgt+325,y+158,185,32},RoomRivals,"Rivals + AI allies","",humans==3,14);
            }else text(rgt+122,y+174,"Click a slot to change Human or AI",14,muted,1,388,2);
            for(int i=0;i<count;++i){
                float top=y+203+i*46.f;
                bool real=(humans&(1<<i))!=0;
                auto tint=teamColor(paired?i%2:i);
                box({rgt,top,510,39},deep);box({rgt,top,3,39},tint);
                text(rgt+16,top+20,num(i+1),16,tint,3);
                text(rgt+54,top+20,room.label(i,paired),16,tint,2);
                if(i)btn({rgt+331,top+3,173,33},RoomController+i,real?"Human":"AI","Change commander");
                else text(rgt+331,top+20,"You    /    Host",15,white,2,173,1);
            }
            if(count<4)text(rgt+10,y+204+count*46.f+(4-count)*21,area.route(),15,muted,1,486,0,true,43);
            bool hasBots=humans!=(1<<count)-1;
            if(hasBots)btn({rgt,y+400,247,38},RoomAI,"AI skill    /    "+string(levelName(room.difficulty)));
            else center({rgt+123,y+419},"All human players",15,muted,1,246);
            btn({rgt+257,y+400,253,38},RoomObserver,watching?"Spectator   /   On":"Spectator   /   Off","",watching);
            text(rgt,y+466,paired?"Allies share units, metal, power and vision.":format?
                "Each HQ has its own army on a Frontier map.":"Each player starts with one HQ and a separate army.",15,white,2,510);
            text(rgt,y+505,room.goal(mode),15,ice,1,509,0,true,46);
        }else{
            text(l,y+458,string(room.title(mode))+"    /    "+num(rules.minutes)+" min    /    "+
                 skyPresetNames[sky]+" weather    /    "+lightPresetNames[light]+" light",15,white,2,397);
            text(l,y+502,room.goal(mode),15,ice,1,392,0,true,49);
            text(rgt,y+125,lineupLabel(format)+"    /    "+(paired?"Shared armies":"Independent armies"),20,white,3,510);
            text(rgt,y+158,(peer.hosting?"Host address    ":"Connected to    ")+peer.ip,15,muted,2,307);
            if(humans!=(1<<count)-1)text(rgt+310,y+158,"AI    /    "+string(levelName(g.difficulty)),15,muted,2,200,2);
            for(int i=0;i<=4;++i){
                bool observer=i==4;
                if(observer?!watching:i>=count)continue;
                bool me=i==peer.slot,used=(peer.connected&(1<<i))!=0,bot=!observer&&!(humans&(1<<i));
                float top=y+187+(observer?count:i)*52.f;
                auto tint=observer?gold:teamColor(paired?i%2:i);
                box({rgt,top,510,46},deep);box({rgt,top,3,46},tint);
                text(rgt+12,top+23,observer?"S":num(i+1),15,tint,3);
                text(rgt+39,top+23,room.label(i,paired)+(me?"   (you)":""),15,tint,2,154);
                string status=bot?"AI":!used?(observer?"Optional":g.ticks?"Rejoin":"Open"):
                    observer?"Watching":peer.ready[i]?"Ready":"Waiting";
                text(rgt+196,top+23,status,14,bot?muted:status=="Ready"?green:white,2,83);
                if(peer.hosting&&i&&!bot){
                    text(rgt+273,top+23,peer.inviteFor(i),16,gold,4,103);
                    btn({rgt+370,top+6,132,34},i==1?DuelCopy:RoomInvite+i,"Copy invite");
                }
            }
            string note=peer.spectator()?"Full battlefield view. You can watch without giving orders.":
                peer.hosting?"Send each person their own invite. Keep the room open for rejoins.":
                paired?"Your team shares units, metal, power and vision.":"Your orders affect your own army only.";
            if(watching&&!peer.spectator())note+=" The spectator can see all armies.";
            text(rgt,y+491,room.copyTime>0?d.note:note,15,room.copyTime>0?green:muted,1,510,0,true,68);
        }
        line({l,y+548},{x+994,y+548},edge);
        if(setup){
            btn({l,y+568,304,43},CoopAdapter,"Network    /    "+d.address);
            bool local=d.address=="127.0.0.1";
            string warn=local?"This PC only. Switch to a LAN address for another PC.":"Trusted private LAN only. Match traffic is unencrypted.";
            text(l+321,y+590,d.note.empty()?warn:d.note,14,local||!d.note.empty()?gold:muted,1,320,0,true,55);
            btn({x+694,y+566,300,46},DuelHost,"Create private room    Enter","",true,16);
        }else{
            text(l,y+589,"All human commanders must be ready. Career bonuses and XP are off.",16,muted,1,632);
            if(peer.spectator())center({x+844,y+589},"Waiting for commanders",16,gold,2,298);
            else btn({x+694,y+566,300,46},DuelReady,peer.ready[peer.slot]?"Waiting   /   Undo ready":"Ready     Enter","",true,17);
        }
    }
