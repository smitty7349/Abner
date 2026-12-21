// Included by ai.cpp. Large fronts have separate construction and dispatch
// priorities but pay through the same site, queue and power checks.
struct CommandWing {
    int side,seat,limit,wing;
    float bank;
    int power;
    bool research;
    bool owns(const Entity& e)const{return e.side==side&&e.wing==wing&&e.hp>0;}
};
template<class Build>
static bool developColossal(Game& g,const CommandWing& post,Build& build,float& save){
    int s=post.side;
    const auto& grid=g.team[s];
    const bool easy=g.difficulty==Difficulty::Easy,hard=g.difficulty==Difficulty::Hard;
    std::array<int,MeshCount> sites{};
    int capacity=grid.freePower(),idle=0;
    for(auto& e:g.all)if(post.owns(e)){
        if(e.k==Engineer&&e.up()&&e.orders.empty()&&!e.partner&&!e.wave)++idle;
        if(e.k>HQ&&e.k<=ShieldHub&&!e.experimental){
            ++sites[e.k];
            if(e.progress<1)capacity+=e.output()-drain(e.k);
        }
    }
    // The HQ can recover from a blackout even with no engineer in the field.
    int reserve=post.power+min(32,3+3*(sites[Factory]+sites[Field]+sites[Yard]));
    if(post.research&&sites[Factory]>=3&&grid.metal>=conversionCost+bastion.cost)
        reserve=max(reserve,conversionPower+prototypePower(Arty)+8);
    if(!idle&&capacity>=reserve)return false;
    const int mineGoal=g.nav.colossal?(easy?9:hard?18:14):5;
    auto ore=g.seams;
    V base=g.nav.home(post.seat);
    if(sites[Mine]<mineGoal)
        std::stable_sort(ore.begin(),ore.end(),[base](V a,V b){return sq(a-base)<sq(b-base);});
    int projects=0;
    auto place=[&](Kind k){
        if(grid.metal<post.bank+spec[k].cost){save=spec[k].cost;return false;}
        if(k==Mine){
            for(auto p:ore)if(build(Mine,p))return true;
            return false;
        }
        // Grow outward in rings, in mirrored local coordinates. A lost site
        // opens its old slot again. Separate reactors to avoid chain blasts.
        V center=k==Yard?g.harbor[post.seat]:base;
        float dx=base.x<g.nav.middle.x?10.f:-10.f;
        float dz=(base.z>g.nav.middle.z?1.f:-1.f)*(k==Yard?12.f:10.f);
        for(int r=k==Yard?0:1;r<=5;++r){
            for(int z=-r;z<=r;++z)for(int x=-r;x<=r;++x){
                if(max(abs(x),abs(z))!=r)continue;
                V p=center+V{dx*x,dz*z};
                if(!idle&&sq(p-base)>reactorReach*reactorReach)continue;
                if(build(k,p))return true;
            }
        }
        return false;
    };
    // Each successful order consumes its builder. Predict the load from
    // unfinished structures to avoid ordering duplicate emergency power.
    for(int n=0;n<max(1,min(idle,hard?3:easy?1:2));++n){
        auto request=[&](Kind k,int target){
            if(save||sites[k]>=target||!place(k))return false;
            ++sites[k];++projects;
            capacity+=supply(k)-drain(k);
            return true;
        };
        if(capacity<reserve&&request(Power,sites[Power]+1))continue;
        if(!idle)break;
        if(request(Mine,1)||request(Factory,1)||request(Mine,3)||
           request(Field,1)||request(Yard,1)||request(Mine,5)||request(Core,1)||
           request(Radar,1)||request(Flak,1)||request(ShieldHub,1))continue;
        // Expand industry with the ore supply. Leave time and money for the
        // first patrols before committing workers to distant ore deposits.
        if(request(Factory,min(hard?6:easy?3:5,1+sites[Mine]/4))||
           request(Field,min(hard?4:easy?2:3,1+sites[Mine]/6))||
           request(Yard,g.beacons.size()>5?1+sites[Mine]/8:1)||
           request(Depot,1)||request(Turret,1)||request(Mine,mineGoal)||
           request(Flak,3)||request(Turret,3))continue;
        break;
    }
    return projects>0;
}

// Only the main AI directs research. Keep two conventional lines, finish
// their current jobs, and fund the conversion and first vehicle together.
static bool researchColossal(Game& g,const CommandWing& post,Roster& army){
    auto& grid=g.team[post.side];
    Entity *lab=nullptr,*factory=nullptr,*core=nullptr,*reactor=nullptr,*hq=nullptr;
    int lines=0;
    for(auto& e:g.all)if(post.owns(e)&&e.up()&&!e.reboot&&e.disabledUntil<=g.ticks){
        if(e.experimental){lab=&e;continue;}
        if(e.k==HQ)hq=&e;
        if(e.k==Core&&(!core||e.tier>core->tier))core=&e;
        if(e.k==Power&&(!reactor||e.tier>reactor->tier))reactor=&e;
        if(e.k==Factory&&!e.repeat&&e.fabrication.empty()){
            ++lines;
            if(!factory||e.tier>factory->tier||(e.tier==factory->tier&&e.queue.empty()))factory=&e;
        }
    }
    if(!lab&&lines<3)return false;
    // Buy at most one prerequisite tier this turn. Never queue an unpaid
    // upgrade or consume the reserve kept for replacing ordinary losses.
    auto promote=[&](Entity* site){
        return site&&!site->upgradePending&&grid.metal>=1200+site->upgradeCost()&&
            (!g.career.enabled||grid.crystals>=crystalCost(*site))&&g.upgrade(*site,true).empty();
    };
    if(grid.hqTier<3)return promote(hq);
    if(grid.coreTier<3)return promote(core);
    if(!grid.advancedPower)return promote(reactor);
    if(!lab&&factory->tier<3)return promote(factory);
    // The single experimental berth can launch even at the ordinary AI
    // recruitment target. The normal power check still applies to the order.
    if((lab&&!lab->queue.empty())||army.total>post.limit)return false;
    Kind k=post.seat%2?Arty:Tank;
    if(grid.freePower()<8+prototypePower(k)+(lab?0:conversionPower)||
       grid.metal<1200+prototype(k).cost+(lab?0:conversionCost))return false;
    if(!lab){
        if(!g.convertFactory(*factory,true).empty())return false;
        lab=factory;
    }
    if(!g.enqueue(*lab,k).empty())return false;
    army.include(k);
    return true;
}

static void recruitColossal(Game& g,const CommandWing& post,float save,Roster& army,int style){
    int s=post.side;
    const auto& t=g.team[s];
    const int limit=post.limit;
    const bool easy=g.difficulty==Difficulty::Easy;
    // Several lines can finish in the same decision. Rotate each branch's
    // composition by orders committed rather than by elapsed time.
    static constexpr Kind land[]={Raider,Tank,Truck,Tank,Raider,Arty,Tank,ShieldPack,Vanguard,Tank,Truck,Fortress};
    static constexpr Kind sea[]={Cruiser,Boat,Sub,Boat,Ship,Cruiser,Kraken,GhostSub};
    static constexpr Kind air[]={Gunship,Jet,Gunship,Bomber,Phantom,Jet,Gunship,Swarm,Valkyrie};
    int airTarget=limit/(style==Vale?3:4);
    int fleetTarget=g.beacons.size()>5?limit/(style==Ibis?4:6):min(6,limit/5);
    int groundTarget=limit-fleetTarget-airTarget;
    // Busy cheap lines can consume every metal tick. Bank the first landing
    // and a flagship between waves. The allied wing leaves unique units to
    // the player and has separate orders for its own troops.
    bool crossing=g.nav.colossal&&army.total>=16&&army.total+5<=limit&&
        !army.count[Ferry]&&!g.armies[s].trained[Ferry];
    Kind special=!post.wing&&army.total>=36&&army.total<limit?army.flagshipPlan(g,s,style):MeshCount;
    if(crossing||special!=MeshCount){
        Kind line=crossing||special==Tempest?Field:special==Behemoth?Factory:Yard;
        TrainingOrder job=crossing?TrainingOrder{Ferry,0,false,0,true,0,{Tank,Tank,Truck,Tank}}:TrainingOrder{special,0};
        for(auto& e:g.all)if(post.owns(e)&&e.k==line&&!e.experimental&&e.up()&&e.queue.empty()){
            if(t.freePower()<post.power+job.power()||t.metal<save+job.cost())save+=job.cost();
            else if(g.enqueue(e,job.kind,false,job.loaded,job.cargo).empty()){
                army.include(job.kind);
                for(auto passenger:job.cargo)army.include(passenger);
            }
            break;
        }
    }
    for(auto& e:g.all){
        if(army.total>=limit)break;
        if(!post.owns(e)||!e.up()||!e.canShare()||!e.queue.empty()||e.disabledUntil>g.ticks)continue;
        Kind k;
        if(e.k==Factory&&army.ground<groundTarget)k=land[army.ground%std::size(land)];
        else if(e.k==Field&&army.air<airTarget)k=air[army.air%std::size(air)];
        else if(e.k==Yard&&army.sea<fleetTarget)k=sea[army.sea%std::size(sea)];
        else continue;
        if(!t.core&&heavy(k))k=product(e.k,0);
        Kind capital=e.k==Factory?Behemoth:e.k==Field?Tempest:Leviathan;
        if(!post.wing&&!easy&&t.core&&army.total>=24&&!army.count[capital]&&t.metal>=save+spec[capital].cost&&
           t.freePower()>=post.power+drain(capital))k=capital;
        else if(e.k!=Factory&&army.total>=12&&army.total+5<=limit){
            // Buy the beachhead and transport together. Never leave a
            // passenger waiting on a disconnected coast for an empty ferry.
            Kind hull=e.k==Field?Ferry:LandingShip;
            TrainingOrder lift{hull,e.id,false,0,true,0,{Tank,Tank,Truck,Tank}};
            if(army.count[hull]<(easy?1:3)&&t.metal>=save+lift.cost()&&t.freePower()>=post.power+lift.power()&&
               g.enqueue(e,hull,false,true,lift.cargo).empty()){
                army.include(hull);
                for(auto passenger:lift.cargo)army.include(passenger);
                continue;
            }
        }
        k=army.adapt(g.difficulty,e.k,k);
        if(t.metal>=save+spec[k].cost&&t.freePower()>=post.power+drain(k)&&g.enqueue(e,k).empty())army.include(k);
    }
}

static void playColossal(Game& g,const CommandWing& post,V base){
    int s=post.side;
    // Compute lanes once per outpost, never once per unit. A ship can help
    // from the outer shore of a large island even if it cannot capture it.
    struct Approach {
        V sea{};
        int land=0,reef=0,water=0;
        int rivals=0,strength=0,air=0;
        bool landing=false,offshore=false;
    };
    const int count=int(g.beacons.size());
    const auto& nav=g.nav;
    int local=0;
    auto region=[&](Domain d,V p){return nav.regions[d][nav.cell(p)];};
    std::array<Approach,maxOutposts> posts{};
    for(int i=0;i<count;++i){
        const auto& b=g.beacons[i];
        auto& a=posts[i];
        if(sq(b.p-base)<sq(g.beacons[local].p-base))local=i;
        a.land=region(Land,b.p);a.reef=region(Reef,b.p);
        a.landing=a.land&&a.land!=region(Land,base);
        if(g.access(Boat,g.harbor[post.seat],b.p,Beacon::radius,&a.sea)==Access::Direct)
            a.water=region(Sea,a.sea);
        else if(a.landing){
            a.sea=nav.snap(b.p,Sea);
            a.water=region(Sea,a.sea);
            a.offshore=true;
        }
        for(int other=0;other<g.players;++other)if(other!=s)
            a.rivals=max(a.rivals,b.weight[other]);
    }
    Entity* threat=nullptr;
    for(auto& e:g.all){
        if(!e.up())continue;
        if(e.side!=s){
            if(e.type().damage&&g.seen(e,s)==2&&sq(e.p-base)<50*50&&
                (!threat||sq(e.p-base)<sq(threat->p-base)))threat=&e;
            continue;
        }
        if(!trainedUnit(e.k)||e.orders.empty())continue;
        const auto& order=e.orders.front();
        if(order.beacon>=0)posts[order.beacon].strength+=captureWeight(e.k);
        else if(e.plane()){
            for(int i=0;i<count;++i)if(sq(g.beacons[i].p-order.p)<100)++posts[i].air;
        }
    }
    int guards=0;
    const int wave=clamp(g.team[s].units/count,3,14);
    const int rival=g.frontierLeader>=0&&g.frontierLeader<g.players&&g.frontierLeader!=s?
        g.frontierLeader:(s+1)%g.players;
    for(auto& e:g.all){
        if(!post.owns(e)||!e.up()||!trainedUnit(e.k)||e.k==Engineer||e.boarding()||e.fetch||e.wave||e.partner||
            e.hasDrop||e.returning||e.inbound())continue;
        if(!e.orders.empty())continue; // Finish the assignment, including long trips.
        if(!e.loading&&threat&&guards<8&&sq(e.p-base)<80*80&&g.canHit(e,*threat)&&
           g.command(e,threat->p,false,threat->id)){++guards;continue;}
        if(e.k==Ferry&&!e.loading)continue;
        // A raid uses the public start, never a hidden current HQ location.
        if(!e.loading&&e.plane()&&g.difficulty!=Difficulty::Easy&&g.team[s].units>=40&&
           (e.k==Bomber||(e.id%5==0&&e.type().damage))){
            V target=nav.home(g.seat(rival,post.wing))+unit(e.id*2.4f)*8;
            if(sq(e.p-target)>36)g.command(e,target);
            continue;
        }
        Domain d=e.type().domain;
        int origin=d==Land||d==Reef||d==Sea?region(d,e.p):0;
        int goal=-1;
        float best=-1e9f;
        for(int i=0;i<count;++i){
            auto& a=posts[i];
            const auto& b=g.beacons[i];
            if((d==Land&&(!origin||origin!=a.land))||
               (d==Reef&&(!origin||origin!=a.reef))||
               (d==Sea&&(!origin||origin!=a.water))||(e.loading&&!a.land))continue;
            float distance=dist(e.p,b.p);
            bool own=b.owner==s;
            float score=-distance/(e.plane()?10.f:6.f);
            if(e.loading&&a.landing)score+=120;
            if(e.plane()&&!e.loading){
                score+=(a.rivals?100:0)+6*min(8,a.strength)-32*a.air;
            }else{
                int need=min(2*wave,a.rivals)+(own?max(2,wave/3):wave);
                score+=(a.strength<need?100:0)-12*max(0,a.strength-need);
                if(!own)score+=b.owner<0?65:50;
                if(a.rivals&&own)score+=70;
                if(i==local)score+=26;
                if(g.orbit.owner<0&&g.orbit.active(g.ticks)&&i==g.orbit.site(g))score+=55;
            }
            if(distance<Beacon::radius)score+=22;
            if(b.owner==rival)score+=27;
            if(score>best){best=score;goal=i;}
        }
        if(goal<0)continue;
        const auto& b=g.beacons[goal];
        auto& a=posts[goal];
        if(e.loading){
            if(g.deliver(e,b.p,goal).empty())a.strength+=6;
            continue;
        }
        if(e.plane())++a.air;
        else a.strength+=captureWeight(e.k);
        bool hold=sq(e.p-b.p)<Beacon::radius*Beacon::radius;
        e.setStance(hold&&b.owner==s?Stance::Defense:e.type().damage?Stance::Attack:Stance::Balanced);
        if(hold)continue;
        if(d==Sea&&a.offshore){
            if(sq(e.p-a.sea)>9)g.command(e,a.sea);
        }else{
            V slot=b.p+unit(e.id*2.4f)*(2.f+float(e.id%5));
            g.command(e,slot,false,0,false,goal);
        }
    }
}

static void runFront(Game& g,int s,int wing,int style){
    auto& grid=g.team[s];
    const bool easy=g.difficulty==Difficulty::Easy,hard=g.difficulty==Difficulty::Hard;
    const bool allied=wing&&!g.bots[s];
    // Budget each headquarters separately. Eight-seat games keep the
    // same total potential force in free-for-all and team formats.
    int budget=g.nav.colossal?(easy?96:hard?224:160):frontierLimitFor(g.difficulty);
    int limit=g.eight?(easy?56:hard?112:80):budget/g.teamSize();
    // Shared command uses one treasury. Reserve the player's starting share,
    // then a growing stockpile as the base develops. Protect expensive orders.
    float bank=allied?max(float(g.rules.metal),min(float(nukeCost),grid.income*36.f)):0;
    int reserve=allied?clamp(grid.cap/12,6,nukePower):0;
    if(allied&&grid.nuke.stage==NukeStage::Pending){
        bank=max(bank,float(nukeCost));reserve=nukePower;
    }
    bool research=g.nav.colossal&&!wing&&g.bots[s]&&!easy&&g.time>=600&&
        (!g.rules.minutes||g.time+120<g.rules.minutes*60)&&grid.units>=36&&grid.core&&
        grid.income>=48*g.rate()&&grid.metal>=1800&&!grid.powerWait;
    // Include units in transit and jobs in progress. A disabled lab still
    // occupies the side's single experimental slot.
    if(research)for(const auto& e:g.all)if(e.side==s&&e.hp>0&&e.experimental&&
        (e.k!=Factory||e.wing||!e.up()||e.disabledUntil>g.ticks||(!e.queue.empty()&&grid.labReady())))research=false;
    CommandWing post{s,g.seat(s,wing),limit,wing,bank,reserve,research};
    V base=g.nav.home(post.seat);
    Entity* hq=nullptr;
    int workers=0;
    bool industry=false;
    for(auto& e:g.all)if(post.owns(e)&&e.up()){
        if(e.k==HQ)hq=&e;
        if(e.k==Engineer)++workers;
        if(e.k==Factory&&!e.experimental)industry=true;
    }
    if(!hq)return;
    Roster army(g,s,wing);
    int crew=g.nav.colossal&&industry?(easy?4:hard?8:6):2;
    if(workers<crew&&army.total<post.limit&&hq->queue.empty()&&
       (!workers||(grid.freePower()>post.power+1&&grid.metal>=bank+spec[Engineer].cost+spec[Mine].cost))&&
       (!allied||(grid.freePower()>post.power&&grid.metal>=bank+spec[Engineer].cost))&&
       g.enqueue(*hq,Engineer).empty())army.include(Engineer);
    bool busy=hq->pendingSite();
    for(auto& e:g.all)if(post.owns(e)&&e.progress<1&&e.builder==hq->id)busy=true;
    auto builder=[&](Kind k,V p)->Entity*{
        if(k==Power&&hq->fixed&&!busy&&dist(hq->p,p)<=reactorReach)return hq;
        Entity* nearest=nullptr;
        for(auto& e:g.all)if(post.owns(e)&&e.k==Engineer&&e.up()&&e.orders.empty()&&!e.partner&&!e.wave&&
            (!nearest||sq(p-e.p)<sq(p-nearest->p)))nearest=&e;
        if(nearest)return nearest;
        if(!hq->reboot&&hq->builds()&&hq->orders.empty()&&dist(p,base)<=15&&g.nav.coast(p)>0)return hq;
        return nullptr;
    };
    for(auto& e:g.all)if(post.owns(e)&&e.progress<1&&!g.siteBuilder(e)){
        auto* b=builder(e.k,e.p);
        if(!b||(!b->fixed&&!g.command(*b,e.p,false,e.id)))continue;
        e.builder=b->id;
        if(b->fixed)busy=true;
    }
    auto build=[&](Kind k,V p){
        auto* worker=builder(k,p);
        if(!worker||!g.place(*worker,k,p,true).empty())return false;
        if(worker->fixed)busy=true;
        return true;
    };
    float save=0;
    bool placed=developColossal(g,post,build,save);
    bool investing=research&&!placed&&!save&&researchColossal(g,post,army);
    if(!investing&&!allied&&!easy&&!placed&&!save&&grid.metal>bank+700&&g.time>150){
        for(auto& e:g.all)if(post.owns(e)&&e.up()&&e.tier<(hard?3:2)&&
           (e.k==HQ||e.k==Core||e.canShare())&&grid.metal>=bank+500+e.upgradeCost()&&
           (!g.career.enabled||grid.crystals>=crystalCost(e))&&g.upgrade(e,wing!=0).empty())break;
    }
    recruitColossal(g,post,bank+save,army,style);
    playColossal(g,post,base);
}

void Game::supportWing(int s,int wing){
    if(!teams||mode!=MatchMode::Frontier||s<0||s>=players||wing<1||wing>=teamSize()||(!bots[s]&&!allyAuto))return;
    runFront(*this,s,wing,career.enabled?rivalAt(career.rival,s):StandardRival);
}
