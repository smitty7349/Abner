#include "templates.h"

namespace riven {
vector<Kind> openingPlan(const OpeningProfile& p,bool followedByLayout){
    if(p.useSteps&&!p.steps.empty())return p.steps;
    if(p.useLearned&&!p.learned.empty()){
        auto end=p.learned.end();
        if(followedByLayout)end=std::find_if(p.learned.begin(),end,[](Kind k){
            return k!=Engineer&&k!=Mine&&k!=Power;
        });
        vector<Kind> plan(p.learned.begin(),end);
        // A mech may start a building before its first trainee is ready.
        // Bring that trainee forward, charging for a new one only if needed.
        auto first=std::find(plan.begin(),plan.end(),Engineer);
        if(first==plan.end())plan.insert(plan.begin(),Engineer);
        else std::rotate(plan.begin(),first,first+1);
        return plan;
    }
    vector<Kind> plan(p.engineers,Engineer);
    int first=min(2,p.extractors);
    plan.insert(plan.end(),first,Mine);
    int power=0;
    for(int i=first;i<=p.extractors;++i){
        if(i>first)plan.push_back(Mine);
        if(power<p.reactors){plan.push_back(Power);++power;}
    }
    plan.insert(plan.end(),p.reactors-power,Power);
    return plan;
}

// Use edit distance so that an extra reactor doesn't shift every subsequent comparison.
static int differences(const vector<Kind>& a,const vector<Kind>& b){
    vector<int> row(b.size()+1);
    for(size_t j=0;j<row.size();++j)row[j]=int(j);
    for(Kind k:a){
        int diagonal=row[0]++;
        for(size_t j=1;j<row.size();++j){
            int next=min(diagonal+(k!=b[j-1]),1+min(row[j],row[j-1]));
            diagonal=row[j];row[j]=next;
        }
    }
    return row.back();
}

bool learnOpening(OpeningProfile& p,const vector<Kind>& example){
    if(example.empty()||example.size()>maxOpening)return false;
    for(Kind k:example)if(k!=Engineer&&(k<Mine||k>ShieldHub))return false;
    p.history.push_back(example);
    if(p.history.size()>maxOpeningHistory)p.history.erase(p.history.begin());
    int best=maxOpening*maxOpeningHistory+1;
    for(auto& candidate:p.history){
        int distance=0;
        for(auto& other:p.history)distance+=differences(candidate,other);
        if(distance<=best){best=distance;p.learned=candidate;}
    }
    return true;
}

void Game::observeOpening(const Entity& e){
    if(e.side||!teaching()||observed.size()>=maxOpening)return;
    // Count the player's goal at the time of this click. An extra extractor
    // should extend the current economy without replaying the entire base.
    int count=0;
    for(auto& b:all)if(!b.side&&b.k==e.k&&b.hp>0)++count;
    observed.push_back({e.id,e.k,count,e.wet});
}

vector<Kind> Game::openingExample()const{
    vector<Kind> sequence;
    if(!practice&&!opener.used&&!bots[0])for(auto item:observed)sequence.push_back(item.kind);
    return sequence;
}

void Game::recordTier(const Entity& e){
    // Learned opening goals name buildings. Individual combatants can move,
    // board transports or be lost before the opening can replay their order.
    if(!e.side&&!trainedUnit(e.k)&&teaching()&&lesson.tiers.size()<maxOpening)lesson.tiers.push_back({e.k,e.tier});
}
void Game::recordRally(int beacon){
    if(!teaching()||beacon<0||beacon>=int(beacons.size()))return;
    // Remember a preference that makes sense on the next map, never an old
    // coordinate, player id or objective letter.
    lesson.rally=nav.island(beacons[beacon].p)?2:1;
}
bool Game::saveOpening(OpeningProfile& p,bool automatic)const{
    if(practice||bots[0]||(automatic&&!p.remember))return false;
    auto order=openingExample();
    bool full=!order.empty()&&(!automatic||order.size()>=3);
    bool assisted=opener.used&&!observed.empty();
    if(!full&&!assisted&&lesson.training.empty()&&lesson.tiers.empty()&&
       lesson.stance<0&&!lesson.rally)return false;
    auto& h=p.habits;
    if(full&&learnOpening(p,order)){
        p.useLearned=true;
        h.additions.clear();
    }else if(assisted){
        for(auto choice:observed){
            int n=int(std::count(h.additions.begin(),h.additions.end(),choice.kind));
            while(n++<choice.count&&h.additions.size()<maxOpening)h.additions.push_back(choice.kind);
        }
    }
    for(auto choice:observed)if(choice.kind==Mine){h.ore=choice.wet?2:1;break;}
    // Only a new human example of a category changes its last preference.
    if(!lesson.training.empty()){
        h.production.clear();
        for(auto item:lesson.training)h.production.push_back(item.second);
    }
    if(!lesson.tiers.empty())h.upgrades=lesson.tiers;
    if(lesson.stance>=0)h.stance=lesson.stance;
    if(lesson.rally)h.rally=lesson.rally;
    return true;
}

static Kind trainingSite(Kind k){
    for(Kind building:{Factory,Yard,Field})
        for(int i=0;i<slotsFor(building);++i)if(product(building,i)==k)return building;
    return MeshCount;
}
OpeningRun prepareOpening(const OpeningProfile& p,const vector<PlannedSite>& base){
    OpeningRun run;
    run.wantLayout=p.layout!=4;
    if(run.wantLayout)run.base=base;
    run.plan=openingPlan(p,!run.base.empty());
    run.layoutAt=int(run.plan.size());
    if(p.useHabits)run.habits=p.habits;
    auto& h=run.habits;
    if(p.starter&&h.production.empty()){
        h.production={Raider,Raider,Tank};
        if(!h.rally)h.rally=1;
    }
    // A layout counts towards each goal. Wait for an included producer to
    // finish instead of ordering another copy beside it.
    std::array<int,MeshCount> goals{};
    auto need=[&](Kind k,int amount){
        if(k==HQ||k==MeshCount)return;
        int n=int(std::count(run.plan.begin(),run.plan.end(),k));
        while(n++<amount)run.plan.push_back(k);
    };
    for(Kind k:h.additions)need(k,++goals[k]);
    for(Kind k:h.production){
        need(trainingSite(k),1);
        if(heavy(k))need(Core,1);
    }
    std::array<std::array<int,4>,MeshCount> tiers{};
    for(auto goal:h.upgrades){
        need(goal.kind,++tiers[goal.kind][goal.tier]);
        if(goal.tier==3)need(Core,1);
    }
    return run;
}
void Game::beginOpening(const OpeningProfile& p,const Layout& base){
    if(practice||bots[0]||winner>=0||opener.active)return;
    opener=prepareOpening(p,base);
    opener.active=opener.used=true;
    auto* hq=find(0,HQ);
    opener.home=hq?hq->p:nav.home(0);
    opener.status="Checking existing work";
}

void Game::stopOpening(){
    if(!opener.active)return;
    opener.active=false;opener.stopped=true;
    opener.status="Stopped. Assigned jobs will finish.";
}

static Layout nextSite(const Game& g,const Entity& worker,Kind k,V home){
    if(k==Mine){
        // Search real deposits on our side of the map, including offshore ore.
        Layout site;
        float limit=sq(g.nav.middle-g.nav.home(0)),nearest=3*limit;
        // Honor the first deposit preference once. Later expansions should
        // still use nearby ore before sending workers across the map.
        int prefer=g.opener.habits.ore;
        if(prefer)for(auto& e:g.all)if(!e.side&&e.hp>0){
            if(e.k==Mine)prefer=0;
            if(e.hasBuildOrders())for(auto& o:e.orders)if(o.planned==Mine)prefer=0;
        }
        for(V p:g.seams){
            float range=sq(p-home);
            if(range>limit)continue;
            if(prefer&&(g.nav.coast(p)<0)!=(prefer==2))range+=limit;
            if(range>nearest||!g.checkSite(worker,Mine,p,true).empty())continue;
            nearest=range;site={{Mine,p}};
        }
        return site;
    }
    return autoSites(g,worker,k,1,k==Yard?g.harbor[0]:home,false);
}

// Translate the complete footprint in build cells. Never silently move or drop
// individual buildings, even if a shoreline or an ore deposit is in the way.
static bool queueBase(Game& g,Entity& worker,const Entity& hq){
    auto& run=g.opener;
    bool naval=std::any_of(run.base.begin(),run.base.end(),[](auto& s){return s.k==Yard;});
    V center=naval?g.harbor[0]:run.home;
    for(int radius=0;radius<=autoSiteRadius;radius+=2){
        for(int z=-radius;z<=radius;z+=2)for(int x=-radius;x<=radius;x+=2){
            if(abs(x)!=radius&&abs(z)!=radius)continue;
            auto sites=locateLayout(run.base,center+V{float(x),float(z)});
            if(!hq.fixed&&std::any_of(sites.begin(),sites.end(),[&](auto& s){return overlaps(s,{HQ,hq.p});}))continue;
            if(g.stamp(worker,sites,true,true,true).empty())return true;
        }
    }
    return false;
}

void Game::rallyRecruit(Entity& e){
    auto& h=opener.habits;
    if(opener.stopped||!e.type().damage)return;
    if(h.stance>=0)e.setStance(Stance(h.stance));
    if(!h.rally)return;
    V goal=h.rally==2?nav.middle:opener.home;
    int best=-1;
    for(int i=0;i<int(beacons.size());++i){
        auto& b=beacons[i];
        if(b.owner==0)continue;
        auto path=access(e.k,e.p,b.p,Beacon::radius);
        if(path!=Access::Direct&&path!=Access::Support)continue;
        if(best<0||sq(goal-b.p)<sq(goal-beacons[best].p))best=i;
    }
    if(best>=0)command(e,beacons[best].p,false,0,false,best);
}

void Game::runOpening(){
    auto& run=opener;
    if(!run.active||practice||winner>=0)return;
    auto* hq=find(0,HQ);
    if(!hq||hq->reboot){run.status="Waiting for HQ";return;}
    std::array<int,MeshCount> ready{},pending{},goals{};
    for(const auto& o:buildReserve)if(o.planned!=MeshCount)++pending[o.planned];
    Entity* worker=nullptr;
    for(auto& e:all)if(!e.side&&e.hp>0){
        if(e.progress>=1)++ready[e.k];
        else ++pending[e.k];
        if(e.hasBuildOrders())for(auto& o:e.orders)if(o.planned!=MeshCount)++pending[o.planned];
        for(auto job:e.queue)++pending[job.kind];
        if(e.k==Engineer&&e.assist&&!e.partner&&idle(e)&&
           (!worker||sq(e.p-run.home)<sq(worker->p-run.home)))worker=&e;
    }
    auto& t=team[0];
    auto resume=[&](Kind k,const string& label){
        for(auto& site:all)if(!site.side&&site.k==k&&site.active()&&site.progress<1&&!siteBuilder(site)){
            if(worker&&command(*worker,site.p,false,site.id)){
                worker->orders.front().autoBuild=true;site.builder=worker->id;
                run.status=label+"   /   Resuming construction";
            }else run.status=label+"   /   Needs an idle helper";
            return true;
        }
        return false;
    };
    auto supplyPower=[&](){
        if(pending[Power]){
            if(!resume(Power,"Reactor"))run.status="Waiting for reactor";
            return;
        }
        if(worker){
            auto site=nextSite(*this,*worker,Power,run.home);
            if(!site.empty()&&stamp(*worker,site,true,true,true).empty()){
                run.status="Adding power for production";return;
            }
        }else if(!ready[Engineer]&&hq->fixed){
            // The fixed HQ can recover from losing its last engineer at cap.
            if(t.metal<spec[Power].cost){run.status="Waiting for reactor metal";return;}
            auto sites=nextSite(*this,*hq,Power,hq->p);
            if(!sites.empty()){
                startSite(*hq,Power,sites.front().p,true);
                run.status="HQ building reactor";return;
            }
        }
        run.status="Need power. Free an engineer or build a reactor.";
    };
    // Reconcile with live counts so a lost building cannot trigger an early
    // handoff. Manual orders count toward the same targets.
    run.done=0;
    for(;;){
        if(run.done==run.layoutAt&&!run.base.empty()&&!openingLayoutSent){
            if(!worker){run.status="Waiting for an idle Auto crew engineer";return;}
            if(!queueBase(*this,*worker,*hq)){
                run.active=false;
                run.status="Layout needs more room. Press T to place it by hand.";
                return;
            }
            openingLayoutSent=true;
            run.status="Layout queued. Engineers build as metal arrives.";
            if(run.done<int(run.plan.size()))return;
        }
        if(run.done>=int(run.plan.size()))break;
        Kind k=run.plan[run.done];
        int next=++goals[k];
        if(ready[k]>=next){++run.done;continue;}
        int target=next;
        int boundary=!run.base.empty()&&!openingLayoutSent?run.layoutAt:int(run.plan.size());
        while(run.done+target-next+1<boundary&&run.plan[run.done+target-next+1]==k)++target;
        string label=string(spec[k].name)+"  "+std::to_string(ready[k])+"/"+std::to_string(target);
        if(k==Engineer||!ready[Engineer]){
            if(hq->repeat){run.status="Turn off HQ repeat";return;}
            if(!hq->queue.empty()){
                if(hq->job==Job::Power){supplyPower();return;}
                run.status=hq->job==Job::Metal?"HQ waiting for metal":"Training engineer";
            }else if(t.freePower()<drain(Engineer))supplyPower();
            else if(t.metal<spec[Engineer].cost)run.status="Need "+std::to_string(int(ceilf(spec[Engineer].cost-t.metal)))+" more metal";
            else{
                auto why=enqueue(*hq,Engineer,true);
                run.status=why.empty()?"Training engineer":why;
            }
            return;
        }
        if(pending[k]){
            // Local helpers may be out of range of a remote, paid project.
            if(resume(k,label))return;
            if(ready[k]+pending[k]>=target){run.status=label+" in progress";return;}
        }
        if(!worker){run.status="Waiting for an idle Auto crew engineer";return;}
        if(t.metal<spec[k].cost){
            run.status=label+"   /   Need "+std::to_string(int(ceilf(spec[k].cost-t.metal)))+" metal";
            return;
        }
        auto site=nextSite(*this,*worker,k,run.home);
        if(site.empty()){
            run.status=k==Mine?"No nearby ore. Claim a deposit manually or lower the target.":label+"   /   No site nearby";
            return;
        }
        auto why=stamp(*worker,site,true,true,true);
        run.status=why.empty()?label+"   /   Engineer sent":why;
        return;
    }
    // Pay for each tier through the normal upgrade rules. A different layout
    // or a shorter example can leave an HQ prerequisite to fill first.
    auto& h=run.habits;
    while(run.upgraded<int(h.upgrades.size())){
        auto goal=h.upgrades[run.upgraded];
        int needed=1;
        for(int i=0;i<run.upgraded;++i)
            if(h.upgrades[i].kind==goal.kind&&h.upgrades[i].tier==goal.tier)++needed;
        Entity* candidate=nullptr;
        for(auto& e:all)if(!e.side&&e.k==goal.kind&&e.up()){
            if(e.tier>=goal.tier)--needed;
            else if(!candidate||e.tier>candidate->tier)candidate=&e;
        }
        if(needed<=0){++run.upgraded;continue;}
        if(!candidate){run.status="Waiting for "+string(spec[goal.kind].name);return;}
        if(candidate->k!=HQ&&hq->tier<=candidate->tier)candidate=hq;
        int cost=candidate->upgradeCost();
        run.status=string("Upgrade ")+candidate->title();
        if(candidate->upgradePending){run.status+=" queued";return;}
        if(t.metal<cost){run.status+="   /   Need "+std::to_string(int(ceilf(cost-t.metal)))+" metal";return;}
        if(career.enabled&&t.crystals<crystalCost(*candidate)){
            run.status+="   /   Need "+std::to_string(crystalCost(*candidate)-t.crystals)+" crystals";
            return;
        }
        if(auto why=upgrade(*candidate,true);!why.empty())run.status=why;
        return;
    }
    // Reuse existing units and manual orders. Add at most one job at a time
    // to a free producer so a player's queue, repeat mix or wave stays intact.
    while(run.trained<int(h.production.size())){
        Kind k=h.production[run.trained];
        int needed=1+int(std::count(h.production.begin(),h.production.begin()+run.trained,k));
        if(ready[k]+pending[k]>=needed){++run.trained;continue;}
        Kind line=trainingSite(k);
        Entity* producerSite=nullptr;
        for(auto& site:all)if(!site.side&&site.k==line&&site.up()&&!site.repeat&&site.queue.empty()){
            producerSite=&site;break;
        }
        if(!producerSite){run.status="Waiting for a free "+string(spec[line].name);return;}
        if(t.freePower()<drain(k)){supplyPower();return;}
        if(t.metal<spec[k].cost){run.status=string(spec[k].name)+"   /   Waiting for metal";return;}
        if(auto why=enqueue(*producerSite,k,true);!why.empty()){run.status=why;return;}
        ++run.trained;
        run.status="Training "+string(spec[k].name);return;
    }
    for(auto& site:all)if(!site.side&&site.up()&&!site.queue.empty()&&site.queue.front().fromProfile){
        if(site.job==Job::Power)supplyPower();
        else run.status="Training "+string(spec[site.queue.front()].name);
        return;
    }
    if(!h.production.empty())run.status="Opening complete. Production orders assigned.";
    else if(!openingLayoutSent&&run.wantLayout)run.status="Opening complete. Save a layout with T to add your base.";
    else run.status=openingLayoutSent?"Opening complete. Layout assigned.":"Opening complete";
    run.active=false;run.complete=true;
}
}
