// City construction, service craft and precision orders. Included in main.cpp.
void Client::projectsPanel(){
    const auto& t=w.tiles[selection];
    const auto links=citySupport(w,selection);
    const string name=cityName(t);
    string trade;
    for(auto& line:services)if(links.next(t,line)){
        if(!trade.empty())trade+="    ";
        trade+="+"+num(line.amount)+" "+line.label;
    }
    button({736,131,142,42},"All buildings",[&]{availableBuildingsOnly=false;},availableBuildingsOnly?0:2,
           "Show each building line and hover for its next requirements.",16);
    button({885,131,174,42},"Can build",[&]{availableBuildingsOnly=true;},availableBuildingsOnly?2:0,
           "Only projects you can add to this queue right now.",16);
    text(230,225,502,name+"    /    Pop. "+num(t.pop)+"    /    "+num(output(w,selection).work)+" work per turn",17,paper,1);
    text(720,225,489,trade.empty()?"Trade routes    /    Connect cities by road or port":"From trade    "+trade,15,trade.empty()?muted:mint,1,2);
    hits.push_back({{720,205,489,40},nullptr,"A road or two working ports can supply an upgrade to a small city. Trade partners also share credits, science and culture through their capitals. Hover over a building for details."});
    int slot=0;
    for(auto& branch:buildingLines){
        int stage=0;
        while(stage<3&&t.has(branch[stage]))++stage;
        const int p=branch[min(stage,2)];
        auto& item=projects[p];
        const string why=queueCheck(w,selection,p);
        bool chosen=false;
        for(int n=0;n<queueSize(t);++n)chosen|=queuedProject(t,n)==p;
        bool able=why.empty(),locked=!able&&!chosen&&stage<3;
        if(availableBuildingsOnly&&!able)continue;
        float x=229.f+499*(slot%2),y=250.f+67*(slot/2);
        ++slot;
        Rect r{x,y,482,62};
        box(r,chosen?0x154940:locked?0x14222a:able&&r.has(mouse)?slate:navy);
        box({x,y,4,62},able?gold:locked?ed:mint);
        projectMarks(*this,p,x+38,y+42,10.f);
        if(locked)box({x+6,y+27,63,34},0x14222a,.53f);
        string ladder;
        for(int k=0;k<3;++k){
            bool built=t.has(branch[k]);
            box({x+13+18*k,y+15,14,6},built?mint:k==stage&&!locked?gold:ed);
            if(k)ladder+="  >  ";
            ladder+=projects[branch[k]].name;
        }
        string state=stage==3?"Max tier":able?num(item.cost)+" work":why;
        if(chosen)state=t.project!=p?"Queued":inWarMode(w,t)?"Paused":"Building";
        text(x+74,y+18,189,item.name,17,locked?muted:stage==3?mint:paper,1);
        if(locked)lockMark(*this,x+275,y+18);
        text(x+285,y+18,184,state,14,able?gold:locked?0xc4ccd1:mint,1,2);
        const int pop=projectPopulation(p),donor=links.source[p];
        string help=ladder+".  ";
        if(locked)help+=why+".  ";
        string shared;
        if(stage<3&&donor>=0){
            const auto& partner=w.tiles[donor];
            string lender=partner.owner==w.active?cityName(partner):nations[partner.owner];
            for(auto& line:services)if(links.next(t,line)==p)shared="+"+num(line.amount)+" "+line.label+" via "+lender;
            if(pop>t.pop){
                if(shared.empty())shared="Supported by "+lender;
                help+=lender+" meets the population requirement.  ";
            }
        }else if(stage<3&&pop>t.pop&&!chosen){
            help+="Grow to "+num(pop)+" or link to a city with "+item.name+".  ";
        }
        if(shared.empty())text(x+74,y+43,394,item.effect,15,locked?0x8fa2ad:muted);
        else{
            text(x+74,y+43,394,shared+"    /    Hover for local benefit",14,mint,1);
            help+="Local benefit    "+string(item.effect)+".";
        }
        hits.push_back({r,able?Fn([=]{addProject(p);}):Fn{},help});
    }
    if(!slot){
        string reason=t.damage?"Repair this city first.":queueSize(t)>=5?"All five slots are in use.":"No new building is available here.";
        text(229,382,981,reason,22,paper,1,1);
        button({525,417,390,45},"Show all building requirements",[&]{availableBuildingsOnly=false;},2);
    }
    button({229,602,225,47},"Research    R",[&]{show(Study);});
    button({466,602,247,47},"Ships, air & space    F4",[&]{show(Operations);});
    button({728,602,174,47},"Train units    T",[&]{show(Train);},1);
    button({913,602,297,47},t.governor?"Governor on    /    Manual":"Enable idle governor",[&]{
        auto& local=w.tiles[selection];local.governor=!local.governor;
    },t.governor?2:0,"Fills idle production with buildings. Leaves your orders in place.");
}
// The same silhouettes identify ships in the harbor and on the map.
std::vector<int> Client::operationsChoices()const{
    if(selectCarrier())return {Fighters,TorpedoBomber};
    if(opsTab==1)return {std::begin(airOrders),std::end(airOrders)};
    if(opsTab==2)return {Station,Moon,Colony};
    return {PatrolBoat,Galley,Transport,Frigate,Privateer,Tender,Destroyer,Submarine,Cruiser,Battleship,Carrier,Minelayer};
}
void Client::switchOperations(int tab){opsTab=tab;opsPage=0;}
void Client::flipProduction(int delta){
    auto count=panel==Train?trainingChoices().size():operationsChoices().size();
    int& activePage=panel==Train?trainingPage:opsPage;
    activePage=clamp(activePage+delta,0,max(0,(int(count)-1)/8));
}
bool Client::productionKey(int k){
    if(k==VK_NEXT||k==VK_PRIOR){flipProduction(k==VK_NEXT?1:-1);return true;}
    if(k==VK_TAB){
        if(panel==Train){
            auto& filter=trainingFilter[selection];
            filter=static_cast<unsigned char>((filter+1)%TrainingGroups);trainingPage=0;
        }else if(!selectCarrier())switchOperations((opsTab+1)%3);
        return true;
    }
    if(k<'1'||k>'8')return false;
    auto choices=panel==Train?trainingChoices():operationsChoices();
    int index=(panel==Train?trainingPage:opsPage)*8+k-'1';
    if(index>=int(choices.size()))return true;
    int p=panel==Train?training[choices[index]]:choices[index];
    if(selectCarrier()||(isAir(p)&&!testing&&(GetKeyState(VK_SHIFT)&0x8000))){
        if(readyFlights(w.tiles[selection],p))beginAim(p);
        else toast(p==Interceptor?"Interceptors patrol automatically.":"No aircraft ready.");
    }else addProject(p);
    return true;
}
static string sortieLabel(int p){
    switch(p){
    case Fighters:return "Strafe";
    case Bombers:return "Bomb area";
    case Spotter:return "Survey";
    case TorpedoBomber:return "Torpedo";
    case Airlift:return "Airlift / Drop";
    case Gunship:return "Strike armor";
    case Electronic:return "Suppress";
    default:return "Auto patrol";
    }
}
static string operationHelp(int p){
    switch(p){
    case Fighters:return "Strike one target or hold the fighter to intercept nearby enemy flights.";
    case Bombers:return "Strike a target and all six adjacent hexes. Avoid enemy fighters and flak.";
    case Airlift:return "Send up to three ready foot troops to your airstrip, or airborne troops to vacant land within 4. Interception cancels the move.";
    case Spotter:return "Survey even uncharted territory this turn. Follow with artillery.";
    case Electronic:return "Fly against a visible flak unit or AA cruiser to suppress its reaction. Enemy fighters can intercept.";
    case TorpedoBomber:return "Hunt ships, including submarines revealed by a destroyer. Avoid cruisers.";
    case Gunship:return "Hit an armored unit inside an enemy formation. Avoid flak.";
    case Interceptor:return "Automatic patrol. Hold position to turn back one flight. No ground attack.";
    case Transport:return "Q and click adjacent land to load, then unload later. Marines board first. Sinking loses all cargo.";
    case Carrier:return "Q and click an adjacent airbase. Embark up to two fighters or torpedo bombers. F4 launches flights. Sinking loses both.";
    case Frigate:return "Bombard ships at range 2–3. Keep adjacent enemies away.";
    case Destroyer:return "Detect submerged enemies within two hexes. Q sweeps an adjacent mine.";
    case Submarine:return "Q and click this boat to dive. Attack within two hexes. Firing reveals your position.";
    case Battleship:return "Attack ships or coast at range four. Defend with destroyers and cruisers.";
    case Minelayer:return "Q lays mines on adjacent home waters, up to two per ship. A destroyer can clear them.";
    default:return projects[p].effect;
    }
}
void Client::operations(){
    const auto& t=w.tiles[selection];
    bool deck=selectCarrier();
    auto options=operationsChoices();
    int pages=(int(options.size())+7)/8;
    opsPage=clamp(opsPage,0,pages-1);
    if(deck){
        text(230,232,980,"Flight deck    /    Boarding or sailing uses the ship’s turn. Launching an aircraft keeps the carrier in place.",16,muted);
    }else{
        text(229,184,775,cityName(t)+"    /    "+num(output(w,selection).work)+" work per turn    /    Keys 1–8 to queue    /    Shift + number to fly",14,muted);
        const char* modes[]={"Ships","Aircraft","Space"};
        for(int j=0;j<3;++j)button({229+161.f*j,211,153,38},modes[j],[=]{switchOperations(j);},opsTab==j?2:0,"Tab switches services.");
        if(opsTab==1){
            int used=0;for(int n:t.planes)used+=n;
            text(719,230,322,"Utility "+num(used)+"/"+num(utilityBays(t))+"    /    Fighter & bomber "+num(hangarCapacity(t))+" each",14,muted);
        }else if(opsTab==0){
            button({718,211,46,38},"<",opsPage?Fn([&]{flipProduction(-1);}):Fn{},0,"Page Up");
            text(765,230,72,num(opsPage+1)+" / "+num(pages),16,muted,3,1);
            button({839,211,46,38},">",opsPage+1<pages?Fn([&]{flipProduction(1);}):Fn{},0,"Page Down");
        }
        button({1040,211,170,38},"Next ship    F3",[&]{nextShip();});
    }
    int preview=Idle;
    string blockedBy;
    for(int row=0;row<8&&opsPage*8+row<int(options.size());++row){
        int p=options[opsPage*8+row];
        const auto& project=projects[p];
        const auto why=deck?string():queueCheck(w,selection,p);
        const bool locked=!why.empty();
        float x=229+499.f*(row%2),y=260+100.f*(row/2);
        Rect card{x,y,482,93};bool active=t.project==p;
        box(card,locked?0x14222a:active?0x154940:!deck&&card.has(mouse)?slate:navy);
        box({x,y,4,93},active?mint:locked||deck?ed:gold);
        if(isShip(p)||isAir(p)){
            drawService(rt,p,w.active,x+47,y+48,39);
            if(card.has(mouse)){preview=p;blockedBy=why;}
        }
        else projectMarks(*this,p,x+47,y+46,14.f);
        if(locked)box({x+4,y,85,card.h},0x14222a,.55f);
        text(x+12,y+15,18,num(row+1),13,muted,3);
        text(x+90,y+18,266,project.name,18,locked?muted:paper,1);
        if(!deck)text(x+351,y+18,119,num(workCost(w,p))+" work",15,locked?muted:gold,1,2);
        string stats=project.effect;
        if(isAir(p))stats=num(planeCount(t,p))+" based   /   Range "+num(flightRange(t,p))+"   /   "+(p==Interceptor?string("Auto patrol"):num(readyFlights(t,p))+" ready");
        text(x+90,y+44,377,stats,15,muted);
        const string help=isShip(p)||isAir(p)?string():operationHelp(p);
        if(!deck){
            if(locked){
                lockMark(*this,x+97,y+72);
                text(x+111,y+72,isAir(p)?198.f:356.f,why,14,muted,1);
            }else{
                stats=isShip(p)?num(shipSpeed(p))+" steps    /    "+num(hullMax(p))+" hull    /    Queue":"Queue project";
                if(isShip(p)&&active&&launchWater(w,selection)<0)stats="Clear a launch hex";
                text(x+90,y+72,isAir(p)?220.f:376.f,stats,14,mint,1);
            }
            hits.push_back({card,locked?Fn{}:Fn([=]{addProject(p);}),locked&&!help.empty()?why+".  "+help:help});
        }
        if(isAir(p)){
            int ready=readyFlights(t,p);
            if(deck)text(x+90,y+72,200,"Press "+num(row+1)+" to fly",15,muted);
            button({x+313,y+55,157,32},sortieLabel(p),ready?Fn([=]{beginAim(p);}):Fn{},ready?2:0,help,15);
        }
    }
    if(preview!=Idle){
        const bool ship=isShip(preview);
        box({1258,202,174,522},bg);
        box({1258,202,174,3},colors[w.active]);
        text(1265,218,160,projects[preview].name,16,paper,1,1,44);
        drawService(rt,preview,w.active,1345,339,80);
        const string stats=ship?num(hullMax(preview))+" hull   /   "+num(shipSpeed(preview))+" steps":
            "Range "+num(flightRange(t,preview))+"   /   "+num(planeCount(t,preview))+" based";
        text(1264,430,162,stats,15,mint,1,1);
        line(1270,454,1420,454);
        text(1270,469,150,operationHelp(preview),15,paper,0,0,156);
        if(!blockedBy.empty())text(1270,630,150,blockedBy,14,gold,1,0,88);
    }
    if(deck){
        text(230,429,969,"Boarding aircraft",26,paper,2);
        text(230,468,962,"Bring the carrier next to an operational airbase. Press Esc, then Q and select the airbase to take on existing aircraft. Both planes are lost if the carrier sinks.",18,muted,0,0,100);
    }
}
static bool canSail(const Tile& t){
    return !t.sailed&&!t.usedDeckFighters&&!t.usedDeckTorpedoes;
}
void Client::nextShip(){
    for(int k=1;k<=N;++k){
        int i=(selection+k)%N;
        if(w.tiles[i].ship==w.active&&canSail(w.tiles[i])){panel=None;focus(i);message.clear();return;}
    }
    toast("No ships ready. Build a galley at a port with adjacent water.");
}
void Client::nextAirbase(){
    for(int k=1;k<=N;++k){
        int i=(selection+k)%N;
        const auto& base=w.tiles[i];
        if((base.ship==w.active||(base.owner==w.active&&base.pop))&&readySorties(base)){
            focus(i);show(Operations);switchOperations(1);return;
        }
    }
    toast("No aircraft ready.");
}
void Client::navalOrders(int hovered){
    // Original seats stay marked after conquest. The emblem gives no current ownership information.
    for(int s=0;s<w.players;++s){
        int i=w.home(s);
        if(!(w.tiles[i].seen&(1<<w.active)))continue;
        auto p=center(cam,i);
        float r=clamp(cam.r*.12f,4.f,17.f),x=p.x,y=p.y-.69f*cam.r;
        if(x<-20||x>1460||y<50||y>835)continue;
        dot(x,y,r*1.2f,ink,0,.91f);
        for(int d:{-1,1}){
            line(x,y-r*.55f,x+d*r*.42f,y,gold,2);
            line(x+d*r*.42f,y,x+d*r*.82f,y-r*.37f,gold,2);
            line(x+d*r*.82f,y-r*.37f,x+d*r*.55f,y+r*.48f,gold,2);
        }
        line(x-r*.55f,y+r*.48f,x+r*.55f,y+r*.48f,gold,2);
    }
    for(int i=0;i<N;++i){
        const auto& sea=w.tiles[i];
        // A based air wing occupies the clear shoulder of a friendly city.
        // Keep alarms, general chevrons and the unguarded warning visible.
        if(cam.r>=65&&sea.pop&&sea.owner==w.active&&sea.army&&!sea.disaster&&!sea.damage&&
           !hasGeneral(w,sea)&&visible(w,w.active,i)){
            const auto at=center(cam,i);
            if(at.x>=-cam.r&&at.x<1440+cam.r&&at.y>=80-cam.r&&at.y<817+cam.r){
                int wing=Idle;
                for(int type:airOrders)if(aircraft(sea,type)){
                    if(readyFlights(sea,type)){wing=type;break;}
                    if(!wing)wing=type;
                }
                if(wing)drawService(rt,wing,w.active,at.x+.46f*cam.r,at.y-.43f*cam.r,min(62.f,.235f*cam.r));
            }
        }
        if((sea.ship<0&&sea.mine<0)||!visible(w,w.active,i))continue;
        auto p=center(cam,i);
        if(p.x<-140||p.x>1580||p.y<-100||p.y>950)continue;
        float r=clamp(cam.r*.65f,7.f,168.f);
        float x=p.x,y=p.y;
        if(sea.mine>=0){
            dot(x-.52f*r,y-.63f*r,r*.28f,ink);dot(x-.52f*r,y-.63f*r,r*.21f,colors[sea.mine]);
            dot(x-.52f*r,y-.63f*r,r*.09f,ink);
        }
        if(!shipVisible(w,w.active,i))continue;
        Color col=colors[sea.ship];
        const float phase=std::sin(1.7f*time+.31f*i);
        const float lift=r*.021f*phase;
        if(r>13&&!sea.submerged){
            // Waterline, with a short swell that never obscures the hull pips.
            for(int d:{-1,1}){
                float a=x+d*(.73f+.04f*phase)*r;
                line(a-d*.34f*r,y+.42f*r,a+d*.13f*r,y+.32f*r,0xd0f6fa,.045f*r,.54f);
                line(a-d*.16f*r,y+.48f*r,a+d*.23f*r,y+.40f*r,0xa5eff4,.025f*r,.42f);
            }
        }
        drawService(rt,sea.vessel,sea.ship,x,y+lift,r,sea.deckFighters+sea.deckTorpedoes);
        int hull=hullMax(sea.vessel);
        if(r>13)for(int n=0;n<hull;++n){
            float span=1.15f/hull,a=-.56f+n*span;
            line(x+a*r,y+.71f*r,x+(a+span*.80f)*r,y+.71f*r,n<sea.hull?col:ink,min(6.f,r*.12f));
        }
        if(sea.submerged)dot(x,y,r*.93f,muted,1.6f,.65f);
        if(i==selection||i==hovered)dot(x,y,r*1.1f,sea.sailed?muted:gold,2);
    }
}
void Client::beginAim(int kind){
    aim=kind;panel=None;message.clear();wheelTarget=0;
    int range=kind==PatrolBoat?1:isAir(kind)?flightRange(w.tiles[selection],kind):fireRange(w,w.active,kind);
    // Keep the whole firing radius above the targeting prompt and clear of the inspector.
    float radius=max(fit(),min(305.f/(1.5f*range+1),cam.r));
    overview=false;cam={0,0,radius};
    auto p=center(cam,selection);
    cam.x=(hidden?720:549)-p.x;cam.y=412-p.y;adjust();
}
void Client::aimOverlay(int hovered){
    const auto& src=w.tiles[selection];
    int radius=aim==PatrolBoat?1:isAir(aim)?flightRange(src,aim):fireRange(w,w.active,aim);
    bool friendly=aim==PatrolBoat||aim==Engineer||aim==Supply||aim==Radar||aim==Airlift||aim==Spotter;
    auto origin=center(cam,selection);
    auto reason=[&](int i)->string{
        if(aim==PatrolBoat)return fleetSpecialCheck(w,selection,i);
        if(isAir(aim))return flightCheck(w,selection,i,aim);
        if(aim==Ranger&&i==selection)return "Shift + Q to forage";
        return check(w,Special,selection,i,aim);
    };
    for(int i=0;i<N;++i){
        if(!w.inside(i)||w.distance(i,selection)>radius||(aim!=Spotter&&!visible(w,w.active,i)))continue;
        auto p=center(cam,i);
        if(p.x<-cam.r||p.x>1440+cam.r||p.y<80-cam.r||p.y>817+cam.r)continue;
        bool validTarget=reason(i).empty()&&(aim!=Spotter||hovered==i);
        if(validTarget||w.distance(i,selection)==radius)
            dot(p.x,p.y,validTarget?max(6.f,cam.r*.57f):3.f,validTarget?(friendly?mint:red):gold,validTarget?3.f:0.f,.92f);
    }
    if(w.inside(hovered)){
        auto p=center(cam,hovered);
        routeHint=reason(hovered);
        bool legal=routeHint.empty();
        if(legal&&(aim==Bombers||aim==Rocket||aim==Spotter)){
            int extra=0;
            for(int i:w.nearTiles(hovered)){
                if(!w.inside(i))continue;
                const auto& neighbor=w.tiles[i];
                if(aim==Rocket){
                    const auto side=neighbor.side();
                    if(extra>=2||side<0||neighbor.army<2||!visible(w,w.active,i)||!w.links[w.active][side].war)continue;
                    ++extra;
                }
                auto q=center(cam,i);dot(q.x,q.y,cam.r*.74f,gold,2,.8f);
            }
        }
        if(legal&&aim==Spotter)routeHint="Survey this area";
        if(legal&&aim==PatrolBoat&&src.vessel==Transport){
            int aboard=0;
            for(int n:src.cargo)aboard+=n;
            const Tile& shore=w.tiles[hovered];
            if(!aboard&&deployable(shore)>=shore.army&&shore.army<=3)routeHint="Loading leaves the beach unguarded";
        }
        float x=adjacentX(w,cam.r,p.x,origin.x);
        line(x,origin.y,p.x,p.y,legal?gold:muted,2,.75f);
        if(x!=origin.x)line(origin.x,origin.y,p.x+origin.x-x,p.y,legal?gold:muted,2,.75f);
        if(legal&&isAir(aim)){
            const float r=clamp(.42f*cam.r,14.f,68.f);
            const float step=.45f+.07f*std::sin(2.2f*time);
            const float fx=x+(p.x-x)*step,fy=origin.y+(p.y-origin.y)*step-r*.86f;
            auto flight=[&](float at){
                if(p.x>=x){drawService(rt,aim,w.active,at,fy,r);return;}
                D2D1::Matrix3x2F original;
                rt->GetTransform(&original);
                rt->SetTransform(D2D1::Matrix3x2F::Scale(-1.f,1.f,{at,fy})*original);
                drawService(rt,aim,w.active,at,fy,r);
                rt->SetTransform(original);
            };
            flight(fx);
            if(x!=origin.x)flight(fx+origin.x-x);
        }
    }
}
void Client::fireAt(int j){
    if(j==selection&&aim==Ranger){aim=-1;return;}
    string why=aim==PatrolBoat?fleetSpecial(w,selection,j):isAir(aim)?fly(w,selection,j,aim):act(w,Special,selection,j,aim);
    if(!why.empty()){toast(why);return;}
    aim=-1;
    if(!w.log[w.active].empty())toast(w.log[w.active].front());
}
