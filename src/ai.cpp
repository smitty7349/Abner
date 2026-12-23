#include "game.h"
#include "dominion.h"
#include "templates.h"
namespace riven {
#include "counterplay.h"
#include "strategy_ai.h"
// One snapshot per decision, updated as each production line makes a choice.
// A radar blip does not tell the AI which type of unit is approaching.
struct Roster : Opposition {
    int total=0,ground=0,air=0,sea=0;
    std::array<int,MeshCount> count{},coverage{};
    void include(Kind k){
        ++total;++count[k];++coverage[k];
        if(spec[k].domain==Air)++air;
        else if(spec[k].domain==Sea)++sea;
        else if(k!=Engineer)++ground;
    }
    vector<V> pings;
    Roster(Game& g,int side,int wing=0){
        for(const auto& e:g.all)if(e.hp>0){
            if(e.side==side){
                // Share coverage and committed orders across HQs. Each wing
                // still has its own force limit, transport plan and style.
                if(e.wing!=wing){
                    if(trainedUnit(e.k))++coverage[e.k];
                    for(const auto& job:e.queue){
                        ++coverage[job.kind];
                        for(Kind k:job.cargo)++coverage[k];
                    }
                    continue;
                }
                if(trainedUnit(e.k))include(e.k);
                for(auto& job:e.queue){
                    include(job.kind);
                    if(g.nav.colossal||g.teams)for(Kind passenger:job.cargo)include(passenger);
                }
            }else if(!g.ceasefire(side,e.side)){
                const int sight=g.seen(e,side);
                if(sight==2&&e.up())observe(g,e);
                if(sight==1&&e.active())pings.push_back(e.p);
                // The same decoy is drawn on the player's radar. Once in
                // the list, no ping carries an entity ID, class or origin.
                V decoy;
                if(e.k==GhostSub&&g.falseContact(e,side,decoy))pings.push_back(decoy);
            }
        }
        remember(g,side);
    }
    // Probe a nearby radar return with one available scout. After a recent
    // sighting the wing searches farther, still aiming at the ping alone.
    Entity* investigate(Game& g,int side,int wing)const{
        const auto& history=g.recon[side].count;
        bool alert=std::any_of(history.begin(),history.end(),[](int n){return n>0;});
        // Even with a blank radar, send an early available scout along
        // an approach to a public start. Never follow the opponent's HQ.
        bool patrol=pings.empty();
        if(patrol&&(alert||g.difficulty==Difficulty::Easy||g.time*g.rate()>240))return nullptr;
        int rival=(side+1+wing%(g.players-1))%g.players;
        V route=g.nav.middle*.45f+g.nav.home(rival)*.55f;
        float radius=alert?80.f:48.f,best=radius*radius;
        Entity* scout=nullptr;
        V point{};
        for(auto& u:g.all){
            if(u.side!=side||u.wing!=wing||(u.k!=Jet&&u.k!=Sweeper)||!u.up()||u.disabledUntil>g.ticks||g.pact.assigned(u.id,g.ticks)||
               !u.orders.empty()||u.partner||u.wave||u.returning||u.fetch||u.loading||
               (!side&&g.directives.orders[wing].contains(u.id)))continue;
            if(patrol){
                if(sq(route-u.p)<25||sq(u.p-g.nav.home(g.seat(side,wing)))>45*45)continue;
                // On very large maps a slow ground scout should cover a
                // nearby approach instead of chasing a distant jet route.
                if(u.k==Sweeper&&sq(u.p-route)>100*100)continue;
                if(!scout||u.k==Jet){scout=&u;point=route;}
                continue;
            }
            for(V p:pings)if(float d=sq(p-u.p);d<best){
                best=d;scout=&u;point=p;
            }
        }
        return scout&&g.command(*scout,point)?scout:nullptr;
    }
    // Give an established career fleet a single support sub. Queued ships
    // are already in this snapshot, so a second yard won't duplicate it.
    bool needsSupport(const Game& g,const Side& team,float save)const{
        return g.career.enabled&&sea>0&&!count[Sub]&&team.core&&
            team.metal>=save+spec[Sub].cost&&team.freePower()>=drain(Sub);
    }
    // Prefer one flagship for a mature economy. A rival that spends its
    // last metal on a cheap scout every turn will never afford one.
    Kind flagshipPlan(const Game& g,int side,int style)const{
        const auto& t=g.team[side];
        if(g.difficulty==Difficulty::Easy||!t.core||t.units<7||t.income<7||g.time<230)return MeshCount;
        if(g.rules.minutes&&g.rules.minutes*60-g.time<150)return MeshCount;
        for(Kind k:{Leviathan,Behemoth,Tempest})
            if(count[k]||g.armies[side].trained[k])return MeshCount;
        if(style)return style==Ibis?Leviathan:style==Vale?Tempest:Behemoth;
        if(!side&&g.career.enabled&&g.career.faction){
            auto unit=factions[g.career.faction].unit;
            return unit==Boat?Leviathan:unit==Jet||unit==Raider?Tempest:Behemoth;
        }
        return g.mode==MatchMode::Hill?Tempest:g.mode==MatchMode::Frontier?Leviathan:Behemoth;
    }
    Kind specialist(const Game& g,const Entity& line,Kind planned,float reserve)const{
        if(!line.canShare()||flagship(planned)||planned==Ferry||planned==ShieldPack||total<5)return planned;
        const auto& side=g.team[line.side];
        int offset=line.k==Factory?6:5;
        int phase=int(g.time/14)+g.nav.seed+line.side+line.id;
        if(phase%3!=0)return planned;
        for(int i=0;i<4;++i){
            Kind candidate=product(line.k,offset+(phase/3+i)%4);
            if(count[candidate]||(heavy(candidate)&&!side.core))continue;
            if(candidate==Salvager&&std::none_of(g.recovery.wrecks.begin(),g.recovery.wrecks.end(),[&](auto& w){return g.recovery.visible(g,w,line.side);}))continue;
            if(candidate==Valkyrie&&ground<2)continue;
            if(side.metal>=reserve+spec[candidate].cost&&side.freePower()>=drain(candidate))return candidate;
        }
        return planned;
    }
    // Counter a gap first. The count already includes committed jobs, so
    // three idle factories will not all answer the same bomber.
    Kind choose(Game& g,const Entity& line,Kind planned,float reserve,int power=0)const{
        if(flagship(planned)||planned==Ferry||planned==LandingShip)return planned;
        int s=line.side;
        const auto& t=g.team[s];
        auto canPay=[&](Kind k){
            return t.freePower()>=power+drain(k)&&t.metal>=reserve+spec[k].cost&&g.canEnqueue(line,k).empty();
        };
        bool capture=line.k==Factory&&count[Raider]+count[Tank]<2;
        if(capture&&(planned==Raider||planned==Tank))return planned;
        int minimum=threshold(g.difficulty);
        int best=0;
        Kind answer=MeshCount;
        auto consider=[&](Kind k,int strength,int have,int urgency){
            if(strength<minimum)return;
            int required=min(12,(strength+1)/2);
            if(have>=required)return;
            int score=urgency+min(10,required-have)*6+(!have?16:0);
            if(score>best&&canPay(k)){answer=k;best=score;}
        };
        int flak=coverage[Truck]+coverage[Jet]+coverage[Cruiser]+coverage[Phantom];
        int patrol=coverage[Boat]+coverage[Gunship];
        if(line.k==Factory&&!capture){
            consider(Truck,aircraft,flak,85);
            consider(Raider,known[Arty]+siege*2,coverage[Raider],70);
            consider(Arty,bunkers+offshore,coverage[Arty]+coverage[Bomber],64);
            consider(Tank,light,coverage[Tank]+coverage[Vanguard],62);
        }else if(line.k==Field||line.k==Leviathan){
            consider(Jet,known[Phantom],coverage[Jet],95);
            consider(Jet,aircraft,flak,85);
            consider(Gunship,subs,patrol,74);
            consider(Gunship,armor+water[LandingShip],coverage[Gunship],siege?120:72);
            // Eclipse can attack outside mobile and fixed flak range.
            if(!coverage[Eclipse])consider(Eclipse,known[Truck]+known[Flak],0,76);
            consider(Bomber,bunkers,coverage[Bomber]+coverage[Arty],60);
        }else if(line.k==Yard){
            consider(Sweeper,known[Mole],coverage[Sweeper],78);
            consider(Boat,subs,patrol,90);
            consider(Sub,fleet+offshore,coverage[Sub]+coverage[GhostSub],80);
            consider(Cruiser,aircraft,flak,68);
            consider(Ship,bunkers+offshore,coverage[Ship]+coverage[Arty],52);
        }
        if(answer!=MeshCount)return answer;
        if(planned==ShieldPack)return planned;

        // Mix a learned share with each wing's own strategy. A preference is
        // never a reason to wait for technology or buy empty transports.
        // Once a line has sent a first flight, secure a scout for the
        // next push even if the enemy has never flown an aircraft.
        if(line.k==Field&&g.difficulty!=Difficulty::Easy&&air>0&&!count[Jet]&&
           !g.armies[s].trained[Jet]&&g.time*g.rate()<=240&&canPay(Jet))return Jet;
        const auto& lessons=g.botStyle.lessons[s];
        if(!capture&&(g.botStyle.personalized()||lessons!=std::array<int,MeshCount>{})){
            int branch=line.k==Factory?ground:line.k==Yard?sea:air;
            int share=40+10*((g.seat(s,line.wing)+g.nav.seed)%3);
            int sum=0;
            Kind favorite=MeshCount;
            int gap=0;
            std::array<int,MeshCount> votes{};
            for(int i=0;i<slotsFor(line.k);++i){
                Kind k=product(line.k,i);
                // Blend past personal choices and this side's own results.
                // Neither includes the current enemy's roster or build queue.
                int weight=2*g.botStyle.preference[k]+3*lessons[k];
                if(!weight||flagship(k)||k==Ferry||k==LandingShip||k==Salvager||k==Sweeper||
                   (heavy(k)&&!t.core))continue;
                if((k==Truck||k==Jet)&&!aircraft&&count[k]>=1)continue;
                if((k==Sub||k==GhostSub)&&!fleet&&count[k]>=1)continue;
                if((k==ShieldPack||k==Valkyrie)&&ground<3*(count[k]+1))continue;
                sum+=weight;
                votes[k]=weight;
            }
            if(sum)for(int i=0;i<slotsFor(line.k);++i){
                Kind k=product(line.k,i);
                int weight=votes[k];
                if(!weight)continue;
                int deficit=weight*(branch+1)*share-count[k]*sum*100;
                if(deficit>gap&&canPay(k)){gap=deficit;favorite=k;}
            }
            if(favorite!=MeshCount)return favorite;
        }
        if(!capture&&ground>=2&&line.canShare()){
            Kind signature=doctrines[int(commanderStrategy(g,s,line.wing))].unit;
            int branch=line.k==Factory?ground:line.k==Field?air:sea;
            if(count[signature]*3<branch+1&&canPay(signature))return signature;
        }
        return g.nav.colossal||g.teams?planned:specialist(g,line,planned,reserve);
    }
};

static int frontierLimitFor(Difficulty level){
    return level==Difficulty::Easy?12:level==Difficulty::Hard?24:18;
}

// One purchase decision per computer-controlled side. Support wings share
// the stockpile, so they must never spend the human commander's research.
static void investRare(Game& g,int side){
    const auto& t=g.team[side];
    if(!g.bots[side]||!g.rareEnabled()||!t.core||!t.rareEarths)return;
    // Save for weapons when a lab is in service, or for faster passes if
    // the orbital station is online. Otherwise improve early detection.
    int goal=0;
    if(t.coreTier>=3&&!t.research[2]&&std::any_of(g.all.begin(),g.all.end(),[&](const Entity& e){
        return e.side==side&&e.experimental&&e.up();
    }))goal=2;
    else if(t.coreTier>=2&&!t.research[1]&&g.space.ports[side].ready())goal=1;
    if(!t.research[goal]&&t.rareEarths>=rareSpecs[goal].cost)g.researchRare(side,goal,true);
}

static bool needsRareMine(const Game& g,int side){
    const auto& t=g.team[side];
    if(!g.bots[side]||!g.rareEnabled()||g.difficulty==Difficulty::Easy||!t.core||
       t.powerWait||t.freePower()<4||g.rareSeams.empty()||g.rareSources(side))return false;
    int remaining=0;
    for(int i=0;i<int(rareSpecs.size());++i)if(!t.research[i])remaining+=rareSpecs[i].cost;
    return t.rareEarths<remaining&&t.metal>=spec[Mine].cost+spec[Power].cost+spec[Engineer].cost;
}

static void prospectRare(Game& g,int side,int wing){
    if(!needsRareMine(g,side))return;
    // Keep a builder home and send at most one expedition across the team.
    vector<Entity*> idle;
    for(auto& e:g.all)if(e.side==side&&e.hp>0){
        if(e.k==Mine&&g.rareDeposit(e.p))return;
        if(e.k!=Engineer||!e.up())continue;
        for(const auto& o:e.orders)if(o.planned==Mine&&g.rareDeposit(o.p))return;
        if(e.wing!=wing||e.partner||e.wave||e.disabledUntil>g.ticks)continue;
        if(g.idle(e))idle.push_back(&e);
    }
    if(idle.size()<2)return;
    V home=g.nav.home(g.seat(side,wing));
    auto sites=g.rareSeams;
    std::stable_sort(sites.begin(),sites.end(),[home](V a,V b){return sq(a-home)<sq(b-home);});
    for(V p:sites){
        auto* worker=*std::min_element(idle.begin(),idle.end(),[p](auto* a,auto* b){return sq(a->p-p)<sq(b->p-p);});
        if(std::any_of(g.all.begin(),g.all.end(),[&](const Entity& e){
            return e.side!=side&&g.seen(e,side)==2&&g.canHit(e,*worker)&&dist(e.p,p)<e.type().range+6;
        }))continue;
        // A forward site uses the same deferred order as Auto build.
        // Hidden structures block it only when the engineer arrives.
        if(g.stamp(*worker,{{Mine,p}},true,true).empty())return;
    }
}

#include "directive_ai.h"
#include "diplomacy_ai.h"
#include "colossal_ai.h"

// Save for an advanced role without borrowing metal or queuing an
// unaffordable job. Lose the prerequisite or lose the army and the
// ordinary replacement orders resume on the next decision.
static void commission(Game& g,int side,Kind special,Roster& army,float& save){
    if(save||g.difficulty==Difficulty::Easy)return;
    const auto& t=g.team[side];
    if(!t.core||t.units<5||t.income<6)return;
    bool frontier=g.mode==MatchMode::Frontier;
    if(frontier&&army.total>=frontierLimitFor(g.difficulty))return;
    auto tryUnit=[&](Kind kind,Kind producer){
        auto* site=g.find(side,producer);
        if(!site||site->experimental||t.freePower()<drain(kind))return false;
        if(!site->queue.empty()||t.metal<spec[kind].cost){
            save=spec[kind].cost;
            return true;
        }
        if(!g.enqueue(*site,kind).empty())return false;
        army.include(kind);
        return true;
    };
    if(special!=MeshCount&&tryUnit(special,special==Tempest?Field:special==Leviathan?Yard:Factory))return;
    if(g.time<150||army.ground<2)return;
    auto& trained=g.armies[side].trained;
    if(army.air&&army.known[Truck]+army.known[Flak]>=2&&
       !army.count[Eclipse]&&!trained[Eclipse]&&tryUnit(Eclipse,Field))return;
    if(army.air&&!army.count[Bomber]&&!trained[Bomber]&&tryUnit(Bomber,Field))return;
    if(army.sea&&!army.count[Ship]&&!trained[Ship])tryUnit(Ship,Yard);
}

static void playFlags(Game& g,int s){
    const auto& own=g.flags[s];
    const auto& prize=g.flags[!s];
    auto* carrier=g.get(prize.carrier);
    auto* thief=g.get(own.carrier);
    auto* guard=g.find(s,Raider)?g.find(s,Tank):nullptr;
    auto* escort=g.find(s,Gunship);
    if(carrier&&!escort)for(auto& e:g.all)if(e.side==s&&e.up()&&e.k==Raider&&e.id!=carrier->id){
        escort=&e;
        break;
    }
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k))continue;
        if(&e==carrier){
            e.setStance(Stance::Defense);
            g.command(e,own.home);
            continue;
        }
        if(e.boarding()||e.k==Engineer||e.k==Salvager||e.k==Ferry)continue;
        // Both flag positions are public. Only focus a rival we can see.
        if((own.dropped||thief)&&!(carrier&&e.k==ShieldPack)){
            if(thief&&g.seen(*thief,s)==2&&g.canHit(e,*thief))g.command(e,own.p,false,thief->id);
            else g.command(e,own.p);
        }else if(carrier&&(&e==escort||e.k==ShieldPack||e.k==Jet)){
            g.command(e,carrier->p,false,carrier->id);
        }else if(&e==guard){
            g.command(e,own.home);
        }else{
            // Keep a second group near the far stand for the next pickup.
            V p=carrier?prize.home:prize.p;
            g.command(e,p+unit(e.id*2.4f)*(runner(e)?1.5f:4.f));
        }
    }
}
static void playHill(Game& g,int s){
    V hill=g.beacons[2].p;
    V shore=g.nav.snap(hill+V{0,s?-4.f:4.f},Sea);
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k)||e.boarding()||e.k==Engineer||e.k==Salvager||e.k==Ferry)continue;
        // Ground orders request the automatic ferry. Raiders use the reef.
        // Ships on the larger maps can cover the ring from just outside it.
        V p=hill+unit(e.id*2.4f)*(2.f+float(e.id%5));
        if(e.k==Behemoth){
            g.command(e,g.nav.snap(hill,Land,g.nav.island(e.p)));
            continue;
        }
        if(e.type().domain==Sea)p=shore;
        if(dist(e.p,hill)<Beacon::radius-1&&!e.plane())e.setStance(Stance::Defense);
        if(e.orders.empty()||dist(e.orders.front().p,p)>1){
            if(!g.command(e,p,false,0,false,2)&&e.type().domain==Sea)g.command(e,shore);
        }
    }
}
static void playSiege(Game& g,int s,Entity& hq){
    auto* enemy=g.find(!s,HQ);
    if(enemy&&g.seen(*enemy,s)!=2)enemy=nullptr;
    V goal=enemy?enemy->p:g.nav.home(!s);
    if(!hq.fixed){
        hq.setStance(Stance::Defense);
        if(!hq.reboot&&hq.orders.empty()&&dist(hq.p,g.nav.home(s))>4)g.command(hq,g.nav.home(s));
    }
    auto* guard=g.find(s,Tank);
    auto* scout=!hq.fixed&&!enemy?g.find(s,Jet):nullptr;
    // In campaign sieges a single spare unit can collect the rotating
    // supply cache without abandoning the HQ or diverting the main group.
    Entity* runner=nullptr;
    if(g.relay>=0){
        V cache=g.beacons[g.relay].p;
        for(auto& e:g.all)if(&e!=guard&&e.side==s&&e.up()&&
           (e.k==Raider||e.k==Tank||e.k==Cruiser||e.k==Boat)&&
           (!runner||sq(e.p-cache)<sq(runner->p-cache))&&
           g.access(e.k,e.p,cache,Beacon::radius)==Access::Direct)runner=&e;
    }
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k)||e.boarding()||e.k==Engineer||e.k==Salvager||e.k==Ferry)continue;
        if(&e==scout){
            if(e.orders.empty())g.command(e,g.beacons[(g.team[s].turn/5)%5].p);
            continue;
        }
        Entity* threat=nullptr;
        if(dist(e.p,hq.p)<20){
            for(auto& a:g.all)if(a.side!=s&&g.seen(a,s)==2&&dist(a.p,hq.p)<18&&g.canHit(e,a)){
                threat=&a;
                break;
            }
        }
        if(threat)g.command(e,threat->p,false,threat->id);
        else if(&e==runner)g.command(e,g.beacons[g.relay].p,false,0,false,g.relay);
        else if((&e==guard&&g.team[s].units>5)||e.k==Truck)g.command(e,hq.p+unit(e.id*2.4f)*6);
        else if(enemy&&g.canHit(e,*enemy))g.command(e,goal,false,enemy->id);
        else g.command(e,goal+unit(e.id*2.4f)*4);
    }
}
static void recruitFrontier(Game& g,int s,float save,Roster& army,int style){
    // Limit each AI's commitments over a twenty-minute match. Count jobs
    // already in production so concurrent sites share one reinforcement budget.
    const bool easy=g.difficulty==Difficulty::Easy;
    const int limit=frontierLimitFor(g.difficulty);
    auto& t=g.team[s];
    auto& count=army.count;
    for(auto& e:g.all){
        if(army.total>=limit)break;
        if(e.side!=s||e.experimental||!e.up()||!e.queue.empty()||(easy&&(t.turn+e.id)%3))continue;
        Kind k;
        Kind special=e.k==Factory?Behemoth:e.k==Yard?Leviathan:Tempest;
        if(e.canShare()&&!easy&&t.core&&army.total>=8&&
           !count[special]&&t.freePower()>=drain(special)&&t.metal>=save+spec[special].cost)k=special;
        else if(e.k==Factory){
            int ground=army.ground;
            if(style==Orin&&ground>=3&&!count[ShieldPack])k=ShieldPack;
            else if(count[Raider]<2||count[Raider]*(style==Vale?2:3)<ground)k=Raider;
            else if(ground>=5&&!count[Truck])k=Truck;
            else if(ground>=6&&!easy&&!count[ShieldPack])k=ShieldPack;
            else if(t.core&&ground>=7&&count[Arty]*6<ground)k=Arty;
            else k=Tank;
        }else if(e.k==Field&&army.air<limit/4){
            // A frontier shuttle needs a real crossing, passengers and an
            // escort. Do not keep replacing an empty transport under fire.
            bool lift=!easy&&army.air&&count[Tank]>=2&&!count[Ferry]&&g.armies[s].trained[Ferry]<2&&
                std::any_of(g.beacons.begin(),g.beacons.end(),[&](auto& b){return b.owner!=s&&g.nav.island(b.p);});
            k=lift?Ferry:army.air>=2&&!count[Jet]?Jet:Gunship;
        }
        else if(e.k==Yard&&army.sea<limit/4&&army.needsSupport(g,t,save))k=Sub;
        else if(e.k==Yard&&army.ground>=2&&army.sea<limit/4&&
                max({army.subs,army.fleet,army.known[Mole],army.offshore})>=army.threshold(g.difficulty))k=Boat;
        else if(e.k==Yard&&style==Ibis&&army.ground>=2&&army.sea<limit/4)
            k=army.sea%2?Boat:t.core?Ship:Cruiser;
        else if(e.k==Yard&&army.sea<2&&army.ground>=4)k=army.sea&&t.core?Ship:Cruiser;
        else continue;
        k=army.choose(g,e,k,save);
        if(t.metal>=save+spec[k].cost&&t.freePower()>=drain(k)&&g.enqueue(e,k).empty())army.include(k);
    }
}
// Finish a scouting move across decision cycles, unless a raid needs help.
static bool exploring(const Entity& e){
    return (e.k==Jet||e.k==Sweeper)&&e.orders.size()==1&&!e.orders.front().focus&&
           e.orders.front().beacon<0&&!e.orders.front().patrol;
}
int Game::rivalPressure(const Beacon& b,int side)const{
    // The private score strip publishes ownership and contest status,
    // but a remote commander's exact capture strength stays under fog.
    auto weight=b.weight;
    if(privateDuel){
        weight={};
        for(const auto& e:all)if(e.side!=side&&e.up()&&!e.reboot&&seen(e,side)==2&&
            sq(e.p-b.p)<=Beacon::radius*Beacon::radius)weight[e.side]+=captureWeight(e.k,e.fixed);
    }
    weight[side]=0;
    return *std::max_element(weight.begin(),weight.begin()+players);
}
static void playFrontier(Game& g,int s,V base,int style,const Entity* scout){
    Strategy plan=commanderStrategy(g,s);
    // The strongest opposing side sets the strength needed to take each
    // outpost. Count allies already dispatched, including those still en route.
    int count=int(g.beacons.size());
    std::array<int,maxOutposts> rival{},assigned{},support{};
    std::array<bool,maxOutposts> island{},local{},outer{},remote{};
    for(int i=0;i<count;++i){
        const auto& b=g.beacons[i];
        island[i]=g.nav.island(b.p);
        // Three starts leave one corner open. Protect the home approaches
        // first, then contest distant sites before fighting the neighbor.
        // Distances use public starting locations, never live enemy HQs.
        if(g.players==3&&g.difficulty!=Difficulty::Easy){
            float home=dist(base,b.p)/g.nav.scale;
            local[i]=home<34;
            outer[i]=home<48;
            remote[i]=!island[i];
            for(int j=0;j<g.players;++j)
                if(dist(g.nav.home(j),b.p)/g.nav.scale<48)remote[i]=false;
        }
        rival[i]=g.rivalPressure(b,s);
    }
    Entity* threat=nullptr;
    for(auto& a:g.all)if(a.side!=s&&!g.ceasefire(s,a.side)&&a.up()&&a.type().damage&&g.seen(a,s)==2&&dist(a.p,base)<18&&
        (!threat||sq(a.p-base)<sq(threat->p-base)))threat=&a;
    // With three or four players, two neighbors can otherwise fight each
    // other all match while a third takes an uncontested corner. Use the
    // public score to challenge a lead of at least 45 outpost points.
    int leader=g.frontierLeader;
    bool behind=g.players>2&&g.difficulty!=Difficulty::Easy&&leader>=0&&leader<g.players&&leader!=s&&
        g.team[leader].outpostTicks>=g.team[s].outpostTicks+ticksPerSecond*45;
    int guards=0,boarding=0;
    bool shuttle=g.find(s,Ferry)!=nullptr;
    for(auto& e:g.all){
        if(e.side!=s||!e.up()||!trainedUnit(e.k)||e.boarding()||e.k==Engineer||e.k==Salvager||e.k==Ferry)continue;
        if(g.pact.assigned(e.id,g.ticks))continue;
        if(threat&&guards<2&&dist(e.p,base)<30&&g.canHit(e,*threat)){
            g.command(e,threat->p,false,threat->id);
            ++guards;
            continue;
        }
        if(&e==scout||exploring(e)||raidInfrastructure(g,e,plan))continue;
        if(e.type().domain==Sea&&count==5){
            // On the original layout the island center is too far inland
            // to capture by sea. Cover it from the nearest approach.
            if(e.orders.empty())g.command(e,g.beacons[4].p);
            continue;
        }
        bool crossing=shuttle&&e.k==Tank&&boarding<2;
        bool landed=e.type().domain==Land&&g.nav.island(e.p);
        int goal=0;
        float best=-1e9f;
        for(int i=0;i<count;++i){
            if(island[i]&&e.type().domain==Land&&!crossing&&!landed)continue;
            if(!island[i]&&(e.type().domain==Sea||landed))continue;
            const auto& b=g.beacons[i];
            float d=dist(e.p,b.p);
            float score=-d/g.nav.scale+rallyBias(g,e,b.p,base);
            if(s||g.bots[s])score+=priorityAt(g,plan,e,b,rival[i],base);
            if(d<Beacon::radius||(!e.orders.empty()&&e.orders.front().beacon==i))score+=32;
            if(e.plane()){
                score+=(rival[i]?100:0)+15*min(4,b.weight[s]+assigned[i])-75*support[i];
            }else{
                // Leave a guard, reinforce ties and spread excess strength.
                // An overwhelming rival should not draw the whole army.
                int need=min(6,rival[i]+1)-assigned[i];
                score+=need>0?110:-30+need*24;
                if(b.owner!=s)score+=b.owner<0?45:30;
                if(i==s)score+=35;
                if(island[i]&&!assigned[i])score+=55;
                if(crossing&&island[i]&&b.owner!=s&&need>0)score+=85;
                if(rival[i]&&need>0&&(b.owner==s||b.weight[s]))score+=70;
                if(local[i]&&assigned[i]<min(4,rival[i]+2))score+=100;
                if(outer[i]&&assigned[i]<2)score+=80;
                if(remote[i]&&assigned[i]<3)score+=145;
                if(style==Vale&&b.owner<0&&!assigned[i])score+=58;
                if(style==Ibis&&island[i]&&need>0)score+=50;
                if(style==Orin&&b.owner==s&&rival[i]&&need>0)score+=65;
            }
            if(behind&&b.owner==leader&&(e.plane()?support[i]==0:assigned[i]<min(4,rival[i]+2)))
                score+=155-15*min(4,rival[i]);
            if(i==g.relay&&assigned[i]<rival[i]+2)score+=45;
            if(g.orbit.owner<0&&g.orbit.active(g.ticks)&&i==g.orbit.site(g)&&assigned[i]<2)score+=94;
            if(score>best){best=score;goal=i;}
        }
        if(crossing&&island[goal]&&!landed)++boarding;
        if(e.plane())++support[goal];
        else assigned[goal]+=captureWeight(e.k,e.fixed);
        const auto& b=g.beacons[goal];
        bool holding=dist(e.p,b.p)<Beacon::radius-1;
        e.setStance(holding&&b.owner==s?Stance::Defense:marchingStance(g,e));
        // Stable slots share navigation fields and avoid restarting a trip
        // every time the AI reassesses the map.
        V p=b.p+unit(e.id*2.4f)*(2.f+float(e.id%5));
        if(e.orders.empty()?holding:e.orders.front().beacon==goal||dist(e.orders.front().p,p)<1)continue;
        g.command(e,p,false,0,false,goal);
    }
}
void Game::bot(int s){
    Side& t=team[s];
    for(auto& sub:all)if(sub.side==s&&sub.k==Sub&&sub.up()&&sub.tideReady<=ticks&&
        (sub.hp<.85f*sub.type().hp||sub.moving)&&!inSurge(sub))surge(sub);
    int style=career.enabled?rivalAt(career.rival,s):StandardRival;
    Strategy strategyPlan=commanderStrategy(*this,s);
    int turn=t.turn++;
    const bool easy=difficulty==Difficulty::Easy,hard=difficulty==Difficulty::Hard;
    t.think=time+(easy?5.5f:hard?1.4f:2.5f)/rate();
    investRare(*this,s);
    if((nav.colossal||teams)&&mode==MatchMode::Frontier){
        runFront(*this,s,0,strategy(*this,s,0));
        return;
    }
    V base=nav.home(s);
    auto point=[&](int i){return beacons[s?4-i:i].p;};
    auto* hq=find(s,HQ);
    if(!hq)return;
    for(auto& ramp:all)if(ramp.side==s&&ramp.k==LandingShip&&ramp.up()&&!ramp.loading&&!ramp.partner&&
        !ramp.fetch&&!cargoCount(ramp)&&mode!=MatchMode::Flags){
        // Collect a small beachhead group when a contested island is open.
        for(int i=0;i<int(beacons.size());++i)if(beacons[i].owner!=s&&nav.island(beacons[i].p)){
            for(auto& u:all)if(u.side==s&&u.type().domain==Land&&u.k!=Behemoth&&u.up()&&!u.partner&&
                !u.boarding()&&!u.wave&&!pact.assigned(u.id,ticks)&&dist(u.p,ramp.p)<=24&&!nav.island(u.p))board(u,ramp);
            if(ramp.loading&&!deliver(ramp,beacons[i].p,i).empty())cancelLift(ramp);
            break;
        }
    }
    const bool hill=mode==MatchMode::Hill,siege=mode==MatchMode::Siege,frontier=mode==MatchMode::Frontier;
    int workers=0;
    for(auto& e:all)if(e.side==s&&e.k==Engineer&&e.up())++workers;
    bool expand=(hard||needsRareMine(*this,s))&&find(s,Factory,false)&&t.freePower()>1&&t.metal>=spec[Engineer].cost;
    // Do not let an extra worker consume the money for the first income source.
    bool extra=workers<openingCrew(*this)&&t.freePower()>1&&t.metal>=spec[Engineer].cost+spec[Mine].cost;
    if((!workers||extra||(workers<2&&expand))&&hq->queue.empty())enqueue(*hq,Engineer);

    // A fixed HQ can restore nearby power. Only send a hover engineer offshore.
    bool hqBusy=hq->pendingSite()||std::any_of(all.begin(),all.end(),[&](auto& site){
        return site.hp>0&&site.progress<1&&site.builder==hq->id;
    });
    auto builder=[&](Kind k,V p)->Entity*{
        if(k==Power&&hq->fixed&&!hqBusy&&dist(hq->p,p)<=reactorReach)return hq;
        Entity* nearest=nullptr;
        for(auto& e:all)if(e.side==s&&e.k==Engineer&&e.up()&&e.orders.empty()&&
            (!nearest||sq(p-e.p)<sq(p-nearest->p)))nearest=&e;
        if(nearest)return nearest;
        if(!hq->reboot&&hq->builds()&&hq->orders.empty()&&dist(p,base)<=15&&nav.coast(p)>0)return hq;
        return nullptr;
    };
    bool buildingPower=false;
    for(auto& e:all)if(e.side==s&&e.hp>0&&e.progress<1){
        // Replace a lost builder on an unfinished site before buying another.
        auto* b=siteBuilder(e);
        if(!b){
            b=builder(e.k,e.p);
            if(!b||(!b->fixed&&!command(*b,e.p,false,e.id)))continue;
            e.builder=b->id;
            if(b->fixed)hqBusy=true;
        }
        // A stranded reactor out of HQ reach can't power a new engineer.
        if(e.k==Power)buildingPower=true;
    }
    float save=0;
    bool placed=false;
    auto build=[&](Kind k,V p){
        auto* b=builder(k,p);
        if(!b)return false;
        if(t.metal<spec[k].cost){save=max(save,spec[k].cost);return false;}
        return place(*b,k,p,true).empty();
    };
    Roster army(*this,s);
    std::array<int,MeshCount> started{};
    for(const auto& e:all)if(e.side==s&&e.hp>0&&e.k>=Mine&&e.k<=ShieldHub&&!e.experimental)++started[e.k];
    Kind capital=army.flagshipPlan(*this,s,style);
    if(!buildingPower&&(t.powerWait||t.freePower()<(capital==MeshCount?4:drain(capital)))){
        for(V site: {V{24,106},V{22,90},V{30,108},V{18,92},V{46,108},V{12,102},V{38,88}})
            if(build(Power,nav.local(site,s))){placed=true;break;}
        // Use other open sites as the base expands or loses buildings.
        for(int z=114;z>=86&&!placed&&!save;z-=6)
            for(int x=6;x<84&&!placed&&!save;x+=6)
                placed=build(Power,nav.local({float(x),float(z)},s));
    }
    struct Site{Kind k;V p;};
    const Site yard{Yard,{34,75}},airfield{Field,{36,107}};
    bool airFirst=hill||frontier||army.aircraft>=army.threshold(difficulty);
    Site sites[]={{Mine,{20,98}},{Factory,{40,100}},{Mine,{46,79}},{Mine,{58,97}},
                        airFirst?airfield:yard,airFirst?yard:airfield,
                        {Core,{17,107}},{Radar,{50,98}},{Flak,{32,90}},
                        {ShieldHub,siege?V{38,94}:V{34,96}}};
    // Rivals pay the same prices as a standard opponent. Move a signature
    // structure forward once they have a factory and two income sources.
    if(style){
        Kind priority=style==Vale?Field:style==Ibis?Yard:ShieldHub;
        auto* site=std::find_if(std::begin(sites),std::end(sites),[&](Site b){return b.k==priority;});
        if(style==Orin)site->p={38,93};
        std::rotate(sites+3,site,site+1);
    }
    auto ownMine=[&](V p){
        return std::any_of(all.begin(),all.end(),[&](const auto& e){
            return e.side==s&&e.k==Mine&&e.hp>0&&sq(e.p-p)<1;
        });
    };
    // Reuse this start's normal footprint first, then look for a legal
    // substitute. A blocked hint must not stall the ordinary build order.
    if(!placed&&!save&&started[Mine]){
        Kind priority=army.missingLine(*this,started);
        if(priority==MeshCount)priority=investment(*this,s,started);
        if(priority==MeshCount)priority=nextOpening(*this,started);
        if(priority==MeshCount)priority=strategySite(strategyPlan,started);
        if(priority!=MeshCount){
            V anchor=priority==Yard?harbor[s]:base;
            if(priority==Mine){
                auto ore=seams;
                std::stable_sort(ore.begin(),ore.end(),[base](V a,V b){return sq(a-base)<sq(b-base);});
                for(V p:ore){
                    if(ownMine(p)||dist(base,p)>autoSiteRadius)continue;
                    placed=build(priority,p);
                    if(placed||save)break;
                }
            }else{
                for(auto site:sites)if(priority==site.k){
                    placed=build(priority,priority==Yard?anchor:nav.local(site.p,s));
                    break;
                }
                if(!placed&&!save){
                    auto* worker=builder(priority,anchor);
                    if(worker){
                        if(priority==Depot||priority==Radar)anchor=anchor+norm(nav.middle-base)*14;
                        auto candidates=autoSites(*this,*worker,priority,1,anchor,false);
                        if(!candidates.empty())placed=build(priority,candidates.front().p);
                    }
                }
            }
        }
    }
    for(auto site:sites){
        if(placed||save>0)break;
        V p=site.k==Yard?harbor[s]:nav.local(site.p,s);
        if(site.k==Mine&&site.p.x==46)p=seams[s*seamsPerSide+1];
        if(site.k==Mine?ownMine(p):find(s,site.k,false)!=nullptr)continue;
        placed=build(site.k,p);
    }
    if(siege&&!hq->fixed&&!placed&&!save&&!find(s,Depot,false))
        placed=build(Depot,nav.local({24,100},s));
    if(hard&&!placed&&!save&&t.core){
        // Pick an additional open seam near our shore before adding a second line.
        int mines=0,factories=0;
        for(auto& e:all)if(e.side==s&&e.hp>0){mines+=e.k==Mine;factories+=e.k==Factory;}
        if(mines<5){
            auto ore=seams;
            std::stable_sort(ore.begin(),ore.end(),[base](V a,V b){return sq(a-base)<sq(b-base);});
            for(auto p:ore){
                if(ownMine(p))continue;
                placed=build(Mine,p);
                if(placed||save)break;
            }
        }
        if(!placed&&!save&&factories<2)placed=build(Factory,nav.local({53,106},s));
        if(!placed&&!save&&!find(s,Depot,false))placed=build(Depot,nav.local({26,88},s));
    }
    // A career rival saves briefly between waves to put its crystals to work.
    // The opening build and emergency power still take priority.
    bool invest=career.enabled&&t.units>=6&&t.income>=5&&t.freePower()>1;
    if(!easy&&!placed&&!save&&time*rate()>150&&(invest||turn%5==0)&&!learnedUpgrade(*this,s,0,500)){
        int ceiling=hard?3:2;
        for(Kind kind:{HQ,Core,airFirst?Field:Factory,airFirst?Factory:Field,Yard,Mine,Power,ShieldHub,Flak}){
            auto* site=find(s,kind);
            if(!site||site->tier>=ceiling)continue;
            if(career.enabled&&(t.crystals<crystalCost(*site)||!upgradeBlock(*site).empty()))continue;
            if(invest&&t.completedUpgrades<int(time*rate()/100)){
                save=float(site->upgradeCost());
                if(t.metal<save)break;
                save=0;
            }else if(t.metal<site->upgradeCost()+500)continue;
            if(upgrade(*site).empty())break;
        }
    }
    // Assign at most one idle engineer to repair at home. Paid sites, new
    // construction and power recovery take priority over maintenance.
    if(!easy&&!placed&&!save&&!t.powerWait&&t.freePower()>=4){
        Entity* damaged=nullptr;
        float lowest=.8f;
        for(auto& e:all)if(e.side==s&&e.up()){
            if(e.k==Engineer&&!e.orders.empty()&&e.orders.front().repair){damaged=nullptr;break;}
            if(e.mobile()||sq(e.p-base)>30*30)continue;
            float fraction=e.hp/e.type().hp;
            if(fraction<lowest){damaged=&e;lowest=fraction;}
        }
        if(damaged)if(auto* eng=idleEngineer(*damaged,true))command(*eng,damaged->p,false,damaged->id);
        // Orin spends surplus metal on a few public field markers. Use the
        // same queue, slots and costs as the human, with no hidden contacts.
        if(!privateDuel&&style==Orin&&!damaged&&t.metal>=pulseCost+500&&turn%10==0&&pulseCount(s)<4){
            for(auto& e:all)if(e.k==Engineer&&e.side==s&&idle(e)&&!e.partner){
                for(auto local:{V{43,91},V{37,81},V{53,95},V{29,77}}){
                    if(placePulse(e,nav.local(local,s),true).empty())break;
                }
                break;
            }
        }
    }
    if(!placed&&!save&&started[Mine]>=2&&started[Factory])prospectRare(*this,s,0);
    commission(*this,s,capital,army,save);
    if(frontier){
        recruitFrontier(*this,s,save,army,style);
        playFrontier(*this,s,base,style,army.investigate(*this,s,0));
        respondToThreats(*this,s,0);
        return;
    }
    const Kind plan[3][8]={{Tank,Raider,Truck,Tank,Raider,Arty,Tank,Truck},
        {Boat,Cruiser,Boat,Sub,Boat,Cruiser,Ship,Boat},{Gunship,Jet,Gunship,Jet,Bomber,Gunship,Jet,Gunship}};
    for(auto& e:all)if(e.side==s&&e.k!=HQ&&!e.experimental&&e.up()&&producer(e.k)&&e.queue.empty()){
        if(easy&&(turn+e.id)%3)continue;
        Kind k=Gunship;
        Kind special=e.k==Factory?Behemoth:e.k==Yard?Leviathan:Tempest;
        if(e.k!=Leviathan&&(!easy||e.k==Yard)&&t.core&&t.freePower()>=drain(special)&&
           t.metal>=save+spec[special].cost&&canEnqueue(e,special).empty())k=special;
        else if(e.k!=Leviathan){
            int col=e.k-Factory;
            k=plan[col][(turn/2+col+s)%8];
            if(style==Vale&&e.k==Factory&&army.count[Raider]*2<=army.ground)k=Raider;
            if(style==Ibis&&e.k==Yard&&army.sea%3==0)k=t.core?Ship:Cruiser;
            if(style==Orin&&e.k==Factory&&army.ground>=3&&!army.count[ShieldPack])k=ShieldPack;
            if(e.k==Factory&&(hill||mode==MatchMode::Flags)&&
                (!find(s,Raider)||(hill&&!find(s,Ferry))||k==Truck))k=Raider;
            if(hill&&e.k==Field&&!find(s,Ferry))k=Ferry;
            if((hill||siege)&&e.k==Yard&&(k==Boat||k==Sub))k=t.core?Ship:Cruiser;
            if(e.k==Yard&&army.needsSupport(*this,t,save))k=Sub;
            if(siege&&t.core){
                if(k==Raider)k=Arty;
                if(k==Gunship)k=Bomber;
            }
            if(e.k==Factory&&t.units>=7&&!army.count[ShieldPack]&&!easy)k=ShieldPack;
            if(heavy(k)&&!t.core)k=product(e.k,0);
        }
        k=army.choose(*this,e,k,save);
        if(t.metal>=save+spec[k].cost&&t.freePower()>=drain(k)&&enqueue(e,k).empty())army.include(k);
    }
    if(mode==MatchMode::Flags||hill||siege){
        if(hill)playHill(*this,s);
        else if(siege)playSiege(*this,s,*hq);
        else playFlags(*this,s);
        if(mode!=MatchMode::Flags)respondToThreats(*this,s,0);
        return;
    }
    auto* scout=army.investigate(*this,s,0);
    int wave=turn/5;
    std::array<int,5> rivals{};
    for(int i=0;i<5;++i)rivals[i]=rivalPressure(beacons[i],s);
    // A campaign cache merits a small detachment, including anyone already
    // en route. Never send the whole team out of position for the bonus.
    int cacheNeed=0;
    if(relay>=0){
        cacheNeed=min(4,beacons[relay].weight[!s]+2);
        for(const auto& e:all)if(e.side==s&&e.up()&&!e.orders.empty()&&
            e.orders.front().beacon==relay&&turn%6!=0)cacheNeed-=captureWeight(e.k,e.fixed);
    }
    for(auto& e:all){
        if(e.side!=s||!e.up()||!e.mobile()||e.boarding()||e.k==Engineer||e.k==Salvager||e.k==Ferry||e.k==HQ)continue;
        if(&e==scout||exploring(e)||(!e.orders.empty()&&turn%6!=0))continue;
        if(raidInfrastructure(*this,e,strategyPlan))continue;
        if(e.k==ShieldPack){
            Entity* buddy=nullptr;
            for(auto& u:all)if(u.side==s&&u.up()&&(u.k==Tank||u.k==Leviathan||u.k==Behemoth||u.k==Ship)&&
                (!buddy||sq(u.p-e.p)<sq(buddy->p-e.p)))buddy=&u;
            if(buddy){command(e,buddy->p,false,buddy->id);continue;}
        }
        int target=4;
        if(e.type().domain==Sea) target=turn<5?1:((e.id+wave)%4==0?1:(turn<11?2:3));
        if(e.k==Raider)target=turn<4?4:((wave+e.id)%2==0?2:0);
        if(e.plane())target=turn<5?1:((wave+e.id)%2?2:4);
        if(botStyle.rally&&time*rate()<180&&e.k==Raider)target=botStyle.rally==2?2:0;
        if(style==Vale&&e.k==Raider&&beacons[2].owner!=s)target=2;
        if(style==Ibis&&e.type().domain==Sea&&beacons[s?3:1].owner!=s)target=1;
        if(turn>=9&&e.type().domain==Land&&e.id%3==1)target=0;
        if(strategyPlan==Strategy::Aggressor&&e.type().domain==Land&&turn>=5)target=0;
        if(strategyPlan==Strategy::Fortress&&e.type().domain==Land&&rivals[s?0:4])target=4;
        if(strategyPlan==Strategy::AirMarshal&&e.plane())target=2;
        if(strategyPlan==Strategy::Admiral&&e.type().domain==Sea)target=3;
        if(strategyPlan==Strategy::Opportunist&&e.k==Raider&&beacons[2].owner!=s&&!rivals[2])target=2;
        if(strategyPlan==Strategy::Strategist&&e.k==Arty)target=0;
        V p=point(target);
        if(hard){
            // Redistribute squads toward unattended or contested public objectives.
            int best=100000;
            for(int i=0;i<5;i++){
                auto& b=beacons[s?4-i:i];
                if(e.type().domain==Sea&&i!=1&&i!=3)continue;
                if(e.type().domain==Land&&i!=0&&i!=4)continue;
                int score=int(dist(e.p,b.p))+(b.owner==s?125:0)-(b.contested?75:0)-rallyBias(*this,e,b.p,base);
                score-=priorityAt(*this,strategyPlan,e,b,rivals[s?4-i:i],base);
                if(b.contested)score+=clamp(b.weight[s]-rivals[s?4-i:i],-4,4)*13;
                for(auto& ally:all)if(ally.side==s&&ally.up()&&ally.id!=e.id&&
                    !ally.orders.empty()&&sq(ally.orders.front().p-b.p)<81)score+=29;
                if(score<best){best=score;p=b.p;}
            }
        }
        bool pressure=easy?time>420:hard?t.held>=3||time>480:turn>=12;
        if(strategyPlan==Strategy::Aggressor&&t.units>=5)pressure=true;
        if(strategyPlan==Strategy::Industrialist&&t.units<8&&t.held<4)pressure=false;
        if(ceasefire(s,!s))pressure=false;
        if(pressure&&(e.k==Bomber||e.k==Ship||e.id%4==0||t.held>=4))p=nav.home(!s);
        // Once the opening ends, leave a garrison instead of sending every
        // reinforcement into a captured, uncontested inland ring.
        if(mode==MatchMode::Classic&&time>=recoveryLimit()&&e.type().domain==Land){
            auto& outpost=beacons[s?0:4];
            if(outpost.owner==s&&outpost.weight[s]>outpost.weight[!s]+6&&e.id%3!=1)
                p=nav.home(!s);
        }
        bool defending=false;
        if(dist(e.p,base)<22)for(auto& a:all)if(a.side!=s&&seen(a,s)==2&&dist(a.p,base)<17&&canHit(e,a)){
            p=a.p;defending=true;break;
        }
        if(botStyle.stance>=0)e.setStance(defending?Stance::Defense:marchingStance(*this,e));
        else if(style==Orin)e.setStance(defending||dist(e.p,p)<Beacon::radius?Stance::Defense:Stance::Balanced);
        if(cacheNeed>0&&!defending&&!e.plane()){
            V cache=beacons[relay].p;
            if(access(e.k,e.p,cache,Beacon::radius)==Access::Direct&&
               command(e,cache+unit(e.id*2.34f)*3,false,0,false,relay)){
                cacheNeed-=captureWeight(e.k,e.fixed);
                continue;
            }
        }
        int orbitSite=orbit.site(*this);
        if(!defending&&orbitSite>=0&&orbit.active(ticks)&&orbit.owner<0&&!e.plane()&&e.id%3==0&&
            access(e.k,e.p,beacons[orbitSite].p,Beacon::radius)==Access::Direct)
            p=beacons[orbitSite].p;
        command(e,p+unit(e.id*2.34f)*3);
    }
    respondToThreats(*this,s,0);
}
}
