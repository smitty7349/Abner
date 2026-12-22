// Included by ai.cpp. Large fronts have separate construction and dispatch
// priorities but pay through the same site, queue and power checks.
struct CommandWing {
    int side,seat,limit,wing;
    float bank;
    int power;
    bool research;
    bool project;
    int style;
    bool owns(const Entity& e)const{return e.side==side&&e.wing==wing&&e.hp>0;}
};
template<class Build>
static bool developColossal(Game& g,const CommandWing& post,const Roster& army,Build& build,float& save){
    int s=post.side;
    const auto& grid=g.team[s];
    auto plan=commanderStrategy(g,s,post.wing);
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
    if(post.project)reserve=max(reserve,post.power+conversionPower+prototypePower(Arty));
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
        if(k==doctrines[int(plan)].investment&&(k==Radar||k==Depot))
            center+=norm(g.nav.middle-base)*14.f;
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
        if(request(Mine,1))continue;
        if(!post.project){
            Kind priority=army.missingLine(g,sites);
            if(priority==MeshCount)priority=investment(g,s,sites);
            if(priority==MeshCount)priority=nextOpening(g,sites);
            if(priority==MeshCount)priority=strategySite(plan,sites);
            if(priority!=MeshCount&&request(priority,sites[priority]+1))continue;
        }
        if(request(Factory,1)||request(Mine,3))continue;
        if(post.project){
            if(request(Core,1)||request(Power,1)||request(Mine,5))continue;
            break;
        }
        if((post.style==Ibis&&request(Yard,1))||
           (post.style==Orin&&request(Flak,1))||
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

// Automatic research keeps two conventional lines. An explicit directive
// can convert a wing's only factory and must preserve the human reserve.
static bool researchColossal(Game& g,const CommandWing& post,Roster& army){
    auto& grid=g.team[post.side];
    auto& order=g.directives.orders[post.wing];
    Kind k=post.project?(order.task==Directive::Skyfall?Arty:Tank):post.seat%2?Arty:Tank;
    if(post.project&&order.reply==Reply::Training){
        auto* lab=g.get(order.focus);
        if(!lab||!post.owns(*lab)||!lab->experimental)signal(g,order,Reply::Lost);
        else if(lab->queue.empty()||lab->queue.front().kind!=k)signal(g,order,Reply::Blocked);
        else order.arrival=g.producing(*lab)?g.ticks+int(ceilf(g.queueSeconds(*lab,1)*ticksPerSecond)):0;
        return false;
    }
    Entity *lab=nullptr,*factory=nullptr,*core=nullptr,*reactor=nullptr,*hq=nullptr;
    int lines=0;
    for(auto& e:g.all)if(post.owns(e)&&e.up()&&!e.reboot&&e.disabledUntil<=g.ticks){
        if(e.experimental){if(e.k==Factory&&e.queue.empty())lab=&e;continue;}
        if(e.k==HQ)hq=&e;
        if(e.k==Core&&(!core||e.tier>core->tier))core=&e;
        if(e.k==Power&&(!reactor||e.tier>reactor->tier))reactor=&e;
        if(e.k==Factory&&!e.repeat&&e.fabrication.empty()){
            ++lines;
            if(!factory||e.tier>factory->tier||(e.tier==factory->tier&&e.queue.empty()))factory=&e;
        }
    }
    if(!lab&&lines<(post.project?1:3))return false;
    float floor=post.project?post.bank:1200.f;
    int power=post.project?post.power:8;
    // Buy at most one prerequisite tier this turn. Never queue an unpaid
    // upgrade or consume the reserve kept for replacing ordinary losses.
    auto promote=[&](Entity* site){
        return site&&!site->upgradePending&&grid.metal>=floor+site->upgradeCost()&&
            (!g.career.enabled||grid.crystals>=crystalCost(*site))&&g.upgrade(*site,true).empty();
    };
    if(grid.hqTier<3)return promote(hq);
    if(grid.coreTier<3)return promote(core);
    if(!grid.advancedPower)return promote(reactor);
    if(!lab&&factory->tier<3)return promote(factory);
    // The single experimental berth can launch even at the ordinary AI
    // recruitment target. The normal power check still applies to the order.
    if(!post.project&&army.total>post.limit)return false;
    if(post.project)signal(g,order,Reply::Funding);
    if(grid.freePower()<power+prototypePower(k)+(lab?0:conversionPower)||
       grid.metal<floor+prototype(k).cost+(lab?0:conversionCost))return false;
    if(!lab){
        if(!g.convertFactory(*factory,true).empty())return false;
        factory->wing=post.wing;
        lab=factory;
    }
    if(!g.enqueue(*lab,k).empty()){
        if(post.project)signal(g,order,Reply::Blocked);
        return false;
    }
    if(post.project){
        order.focus=lab->id;
        order.arrival=g.ticks+int(ceilf(g.queueSeconds(*lab,1)*ticksPerSecond));
        signal(g,order,Reply::Training);
    }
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
    auto plan=commanderStrategy(g,s,post.wing);
    int airTarget=limit/((style==Vale||army.siege||plan==Strategy::AirMarshal)?3:4);
    int fleetTarget=g.beacons.size()>5?limit/(style==Ibis||plan==Strategy::Admiral?4:6):min(6,limit/5);
    if(army.armor>=4||army.subs>=4)airTarget=max(airTarget,limit/3);
    if(army.fleet+army.offshore>=4)fleetTarget=max(fleetTarget,limit/4);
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
        for(auto& e:g.all)if(post.owns(e)&&e.k==line&&!e.experimental&&e.up()&&e.queue.empty()&&e.disabledUntil<=g.ticks){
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
        if(e.k==Factory&&army.ground>=3){
            if(style==Vale&&army.count[Raider]*3<army.ground)k=Raider;
            if(style==Orin&&army.count[ShieldPack]*7<army.ground)k=ShieldPack;
        }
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
        k=army.choose(g,e,k,save,post.power);
        if(t.metal>=save+spec[k].cost&&t.freePower()>=post.power+drain(k)&&g.enqueue(e,k).empty())army.include(k);
    }
}

// Commit a small, reachable detachment. Hit only identified weapons, never
// read the type or current position of a radar blip for a counterattack.
static void respondToThreats(Game& g,int side,int wing){
    Entity* siege=nullptr;
    V base=g.nav.home(g.seat(side,wing));
    if(g.difficulty!=Difficulty::Easy)for(auto& e:g.all){
        if(e.side==side||g.ceasefire(e.side,side)||!e.up()||g.seen(e,side)!=2||!e.experimental||(e.k!=Arty&&e.k!=Tank))continue;
        if(!siege||(e.k!=siege->k?e.k==Arty:sq(e.p-base)<sq(siege->p-base)))siege=&e;
    }
    // Peel a small local screen off the march when a raid is identified.
    // Do not divert a flag carrier, an assigned ally or a convoy escort.
    Entity* raid=nullptr;
    if(!siege&&!g.convoy.active()&&g.difficulty!=Difficulty::Easy&&g.mode!=MatchMode::Flags){
        float closest=32*32;
        for(auto& e:g.all){
            if(e.side==side||g.ceasefire(e.side,side)||!e.up()||g.seen(e,side)!=2||!trainedUnit(e.k)||!e.type().damage)continue;
            float d=sq(e.p-base);
            if(d<closest){closest=d;raid=&e;}
        }
    }
    if(!siege&&!raid&&!g.convoy.active())return;
    auto& order=g.directives.orders[wing];
    vector<Entity*> available;
    for(auto& e:g.all){
        if(e.side!=side||e.wing!=wing||!responsive(g,e)||e.orders.size()>1||g.pact.assigned(e.id,g.ticks)||
           (!side&&order.contains(e.id)))continue;
        if(raid){
            if(sq(e.p-base)>45*45||!g.canHit(e,*raid))continue;
            if(!e.orders.empty()&&e.orders.front().focus&&e.orders.front().focus!=raid->id)continue;
        }else if(!e.plane()&&e.k!=Leviathan&&e.k!=Raider&&e.type().domain!=Sea&&e.k!=Arty)continue;
        available.push_back(&e);
    }
    auto send=[&](V point,int count,Entity* target){
        auto priority=[&](const Entity& u){
            int eta=travelTicks(u,point);
            if(!raid)return eta;
            if(!u.orders.empty()&&u.orders.front().focus==raid->id)return -1;
            bool specialist=raid->plane()?u.k==Truck||u.k==Jet:
                submarine(raid->k)?u.k==Boat||u.k==Gunship:
                raid->k==Arty?u.k==Raider||u.k==Gunship:
                g.targetClass(*raid)==OnWater?submarine(u.k):u.k==Gunship||u.k==Tank;
            return eta+(specialist?0:4*ticksPerSecond);
        };
        std::stable_sort(available.begin(),available.end(),[&](auto* a,auto* b){
            return priority(*a)<priority(*b);
        });
        for(auto it=available.begin();count&&it!=available.end();){
            auto& u=**it;
            V slot{};
            if(raid&&!u.orders.empty()&&u.orders.front().focus==raid->id){--count;++it;continue;}
            if(target){
                if(!g.canHit(u,*target)||(!u.plane()&&dist(u.p,point)>u.type().range&&
                   !canRespond(g,u,point,2))){++it;continue;}
                slot=point;
            }else if(!canRespond(g,u,point,10,&slot)){++it;continue;}
            u.setStance(target||side!=g.convoy.side?Stance::Attack:Stance::Defense);
            if(g.command(u,slot,false,target?target->id:0)){
                it=available.erase(it);--count;
            }else ++it;
        }
    };
    if(raid)send(raid->p,g.difficulty==Difficulty::Hard?2:1,raid);
    if(siege)send(siege->p,g.difficulty==Difficulty::Hard?4:2,siege);
    if(g.convoy.active()&&!g.ceasefire(g.convoy.side,side))send(g.convoy.position(g),g.convoy.side==side?4:3,nullptr);
}

static void playColossal(Game& g,const CommandWing& post,V base){
    int s=post.side;
    auto plan=commanderStrategy(g,s,post.wing);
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
            if(!g.ceasefire(s,e.side)&&g.seen(e,s)==2&&e.type().damage&&sq(e.p-base)<50*50&&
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
    const bool behind=g.frontierLeader==rival&&g.time>300&&
        g.team[rival].outpostTicks-g.team[s].outpostTicks>60*ticksPerSecond;
    for(auto& e:g.all){
        if(!post.owns(e)||!e.up()||!trainedUnit(e.k)||e.k==Engineer||e.boarding()||e.fetch||e.wave||e.partner||
            e.hasDrop||e.returning||e.inbound())continue;
        if(!e.orders.empty()||g.pact.assigned(e.id,g.ticks))continue; // Finish long trips and requests.
        if(!s&&g.directives.orders[post.wing].contains(e.id))continue;
        if(raidInfrastructure(g,e,plan))continue;
        if(!s&&post.wing&&g.voyage.index==teamCampaign&&g.convoy.enabled&&g.ticks<Convoy::first&&
           e.k==LandingShip&&e.loading&&g.convoy.beach>=0&&
           g.deliver(e,g.beacons[g.convoy.beach].p,g.convoy.beach).empty())continue;
        if(!e.loading&&threat&&guards<8&&sq(e.p-base)<80*80&&g.canHit(e,*threat)&&
           g.command(e,threat->p,false,threat->id)){++guards;continue;}
        if(e.k==Ferry&&!e.loading)continue;
        // A raid uses the public start, never a hidden current HQ location.
        if(!behind&&!e.loading&&!g.ceasefire(s,rival)&&e.plane()&&g.difficulty!=Difficulty::Easy&&g.team[s].units>=40&&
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
            float score=-distance/(e.plane()?10.f:6.f)+rallyBias(g,e,b.p,base);
            score+=priorityAt(g,plan,e,b,a.rivals,base);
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
            if(post.style==Orin&&own&&a.rivals)score+=45;
            if(post.style==Vale&&b.owner<0&&!a.strength)score+=32;
            if(post.style==Ibis&&a.landing&&!own)score+=33;
            // Contest winnable points when behind. Support occupied posts
            // with aircraft, then switch lanes if enough troops are en route.
            if(behind&&b.owner==rival&&a.strength<wave&&a.rivals<=wave+3)
                score+=120-6*a.rivals;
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
        e.setStance(hold&&b.owner==s?Stance::Defense:marchingStance(g,e));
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
    const bool allied=wing&&!s&&!g.bots[s];
    // Budget each headquarters separately. Eight-seat games keep the
    // same total potential force in free-for-all and team formats.
    int budget=g.nav.colossal?(easy?96:hard?224:160):frontierLimitFor(g.difficulty);
    int limit=g.eight?(easy?56:hard?112:80):budget/g.teamSize();
    // Shared command uses one treasury. Reserve the player's starting share,
    // then a growing stockpile as the base develops. Protect expensive orders.
    auto& assignment=g.directives.orders[wing];
    bool project=allied&&assignment.active()&&assignment.project();
    auto budgetFloor=allied?allyBudget(g):AllyBudget{};
    float bank=float(budgetFloor.metal);
    int reserve=budgetFloor.power;
    // Construction becomes a live load on completion. Count all unfinished
    // allied sites before buying more units. New reactors count only once up.
    if(allied)for(auto& e:g.all)if(!e.side&&e.wing&&e.hp>0&&e.progress<1)reserve+=drain(e.k);
    if(allied&&!project)for(auto& a:g.directives.orders)if(a.active()&&a.project()&&a.reply!=Reply::Training){
        bank+=conversionCost+prototype(a.task==Directive::Skyfall?Arty:Tank).cost;
        reserve+=conversionPower+prototypePower(a.task==Directive::Skyfall?Arty:Tank);
        break;
    }
    bool research=g.nav.colossal&&!wing&&g.bots[s]&&!easy&&g.time>=600&&
        (!g.rules.minutes||g.time+120<g.rules.minutes*60)&&grid.units>=36&&grid.core&&
        grid.income>=48*g.rate()&&grid.metal>=1800&&!grid.powerWait;
    // Include units in transit and jobs in progress. A disabled lab still
    // occupies the side's single experimental slot.
    if(research)for(const auto& e:g.all)if(e.side==s&&e.hp>0&&e.experimental&&
        (e.k!=Factory||e.wing||!e.up()||e.disabledUntil>g.ticks||(!e.queue.empty()&&grid.labReady())))research=false;
    CommandWing post{s,g.seat(s,wing),limit,wing,bank,reserve,research,project,style};
    V base=g.nav.home(post.seat);
    Entity* hq=nullptr;
    int workers=0;
    bool industry=false;
    for(auto& e:g.all)if(post.owns(e)&&e.up()){
        if(e.k==HQ)hq=&e;
        if(e.k==Engineer)++workers;
        if(e.k==Factory&&!e.experimental)industry=true;
    }
    if(!hq){
        if(allied&&assignment.active())standDown(g,wing,Reply::Lost);
        return;
    }
    Roster army(g,s,wing);
    int crew=g.nav.colossal&&industry?(easy?4:hard?8:6):max(2,openingCrew(g));
    if(workers<crew&&army.total<post.limit&&hq->queue.empty()&&hq->disabledUntil<=g.ticks&&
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
        if(allied&&drain(k)&&grid.freePower()<post.power+drain(k))return false;
        auto* worker=builder(k,p);
        if(!worker||!g.place(*worker,k,p,true).empty())return false;
        if(allied)post.power+=drain(k);
        if(worker->fixed)busy=true;
        return true;
    };
    float save=0;
    if(project)researchColossal(g,post,army);
    bool placed=developColossal(g,post,army,build,save);
    bool investing=research&&!placed&&!save&&researchColossal(g,post,army);
    if(!investing&&!allied&&!easy&&!placed&&!save&&grid.metal>bank+700&&g.time>150&&
       !learnedUpgrade(g,s,wing,bank+500)){
        for(auto& e:g.all)if(post.owns(e)&&e.up()&&e.tier<(hard?3:2)&&
           (e.k==HQ||e.k==Core||e.canShare())&&grid.metal>=bank+500+e.upgradeCost()&&
           (!g.career.enabled||grid.crystals>=crystalCost(e))&&g.upgrade(e,wing!=0).empty())break;
    }
    if(!placed&&!save&&!investing&&!project&&industry)prospectRare(g,s,wing);
    if(!project||assignment.reply==Reply::Training)
        recruitColossal(g,post,bank+save,army,style);
    army.investigate(g,s,wing);
    playColossal(g,post,base);
    respondToThreats(g,s,wing);
}

void Game::supportWing(int s,int wing){
    if(!teams||mode!=MatchMode::Frontier||s<0||s>=players||wing<1||wing>=teamSize()||(!bots[s]&&!allyAuto))return;
    runFront(*this,s,wing,strategy(*this,s,wing));
}
