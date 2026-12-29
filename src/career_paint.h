// Commander screens share the game's native HUD and scaling rules.
    void progressBar(float x,float y,float width,float portion,Color color){
        box({x,y,width,5},edge,.6f);
        if(portion>0)box({x,y,width*min(1.f,portion),5},color);
    }
    void insignia(V p,float size,int level,Color tint){
        float t=a.prefs.reduced?0:pulse();
        ring(p,size+3*t,tint,1,.48f);
        if(level>=55){
            int stars=(level-50)/5;
            ring(p,size*.94f,stars>=10?gold:tint,1,.88f);
            int knots=1+(stars-1)%10;
            for(int i=0;i<knots;++i){
                auto socket=p+unit(-pi*.5f+2*pi*i/knots)*size;
                diamond(socket,size*.115f,stars>=20?white:gold,1);
            }
        }
        diamond(p,size*.87f,tint,.7f);
        mark(p,size*.43f,tint);
        for(int j=0;j<min(3,1+level/10);++j){
            float u=size*(.56f+.14f*j);
            line(p+V{-size*.42f,u-size*.2f},p+V{0,u},gold,2);
            line(p+V{0,u},p+V{size*.42f,u-size*.2f},gold,2);
        }
    }
    void careerDeploy(float x,float y){
        auto& g=a.game;auto& c=a.commander();
        auto& rules=a.menuRules();
        float q=x+510,u=x+878;
        text(x,y+14,g.nav.name(),29,white,3,480);
        text(x,y+49,g.nav.route(),15,muted,1,490);
        Rect chart=g.nav.colossal?Rect{x+91,y+79,302,302}:Rect{x,y+79,484,302};
        btn({x+302,y-3,182,36},ColossalMap,g.nav.colossal?"Colossal  /  On     X":"Colossal  /  Off     X","",g.nav.colossal,15);
        dc->DrawBitmap(r.map.Get(),chart.box());outline(chart,edge);
        box({x+12,y+92,154,29},deep,.92f);
        text(x+24,y+107,a.editingSeed?"Confirm with Enter":a.seed?"SEED   "+num(float(a.seed)):"ORIGINAL",14,ice,4);
        btn({x,y+398,179,43},BrowseMaps,"Choose map    M");
        btn({x+190,y+398,168,43},SeedInput,a.editingSeed?num(float(a.seed))+"_":a.seed?"Seed "+num(float(a.seed)):"Type seed","",a.editingSeed);
        btn({x+368,y+398,116,43},CycleSeed,"Randomize");
        btn({x,y+453,179,40},ClearSeed,"Restore original");
        text(x+190,y+473,"Same map and seed recreate the terrain.",14,muted,1,314);
        text(q,y+15,"Battle settings",23,white,3);
        string match=g.teams?lineupLabel(g.lineup())+"    /    Shared command":g.nav.frontier()?num(float(g.players))+" players   /   "+num(float(rules.outposts))+" outposts":modeName(g.mode);
        btn({q,y+55,337,40},g.nav.frontier()?CyclePlayers:CycleMode,match);
        for(int i=0;i<3;++i)btn({q+i*115,y+106,107,37},MissionLevel+i,levelName(Difficulty(i)),"",int(a.challenge)==i);
        btn({q,y+156,337,41},CycleRival,string("Rival     /     ")+rivalName(a.rival));
        text(q,y+217,rivalStyle(a.rival),15,muted,1,329);
        environmentButton({q,y+244,337,41});
        text(q,y+312,"Light affects sight. Weather changes radar range, movement and cover.",15,muted,1,337,0,true);
        text(q,y+374,"Uses your Skirmish match rules.",15,white,1,337);
        text(q,y+401,(rules.minutes?num(float(rules.minutes))+" minutes":"Untimed")+"   /   "+num(float(rules.metal))+" metal   /   "+num(float(rules.pace))+"%",14,ice,4,337);
        btn({q,y+435,337,58},CareerStart,"Deploy    /    Enter","",true,20);
        box({u,y-4,308,504},panel,.97f,3);
        text(u+20,y+23,string("Conquest    /    ")+c.world.name(),21,white,3,272);
        text(u+20,y+61,num(float(c.world.owned()))+" / 25 held     •     "+num(float(c.world.relics()))+" / 3 discoveries",15,ice,2,272);
        text(u+20,y+115,"Choose from three worlds. Hold territory, keep your bases and bring veterans to the next battle.",15,muted,1,264,0,true,76);
        btn({u+20,y+169,268,45},ConquestScreen,c.world.turns?"Continue conquest    C":"Begin conquest    C","",false,16);
        line({u+20,y+239},{u+288,y+239},edge);
        const auto& f=factions[c.faction];
        btn({u+20,y+256,268,41},CareerTab+5,c.faction?string(f.name)+"    F":"Choose a faction    F","",false,16);
        text(u+20,y+337,c.faction?string(f.leader)+"   /   "+f.benefit+".":"Each leader brings a veteran unit type, a facility bonus and a skill.",15,ice,1,268,0,true,60);
        text(u+20,y+399,"Rocks yield crystals for upgrades. Trees yield biomass for training.",15,muted,1,272,0,true,54);
        if(c.unlocked(30))btn({u+20,y+437,268,42},EliteStart,"Elite campaign    /    +600 XP");
        else text(u+20,y+459,"Elite campaign unlocks at level 30.",14,dim,1,275);
    }
    inline static constexpr const char* careerBranches[]={"Industry","Fortress","Aerospace","Naval","Logistics"};
    inline static constexpr const char* careerBenefits[]={
        "+8% build speed, +5% extraction","+10% repair and shield recharge",
        "+10% air training, +4% flight speed","+10% naval training, +5% offshore extraction",
        "+10% HQ training, +8% engineer and ferry speed"
    };
    void careerFactions(float x,float y){
        auto& c=a.commander();
        const auto& f=factions[c.faction];
        constexpr Color tint[]={0x93a9b2,0xff9363,0x4de3ce,0xffcc62,0xc195ff,0xa1ea67};
        text(x,y+12,"Choose your leader",25,white,3);
        text(x,y+49,"Applies to Career and Conquest. Change leaders between battles.",15,muted,1,610);
        float q=x+633;
        for(int i=1;i<=factionCount;++i){
            float t=y+80+(i-1)*72.f;
            Rect b{x,t,606,62};
            auto& leader=factions[i];
            bool active=c.faction==i;
            box(b,active?0x20384a:panel);
            outline(b,b.has(a.mouse)?white:active?tint[i]:edge);
            box({x,t,4,62},tint[i]);
            center({x+31,t+31},std::to_string(i),20,tint[i],3);
            text(x+64,t+19,leader.name,18,white,3,239);
            text(x+64,t+43,leader.leader,14,muted,1,239);
            text(x+302,t+19,string(leader.title)+"   /   "+leader.works,16,tint[i],2,294);
            text(x+302,t+43,careerBranches[leader.specialty],14,muted,1,156);
            text(x+420,t+43,std::to_string(c.service[i])+(c.service[i]==1?" battle":" battles"),14,muted,1,169,2);
            a.buttons.push_back({b,FactionPick+i,{}});
        }
        btn({x,y+445,273,45},FactionPick,"Independent    0","",!c.faction,16);
        btn({x+286,y+445,320,45},CareerTab,"Back to deployment    Enter","",true,16);
        box({q,y,548,490},panel,.97f,3);
        q+=24;
        text(q,y+35,f.name,26,tint[c.faction],3,496);
        if(!c.faction){
            text(q,y+85,"Free command",19,white,2);
            text(q,y+147,"Choose a leader on the left, or stay independent to use only your normal career skills and rank rewards.",17,muted,1,491,0,true,95);
            text(q,y+252,"Leader progress stays with your profile when you switch factions or earn service stars.",16,ice,1,486,0,true,80);
            return;
        }
        text(q,y+69,f.leader,17,white,2);
        text(q,y+118,string(f.title)+"   /   "+spec[f.unit].name,18,ice,3,497);
        text(q,y+147,"New recruits of this type start at veteran rank 1.",16,muted,1,497);
        text(q,y+192,string(f.works)+"   /   "+spec[f.facility].name,18,ice,3,497);
        text(q,y+221,string(f.benefit)+". Additional sites give backup.",15,muted,1,497);
        text(q,y+269,string(careerBranches[f.specialty])+"   /   +1 skill",18,white,3);
        text(q,y+296,careerBenefits[f.specialty],15,muted,1,493);
        line({q,y+323},{q+490,y+323},edge);
        bool ready=c.service[c.faction]>0;
        text(q,y+351,ready?"Second skill   /   Choose one":"Finish a battle lasting 1 minute to choose a skill",18,ready?gold:muted,3,499);
        for(int i=0;i<2;++i){
            auto branch=f.branches[i];
            float t=y+379+51.f*i;
            btn({q,t,169,40},PathPick+1+i,string(careerBranches[branch])+(i?"    W":"    Q"),"",c.paths[c.faction]==i+1,15);
            text(q+186,t+20,careerBenefits[branch],14,ready?white:muted,1,314,0,true,44);
        }
    }
    void careerSkills(float x,float y){
        static constexpr const char* opening[]={
            "+3 crystals","+3 mine kits","+1 Interceptor","+1 Patrol gunboat","+4 biomass"
        };
        static constexpr const char* field[]={
            "Extractor generates +1 crystal/min","HQ repairs structures within 18 at 2 HP/s",
            "Airfield adds 1 station charge/min","Yard repairs ships at 3 HP/s","Hold a post for +1 biomass/min"
        };
        auto& c=a.commander();
        text(x,y+14,"Allocate skills",25,white,3);
        text(x+255,y+15,num(float(c.points()))+(c.points()==1?" point available":" points available"),17,gold,2);
        text(x,y+44,"Ranks 1-3 give the full bonus shown. Ranks 4-10 add a quarter each.",15,muted);
        text(x,y+64,"Earn a point per level and two at 50. Hold Shift to spend or refund five.",15,muted);
        auto& f=factions[c.faction];
        int extra=c.paths[c.faction]?f.branches[c.paths[c.faction]-1]:-1;
        for(int i=0;i<5;++i){
            int n=c.skills[i];
            float t=y+83+i*69.f;
            box({x,t,640,65},panel,.97f);
            text(x+14,t+14,careerBranches[i],17,white,3);
            text(x+124,t+14,num(float(n))+" / "+num(float(careerSkillLimit)),14,n==careerSkillLimit?gold:ice,4);
            if(f.specialty==i||extra==i)text(x+204,t+14,"+1   /   "+string(f.name),14,ice,2,216);
            text(x+14,t+33,careerBenefits[i],14,muted,1,407);
            text(x+14,t+52,"5   "+string(opening[i]),13,n>=5?green:muted,2,151);
            text(x+168,t+52,"10   "+string(field[i]),13,n==careerSkillLimit?green:muted,2,451);
            btn({x+428,t+5,39,36},RefundSkill+i,"-","",false,19);
            for(int j=0;j<careerSkillLimit;++j){
                bool milestone=(j+1)%5==0;
                box({x+477+j*10.6f,t+(milestone?10.f:14.f),8,milestone?26.f:18.f},j<n?(milestone?gold:ice):edge);
            }
            btn({x+590,t+5,39,36},SkillChoice+i,"+","",c.points()>0&&n<careerSkillLimit,19);
        }
        btn({x,y+441,164,45},ResetSkills,"Refund all");
        if(c.level()>=20)btn({x+178,y+441,257,45},NextGift,string("Gift    /    ")+spec[grants[c.gift]].name);
        if(c.level()>=50)btn({x+449,y+441,191,45},CareerTab+6,"Service tours    T","",true);
        float q=x+686;
        text(q,y+15,"Starting bonuses",23,white,3);
        text(q,y+52,"The bonuses you earn stack in Career and Conquest.",15,muted);
        int i=0;
        for(auto& rank:ranks){
            float b=y+102+40.f*i++;bool ready=c.level()>=rank.level;
            line({q,b+18},{q+492,b+18},edge,1,.48f);
            text(q,b,"L"+num(float(rank.level)),15,ready?gold:dim,4);
            text(q+49,b,rank.name,16,ready?white:muted,2,200);
            text(q+247,b,rank.reward,15,ready?green:muted,1,247);
        }
    }
    void careerGoals(float x,float y){
        auto& c=a.commander();
        text(x,y+14,"Daily challenges",24,white,3);
        int row=0;
        for(int i=0;i<6;++i)if(c.active(i)){
            if(i==4)text(x,y+287,"Weekly challenges",24,white,3);
            float t=y+64+row++*69.f+(i>=4?72:0);
            int n=c.progress[i],goal=objectiveGoal[i];
            text(x,t,objectiveNames[i],17,white,2,317);
            text(x+312,t,num(float(n))+" / "+num(float(goal)),15,muted,4,99,2);
            text(x+412,t,n==goal?"Complete":"+"+num(float(objectiveXP[i]))+" XP",15,n==goal?green:gold,2,128,2);
            progressBar(x,t+23,540,float(n)/goal,n==goal?green:ice);
        }
        text(x,y+474,"Refreshes at midnight UTC. New weeks begin Monday.",15,muted);
        float q=x+596;
        text(q,y+14,"Honors",24,white,3);
        text(q+321,y+15,"+500 XP and a title each",15,gold,1,258,2);
        int current[]={c.metal,c.structures,c.islands,0,0,bitCount(c.wonMaps),c.flagships,c.veterans,c.salvage};
        static_assert(std::size(current)==medalCount);
        for(int i=0;i<medalCount;++i){
            float t=y+55+48.f*i;
            bool won=c.medals&(1<<i);
            insignia({q+21,t+7},15,i*6,won?gold:edge);
            text(q+54,t,medalNames[i],17,won?gold:white,3,280);
            text(q+54,t+19,medalGoals[i],14,muted,1,300);
            text(q+363,t+8,won?"Awarded":i==3||i==4?"In one battle":num(current[i])+" so far",15,won?green:muted,1,216,2);
        }
        text(q,y+482,"Progress counts when a battle ends.",14,muted);
    }
    void careerArmory(float x,float y){
        auto& c=a.commander();
        text(x,y+14,"Unit mastery",24,white,3);
        text(x,y+52,"Train 10, 50 and 200 of a type for badges and 100 XP per milestone.",15,muted);
        int row=0;
        for(int i=0;i<MeshCount;++i)if(trainedUnit(Kind(i))){
            int n=c.mastery[i];
            float q=x+(row/15)*370.f,t=y+86+(row%15)*28.f;
            text(q,t,spec[i].name,15,white,2,205);
            text(q+208,t,num(float(n)),14,muted,4,65,2);
            for(int j=0;j<3;++j)diamond({q+293+j*21.f,t},6,n>=(j==2?200:j==1?50:10)?gold:edge);
            line({q,t+14},{q+343,t+14},edge,1,.4f);++row;
        }
        float q=x+765;
        box({q,y-2,418,502},panel,.98f,4);
        insignia({q+76,y+79},50,c.level(),paintColor[c.paint]);
        text(q+153,y+59,a.profiles.current().name,23,white,3,242);
        text(q+153,y+90,c.designation(),18,gold,3,243);
        btn({q+25,y+160,366,42},NextPaint,string("Hull paint    /    ")+paintName[c.paint]);
        btn({q+25,y+213,366,42},NextSkin,string("Flagship    /    ")+skinName[c.skin]);
        btn({q+25,y+266,366,42},NextTitle,string("Title    /    ")+(c.designation()));
        string unlock=c.colors()<paintCount?"Next paint at level "+std::to_string(paintUnlock[c.colors()])+"    /    "+paintName[c.colors()]:"All hull finishes unlocked";
        text(q+25,y+335,unlock,16,ice,2,365);
        text(q+25,y+371,"Flagship finishes unlock at levels 5, 15 and 25. High contrast overrides paint.",15,muted,1,365,0,true,47);
        text(q+25,y+434,"Every 3 merit earns a rank. At 12, Captains boost allies. At 18, Legendary crews can protect their squad and keep their identity in conquest.",15,ice,1,364,0,true,86);
    }
    void careerHistory(float x,float y){
        auto& c=a.commander();
        text(x,y+14,"Last ten battles",24,white,3);
        if(c.history.empty()){text(x,y+66,"Finish a match to unlock its timeline.",18,muted);return;}
        int index=0;
        for(auto& log:c.history){
            float b=y+50+44.f*index;
            Rect hit{x,b,327,39};
            box(hit,index==a.recordIndex?0x21516a:hit.has(a.mouse)?0x183751:panel);
            text(x+11,b+20,battlefields[log.map].name,15,white,2,171);
            text(x+171,b+20,log.winner>=log.players?"Draw":log.winner?"Loss":"Win",14,log.winner?muted:green,1,62);
            text(x+235,b+20,"+"+num(float(log.xp)),14,gold,4,75,2);
            a.buttons.push_back({hit,PastBattle+index,{}});++index;
        }
        auto& j=c.history[a.recordIndex];auto& snap=j.frames[a.frame];
        float u=x+360,q=x+969;
        text(u,y+14,string(modeName(MatchMode(j.mode)))+"    /    "+battlefields[j.map].name+(j.colossal?"    /    Colossal":"")+(j.teams?(j.players==4?"    /    Four pairs":j.eight?"    /    4v4":"    /    2v2"):""),19,ice,2,548);
        Rect chart=j.colossal?Rect{u+108,y+51,360,360}:Rect{u,y+51,576,360};
        dc->DrawBitmap(r.map.Get(),chart.box());
        for(int role=0;role<2;++role)for(int n:snap.marks){
            int kind=n>>16;if((kind>=max(4,j.players))!=role)continue;
            V p{chart.x+(n&255)*chart.w/255,chart.y+((n>>8)&255)*chart.h/255};
            if(role){ring(p,9,deep,0);diamond(p,8,teamColor(kind-max(4,j.players)-1));}
            else ring(p,3,teamColor(kind),0);
        }
        float t=float(a.frame)/max(1,int(j.frames.size())-1);
        progressBar(u,y+424,576,t,ice);
        btn({u,y+447,80,40},BackFrame,"Back");
        btn({u+87,y+447,107,40},PlayRecord,a.playing?"Pause":"Play","",true);
        btn({u+201,y+447,80,40},NextFrame,"Next");
        text(u+296,y+467,duration(snap.ticks*dt)+" / "+duration(j.frames.back().ticks*dt),17,white,4,280,2);
        text(q,y+68,j.mode==int(MatchMode::Siege)?"ARMY SIZE":j.mode==int(MatchMode::Hill)?"HOLD SECONDS":"SCORE",14,muted,2);
        for(int s=0;s<j.players;++s){
            text(q,y+96+s*(j.players>4?18.f:29.f),sideName(s,j.teams),15,teamColor(s),2);
            text(q+101,y+96+s*(j.players>4?18.f:29.f),num(float(snap.score[s])),16,white,4,100,2);
        }
        text(q,y+4,"BESTS    /    Army "+num(float(c.army)),13,muted,2,210);
        text(q,y+26,num(float(c.earnings))+" metal   /   "+duration(float(c.endurance)),13,muted,1,210);
        text(q,y+250,"JUMP TO SAMPLE",14,gold,2);
        int next=0;
        for(auto& point:turningPoints(j)){
            float ratio=float(point.frame)/max(1,int(j.frames.size())-1);
            diamond({u+ratio*576,y+427},6,a.frame==point.frame?white:gold);
            string label=point.label+"    "+duration(j.frames[point.frame].ticks*dt);
            btn({q,y+268+next*37.f,200,33},JumpEvent+next,label,
                "Gap compares your total with the strongest opponent. Siege tracks army size.",a.frame==point.frame);
            ++next;
        }
        if(j.measured)btn({q,y+384,200,44},ArmyPanel,"Army report    A","Compare units and trends",true,15);
        else text(q,y+406,"Earlier match. Army totals unavailable.",15,muted,1,202,0,true);
        btn({q,y+441,200,46},ChallengeRetry,"Retry seed    "+std::to_string(j.seed),"Review and share this skirmish");
    }
    void careerTours(float x,float y){
        auto& c=a.commander();
        bool ready=c.level()>=careerCap;
        text(x,y+16,ready?"Service tours":"Service tours unlock at level 50",26,white,3);
        text(x,y+56,"Complete matches lasting at least a minute. Each ribbon earns 500 XP and opens the next assignment. Progress never expires.",16,muted,1,1170);
        const Color colors[]={ice,gold,green};
        for(int i=0;i<3;++i){
            float u=x+i*399.f;auto color=colors[i];auto goal=c.tour(i);
            box({u,y+90,378,250},panel,.98f,3);
            box({u,y+90,378,3},color);
            insignia({u+47,y+139},24,c.ribbons[i],color);
            text(u+90,y+125,tourNames[i],21,white,3);
            text(u+90,y+153,std::to_string(c.ribbons[i])+" ribbons",15,color,2);
            text(u+22,y+201,goal.goal,17,white,2,330);
            progressBar(u+22,y+227,250,float(c.tourProgress[i])/goal.count,color);
            text(u+277,y+230,std::to_string(c.tourProgress[i])+" / "+std::to_string(goal.count),14,color,4,80,2);
            if(c.ribbons[i])btn({u+22,y+267,334,44},TourTitle+i,c.serviceTitle==i+1?"Title equipped":"Use this title","",c.serviceTitle==i+1,16);
            else text(u+22,y+288,"First ribbon unlocks this title",15,muted,2,326);
        }
        string paintGoal=c.colors()<paintCount?"     /     "+string(paintName[c.colors()])+" paint at "+std::to_string(paintUnlock[c.colors()]):"     /     All hull finishes unlocked";
        text(x,y+391,ready?"Next service star at level "+std::to_string(55+5*c.stars())+paintGoal:"Reach level 50 to unlock Orchid paint and three tours",20,gold,3,868);
        text(x,y+432,"Keep your skills and bonuses at level 50. Every 1,000 XP adds a level. Every five levels beyond 50 adds a star.",16,white,1,932);
        text(x,y+470,std::to_string(c.xp)+" lifetime XP"+(c.prestige?"    /    Includes "+std::to_string(49000*c.prestige)+" XP restored from previous resets":""),15,muted,1,915);
        btn({x+941,y+399,236,47},ServiceRank,"Use rank title","",!c.serviceTitle&&!c.title,16);
    }
    void careerPage(){
        auto& c=a.commander();
        float x=a.v.w/2-590,y=a.v.h/2-336;
        box({0,0,a.v.w,a.v.h},deep,.94f);
        insignia({x+35,y+30},30,c.level(),paintColor[c.paint]);
        text(x+90,y+19,a.profiles.current().name,26,white,3,273);
        text(x+90,y+47,c.designation(),17,gold,2,278);
        text(x+382,y+19,"LEVEL    "+std::to_string(c.level()),16,ice,3);
        text(x+564,y+19,num(float(c.xp%1000))+" / 1000 XP",16,white,4,190,2);
        progressBar(x+382,y+42,372,float(c.xp%1000)/1000.f,ice);
        text(x+793,y+20,"Skill points    "+num(float(c.points())),16,white,2);
        text(x+793,y+47,"Service stars    "+std::to_string(c.stars()),15,muted,1);
        btn({x+1034,y+7,148,43},TitleScreen,"Home    Esc");
        const char* names[]={"Deploy","Skills","Challenges","Armory","History","Factions    F","Tours    T"};
        for(int i=0;i<7;++i)btn({x+i*170.f,y+82,161,44},CareerTab+i,names[i],"",a.careerTab==i,16);
        float top=y+157;
        switch(a.careerTab){
        case 0:careerDeploy(x,top);break;
        case 1:careerSkills(x,top);break;
        case 2:careerGoals(x,top);break;
        case 3:careerArmory(x,top);break;
        case 4:careerHistory(x,top);break;
        case 5:careerFactions(x,top);break;
        case 6:careerTours(x,top);break;
        }
        if(a.careerError[a.profiles.active]||!a.careerNote.empty())
            center({a.v.w/2,y+679},a.careerError[a.profiles.active]?"Career changes are session only. Check your local save.":a.careerNote,14,gold,2,840);
    }
