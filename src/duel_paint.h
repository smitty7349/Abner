    #include "room_lobby.h"
    string roomScore(int side){
        auto& g=a.game;auto& t=g.team[side];
        if(g.mode==MatchMode::Frontier)return decimal(t.outpostTicks*dt,2);
        if(g.mode==MatchMode::Hill)return duration(t.hillTicks*dt);
        return decimal(t.points,2);
    }
    string roomSide(int side){
        auto& peer=a.strategy.ally;
        if(peer.pairs)return string(side?"Bravo":"Alpha")+(side==peer.seat()?" (you)":"");
        if(side==peer.seat())return "You";
        return string(peer.humans&(1<<side)?"Player ":"AI ")+num(side+1);
    }
    void roomExitCard(){
        auto& d=a.strategy;auto& peer=d.ally;auto& g=a.game;
        bool finished=g.winner>=0,draw=g.winner>=g.players;
        int rows=finished&&d.room.duel?g.players:1;
        float w=a.v.w,h=a.v.h,x=w*.5f-304,height=246+rows*47.f,y=(h-height)/2;
        box({0,0,w,h},deep,.72f);box({x,y,608,height},panel,1,4);box({x,y,608,4},gold);
        text(x+26,y+35,peer.spectator()?"SPECTATOR    /    PRIVATE LAN":d.room.duel?
             "PRIVATE MATCH    /    UNRANKED":"SHARED ARMY    /    LAN",14,ice,3);
        string title=peer.hosting?"Close the room?":peer.spectator()?"Stop watching?":"Leave this match?";
        if(finished)title=draw?"Draw":peer.spectator()?roomSide(g.winner)+" wins":
            g.winner==peer.seat()?"Victory":"Defeat";
        text(x+25,y+79,title,33,white,3);
        if(finished&&d.room.duel){
            for(int i=0;i<g.players;++i){
                float top=y+114+47*i;
                auto tint=teamColor(i);
                box({x+26,top,556,41},deep);box({x+26,top,4,41},tint);
                text(x+42,top+20,roomSide(i),17,tint,2,214);
                if(g.winner==i)text(x+254,top+20,"WINNER",13,gold,3,100);
                text(x+365,top+20,roomScore(i),19,tint,2,195,2);
            }
            text(x+27,y+height-105,g.result+"    /    "+duration(g.time),16,muted,1,550);
        }else{
            string detail=finished?"Battle complete. The host keeps the result.":peer.hosting?
                "Closing this room ends the match for everyone.":peer.spectator()?
                "The commanders will keep playing. You can rejoin with your spectator invitation.":d.room.duel?
                "Leaving pauses the match. Rejoin using your own invite while the host keeps the room open.":
                "Your teammate can continue commanding the army without you.";
            text(x+27,y+151,detail,16,muted,1,545,0,true,81);
        }
        if(finished)btn({x+26,y+height-76,556,49},FilmHome,"Back to Home    Esc","",true,16);
        else{
            btn({x+26,y+height-76,265,49},DuelBack,peer.spectator()?"Keep watching    Esc":
                peer.live()?"Keep playing    Esc":"Back to room    Esc","",true,16);
            btn({x+304,y+height-76,278,49},FilmHome,peer.hosting?"End match":"Leave");
        }
    }
    void watchBar(){
        auto& d=a.strategy;auto& room=d.room;auto& peer=d.ally;auto& g=a.game;
        if(room.compact)return;
        float w=a.v.w,top=a.v.h-57;
        box({0,top,w,57},panel,.96f);
        text(19,top+28,"HQ",14,muted,3);
        for(int i=0;i<peer.seats;++i){
            float x=60+i*58.f;
            btn({x,top+10,49,35},WatchHQ+i,num(i+1));
            box({x,top+43,49,3},teamColor(peer.pairs?i%2:i));
        }
        float left=64+peer.seats*58.f;
        btn({left,top+10,183,35},WatchPost,"Next outpost    Tab");
        auto* tracked=room.following?g.get(room.following):nullptr;
        if(tracked){
            btn({left+196,top+10,153,35},WatchFree,"Free camera    F","",true);
            text(left+365,top+28,"Following    /    "+roomSide(tracked->side)+"    /    "+tracked->title(),16,
                 teamColor(tracked->side),2,w-left-385);
        }else text(left+202,top+28,"Click a unit to follow    /    Click terrain to focus    /    Right-drag to pan    /    M map",15,muted,1,w-left-222);
    }
    void roomBar(){
        auto& d=a.strategy;auto& room=d.room;auto& peer=d.ally;auto& g=a.game;
        int seat=peer.seat();
        float w=a.v.w,h=a.v.h,cx=w/2;
        auto tint=teamColor(seat);
        box({0,0,w,60},deep,.97f);box({0,0,4,60},tint);mark({26,29},12,tint);
        if(peer.spectator()){
            text(51,18,"SPECTATOR    /    LIVE",14,gold,3);
            text(51,40,"Full vision    /    Read only",14,muted,1);
        }else{
            auto& t=g.team[seat];
            text(51,17,peer.pairs?"TEAM METAL":"METAL",12,muted,3);
            text(51,40,num(t.metal)+"  +"+decimal(t.income,1),16,gold,2,150);
            text(198,17,"POWER FREE",12,muted,3);
            text(198,40,num(t.freePower()),16,t.freePower()>0?green:gold,2);
        }
        if(room.duel){
            for(int i=0;i<g.players;++i){
                float at=cx+(g.players==2?(i?138.f:-138.f):i==0?-254.f:i==1?-138.f:i==2?138.f:254.f);
                center({at,17},roomSide(i),13,teamColor(i),3,111);
                center({at,40},roomScore(i),19,teamColor(i),3,111);
            }
            center({cx,17},room.title(g.mode),13,white,2,128);
            center({cx,40},duration(max(0.f,g.rules.minutes*60.f-g.time)),19,gold,4,125);
            if((a.v.overview()||(fabsf(a.mouse.x-cx)<90&&a.mouse.z<60))&&!room.compact&&
               !(room.feedbackTime>0&&!peer.feedback.empty())&&room.copyTime<=0){
                box({cx-327,67,654,31},deep,.93f,3);
                center({cx,82},room.goal(g.mode),14,ice,2,640);
            }
        }else center({cx,30},"CO-OP    /    "+string(g.nav.name())+"    /    "+duration(g.time),17,tint,3,390);
        if(peer.allowSpectator&&!peer.spectator()){
            if(peer.connected&16)center({w-277,30},"Watching",13,gold,3,83);
            else if(peer.hosting)btn({w-320,11,86,38},RoomInvite+4,"Viewer   F4","Copy spectator invite",false,13);
            btn({w-224,11,90,38},DuelHide,room.compact?"Show   Space":"Hide   Space","",false,12);
        }else btn({w-309,11,172,38},DuelHide,peer.spectator()?(room.compact?"Camera    Space":"Hide bar    Space"):
            room.compact?"Show orders    Space":"Hide orders    Space");
        btn({w-124,11,108,38},DuelExit,"Leave    Esc");
        if(peer.spectator()){watchBar();return;}
        auto& t=g.team[seat];
        if(room.copyTime>0){
            box({cx-232,67,464,29},deep,.93f,3);
            center({cx,81},d.note,14,ice,2,450);
        }else if(room.feedbackTime>0&&!peer.feedback.empty()){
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
                "Right-click to move or attack   /   Hover leader + Shift+F to follow   /   P patrol   /   Ctrl guard   /   Right-drag to pan   /   M map";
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
