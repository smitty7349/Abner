// Drawn in virtual pixels, including in a minimum-size window.
    float pulse(float rate=3)const{return a.prefs.reduced?.5f:.5f+.5f*sinf(a.clock*rate);}
    void stars(V p,int mask,float spacing,float size){
        for(int i=0;i<3;++i){
            V c=p+V{spacing*i,0};
            bool filled=mask&(1<<i);
            diamond(c,size,filled?gold:edge);
            if(filled)for(float r0=size-3;r0>0;r0-=1.6f)diamond(c,r0,gold);
        }
    }
    void title(){
        float w=a.v.w,h=a.v.h,x=max(60.f,w*.065f),y=h*.5f-311;
        auto& log=a.book();
        int n=log.next();
        dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        for(int i=0;i<320;++i){
            float f=i/320.f;
            box({w*f,0,w/320.f,h},deep,clamp((.607f-f)*3.25f,.025f,.976f));
            box({0,h*f,w,h/320.f},deep,.88f*clamp((f-.79f)*5,0.f,1.f)+.42f*clamp((.13f-f)*8,0.f,1.f));
        }
        dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        mark({x+35,y+56},38,gold);
        text(x+97,y+63,"ABNER",104,white,3,400);
        line({x,y+132},{x+61,y+132},ice,2);
        text(x+85,y+132,"B R E A K W A T E R",22,ice,3);
        line({x+314,y+132},{x+442,y+132},ice,2,.58f);
        text(x,y+185,a.profiles.current().name,17,white,2,188);
        text(x+190,y+185,std::to_string(log.wins)+" wins    /    "+std::to_string(log.played)+" matches",15,muted,1,252,2);
        auto row=[&](float top,int id,const string& name,const string& detail,const char* shortcut,bool primary){
            Rect rect{x,y+top,442,78};
            bool hot=rect.has(a.mouse);
            box(rect,primary?(hot?0xffd57c:gold):hot?0x214558:0x102939,primary?1:.94f,3);
            if(!primary)outline(rect,hot?ice:edge);
            text(x+21,y+top+27,name,24,primary?deep:white,3);
            text(x+21,y+top+54,detail,14,primary?0x423318:muted,1,374);
            text(x+343,y+top+37,shortcut,15,primary?deep:ice,4,79,2);
            if(hot)box({x-8,y+top,3,78},primary?gold:ice);
            a.buttons.push_back({rect,id,{}});
        };
        string next=n==operationCount?"All missions cleared":operationNumber(n)+"   "+operations[n].name;
        row(214,CampaignScreen,n==0?"Campaign":n==operationCount?"Replay campaign":"Continue campaign",
            next+"     /     "+std::to_string(log.stars())+" of "+std::to_string(campaignStars)+" stars","ENTER",true);
        row(303,SkirmishScreen,"Skirmish",std::to_string(mapCount)+" maps    /    6 modes    /    Up to 7 rivals","S",false);
        row(392,AcademyOpen,"Commander Academy",std::to_string(bitCount(a.commander().academy))+" / "+num(Academy::count)+" drills     /     29 units + 2 experimentals","A",false);
        btn({x,y+489,142,42},ProfilePanel,"Profile    O");
        btn({x+150,y+489,142,42},Options,"Options   F10");
        btn({x+300,y+489,142,42},Help,"Manual    F1");
        auto& c=a.commander();
        string rank=c.designation();
        btn({x,y+546,a.hasSave()?265.f:442.f,44},CareerScreen,"Commander career     /     L"+std::to_string(c.level())+"     R","",false,16);
        if(a.hasSave())btn({x+275,y+546,167,44},ResumeRun,"Resume save","",true,16);
        btn({x,y+604,105,36},Exit,"Exit game");
        btn({x+114,y+604,159,36},Multiplayer,"Multiplayer   M","Host or join a private Fronts match");
        if(!a.careerNote.empty())text(x,y+660,a.careerNote,14,red,1,441);
        text(w-520,51,a.profiles.current().name+"    /    "+rank+"    +"+std::to_string(c.points())+" skill points",16,paintColor[c.paint],2,457,2);
        btn({w-257,76,194,39},CombinedUse,"Unit history   U","Compare every saved army on this profile");
        btn({w-461,76,194,39},Practice,"Guided practice   P","Learn the basic controls without opposition");
        if(a.hasSave())btn({x+282,y+604,160,36},App::BrowseSaves,"Saved games    F9","Choose a slot or restore an autosave.");
        if(!a.hasSave()||a.saveError)text(x+277,y+622+(a.hasSave()?34:0),a.saveError?"Saving paused":ABNER_BUILD,12,a.saveError?red:muted,4,165,2);
        btn({w-323,131,260,44},StrategyOpen,"Strategic command    F2","3D replay, scenario editor and private matches",false,16);
        btn({w-461,191,194,44},DuelSetup,"Host 3D match","Duel, free-for-all or teams with AI on your private network",false,16);
        btn({w-257,191,194,44},CoopJoin,"Join 3D LAN","Join a match, watch or share an army",false,16);
        float rx=w-66;
        text(rx-376,h-65,a.game.nav.name(),23,white,3,376,2);
        text(rx-376,h-36,"F12    KEYBOARD NAVIGATION    /    F1    MANUAL",13,ice,2,376,2);
        ring({rx+19,h-37},4,ice,0);ring({rx+19,h-37},7+pulse()*5,ice,1.4f,1-.8f*pulse());
    }
    string cacheGoal(const Operation& op){
        return op.cacheTarget==1?"Secure a Tide Cache":"Secure "+std::to_string(op.cacheTarget)+" Tide Caches";
    }
    void campaign(){
        float w=a.v.w,h=a.v.h,x=w/2-561,y=h/2-334,q=x+424;
        box({0,0,w,h},deep,.86f);
        auto& log=a.book();
        int n=a.mission;
        const auto& op=operations[n];
        bool ready=log.open(n);
        mark({x+21,y+25},21,gold);
        text(x+65,y+30,"Breakwater",40,white,3);
        text(x+307,y+28,a.eliteNext?"ELITE    /    +600 XP":"C A M P A I G N",15,ice,2);
        text(x+576,y+27,a.profiles.current().name+"    /    "+std::to_string(log.stars())+" of "+std::to_string(campaignStars)+" stars",17,gold,2,376,2);
        btn({x+974,y+6,148,40},TitleScreen,"Home   Esc");
        for(int i=0;i<int(operations.size());++i){
            const auto& entry=operations[i];
            Rect row{x,y+76+41.f*i,396,38};
            float cy=row.y+row.h*.5f;
            bool active=i==n,hot=row.has(a.mouse),open=log.open(i);
            box(row,active?0x173e50:hot?0x132f41:panel,.98f,3);
            outline(row,active||hot?ice:edge,active?1:.68f);
            if(active)box({x,row.y,4,row.h},ice);
            text(x+20,cy,operationNumber(i),19,active?ice:muted,4);
            text(x+63,cy,entry.name,16,open?white:muted,3,202);
            text(x+263,cy,entry.teams?"2v2":num(entry.rules.minutes)+"m",13,entry.teams?gold:muted,1,35);
            if(open)stars({x+310,cy},log.awards[i],27,8);
            else text(x+306,cy,"LOCKED",14,dim,4);
            a.buttons.push_back({row,MissionChoice+i,{}});
        }
        text(x,y+624,"Start at 01 or join a team at 11.",16,white,2);
        text(x,y+649,"Win to advance. Keep your best stars.",15,muted);
        box({q,y+76,698,588},panel,.98f,3);
        outline({q,y+76,698,588},edge);
        text(q+27,y+119,op.name,34,white,3,436);
        string best=log.bestLevel[n]?"Cleared on "+string(levelName(Difficulty(log.bestLevel[n]-1))):
            op.teams?"2 vs 2    /    Shared command":std::to_string(op.sides)+" commanders";
        text(q+432,y+117,best,15,log.bestLevel[n]?gold:muted,2,237,2);
        Landscape area(op.map);
        Rect chart{q+28,y+158,320,200};
        dc->DrawBitmap(r.mapPreview(op.map,true),chart.box());outline(chart,edge);
        for(int i=0;i<(op.teams?4:op.sides);++i){
            V pos=area.home(i);
            V at{chart.x+chart.w*pos.x/area.W,chart.y+chart.h*pos.z/area.H};
            ring(at,12,deep,0);mark(at,8,teamColor(op.teams&&i>=2?3-i:i));
            if(!i)ring(at,13+pulse()*5,ice,1.5f,.8f);
        }
        float l=q+376;
        text(l,y+170,area.name(),20,ice,3,295);
        text(l,y+230,op.story,15,white,1,293,0,true,82);
        text(l,y+282,"FIELD NOTE",13,gold,2);
        text(l,y+324,op.hint,15,muted,1,293,0,true,65);
        line({q+28,y+377},{q+668,y+377},edge);
        for(int i=0;i<3;++i){
            float cy=y+406+i*27.f;
            bool earned=log.awards[n]&(1<<i);
            diamond({q+37,cy},7,earned?gold:i?muted:ice);
            if(earned)diamond({q+37,cy},3,gold);
            text(q+59,cy,i==0?op.goal:i==1?op.bonus:cacheGoal(op),i?15:18,i?muted:white,i?1:2,606);
        }
        environmentButton({q+28,y+476,300,34});
        string extra=op.teams?"Del finds caches. Insert finds the convoy.":"Hold the cache for metal. Find it with F8.";
        if(log.reinforcement(n))extra=op.feat==Feat::Raid?"Earned support   /   Loaded carrier":"Earned support   /   Two gunships";
        text(q+369,y+492,extra,14,gold,1,299);
        if(a.eliteNext)text(q+28,y+538,"Hard rivals    /    T2 HQ and +320 metal",15,gold,2,330);
        else for(int j=0;j<3;++j)btn({q+28+108.f*j,y+519,99,39},MissionLevel+j,levelName(Difficulty(j)),{},j==int(a.challenge));
        btn({q+369,y+519,299,39},CampaignAssist,a.prefs.assist?"Auto opening on    /    O for profile":"Manual opening    /    O for profile");
        if(ready)btn({q+28,y+582,640,55},CampaignStart,log.awards[n]?"Replay mission    /    Enter":"Begin mission    /    Enter","",true,19);
        else center({q+348,y+608},"Win "+string(operations[n-1].name)+" to unlock this mission",18,gold,2,610);
    }
    void optionsPanel(){
        float w=a.v.w,h=a.v.h,x=w*.5f-320,y=h*.5f-278;
        auto& p=a.prefs;
        box({0,0,w,h},deep,.83f);
        box({x,y,640,556},panel);box({x,y,640,4},ice);
        auto& t=a.tuning;
        if(t.editing){
            text(x+36,y+42,"Battle shortcuts",29,white,3);
            text(x+36,y+79,t.source<0?"Click two commands or press their keys to swap them.":"Swap "+string(t.labels[t.source])+" with another command.",16,ice,2,570);
            for(int j=0;j<t.count;++j){
                float tx=x+36+289*(j/8),ty=y+102+41*(j%8);
                btn({tx,ty,279,36},BindKey+j,string(1,t.bindings[j])+"      "+t.labels[j],"",t.source==j,15);
            }
            text(x+36,y+450,"Applies to direct battle shortcuts. The Academy uses default keys.",14,muted,1,562);
            btn({x+36,y+478,222,49},DefaultControls,"Restore defaults");
            btn({x+270,y+478,334,49},EditControls,"Done    Esc","",true,16);
            return;
        }
        text(x+36,y+49,"Options",32,white,3);
        text(x+250,y+48,a.saveError?"Session only":"Saved on this device",15,a.saveError?red:muted,1,354,2);
        auto adjust=[&](float off,string label,int value,int cap,int id){
            float cy=y+off;
            text(x+36,cy,label,16,white,1,215);
            btn({x+259,cy-18,39,36},id,"-");
            box({x+313,cy-3,168,6},edge);box({x+313,cy-3,168.f*value/cap,6},ice);
            text(x+488,cy,std::to_string(value)+"%",16,ice,4,62,1);
            btn({x+565,cy-18,39,36},id+1,"+");
        };
        adjust(106,"Music   /   Soundings",p.music,100,MusicDown);
        adjust(158,"Sound effects",p.effects,100,EffectsDown);
        adjust(210,"Key and edge pan speed",p.pan,200,PanDown);
        btn({x+36,y+253,274,46},Sound,a.sound?"Audio on":"Audio muted");
        btn({x+329,y+253,275,46},FullScreen,p.fullscreen?"Borderless   F11":"Windowed   F11");
        btn({x+36,y+310,274,46},ToggleEdges,p.edge?"Edge pan on":"Edge pan off");
        btn({x+329,y+310,275,46},Motion,p.reduced?"Reduced motion":"Full motion");
        btn({x+36,y+367,187,42},QualitySetting,t.levels[t.quality],"Cycle performance, balanced or cinematic rendering.");
        btn({x+233,y+367,181,42},ContrastSetting,t.contrast?"High contrast":"Team colors","Switch team colors for better contrast.",t.contrast,15);
        btn({x+424,y+367,180,42},EditControls,"Battle shortcuts");
        text(x+36,y+438,!t.note.empty()?t.note:a.saveError?"Could not save preferences on this device.":
            "Diagnostics include build, display, map and action codes. Saved locally.",14,a.saveError?red:muted,1,570);
        btn({x+36,y+465,218,54},ExportReport,"Save diagnostics","Write a local report. No files are sent.");
        btn({x+264,y+465,340,54},OptionsBack,"Done   /   Esc","",true,17);
    }
    void cacheStatus(float x,float y){
        auto& g=a.game;
        Rect b{x,y,244,40};
        int left=Voyage::interval-g.ticks%Voyage::interval;
        float progress=1-left/float(Voyage::interval);
        bool held=g.beacons[g.relay].scoring();
        Color c=held?teamColor(g.beacons[g.relay].owner):gold;
        box(b,b.has(a.mouse)?0x203a4a:deep,.96f,3);
        box({b.x,b.y+b.h-3,b.w*progress,3},gold);
        diamond({b.x+17,b.y+18},7,c);
        text(b.x+32,b.y+18,"Cache "+string(1,char('A'+g.relay))+"  +"+std::to_string(g.voyage.value)+" M",14,gold,2,119);
        text(b.x+157,b.y+18,duration(ceilf(left*dt)),16,left<=200?gold:white,4);
        text(b.x+211,b.y+18,g.teams?"Del":"F8",14,ice,4);
        a.buttons.push_back({b,CacheFocus,"Hold at zero to claim the metal. Click to focus. Pause for mission goals."});
    }
    void campaignResult(float m,float y){
        auto& g=a.game;
        auto& run=g.voyage;
        auto& op=run.mission();
        bool won=g.winner==0,draw=g.winner>=g.players;
        bool next=won&&a.book().open(run.index+1);
        float x=m-324,top=y-267;
        Color c=won?gold:draw?ice:red;
        box({x,top,648,534},panel,.995f,4);
        box({x,top,648,4},c);
        center({m,top+43},operationNumber(run.index)+"   /   "+op.name+"   /   "+levelName(g.difficulty),17,c,2,590);
        center({m,top+101},won?(run.index==operationCount-1?"Breakwater restored":"Mission complete"):draw?"Stalemate":"Mission lost",39,white,3,580);
        center({m,top+150},g.result+"    /    "+duration(g.time),17,muted,1,605);
        auto score=[&](int s){
            auto& t=g.team[s];
            if(g.mode==MatchMode::Flags)return std::to_string(t.captures)+" flags";
            if(g.mode==MatchMode::Hill)return decimal(t.hillTicks*dt)+" s";
            if(g.mode==MatchMode::Siege){auto hq=g.find(s,HQ);return num(hq?ceilf(hq->hp):0)+" HP";}
            if(g.nav.frontier())return scoreText(t.outpostTicks)+" pts";
            return decimal(t.points,4)+" pts";
        };
        for(int i=0;i<g.players;++i){
            float width=584.f/g.players;
            center({x+32+width*(i+.5f),top+191},playerName(i)+"   "+score(i),15,teamColor(i),2,width);
        }
        line({x+31,top+218},{x+617,top+218},edge);
        if(won){
            for(int i=0;i<3;++i){
                float cy=top+251+37.f*i;
                bool earned=run.awards()&(1<<i);
                float fade=a.prefs.reduced?1:clamp(4*(a.celebration-.16f*i),0.f,1.f);
                diamond({x+59,cy},10,earned?gold:edge);
                if(earned)for(float j=7;j>0;j-=1.5f)diamond({x+59,cy},j,gold,fade);
                text(x+86,cy,i==0?"Win the mission":i==1?op.bonus:cacheGoal(op),17,earned?white:muted);
            }
            center({m,top+372},a.saveError?"Progress only saved for this session.":
                std::to_string(a.book().stars())+" of "+std::to_string(campaignStars)+" stars   /   "+(a.book().stars()==campaignStars?"All objectives complete":
                next?"Next mission available":"Replay to collect missed stars"),16,gold,2,591);
        }else{
            center({m,top+261},op.goal,19,white,2,590);
            text(x+45,top+307,op.hint,16,muted,1,558,1,true);
            center({m,top+367},"Tide Caches secured   /   "+std::to_string(run.caches),16,gold,2,500);
        }
        btn({x+32,top+413,278,49},won?NextMission:Start,won?(next?"Next mission":"Mission select"):"Try again","",true,17);
        btn({x+322,top+413,294,49},won?Start:Reset,won?"Replay mission":"Mission select");
        if(g.nav.frontier())btn({x+32,top+474,278,39},RecordDetail,"Outpost report");
        btn({g.nav.frontier()?x+322:x+32,top+474,g.nav.frontier()?294.f:584.f,39},TitleScreen,"Home");
        careerAward(x+648+16,top);
    }
    void celebration(float w,float h){
        if(a.game.winner!=0||a.prefs.reduced||a.celebration>=3)return;
        // Two timed fans of signal lights frame the results without covering them.
        for(int i=0;i<144;++i){
            float t=a.celebration-.008f*(i%29)-(i/48)*.48f;
            if(t<0||t>1.7f)continue;
            float side=i%2?1.f:-1.f;
            V origin{w*.5f+side*(w*.36f),h*.79f};
            float angle=i*2.39996f;
            V velocity{cosf(angle)*w*.15f,-h*(.68f+.36f*sinf(angle*1.74f))};
            V pos=origin+velocity*t+V{0,h*.52f*t*t};
            V direction=norm(velocity+V{0,h*1.04f*t});
            Color hue=i%5==0?white:i%3==0?ice:gold;
            float fade=1-t/1.7f;
            ring(pos,4*fade+1,hue,0,.21f*fade);
            line(pos,pos-direction*(4+9*fade),hue,2.5f,fade);
        }
    }
    void pauseMenu(float m,float y){
        auto& g=a.game;
        if(a.leaving){
            bool quit=a.leaving==AskQuit;
            box({m-262,y-122,524,244},panel);box({m-262,y-122,524,4},gold);
            center({m,y-66},quit?"Exit Abner?":"Leave this match?",30,white,3,475);
            center({m,y-12},a.checkpointId?"Your last save will remain on Home.":"Unsaved progress in this match will be lost.",17,muted,1,488);
            btn({m-221,y+33,216,50},Stay,"Keep playing    Esc","",true,16);
            btn({m+5,y+33,216,50},ConfirmLeave,quit?"Exit game":"Leave match");
            return;
        }
        bool mission=g.voyage.active();
        bool canSave=!g.practice&&!g.bots[0]&&!a.school.active();
        float extra=canSave?55.f:0.f;
        float h=(mission?494.f:371.f)+extra,top=y-h/2,x=m-263;
        box({x,top,526,h},panel,.99f,4);box({x,top,526,4},gold);
        center({m,top+51},"Paused",38,white,3);
        center({m,top+95},string(g.nav.name())+"    /    "+(g.practice?"Practice":modeName(g.mode)),16,ice,2,475);
        if(mission){
            auto& op=g.voyage.mission();
            center({m,top+133},op.goal,16,white,2,490);
            center({m,top+167},op.bonus,g.voyage.achieved?17:16,g.voyage.achieved?green:muted,1,475);
            center({m,top+194},"Tide Caches    "+std::to_string(g.voyage.caches)+" / "+std::to_string(op.cacheTarget),16,gold,2,445);
            center({m,top+222},g.teams?"Del finds the cache. Insert finds the convoy. Ctrl+F commands allies.":"Win to keep earned stars. F8 focuses the current cache.",14,muted,1,486);
        }
        float b=top+h-231;
        if(canSave)btn({x+38,b-57,292,44},SaveRun,!a.careerNote.empty()?a.careerNote:
            "Save battle","Save this profile's battle, camera and groups.",false,16);
        if(canSave)btn({x+340,b-57,148,44},App::BrowseSaves,"Slots    F9","Three manual slots and three rotating autosaves");
        btn({x+38,b,450,51},Pause,"Resume","",true,17);
        btn({x+38,b+63,220,43},Options,"Options    F10");
        btn({x+268,b+63,220,43},Help,"Manual    F1");
        btn({x+38,b+119,278,42},a.school.active()?AcademyList:g.practice?Reset:AskLeave,a.school.active()?"Return to Academy":mission?"Leave mission":a.fromTitle?"Return home":"Return to deployment");
        btn({x+326,b+119,162,42},g.practice?Exit:AskQuit,"Exit game");
        center({m,b+195},ABNER_BUILD,14,muted,4,470);
    }
