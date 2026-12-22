// Inside namespace riven in game.cpp. An officer never owns the player's
// order queue. A detour temporarily changes steering and leaves the route intact.
bool Game::hasBattalions()const{
    for(auto& b:officer.battalions)if(b.active())return true;
    return false;
}
int Game::battalionReserve()const{
    int floor=0;
    for(auto& b:officer.battalions)if(b.active())floor=max(floor,b.reserve);
    return floor;
}
void Game::dismissBattalion(int slot){
    if(slot<1||slot>9||!officer.battalions[slot].active())return;
    officer.battalions[slot]={};
    for(auto& e:all)if(!e.side){
        if(e.duty.slot==slot)e.duty={};
        for(auto& job:e.queue)if(job.squad==slot)job.squad=0;
    }
}
void Game::muster(Entity& e,int slot){
    auto& b=officer.battalions[slot];
    e.duty={slot,e.p};
    e.duty.joining=b.rallied;
    if(e.up()&&!b.rallied){b.rallied=true;b.rally=e.p;}
    e.setStance(b.rule==Engagement::Aggressive||b.rule==Engagement::Pursue?
                (e.type().damage?Stance::Attack:Stance::Balanced):Stance::Defense);
}
bool Game::deployBattalion(int slot,const BattalionPlan& plan,const vector<int>& members){
    if(slot<1||slot>9||practice||bots[0]||winner>=0||!plan.valid())return false;
    auto& b=officer.battalions[slot];
    static_cast<BattalionPlan&>(b)=plan;
    officer.wanted[slot].fill(0);
    // Legacy auto-refill could have a transport job in flight.
    for(auto& site:all)if(!site.side)for(auto& job:site.queue)
        if(job.squad==slot&&!battalionKind(job.kind))job.squad=0;
    for(auto& e:all)if(!e.side&&!e.wing&&e.hp>0&&!e.experimental&&battalionKind(e.k)&&
        (!e.duty.slot||e.duty.slot==slot)&&std::find(members.begin(),members.end(),e.id)!=members.end()){
        const auto old=e.duty;
        muster(e,slot);
        if(old.slot)e.duty=old;
        else e.duty.joining=false;
    }
    return true;
}

void Game::reinforceBattalions(){
    if(practice||bots[0]||opener.active||winner>=0||!hasBattalions())return;
    std::array<std::array<int,MeshCount>,10> need{};
    for(int slot=1;slot<=9;++slot)need[slot]=officer.battalions[slot].goal;
    vector<Entity*> lines;
    for(auto& e:all)if(!e.side&&e.hp>0){
        if(e.duty.slot)--need[e.duty.slot][e.k]; // Include passengers and units under repair.
        for(auto& job:e.queue)if(job.squad)--need[job.squad][job.kind];
        if(!e.wing&&!e.experimental&&e.up()&&!e.repeat&&!e.reboot&&!e.upgradePending&&
           e.disabledUntil<=ticks&&e.queue.empty()&&(e.k==HQ||e.k==Factory||e.k==Field||e.k==Yard))
            lines.push_back(&e);
    }
    auto& funds=team[0];
    const int floor=battalionReserve();
    for(int rank=2;rank>=0;--rank)for(int slot=1;slot<=9;++slot){
        const auto& b=officer.battalions[slot];
        if(!b.active()||b.priority!=rank)continue;
        for(auto* site:lines)if(site->queue.empty()){
            for(int i=0;i<slotsFor(site->k);++i){
                auto k=product(site->k,i);
                if(need[slot][k]<=0||funds.metal<floor+spec[k].cost||funds.freePower()<drain(k))continue;
                if(!enqueue(*site,k,true).empty())continue;
                // Re-scheduling can wake an older order. Never leave a deferred
                // hire that could dip into the reserve on a later tick.
                if(site->built<0||funds.metal<floor){cancel(*site);break;}
                site->queue.front().squad=slot;
                --need[slot][k];
                break;
            }
        }
    }
}

static bool reachablePost(const Game& g,const Entity& e,V p,float radius,V& goal){
    auto route=g.access(e.k,e.p,p,radius,&goal);
    return route==Access::Direct||route==Access::Support;
}
static void withdrawMember(Game& g,Entity& e){
    auto& d=e.duty;
    d.move=Maneuver::NoService;
    d.destination=e.p;
    float nearest=1.e9f;
    for(auto& base:g.all)if(!base.side&&base.up()&&!base.reboot&&base.disabledUntil<=g.ticks&&
        (base.k==Depot||(e.plane()&&(base.k==Field||base.k==Leviathan)))){
        V approach;
        float distance=sq(base.p-e.p);
        if(distance>=nearest||!reachablePost(g,e,base.p,base.serviceRadius()-1,approach))continue;
        d.destination=approach;d.move=Maneuver::Withdraw;nearest=distance;
    }
    // A headquarters is a fallback position. It grants no free repairs.
    if(d.move==Maneuver::NoService)for(auto& base:g.all)
        if(base.k==HQ&&!base.side&&base.up()&&reachablePost(g,e,base.p,14,d.destination))break;
}

static bool battalionContact(Game& g,Entity& e,Engagement rule){
    if(rule==Engagement::Hold||(!e.type().damage&&e.k!=Engineer))return false;
    const bool medic=e.k==Engineer;
    float leash=medic?10.f:rule==Engagement::Pursue?32.f:rule==Engagement::Aggressive?14.f:4.f;
    float range=medic?4.f:e.type().range;
    float nearest=(leash+range)*(leash+range);
    auto& d=e.duty;
    for(int i:g.nearby.query(g.all,e.p,leash+range)){
        auto& target=g.all[i];
        if(medic){
            if(target.side||!target.up()||target.duty.slot!=d.slot||target.id==e.id||target.hp>=target.type().hp)continue;
        }else if(g.seen(target,0)!=2||!g.canHit(e,target))continue;
        float distance=sq(target.p-e.p);
        if(distance>=nearest)continue;
        if(rule!=Engagement::Pursue&&dist(target.p,d.post)>leash+range)continue;
        V approach=e.p;
        if(distance>range*range&&!reachablePost(g,e,target.p,range-.25f,approach))continue;
        d.destination=approach;d.target=target.id;nearest=distance;
    }
    if(!d.target)return false;
    d.move=medic?Maneuver::Repair:Maneuver::Engage;
    return true;
}

static void sectorPatrol(Game& g,Entity& e,int sector){
    auto& d=e.duty;
    // Use map fractions so an imported route works on both map sizes.
    V axis=sector%2?V{g.nav.W*.2f,0}:V{0,g.nav.H*.2f};
    V center=g.nav.middle+V{sector==2?g.nav.W*.26f:sector==4?-g.nav.W*.26f:0,
                            sector==1?-g.nav.H*.26f:sector==3?g.nav.H*.26f:0};
    for(int leg=0;leg<2;++leg){
        V p=center+axis*(d.reverse?1.f:-1.f);
        V goal=e.type().domain==Land?g.nav.snapLand(p,e.p):g.nav.snap(p,e.type().domain);
        if(reachablePost(g,e,goal,0,d.destination)&&dist(e.p,goal)>3){
            d.move=Maneuver::Patrol;
            return;
        }
        d.reverse=!d.reverse;
    }
    d.move=Maneuver::Blocked;
}

void Game::drillBattalions(){
    if(practice||bots[0]||winner>=0||!hasBattalions())return;
    std::array<bool,10> lead{};
    for(auto& e:all)if(e.duty.slot&&e.up()&&!e.side&&!e.wing){
        auto& d=e.duty;
        auto& b=officer.battalions[d.slot];
        if(!lead[d.slot]&&!d.joining&&!d.withdrawn&&b.rule!=Engagement::Retreat){
            b.rally=e.p;b.rallied=true;lead[d.slot]=true;
        }
    }
    for(auto& e:all)if(e.duty.slot){
        auto& d=e.duty;
        auto& b=officer.battalions[d.slot];
        auto last=d.move;
        d.move=Maneuver::None;d.target=0;
        if(!b.active()||e.side||e.wing||!e.up()||e.wave||e.partner||e.inbound()||e.boarding()||
           e.returning||e.reboot||e.disabledUntil>ticks||(mode==MatchMode::Flags&&flags[1].carrier==e.id))continue;
        // A working engineer must never leave a foundation or repair job.
        bool manual=!e.orders.empty()&&!e.orders.front().patrol;
        if(manual&&(e.k==Engineer||e.orders.front().secure>=0))continue;
        if(d.withdrawn&&(!b.withdraw||e.hp>=e.type().hp*.95f)){
            d.withdrawn=false;
            // Rejoin the moving survivors, unless the unit already has a
            // personal route. A lone member returns to its pre-damage post.
            if(lead[d.slot]&&e.orders.empty())d.joining=true;
        }
        if(e.hp*100<e.type().hp*b.withdraw)d.withdrawn=true;
        if(d.withdrawn||b.rule==Engagement::Retreat){
            withdrawMember(*this,e);
            continue;
        }
        if(manual){
            d.joining=false;d.post=e.p;
            continue;
        }
        if(d.joining&&b.rallied){
            if(!reachablePost(*this,e,b.rally,5,d.destination)){d.move=Maneuver::Blocked;continue;}
            d.post=d.destination;
            if(dist(e.p,d.destination)>5){d.move=Maneuver::Join;continue;}
            d.joining=false;
        }
        if(last==Maneuver::None||last==Maneuver::Patrol)d.post=e.p;
        if(battalionContact(*this,e,b.rule))continue;
        if(!e.orders.empty())continue; // Resume the player's own patrol in place.
        if(b.patrol){sectorPatrol(*this,e,b.patrol);continue;}
        if(dist(e.p,d.post)>2&&reachablePost(*this,e,d.post,1,d.destination))
            d.move=b.rule==Engagement::Hold?Maneuver::Guard:Maneuver::Return;
        else if(b.rule==Engagement::Hold&&reachablePost(*this,e,d.post,1,d.destination))
            d.move=Maneuver::Guard;
    }
}
