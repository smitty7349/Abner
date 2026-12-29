void confirmReset(){
        float m=a.v.w/2,y=a.v.h/2;
        box({0,0,a.v.w,a.v.h},deep,.75f);
        box({m-284,y-120,568,240},panel);box({m-284,y-120,568,4},gold);
        center({m,y-66},"Start another conquest?",26,white,3,510);
        text(m-246,y-7,"You will lose these territories and discoveries. Your commander keeps their rank and honors.",16,muted,1,492,1,true,77);
        btn({m-242,y+50,232,44},ConquestScreen,"Cancel");
        btn({m+10,y+50,232,44},ConfirmWorld,"New conquest","",true,16);
    }
    static constexpr float awardWidth=228;
    void careerAward(float left,float top){
        auto& c=a.commander();auto& gain=a.reward;
        if(!gain.total())return;
        float part=a.prefs.reduced?1:clamp(a.celebration/1.15f,0.f,1.f);
        auto current=min(c.xp,gain.previous+int(part*gain.total()));
        bool promoted=c.level()>serviceLevel(gain.previous);
        string outcome=promoted?"Promoted to level "+std::to_string(c.level()):"Level "+std::to_string(c.level());
        if(!a.report){
            Rect hit{left,top,awardWidth,68};
            box(hit,deep,.99f,3);outline(hit,hit.has(a.mouse)?ice:edge);
            text(left+12,top+18,"+"+num(float(gain.total()))+" XP",20,gold,3,138);
            text(left+awardWidth-74,top+18,"Details",13,ice,2,62,2);
            text(left+12,top+41,outcome,15,white,2,awardWidth-24);
            progressBar(left+12,top+55,awardWidth-24,float(current%1000)/1000.f,ice);
            a.buttons.push_back({hit,CareerReport,{}});
            if(!c.history.empty()&&c.history.front().measured)
                btn({left,top+74,awardWidth,34},ArmyPanel,"Army report    A","Compare armies. Press E inside for bounties, salvage and combat XP.",false,15);
            else text(left,top+91,"Earlier save. No army totals.",13,muted,2,awardWidth,1);
            return;
        }
        a.buttons.clear();
        box({0,0,a.v.w,a.v.h},deep,.88f);
        float x=a.v.w/2-308,t=a.v.h/2-284;
        box({x,t,616,568},panel);box({x,t,616,4},gold);
        insignia({x+78,t+76},45,c.level(),paintColor[c.paint]);
        text(x+156,t+55,outcome,26,white,3);
        text(x+156,t+92,c.designation()+"    /    "+num(float(c.points()))+" skill points available",16,ice,2);
        int amounts[]={gain.base,gain.combat,gain.objectives,gain.mastered*100,bitCount(gain.medals)*500,gain.elite,gain.ribbons*500};
        const char* labels[]={"Match and objectives","Combat    /    1,000 XP limit","Daily and weekly challenges","Unit mastery","Honors","Elite victory","Service tours"};
        for(int j=0;j<7;++j){
            text(x+43,t+139+28.f*j,labels[j],16,muted,1);
            text(x+373,t+139+28.f*j,"+"+num(float(amounts[j]))+" XP",16,amounts[j]?white:dim,4,197,2);
        }
        progressBar(x+43,t+341,526,float(current%1000)/1000.f,ice);
        text(x+43,t+382,"+"+num(float(gain.total()))+" XP earned",23,gold,3);
        text(x+290,t+382,num(float(current%1000))+" / 1000 XP",17,white,4,277,2);
        string detail;
        for(int i=0;i<medalCount;++i)if(gain.medals&(1<<i))detail+=(detail.empty()?"":"   /   ")+string(medalNames[i]);
        if(a.careerError[a.profiles.active])detail="Could not save progress. Check local profile storage.";
        if(detail.empty()&&gain.ribbons)detail="Service ribbon earned. Choose a title under Commander career > Tours.";
        if(detail.empty()&&c.stars()>(serviceLevel(gain.previous)-50)/5)detail="Service star earned. Your skills and unlocks stay with you.";
        if(detail.empty())detail="Review the timeline in Commander career under History.";
        text(x+43,t+443,detail,15,ice,2,524,0,true,69);
        btn({x+43,t+491,265,47},CareerReport,"Back to result    /    Esc","",true,16);
        btn({x+318,t+491,255,47},ChallengeHistory,"View timeline","Open History to review turning points or retry a seed.",false,16);
    }
    void tasks(){
        int count=0,bonus=0;
        for(int id:a.selected)if(auto* e=a.game.get(id);e&&e->up()&&!e->side&&e->k==Engineer&&!e->partner){
            ++count;bonus=max(bonus,crewBonus(a.game,*e));
        }
        float m=a.v.w/2,x=m-346,y=a.v.h/2-299;
        box({0,0,a.v.w,a.v.h},deep,.7f);
        box({x,y,692,598},panel,.99f,4);box({x,y,692,4},ice);
        text(x+32,y+44,"Engineer tasks",29,white,3);
        btn({x+550,y+23,110,40},CrewClose,"Close    Esc");
        text(x+32,y+87,num(float(count))+" unpaired    /    Best local bonus    +"+num(float(bonus))+"%",16,bonus?green:ice,2);
        text(x+32,y+118,"Three engineers within 12 units build and repair 10% faster. Five get 20%.",15,muted);
        text(x+32,y+157,"Choose posts or leave the route on All.",15,ice,2);
        btn({x+560,y+141,100,32},CrewAll,"All posts","",!a.crewSites);
        int n=int(a.game.beacons.size());
        for(int i=0;i<n;++i){
            float cell=636.f/min(n,10);
            bool picked=a.crewSites&(1<<i);
            int side=a.game.beacons[i].owner;
            Rect b{x+32+cell*(i%10),y+185+39.f*(i/10),cell-8,34};
            btn(b,CrewSite+i,string(1,char('A'+i)),"",picked,15);
            if(!picked)box({b.x,b.y+b.h-3,b.w,3},teamColor(side));
        }
        y+=122;
        btn({x+32,y+155,277,50},CrewCapture,a.crewSites?"Capture selected posts":"Capture all reachable posts","",true,16);
        btn({x+328,y+155,42,50},NearestLess,"-","Fewer nearby posts",false,21);
        center({x+400,y+180},std::to_string(min(n,a.nearestPosts)),18,white,4);
        btn({x+430,y+155,42,50},NearestMore,"+","More nearby posts",false,21);
        btn({x+480,y+155,180,50},NearestSend,"Capture nearest","",false,16);
        text(x+32,y+227,"Nearest uses crew positions and your letter filter. Skip friendly posts and 20s ties.",15,muted);
        line({x+32,y+255},{x+660,y+255},edge);
        text(x+32,y+291,"Total sites",18,white,2);
        btn({x+160,y+270,46,41},CrewFewer,"-","",false,22);
        center({x+250,y+291},num(float(a.crewSize)),20,gold,3);
        btn({x+292,y+270,46,41},CrewMore,"+","",false,22);
        btn({x+385,y+270,275,41},CrewAppend,a.crewAppend?"Append to orders":"Replace travel orders");
        btn({x+32,y+332,190,48},CrewExtract,"Extractors    E","Use the selected total across the crew",false,17);
        btn({x+230,y+332,146,48},CrewExtractAll,"All    Ctrl+E","Queue every free ore deposit across the map",false,16);
        btn({x+397,y+332,263,48},CrewPower,"Power reactors    P","",false,17);
        text(x+32,y+410,"Extractors search the whole map. Reactors stay within 60 units. Both wait for metal.",14,muted);
        text(x+32,y+447,"Build and repair jobs stay queued. Shift changes the count by 5. Unpair with L.",14,ice);
    }
    void supplies(){
        auto& g=a.game;auto& s=g.team[0];
        float w=a.v.w;
        // Compact enough to leave both score rows clear on a 20-post map.
        int sky=g.career.sky(g.ticks,g.nav.seed);
        Rect b{w-328,96,312,35};
        box(b,deep,.95f,3);
        diamond({b.x+15,113},6,violet);
        text(b.x+30,114,"Crystal  "+num(float(s.crystals)),14,violet,2,90);
        ring({b.x+123,113},5,green,0);
        text(b.x+136,114,"Bio  "+num(float(s.biomass)),14,green,2,67);
        text(b.x+204,114,s.boostTicks?string(s.boosting?"+25%  ":"Held  ")+num(ceilf(s.boostTicks*dt))+"s":weatherName[sky],14,s.boostTicks?gold:ice,2,95,2);
        a.buttons.push_back({b,0,"10 rocks = 1 crystal     /     10 trees = 1 biomass     /     4 bio = 30s of faster training"});
        if(b.has(a.mouse)){
            box({b.x,135,b.w,124},panel,.99f,3);
            text(b.x+14,157,"Crystals    /    T2 costs 5, T3 costs 10",14,violet,2);
            text(b.x+14,181,"Rocks "+std::to_string(s.rocks%salvageBatch)+"/10    Mines +1/min    HQ +1/2 min",13,white);
            text(b.x+14,210,"Biomass    /    4 boosts training for 30s",14,green,2);
            text(b.x+14,235,"Trees "+std::to_string(s.trees%salvageBatch)+"/10     Scoring posts +1/min",13,white);
        }
    }
