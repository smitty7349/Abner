// City construction, service craft and precision orders. Included in main.cpp.
void Client::projectsPanel(){
    auto& t=w.tiles[selection];
    text(230,225,670,cityName(t)+"    /    "+num(output(w,selection).work)+" work per turn    /    Complete each tier to unlock the next.",17,muted);
    text(889,225,321,"Hover to see all three tiers",15,muted,1,2);
    int slot=0;
    for(auto& branch:buildingLines){
        float x=229.f+499*(slot%2),y=250.f+67*(slot/2);
        ++slot;
        int stage=0;
        while(stage<3&&t.has(branch[stage]))++stage;
        int p=branch[min(stage,2)];
        auto& item=projects[p];
        auto why=queueCheck(w,selection,p);
        bool chosen=false;
        for(int n=0;n<queueSize(t);++n)chosen|=queuedProject(t,n)==p;
        bool able=why.empty();
        Rect r{x,y,482,62};
        box(r,chosen?0x154940:r.has(mouse)?slate:navy);
        string ladder;
        for(int k=0;k<3;++k){
            bool built=t.has(branch[k]);
            box({x+13+18*k,y+15,14,6},built?mint:k==stage?gold:ed);
            if(k)ladder+="  >  ";
            ladder+=projects[branch[k]].name;
        }
        text(x+74,y+18,205,item.name,17,stage==3?mint:paper,1);
        string cost=stage==3?"Max tier":chosen?(t.project==p?"Building":"Queued"):able?num(item.cost)+" work":why;
        text(x+272,y+18,196,cost,14,chosen||stage==3?mint:able?gold:muted,1,2);
        text(x+14,y+43,454,item.effect,15,muted);
        hits.push_back({r,able?Fn([=]{addProject(p);}):Fn{},ladder+"."+(!able&&!chosen&&stage<3?" "+why+".":"")});
    }
    button({229,602,225,47},"Research    R",[&]{show(Study);});
    button({466,602,247,47},"Ships, air & space    F4",[&]{show(Operations);});
    button({728,602,174,47},"Train units    T",[&]{show(Train);},1);
    button({913,602,297,47},t.governor?"Governor on    /    Manual":"Enable idle governor",[&]{
        auto& local=w.tiles[selection];local.governor=!local.governor;
    },t.governor?2:0,"Fills idle production with buildings. Leaves your orders in place.");
}
void Client::operations(){
    const auto& t=w.tiles[selection];
    text(230,231,654,cityName(t)+"    /    Shipyard, hangars and space program",20,paper,2);
    button({900,213,310,36},"City buildings    B",[&]{show(Industry);});
    int row=0;
    for(int id:{PatrolBoat,Fighters,Bombers,Station,Moon,Colony}){
        float y=262+row++*54.f;
        auto& p=projects[id];
        auto why=queueCheck(w,selection,id);
        Rect card{230,y,980,50};bool active=t.project==id;
        box(card,active?0x154940:card.has(mouse)?slate:navy);
        box({230,y,4,50},active?mint:why.empty()?gold:ed);
        text(246,y+16,386,p.name,17,paper,1);
        string help=p.effect;
        if(id==Fighters||id==Bombers){
            int used=id==Fighters?t.fightersUsed:t.bombersUsed;
            int total=id==Fighters?t.fighters:t.bombers;
            text(422,y+16,275,num(total-used)+" ready    /    "+num(total)+" of "+num(hangarCapacity(t))+" based here",14,mint,1);
            help+=string("    /    Range ")+num(flightRange(t,id));
        }
        if(id==PatrolBoat&&active&&launchWater(w,selection)<0)help="Waiting for an empty adjacent friendly or neutral water tile.";
        text(246,y+36,667,help,14,muted);
        text(914,y+25,272,why.empty()?"Queue   /   "+num(workCost(w,id))+" work":why,15,why.empty()?gold:muted,1,2);
        hits.push_back({card,why.empty()?Fn([=]{addProject(id);}):Fn{},why.empty()?help:why});
    }
    text(230,600,980,"Choose a sortie, then click a target. Each plane flies once per turn. Ready fighters intercept bombers within 3 hexes.",15,muted);
    button({230,618,268,36},"Find patrol boat    F3",[&]{nextShip();},0);
    for(int p:{Fighters,Bombers}){
        bool ready=t.has(Airbase)&&!t.damage&&(p==Fighters?t.fighters>t.fightersUsed:t.bombers>t.bombersUsed);
        button({p==Fighters?510.f:866.f,618,344,36},p==Fighters?"Strafe target":"Bomb area",ready?Fn([this,p]{beginAim(p);}):Fn{},2,
            ready?(p==Fighters?"Strike one target.":"Strike a target and the surrounding six hexes."):"Requires an operational airbase and a ready aircraft.",16);
    }
}
void Client::nextShip(){
    for(int k=1;k<=N;++k){
        int i=(selection+k)%N;
        if(w.tiles[i].ship==w.active&&!w.tiles[i].sailed){panel=None;focus(i);message.clear();return;}
    }
    toast("No patrol boats ready. Build one at a naval station.");
}
void Client::nextAirbase(){
    for(int k=1;k<=N;++k){
        int i=(selection+k)%N;
        const auto& base=w.tiles[i];
        if(base.owner==w.active&&base.pop&&base.has(Airbase)&&!base.damage&&
           (base.fighters>base.fightersUsed||base.bombers>base.bombersUsed)){
            focus(i);show(Operations);return;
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
        auto& sea=w.tiles[i];
        if(sea.ship<0||!visible(w,w.active,i))continue;
        auto p=center(cam,i);
        if(p.x<-140||p.x>1580||p.y<-100||p.y>950)continue;
        float r=clamp(cam.r*.45f,7.f,96.f);
        float x=p.x,y=p.y;
        Color col=colors[sea.ship];
        auto stroke=[&](float ax,float ay,float bx,float by,Color c,float thick){
            line(x+ax*r,y+ay*r,x+bx*r,y+by*r,c,max(1.f,thick*r));
        };
        // A pointed bow, low deckhouse and paired railings stay readable at map scale.
        stroke(-.79f,.12f,.57f,.12f,ink,.8f);
        stroke(-.84f,0,.55f,0,col,.67f);
        stroke(-.83f,0,.56f,0,slate,.48f);
        for(int d:{-1,1}){
            stroke(.48f,d*.27f,1,0,col,.13f);
            stroke(.4f,d*.13f,.82f,0,slate,.18f);
        }
        stroke(-.36f,0,.12f,0,paper,.38f);stroke(-.31f,0,-.05f,0,ink,.23f);
        stroke(.22f,0,.56f,0,paper,.12f);
        if(r>13)for(int n=0;n<3;++n)stroke(-.5f+n*.36f,.7f,-.22f+n*.36f,.7f,n<sea.hull?col:ink,.13f);
        if(i==selection||i==hovered)dot(x,y,r*1.1f,sea.sailed?muted:gold,2);
    }
}
void Client::beginAim(int kind){
    aim=kind;panel=None;message.clear();wheelTarget=0;
    int range=kind==Bombers||kind==Fighters?flightRange(w.tiles[selection],kind):fireRange(w,w.active,kind);
    // Keep the whole firing radius above the targeting prompt and clear of the inspector.
    float radius=max(fit(),min(305.f/(1.5f*range+1),cam.r));
    overview=false;cam={0,0,radius};
    auto p=center(cam,selection);
    cam.x=(hidden?720:549)-p.x;cam.y=412-p.y;adjust();
}
void Client::aimOverlay(int hovered){
    const auto& src=w.tiles[selection];
    bool aircraft=aim==Fighters||aim==Bombers;
    int radius=aircraft?flightRange(src,aim):fireRange(w,w.active,aim);
    auto origin=center(cam,selection);
    for(int i=0;i<N;++i){
        if(!w.inside(i)||distance(i,selection)>radius||!visible(w,w.active,i))continue;
        auto p=center(cam,i);
        if(p.x<-cam.r||p.x>1440+cam.r||p.y<80-cam.r||p.y>817+cam.r)continue;
        auto& t=w.tiles[i];
        bool validTarget=(t.army||t.ship>=0)&&i!=selection&&(aircraft?flightCheck(w,selection,i,aim):check(w,Special,selection,i,aim)).empty();
        if(validTarget||distance(i,selection)==radius)dot(p.x,p.y,validTarget?max(6.f,cam.r*.57f):3.f,validTarget?red:gold,validTarget?3.f:0.f,.92f);
        if(aim==Bombers&&w.inside(hovered)&&distance(i,hovered)<=1)dot(p.x,p.y,cam.r*.74f,gold,2,.8f);
    }
    if(w.inside(hovered)){
        auto p=center(cam,hovered);
        line(origin.x,origin.y,p.x,p.y,gold,2,.75f);
    }
}
void Client::fireAt(int j){
    bool plane=aim==Fighters||aim==Bombers;
    if(j==selection){aim=-1;return;}
    string why=plane?fly(w,selection,j,aim):act(w,Special,selection,j,aim);
    if(!why.empty()){toast(why);return;}
    aim=-1;
    toast(w.log[w.active].front());
}
