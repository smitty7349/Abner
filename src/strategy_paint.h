    #include "duel_paint.h"
    void strategyStrip(){
        auto& d=a.strategy;
        if(!d.drill&&!d.ally.wire)return;
        float w=a.v.w;
        string status=d.drill?"PRACTICE   /   Progress off":d.ally.joined?"CO-OP    /    Connected":"CO-OP    /    "+d.ally.code;
        if(d.phase<int(d.stages.size()))status="HOLD   "+string(1,char('A'+d.stages[d.phase]))+
            "     "+num(d.hold/ticksPerSecond)+" / 20s     Stage "+num(d.phase+1)+" of "+num(int(d.stages.size()));
        btn({w*.5f-135,a.v.h-217,270,26},StrategyOpen,status,"Strategic command",false,13);
    }
    void strategyHub(){
        auto& d=a.strategy;auto& room=d.ally;
        float w=a.v.w,h=a.v.h,x=w/2-390,y=h/2-234;
        box({0,0,w,h},deep,.75f);box({x,y,780,468},panel,.99f,5);
        box({x,y,780,3},gold);
        text(x+29,y+35,"FIELD COMMAND     /     "+string(ABNER_BUILD),13,ice,3);
        text(x+28,y+73,d.connecting?"Join a 3D battle":"Strategic command",30,white,3);
        btn({x+642,y+24,110,34},StrategyClose,"Back    Esc");
        line({x+28,y+104},{x+752,y+104},edge);
        auto row=[&](int n,int id,string label,string hint,bool on=false){
            float top=y+127+n*65.f;
            btn({x+28,top,245,46},id,label,hint,on,16);
            text(x+295,top+23,hint,15,muted,1,450,0,true,43);
        };
        if(d.connecting){
            row(0,CoopAddress,d.address.empty()?"Host IPv4":d.address,"Type the host's private IPv4 address.",!d.editCode);
            row(1,CoopCode,d.code.empty()?"Invite code":d.code,"Enter the eight digits. Tab switches fields.",d.editCode);
            if(!room.wire){
                row(2,CoopStart,"Join     Enter","Paste a player or spectator invite. Match the host's build.");
                btn({x+28,y+319,245,42},DuelPaste,"Paste invite    Ctrl+V");
            }
            text(x+295,y+340,"Trusted private network only. Traffic is unencrypted.",15,gold,2);
        }else if(a.menu){
            row(0,FilmPlay,"Watch last battle","Review the 3D battle, inspect losses or take command in practice.",true);
            row(1,StudioCreate,"Scenario editor","Use "+string(a.game.nav.name())+". Choose another map and rules in Skirmish, then press Ctrl+F2.");
            row(2,StudioLoad,"Load operation    "+num(d.slot),"Open a saved deployment. Practice games leave your career and XP unchanged.");
            btn({x+28,y+320,117,44},StudioSlot,"Slot  "+num(d.slot)+"  /  3");
            btn({x+152,y+320,121,44},CoopJoin,"Join 3D LAN");
            btn({x+280,y+320,146,44},DuelSetup,"Host 3D match");
            text(x+449,y+341,"Co-op host? Ctrl+F2 in a skirmish.",14,muted,1,310);
        }else{
            row(0,7100,"Battalions","Save a squad, maintain strength and set retreat rules.");
            row(1,7200,"Field logistics","Check supply lines. Build or demolish a crossing.");
            row(2,7300,"Diplomacy","Choose a rival to negotiate with or call your allies.");
            if(room.wire){
                btn({x+28,y+320,117,44},CoopStop,"Close room");
                btn({x+152,y+320,121,44},DuelCopy,"Copy invite");
                text(x+295,y+340,room.ip+"    /    "+room.code+"    /    "+room.notice,15,muted,1,443,0,true,48);
            }else if(!d.drill&&a.game.winner<0){
                btn({x+28,y+320,117,44},CoopAdapter,"Network");
                btn({x+152,y+320,121,44},CoopHost,"Host 3D LAN");
                text(x+295,y+340,d.address.empty()?"One trusted teammate shares your army and spending.":d.address+"    /    Private LAN only. Unencrypted.",15,muted,1,450);
            }
        }
        line({x+28,y+389},{x+752,y+389},edge);
        string hint=a.menu?"F2 from Home. Ctrl+F2 during a battle.":"Close this panel to continue the battle.";
        if(!a.menu&&room.wire)hint="Shared control. Only invite people you trust. Traffic is unencrypted.";
        text(x+30,y+426,d.note.empty()?hint:d.note,15,d.note.empty()?ice:gold,2,710,0,true,54);
    }
    void strategyHud(){
        auto& d=a.strategy;auto& f=d.film;auto& g=a.game;auto& v=a.v;
        float h=v.h,w=v.w;
        if(d.room.configuring){roomLobby();return;}
        if(d.panel){strategyHub();return;}
        if(d.commanding()&&(d.room.leave||g.winner>=0)){roomExitCard();return;}
        if(d.room.duel&&!d.ally.live()){roomLobby();return;}
        auto at=[&](V p){return v.screen(p,g.nav.height(p));};
        float base=h-(d.editing&&d.tools?201.f:d.commanding()&&d.room.compact?0.f:119.f);
        if(d.commanding())for(V p:g.seams){
            V pos=at(p);if(pos.x<0||pos.x>w||pos.z<0||pos.z>h)continue;
            bool taken=false;
            for(auto& u:g.all)if(u.k==Mine&&u.active()&&sq(u.p-p)<1&&
                (r.observer<0||u.side==r.observer||g.seen(u,r.observer)==2)){taken=true;break;}
            if(!taken)oreMarker(pos,g.rareDeposit(p),v.span>130?3.f:6.f);
        }
        if(d.watching&&f.heat){
            // Accumulated unit-seconds per ground cell over the entire film.
            auto& grid=f.density[max(0,f.side)];
            auto peak=*std::max_element(grid.begin(),grid.end());
            if(peak)for(int z=0;z<f.rows;++z)for(int x=0;x<f.columns;++x){
                auto n=grid[z*f.columns+x];if(!n)continue;
                float den=log1pf(float(n))/log1pf(float(peak));
                V p=at({(x+.5f)*g.nav.W/f.columns,(z+.5f)*g.nav.H/f.rows});
                ring(p,max(4.f,g.nav.W*v.scale()*.55f/f.columns),den>.65f?red:gold,0,den*.43f,v.pitch);
            }
        }
        for(int i=0;i<int(g.beacons.size());++i){
            auto& b=g.beacons[i];V p=at(b.p);
            auto c=b.owner<0?gold:teamColor(b.owner);
            if(d.commanding()){
                if(v.span<160)ring(p,Beacon::radius*v.scale(),b.contested?gold:c,1.6f,.67f,v.pitch);
                if(b.contested)ring(p,17,gold,2);
                float progress=fabsf(b.claim);
                if(progress>.001f&&progress<.999f){
                    int side=g.mode==MatchMode::Frontier?b.claimant:int(b.claim<0);
                    box({p.x-16,p.z+19,32,4},deep);
                    box({p.x-16,p.z+19,32*progress,4},teamColor(side));
                }
            }
            ring(p,13,deep,0);ring(p,13,c,2);center(p,string(1,char('A'+i)),14,c,3);
        }
        for(auto& e:g.all)if(e.active()&&(r.observer<0||e.side==r.observer||g.seen(e,r.observer)==2)){
            V p=v.screen(e.p,g.nav.height(e.p)+airY(e.k));
            if(p.x<0||p.x>w||p.z<0||p.z>h)continue;
            if(v.span>76&&d.room.duel&&e.k==HQ){
                int number=1+e.side+e.wing*g.players;
                ring(p,12,deep,0);ring(p,11,teamColor(e.side),2);
                center(p,num(number),13,teamColor(e.side),3,22);
            }else if(v.span>76)ring(p,e.mobile()?3.f:5.f,teamColor(e.side),0);
            if(d.commanding()&&(a.chosen(e.id)||d.room.following==e.id)){
                ring(p,12,green,2);
                box({p.x-16,p.z-19,32,4},deep);
                box({p.x-16,p.z-19,32*clamp(e.hp/e.type().hp,0.f,1.f),4},green);
            }
            if(dist(p,a.mouse)<10&&p.z>80&&p.z<base){
                box({p.x-90,p.z-40,180,25},deep,.95f);
                center(p-V{0,28},string(e.title())+"   "+num(e.hp)+" HP",13,teamColor(e.side),2,178);
            }
        }
        if(d.box&&d.commanding()&&!d.ally.spectator())outline({min(d.anchor.x,a.mouse.x),min(d.anchor.z,a.mouse.z),
            fabsf(a.mouse.x-d.anchor.x),fabsf(a.mouse.z-d.anchor.z)},ice);
        if(d.commanding()){roomBar();return;}
        box({0,0,w,55},deep,.97f);box({0,base,w,h-base},panel,.97f);
        text(24,27,d.editing?"SCENARIO EDITOR":"BATTLE REVIEW",16,gold,3);
        text(209,27,g.nav.name(),16,white,3,197);
        text(411,27,d.editing?"Right-drag to pan     /     M for map":duration(g.time)+"     /     WASD    Pan      M    Map",14,muted,2,d.watching?w-718:325);
        btn({w-156,10,135,35},FilmHome,"Home    Esc");
        auto tabs=[&](int i,int n,float y,int id,string label,bool hot=false){
            float dx=(w-32)/n;
            btn({19+i*dx,y,dx-6,33},id,label,"",hot,13);
        };
        if(d.watching){
            int side=max(0,f.side);auto& ledger=g.armies[side];
            auto& combat=ledger.combat;
            string caption=f.side<0?"Full view   /   Your stats":playerName(side);
            string stats=caption+"     /     Kills  "+num(combat.kills)+"     /     Metal destroyed  "+
                num(combat.destroyedValue)+"     /     Reclaimed  "+num(combat.salvage);
            if(f.heat)stats+="     /     "+playerName(side)+" presence across the match";
            text(25,base+17,d.note.empty()?stats:d.note,14,ice,2,w-52);
            float frac=float(g.ticks-f.first())/max(1,f.end()-f.first());
            box({38,base+44,w-76,4},edge);box({38,base+44,(w-76)*frac,4},ice);
            ring({38+(w-76)*frac,base+46},6,gold,0);
            a.buttons.push_back({{30,base+32,w-60,28},FilmTrack,"Seek"});
            int k=0;
            auto tab=[&](int id,string label,bool hot=false){tabs(k++,8,base+70,id,label,hot);};
            tab(FilmPrev,"-15s");tab(FilmPause,f.play?"Pause":"Play",true);tab(FilmNext,"+15s");
            tab(FilmFaster,num(f.rate)+"x");tab(FilmSide,"View    V");tab(FilmHeat,"Heatmap",f.heat);
            tab(FilmNextLoss,"Next loss");tab(FilmFork,"Take over");
            btn({w-296,10,129,35},FilmReport,"Analysis","",f.report);
            if(f.report)filmReport(side);
        }else if(d.editing){
            string steps;
            for(int i:d.stages)steps+=(steps.empty()?"":" > ")+string(1,char('A'+i));
            text(23,base+18,d.note,14,ice,2,w-350);
            text(w-325,base+18,steps.empty()?"Standard victory":steps,14,gold,3,300,2);
            if(d.tools)for(int i=0;i<14;++i)tabs(i%7,7,base+36+(i/7)*36.f,StudioBrush+i,spec[d.brushes[i]].name,d.brush==i);
            float y=h-87;
            tabs(0,8,y,StudioSide,d.side?"Enemy AI":"Your army");
            tabs(1,8,y,StudioUndo,"Undo");tabs(2,8,y,StudioStages,"Set route",d.brush<0);
            tabs(3,8,y,StudioPreset,"Breakthrough");tabs(4,8,y,StudioMastery,"Mastery");
            tabs(5,8,y,StudioSlot,"Slot "+num(d.slot));tabs(6,8,y,StudioSave,"Save");
            tabs(7,8,y,StudioStart,"Play",true);
            center({w/2,h-12},masteryPerk(d.kit),12,ice,2,w-30);
            center({w/2,h-30},string(d.options[d.kit])+(d.kit?"    /    "+string(d.branches[d.kit])+"   "+num(d.rank(a.commander(),d.kit))+"/10    /    Extra troops at 5 and 10":"   /   Cycle Mastery for an optional starting detachment."),13,muted,2,w-30);
        }
    }
    void filmReport(int side){
        auto& g=a.game;
        Journal j{};
        j.armies=g.armies;j.players=g.players;
        auto& s=j.armies[side];
        const float x=a.v.w/2-310,y=65;
        box({x,y,620,330},deep,.98f);
        box({x,y,620,3},teamColor(side));
        text(x+18,y+26,playerName(side)+"    /    "+duration(g.time),17,white,3,250);
        int spent=0;
        vector<Kind> types;
        for(auto k:roster){
            spent+=int(spec[k].cost*s.lost[k]);
            if(s.trained[k]||s.lost[k]||s.defeats[k]||s.captures[k])types.push_back(k);
        }
        text(x+265,y+26,"Lost units at base cost    "+num(spent)+" M",15,gold,2,340);
        std::stable_sort(types.begin(),types.end(),[&](Kind l,Kind m){
            return s.trained[l]+s.lost[l]>s.trained[m]+s.lost[m];
        });
        text(x+18,y+62,"MOST ACTIVE TYPES",13,muted,3);
        const char* heads[]={"Built","Lost","Kills","Caps"};
        for(int i=0;i<4;++i)center({x+288+89*i,y+62},heads[i],14,muted,2);
        for(int n=0;n<min(5,int(types.size()));++n){
            float row=y+91+28*n;
            Kind k=types[n];
            if(n%2==0)box({x+10,row-13,600,26},panel);
            text(x+18,row,spec[k].name,15,white,2,215);
            for(int i=0;i<4;++i)center({x+288+89*i,row},num(activity(s,i,k)),15,i==1?gold:ice,2);
        }
        if(types.empty())center({x+310,y+146},"No unit activity yet. Advance the recording to see the first orders.",15,muted,1,570);
        line({x+18,y+231},{x+602,y+231},edge);
        text(x+18,y+252,"TRY IN PRACTICE",13,gold,3);
        text(x+18,y+291,coaching(j,side),15,ice,1,580,0,true,57);
    }
