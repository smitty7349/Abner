// Compare only nations this player knows. Previously met, eliminated
// nations remain in both tables but cannot lead research or a victory path.
void Client::standings(){
    const ReportSeats seats(w);
    struct Standing {
        int cities=0,known=0,science=0;
        std::array<int,victoryPaths.size()> paths{};
    };
    std::array<Standing,Players> rows{};
    Standing best;
    int otherBest=-1,leaders=0;
    for(int slot=0;slot<seats.count;++slot){
        const int s=seats.known[slot];
        auto& row=rows[s];
        row.cities=towns(w,s);
        if(!row.cities)continue;
        for(int k=0;k<TechCount;++k)row.known+=w.civ[s].knows(k);
        row.science=income(w,s).science;
        if(s!=w.active)otherBest=max(otherBest,row.known);
        if(row.known>best.known){best.known=row.known;leaders=0;}
        leaders+=row.known==best.known;
        best.science=max(best.science,row.science);
        int col=0;
        for(int path:victoryPaths){
            row.paths[col]=goal(w,s,path);
            best.paths[col]=max(best.paths[col],row.paths[col]);
            ++col;
        }
    }

    const bool compare=otherBest>=0;
    const int gap=compare?rows[w.active].known-otherBest:0;
    string status;
    if(!rows[w.active].cities)status="Your nation has been defeated.";
    else if(!compare)status=seats.unmet?"Explore to find nations to compare with yours.":"Your nation stands alone.";
    else if(!best.known)status="No discoveries among known nations yet.";
    else if(!gap)status="You share the lead in technology.";
    else status=string(gap>0?"You lead by ":"You trail by ")+num(abs(gap))+(abs(gap)==1?" technology.":" technologies.");
    if(seats.unmet&&compare&&best.known)status+="    /    Known nations only";
    text(230,230,183,"Technology",23,paper,2);
    text(417,231,596,status,17,gap<0?gold:mint,1);
    text(1014,231,196,"Round "+num(w.round)+" / "+num(Limit),16,muted,1,2);
    text(245,263,155,"NATION",13,gold,1);
    text(400,263,100,"KNOWN",13,gold,1,1);
    text(518,263,110,"STANDING",13,gold,1);
    text(642,263,149,"RESEARCH",13,gold,1);
    text(796,263,260,"TOPIC PROGRESS",13,gold,1,1);
    text(1062,263,146,"SCIENCE / TURN",13,gold,1,1);

    text(230,552,183,"Victory paths",23,paper,2);
    text(417,553,793,seats.unmet?"Research and victory standings include only nations you have met.":
        w.teams?"Gold marks the leaders. Allies share victory. Research helps you pursue any path.":
        "Gold marks the leaders. Finish one path by round "+num(Limit)+" or the game ends in a draw.",16,muted);
    text(245,584,155,"NATION",13,gold,1);
    text(397,584,68,"CITIES",13,gold,1,1);
    constexpr float pathWidth=745.f/float(victoryPaths.size());
    float header=465;
    for(int path:victoryPaths){
        text(header,584,pathWidth,wins[path],16,paper,1,1);
        header+=pathWidth;
    }

    const float upper=184.f/w.players,lower=176.f/w.players;
    int inspect=w.active;
    for(int slot=0;slot<seats.count;++slot){
        const int s=seats.known[slot];
        const auto& row=rows[s];
        const auto& c=w.civ[s];
        const Rect research{230,278+upper*slot,980,upper-3},victory{230,599+lower*slot,980,lower-3};
        const bool hot=row.cities&&(research.has(mouse)||victory.has(mouse));
        if(hot)inspect=s;
        const Color color=row.cities?colors[s]:muted;
        for(auto r:{research,victory}){
            box(r,hot?slate:s==w.active?0x143b3c:navy);
            box({r.x,r.y,4,r.h},row.cities?color:ed);
            text(245,r.y+r.h/2,102,nations[s],18,color,1);
            if(row.cities&&w.ally(w.active,s))text(344,r.y+r.h/2,47,s==w.active?"YOU":"ALLY",13,s==w.active?mint:muted,1,1);
        }
        const float y=research.y+research.h/2,v=victory.y+victory.h/2;
        if(!row.cities){
            string out="Defeated";
            if(c.lostRound)out+=" in round "+num(c.lostRound);
            text(417,y,700,out,16,muted);
            text(417,v,700,out,16,muted);
            continue;
        }
        int behind=best.known-row.known;
        text(400,y,100,num(row.known)+" / "+num(TechCount),17,paper,3,1);
        text(518,y,110,!compare?"Pending":behind?num(behind)+" behind":leaders>1?"Tied for first":"Leader",16,!compare||behind?muted:gold,1);
        if(c.research>=0){
            int cost=scienceCost(w,c.research),done=min(cost,c.studied);
            int turns=max(1,(cost-done+row.science-1)/max(1,row.science));
            text(642,y-9,149,techs[c.research].name,16,paper,1);
            text(642,y+10,149,row.science?num(turns)+(turns==1?" turn":" turns"):"Stalled",14,muted);
            meter(796,y-2,94,done,cost,color);
            text(894,y,55,num(100*done/cost)+"%",16,paper,3,2);
            text(951,y,111,num(done)+" / "+num(cost),15,muted,3,2);
        }else text(642,y,395,row.known==TechCount?"All technologies discovered":"No active topic",16,muted);
        text(1062,y,146,sign(row.science),18,compare&&row.science==best.science?gold:paper,3,1);
        text(397,v,68,num(row.cities),17,paper,3,1);
        for(int col=0;col<int(victoryPaths.size());++col){
            const float x=465+pathWidth*col;
            int value=row.paths[col];
            bool first=compare&&value&&value==best.paths[col];
            text(x,v-4,pathWidth,num(value)+"%",17,first?gold:value?paper:muted,3,1);
            meter(x+18,v+9,pathWidth-36,value,100,first?gold:color);
        }
    }
    if(seats.unmet){
        auto undiscovered=[&](float top,float step,const char* hint){
            Rect area{230,top+step*seats.count,980,step*seats.unmet-3};
            const float y=area.y+area.h/2;
            box(area,navy);
            motif(258,y,14,muted);
            text(282,y,161,seats.label(),16,muted,1);
            text(452,y,740,hint,16,muted);
        };
        undiscovered(278,upper,"Explore the map to meet other nations and compare research.");
        undiscovered(599,lower,"City counts and victory progress appear after first contact.");
    }

    // Keep every topic in the same position as the pointer changes nations.
    text(245,482,164,string(nations[inspect])+" discoveries",15,colors[inspect],1);
    text(245,506,164,"Hover over a nation",14,muted);
    constexpr int columns=(TechCount+1)/2;
    for(int k=0;k<TechCount;++k){
        float x=418+(788.f/columns)*(k%columns),y=482+24.f*(k/columns);
        bool known=w.civ[inspect].knows(k);
        dot(x,y,4,known?colors[inspect]:ed,known?0.f:1.f);
        text(x+10,y,100,techs[k].name,14,known?paper:muted,known?1:0);
    }
    line(230,526,1210,526);
}
