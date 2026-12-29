#include "game.h"
#include "crew.h"
#include "archipelago.h"
#include "terrain_ops.h"
namespace riven {
#include "battalion_ai.h"
Entity& Game::add(int side,Kind k,V p){
    return addAt(side,k,nav.snap(p,spec[k].domain));
}
Entity& Game::addAt(int side,Kind k,V p){
    bool north=side==1||side==2;
    float heading=north?-2.25f:.9f;
    all.push_back({++serial,side,k,p,side>=2?-heading:heading,spec[k].hp});
    Entity& e=all.back();
    e.shore=nav.coast(p);e.wet=e.shore<0;
    e.fixed=stationary&&k==HQ;
    e.shield=e.shieldLimit();e.drones=e.droneLimit();e.idleSince=k==Fortress?ticks:0;
    if(!e.mobile())e.face=north?pi:0;
    return e;
}
static V coastalRelay(const Navigation& nav,V center){
    // Anchor each relay to its island, but leave several cells of the
    // capture ring in open sea. A seed can add a rock shelf at the tip.
    int land=nav.regions[Land][nav.cell(center)];
    int ocean=nav.regions[Sea][nav.cell(archipelago::southwest(nav,{64,42}))];
    for(int j=0;j<43;++j){
        int row=int(center.z)+(j%2?1:-1)*((j+1)/2);
        int at=row*nav.W+int(center.x);
        if(nav.regions[Land][at]!=land)continue;
        while(at%nav.W>1&&nav.regions[Sea][at]!=ocean)--at;
        for(int distance=4;distance<=7;++distance){
            int i=at+distance;
            if(nav.regions[Land][i]==land&&nav.depth[i]>1.8f)return nav.pos(i);
        }
    }
    return center;
}
static vector<Beacon> archipelagoPosts(const Navigation& nav,int count){
    vector<Beacon> posts;
    auto group=[&](V q,int copies,bool beach=false){
        V p=archipelago::southwest(nav,q);
        if(beach)p=coastalRelay(nav,p);
        for(int s=0;s<copies;++s)posts.push_back(Beacon{nav.mirror(p,s)});
    };
    group({48,67},4);
    if(count==5)group({0,0},1);
    else{
        group({0,0},2,true);
        group(archipelago::chart(nav.id).island,4,true);
        if(count==20){
            group({86,20},4);
            group({23,78},4);
            group({0,85},2);
        }
    }
    return posts;
}
static vector<Beacon> objectives(const Navigation& nav,int count){
    if(nav.colossal)return archipelagoPosts(nav,count);
    if(!nav.frontier()){
        // A and B sit on different approaches to the island on every duel.
        struct Approach {V land,water;};
        static constexpr Approach routes[]={
            {{56,29},{52,70}},{{56,29},{68,60}},{{68,15},{52,70}},
            {{61,29},{59,48}},{{60,30},{63,64}},{{57,35},{56,59}},
            {{49,25},{61,65}},{{68,29},{57,67}},{{40,27},{67,69}},
            {{57,38},{58,82}},{{43,27},{62,60}},{{58,33},{57,47}},{{53,19},{54,65}}
        };
        static_assert(sizeof(routes)/sizeof(*routes)==int(MapId::Compass)-2);
        auto& approach=routes[nav.id<MapId::Serpent?int(nav.id):int(nav.id)-2];
        V inland=nav.snap(nav.site(approach.land*nav.scale),Land,0);
        V sea=nav.snap(nav.site(approach.water*nav.scale),Sea);
        return {Beacon{inland},Beacon{sea},Beacon{nav.middle},Beacon{nav.mirror(sea,1)},Beacon{nav.mirror(inland,1)}};
    }
    // Use the same folded coordinates as the coast and ore deposits. Mirror
    // every approach even when a three-player game leaves one corner empty.
    vector<Beacon> sites;
    sites.reserve(count);
    auto reflect=[&](V p,int copies){
        for(int i=0;i<copies;++i)sites.push_back(Beacon{nav.mirror(nav.site(p*nav.scale),i)});
    };
    // Each route lists the near base, outside pass, cape, interior junction
    // and central road in the southwest quarter. Main bases keep their IDs
    // as additional outposts are enabled.
    struct Outposts {V base,pass,cape,junction;float road;};
    static constexpr Outposts routes[]={
        {{56,96},{16,84},{60,76},{78,108},97}, // Badlands
        {{56,96},{16,84},{52,79},{78,108},97}, // Delta
        {{57,94},{13,83},{64,81},{74,107},114}, // Compass
        {{55,101},{10,83},{58,85},{81,106},94}, // Ember
        {{58,96},{11,80},{57,82},{74,105},103}, // Orchid
        {{56,96},{12,86},{52,80},{69,112},99}, // White
        {{58,96},{13,86},{65,82},{73,105},106}, // Mirror
        {{54,98},{8,95},{41,84},{77,110},90}, // Crown
        {{56,99},{13,81},{78,83},{80,110},94}, // Whale
        {{55,102},{10,84},{67,95},{76,109},103}, // Crescent
        {{55,99},{12,84},{60,82},{77,109},104}, // Foundry
        {{54,96},{11,81},{57,80},{78,110},113} // Starfall
    };
    static_assert(sizeof(routes)/sizeof(*routes)==2+mapCount-int(MapId::Compass));
    auto& site=routes[nav.id<MapId::Serpent?int(nav.id)-int(MapId::Badlands):int(nav.id)-int(MapId::Compass)+2];
    reflect(site.base,4);
    if(count==5)sites.push_back(Beacon{nav.middle});
    else{
        // An even number of sites splits the island between its two shores.
        reflect({89,60},2);
        reflect(site.pass,4);
        if(count==20){
            reflect(site.cape,4);
            reflect(site.junction,4);
            reflect({96,site.road},2);
        }
    }
    assert(int(sites.size())==count);
    return sites;
}
void Game::reset(MatchMode choice){
    reset(choice,nav.colossal?colossalDefaults:defaultMatches()[int(mapMode(choice))]);
}
// Set only after the local profile has finished configuring a fresh match.
// Only an AI lead commands a whole side. Support HQs plan independently.
void Game::configureDuel(int humans){
    if(!privateDuel)std::copy_n(bots,maxSides,offlineBots.begin());
    privateDuel=true;
    humanSeats=humans;
    for(int side=0;side<players;++side)bots[side]=!humanWing(side,0);
    botStyle={};space.drops={};
}
void Game::reset(MatchMode choice,const MatchRules& settings){
    // Private invitations cannot change bot assignments in the next skirmish.
    if(privateDuel)std::copy(offlineBots.begin(),offlineBots.end(),bots);
    privateDuel=false;humanSeats=0;
    field={};
    if(!nav.deck.empty()){nav.cache.clear();field.routes(*this,true);}
    nearby.clear();buildReserve.clear();
    armies={};completeRecords=true;orbit={};combatRewards=true;combatNotices.clear();
    career={};
    officer={};space={};
    stocks={};
    relay=-1;
    voyage={};
    convoy={};
    playerTraining={};botStyle={};recon={};
    opener={};openingLayoutSent=false;observed.clear();lesson={};
    mode=mapMode(choice);
    rules=mode==choice&&validRules(mode,settings)?settings:defaultMatches()[int(mode)];
    eight=nav.colossal&&eight;
    players=nav.frontier()?(eight?(teams&&players==2?2:teams?4:8):clamp(players,2,4)):2;
    teams=teams&&mode==MatchMode::Frontier&&(players==2||(eight&&players==4));
    allyAuto=true;directives={};pact={};
    practice=false;
    time=0;winner=-1;serial=ticks=nextTicket=0;result.clear();
    waves.clear();nextWave=dispatched=sent=sharedOrders=blockedSites=0;
    frontierLeader=leadTick=clinchedTick=-1;frontierHistory.clear();
    all.clear();nav.cache.clear();seams.clear();fx.clear();barrages.clear();fallout.clear();pulses.clear();
    beacons=objectives(nav,rules.outposts);
    for(auto& t:team){
        t=Side{};
        t.byOutpost.resize(beacons.size());
        t.metal=float(rules.metal)*teamSize();
        if(territory(mode))t.points=float(rules.points);
    }
    for(int s=0;s<(eight?8:nav.frontier()?4:2);++s){
        if(s<2){
            flags[s].home=nav.snap(nav.local({54,91},s),Land,0);
            flags[s].reset();
        }
        if(difficulty==Difficulty::Easy)team[s].think=14/rate();
        // Keep the first ore and construction pad close on every map.
        V port{34,75},offshore{46,79};
        if(nav.colossal){
            port=archipelago::inlet(nav,s,Yard);
            offshore=archipelago::inlet(nav,s,Mine);
        }else if(nav.id!=MapId::Sound){
            auto water=[&](float x){
                V q{x,nav.home(0).z};
                float depth=nav.id>=MapId::Serpent?-6.f:-4.f;
                while(q.z>nav.middle.z-16&&nav.coast(q)>depth)q.z-=1;
                return q;
            };
            port=water(nav.home(0).x+5);
            offshore=water(nav.home(0).x+17);
        }
        harbor[s]=nav.colossal?port:nav.mirror(port,s);
        seams.push_back(nav.local({20,98},s));
        seams.push_back(nav.colossal?offshore:nav.mirror(offshore,s));
        seams.push_back(nav.local({58,97},s));
        if(nav.colossal){
            archipelago::oreBelts(nav,s,eight,seams);
        }else if(nav.id>=MapId::Serpent){
            // Two ore belts, one near the water and the other above the
            // approach road. The shape of the bay decides which are offshore.
            for(V p:{V{10,70},V{43,70},V{77,65},V{38,110},V{60,111},V{8,109},V{51,64}})
                seams.push_back(nav.mirror(nav.site(p*nav.scale),s));
        }else if(nav.frontier()){
            for(V p:{V{80,54},V{68,106},V{27,76},V{11,71},V{48,110},V{82,83},V{44,63}})
                seams.push_back(nav.mirror(nav.site(p*nav.scale),s));
        }else{
            for(V p:{V{80,54},V{99,99},V{27,24}})seams.push_back(nav.mirror(nav.site(p*nav.scale),s));
            if(nav.id!=MapId::Sound)for(V p:{V{13,71},V{71,110},V{115,83}})
                seams.push_back(nav.mirror(nav.site(p*nav.scale),s));
            if(nav.id==MapId::Divide)for(V p:{V{45,59},V{142,103},V{83,23}})
                seams.push_back(nav.mirror(nav.site(p*nav.scale),s));
        }
        seamsPerSide=int(seams.size())/(s+1);
    }
    for(int wing=0;wing<teamSize();++wing)for(int side=0;side<players;++side)
        add(side,HQ,nav.home(seat(side,wing))).wing=wing;
    markRareDeposits();
    resetTerrain();
    recovery.reset(*this);
    economy();scan();
}
void Game::economy(){
    for(auto& t:team){
        t.rareMines=0;t.income=0;t.units=0;t.cap=0;t.load=0;t.core=false;t.held=0;
        t.coreTier=t.hqTier=0;t.advancedPower=false;
        // Committed passes keep running through power and Tech Core losses.
        for(size_t i=0;i<t.satellites.size();++i)
            if(t.satellites[i].until>ticks)t.load+=satelliteSpecs[i].power;
    }
    for(auto& e:all){
        auto& t=team[e.side];
        if(e.hp<=0)continue;
        // Passengers still belong to the army even while hidden inside a dropship.
        if(trainedUnit(e.k))++t.units;
        if(e.progress<1)continue;
        // Shutdown suspends the services of this structure without deleting
        // queued work or disconnecting it from the power grid.
        t.load+=e.upkeep();
        if(e.disabledUntil>ticks)continue;
        t.cap+=e.output();
        if(e.k==Power&&e.tier==3)t.advancedPower=true;
        if(e.k==HQ){
            t.income+=2;t.hqTier=max(t.hqTier,e.tier);
            if(!e.side&&career.enabled&&career.rank>=8)t.cap+=3;
        }
        if(e.k==Mine){
            t.income+=e.extraction()*mineBonus(e.side,e.wet);
            if(rareExtractor(e))++t.rareMines;
        }
        if(e.k==Core){t.core=true;t.coreTier=max(t.coreTier,e.tier);}
    }
    for(auto& b:beacons)if(b.scoring()){
        ++team[b.owner].held;team[b.owner].income+=1;
    }
    for(auto& t:team)t.income*=rate();
    schedule();
}
static bool nukeCore(const Entity& core){
    return core.k==Core&&core.up()&&core.tier==3&&!core.reboot;
}
string Game::nukeBlock(const Entity& core)const{
    if(core.disabledUntil>ticks)return "Tech Core is jammed";
    if(!nukeCore(core))return "Requires a tier 3 Tech Core";
    auto& t=team[core.side];
    if(t.nuke.stage!=NukeStage::Idle)return "One tactical nuke per side at a time";
    if(t.freePower()<nukePower)return "Requires "+std::to_string(nukePower)+" free power";
    return "";
}
string Game::buildNuke(Entity& core){
    if(auto reason=nukeBlock(core);!reason.empty())return reason;
    auto& t=team[core.side];
    t.nuke={NukeStage::Pending,core.id,nukeSeconds};
    schedule();
    return "";
}
string Game::cancelNuke(Entity& core){
    auto& t=team[core.side];
    if(!nukeCore(core)||t.nuke.core!=core.id||
       (t.nuke.stage!=NukeStage::Building&&t.nuke.stage!=NukeStage::Pending))
        return "No tactical nuke under construction here";
    if(t.nuke.stage==NukeStage::Building)t.metal+=floorf(nukeCost*t.nuke.remaining/nukeSeconds);
    t.nuke={};
    core.ticket=0;
    schedule();
    return "";
}
string Game::launchNuke(Entity& core,V target){
    auto& n=team[core.side].nuke;
    if(core.disabledUntil>ticks)return "Tech Core is jammed";
    if(!nukeCore(core)||n.stage!=NukeStage::Ready||n.core!=core.id)
        return "No tactical nuke ready here";
    if(!(target.x>=0&&target.x<nav.W&&target.z>=0&&target.z<nav.H))return "Choose a point on the map";
    n={NukeStage::Incoming,core.id,nukeWarning,false,target};
    return "";
}
string Game::satelliteBlock(int side,Satellite kind,bool prepaid)const{
    if(side<0||side>=players||size_t(kind)>=satelliteSpecs.size())return "Invalid satellite request";
    if(winner>=0)return "Match over";
    const auto& t=team[side];
    const auto& pass=t.satellites[int(kind)];
    const auto& info=satelliteSpecs[int(kind)];
    if(pass.until>ticks)return string(info.name)+" pass active";
    if(pass.ready>ticks)return string(info.name)+" ready in "+std::to_string(int(ceilf((pass.ready-ticks)*dt)))+"s";
    if(std::none_of(all.begin(),all.end(),[&](const Entity& e){
        return e.side==side&&e.k==Core&&e.up()&&!e.reboot&&e.disabledUntil<=ticks&&e.tier>=satelliteTier;
    }))return "Requires a tier "+std::to_string(satelliteTier)+" Tech Core";
    if(!prepaid&&t.metal<info.cost)return "Need "+std::to_string(int(ceilf(info.cost-t.metal)))+" more metal";
    if(t.freePower()<info.power)return "Requires "+std::to_string(info.power)+" free power";
    return "";
}
string Game::callSatellite(int side,Satellite kind,V p,bool prepaid){
    if(auto why=satelliteBlock(side,kind,prepaid);!why.empty())return why;
    if(!(p.x>=0&&p.x<nav.W&&p.z>=0&&p.z<nav.H))return "Choose a point on the map";
    auto& t=team[side];
    const auto& info=satelliteSpecs[int(kind)];
    if(!prepaid)t.metal-=info.cost;
    t.load+=info.power;
    t.satellites[int(kind)]={p,ticks+info.seconds*ticksPerSecond,ticks+passCooldown(side,kind)*ticksPerSecond};
    if(kind==Satellite::Recon)scan();
    return "";
}
static Job trainingStatus(const Side& t,const TrainingOrder& order,bool paid){
    if(order.experimental&&!t.labReady())return Job::Tech;
    if(order.needsCore()&&!t.core)return Job::Tech;
    if(t.freePower()<order.power())return Job::Power;
    if(!paid&&t.metal<order.cost())return Job::Metal;
    return Job::Running;
}
static void reserveFront(Side& t,Entity& f){
    const auto& order=f.queue.front();
    f.job=trainingStatus(t,order,f.built>=0);
    if(f.job==Job::Power)t.powerWait=true;
    if(f.job!=Job::Running)return;
    if(f.built<0){t.metal-=order.cost();f.built=0;}
    t.reserved+=order.power();
}
void Game::schedule(){
    // Charge a front job once, when it can run. Recompute its reservation when
    // power or technology changes. A repeat goes behind already-waiting jobs.
    vector<Entity*> ready;
    for(auto& t:team){
        t.reserved=0;t.powerWait=false;
        auto& n=t.nuke;
        if(n.stage!=NukeStage::Building&&n.stage!=NukeStage::Ready)continue;
        auto* core=get(n.core);
        if(!core||!nukeCore(*core))n={};
        else if(n.stage==NukeStage::Building)ready.push_back(core);
    }
    for(auto& f:all){
        f.job=Job::Idle;
        if(f.up()&&f.disabledUntil<=ticks&&!f.queue.empty())ready.push_back(&f);
    }
    std::sort(ready.begin(),ready.end(),[](auto a,auto b){return a->ticket<b->ticket;});
    for(auto* f:ready){
        auto& t=team[f->side];
        if(f->k!=Core){reserveFront(t,*f);continue;}
        if(f->disabledUntil>ticks){t.nuke.paused=true;continue;}
        t.nuke.paused=t.freePower()<nukePower;
        if(t.nuke.paused)t.powerWait=true;
        else t.reserved+=nukePower;
    }
    // An unpaid project must not displace production already using the grid.
    for(auto& t:team)if(t.nuke.stage==NukeStage::Pending){
        auto* core=get(t.nuke.core);
        if(!core||!nukeCore(*core)){t.nuke={};continue;}
        if(core->disabledUntil>ticks||t.metal<nukeCost)continue;
        if(t.freePower()<nukePower){t.powerWait=true;continue;}
        t.metal-=nukeCost;
        t.reserved+=nukePower;
        t.nuke.stage=NukeStage::Building;
        core->ticket=++nextTicket;
    }
}

// Run once after existing front jobs have reserved their resources. Doing
// this inside enqueue would disturb partially assembled production groups.
void Game::shareProduction(){
    vector<Entity*> donors,helpers;
    for(auto& f:all){
        if(!f.canShare()||!f.share||f.repeat||!f.up()||f.disabledUntil>ticks)continue;
        if(f.queue.empty())helpers.push_back(&f);
        else if(f.queue.size()>1&&producing(f))donors.push_back(&f);
    }
    if(donors.empty()||helpers.empty())return;
    auto compatible=[&](const Entity& from,const Entity& to){
        if(from.side!=to.side||from.wing!=to.wing||from.k!=to.k)return false;
        Kind route=to.k==Factory?Tank:Boat;
        if(to.k!=Field&&access(route,to.p,from.p)!=Access::Direct)return false;
        for(auto& wave:waves)for(auto& slot:wave.slots)
            if(!slot.member&&slot.producer==from.id&&slot.index==1){
                auto path=access(from.queue[1],to.p,wave.stage);
                return path==Access::Direct||path==Access::Support;
            }
        return true;
    };
    // Deal the oldest unpaid jobs in rounds, giving each idle line a chance
    // to start before assigning it more. Running jobs never change hands.
    bool moved;
    do{
        moved=false;
        for(auto* helper:helpers){
            auto& t=team[helper->side];
            Entity* donor=nullptr;
            for(auto* f:donors){
                if(f->queue.size()<=helper->queue.size()+1||(donor&&f->queue.size()<=donor->queue.size()))continue;
                if(helper->queue.empty()&&trainingStatus(t,f->queue[1],false)!=Job::Running)continue;
                if(compatible(*f,*helper))donor=f;
            }
            if(!donor)continue;
            // Track queue positions, not unit types. Two identical orders
            // can belong to different groups or have unrelated rally points.
            for(auto& wave:waves)for(auto& slot:wave.slots){
                if(slot.member||slot.producer!=donor->id)continue;
                if(slot.index==1)slot={helper->id,int(helper->queue.size())};
                else if(slot.index>1)--slot.index;
            }
            helper->queue.push_back(donor->queue[1]);
            donor->queue.erase(donor->queue.begin()+1);
            if(helper->queue.size()==1){
                helper->ticket=++nextTicket;helper->built=-1;
                reserveFront(t,*helper);
            }
            if(!helper->side)++sharedOrders;
            moved=true;
        }
    }while(moved);
}
static void controlOutpost(Beacon& b,int players,float rate){
    int lead=-1,best=0,next=0;
    for(int s=0;s<players;++s){
        int points=b.weight[s];
        if(points>best){next=best;best=points;lead=s;}
        else next=max(next,points);
    }
    b.contested=next>0;
    if(best==next)return;
    float pace=dt*rate*(1.f+.5f*min(4,best-next-1))/5;
    if(b.claimant>=0&&b.claimant!=lead){
        b.claim=max(0.f,b.claim-pace);
        if(b.claim<.0001f){b.claim=0;b.claimant=b.owner=-1;}
    }else{
        b.claimant=lead;b.claim=min(1.f,b.claim+pace);
        if(b.claim>=.9999f){b.owner=lead;b.claim=1;}
    }
}
void Game::score(){
    if(!waves.empty())updateWaves(); // Production and losses have both settled this tick.
    for(auto& b:beacons){
        b.weight={};
        for(auto& e:all)if(e.up()&&!e.reboot&&sq(b.p-e.p)<=Beacon::radius*Beacon::radius)
            b.weight[e.side]+=captureWeight(e.k,e.fixed);
        int owner=b.owner;
        if(mode==MatchMode::Frontier){
            controlOutpost(b,players,rate());
            if(owner!=b.owner&&b.owner>=0)career.secured(*this,int(&b-beacons.data()));
            continue;
        }
        b.contested=b.weight[0]&&b.weight[1];
        if(int margin=b.balance()){
            int s=margin<0;
            // One point of advantage takes five seconds. Additional strength
            // speeds the flip up to 3x, preserving time for a response.
            float delta=dt*rate()*(1.f+.5f*min(4,abs(margin)-1))/5;
            b.claim=clamp(b.claim+(s?-delta:delta),-1.f,1.f);
            if(fabsf(b.claim)<.0001f)b.claim=0;
            if((b.owner==0&&b.claim<=0)||(b.owner==1&&b.claim>=0))b.owner=-1;
            if((s?-b.claim:b.claim)>=.9999f){b.claim=s?-1.f:1.f;b.owner=s;}
        }
        if(owner!=b.owner&&b.owner>=0)career.secured(*this,int(&b-beacons.data()));
    }
    if(teams&&!bots[0])updateDirectives(*this);
    if(career.enabled)orbit.step(*this);
    // The private command bar has no orbital purchases for either player.
    if(!privateDuel)space.step(*this);
    economy();
    if(practice)return;
    // Respect any power just claimed by a factory or an orbital delivery.
    if(space.drops.enabled)space.drops.step(*this);
    if(mode==MatchMode::Frontier){
        int top=-1,leader=drawCode(),second=-1;
        for(int i=0;i<int(beacons.size());++i){
            auto& b=beacons[i];
            if(b.scoring())++team[b.owner].byOutpost[i];
        }
        std::array<int,maxSides> scores{};
        for(int s=0;s<players;++s){
            auto& t=team[s];
            int points=t.pointsPerSecond();
            t.bonusTicks+=points-t.held;
            t.outpostTicks+=points;
            scores[s]=t.outpostTicks;
            if(scores[s]>top){second=top;top=scores[s];leader=s;}
            else{
                second=max(second,scores[s]);
                if(scores[s]==top)leader=drawCode();
            }
        }
        if(leader!=frontierLeader){frontierLeader=leader;leadTick=ticks;}
        // A clean sweep earns double for every site still on the clock.
        int remaining=max(0,rules.minutes*60*20-ticks);
        int maxGain=2*int(beacons.size());
        if(clinchedTick<0&&top-second>remaining*maxGain)clinchedTick=ticks;
        bool reached=rules.points>0&&top>=rules.points*20;
        if(ticks%100==0||reached)frontierHistory.push_back(scores);
        if(reached)finish(leader,"Outpost point target reached");
        else if(timeUp())finish(leader,"Total points at the time limit");
        return;
    }
    if(!find(0,HQ)||!find(1,HQ)){
        finish(!find(0,HQ)?(!find(1,HQ)?2:1):0,"Headquarters destroyed");return;
    }
    if(mode==MatchMode::Flags||mode==MatchMode::Hill){
        if(mode==MatchMode::Flags)updateFlags();
        else if(beacons[2].scoring())++team[beacons[2].owner].hillTicks;
        bool flagsMode=mode==MatchMode::Flags;
        auto total=[&](const Side& side){return flagsMode?side.captures:side.hillTicks;};
        int a=total(team[0]),b=total(team[1]);
        bool reached=rules.points>0&&max(a,b)>=rules.points*(flagsMode?1:20);
        if(reached||timeUp())finish(a==b?2:a<b,flagsMode?
            (reached?"Flag target reached":"Flags at the time limit"):
            (reached?"Hill target reached":"Time holding C at the limit"));
        return;
    }
    if(mode==MatchMode::Siege){
        if(timeUp()){
            float diff=find(0,HQ)->hp-find(1,HQ)->hp;
            finish(diff==0?2:diff<0,"HQ health at the time limit");
        }
        return;
    }
    int lead=team[0].held-team[1].held;
    if(lead!=0){
        Side& loser=team[lead>0];
        // One beacon costs 3 or 20 four-hundredths of a point per tick.
        // Keep equal control time worth exactly the same at any starting score.
        double remaining=loser.points-abs(lead)*dt*drainRate();
        loser.points=max(0.,std::round(remaining*400)/400);
        if(loser.points<=0)finish(lead>0?0:1,"Territorial dominance");
    }
    if(timeUp()&&winner<0){
        double diff=team[0].points-team[1].points;
        finish(diff==0?(lead==0?2:lead<0):diff<0,
            diff==0&&lead!=0?"More scoring beacons at the limit":blitz()?"Blitz time limit":"Classic time limit");
    }
}
void Game::updateFlags(){
    for(int side:{0,1}){
        auto& flag=flags[side];
        if(flag.carrier){
            auto* unit=get(flag.carrier);
            if(unit&&runner(*unit)){flag.p=unit->p;continue;}
            flag.carrier=0;flag.dropped=true;flag.returnTick=ticks+int(20/dt);
        }
        if(flag.dropped){
            bool returned=ticks>=flag.returnTick;
            for(auto& e:all)if(e.side==side&&runner(e)&&dist(e.p,flag.p)<=Flag::radius)returned=true;
            if(returned){flag.reset();continue;}
        }
        for(auto& e:all)if(e.side!=side&&runner(e)&&dist(e.p,flag.p)<=Flag::radius){
            flag.carrier=e.id;flag.dropped=false;flag.p=e.p;
            if(e.escort)unpair(e); // The flag carrier needs its own return route.
            // A direct trip returns automatically. Respect an explicit route.
            if(e.orders.empty()||(e.orders.size()==1&&!e.orders.front().patrol&&!e.orders.front().focus&&
                !e.orders.front().construction&&dist(e.orders.front().p,e.p)<Flag::radius+2))
                command(e,flags[e.side].home);
            break;
        }
    }
    // Resolve both pickups before either team can score.
    for(int side:{0,1}){
        auto& stolen=flags[!side];auto& own=flags[side];
        if(stolen.carrier&&!own.carrier&&!own.dropped&&dist(stolen.p,own.home)<=Flag::radius){
            ++team[side].captures;
            stolen.reset();
        }
    }
}
bool Game::reconCovers(int side,V point)const{
    constexpr int index=int(Satellite::Recon);
    constexpr float radius=satelliteSpecs[index].radius;
    const auto& pass=team[side].satellites[index];
    return pass.until>ticks&&sq(point-pass.p)<=radius*radius&&!convoy.blackout(ticks,point,nav.middle);
}
void Game::scan(){
    revealGround();
    const auto conditions=career.climate(ticks,nav.seed);
    const bool fog=conditions.sky==1;
    const float sight=lightSight[conditions.light];
    nearby.build(all,nav.W,nav.H);
    struct Observer {float range=0;bool high=false;};
    vector<Observer> eyes(all.size());
    float outer=16;
    vector<const Entity*> jammers,radars;
    for(size_t i=0;i<all.size();++i){
        const auto& a=all[i];
        if(!a.up())continue;
        if(a.k==Jammer&&a.disabledUntil<=ticks)jammers.push_back(&a);
        if(a.k==Radar&&a.disabledUntil<=ticks)radars.push_back(&a);
        auto& eye=eyes[i];
        eye.range=(a.experimental&&a.k==Arty?19.f:a.k==Jet?32:max(a.type().range+2,a.mobile()?19.f:15.f))*sight;
        if(a.mobile()&&!a.plane()&&a.type().domain!=Sea){
            const auto tile=nav.tiles[nav.cell(a.p)];
            eye.range*=rule(tile).vision;
            eye.high=tile==Surface::Ridge;
        }
        outer=max(outer,eye.range);
    }
    for(auto& e:all){
        e.sight=0;e.contacts={};
        if(!e.active())continue;
        // A jammer screens its own side against remote sensors. Friendly
        // scouts still get their ordinary visual and close detection checks.
        bool blackout=convoy.blackout(ticks,e.p,nav.middle)||
            std::any_of(jammers.begin(),jammers.end(),[&](auto* j){return j->screens(e.side,e.p,ticks);});
        if(!blackout&&!submarine(e.k))for(int s=0;s<players;++s)
            if(s!=e.side&&reconCovers(s,e.p))e.contacts[s]=2;
        bool cloaked=e.abilityUntil>ticks&&(e.k==Phantom||e.k==Mole);
        const bool ambush=coast::ambush(*this,e);
        bool concealed=cloaked||ambush;
        // Resolve sensors before optical checks, so a radar built after
        // the observer gives it the same benefit as one built before it.
        if(!blackout&&!concealed)for(auto* a:radars){
            if(a->side==e.side)continue;
            auto& contact=e.contacts[a->side];
            if(contact==2)continue;
            const float d=sq(e.p-a->p),radar=radarReach(a->level(),a->side),sonar=sonarReach(a->level(),a->side);
            if(d<radar*radar)contact=1;
            if(submarine(e.k)&&d<sonar*sonar)contact=2;
        }
        const bool hidden=fog&&e.mobile()&&!e.plane()&&
            (nav.tiles[nav.cell(e.p)]==Surface::Reeds||shelter(e.p,Fir));
        for(int index:nearby.query(all,e.p,outer,false)){
            const auto& a=all[index];
            if(!eyes[index].range||a.side==e.side)continue;
            auto& contact=e.contacts[a.side];
            if(contact==2)continue;
            float d=sq(e.p-a.p);
            if(a.k==Sweeper&&d<=14*14)contact=2;
            else if(cloaked){
                if(d<4*4||(e.k==Phantom&&a.k==Jet&&d<=12*12))contact=2;
            }else if(submarine(e.k)){
                if((a.k==Boat||a.k==Gunship||a.k==Kraken)&&d<16*16)contact=2;
            }else{
                float vision=eyes[index].range;
                bool high=eyes[index].high;
                // A radar track lifts the fog penalty at this contact
                // without turning a distant ping into a firing solution.
                if(fog&&!high&&!contact)vision*=hidden?.64f:.8f;
                if(ambush&&!high&&!a.plane())vision=min(vision,8.f);
                if(d<vision*vision)contact=2;
            }
            if(players==2&&contact==2)break;
        }
        e.sight=e.contacts[e.side?0:1];
    }
    nearby.clear();
}
string Game::convertFactory(Entity& f,bool commit){
    if(f.k!=Factory||!f.up()||f.experimental||f.disabledUntil>ticks)return "Choose an active land factory";
    if(f.tier!=3||!team[f.side].labReady())return "Requires tier 3 HQ, Tech Core, power reactor and land factory";
    if(!f.queue.empty()||!f.fabrication.empty()||f.repeat)return "Finish the factory queue and turn off repeat first";
    auto& side=team[f.side];
    if(side.freePower()<conversionPower)return "Conversion needs 8 free power";
    if(side.metal<conversionCost)return "Conversion needs 1,800 metal";
    if(commit){
        side.metal-=conversionCost;
        f.experimental=true;f.share=false;f.wing=0;economy();
    }
    return "";
}
string Game::canEnqueue(const Entity& f,Kind k){
    if(!f.up()||!producer(f.k))return "Factory not ready";
    if(f.experimental){
        if(f.queue.size()>=30)return "Queue full";
        if(f.k!=Factory||(k!=Arty&&k!=Tank))return "Experimental factory produces Skyfall or Bastion";
        if(!team[f.side].labReady())return "Requires tier 3 HQ, Tech Core and power reactor";
        int slots=0;
        for(auto& unit:all)if(unit.side==f.side&&unit.hp>0&&unit.experimental){
            if(unit.k==Factory)slots+=int(unit.up())-int(unit.queue.size());
            else --slots;
        }
        return slots<=0?"One experimental per experimental factory":"";
    }
    bool allowed=false;
    for(int i=0;i<slotsFor(f.k);++i)if(product(f.k,i)==k)allowed=true;
    if(!allowed)return "Wrong producer";
    if(heavy(k)&&!team[f.side].core)return "Build a Tech core first";
    if(flagship(k)){
        // Pool the slots so a transfer, lost producer or a loaded legacy
        // save cannot leave a hull tied to a building that no longer exists.
        int capacity=0,used=0;
        for(const auto& b:all)if(b.hp>0&&b.side==f.side){
            if(b.k==k)++used;
            if(b.k!=f.k)continue;
            if(b.up()&&!b.experimental)++capacity;
            used+=int(std::count(b.queue.begin(),b.queue.end(),k));
        }
        if(used>=capacity)return string(spec[k].name)+" slots full. Build another "+spec[f.k].name+".";
    }
    if(f.queue.size()>=30)return "Queue full";
    return "";
}
string Game::enqueue(Entity& f,Kind k,bool fromProfile,bool loaded,const Cargo& cargo){
    if(loaded&&!loadsTransport(f.k,k))return "Choose an airfield or naval yard for that transport";
    if(!loaded&&!cargo.empty())return "Choose a loaded transport";
    if(auto error=canEnqueue(f,k);!error.empty())return error;
    TrainingOrder order{k,f.id,fromProfile,0,loaded,0,loaded&&cargo.empty()?defaultCargo(k):cargo};
    order.experimental=f.experimental;
    if(loaded&&!validCargo(k,order.cargo))return "Choose eligible land vehicles within the seat limit";
    if(order.needsCore()&&!team[f.side].core)return "Build a Tech core first";
    f.queue.push_back(std::move(order));
    // A unit-only opening lesson cannot distinguish a preloaded transport
    // from an empty one. Exact loadouts live in the player's saved unit mix.
    if(!f.side&&!f.wing&&!f.experimental&&!fromProfile&&!loaded&&k!=Engineer&&teaching()&&lesson.training.size()<maxOpening){
        f.queue.back().example=++lesson.next;
        lesson.training.emplace_back(lesson.next,k);
    }
    if(f.queue.size()==1){
        f.ticket=++nextTicket;f.built=-1;
        schedule();
    }
    return "";
}
BatchResult Game::enqueueBatch(const vector<int>& ids,Kind k,int count,bool loaded,const Cargo& cargo){
    vector<Entity*> sites;
    for(int id:ids)if(auto* e=get(id);e&&e->side==0&&e->up()&&producer(e->k)&&
        (sites.empty()||(e->k==sites.front()->k&&e->experimental==sites.front()->experimental)))sites.push_back(e);
    if(sites.empty())return {0,"Select a completed production building"};
    // A quantity is a total. Use the shortest queue, preferring idle sites.
    for(int i=0;i<count;++i){
        auto* site=*std::min_element(sites.begin(),sites.end(),[](auto a,auto b){
            return a->queue.size()<b->queue.size();
        });
        string error=enqueue(*site,k,false,loaded,cargo);
        if(!error.empty())return {i,error};
    }
    return {count,{}};
}
void Game::cancel(Entity& f){
    if(f.queue.empty())return;
    if(f.queue.back().replacement)buildReserve.clear();
    if(int sample=f.queue.back().example;sample&&teaching()){
        auto& jobs=lesson.training;
        jobs.erase(std::remove_if(jobs.begin(),jobs.end(),[&](auto job){return job.first==sample;}),jobs.end());
    }
    if(f.queue.size()==1&&f.built>=0)team[f.side].metal+=f.queue.front().cost();
    f.queue.pop_back();
    if(!waves.empty())updateWaves(); // Retire the slot before it can be reused.
    if(f.queue.empty()){f.built=0;f.ticket=0;schedule();}
}
void Game::cancelSite(Entity& site){
    if(site.side||site.hp<=0||site.progress>=1||site.mobile())return;
    if(teaching()){
        for(auto& item:observed)if(item.kind==site.k&&item.id>site.id&&item.count>1)--item.count;
        observed.erase(std::remove_if(observed.begin(),observed.end(),[&](auto item){return item.id==site.id;}),observed.end());
    }
    if(!buildReserve.empty()){
        buildReserve.erase(std::remove_if(buildReserve.begin(),buildReserve.end(),
            [&](auto& o){return o.focus==site.id;}),buildReserve.end());
        if(buildReserve.empty())stopBuildRecovery();
    }
    team[0].metal+=floorf(site.type().cost*(1-site.progress));
    site.hp=0;
    for(auto& e:all)if(e.side==0){
        e.orders.erase(std::remove_if(e.orders.begin(),e.orders.end(),
            [&](auto& order){return order.focus==site.id;}),e.orders.end());
    }
}
string Game::checkFootprint(int side,Kind k,V& p,bool planning,const Entity* moving)const{
    if(k==Mine){
        if(seams.empty())return "No ore deposits";
        V near=seams.front();
        for(V v:seams)if(sq(p-v)<sq(p-near))near=v;
        if(dist(p,near)>5)return "Place on a gold ore deposit";
        p=near;
    }else p=snapSite(k,p);
    auto& type=spec[k];
    V size=footprint(k);
    if(p.x<size.x||p.x>nav.W-size.x||p.z<size.z||p.z>nav.H-size.z)return "Too close to map edge";
    if(type.domain==Land&&nav.coast(p)<type.size*.72f)return "Requires dry land";
    if(type.domain==Sea&&nav.coast(p)>-2.1f)return "Requires open water";
    for(auto& bridge:field.spans)if(bridge.hp&&bridge.gap(p)<type.size+1.5f)return "Leave the crossing clear";
    for(auto& b:beacons){
        if(nav.frontier()&&dist(b.p,p)<14.f+len(size))return "Leave the abandoned base clear";
        if(dist(b.p,p)<type.size+3)return "Leave the beacon clear";
    }
    if(mode==MatchMode::Flags&&!practice)
        for(auto& f:flags)if(dist(f.home,p)<type.size+Flag::radius)return "Leave the flag clear";
    for(auto& e:all)if(&e!=moving&&e.hp>0){
        // A distant plan cannot reveal a hidden building or lock out a rival.
        if(!e.mobile()&&(!planning||e.side==side||seen(e,side)==2)&&overlaps({k,p},{e.k,e.p}))return "Site occupied";
        if(e.side==side&&e.hasBuildOrders())for(auto& o:e.orders)
            if(o.planned!=MeshCount&&overlaps({k,p},{o.planned,o.p}))return "Site reserved";
    }
    if(!side)for(const auto& o:buildReserve)
        if(o.planned!=MeshCount&&overlaps({k,p},{o.planned,o.p}))return "Site reserved";
    if(k!=Mine)for(V v:seams)if(dist(p,v)<type.size+1.2f)return "Reserved for an extractor";
    return "";
}
string Game::checkSite(const Entity& eng,Kind k,V& p,bool planning)const{
    if(eng.escort)return "Release the pair to build with its escort";
    if(!eng.up()||(!eng.builds()&&!(eng.fixed&&k==Power))||k<=HQ||k>ShieldHub)return "Select an engineer";
    if(eng.reboot>0)return "HQ recovering";
    if(auto error=checkFootprint(eng.side,k,p,planning);!error.empty())return error;
    if(eng.fixed){
        if(dist(p,eng.p)>reactorReach)return "Build closer to your HQ";
        if(eng.pendingSite())return "HQ reactor already queued";
        for(auto& b:all)if(b.hp>0&&b.builder==eng.id&&b.progress<1)return "HQ already building a reactor";
    }
    if(eng.k==HQ&&dist(nav.snap(p,Shallow),p)>=5.8f)return "Use a hover engineer offshore";
    return "";
}

int relocateCost(const Entity& unit){
    return max(20,int(ceilf(unit.type().cost*.25f)));
}
static bool touchesSite(V center,float radius,Kind building,V site){
    V d=center-site,size=footprint(building);
    V gap{max(0.f,fabsf(d.x)-size.x),max(0.f,fabsf(d.z)-size.z)};
    return sq(gap)<radius*radius;
}
string Game::relocate(Entity& e,V& p,bool commit){
    if(winner>=0)return "Match over";
    if(e.side||get(e.id)!=&e||!e.up()||e.reboot)return "Select a completed unit or building";
    if(e.k==Depot&&housed(e))return "Deploy the garrison first.";
    if(e.k==HQ)return "HQ cannot be relocated";
    if(e.partner||e.escort)return "Unpair first";
    if(e.wave)return "Finish the group order first";
    if(mode==MatchMode::Flags&&flags[1].carrier==e.id)return "Return the flag first";
    if(e.boarding()||e.inbound()||e.loading||e.fetch||cargoCount(e,true)||deckCount(e,true))
        return "Finish transport orders first";
    for(auto& o:e.orders)if(o.construction||o.repair||o.secure>=0)return "Finish the engineer task first";
    if(!(p.x>=0&&p.x<nav.W&&p.z>=0&&p.z<nav.H))return "Choose a point on the map";
    if(dist(e.p,p)>relocateRange)return "Stay within 16 units";
    if(e.mobile()){
        // Use a nearby legal cell, but never turn recovery into a ferry ride.
        V from=e.p;
        auto domain=e.type().domain;
        if(!nav.ok(nav.cell(from),domain))from=nav.snap(from,domain);
        auto route=access(e.k,from,p,1.5f,&p);
        if(route!=Access::Direct&&route!=Access::Support)return "Choose reachable terrain";
    }else if(auto error=checkFootprint(e.side,e.k,p,true,&e);!error.empty())return error;
    if(dist(e.p,p)>relocateRange)return "Stay within 16 units";
    if(dist(e.p,p)<.5f)return "Choose a different spot";
    int price=relocateCost(e);
    auto& bank=team[e.side];
    if(bank.metal<price)return "Need "+std::to_string(int(ceilf(price-bank.metal)))+" more metal";
    for(auto& other:all){
        if(&other==&e||!other.active())continue;
        if(other.side==e.side&&other.fetch==e.id)return "Wait for dropship pickup";
        if(other.plane()!=e.plane())continue;
        // Never let previews disclose concealed contacts. Check fixed obstacles
        // at commit and let normal separation resolve unseen mobile contacts.
        if(other.side!=e.side&&seen(other,e.side)!=2){
            if(commit&&!other.mobile()&&(e.mobile()?touchesSite(p,e.type().size,other.k,other.p):
                overlaps({e.k,p},{other.k,other.p})))return "Cannot recover here";
            continue;
        }
        if(e.mobile()&&other.mobile()){
            if(dist(p,other.p)<e.type().size+other.type().size)return "Leave room for other units";
        }else if(e.mobile()&&touchesSite(p,e.type().size,other.k,other.p))return "Destination occupied";
        else if(other.mobile()&&touchesSite(other.p,other.type().size,e.k,p))return "Destination occupied";
    }
    if(!commit)return "";
    bank.metal-=price;
    e.p=p;e.shore=nav.coast(p);e.wet=e.shore<0;
    if(e.mobile()){
        e.orders.clear();e.moving=e.returning=false;e.finishedTick=-1;
    }
    clearGround(e);
    if(e.k==Mine)economy();
    scan();
    return "";
}
string Game::stamp(Entity& eng,const vector<PlannedSite>& sites,bool commit,bool automatic,bool fromProfile,bool solo){
    if(!eng.builds()||!eng.up())return "Select an engineer or Command mech";
    if(automatic&&(eng.k!=Engineer||eng.partner))return "Use an unpaired engineer for Auto build";
    if(sites.empty())return "Empty layout";
    // A map-wide deposit sweep is bounded by the map and builder queue.
    // Saved templates and ordinary building grids retain the 100-site limit.
    bool sweep=automatic&&sites.size()>maxLayout&&sites.size()<=seams.size()&&
        std::all_of(sites.begin(),sites.end(),[](const PlannedSite& s){return s.k==Mine;});
    if(sites.size()>maxLayout&&!sweep)return "Layout exceeds "+std::to_string(maxLayout)+" buildings";
    if(eng.orders.size()+sites.size()>maxBuilderOrders)return "Builder queue full";
    for(size_t i=0;i<sites.size();++i){
        const auto& site=sites[i];
        if(site.k<(automatic?Mine:Power)||site.k>ShieldHub)return "Invalid building in layout";
        V p=site.p;
        if(auto error=checkSite(eng,site.k,p,true);!error.empty())return error;
        if(p.x!=site.p.x||p.z!=site.p.z)return "Align layout to the build grid";
        for(size_t j=0;j<i;++j)if(overlaps(site,sites[j]))return "Sites overlap";
    }
    if(commit){
        eng.wave=0;eng.finishedTick=-1;
        for(auto& site:sites){
            eng.orders.push_back({site.p,0,false,-1,true,site.k});
            eng.orders.back().autoBuild=automatic&&!solo;
            eng.orders.back().fromProfile=fromProfile;
        }
    }
    return "";
}
Entity& Game::startSite(const Entity& eng,Kind k,V p,bool fromProfile){
    team[eng.side].metal-=spec[k].cost;
    // A validated building uses the build grid, even at a shoreline where
    // the builder's navigation goal is offset from the footprint center.
    auto& site=addAt(eng.side,k,p);
    site.wing=eng.wing;
    site.progress=0;site.hp=site.type().hp*.2f;site.builder=eng.id;
    if(!eng.wing&&!fromProfile)observeOpening(site);
    clearGround(site);
    return site;
}
string Game::place(Entity& eng,Kind k,V& p,bool commit,bool append,bool automatic){
    if(auto error=checkSite(eng,k,p);!error.empty())return error;
    // A second construction order preserves earlier projects. Ordinary move
    // commands still replace orders unless the player holds Shift.
    if(!eng.fixed&&!eng.orders.empty()){
        if(std::any_of(eng.orders.begin(),eng.orders.end(),[](auto& o){return o.construction;}))append=true;
        if(append&&eng.orders.size()>=maxBuilderOrders)return "Builder queue full";
    }
    if(!commit)return "";
    if(team[eng.side].metal<spec[k].cost){
        // Keep the exact build grid or ore position, just like a stamped site.
        // The fixed HQ's separate training queue and rally point stay intact.
        if(!append)eng.orders.clear();
        eng.wave=0;eng.finishedTick=-1;
        eng.orders.push_back({p,0,false,-1,true,k});
    }else{
        auto& e=startSite(eng,k,p);
        if(!eng.fixed)command(eng,p,append,e.id);
    }
    if(automatic&&eng.k==Engineer&&!eng.orders.empty())eng.orders.back().autoBuild=true;
    return "";
}
bool Game::command(Entity& e,V p,bool append,int focus,bool patrol,int beacon){
    if(e.escort||(e.partner&&focus==e.partner)||e.carrier||e.loading)return false;
    p=nav.bounds(p,1.6f);
    auto* contact=get(focus);
    bool attack=contact&&contact->side!=e.side;
    if(contact&&!attack&&e.mobile()&&contact->mobile()&&
       (contact==&e||followLoop(*contact,{e.id})))return false;
    if(attack&&(ceasefire(e.side,contact->side)||seen(*contact,e.side)!=2))return false;
    if(attack&&(e.mobile()||!producer(e.k))&&!canHit(e,*contact))return false;
    if(patrol||focus||beacon>=int(beacons.size()))beacon=-1;
    if(!e.mobile()){
        if(!producer(e.k)){
            if(attack)e.orders={{contact->p,focus,false}};
            return attack;
        }
        if(!append)e.rally.clear();
        if(e.rally.size()>=16)return false;
        e.rally.push_back({p,focus,patrol,beacon});
        return true;
    }
    if(e.k==Behemoth&&beacon<0){
        p=focus?nav.snapLand(p,e.p):nav.snap(p,Land);
        if(access(e.k,e.p,p)==Access::Blocked)return false;
    }
    if(beacon>=0){
        // Keep legal formation slots. Otherwise find a reachable point
        // inside the ring before replacing the unit's current orders.
        V center=beacons[beacon].p;
        V from=append&&!e.orders.empty()&&e.type().domain==Land?e.orders.back().p:e.p;
        Access route=dist(p,center)<=Beacon::radius-.2f?access(e.k,from,p):Access::Blocked;
        if(route==Access::Blocked)route=access(e.k,from,center,Beacon::radius,&p);
        if(route==Access::Blocked)return false;
        if(route==Access::Support)beacon=-1;
    }
    // Replacing either kind of reservation frees its slot immediately.
    if(e.inbound()||e.boarding())append=false;
    if(e.boarding()){
        auto* ferry=get(e.orders.front().focus);
        if(ferry&&cargoCount(*ferry,true)==1)cancelLift(*ferry);
    }
    if(!append)e.orders.clear();
    if(e.duty.slot)e.duty.move=Maneuver::None;
    bool anchor=patrol&&(e.orders.empty()||!e.orders.back().patrol);
    size_t limit=e.builds()?maxBuilderOrders:maxOrders;
    if(e.orders.size()+(anchor?2:1)>limit)return false;
    e.wave=0;e.finishedTick=-1;
    if(transport(e.k)&&!append)e.fetch=0;
    if(beacon<0&&e.k!=Behemoth){
        if(!nav.colossal&&e.type().domain==Land&&dist(p,nav.middle)<9*nav.scale)p=nav.snap(p,Land,1);
        else p=nav.snap(p,e.type().domain);
    }
    if(anchor){
        V origin=e.orders.empty()?e.p:e.orders.back().p;
        if(!e.orders.empty()&&e.orders.back().planned!=MeshCount)origin=nav.snap(origin,e.type().domain);
        e.orders.push_back({origin,0,true});
    }
    bool construction=contact&&!attack&&e.builds()&&contact->progress<1;
    e.orders.push_back({p,focus,patrol,beacon,construction});
    e.orders.back().repair=e.k==Engineer&&contact&&!attack&&contact->up()&&!contact->mobile()&&
        contact->hp<contact->type().hp;
    return true;
}
// A guard line is an explicit patrol route. Never include the unit's starting
// position (or an earlier Shift-queued patrol) in its repeating section.
bool Game::guardLine(Entity& e,V start,V end,bool append){
    if(!e.mobile()||!e.up()||e.reboot||e.loading||e.boarding()||e.inbound())return false;
    start=nav.bounds(start,1.6f);end=nav.bounds(end,1.6f);
    bool sweep=sq(end-start)>.0001f;
    size_t limit=e.builds()?maxBuilderOrders:maxOrders;
    if(append&&e.orders.size()+(sweep?2:1)>limit)return false;
    if(sweep){
        // Don't discard a working order or strand a tank requesting a ferry
        // on every turn. Both legs must be reachable with its own movement.
        auto reachable=[&](V from,V to){
            auto path=access(e.k,from,to);
            return path==Access::Direct||path==Access::Support;
        };
        V origin=append&&!e.orders.empty()?e.orders.back().p:e.p;
        if(!reachable(origin,start)||!reachable(start,end))return false;
    }
    if(!command(e,start,append))return false;
    // Previous patrols run through once before handing off to the new line.
    for(auto it=e.orders.rbegin()+1;it!=e.orders.rend()&&it->patrol;++it)it->patrol=false;
    auto& first=e.orders.back();
    first.patrol=true;
    if(sweep){
        first.p=start; // Keep the validated endpoint even near a coast.
        e.orders.push_back({end,0,true});
    }
    return true;
}
// A paid project can outlive its first builder. Check actual orders, including
// visits later in a route, before sending a replacement.
Entity* Game::siteBuilder(const Entity& site){
    if(!site.active()||site.mobile()||site.progress>=1)return nullptr;
    Entity* reserved=nullptr;
    for(auto& worker:all){
        if(worker.side!=site.side||!worker.up())continue;
        if(worker.fixed&&worker.id==site.builder&&site.k==Power&&dist(worker.p,site.p)<=reactorReach)return &worker;
        if(!worker.builds()||worker.escort||worker.orders.empty())continue;
        auto assigned=[&](const Order& o){return o.construction&&o.focus==site.id;};
        if(assigned(worker.orders.front())){
            if(dist(worker.p,site.p)<6)return &worker;
            reserved=&worker;
        }else if(!reserved&&std::any_of(worker.orders.begin()+1,worker.orders.end(),assigned))reserved=&worker;
    }
    return reserved;
}
Entity* Game::idleEngineer(const Entity& site,bool automatic){
    Entity* nearest=nullptr;
    for(auto& e:all){
        if(e.k!=Engineer||e.side!=site.side||e.partner)continue;
        if(automatic&&(!e.assist||e.wing!=site.wing||e.disabledUntil>ticks||sq(e.p-site.p)>autoSiteRadius*autoSiteRadius))continue;
        if((!nearest||sq(e.p-site.p)<sq(nearest->p-site.p))&&idle(e))nearest=&e;
    }
    return nearest;
}
Entity* Game::resumeSite(Entity& site,bool automatic){
    if(!site.active()||site.mobile()||site.progress>=1||siteBuilder(site))return nullptr;
    auto* nearest=idleEngineer(site,automatic);
    if(!nearest||!command(*nearest,site.p,false,site.id))return nullptr;
    nearest->orders.front().autoBuild=automatic;
    site.builder=nearest->id;
    return nearest;
}
bool Game::fundSite(Entity& builder){
    auto& order=builder.orders.front();
    // Another side can occupy an unpaid site before construction starts.
    for(auto& b:all)if(b.active()&&!b.mobile()&&overlaps({order.planned,order.p},{b.k,b.p})){
        if(!builder.side)++blockedSites;
        builder.orders.pop_front();
        return false;
    }
    if(team[builder.side].metal<spec[order.planned].cost)return false;
    auto& site=startSite(builder,order.planned,order.p,order.fromProfile);
    // A fixed HQ builds by proximity. Mobile builders follow the paid site.
    if(builder.fixed)builder.orders.pop_front();
    else{
        order.focus=site.id;
        order.planned=MeshCount;
    }
    return true;
}
void Game::industry(Entity& e){
    auto& t=team[e.side];
    if(e.fixed&&e.pendingSite())fundSite(e);
    if(e.progress<1){
        auto* b=siteBuilder(e);
        if(!b||b->reboot)return;
        e.builder=b->id;
        if(b->fixed||(b->orders.front().focus==e.id&&dist(b->p,e.p)<6)){
            float delta=dt*buildRate(e.side)*b->workRate()*(1+.01f*crewBonus(*this,*b))/e.type().seconds;
            e.progress=min(1.f,e.progress+delta);
            if(e.progress==1){
                if(!e.side){++career.built;if(e.k==Mine)++career.mines;}
                if(b->k==Engineer)b->commend();
            }
            e.hp=min(e.type().hp,e.hp+e.type().hp*.8f*delta);
            // Don't show a repair action for a fraction of HP lost to rounding.
            if(e.progress==1&&e.type().hp-e.hp<.05f)e.hp=e.type().hp;
        }
        return;
    }
    if(e.k==Factory)workShop(e);
    if(float radius=e.serviceRadius()){
        for(auto& a:all)if(a.side==e.side&&a.mobile()&&a.hp>0&&a.hp<a.type().hp&&(e.k==Depot||a.plane())){
            bool aboard=(e.k==Leviathan||e.k==Depot)&&a.carrier==e.id;
            if(!aboard&&(!a.up()||sq(a.p-e.p)>=radius*radius))continue;
            a.hp=min(a.type().hp,a.hp+dt*serviceRate(e));
            e.repairFlash=a.repairFlash=.24f;
        }
    }
    if(!producing(e))return;
    const TrainingOrder& work=e.queue.front();
    Kind k=work.kind;
    e.built+=dt*trainingRate(e);
    if(e.built<work.seconds())return;
    bool north=e.side==1||e.side==2;
    V exit=e.p+unit((north?pi:0)-.35f+((serial%3)-1)*.46f)*4.6f;
    if(e.k==Factory||e.k==Yard)exit=e.p+V{float(serial%3-1),north?5.6f:-5.6f};
    if(k==Leviathan)exit=e.p+V{e.side==1||e.side==3?-11.f:11.f,0};
    if(k==Behemoth)exit=nav.snapLand(e.p+V{0,north?9.f:-9.f},e.p);
    if(k==LandingShip)exit=nav.snap(exit,Sea);
    auto& child=add(e.side,k,exit);
    child.wing=e.wing;
    if(work.experimental){
        child.experimental=true;child.tier=3;child.hp=child.type().hp;child.shield=child.shieldLimit();
        if(!e.side&&e.wing){
            auto& a=directives.orders[e.wing];
            if(a.reply==Reply::Training&&a.focus==e.id&&(a.task==Directive::Skyfall?Arty:Tank)==k){
                a.reply=Reply::Complete;a.since=ticks;a.point=child.p;
            }
        }
    }
    auto trained=[&](Kind type){
        ++t.units;
        ++armies[e.side].trained[type];
        if(teams&&!e.side&&!e.wing&&!bots[0]&&!practice)++playerTraining[type];
        if(!e.side){
            ++career.trained;++career.made[type];
            if(spec[type].domain==Sea)++career.naval;
        }
    };
    trained(k);
    if(work.squad&&!e.side)officer.arrivals.emplace_back(work.squad,child.id);
    if(work.loaded){
        child.loading=true;
        for(Kind passenger:work.cargo){
            auto& rider=addAt(e.side,passenger,child.p);rider.carrier=child.id;rider.wing=e.wing;
            trained(passenger);
        }
    }
    if(k==Engineer&&!e.wing&&!work.fromProfile&&!work.replacement)observeOpening(child);
    t.reserved-=work.power();t.load+=work.power();
    if(work.replacement)assignBuildReserve(child);
    else if(work.squad&&officer.battalions[work.squad].active())muster(child,work.squad);
    else if(waves.empty()||!stageUnit(e,child)){
        int origin=work.origin;
        auto* source=origin==e.id?&e:get(origin);
        const auto& rally=source?source->rally:e.rally;
        if(work.loaded){
            // Keep passengers aboard unless a dry rally or outpost gives
            // the new transport an explicit landing order.
            if(!rally.empty())deliver(child,rally.back().p,rally.back().beacon);
            if(!child.hasDrop)child.finishedTick=ticks;
        }else{
            for(const auto& o:rally){
                auto* target=get(o.focus);
                // Keep a rally destination even after losing visual contact.
                int focus=target&&(target->side==child.side||seen(*target,child.side)==2)?o.focus:0;
                command(child,o.p,true,focus,o.patrol,o.beacon);
            }
            if(!e.side&&!e.wing&&k!=Engineer&&work.fromProfile&&!work.squad&&child.orders.empty())rallyRecruit(child);
        }
    }
    if(e.repeat&&!e.experimental&&!work.replacement&&!work.squad&&!flagship(k))e.queue.push_back({k,e.id,false,0,work.loaded,0,work.cargo});
    e.queue.pop_front();
    e.built=e.queue.empty()?0.f:-1.f;
    e.job=Job::Idle;e.ticket=e.queue.empty()?0:++nextTicket;
}
}
