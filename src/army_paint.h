void allArmies(){
    AllArmies usage(a.commander());
    usage.add(a.networkHistory);
    float x=a.v.w/2-517,y=a.v.h/2-332;
    box({0,0,a.v.w,a.v.h},deep,.81f);
    box({x,y,1034,664},panel,1,5);box({x,y,1034,4},ice);
    text(x+29,y+40,"Combined unit use",29,white,3);
    text(x+330,y+41,num(usage.matches)+" battles    /    "+num(usage.seats)+" armies    /    "+num(int(a.networkHistory.size()))+" Fronts matches",16,muted,2);
    btn({x+825,y+20,181,40},CombinedUse,"Back    U");
    const char* heading[]={"YOUR SIDE","RIVALS","TOTAL","ARMIES","LOST","DEFEATS","POST ASSISTS"};
    text(x+30,y+94,"TRAINED UNIT",13,muted,2);
    for(int i=0;i<7;++i)center({x+276+i*110.f,y+94},heading[i],13,muted,2);
    int index=0;Kind hoverKind=MeshCount;
    for(auto k:roster){
        float row=y+116+index*16.4f;
        if(!(index++%2))box({x+25,row-8,980,16},deep,.84f);
        if(Rect{x+25,row-8,980,16}.has(a.mouse)){hoverKind=k;box({x+25,row-8,980,16},ice,.12f);}
        text(x+32,row,spec[k].name,13,white,2,199);
        long long count=usage.personal[k]+usage.rivals[k];
        int used=int(usage.present[k]);
        long long values[]={usage.personal[k],usage.rivals[k],count,used,usage.losses[k],usage.defeats[k],usage.captures[k]};
        if(used)box({x+557,row-7,98.f*used/usage.seats,14},green,.18f);
        for(int i=0;i<7;++i)center({x+276+i*110.f,row},i==3?num(used)+" / "+num(usage.seats):std::to_string(values[i]),
            13,!values[i]?dim:i==0?ice:i==1?red:i==3?green:white,2);
    }
    string role="Hover over a unit for its role and training keys.    /    Passengers landed by all armies    "+std::to_string(usage.landings);
    if(hoverKind!=MeshCount){
        for(auto lineKind:{HQ,Factory,Yard,Field})for(int n=0;n<slotsFor(lineKind);++n)if(product(lineKind,n)==hoverKind){
            role=string(lineKind==HQ?"H":lineKind==Factory?"Z":lineKind==Yard?"C":"V")+" then "+num((n+1+(lineKind==Field&&n>=5))%10)+
                "    /    "+spec[hoverKind].hint+(heavy(hoverKind)?"    /    Requires a Tech Core":"");
            if(hoverKind==Ferry||hoverKind==LandingShip)role+="    /    U picks passengers at the production site";
        }
    }
    text(x+30,y+602,role,15,ice,2,963);
    text(x+30,y+634,a.historyError?"Fronts history could not be read. Showing local results only.":
        "Saved profile only. Armies counts sides training the unit. Losses, defeats and post assists cover all sides.",14,muted,1,970);
}
// Both tables use the same order as the side buttons. Only the upper one
// represents metal credited to the side, with one scale across all players.
void battleEconomy(const Journal& j,int side,float l,float y){
    long long peak=1;
    bool partial=false;
    for(int s=0;s<j.players;++s){
        const auto& row=j.armies[s].combat;
        peak=max(peak,1LL*row.bounty+row.salvage);
        partial|=row.partial;
    }
    text(l,y+153,"Battlefield economy",23,white,3,235);
    if(partial)text(l+236,y+153,"Only activity since resume",14,gold,2,272);
    auto column=[&](float right,float cy,const string& value,Color color,int size,int weight){
        text(l+right-138,y+cy,value,size,color,weight,138,2);
    };
    box({l+562,y+147,12,12},gold);
    box({l+752,y+147,12,12},green);
    column(661,153,"BOUNTIES",gold,14,2);
    column(843,153,"SALVAGE",green,14,2);
    column(1050,153,"METAL EARNED",white,14,2);
    line({l,y+177},{l+1070,y+177},edge);
    text(l,y+403,"Enemy units destroyed",20,white,3,238);
    const char* categories[]={"KILLS","VETERANS","UPGRADED","FLAGSHIPS","VALUE (M)","COMBAT XP"};
    for(int i=0;i<6;++i)column(295+151.f*i,403,categories[i],muted,13,2);
    line({l,y+427},{l+1070,y+427},edge);
    float pitch=168.f/j.players;
    for(int s=0;s<j.players;++s){
        const auto& row=j.armies[s].combat;
        const string name=!j.teams&&j.rival(s)?string(rivalName(j.rival(s))):sideName(s,j.teams);
        float top=184+(s+.5f)*pitch,bottom=top+250;
        for(float cy:{top,bottom}){
            box({l,y+cy-pitch/2+2,1070,pitch-4},s==side?teamColor(s):deep,s==side?.10f:.80f,2);
            box({l,y+cy-pitch/2+2,4,pitch-4},teamColor(s));
            text(l+18,y+cy,name,18,teamColor(s),2,93);
        }
        long long earned=1LL*row.bounty+row.salvage;
        float bounty=394.f*row.bounty/float(peak),salvage=394.f*row.salvage/float(peak);
        box({l+114,y+top-8,394,16},edge,.44f);
        if(bounty)box({l+114,y+top-8,bounty,16},gold);
        if(salvage)box({l+114+bounty,y+top-8,salvage,16},green);
        column(661,top,num(row.bounty),gold,18,4);
        column(843,top,num(row.salvage),green,18,4);
        column(1050,top,std::to_string(earned),white,21,3);
        int values[]={row.kills,row.veterans,row.upgraded,row.flagships,row.destroyedValue};
        for(int i=0;i<5;++i)column(295+151.f*i,bottom,num(values[i]),values[i]?white:dim,17,4);
        column(1050,bottom,s?"-":"+"+num(row.xp),s?dim:ice,17,4);
    }
    text(l,y+621,"Metal earned combines bounties and salvage. Value shows the base cost of the enemy units each side destroyed.",15,white,1,1070);
    text(l,y+648,"A kill can count in several categories. Combat XP goes to your commander, up to 1,000 per battle.",14,muted,1,1070);
}
void armyReport(){
        if(a.combined){allArmies();return;}
        auto& c=a.commander();
        if(a.recordIndex<0||a.recordIndex>=int(c.history.size()))return;
        auto& j=c.history[a.recordIndex];
        if(!j.measured)return;
        const int side=clamp(a.armySide,0,j.players-1),metric=clamp(a.armyMetric,0,j.economy?4:3);
        const auto& selected=j.armies[side];
        bool recent=a.trends;
        float x=a.v.w/2-565,y=a.v.h/2-339,l=x+30,q=x+705;
        auto name=[&](int s){return !j.teams&&j.rival(s)?string(rivalName(j.rival(s))):sideName(s,j.teams);};
        auto number=[](int n){return std::to_string(n);};
        Color tint=teamColor(side);
        const char* metrics[]={"Trained","Lost","Defeats","Post assists","Economy    E"};
        const char* details[]={"Completed training only. Loaded transports include their passengers.",
            "Includes starting units and passengers lost in transit.",
            "Direct unit defeats only. Buildings and indirect losses are excluded.",
            "Each unit present and contributing when a post flips earns one assist."};
        const char* branches[]={"Land & support","Surface fleet","Air","Submarines"};
        const Color colors[]={gold,ice,green,violet};
        box({0,0,a.v.w,a.v.h},deep,.85f);
        box({x,y,1130,678},panel,.995f,5);box({x,y,1130,4},ice);
        text(l,y+40,recent?"Army trends":"Army report",30,white,3,285);
        text(l+236,y+40,recent?"Last ten measured results":
            string(battlefields[j.map].name)+"    /    "+duration(j.frames.back().ticks*dt),16,muted,1,318);
        btn({x+597,y+19,165,42},CombinedUse,"All armies    U","Summarize unit use across recorded battles",false,15);
        btn({x+772,y+19,173,42},ArmyTrends,recent?"This battle":"Recent trends",{},true,15);
        btn({x+956,y+19,145,42},ArmyPanel,"Close    Esc",{},false,15);
        if(!recent){
            float stride=j.economy?130.f:162.f;
            for(int i=0;i<(j.economy?5:4);++i)btn({l+stride*i,y+81,stride-7,37},ArmyMetric+i,metrics[i],{},i==metric,15);
        }else text(l,y+100,"Unit use     /     Oldest to newest",18,white,2);
        float cell=396.f/j.players;
        for(int s=0;s<j.players;++s){
            btn({q+s*cell,y+81,cell-5,37},ArmySide+s,name(s),{},side==s,14);
            box({q+s*cell,y+115,cell-5,3},teamColor(s));
        }
        if(!recent&&metric==4){battleEconomy(j,side,l,y);return;}
        ArmyTrend history(c,j,side);
        line({q-16,y+137},{q-16,y+638},edge);
        int total=int(history.games.size());
        text(l,y+151,"UNIT TYPE",13,muted,2);
        float col=440.f/j.players;
        if(recent){
            center({l+292,y+151},"BATTLES",13,muted,2);
            center({l+424,y+151},"USED IN",13,muted,2);
            center({l+516,y+151},"WON WITH",13,muted,2);
            center({l+610,y+151},"WITHOUT",13,muted,2);
        }else for(int s=0;s<j.players;++s)center({l+205+(s+.5f)*col,y+151},name(s),15,teamColor(s),2);
        int row=0;
        for(auto k:roster){
            float cy=y+171+14.6f*row;
            if((row++&1)==0)box({l,cy-7,646,14},deep,.85f);
            box({l,cy-6,3,12},colors[branchOf(k)]);
            text(l+12,cy,spec[k].name,12,white,1,192);
            if(recent){
                int used=history.used[k],wins=history.wonWith[k];
                for(int i=0;i<total;++i){
                    auto entry=history.games[i];
                    bool present=entry.journal->armies[entry.side].trained[k]!=0;
                    box({l+222+i*15,cy-5,10,10},present?tint:edge,present?1.f:.52f,2);
                }
                auto ratio=[&](int numWins,int n)->string{return n?number(numWins)+" / "+number(n):"-";};
                center({l+424,cy},ratio(used,total),12,used?tint:dim,4);
                center({l+516,cy},ratio(wins,used),12,used?white:dim,4);
                center({l+610,cy},ratio(history.wins-wins,total-used),12,total>used?white:dim,4);
            }else{
                int largest=1;
                for(int s=0;s<j.players;++s)largest=max(largest,activity(j.armies[s],metric,k));
                for(int s=0;s<j.players;++s){
                    float left=l+205+s*col;
                    int n=activity(j.armies[s],metric,k);
                    if(n)box({left+4,cy-6,(col-8)*n/largest,12},teamColor(s),.18f,2);
                    center({left+col*.5f,cy},number(n),12,n?white:dim,4,col-5);
                }
            }
        }
        line({l,y+596},{l+646,y+596},edge);
        if(recent){
            text(l,y+619,"A filled square means at least one was trained in that battle.",14,muted);
            text(l,y+645,"Won with and Without show wins divided by games in each group.",14,muted);
        }else{
            text(l+10,y+615,"Total",17,white,2);
            for(int s=0;s<j.players;++s)center({l+205+(s+.5f)*col,y+615},number(countArmy(j.armies[s],metric)),17,teamColor(s),2);
            text(l,y+648,details[metric],14,muted,1,655);
        }
        if(recent){
            text(q,y+151,name(side)+"    /    "+number(history.wins)+" wins in "+number(total)+" games",18,tint,2,400);
            text(q,y+185,"Composition by share of units trained",15,white);
            for(int i=0;i<total;++i){
                auto entry=history.games[i];auto& army=entry.journal->armies[entry.side];
                int n=countArmy(army);
                float yy=y+221+i*25.f,offset=0;
                text(q,yy,entry.journal->winner==entry.side?"W":entry.journal->winner>=entry.journal->players?"D":"L",14,muted,2);
                box({q+29,yy-6,310,12},edge,.44f);
                for(int b=0;b<4;++b){
                    float width=310.f*countArmy(army,0,b)/max(1,n);
                    if(width>0)box({q+29+offset,yy-6,width,12},colors[b]);
                    offset+=width;
                }
                text(q+344,yy,number(n),14,white,4,50,2);
            }
            if(total<2)text(q,y+279,"Complete another match to compare mixes.",15,muted,1,395);
            for(int b=0;b<4;++b){
                float xx=q+(b%2)*201,yy=y+486+26*(b/2);
                box({xx,yy-5,11,11},colors[b]);text(xx+19,yy,branches[b],14,white);
            }
            text(q,y+562,side?(j.rival(side)?"Tracks this commander across player slots.":"Tracks this Standard AI slot across battles."):
                "Includes completed matches on this profile.",14,tint,2,400);
            text(q,y+609,"Maps, difficulty and rivals can affect results. Compare similar games before changing a plan.",15,muted,1,389,0,true,70);
        }else{
            text(q,y+151,name(side)+"    /    "+(j.winner==side?"Victory":j.winner>=j.players?"Draw":"Defeat"),19,tint,2,396);
            int n=countArmy(selected);
            for(int b=0;b<4;++b){
                float cy=y+194+b*47.f;
                int amount=countArmy(selected,0,b);
                text(q,cy,branches[b],15,white,2);
                text(q+200,cy,number(amount)+" trained   /   "+number(int(100.*amount/max(1,n)+.5))+"%",14,colors[b],2,192,2);
                box({q,cy+14,392,6},edge,.55f);
                if(amount)box({q,cy+14,392.f*amount/n,6},colors[b]);
            }
            text(q,y+405,"Passengers landed",16,muted,1);
            text(q+271,y+405,number(selected.landings),17,white,4,122,2);
            text(q,y+438,"Orbital deliveries",16,muted,1);
            text(q+271,y+438,number(j.uplinks[side]),17,white,4,122,2);
            box({q,y+475,393,154},deep,.95f,3);
            text(q+18,y+503,side?"RIVAL REVIEW":"TRY NEXT MATCH",14,gold,2);
            string tip=side?name(side)+" trained "+number(n)+" units and lost "+number(countArmy(selected,1))+
                ". Check Recent trends to see which units this opponent favors.":coaching(j,0);
            text(q+18,y+564,tip,16,white,1,357,0,true,100);
        }
    }
