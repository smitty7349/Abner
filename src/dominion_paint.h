    // Strategic view. South is at the bottom and every line is traversable
    // from an owned endpoint unless that province is under attack.
    void conquest(){
        const auto& d=a.commander().world;
        int id=clamp(a.province,0,mapCount-1);
        bool ready=d.playable(id),defend=id==d.threat,done=d.complete();
        float x=a.v.w*.5f-604,y=a.v.h*.5f-342,q=x+810;
        box({0,0,a.v.w,a.v.h},deep,.92f);
        mark({x+20,y+27},22,gold);
        btn({x+59,y+2,292,42},PlanetNext,string(d.name())+"   /   Change world   P","Switch worlds. Each has a separate campaign.",false,17);
        text(x+62,y+59,planetRules[d.planet],14,muted,1,305);
        auto stat=[&](float pos,string label,string value,Color tint){
            line({x+pos-15,y+7},{x+pos-15,y+49},edge);
            text(x+pos,y+13,label,13,muted,2,155);
            text(x+pos,y+38,value,21,tint,3,155);
        };
        stat(390,"BATTLES",std::to_string(d.turns),white);
        stat(520,"PROVINCES",std::to_string(d.owned())+" / 25",ice);
        stat(665,"RELICS",std::to_string(d.relics())+" / 3",gold);
        stat(800,"EXTRA METAL","+"+std::to_string(d.bonus()+(d.shipment?180:0)),green);
        stat(932,"CREDITS",std::to_string(d.credits),gold);
        btn({q+236,y+6,162,42},CareerScreen,"Career    Esc");

        string objective=done?"Starfall secured. Your expedition is complete.":
            "Hold 15 provinces and all three relics, then capture Starfall.";
        text(x,y+93,objective,16,done?green:white,3,506);
        environmentButton({x+510,y+74,284,36});
        auto at=[&](int i){return V{x+70+160.f*(i%5),y+167+92.f*(4-i/5)};};
        for(int i=0;i<mapCount;++i)for(int j:{i+1,i+5})if(d.linked(i,j)){
            bool route=d.owner[i]==0&&d.owner[j]==0;
            bool open=(!route&&i!=d.threat&&j!=d.threat)&&
                ((d.playable(i)&&!d.owner[j])||(d.playable(j)&&!d.owner[i]));
            V p=at(i),b=at(j);
            line(p,b,route?ice:open?gold:edge,route||open?2.5f:1.5f,route||open?.9f:.78f);
            if(open)ring((p+b)*.5f,2+pulse(),gold,0);
        }
        for(int i=0;i<mapCount;++i){
            V p=at(i);
            Rect b{p.x-70,p.z-36,140,72};
            bool hot=b.has(a.mouse),active=id==i,can=d.playable(i),alarm=i==d.threat;
            bool held=d.owner[i]==0,relic=*d.discovery(i)!=0;
            Color tint=alarm?red:held?ice:can?gold:edge;
            box(b,panel);
            dc->DrawBitmap(r.mapPreview(MapId(i),false),b.box(),active?.63f:can||held?.49f:.29f);
            box(b,held?0x063646:deep,held?.46f:.47f);
            outline(b,hot||active?white:tint,1,hot||active?2.f:1.f);
            if(active)outline({b.x-4,b.y-4,b.w+8,b.h+8},can?gold:ice,.74f,1.4f);
            if(alarm)box(b,red,.25f*pulse());
            if(can||held)box({b.x+1,b.y+1,4,b.h-2},tint);
            if(relic){
                diamond({p.x,p.z-23},6,gold);
                if(held)diamond({p.x,p.z-23},2.5f,gold);
            }else if(i==d.stronghold)mark({p.x,p.z-22},7,held?ice:gold);
            else if(d.owner[i]>0)ring({p.x,p.z-23},3,teamColor(d.owner[i]),0);
            center(p,battlefields[i].name,16,hot||active||can||held?white:muted,3,132);
            string status=alarm?"DEFEND":held?"HELD":can?(i?"ADVANCE":"START"):
                i==d.stronghold?"STRONGHOLD":d.owner[i]<0?"Independent":rivalName(d.owner[i]);
            center(p+V{0,21},status,12,alarm||can||held?tint:d.owner[i]>0?teamColor(d.owner[i]):dim,2,132);
            a.buttons.push_back({b,ProvinceChoice+i,{}});
        }
        auto key=[&](float pos,Color color,string caption){
            ring({x+pos,y+602},4,color,0);
            text(x+pos+11,y+602,caption,14,color,2,114);
        };
        key(5,ice,"Yours");key(91,teamColor(Vale),"Vale");key(162,teamColor(Ibis),"Ibis");
        key(228,teamColor(Orin),"Orin");key(300,gold,"Playable");
        diamond({x+419,y+602},6,gold);
        text(x+433,y+602,"Relic",14,gold,2);
        text(x+508,y+602,"Choose a map or use arrows",14,muted,1,272,2);
        line({x,y+626},{x+780,y+626},edge);
        string report="Rivals expand each turn. A win earns 2 credits plus 1 per province. A loss earns 1.";
        if(done)report="Start a fresh conquest to redraw borders. Your career progress stays with this profile.";
        else if(d.threat>=0){
            string map=battlefields[d.threat].name;
            report=string(rivalName(d.invader))+" is attacking "+map+". Win there next or lose the province.";
        }else if(d.lost>=0)report=string("Lost ")+battlefields[d.lost].name+". Retake it from an adjacent province.";
        else if(d.claimed>=0)report=string(battlefields[d.claimed].name)+" secured. Follow a gold route to your next battle.";
        text(x,y+645,report,16,d.threat>=0||d.lost>=0?red:done?green:white,2,780);
        if(!done){
            string event=d.intercept()?"Rival convoy   /   AI 1 starts with +150 metal. Win to earn 4 extra credits.":
                d.aid()?"Relief flight   /   You start this battle with 3 extra crystals.":
                "Leave up to 4 buildings to defend a province and bring 2 veterans to your next battle.";
            if(a.careerError[a.profiles.active])text(x,y+671,"Campaign changes are session only. Check your local save.",15,red,2,780);
            else if(!a.careerNote.empty())text(x,y+671,a.careerNote,15,gold,2,780);
            else text(x,y+671,event,15,d.intercept()?gold:ice,1,780);
        }

        box({q,y+76,398,602},panel,.99f,3);outline({q,y+76,398,602},edge);
        float l=q+23;
        Landscape area{MapId(id),d.seed(id)};
        text(l,y+111,area.name(),29,white,3,281);
        text(l+280,y+111,"#"+std::to_string(id+1),16,muted,4,72,2);
        Rect chart{l+48,y+138,256,160};
        dc->DrawBitmap(d.planet?r.map.Get():r.mapPreview(area.id,true),chart.box());outline(chart,edge);
        int sides=d.sides(id),first=d.rival(id);
        for(int s=0;s<sides;++s){
            V home=area.home(s);
            V p{chart.x+chart.w*home.x/area.W,chart.y+chart.h*home.z/area.H};
            ring(p,12,deep,0);mark(p,8,teamColor(s));
            if(!s&&ready)ring(p,13+pulse()*5,ice,1.6f,.85f);
        }
        if(!done){
            string crew=std::to_string(d.veterans.size())+" veterans";
            if(d.owner[id]==0)crew+="    /    "+std::to_string(d.bases[id].size())+" garrison sites";
            else if(!d.veterans.empty())for(auto& e:d.veterans)crew+=string("  /  ")+spec[e.kind].name;
            center({q+199,y+316},crew,14,ice,2,352);
            if(d.shipment)center({l+85,y+351},"Shipment ready",14,green,2,170);
            else btn({l,y+334,172,34},OrderShipment,"+180 metal   6 cr   S","Adds metal to the next battle. Limit one shipment.",d.credits>=d.aidPrice,14);
            if(d.threat>=0)btn({l+180,y+334,172,34},MakeTruce,"Truce   12 cr   T","Pay the rival to cancel this attack.",d.credits>=d.trucePrice,14);
            else center({l+266,y+351},"No invasion",14,muted,2,172);
        }
        MatchMode mode=d.mode(id);
        auto rules=d.rules(id);
        string format=string(modeName(mode))+"   /   "+std::to_string(rules.minutes)+" min   /   "+
            std::to_string(sides)+" players";
        text(l,y+391,format,16,ice,2,352);
        string goal=mode==MatchMode::Frontier?"Score most across "+std::to_string(rules.outposts)+" outposts.":
            mode==MatchMode::Hill?"Hold C for the longest total time.":
            mode==MatchMode::Flags?"Bring home the most flags.":
            mode==MatchMode::Siege?"Destroy their HQ or finish with more HQ health.":
            "Hold more beacons to drain rival points.";
        text(l,y+417,goal,14,muted,1,352);
        line({l,y+440},{l+352,y+440},edge);
        string intel=first?string(rivalName(first))+"    /    "+rivalStyle(first):"Secure   /   Under your control";
        text(l,y+468,intel,17,first?white:green,3,352);
        string reward=*d.discovery(id)?d.discovery(id):id==d.stronghold?"Starfall   /   Final stronghold":
            id==0?"Home   /   Safe after your first win":"Territory   /   +12 starting metal";
        text(l,y+494,reward,15,*d.discovery(id)?gold:muted,1,352);
        if(done){
            center({q+199,y+548},"Conquest complete",22,green,3,352);
            btn({l,y+595,352,56},WorldReset,"New conquest","",true,18);
        }else if(ready){
            for(int j=0;j<3;++j)
                btn({l+120.f*j,y+535,112,38},MissionLevel+j,levelName(Difficulty(j)),{},j==int(a.challenge));
            string action=defend?"Defend province":id==d.stronghold?"Take Starfall":id?"Advance":"Begin conquest";
            btn({l,y+595,352,56},WorldStart,action+"    /    Enter","",true,18);
        }else{
            string reason=d.owner[id]==0?"You hold this province.":
                d.owned()==0?"Begin in Riven Sound.":
                d.threat>=0?"Defend first to keep your routes open.":
                id==d.stronghold?"Secure a route, 15 provinces and all relics.":
                "Capture a neighboring province first.";
            center({q+199,y+551},reason,15,white,2,352);
            int next=d.next();
            btn({l,y+595,352,56},ProvinceChoice+next,"Go to "+string(battlefields[next].name),"",false,17);
        }
    }
