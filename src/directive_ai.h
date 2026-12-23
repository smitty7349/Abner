// Included by ai.cpp, alongside the Frontier planner.
static int strategy(const Game& g,int side,int wing){
    int rival=g.career.enabled?rivalAt(g.career.rival,side):StandardRival;
    if(rival)return 1+(rival-1+wing)%3;
    return 1+(g.nav.seed%3+side+wing)%3;
}
const char* wingStyle(const Game& g,int side,int wing){
    return doctrines[int(commanderStrategy(g,side,wing))].name;
}

static AllyBudget wingBudget(const Game& g,int side){
    const auto& grid=g.team[side];
    auto& d=g.directives;
    int metal=d.reserve<0?max(g.rules.metal,min(nukeCost,int(grid.income*36))):d.reserve;
    int power=d.power<0?clamp(grid.cap/12,6,nukePower):d.power;
    if(grid.nuke.stage==NukeStage::Pending){
        metal=max(metal,nukeCost);
        power=max(power,nukePower);
    }
    return {metal,power};
}
AllyBudget allyBudget(const Game& g){return wingBudget(g,0);}
static void signal(Game& g,Assignment& a,Reply reply){
    if(a.reply==reply)return;
    a.reply=reply;a.since=g.ticks;
}
static bool responsive(const Game& g,const Entity& u){
    return u.up()&&trainedUnit(u.k)&&u.type().damage&&!transport(u.k)&&!u.wave&&!u.partner&&
        !u.fetch&&!u.boarding()&&!u.inbound()&&!u.returning&&!u.loading&&u.disabledUntil<=g.ticks;
}
static void takeOne(Game& g,Entity& u){
    if(!u.wing||!trainedUnit(u.k))return;
    if(g.privateDuel){
        // Take a bot's unit out of its next dispatch without changing the
        // home assignment of a human teammate's unit.
        if(!g.bots[u.side]&&!g.humanWing(u.side,u.wing))u.wing=0;
        return;
    }
    if(u.side)return;
    auto& a=g.directives.orders[u.wing];
    if(a.contains(u.id)){
        for(auto& id:a.members)if(id==u.id)id=0;
        if(!a.count())signal(g,a,Reply::Released);
    }
    u.wing=0;
}
void takeCommand(Game& g,Entity& u){
    if(!g.teams||(u.side&&!g.privateDuel))return;
    takeOne(g,u);
    if(auto* partner=g.get(u.partner))takeOne(g,*partner);
    if(transport(u.k))for(auto& rider:g.all)if(rider.carrier==u.id)takeOne(g,rider);
}
static void standDown(Game& g,int wing,Reply result){
    auto& a=g.directives.orders[wing];
    if(a.active())for(int id:a.members){
        auto* u=g.get(id);
        if(!u||u->side||u->wing!=wing||!responsive(g,*u))continue;
        u->orders.clear();u->setStance(Stance::Balanced);
    }
    signal(g,a,result);
}
static int travelTicks(const Entity& u,V point){
    return int(ceilf(dist(u.p,point)*ticksPerSecond/max(1.f,u.type().speed)));
}
static bool canRespond(const Game& g,const Entity& u,V point,float radius,V* slot=nullptr){
    auto access=g.access(u.k,u.p,point,radius,slot);
    return access==Access::Direct||access==Access::Support;
}
static void dispatchWing(Game& g,int wing){
    auto& a=g.directives.orders[wing];
    if(!a.active()||a.project())return;
    if(a.task==Directive::Escort){
        auto* lead=g.get(a.focus);
        if(!lead||lead->side||!lead->up())return standDown(g,wing,Reply::Lost);
        a.point=lead->p;
    }
    if(a.task==Directive::Convoy){
        a.point=g.convoy.position(g);
    }
    bool joint=a.task==Directive::Joint;
    bool defend=a.task==Directive::Hold||a.task==Directive::Reinforce||a.task==Directive::Escort;
    float radius=a.task==Directive::Convoy?Convoy::radius*.75f:Beacon::radius;
    int first=0,arrived=0;
    for(int& id:a.members)if(id){
        auto* u=g.get(id);
        if(!u||u->side||u->wing!=wing||u->carrier||u->partner||u->wave||u->inbound()||u->boarding()){
            id=0;continue;
        }
        if(!responsive(g,*u))continue;
        V slot;
        if(!canRespond(g,*u,a.point,radius-1,&slot)){id=0;u->orders.clear();continue;}
        int eta=g.ticks+travelTicks(*u,slot);
        if(!first||eta<first)first=eta;
        u->setStance(defend?Stance::Defense:Stance::Attack);
        // Faster members wait in place so that all wings converge together.
        if(joint&&eta+ticksPerSecond<a.arrival)continue;
        if(dist(u->p,a.point)<=radius)++arrived;
        bool follow=a.task==Directive::Escort;
        if(!follow&&dist(u->p,a.point)<=radius-1)continue;
        if(!u->orders.empty()&&(follow?u->orders.front().focus==a.focus:
                sq(u->orders.front().p-slot)<9))continue;
        if(!g.command(*u,slot,false,follow?a.focus:0,false,a.beacon))id=0;
    }
    if(!a.count())return standDown(g,wing,Reply::Depleted);
    if(!joint&&first)a.arrival=first;
    if(arrived&&a.reply!=Reply::Station)signal(g,a,Reply::Station);
    if(!arrived&&a.reply==Reply::Station)signal(g,a,Reply::Moving);
    if(a.reply==Reply::Station&&!a.secured&&a.beacon>=0&&a.task==Directive::Reinforce)return;
    int duration=a.task==Directive::Raid?15:a.task==Directive::Reinforce?30:joint?45:0;
    if(duration&&a.reply==Reply::Station&&g.ticks-a.since>=duration*ticksPerSecond)
        standDown(g,wing,Reply::Complete);
}
void updateDirectives(Game& g){
    for(int w=1;w<g.teamSize();++w){
        auto& a=g.directives.orders[w];
        if(!a.active())continue;
        if(a.task==Directive::Convoy&&!g.convoy.active()){
            bool success=g.convoy.side?g.convoy.damage==Convoy::raidLimit:g.convoy.repairUntil>g.ticks;
            standDown(g,w,success?Reply::Complete:Reply::Lost);
            continue;
        }
        if(a.beacon>=0){
            if(g.beacons[a.beacon].owner==0)a.secured=true;
            else if(a.secured){standDown(g,w,Reply::Lost);continue;}
        }
        if(g.allyAuto&&g.ticks%ticksPerSecond==0)dispatchWing(g,w);
    }
}

// Validate a proposed replacement before disturbing the previous assignment.
static string planAssignment(Game& g,int wing,Assignment& plan){
    bool hq=false,available=false;
    vector<Entity*> candidates;
    for(auto& u:g.all)if(!u.side&&u.wing==wing&&u.up()){
        if(u.k==HQ)hq=true;
        if(plan.project()||!responsive(g,u)||u.id==plan.focus||u.orders.size()>1)continue;
        available=true;
        float radius=plan.task==Directive::Convoy?Convoy::radius*.75f:Beacon::radius;
        if(canRespond(g,u,plan.point,radius-1))candidates.push_back(&u);
    }
    if(!hq)return "HQ lost";
    if(plan.project()){
        auto& old=g.directives.orders[wing];
        if(old.reply==Reply::Training)return "Experimental already in production";
        plan.reply=Reply::Building;
        return {};
    }
    if(candidates.empty())return available?"No direct route. Bring a lift.":"No free combat units";
    std::stable_sort(candidates.begin(),candidates.end(),[&](auto* l,auto* r){
        if(plan.task==Directive::Hold&&bool(captureWeight(l->k))!=bool(captureWeight(r->k)))
            return captureWeight(l->k)>0;
        return travelTicks(*l,plan.point)<travelTicks(*r,plan.point);
    });
    if(plan.task==Directive::Hold&&plan.beacon>=0&&!captureWeight(candidates[0]->k))
        return "Only air support can reach that post";
    int limit=plan.task==Directive::Raid?3:6;
    for(int i=0;i<min(limit,int(candidates.size()));++i){
        plan.members[i]=candidates[i]->id;
        plan.arrival=max(plan.arrival,g.ticks+travelTicks(*candidates[i],plan.point));
    }
    plan.reply=Reply::Moving;
    return {};
}
string assignWing(Game& g,int wing,Directive task,V point,int beacon,int focus){
    if(!g.teams||g.practice||g.bots[0]||g.winner>=0||wing<=0||wing>=g.teamSize())return "Choose an active ally";
    if(task<Directive::Free||task>Directive::Convoy)return "Unknown assignment";
    if(task==Directive::Free){
        standDown(g,wing,Reply::Released);
        g.directives.orders[wing]={};
        return {};
    }
    if(!g.allyAuto)return "Allied AI paused. Resume with Shift+F8";
    if(task==Directive::Escort){
        auto* lead=g.get(focus);
        if(!lead||lead->side||!lead->up()||!lead->mobile())return "Choose a friendly mobile unit";
        point=lead->p;
        beacon=-1;
    }else if(task==Directive::Convoy){
        if(!g.convoy.active())return "No convoy on the route";
        point=g.convoy.position(g);beacon=-1;
    }else if(task==Directive::Skyfall||task==Directive::Bastion){
        point=g.nav.home(g.seat(0,wing));beacon=-1;
    }else if(beacon>=0){
        if(beacon>=int(g.beacons.size()))return "Unknown outpost";
        point=g.beacons[beacon].p;
    }
    if(!(point.x>=0&&point.x<g.nav.W&&point.z>=0&&point.z<g.nav.H))return "Choose a point on the map";
    bool joint=task==Directive::Joint;
    std::array<Assignment,4> plans{};
    int common=g.ticks+6*ticksPerSecond;
    for(int w=1;w<g.teamSize();++w)if(joint||w==wing){
        auto& a=plans[w];
        a.task=task;a.point=point;a.beacon=beacon;a.focus=task==Directive::Escort?focus:0;
        a.secured=beacon>=0&&g.beacons[beacon].owner==0;
        a.issued=a.since=g.ticks;
        if(auto why=planAssignment(g,w,a);!why.empty())return "Ally "+std::to_string(w)+" declined / "+why;
        common=max(common,a.arrival);
    }
    for(int w=1;w<g.teamSize();++w)if(joint||w==wing){
        standDown(g,w,Reply::Released);
        auto& a=g.directives.orders[w]=plans[w];
        for(int id:a.members)if(auto* u=g.get(id))u->orders.clear();
        if(joint)a.arrival=common;
        dispatchWing(g,w);
    }
    return {};
}
string directiveStatus(const Game& g,int wing){
    const auto& a=g.directives.orders[wing];
    string status="Ally "+std::to_string(wing)+" / "+directiveNames[int(a.task)];
    if(a.beacon>=0)status+=" "+string(1,char('A'+a.beacon));
    if(a.active()&&!g.allyAuto)return status+" / AI paused";
    int eta=max(0,(a.arrival-g.ticks+ticksPerSecond-1)/ticksPerSecond);
    switch(a.reply){
    case Reply::Moving:
        return status+" / "+std::to_string(a.count())+" units / "+(eta?"ETA ~"+std::to_string(eta)+"s":"Delayed");
    case Reply::Station:return status+" / On station";
    case Reply::Building:return status+" / Preparing tier 3 industry";
    case Reply::Funding:return status+" / Saving metal and power";
    case Reply::Training:return status+(eta?" / ETA ~"+std::to_string(eta)+"s":" / Production paused");
    case Reply::Complete:return status+" / Complete";
    case Reply::Lost:return status+" / Objective lost";
    case Reply::Released:return status+" / Units under your command";
    case Reply::Depleted:return status+" / No units left in reach";
    case Reply::Blocked:return status+" / Factory unavailable";
    default:return status;
    }
}
