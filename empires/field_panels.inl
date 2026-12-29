// Included by main.cpp inside namespace empire. All positions are logical pixels.
// Land groups, ships and aircraft share a picker. Air and sea project IDs
// are outside the land/civilian range, even for the original patrol boat.
static constexpr int airOrders[]={Fighters,Bombers,Spotter,Airlift,TorpedoBomber,Gunship,Electronic,Interceptor};
static int planeCount(const Tile& t,int p){
    if(t.ship<0)return aircraft(t,p);
    return p==Fighters?t.deckFighters:p==TorpedoBomber?t.deckTorpedoes:0;
}
static int readyFlights(const Tile& t,int p){
    if(!flightReady(t,p)||p==Interceptor)return 0;
    int used=t.ship<0?flown(t,p):p==Fighters?t.usedDeckFighters:t.usedDeckTorpedoes;
    return max(0,planeCount(t,p)-used);
}
static int localCount(const Tile& t,int k){
    if(k<Units)return troops(t,k);
    if(isShip(k))return t.ship>=0&&t.vessel==k;
    return planeCount(t,k);
}
static string shortName(int k){
    if(k<Units){
        switch(k){
        case ShieldGuard:return "Shields";
        case Ram:return "Rams";
        case Engineer:return "Engineers";
        case AntiTank:return "AT guns";
        case Flak:return "Flak";
        case Car:return "Cars";
        case Supply:return "Supply";
        case Airborne:return "Airborne";
        case Rocket:return "Rockets";
        case Radar:return "Radar";
        case Walker:return "Walkers";
        default:return unitNames[k];
        }
    }
    return k==Electronic?"EW plane":k==Spotter?"Spotter":projects[k].name;
}
static std::vector<int> groupsHere(const Tile& tile){
    std::vector<int> kinds;
    for(int k=0;k<Units;++k)if(troops(tile,k))kinds.push_back(k);
    return kinds;
}
static bool canSail(const Tile& t);
static int readySorties(const Tile& t){
    int ready=0;
    for(int p:airOrders)ready+=readyFlights(t,p);
    return ready;
}
static bool shipAction(int p){
    return p==Transport||p==Privateer||p==Tender||p==Destroyer||p==Submarine||p==Carrier||p==Minelayer;
}
static string keyHint(int k){
    if(k<=Gun)return num(k+1)+"   ";
    if(k>=Worker)return k==Worker?"6   ":"7   ";
    return "";
}
void Client::selectKind(int k){
    if(!w.inside(selection)||w.tiles[selection].side()!=w.active)return;
    if(k>=0&&!troops(w.tiles[selection],k)){toast("No "+string(unitNames[k])+" here.");return;}
    detachment=k;target=-1;
    groupPage=0;
    if(k>=0){
        const auto groups=groupsHere(w.tiles[selection]);
        groupPage=int(std::find(groups.begin(),groups.end(),k)-groups.begin())/7;
    }
}
int Client::remainingMoves()const{
    int n=0;
    for(const auto& t:w.tiles)if(t.side()==w.active)
        for(int k=0;k<Units;++k)n+=readyCount(t,k);
    return n;
}
void Client::nextUnit(int kind){
    // Visit each type on a mixed tile before advancing to the next hex.
    // An unfiltered tile selection precedes the first type on that tile.
    int start=w.inside(selection)?selection*Units+detachment:-1;
    for(int step=1;step<=Units*N;++step){
        int pos=(start+step)%(Units*N),i=pos/Units,group=pos%Units;
        if(kind>=0&&group!=kind)continue;
        const auto& t=w.tiles[i];
        if(t.side()!=w.active||!readyCount(t,group))continue;
        panel=None;message.clear();transit={};
        cam.r=max(105.f,cam.r);focus(i);selectKind(group);return;
    }
    toast(kind==Worker?"No workers awaiting moves. Press U to find all workers.":"No matching units awaiting moves. Press U for the full roster.");
}
void Client::autoExplore(){
    int kind=detachment;
    const bool reviewing=panel==ReviewMoves;
    auto result=toggleExplore(w,selection,kind);
    transit={};
    if(result.destination>=0){
        focus(result.destination);
        detachment=kind;
    }
    if(reviewing){
        if(remainingMoves())nextUnit(-1);
        show(ReviewMoves);
    }
    toast(result.message);
}
void Client::toggleHold(){
    if(panel==ReviewMoves&&(!w.inside(selection)||detachment<0||!readyCount(w.tiles[selection],detachment)))return;
    if(w.inside(selection)&&detachment>=0&&detachment<Worker&&(w.tiles[selection].fortified&(1<<detachment))){
        toast("Press K to release this fortified group.");return;
    }
    if(!holdPosition(w,selection,detachment)){toast("Select units with a move left.");return;}
    if(panel==ReviewMoves){
        if(detachment==Worker)worksForecast=workerPlans(w);
        if(remainingMoves())nextUnit(-1);
        show(ReviewMoves);return;
    }
    bool held=!readyCount(w.tiles[selection],detachment);
    toast(held?"Holding this turn. Press S again to release or Tab to find another group.":"Ready to move again.");
}
// Never change orders for a type that includes a held or moved unit.
int Client::guardReady(bool commit){
    int count=0;
    for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];
        if(t.side()!=w.active||!t.army)continue;
        for(int k=0;k<Worker;++k){
            int n=readyCount(t,k);
            if(!n||n!=troops(t,k))continue;
            count+=n;
            if(commit)fortifyGroup(w,i,k);
        }
    }
    if(commit&&count){
        if(remainingMoves())nextUnit(-1);
        show(ReviewMoves);
    }
    return count;
}
struct ReadyForces {
    int ships=0,planes=0;
    explicit ReadyForces(const World& w){
        for(const auto& t:w.tiles){
            if(t.ship==w.active&&canSail(t))++ships;
            if(t.ship==w.active||(t.owner==w.active&&t.pop))planes+=readySorties(t);
        }
    }
};
void Client::requestEnd(bool alwaysReview){
    worksForecast=workerPlans(w);
    if(remainingMoves())nextUnit(-1);
    else if(!alwaysReview&&worksForecast.empty()){
        ReadyForces forces(w);
        if(!forces.ships&&!forces.planes){endTurn();return;}
    }
    show(ReviewMoves);
}
// Routes name the eventual project but spend neither a build nor credits.
// Share the same accounting between the review and city works panels.
struct WorkerSummary {
    std::array<int,ImprovementCount> counts{};
    int travel=0,paid=0;
    explicit WorkerSummary(const std::vector<WorkerPlan>& plans,int city=-1){
        for(const auto& p:plans){
            if(city>=0&&p.city!=city)continue;
            if(p.travel>=0){++travel;continue;}
            ++counts[p.project];
            if(p.project!=NoWork)++paid;
        }
    }
    int credits()const{return 8*paid;}
    string orders()const{
        return num(paid)+(paid==1?" build":" builds")+"   /   "+num(counts[NoWork])+
               (counts[NoWork]==1?" assist":" assists")+"   /   "+num(travel)+" en route";
    }
};
static constexpr const char* autoHelp="All cities at turn end. Builds cost 8 credits. Travel and assists are free. Held crews wait.";
void Client::reviewMoves(){
    int count[Units]{},total=0;
    for(const auto& t:w.tiles)if(t.side()==w.active)
        for(int k=0;k<Units;++k){int n=readyCount(t,k);count[k]+=n;total+=n;}
    const auto& plans=worksForecast;
    const bool selected=w.inside(selection)&&w.tiles[selection].side()==w.active;
    int n=selected&&detachment>=0?readyCount(w.tiles[selection],detachment):0;
    // Keep the selected figures clear even when the camera is against the southern edge.
    const float y=selected&&center(cam,selection).y>620?0.f:742.f;
    box({0,0,1440,80},ink,.62f);box({0,817,1440,83},ink,.62f);
    if(!hidden)box({1098,80,342,737},ink,.56f);
    box({0,y,1440,158},bg);box({0,y,1440,3},mint);line(18,y+79,1422,y+79);
    if(n){
        drawFigure(rt,detachment,w.active,52,y+41,50,time);
        text(94,y+29,299,num(n)+" "+(n==1?singleNames[detachment]:unitNames[detachment])+"   /   Hex "+num(w.hexNumber(selection)),21,paper,2);
        text(94,y+56,299,num(total)+(total==1?" unit awaiting orders":" units awaiting orders"),16,mint,1);
        button({394,y+17,105,48},"Hold    S",[&]{toggleHold();},0,"Skip this group for one turn. Manual moves remain available.");
        button({508,y+17,111,48},"Fortify    K",detachment<Worker?Fn([&]{toggleFortify();}):Fn{},0,
               detachment<Worker?"Defend this hex and skip future reminders until released or moved.":"Only military units can fortify.");
        button({628,y+17,143,48},"Explore    X",detachment<Worker?Fn([&]{autoExplore();}):Fn{},0,
               "Send this group to explore until blocked, stopped or given a new order.");
        button({780,y+17,108,48},"Next   Tab",[&]{nextUnit(-1);});
    }else{
        text(23,y+30,840,total?"Choose a group below":"All groups accounted for",23,paper,2);
        text(23,y+56,840,plans.empty()?"End the turn or return to the map.":"Review automatic worker orders before confirming. Return to the map to change them.",16,muted);
    }
    button({899,y+17,111,48},"Map    Esc",[&]{panel=None;},n?1:0);
    int issues=cityAttention(w);
    button({1018,y+17,116,48},issues?"Cities "+num(issues)+"   C":"Cities    C",[&]{show(Cities);},issues?1:0,
           "Review cities that need attention before ending this turn.",15);
    int guards=guardReady(false);
    button({832,y+91,141,55},"Guard "+num(guards)+"    G",guards?Fn([&]{guardReady(true);}):Fn{},0,
           "Fortify all fully ready military groups. Civilians, explorers and groups with other orders keep their plans.",16);
    button({1145,y+17,277,48},"End turn    Enter",[&]{endTurn();},n?0:1,
           "Leave remaining groups in place and carry out automatic worker orders.");
    std::vector<int> readyKinds;
    for(int k=0;k<Units;++k)if(count[k])readyKinds.push_back(k);
    int pages=max(1,(int(readyKinds.size())+5)/6);
    reviewTypes=clamp(reviewTypes,0,pages-1);
    for(int idx=0;idx<6&&reviewTypes*6+idx<int(readyKinds.size());++idx){
        int k=readyKinds[reviewTypes*6+idx];
        float x=18+116.f*idx;
        Rect area{x,y+91,108,55};
        box(area,area.has(mouse)?slate:navy);border(area,n&&k==detachment?mint:ed);
        text(x+7,y+107,96,keyHint(k)+shortName(k),14,paper,1);
        text(x+7,y+130,96,num(count[k])+" ready",14,mint);
        hits.push_back({area,[=]{nextUnit(k);},string(unitNames[k])+"   /   Visit the next ready group."});
    }
    if(pages>1)button({716,y+91,104,55},num(reviewTypes+1)+" / "+num(pages)+"   >",[=]{reviewTypes=(reviewTypes+1)%pages;},0,"More groups with moves left.");
    if(!total)text(23,y+119,686,"All land orders settled",18,mint,1);
    ReadyForces forces(w);
    if(forces.planes||forces.ships){
        float edge=y==0?158.f:y-48;
        box({981,edge,459,48},bg);
        button({991,edge+4,209,39},num(forces.ships)+" boats ready    F3",forces.ships?Fn([&]{nextShip();}):Fn{},0,"Find a ship that can sail or fire.",15);
        button({1211,edge+4,211,39},num(forces.planes)+" flights ready    F4",forces.planes?Fn([&]{nextAirbase();}):Fn{},0,"Find a base with available sorties.",15);
    }
    if(plans.empty()){
        text(990,y+107,420,"No automatic worker orders",16,muted,1);
        text(990,y+131,420,"Unspent moves expire at the end of this turn.",15,muted);
    }else{
        WorkerSummary summary(plans);
        text(990,y+107,304,"Workers at turn end    /    "+num(summary.credits())+" credits",16,gold,1);
        text(990,y+131,304,summary.orders(),14,paper);
        hits.push_back({{990,y+92,304,53},nullptr,autoHelp});
        int city=plans.front().city;
        button({1300,y+96,122,45},"Local works",[=]{focus(city);show(Works);},2,
               "Review worker orders at "+cityName(w.tiles[city])+" before ending the turn.",15);
    }
}
Action Client::mapAction(int to,bool shift,bool ctrl)const{
    auto& t=w.tiles[to];
    if(detachment==Settler)return MoveSettler;
    if(detachment==Worker)return shift?Pave:MoveWorker;
    if(t.side()==w.active||t.openLand())return shift?MarchOne:ctrl?MarchReserve:March;
    return shift?AssaultOne:ctrl?AssaultReserve:Assault;
}
// A distant order takes one leg. Never trespass, buy land or silently
// merge the moving column into a garrison at an intermediate stop.
int Client::marchStop(int to,const Routes& reach,bool paving)const{
    auto& targetTile=w.tiles[to];
    if(reach.previous[to]||(targetTile.side()!=w.active&&!targetTile.openLand()))return to;
    auto& source=w.tiles[selection];
    if(!paving&&source.has(Harbor)&&w.tiles[to].has(Harbor)&&w.civ[w.active].knows(Sailing))return to;
    auto path=marchPath(w,selection,to,N,detachment>=Worker);
    for(auto it=path.rbegin();it!=path.rend();++it){
        auto& t=w.tiles[*it];
        if(*it!=selection&&reach.previous[*it]&&(detachment>=Worker?(t.side()==w.active||t.openLand())&&troops(t,detachment)<6:
            !t.army&&(t.owner==w.active||t.openLand())))
            return *it;
    }
    return to;
}
void Client::beginGather(){
    if(!w.inside(selection)||w.tiles[selection].side()!=w.active){toast("Select a friendly destination first.");return;}
    if(w.tiles[selection].army>=armyLimit(w,w.active)){toast("Army full. Choose a destination below "+num(armyLimit(w,w.active))+" troops.");return;}
    if(detachment>=Worker)detachment=-1;
    wheelTarget=0;target=-1;message.clear();gathering=true;
}
Gathering Client::gatherArea(bool commit){
    std::vector<int> candidates;
    if(commit||drag==4){
        if(std::hypot(mouse.x-down.x,mouse.y-down.y)<=5)candidates.push_back(pick(cam,mouse.x,mouse.y));
        else{
            Rect view{0,80,hidden?1440.f:1098.f,737};
            Rect area{min(down.x,mouse.x),min(down.y,mouse.y),fabsf(mouse.x-down.x),fabsf(mouse.y-down.y)};
            for(int i=0;i<N;++i){
                if(!w.inside(i)||w.tiles[i].side()!=w.active||!w.tiles[i].army)continue;
                Pt p=center(cam,i);
                if(view.has(p)&&area.has(p))candidates.push_back(i);
            }
        }
    }
    return gather(w,selection,candidates,detachment,commit);
}
void Client::drawGather(const Gathering& group){
    Pt end=center(cam,selection);
    auto& dest=w.tiles[selection];
    string kind=detachment<0?"All troops":unitNames[detachment];
    routeHint="Gather    /    "+kind+"    /    "+num(dest.army)+" + "+num(group.moved)+" = "+num(group.stack.army)
             +" troops    /    "+num(group.exposed)+" exposed    /    "+num(group.skipped)+" skipped";
    if(drag==4){
        Rect area{min(down.x,mouse.x),min(down.y,mouse.y),fabsf(mouse.x-down.x),fabsf(mouse.y-down.y)};
        box(area,mint,.13f);border(area,bg,4);border(area,mint,2);
        for(int i:group.sources){
            auto p=center(cam,i);
            dot(p.x,p.y,cam.r*.69f,bg,4);
            dot(p.x,p.y,cam.r*.69f,mint,2);
        }
    }
    dot(end.x,end.y,cam.r*.78f,bg,5);dot(end.x,end.y,cam.r*.78f,gold,3);
    float x=clamp(end.x-71,4.f,hidden?1294.f:952.f),y=clamp(end.y-cam.r*.82f-35,84.f,778.f);
    box({x,y,142,32},gold);
    text(x,y+16,142,"Gather here   "+num(group.stack.army),15,ink,1,1);
}
void Client::gatherPanel(const Gathering& group){
    auto& dest=w.tiles[selection];
    box({1098,81,342,736},navy);line(1098,80,1098,817);
    text(1124,120,288,"GATHER    /    UNIT MOVES",15,gold,1);
    text(1124,166,288,detachment<0?"All troops":unitNames[detachment],30,paper,2);
    text(1124,208,288,"Drag over friendly soldiers. Release to bring them to the gold circle.",17,paper,0,0,81);
    box({1124,309,290,137},bg);
    text(1140,336,258,hasGeneral(w,group.stack)?"GENERAL    /    +1 ATK +1 DEF":"COMBINED TROOPS",14,muted,1);
    text(1140,375,258,num(dest.army)+" + "+num(group.moved)+" = "+num(group.stack.army),29,mint,2);
    text(1140,419,258,"Field attack    "+num(fieldAttack(w,dest))+"  to  "+num(fieldAttack(w,group.stack)),17,paper,1);
    text(1124,495,288,num(group.exposed)+" tiles left unguarded",19,group.exposed?gold:paper,1);
    text(1124,531,288,num(group.skipped)+" groups out of reach or full",16,muted);
    line(1124,569,1414,569);
    text(1124,599,288,"Workers stay. You keep your land, but rivals can take exposed tiles without a fight.",16,paper,0,0,91);
    text(1124,700,288,"Nearest troops join first, up to "+num(armyLimit(w,w.active))+". For a safer rally, cancel and press A to leave a guard at each source.",16,muted,0,0,101);
}
void Client::finishGather(){
    gathering=false;
    auto result=gatherArea(true);
    if(!result.moved){toast("No matching troops with moves left could reach this tile.");return;}
    toast("Gathered "+num(result.moved)+"    /    "+num(result.stack.army)+" troops    /    "+num(result.exposed)+
          " exposed    /    "+num(result.skipped)+" skipped");
    if(w.winner>=0){enter();saveTurn();}
}
void Client::mapOrders(int hovered){
    if(!w.inside(selection)||w.tiles[selection].side()!=w.active)return;
    auto& origin=w.tiles[selection];
    if(!deployable(origin,detachment)){
        if(detachment==Worker?origin.workers:detachment<0?origin.army:troops(origin,detachment))
            routeHint="Already moved    /    Tab finds the next ready group";
        return;
    }
    bool worker=detachment>=Worker;
    bool shift=!testing&&(GetKeyState(VK_SHIFT)&0x8000),ctrl=!testing&&(GetKeyState(VK_CONTROL)&0x8000);
    int range=moveRange(w,selection,detachment,mapAction(selection,shift,ctrl));
    Routes reach(w,selection,range,worker);
    auto ring=[&](Pt p,float radius,Color color,float alpha,float thickness){
        for(int k=0;k<6;++k){
            float a=k*pi/3,b=(k+1)*pi/3;
            line(p.x+radius*sinf(a),p.y-radius*cosf(a),p.x+radius*sinf(b),p.y-radius*cosf(b),color,thickness,alpha);
        }
    };
    for(int i=0;i<N;++i){
        if(i==selection||!visible(w,w.active,i)||w.tiles[i].terrain==6||((overview||detachment<0)&&i!=hovered))continue;
        Pt p=center(cam,i);if(p.x< -cam.r||p.x>1440+cam.r||p.y< -cam.r||p.y>900+cam.r)continue;
        int end=i==hovered?marchStop(i,reach,detachment==Worker&&shift):i;
        auto request=mapAction(end,shift,ctrl),a=baseOrder(request);
        auto why=check(w,request,selection,end,detachment,&reach);
        if(!why.empty()){
            if(i==hovered)routeHint=why;
            continue;
        }
        Color color=a==Assault?red:a==Pave?gold:w.tiles[end].owner<0?paper:mint;
        ring(p,cam.r*.89f,color,hovered==i?1.f:.75f,hovered==i?3.f:1.6f);
        if(i!=hovered)continue;
        auto path=reach.path(end);
        bool port=path.empty();
        if(port)path={selection,end};
        Pt start=center(cam,selection);
        for(size_t k=1;k<path.size();++k){
            Pt next=center(cam,path[k]);
            auto segment=[&](float a,float b){
                line(a,start.y,b,next.y,bg,6,.8f);
                line(a,start.y,b,next.y,color,2.5f);
            };
            float x=adjacentX(w,cam.r,start.x,next.x);
            segment(start.x,x);
            if(x!=next.x)segment(start.x+next.x-x,next.x);
            dot(next.x,next.y,k+1==path.size()?5.f:3.f,color);
            start=next;
        }
        if(end!=i)ring(start,cam.r*.78f,gold,1.f,3);
        auto& dest=w.tiles[end];
        if(a==Pave)routeHint="Pave    /    "+num(roadPrice(w,path))+" credits";
        else if(worker)routeHint=detachment==Settler?"Move settler":"Move worker";
        else if(a==Assault&&wallHolds(dest))routeHint="Siege    /    Break 1 of "+num(wallLayers(dest))+" layers    /    Troops stay here";
        else{
            int sent=sentCount(origin,detachment,request);
            sent=min(sent,armyLimit(w,w.active)-(a==March?dest.army:0));
            routeHint=a==Assault?(dest.army?"Review attack":"Review occupation"):dest.owner<0?"Neutral    /    No claim":"March";
            if(a==Assault&&!dest.army&&(dest.workers||dest.settlers)&&dest.side()>=0)
                routeHint="Capture "+civilianNames(dest)+(w.links[w.active][dest.side()].war?"    /    No battle":"    /    Declares war");
            if(a==March&&dest.army){
                auto stack=reinforcement(w,selection,end,detachment,request);
                routeHint="Merge    "+num(dest.army)+" + "+num(sent)+" = "+num(stack.army)+" troops    /    Attack  "+num(fieldAttack(w,dest))+" to "+num(fieldAttack(w,stack));
            }else routeHint+="    /    "+num(sent)+" moving";
            if(sent==origin.army&&origin.owner==w.active)routeHint+=origin.pop?"    /    Leaves city exposed":"    /    Leaves tile exposed";
        }
        for(int at:path)if(at!=end&&w.tiles[at].owner>=0&&!w.ally(w.active,w.tiles[at].owner)){
            routeHint=string(w.links[w.active][w.tiles[at].owner].open?"Open borders":"War passage")+"    /    "+routeHint;
            break;
        }
        if(end!=i)routeHint+="    /    Continue next turn";
        else if(port)routeHint+="    /    Port transfer";
        else routeHint+="    /    "+num(reach.cost[end]/2)+(reach.cost[end]%2?".5":"")+" of "+num(range)+" steps";
    }
}
static string graduateHint(const Tile& t,int k){
    if(k<0||k>=Worker||!t.graduates[k])return "";
    int n=t.graduates[k];
    return num(n)+(n==1?" graduate":" graduates")+" (+1 ATK, +1 DEF each). ";
}
// Use roster order for filtering. Stable number keys on the map are independent of these pages.
enum TrainingGroup { Available,AllTypes,FrontLine,FireSupport,Recon,Auxiliary,TrainingGroups };
static constexpr const char* filters[]={"Can train","All units","Front line","Fire support","Recon","Support"};
static int roleOf(int k){
    if(k==Ranger||k==Gun||k==Rocket||k==AntiTank||k==Flak)return FireSupport;
    if(k==Scout||k==Car||k==Radar)return Recon;
    if(k==Engineer||k==Supply||k>=Worker)return Auxiliary;
    return FrontLine;
}
static constexpr const char* counters[]={
    "Archers in cover","Screen the archers","Scouts or cavalry","Anti-tank guns",
    "Scouts or cavalry","Volley from range","Braced spearmen","A second volley",
    "Remove the escort","Hold landing sites","Deny the crossing","Bombard first",
    "Unarmored infantry","A second sortie","Guard the road","Raid the route",
    "Guard drop sites","Close inside four hexes","Raid the radar","Anti-tank guns"
};
static_assert(std::size(counters)==Worker);
std::vector<int> Client::trainingChoices()const{
    const int filter=trainingFilter[selection];
    std::vector<int> kinds;
    for(int k:{Worker,Infantry,Scout,Ranger,Gun,Tank,Settler,Spear,Cavalry,ShieldGuard,Ram,Marine,Engineer,Rifle,AntiTank,Flak,Car,Supply,Airborne,Rocket,Radar,Walker}){
        if(filter==Available){
            const auto reason=queueCheck(w,selection,training[k]);
            if(!reason.empty()&&reason!="Queue full")continue;
        }else if(filter!=AllTypes&&filter!=roleOf(k))continue;
        kinds.push_back(k);
    }
    return kinds;
}
void Client::trainPanel(){
    const auto& town=w.tiles[selection];int s=w.active;
    const int rate=output(w,selection).work,bonus=town.has(WarCollege)?1:0;
    const auto kinds=trainingChoices();
    const int pages=max(1,(int(kinds.size())+7)/8);
    trainingPage=clamp(trainingPage,0,pages-1);
    text(229,184,720,cityName(town)+"   /   "+num(rate)+" work per turn   /   "+num(town.army)+" of "+num(armyLimit(w,s))+" troops"+(bonus?"    /    Academy +1 ATK and DEF":""),14,bonus?mint:muted);
    for(int f=0;f<TrainingGroups;++f)button({229+128.f*f,211,121,38},filters[f],[=]{
        trainingFilter[selection]=static_cast<unsigned char>(f);trainingPage=0;
    },trainingFilter[selection]==f?2:0,"Tab changes filters. Number keys add a batch from this page.",15);
    button({1000,211,53,38},"<",trainingPage?Fn([&]{flipProduction(-1);}):Fn{},0,"Page Up");
    text(1056,230,96,num(trainingPage+1)+" / "+num(pages),16,muted,3,1);
    button({1157,211,53,38},">",trainingPage+1<pages?Fn([&]{flipProduction(1);}):Fn{},0,"Page Down");
    if(kinds.empty())text(230,392,980,town.damage?"Repair this city to resume training. Choose All units to browse.":"Nothing can train here. Choose All units to see the requirements.",19,gold,1,1);
    if(trainingFilter[selection]==Available&&!kinds.empty()&&kinds.size()<Units&&int(kinds.size())%8&&trainingPage==pages-1){
        int next=int(kinds.size())%8;
        Rect locked{229+499.f*(next%2),260+100.f*(next/2),482,93};
        box(locked,locked.has(mouse)?slate:bg);border(locked,ed);
        text(locked.x+21,locked.y+23,442,"View "+num(Units-int(kinds.size()))+" more unit types    >",17,mint,1);
        string prompt=!town.has(Barracks)?"Build Barracks to train spearmen. Press B to build.":
            !town.has(Garrison)?"Upgrade Barracks to a Garrison to train siege units.":"See all research and building requirements.";
        text(locked.x+21,locked.y+44,442,prompt,15,paper,0,0,44);
        hits.push_back({locked,[&]{trainingFilter[selection]=AllTypes;trainingPage=0;},"Browse the complete land roster."});
    }
    for(int slot=0;slot<8&&slot+8*trainingPage<int(kinds.size());++slot){
        const int k=kinds[slot+8*trainingPage],p=training[k];
        const auto& item=projects[p];
        float x=229+499.f*(slot%2),y=260+100.f*(slot/2);
        Rect card{x,y,482,93};
        auto why=queueCheck(w,selection,p);
        bool active=town.project==p,able=why.empty();
        int n=batch(w,s,k),eta=max(1,(item.cost+rate-1)/max(1,rate));
        box(card,!able?0x14222a:active?0x154940:card.has(mouse)?slate:navy);
        box({x,y,4,card.h},active?mint:able?gold:ed);
        drawFigure(rt,k,s,x+48,y+49,59,time);
        if(!able)box({x+4,y,88,card.h},0x14222a,.55f);
        text(x+11,y+12,20,num(slot+1),13,muted,3);
        text(x+93,y+19,220,(n>1?num(n)+" × ":"")+(n==1?string(singleNames[k]):string(unitNames[k])),18,able?paper:muted,1);
        text(x+304,y+19,165,num(item.cost)+" work"+(rate?"   /   "+num(eta)+(eta==1?" turn":" turns"):"   /   Stalled"),15,able?gold:muted,1,2);
        text(x+93,y+45,378,k==Worker?"Move once and build or assist three times.":k==Settler?"Found a city on owned land, 3 hexes from others.":item.effect,15,muted);
        string info=k<Worker?num(unitAttack[k]+bonus)+" ATK   "+num(unitDefense[k]+bonus)+" DEF   /   "+num(supplyCost(k)*n)+" supply":"Civilian";
        if(able)text(x+93,y+72,378,info,15,mint,1);
        else{
            lockMark(*this,x+100,y+72);
            text(x+114,y+72,356,why,15,muted,1);
        }
        if(able&&k<Worker&&town.army+n>armyLimit(w,s))why="Make room before deployment.";
        string tip=k<Worker?string(skillHelp[k])+" Counter — "+counters[k]+".":item.effect;
        if(!why.empty())tip=why+"   "+tip;
        hits.push_back({card,able?Fn([=]{addProject(p);}):Fn{},tip});
    }
}
void Client::roster(){
    const int s=w.active;
    std::vector<int> sites,kinds;
    int total[Projects]{};
    for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];
        if(t.ship==s)++total[t.vessel];
        if(t.ship==s||(t.owner==s&&t.pop))
            for(int p:airOrders)total[p]+=planeCount(t,p);
        if(t.side()!=s)continue;
        for(int k=0;k<Units;++k)total[k]+=troops(t,k);
        if(t.workers||t.settlers||t.army)sites.push_back(i);
    }
    for(int k=0;k<Projects;++k)if(total[k])kinds.push_back(k);
    int pages=max(1,(int(kinds.size())+6)/7);
    rosterTypes=clamp(rosterTypes,0,pages-1);
    button({755,131,56,42},"<",rosterTypes?Fn([&]{--rosterTypes;}):Fn{},0,"Previous types   /   Page Up");
    text(817,152,180,"Types "+num(rosterTypes+1)+" / "+num(pages),16,paper,1,1);
    button({1001,131,56,42},">",rosterTypes+1<pages?Fn([&]{++rosterTypes;}):Fn{},0,"Next types   /   Page Down");
    for(int id=0;id<7&&rosterTypes*7+id<int(kinds.size());++id){
        int k=kinds[7*rosterTypes+id];
        float x=230+id*141.f;
        Rect card{x,225,133,102};
        box(card,card.has(mouse)?slate:navy);
        if(k<Units)drawFigure(rt,k,s,x+34,262,49,time);
        else drawService(rt,k,s,x+34,262,28);
        text(x+66,263,64,num(total[k]),20,paper,1);
        text(x,303,133,shortName(k),15,mint,1,1);
        hits.push_back({card,[=]{
            for(int n=1;n<=N;++n){
                int i=(selection+n)%N;const auto& tile=w.tiles[i];
                if((tile.ship>=0?tile.ship:tile.side())!=s||!localCount(tile,k))continue;
                panel=None;cam.r=max(cam.r,105.f);focus(i);
                if(k<Units)selectKind(k);
                else if(isAir(k)){show(Operations);switchOperations(1);}
                break;
            }
        },(k<Units?string(unitNames[k]):string(projects[k].name))+"   /   Find the next group, including guards."});
    }
    text(230,363,979,"Land forces    /    Ready and total. X marks exploring groups, K marks fortified groups. Click a figure to select it.",16,muted);
    const int perPage=6,lastPage=max(0,(int(sites.size())-1)/perPage);
    rosterPage=clamp(rosterPage,0,lastPage);
    for(int row=0;row<perPage&&row+rosterPage*perPage<int(sites.size());++row){
        int i=sites[row+rosterPage*perPage];auto& t=w.tiles[i];
        float y=391+50.f*row;Rect r{230,y,979,45};
        box(r,r.has(mouse)?slate:navy);
        text(247,y+22,215,(t.pop?cityName(t):string(terrainNames[t.terrain]))+"   /   "+num(w.hexNumber(i)),17,paper,1);
        hits.push_back({r,[=]{
            focus(i);panel=None;
            if(!w.tiles[i].army)detachment=w.tiles[i].workers?Worker:Settler;
        },"Jump to this hex."});
        if(t.army&&choicesLeft(t)>0){
            button({1129,y+5,74,35},"Train",[=]{focus(i);show(Promotions);},1,"Choose a veteran trait.",14);
        }else text(1135,y+22,68,"Visit  >",15,gold,1);
        auto groups=groupsHere(t);
        int col=0;
        for(int k:groups){
            int n=troops(t,k);
            float x=467.f+col++*94;
            if(col==7&&groups.size()>7){
                button({x,y+4,91,37},"+"+num(int(groups.size())-6)+" more",[=]{focus(i);selectKind(k);panel=None;},2,
                    "Open this formation and cycle the rest of its groups with the page button.",14);
                break;
            }
            Rect group{x,y,92,45};
            if(group.has(mouse))border(group,mint);
            drawFigure(rt,k,s,x+20,y+22,31,time);
            bool scouting=(t.exploring&(1<<k))!=0;
            string status=scouting?"X  ":(t.fortified&(1<<k))?"K  ":"";
            text(x+40,y+22,51,status.empty()?num(readyCount(t,k))+"/"+num(n):status+num(n),15,scouting?gold:readyCount(t,k)?mint:muted,1);
            hits.push_back({group,[=]{cam.r=max(cam.r,105.f);focus(i);selectKind(k);panel=None;},
                            graduateHint(t,k)+unitNames[k]+(scouting?" exploring. Press X to stop.":(t.fortified&(1<<k))?" fortified. Press K to release.":" on this hex.")});
        }
    }
    button({230,712,143,46},"Previous",rosterPage?Fn([&]{--rosterPage;}):Fn{});
    text(390,735,178,num(rosterPage+1)+" / "+num(lastPage+1),17,muted,3,1);
    button({579,712,143,46},"Next",rosterPage<lastPage?Fn([&]{++rosterPage;}):Fn{});
    text(741,735,464,"Tab   Next ready group       /       W   Ready worker",16,gold,1,2);
}
void Client::inspector(){
    int i=selection,s=w.active;
    if(!w.inside(i))return;
    auto& t=w.tiles[i];constexpr float l=1120;
    bool current=visible(w,s,i),owned=t.side()==s;
    auto label=current&&t.owner>=0?nations[t.owner]:current?(t.camp>=0?"Neutral camp":t.pop||t.army?"Independent":"Unclaimed"):"Unobserved";
    text(l,106,176,string(label)+"    /    "+num(w.hexNumber(i)),14,current&&t.owner>=0?colors[t.owner]:muted,1);
    button({1306,91,108,33},cam.r>=290?"Return  Z":"Inspect  Z",[&]{detail();},0,"Center and zoom into this tile.",14);
    if(isAir(aim)){
        text(l,146,294,t.ship<0?cityName(t):"Flight deck",23,paper,2);
        text(l,184,294,"AIR MISSION",14,gold,1);
        drawService(rt,aim,s,l+147,327,133);
        text(l,476,294,projects[aim].name,22,colors[s],2);
        text(l,512,294,"Range "+num(flightRange(t,aim))+"   /   "+num(readyFlights(t,aim))+" ready",16,mint,1);
        text(l,543,294,operationHelp(aim),17,paper,0,0,142);
        text(l,707,294,"Select a target on the map.",16,muted,1);
        button({l,747,294,44},"Change aircraft    F4",[&]{aim=-1;show(Operations);},2);
        return;
    }
    const int tier=current?wallTier(t):0;
    text(l,136,tier?166.f:294.f,current&&t.pop?cityName(t):terrainNames[t.terrain],25,paper,2);
    if(tier){
        string labelText=t.wallHit?"Siege ":tier==3?"Citadel ":tier==2?"Bastion ":"Walls ";
        text(l+166,137,127,labelText+num(wallLayers(t))+"/"+num(tier),16,t.wallHit?red:wallLayers(t)?mint:gold,1,2);
        hits.push_back({{l+166,124,127,28},nullptr,t.wallHit?"Walls held. Send troops before ending your turn.":
            wallLayers(t)?"Each intact layer stops an assault for one turn. One layer repairs after a quiet turn.":"Breached. The next attack reaches the defenders."});
    }
    string tag=current&&t.pop?terrainNames[t.terrain]:"";
    if(originalCapital(w,i))tag+=tag.empty()?"Original capital":" / Original capital";
    if(current&&t.pop&&t.has(Shelter))tag+=t.has(WeatherNet)?" / Protected":" / Shelter";
    if(t.resource&&(current||!w.uncharted))tag+=(tag.empty()?"":" / ")+string(resourceNames[t.resource]);
    if(current&&t.resource==3&&(!t.disaster||t.pop))tag+=t.owner<0?" (+1 culture if owned)":" (+1 culture)";
    if(current&&t.resource==DuneGold)tag+=" ("+num(42-t.mined)+" left)";
    if(current&&owned&&t.cultural)tag="Influence"+(tag.empty()?string():" / "+tag);
    if(current&&t.raid)tag+=" / Raided";
    if(current&&t.disaster)tag+=" / Crisis "+num(t.disaster);
    else if(current&&t.improvement)tag+=" / "+string(workNames[t.improvement])+(t.paved?" + road":"");
    else if(current&&(t.resource==2||t.resource==4))tag+=" / "+num(42-t.mined)+" left";
    if(tag.find(" / ")==0)tag.erase(0,3);
    if(!tag.empty())text(l,161,296,tag,14,t.disaster&&current?red:muted);
    if(current){
        float by=tag.empty()?172.f:183.f;
        text(l,by,296,mapBenefit(w,i),15,mint,1);
        const char* hint=t.resource==3?"The owner earns 1 culture per turn toward Influence. Claim the tile with L or I. Visiting alone gives no reward.":
            t.terrain==1||t.terrain==2?"Rough terrain. Each archer adds 2 power and each tank loses 3 on both sides of a battle here.":
            t.terrain==0||t.terrain==4?"Station a soldier or worker on owned fields for one extra yield per turn. Cities and crises do not qualify.":
            t.resource==DuneGold?"Gold gives 2 credits per turn. A mine adds 3 credits and 2 ore. After 42 productive turns only the ore remains.":
            t.resource==DuneOasis?"An oasis gives its assigned city 2 food per turn. A farm adds another 2 food.":
            t.terrain==3?"Attack from dunes for +2 power. Writing unlocks trading posts and Electricity unlocks solar farms here.":
            t.terrain==5?"Natural cover rises from +1 to +3 when troops fortify. K also adds the usual +2 defense.":
            "A shore worker can build a fishery on owned water.";
        hits.push_back({{l,by-10,294,21},nullptr,hint});
    }
    if(current&&t.mine>=0)text(l,206,294,string(w.met(s,t.mine)?nations[t.mine]:"Unidentified")+" naval mine",14,red,1);
    if(current&&t.ship>=0&&shipVisible(w,s,i)){
        text(l,235,294,projects[t.vessel].name,24,colors[t.ship],2);
        text(l,271,294,string(nations[t.ship])+"  /  "+num(t.hull)+" of "+num(hullMax(t.vessel))+" hull  /  "+num(shipSpeed(t.vessel))+" steps",16,paper,1);
        text(l,295,294,projects[t.vessel].effect,16,muted,0,0,60);
        if(t.ship==s){
            bool unarmed=t.vessel==Transport||t.vessel==Carrier||t.vessel==Tender||t.vessel==Minelayer;
            text(l,353,294,!canSail(t)?"Movement spent this turn.":unarmed?"Right-click water to sail.":"Right-click to sail or attack.",16,!canSail(t)?muted:mint,1);
            text(l,378,294,fleetHint(t),17,paper,1,0,64);
            if(t.vessel==Transport){
                string cargo;
                for(int k=0;k<Worker;++k)if(t.cargo[k]){
                    if(!cargo.empty())cargo+="  /  ";
                    cargo+=num(t.cargo[k])+" "+(t.cargo[k]==1?string(singleNames[k]):shortName(k));
                }
                text(l,439,294,cargo.empty()?"Marines board first. Up to three troops.":cargo,15,gold,1,0,48);
            }
            if(t.vessel==Carrier){
                text(l,451,294,num(t.deckFighters)+(t.deckFighters==1?" fighter":" fighters")+"   /   "+num(t.deckTorpedoes)+(t.deckTorpedoes==1?" torpedo bomber":" torpedo bombers"),15,gold,1);
                button({l,539,294,44},"Deck sorties   F4",[&]{show(Operations);},readySorties(t)?2:0);
            }
            if(shipAction(t.vessel))
                button({l,486,294,44},"Special order   Q",canSail(t)?Fn([&]{doSpecial();}):Fn{},canSail(t)?1:0,fleetHint(t));
            button({l,600,294,44},"Next ship    F3",[&]{nextShip();},2);
        }
        bool fishery=false;
        if(t.owner==s&&!t.improvement){
            for(int n:w.nearTiles(i))if(check(w,Improve,n,Fishery,i).empty()){
                fishery=true;
                button({l,651,294,44},"Build fishery    /    8 credits",[=]{auto err=act(w,Improve,n,Fishery,i);toast(err.empty()?w.log[s].front():err);});break;
            }
        }
        drawService(rt,t.vessel,t.ship,l+147,fishery?755.f:741.f,fishery?69.f:107.f,t.deckFighters+t.deckTorpedoes);
        return;
    }
    if(current&&t.terrain==6){
        int city=t.owner==s?t.district:closestCity(w,i,s);
        text(l,245,294,owned?"Coastal waters":t.owner<0?"Open water":"Foreign waters",22,paper,2);
        if(t.owner>=0&&!owned){text(l,302,294,"These waters belong to another nation.",17,muted,0,0,75);return;}
        if(city>=0)text(l,282,294,(owned?"Supplies ":"Would supply ")+cityName(w.tiles[city]),17,mint,1);
        text(l,326,294,t.improvement==Fishery?"Your fishery adds 2 food each turn.":owned?
            "A fishery adds 2 food per turn. Auto sends workers to shore. To send one yourself, select a worker and right-click this water.":
            "Claim coastal water to build a fishery from shore. It costs 8 credits and adds 2 food per turn.",17,paper,0,0,132);
        if(!owned){
            action({l,469,294,45},"Buy water    L   /   12 credits",BuyLand,i,0,1);
            action({l,525,294,45},"Influence    I   /   10 culture",InfluenceLand,i);
        }else if(!t.improvement){
            int shore=-1;
            for(int n:w.nearTiles(i))if(w.tiles[n].side()==s&&w.tiles[n].workers&&(shore<0||buildsLeft(w.tiles[n])))shore=n;
            string why=t.disaster?"Wait for calmer water.":shore<0?"Needs a worker on the adjacent shore.":check(w,Improve,shore,Fishery,i);
            button({l,469,294,45},"Build fishery    /   8 credits",why.empty()?Fn([=]{
                auto error=act(w,Improve,shore,Fishery,i);
                toast(error.empty()?w.log[s].front():error);
            }):Fn{},1,why);
            if(!why.empty())text(l,533,294,why,16,gold,0,0,73);
        }
        if(owned){
            bool enabled=allWorkersAuto(w,s);
            button({l,606,294,44},enabled?"All cities on    O":"Auto all cities    O",[&]{toggleAuto();},enabled?2:0,autoHelp);
        }
        text(l,669,294,"Fisheries need no research. Navigation unlocks ports in coastal cities.",16,muted,0,0,72);
        button({l,745,294,44},"Research    R",[&]{show(Study);});
        return;
    }
    if(current&&!t.army&&(t.owner>=0||t.pop)&&!t.workers&&!t.settlers){
        box({l,212,294,136},navy);box({l,212,3,136},gold);
        text(l+16,237,260,wallHolds(t)?"Walls only   /   No troops":"Exposed   /   No troops",18,gold,1);
        text(l+16,263,262,wallHolds(t)?(owned?"Send troops or use Rally before the last layer falls.":"Break the walls before occupying this city."):
            owned?"Send troops here or use Rally. An enemy can occupy this tile without a fight.":"An army can take this tile without a battle if treaties allow it.",16,paper,0,0,82);
    }
    if(current&&(t.army||t.workers||t.settlers)){
        const auto present=groupsHere(t);
        string strength=num(t.army)+"/"+num(armyLimit(w,t.side()))+"    "+num(fieldAttack(w,t))+" ATK   "+num(positionDefense(w,t))+" DEF";
        text(l,215,194,t.army?strength:wallHolds(t)?"Walls only   /   No troops":"Exposed   /   No troops",14,t.army?paper:gold,1);
        if(owned&&t.army){
            bool earned=choicesLeft(t)>0;
            Rect badge{1342,305,72,60};
            box(badge,earned?gold:badge.has(mouse)?slate:bg);
            text(1342,323,72,hasGeneral(w,t)?"General":"Rank "+num(t.veteran),14,earned?ink:gold,1,1);
            text(1342,351,72,earned?"Pick  E":"Traits  E",13,earned?ink:paper,1,1);
            hits.push_back({badge,[&]{show(Promotions);},earned?"Choose a veteran trait for this army.":"E shows training, bonuses and milestones through rank 10."});
        }
        if(t.army){
            const bool home=homePride(t)!=0;
            if(home&&present.size()<=7)text(l+179,215,61,"Home +1",13,mint,1,2);
            string note=home?"Home pride adds 1 ATK and 1 DEF to the formation here. ":"Neutral camps have no home bonus. ";
            note+=t.army>armyLimit(w,t.side())?"Only one formation can fight at once.":"ATK from here, DEF with local cover. Terrain and troop matchups affect final odds.";
            hits.push_back({{l,198,249,35},nullptr,note});
        }
        if(owned)button({1371,199,43,32},"All 0",[&]{selectKind(-1);},detachment<0?2:0,"Send ready soldiers. Ctrl + right-click keeps one guard. Workers stay.",13);
        const int pages=max(1,(int(present.size())+6)/7);
        groupPage=clamp(groupPage,0,pages-1);
        if(pages>1)button({l+193,199,55,32},num(groupPage+1)+"/"+num(pages)+" >",[=]{groupPage=(groupPage+1)%pages;},0,"More groups. Use [ and ] to cycle this tile.",14);
        for(int col=0;col<7&&col+groupPage*7<int(present.size());++col){
            int k=present[groupPage*7+col],n=troops(t,k);
            float x=l+74.f*(col%4),y=239+66.f*(col/4);Rect r{x,y,72,60};
            bool chosen=owned&&detachment==k;
            box(r,chosen?0x19534d:r.has(mouse)?slate:bg);
            if(chosen)border(r,mint,1.6f);
            drawFigure(rt,k,t.side(),x+21,y+20,29,time);
            text(x+36,y+20,34,num(n),18,paper,1,1);
            bool exploring=owned&&(t.exploring&(1<<k));
            Color status=exploring?gold:!owned||readyCount(t,k)?mint:deployable(t,k)?gold:muted;
            text(x,y+47,72,shortName(k),13,status,1,1);
            if(exploring)box({x+8,y+56,56,2},gold);
            string hint=keyHint(k)+unitNames[k];
            if(k<Worker){
                hint+="   "+num(unitAttack[k])+" ATK   "+num(unitDefense[k])+" DEF. ";
                if(!owned)hint+="Counter — "+string(counters[k])+". ";
                else if(t.graduates[k])hint+=graduateHint(t,k);
                hint+=skillHelp[k];
            }else hint+="   "+string(projects[training[k]].effect);
            hits.push_back({r,owned?Fn([=]{selectKind(k);}):Fn{},hint});
        }
    }
    auto foundingPreview=[&](float y){
        Tile city=foundingCrew(w.civ[s],t);
        city.pop=1;
        string roster;
        for(int kind=0;kind<Worker;++kind)if(int n=troops(city,kind)){
            if(!roster.empty())roster+="  /  ";
            if(n>1)roster+=num(n)+" ";
            roster+=n==1?singleNames[kind]:unitNames[kind];
        }
        text(l,y,294,num(city.workers)+" workers    "+num(city.army)+" troops    "+num(positionDefense(w,city))+" DEF",16,mint,1);
        text(l,y+14,294,roster,14,paper,0,0,37);
        text(l,y+51,294,settlementHint(w,i)+(t.improvement?" / Replaces improvement":""),15,muted,0,0,53);
    };
    if(current&&t.owner<0&&!t.pop&&(t.openLand()||t.camp==s)){
        float top=t.camp==s?393.f:229.f;
        const char* camp=t.exploring?"Exploring":t.fortified?"Fortified":"Your camp";
        text(l,top,294,t.camp==s?string(camp)+"   /   Neutral land":"Neutral land",18,gold,1);
        if(t.camp==s&&t.settlers)foundingPreview(top+28);
        else text(l,top+27,294,t.camp==s?"Move on freely or acquire this hex for its resources and building rights.":"Acquire a border tile or send troops to stake out a distant site. Marching alone leaves the land neutral.",16,muted,0,0,108);
        action({l,top+140,294,46},"Buy land    L     /    12 credits",BuyLand,i,0,1,"Take ownership without moving your army.");
        action({l,top+197,294,46},"Influence    I     /    10 culture",InfluenceLand,i,0,2,"Expand peacefully by spending culture.");
        int recipient=closestCity(w,i,s);
        if(recipient>=0)text(l,top+272,294,"Assigned to "+cityName(w.tiles[recipient])+"   /   1 order",15,mint);
        if(owned&&t.workers){
            bool enabled=allWorkersAuto(w,s);
            button({l,765,142,36},"Works    F",[&]{show(Works);});
            button({1271,765,143,36},enabled?"All on    O":"Auto all    O",[&]{toggleAuto();},enabled?2:0,autoHelp);
        }
        if(owned)action({l,716,294,43},"Rally troops    A",Rally,i,0,0,"Bring adjacent reinforcements. One guard stays at each source.");
        else button({l,727,294,44},"Return to capital    H",[&]{focus(capital(w,w.active));});
        return;
    }
    if(!owned){
        string crossing="Outside your sight. Survey to reveal nearby troops and terrain.";
        if(current&&t.side()>=0){
            const auto& p=w.links[s][t.side()];
            if(w.ally(s,t.side()))crossing="Permanent ally. Troops may pass through.";
            else if(t.camp>=0)crossing="A rival camp blocks this tile. Taking it by force is an act of war.";
            else if(p.open)crossing="Open borders for "+num(p.open)+" rounds. Aim beyond empty fields to pass through. An attack cancels the agreement.";
            else if(p.war)crossing="At war. Troops can cross empty fields or right-click here to review an attack.";
            else crossing="Closed border. Press D to propose trade with passage. Ordinary trade alone keeps borders closed.";
        }
        text(l,395,292,crossing,17,muted,0,0,115);
        action({l,520,294,44},"Survey area    8 cr",Survey,i);
        button({l,580,294,44},"Return to capital    H",[&]{focus(capital(w,w.active));});
        return;
    }
    int available=deployable(t,detachment),waiting=readyCount(t,detachment);
    int total=detachment<0?t.army:troops(t,detachment);
    string instruction=num(waiting)+" ready    /    "+num(total-available)+" moved";
    if(available>waiting)instruction+="    /    "+num(available-waiting)+" held";
    if(!total)instruction=t.workers?"6 to move workers   /   F for projects":"Unguarded   /   Rally troops here";
    if(t.influence)instruction="Border pressure    "+num(t.influence);
    if(detachment==Worker)instruction=num(buildsLeft(t))+(buildsLeft(t)==1?" build left":" builds left")+"    /    "+num(waiting)+(waiting==1?" move":" moves");
    bool military=detachment>=0&&detachment<Worker&&total;
    if(military){
        instruction=(t.exploring&(1<<detachment))?"Auto exploring":(t.fortified&(1<<detachment))?"Fortified   +2 DEF":num(unitAttack[detachment])+" ATK   "+num(unitDefense[detachment])+" DEF each";
        if(t.reactions&(1<<detachment))instruction="Prepared";
        if(detachment==Flak&&(t.aaSpent||t.jammed))instruction=t.jammed?"Jammed":"Spent";
        if(detachment==Rocket&&t.reload)instruction="Reloading";
        button({1271,374,143,32},detachment==Ranger?"Volley    Q":string(skills[detachment])+(passiveSkill(detachment)?"":"   Q"),
            available||passiveSkill(detachment)?Fn([&]{doSpecial();}):Fn{},2,skillHelp[detachment],14);
    }
    if(detachment<0&&t.exploring)instruction="Exploring  /  "+num(waiting)+" ready for orders";
    text(l,391,military?148.f:296.f,instruction,15,t.influence?red:gold,1);
    int town=workerCity(w,i);
    auto works=[&](float y){
        bool enabled=allWorkersAuto(w,s);
        button({l,y,142,36},"Works    F",[&]{show(Works);},0,"Manage nearby land, assist city buildings or send food.");
        button({1271,y,143,36},enabled?"All on    O":"Auto all    O",[&]{toggleAuto();},enabled?2:0,autoHelp);
    };
    line(l,411,1414,411);
    if(!t.pop){
        if(t.settlers&&detachment==Settler){
            text(l,432,294,"Founding party",18,paper,2);
            foundingPreview(460);
        }else if(t.workers&&t.terrain==3){
            text(l,432,294,"Dune projects    /    8 cr",17,paper,1);
            duneButton({l,451,143,35},i,Crops);
            duneButton({1271,451,143,35},i,Quarry);
            duneButton({l,493,143,35},i,TradingPost);
            duneButton({1271,493,143,35},i,SolarFarm);
            duneButton({l,535,143,35},i,Road);
            text(1271,552,143,num(buildsLeft(t))+(buildsLeft(t)==1?" build left":" builds left"),15,mint,1,1);
            if(town>=0)text(l,586,294,"Supplies "+cityName(w.tiles[town]),14,mint);
        }else if(t.workers&&!t.paved){
            text(l,438,295,"Worker projects    /    8 cr",17,paper,1);
            for(int k=Crops;k<=Road;++k){
                float x=l+151.f*((k-1)%2),y=462.f+48*((k-1)/2);
                action({x,y,143,40},workNames[k],Improve,i,k,2,benefits[k]);
            }
            text(l,573,294,town<0?"Roads can share an improved tile.":"Supplies "+cityName(w.tiles[town])+"   /   "+num(buildsLeft(t))+" builds left",14,mint);
        }else{
            text(l,446,294,t.improvement?string(workNames[t.improvement])+(t.paved?" + road":""):"Frontier",22,paper,2);
            text(l,476,293,t.improvement?string(benefits[t.improvement])+(t.paved?". +2 credits and faster road travel.":". Founding a city replaces this improvement."):"Bring a worker to improve this hex. Found a city at least three hexes from another city.",16,muted,0,0,102);
        }
        if((!t.workers||(t.paved&&t.terrain!=3))&&town>=0)text(l,573,294,"Supplies "+cityName(w.tiles[town]),15,mint);
        action({l,602,294,42},"Found city    /    1 settler",Settle,i,0,1,"Uses one settler and one civic order.");
        button({l,653,294,42},"Gather reinforcements    G",[&]{beginGather();},0,
               "Box existing troops to bring them here. Train new troops in a city.");
        action({l,704,142,41},"Rally    A",Rally,i,0,0,"Leave one guard on each adjacent tile. Bring the rest here.");
        action({1271,704,143,41},"Survey   8 cr",Survey,i);
        if(t.workers)works(759);
        else button({l,754,294,41},"Find next worker    W",[&]{nextUnit(Worker);});
        return;
    }
    auto y=output(w,i);
    text(l,437,173,"Population   "+num(t.pop)+" / "+num(capacity(t)),16,paper,1);
    text(l+161,437,133,"Loyalty   "+num(t.loyalty),15,t.loyalty<35?red:mint,1,2);
    meter(l,459,294,t.food,growth(t),mint);
    string growthInfo=num(t.food)+" / "+num(growth(t))+" food. "+(t.pop>=capacity(t)?"Build housing to grow.":y.food>0?"Growth in "+num(max(1,(growth(t)-t.food+y.food-1)/y.food))+" turns at current output.":"No surplus. Add farms or request food.");
    hits.push_back({{l,420,294,49},nullptr,growthInfo});
    text(l,481,295,"Food "+sign(y.food)+"   Work "+sign(y.work)+"   Credits "+sign(y.money)+"   Sci "+sign(y.science),14,muted,1);
    const auto aid=roadPlan(w,s)[i];
    if(aid.partners){
        text(l,501,295,"Road aid    "+sign(aid.food)+" food    "+sign(aid.work)+" work",14,mint,1);
        hits.push_back({{l,489,295,21},nullptr,"Already included above. Press F for supply routes. Positive numbers arrive here, negative numbers go to other cities."});
    }
    const int project=activeProject(w,t),work=activeWork(w,t);
    const bool war=inWarMode(w,t);
    int turns=project?(workCost(w,project)-work+max(y.work,1)-1)/max(1,y.work):0;
    text(l,524,178,war?"War  /  "+string(projects[project].name):project?string(projects[project].name)+"   "+num(queueSize(t))+"/5":"Choose a project",16,paper,1);
    int trainee=trainedKind(project),missing=deploymentShortfall(w,i);
    bool done=deploymentReady(w,i);
    string status=t.damage?"Damaged  "+num(t.damage):!project?(t.governor?"Governor":"Idle"):
        missing?"Move "+num(missing)+" out":done?"Ready":!y.work?"On hold":num(turns)+(turns==1?" turn":" turns");
    if(missing)hits.push_back({{l,506,294,48},nullptr,deploymentHint(w,i)+(done?". The queue is paused.":" before training finishes.")});
    text(l+175,524,119,status,15,t.damage?red:gold,1,2);
    meter(l,548,294,work,workCost(w,project));
    button({l,569,142,44},"Train    T",[&]{show(Train);},1);
    button({1271,569,143,44},"Build    B",[&]{show(Industry);});
    if(t.damage)action({l,623,142,40},"Repair 12",Repair,i);
    else if(done&&missing)button({l,623,142,40},"Make room",[=]{
        selectKind(trainee>=Worker?trainee:-1);
        toast(deploymentHint(w,i)+(trainee>=Worker?". Right-click a destination.":". Shift + right-click to send one."));
    },1,deploymentHint(w,i)+". A finished batch deploys automatically at turn end.");
    else if(done)action({l,623,142,40},"Deploy now",Rush,i,0,0,"Spend one order now or wait for free deployment at turn end.");
    else action({l,623,142,40},project?"Rush "+num(price(w,t)):"Rush",Rush,i,0,0,"Finish production here now.");
    action({1271,623,143,40},"Muster    +"+num(recruit(w,s)),Muster,i,0,0,t.has(WarCollege)?
           "Recruit academy infantry (+1 ATK, +1 DEF each) for 24 credits and 3 ore.":"Recruit infantry immediately for 24 credits and 3 ore.");
    action({l,673,142,37},"Festival    16 cr",Festival,i,0,0,"Restore 25 loyalty.");
    action({1271,673,143,37},"Rally    A",Rally,i,0,0,"Leave one guard on each adjacent tile. Bring the rest here.");
    button({l,720,142,36},"City jobs",[&]{show(Labor);},0,war?"War mode assigns jobs. F6 restores your preferences.":jobs[t.jobs]);
    button({1271,720,143,36},"Air & sea   F4",[&]{show(Operations);},readySorties(t)?2:0,
        "Manage air sorties, build boats or advance the space program.");
    works(765);
}

void Client::arrival(){
    for(int step=1;step<=N;++step){
        int i=(newest+step)%N;auto& t=w.tiles[i];
        if(t.owner==w.active&&t.ready>=0){
            newest=i;focus(i);selectKind(t.ready);return;
        }
    }
    toast("No new groups this turn. U opens the full roster.");
}
void Client::detailsAt(int hovered){
    if(!overview)for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];if(t.owner!=w.active||t.ready<0)continue;
        auto p=center(cam,i);
        if(p.x<0||p.x>1440||p.y<80||p.y>817)continue;
        float fade=fmodf(time,1.5f)/1.5f;
        dot(p.x,p.y,cam.r*(.57f+fade*.25f),mint,3,1-fade);
    }
    if(cam.r<140||!w.inside(hovered)||!visible(w,w.active,hovered))return;
    auto& t=w.tiles[hovered];auto p=center(cam,hovered);
    float x=(mouse.x-p.x)/cam.r,y=(mouse.y-p.y)/cam.r;
    int k=pickFigure(t,cam,hovered,mouse.x,mouse.y);
    string title,body;
    if(k>=0){
        title=num(troops(t,k))+"  "+(troops(t,k)==1?singleNames[k]:unitNames[k]);body=graduateHint(t,k);
        if(body.empty())body=projects[training[k]].effect;
    }else if(t.ship>=0&&shipVisible(w,w.active,hovered)){
        title=string(nations[t.ship])+"   /   "+projects[t.vessel].name;
        body=num(t.hull)+" hull    /    "+projects[t.vessel].effect;
    }else if(t.resource&&std::hypot(x+.48f,y+.39f)<.14f){
        constexpr const char* notes[]={"","Feeds its assigned city. A worker can add a farm.","Supplies ore. Build a mine for 2 extra ore.","The owner earns +1 culture per turn toward Influence. Visiting alone gives no loot.","Adds science and boosts its city’s academy.",
            "+2 credits. Mine for +3 more credits and +2 ore. Gold lasts 42 productive turns.",
            "+2 food for the local city. A farm adds another 2 food per turn."};
        static_assert(std::size(notes)==std::size(resourceNames));
        title=resourceNames[t.resource];body=notes[t.resource];
    }else if(t.road()&&std::hypot(x,y+.18f)<.14f){
        title="Road";body=benefits[Road];
    }else if(t.improvement&&abs(x)<.43f&&abs(y+.46f)<.2f){
        title=string(workNames[t.improvement])+(t.paved?" + road":"");body=string(benefits[t.improvement])+(t.paved?". Road adds 2 credits and faster travel.":"");
    }else if(t.pop&&abs(x)<.38f&&y<-.04f&&y>-.64f){
        title=cityName(t)+"    /    "+num(t.pop)+" residents";
        int project=activeProject(w,t);
        body=project?string("Producing ")+projects[project].name:t.owner==w.active?"T to train units. B for city projects.":"No production underway.";
    }else{
        title=terrainNames[t.terrain];body=detachment==Settler&&w.inside(selection)&&w.tiles[selection].side()==w.active?settlementHint(w,hovered):mapBenefit(w,hovered);
    }
    if(mouse.x<151&&!hidden)return;
    float width=hidden?1440.f:1098.f;
    float anchor=clamp(mouse.x+24,14.f,width-349);
    if(anchor<mouse.x)anchor=mouse.x-357;
    float top=clamp(mouse.y-50,147.f,645.f);
    box({anchor,top,335,96},bg,.97f);box({anchor,top,3,96},gold);
    text(anchor+17,top+22,299,title,18,gold,1);
    text(anchor+17,top+42,302,body,16,paper,0,0,50);
}
