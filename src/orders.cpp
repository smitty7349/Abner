#include "route.h"
#include "crew.h"
#include "terrain_ops.h"
#include "living_sim.h"

namespace riven {
// A friendly mobile focus persists after arrival. Pickup and deck reservations
// also carry an allied ID but must never count as escort orders.
Entity* Game::following(const Entity& unit){
    if(unit.escort)return get(unit.partner);
    if(!unit.mobile()||unit.orders.empty()||unit.boarding()||unit.inbound())return nullptr;
    auto* leader=get(unit.orders.front().focus);
    return leader&&leader->side==unit.side&&leader->mobile()?leader:nullptr;
}
bool Game::followLoop(Entity& leader,const vector<int>& ids){
    size_t remaining=all.size();
    for(auto* u=following(leader);u;u=following(*u)){
        if(!remaining--||std::find(ids.begin(),ids.end(),u->id)!=ids.end())return true;
    }
    return false;
}
BatchResult Game::followGroup(int side,int leaderId,const vector<int>& ids){
    if(winner>=0)return {0,"Battle complete"};
    auto* leader=get(leaderId);
    if(!leader||leader->side!=side||!leader->mobile()||!leader->up()||leader->reboot)
        return {0,"Choose your own active mobile leader"};
    if(followLoop(*leader,ids))return {0,"That would create a follow loop"};
    int count=0;
    for(int id:ids){
        auto* e=get(id);
        if(!e||e==leader||e->side!=side||!e->mobile()||!e->up()||e->reboot||
           e->disabledUntil>ticks||e->loading||e->boarding()||e->inbound())continue;
        // Bypass click-to-board, landing and rally shortcuts. The native focus
        // tracks the leader and snaps to each follower's legal terrain.
        if(command(*e,leader->p,false,leaderId)){
            takeCommand(*this,*e);
            ++count;
        }
    }
    if(!count)return {0,"Select available followers besides the leader"};
    return {count,{}};
}
string Game::pairUnits(Entity& lead,Entity& escort){
    if(lead.id==escort.id||lead.side!=escort.side)return "Select two different allied units";
    for(auto* unit:{&lead,&escort}){
        if(unit->partner)return "Release the existing pair first";
        if(!unit->mobile()||unit->fixed||!unit->up()||unit->reboot||unit->fetch||unit->returning||
           unit->inbound()||unit->loading||unit->boarding())
            return "Select two available mobile units";
        if(mode==MatchMode::Flags&&flags[!unit->side].carrier==unit->id)return "Return the flag before pairing";
        if(unit->k==Ferry)for(auto& passenger:all)if(passenger.hp>0&&passenger.carrier==unit->id)
            return "Unload the dropship before pairing";
    }
    Domain a=lead.type().domain,b=escort.type().domain;
    if((a==Land&&b==Sea)||(a==Sea&&b==Land))return "Land and naval units need a partner on compatible terrain";
    if(!lead.orders.empty()&&!escort.orders.empty())return "Both units have orders. Stop one before pairing.";
    // Only the leader owns movement orders. Preserve an existing route,
    // otherwise let the builder lead so construction remains available.
    bool swap=!escort.orders.empty()||(lead.orders.empty()&&escort.builds()&&!lead.builds());
    lead.partner=escort.id;escort.partner=lead.id;
    lead.escort=swap;escort.escort=!swap;
    lead.wave=escort.wave=0;
    (swap?lead:escort).finishedTick=-1;
    return "";
}
void Game::unpair(Entity& e){
    if(auto* other=get(e.partner);other&&other->partner==e.id){
        other->partner=0;other->escort=false;
    }
    e.partner=0;e.escort=false;
}
int Game::deckCount(const Entity& ship,bool inbound)const{
    if(ship.k!=Leviathan)return 0;
    int count=0;
    for(auto& a:all)if(a.side==ship.side&&a.hp>0&&a.plane()&&
       (a.carrier==ship.id||(inbound&&a.inbound()&&a.orders.front().focus==ship.id)))++count;
    return count;
}
string Game::land(Entity& plane,Entity& ship){
    if(ship.k!=Leviathan||!ship.up()||ship.reboot||plane.side!=ship.side)return "Choose an allied Leviathan";
    if(!plane.plane()||!plane.up()||plane.reboot)return "Select an aircraft in flight";
    if(!deckPlane(plane.k))return string(plane.title())+" is too large for the flight deck";
    if(plane.k==Valkyrie&&plane.fetch)return "Finish the evacuation first";
    if(plane.partner)return "Release the aircraft's pair before landing";
    if(plane.k==Ferry){
        if(plane.fetch||plane.loading)return "Finish the dropship pickup first";
        for(auto& a:all)if(a.hp>0&&a.carrier==plane.id)return "Unload the dropship before landing";
    }
    if(plane.inbound()&&plane.orders.front().focus==ship.id)return "";
    if(deckCount(ship,true)>=deckCapacity)return "Flight deck full. Launch aircraft to free space.";
    if(!command(plane,ship.p,false,ship.id))return "Aircraft unavailable";
    plane.orders.front().landing=true;
    return "";
}
vector<int> Game::launch(Entity& ship,Kind filter){
    vector<int> ids;
    if(ship.k!=Leviathan)return ids;
    int slot=deckCount(ship);
    for(auto& a:all)if(a.carrier==ship.id&&a.side==ship.side&&a.plane()&&a.hp>0&&(filter==MeshCount||a.k==filter)){
        a.carrier=0;
        a.face=ship.face;
        // Successive launches by type use distinct positions even while paused.
        --slot;
        a.p=nav.bounds(ship.p+unit(ship.face+(slot-1)*pi*.5f)*4,1.5f);
        ids.push_back(a.id);
    }
    return ids;
}
static float spacing(const Entity& a,const Entity& b){
    return max(2.8f,a.type().size+b.type().size+.6f);
}
static bool canFollow(const Navigation& nav,const Entity& escort,V goal){
    Domain d=escort.type().domain;
    if(!nav.ok(nav.cell(goal),d))return false;
    if(d==Land)return nav.sameLand(escort.p,goal);
    if(d==Shallow)return nav.colossal?nav.regions[d][nav.cell(escort.p)]==nav.regions[d][nav.cell(goal)]:
        dist(goal,nav.middle)>=13*nav.scale;
    return true;
}
static float travelSpeed(const Game& game,const Entity& e){
    const auto& nav=game.nav;
    float speed=e.type().speed;
    if(!e.plane()){
        auto tile=nav.tiles[nav.cell(e.p)];
        bool water=tile==Surface::Water||tile==Surface::Shoal;
        if((e.type().domain==Sea)==water)speed*=rule(tile).speed;
        if(tile==Surface::Shoal&&game.convoy.enabled)speed*=coast::shoalSpeed(e,game.ticks);
        if(e.type().domain==Land&&game.cover[nav.cell(e.p)].craters)speed*=.7f;
    }
    return speed;
}
// Flows describe terrain. Near a building, take the open tangent around
// its hull, reverting to the flow at a bank or when both sides are shut.
static V aroundBuildings(Game& g,const Entity& e,V dest,V step){
    if(e.plane()||sq(step)<.0001f||sq(dest-e.p)<9)return step;
    V heading=norm(step);
    float nearest=1e8f;
    V result=step;
    auto avoid=[&](V p,float radius){
        V delta=p-e.p;
        float d2=sq(delta);
        if(d2>=nearest||d2>(radius+2)*(radius+2)||d2<.001f||
           dot(delta,heading)<=0||sq(dest-p)<(radius+1)*(radius+1))return;
        float lateral=dot(delta,perp(heading));
        if(fabsf(lateral)>=radius)return;
        V forward=norm(delta);
        float sine=min(1.f,radius/sqrtf(d2));
        V direct=forward*sqrtf(max(0.f,1-sine*sine));
        V aside=perp(forward)*(lateral>0?-sine:sine);
        for(auto candidate:{direct+aside,direct-aside}){
            auto open=[&](float distance){
                return g.nav.ok(g.nav.cell(e.p+candidate*distance),e.type().domain);
            };
            if(!open(.25f)||!open(.5f)||!open(1.f))continue;
            result=candidate;nearest=d2;break;
        }
    };
    for(int index:g.nearby.query(g.all,e.p,8,false)){
        const auto& b=g.all[index];
        if(!b.mobile()&&b.active())avoid(b.p,b.type().size+min(2.f,e.type().size)+.45f);
    }
    if(e.type().domain==Land&&e.k!=Salvager&&fieldEnabled(g))
        for(auto& w:g.recovery.wrecks)if(sq(w.p-e.p)<36&&spec[w.k].domain==Land)
            avoid(w.p,min(3.f,.76f*spec[w.k].size+.65f*e.type().size));
    return result;
}
void Game::steer(Entity& e,V dest,float stop){
    if(dist(e.p,dest)<=stop)return;
    V d=nav.next(e.p,dest,e.type().domain)-e.p;
    if(sq(d)<.00001f)return;
    float speed=travelSpeed(*this,e);
    if(e.slowedUntil>ticks)speed*=.5f;
    if(e.type().domain==Sea&&inSurge(e))speed*=1.4f;
    int sky=career.sky(ticks,nav.seed);
    if(sky==2&&e.plane())speed*=.88f;
    if(sky==3&&!e.plane()&&e.type().domain==Land&&!shelter(e.p,Rock))speed*=.85f;
    if(e.k==Ferry||e.k==Engineer)speed*=1+.08f*career.tech(e.side,Logistics);
    if(e.plane())speed*=1+.04f*career.tech(e.side,Aerospace);
    speed*=1+.025f*veteran(e);
    if(e.partner&&!e.escort&&!e.returning){
        auto* mate=get(e.partner);
        if(mate&&mate->up()&&!mate->returning&&canFollow(nav,*mate,e.p)){
            float pace=travelSpeed(*this,*mate);
            if(dist(e.p,mate->p)>spacing(e,*mate)+1.5f)pace*=.75f;
            speed=min(speed,pace);
        }
    }
    V detour=aroundBuildings(*this,e,dest,d);
    if(nav.ok(nav.cell(e.p+norm(detour)*min(speed*dt,len(detour))),e.type().domain))d=detour;
    float delta=remainderf(atan2f(d.x,-d.z)-e.face,pi*2);
    e.face+=clamp(delta,-.31f,.31f);
    e.p=nav.bounds(e.p+norm(d)*min(speed*dt,len(d)),1.5f);
    e.moving=true;
}
int Game::cargoCount(const Entity& ferry,bool includeInbound)const{
    if(!transport(ferry.k))return 0;
    int count=0;
    for(auto& a:all)if(a.hp>0&&(a.carrier==ferry.id||
        (includeInbound&&a.boarding()&&a.orders.front().focus==ferry.id)))++count;
    return count;
}
string Game::board(Entity& unit,Entity& ferry){
    if(!transport(ferry.k)||!ferry.up()||ferry.side!=unit.side)return "Choose an allied transport";
    if(unit.k==Behemoth)return "Behemoth is too large to board";
    if(!unit.up()||!passengerKind(unit.k))return "Select a land vehicle";
    if(unit.partner||ferry.partner)return "Release the pair before boarding";
    if(mode==MatchMode::Flags&&flags[!unit.side].carrier==unit.id)return "Return the flag before boarding";
    if(unit.boarding())return unit.orders.front().focus==ferry.id?"":"Already waiting for another transport";
    if(!ferry.loading&&(ferry.fetch||cargoCount(ferry)))return "Transport already on a crossing";
    if(ferry.inbound())return "Cancel deck landing first with X";
    if(cargoCount(ferry,true)>=ferry.seats())return "Transport full";
    // Each reservation lives in the passenger's order, so changing that
    // order frees just its seat and preserves the rest of the flight.
    // Direct pickup replaces an empty ferry's move or return flight.
    ferry.orders.clear();ferry.returning=false;
    unit.orders={{unit.p,ferry.id}};
    unit.orders.front().pickup=true;
    unit.finishedTick=ferry.finishedTick=-1;
    unit.wave=ferry.wave=0;
    ferry.loading=true;
    return "";
}
string Game::deliver(Entity& ferry,V target,int beacon){
    if(!transport(ferry.k)||!ferry.up()||!ferry.loading||!cargoCount(ferry,true))return "Choose passengers first";
    if(beacon< -1||beacon>=int(beacons.size()))return "Invalid beacon";
    if(beacon>=0){
        if(access(Tank,nav.home(ferry.side),beacons[beacon].p,Beacon::radius,&target)==Access::Blocked)
            return "No landing inside this beacon";
    }else if(access(Tank,target,target)!=Access::Direct)return "Choose a landing on dry land";
    ferry.drop=target;ferry.dropBeacon=beacon;ferry.hasDrop=true;
    ferry.wave=0;ferry.finishedTick=-1;
    return "";
}
void Game::cancelLift(Entity& ferry){
    if(!transport(ferry.k)||!ferry.loading)return;
    for(auto& a:all)if(a.boarding()&&a.orders.front().focus==ferry.id)a.orders.clear();
    ferry.hasDrop=false;ferry.dropBeacon=-1;ferry.moving=false;
    ferry.loading=cargoCount(ferry)>0;
}
bool crossing(Game& game,const Entity& unit,V& landing){
    if(!unit.up()||!passengerKind(unit.k)||unit.boarding()||unit.wave)return false;
    // An escort follows the leader's destination, even while the leader
    // rides another shuttle. It never acquires its own movement queue.
    if(unit.escort){
        auto* lead=game.get(unit.partner);
        if(!lead)return false;
        landing=lead->waits(game.nav)?lead->orders.front().p:lead->p;
    }else{
        if(unit.orders.empty())return false;
        landing=unit.orders.front().p;
    }
    return game.nav.ok(game.nav.cell(landing),Land)&&!game.nav.sameLand(unit.p,landing);
}
LiftPlan planLift(Game& g){
    LiftPlan plan;
    V destination{};
    for(auto& e:g.all)if(!e.side&&!e.wing&&crossing(g,e,destination))plan.passengers.push_back(&e);
    if(plan.passengers.empty())return plan;
    Entity& first=*plan.passengers.front();
    crossing(g,first,destination);
    auto predict=[&](V origin,float delay,float speed){
        float eta=delay+(dist(origin,first.p)+dist(first.p,destination))/speed;
        if(plan.eta<0||eta<plan.eta)plan.eta=eta;
    };
    plan.obstacle="Build an airfield";
    for(auto& e:g.all)if(!e.side&&e.up()&&e.disabledUntil<=g.ticks){
        if(transport(e.k)&&!e.partner&&!e.wave&&!e.loading&&e.orders.empty()&&!g.cargoCount(e)){
            if(e.k==Ferry||e.fetch){
                plan.seats+=e.seats();
                predict(e.p,0,e.type().speed);
            }else if(!e.wing&&!e.returning&&!e.moving)plan.ramps.push_back(&e);
        }
        if((e.k!=Field&&e.k!=Leviathan)||e.wing)continue;
        int index=0;
        for(auto& job:e.queue){
            ++index;
            if(job.kind!=Ferry||job.loaded||job.squad)continue;
            auto* source=g.get(job.origin);
            if(!(source?source:&e)->rally.empty())continue;
            ++plan.queued;
            if(g.producing(e))predict(e.p,g.queueSeconds(e,index),spec[Ferry].speed);
            else plan.obstacle=e.job==Job::Power?"Waiting for power":e.job==Job::Tech?"Waiting for tech":"Waiting for metal";
        }
        // A repeat line would keep buying ships. A rally would send the
        // new aircraft away. Leave both kinds of existing order intact.
        if(e.repeat||!e.rally.empty()||e.queue.size()>=30){
            if(!plan.queued)plan.obstacle=e.repeat?"Turn off airfield repeat":e.rally.empty()?"Airfield queue full":"Clear the airfield rally";
        }else plan.lines.push_back(&e);
    }
    return plan;
}
string requestLift(Game& g){
    auto plan=planLift(g);
    if(!plan.shortfall())return plan.passengers.empty()?"Order a crossing first.":"Pickup already covered.";
    int missing=plan.shortfall(),dispatched=0;
    for(auto* ramp:plan.ramps){
        if(missing<=0)break;
        Entity* closest=nullptr;
        for(auto* a:plan.passengers){
            if(closest&&sq(closest->p-ramp->p)<=sq(a->p-ramp->p))continue;
            if(std::none_of(g.all.begin(),g.all.end(),[&](const Entity& e){return e.fetch==a->id;}))closest=a;
        }
        if(!closest)break;
        ramp->fetch=closest->id;
        ++dispatched;missing-=ramp->seats();
    }
    string result;
    if(dispatched)result="Landing carriers sent  "+std::to_string(dispatched)+". ";
    if(missing>0){
        int queued=0;
        if(plan.lines.empty())return result+plan.obstacle+".";
        while(missing>0){
            auto* line=*std::min_element(plan.lines.begin(),plan.lines.end(),[&](auto* a,auto* b){
                if((a->queue.size()>=30)!=(b->queue.size()>=30))return a->queue.size()<30;
                return g.queueSeconds(*a)<g.queueSeconds(*b);
            });
            if(auto error=g.enqueue(*line,Ferry);!error.empty())return result+std::to_string(queued)+" queued. "+error;
            ++queued;missing-=cargoCapacity;
        }
        result+="Dropships queued  "+std::to_string(queued)+".";
    }
    return result;
}
void Game::shuttle(Entity& e){
    if(e.wave)return;
    if(e.loading){
        Entity* next=nullptr;
        for(auto& a:all)if(a.up()&&a.boarding()&&a.orders.front().focus==e.id&&
            (!next||sq(a.p-e.p)<sq(next->p-e.p)))next=&a;
        if(next){
            e.pickup=next->p;
            // Landing craft share collision space with troops. Board across the ramp.
            const float reach=e.k==LandingShip?e.type().size+next->type().size+1.f:1.3f;
            steer(e,e.pickup,reach-.3f);
            if(dist(e.p,e.pickup)<=reach){
                next->carrier=e.id;next->orders.clear();next->moving=false;
            }
            return;
        }
    }
    int count=cargoCount(e);
    if(count){
        if(e.loading&&!e.hasDrop)return;
        float ramp=e.formation==Airborne?4.f:1.f;
        steer(e,e.drop,ramp);
        if(dist(e.p,e.drop)<ramp+.3f){
            for(auto& a:all)if(a.carrier==e.id){
                a.carrier=0;a.idleSince=ticks;
                if(e.formation==Airborne||e.k==LandingShip)a.guardUntil=ticks+5*ticksPerSecond;
                ++armies[e.side].landings;
                a.p=nav.snapLand(e.drop+unit(a.id*2.4f)*2.5f,e.drop);
                if(e.loading&&e.dropBeacon>=0)command(a,e.drop,false,0,false,e.dropBeacon);
            }
            if(e.loading){
                e.loading=e.hasDrop=false;e.dropBeacon=-1;
                e.finishedTick=ticks;
            }else e.returning=true;
        }
        return;
    }
    if(e.loading){cancelLift(e);return;}
    if(!e.orders.empty()){e.fetch=0;e.returning=false;return;}
    if(e.k==LandingShip&&!bots[e.side]&&!e.fetch&&!e.returning)return;
    Entity* target=get(e.fetch);
    V landing;
    if(!target||target->side!=e.side||!crossing(*this,*target,landing)){
        target=nullptr;e.fetch=0;
        float best=1e8f;
        for(auto& a:all)if(a.side==e.side&&crossing(*this,a,landing)){
            bool taken=false;
            for(auto& b:all)if(b.fetch==a.id&&b.id!=e.id&&b.up())taken=true;
            float d=sq(a.p-e.p);
            if(!taken&&d<best){target=&a;best=d;}
        }
    }
    if(!target){
        if(e.returning){steer(e,e.pickup,1);if(dist(e.p,e.pickup)<1.1f)e.returning=false;}
        return;
    }
    e.fetch=target->id;e.pickup=target->p;e.returning=false;
    const float reach=e.k==LandingShip?e.type().size+target->type().size+1.f:1.3f;
    steer(e,e.pickup,reach-.3f);
    if(dist(e.p,e.pickup)>reach)return;
    crossing(*this,*target,e.drop);
    target->carrier=e.id;++count;
    for(auto& a:all)if(a.side==e.side&&dist(e.p,a.p)<9&&crossing(*this,a,landing)&&
                      nav.sameLand(landing,e.drop)){
        a.carrier=e.id;
        if(++count==e.seats())break;
    }
    e.fetch=0;
}
bool Game::idle(const Entity& e)const{
    if(e.duty.slot)return false;
    if(mode==MatchMode::Flags&&flags[!e.side].carrier==e.id)return false;
    if(e.landCd>0||e.waterCd>0||e.airCd>0)return false;
    if(e.wave||e.loading||e.escort||!e.mobile()||!e.up()||e.reboot||e.moving||e.fetch||e.returning||e.cd>0||
        !e.orders.empty()||!e.queue.empty())return false;
    if(transport(e.k))for(auto& other:all){
        if(other.hp<=0)continue;
        if(other.carrier==e.id)return false;
    }
    return true;
}
#include "build_relief.h"

void Game::shareConstruction(){
    dispatchBuildReserve();
    // Finish paid projects first. Bots already have their own recovery pass.
    for(auto& site:all)if(site.progress<1&&site.active()&&!site.mobile()&&!bots[site.side])
        resumeSite(site,true);
    vector<Entity*> leads;
    for(auto& e:all)if(e.k==Engineer&&e.up()&&!e.partner&&e.orders.size()>1&&
        std::any_of(e.orders.begin()+1,e.orders.end(),[](const Order& o){return o.autoBuild;}))
        leads.push_back(&e);
    if(leads.empty())return;
    for(auto& worker:all){
        if(worker.k!=Engineer||!worker.assist||worker.partner||worker.disabledUntil>ticks||!idle(worker))continue;
        Entity* source=nullptr;
        size_t index=0;
        float best=autoSiteRadius*autoSiteRadius;
        for(auto* lead:leads)if(lead->side==worker.side&&lead->wing==worker.wing){
            // The lead always keeps its current destination, even while waiting for metal.
            for(size_t i=1;i<lead->orders.size();++i){
                auto& o=lead->orders[i];
                if(!o.autoBuild||!o.construction)continue;
                if(o.focus){auto* site=get(o.focus);if(!site||site->progress>=1)continue;}
                else if(o.planned==MeshCount)continue;
                float distance=sq(o.p-worker.p);
                if(distance>best||(source&&distance==best))continue;
                best=distance;source=lead;index=i;
            }
        }
        if(!source)continue;
        worker.orders.push_back(source->orders[index]);
        if(auto* site=get(worker.orders.front().focus))site->builder=worker.id;
        source->orders.erase(source->orders.begin()+index);
        worker.finishedTick=-1;
    }
}
int Game::pulseCount(int side)const{
    int n=0;
    for(auto& tile:pulses)if(tile.side==side)++n;
    for(auto& worker:all)if(worker.side==side&&worker.k==Engineer&&worker.up())
        for(auto& o:worker.orders)if(o.pulse>=0)++n;
    return n;
}
bool Game::retirePulse(int side,V p){
    auto tile=std::find_if(pulses.begin(),pulses.end(),[&](auto& m){return m.side==side&&sq(m.p-p)<4;});
    if(tile==pulses.end())return false;
    pulses.erase(tile);
    return true;
}
// Completed fields are public map markers. Pending orders belong to their
// own team, so a preview must not expose an unseen rival's plans.
static string pulseBlock(const Game& g,int side,V p,bool planning){
    if(p.x<2||p.z<2||p.x>g.nav.W-2||p.z>g.nav.H-2)return "Too close to map edge";
    for(auto& tile:g.pulses)if(sq(tile.p-p)<16){
        if(planning&&tile.side==side&&sq(tile.p-p)<4)return "Ctrl-click to retire. No metal refunded.";
        return "Too close to another mine";
    }
    for(auto& e:g.all)if(e.hp>0){
        if(!e.mobile()&&(!planning||e.side==side||g.seen(e,side)==2)&&dist(e.p,p)<e.type().size+1)
            return "Leave buildings clear";
        if(planning&&e.side==side&&e.k==Engineer)for(auto& o:e.orders)
            if(o.pulse>=0&&sq(o.p-p)<16)return "Mine already queued nearby";
    }
    return {};
}
string Game::placePulse(Entity& worker,V p,bool commit,bool append){
    if(winner>=0||worker.k!=Engineer||!worker.up()||worker.reboot||worker.escort)
        return "Select a free hover engineer";
    if(auto why=pulseBlock(*this,worker.side,p,true);!why.empty())return why;
    if(pulseCount(worker.side)>=pulseLimit)return "Full. Ctrl-click a mine to retire it.";
    if(!append)for(auto& o:worker.orders)if(o.construction||o.repair){append=true;break;}
    if(append&&worker.orders.size()>=maxBuilderOrders)return "Builder queue full";
    if(commit){
        if(!append)worker.orders.clear();
        worker.wave=0;worker.finishedTick=-1;
        worker.orders.push_back({p,0,false,-1,true});
        worker.orders.back().pulse=0;
    }
    return {};
}
static void buildPulse(Game& g,Entity& worker,Order& o){
    if(dist(worker.p,o.p)>=5){
        g.steer(worker,o.p,0);
        return;
    }
    auto& stock=g.team[worker.side];
    auto& kits=g.stocks[worker.side];
    int& inventory=o.stasis?kits.stasis:kits.pulse;
    if(!inventory&&(o.stasis||stock.metal<pulseCost))return;
    o.pulse+=dt*g.buildRate(worker.side)*worker.workRate()*(1+.01f*crewBonus(g,worker))*(inventory?3.f:1.f);
    if(o.pulse+.0001f<pulseSeconds)return;
    // Pay once at completion. Interrupted orders and newly occupied sites
    // cannot consume metal, even if two sides chose the same spot.
    if(pulseBlock(g,worker.side,o.p,false).empty()){
        if(inventory)--inventory;else stock.metal-=pulseCost;
        g.pulses.push_back({o.p,worker.side,g.waterTile(o.p),o.stasis});
    }else if(!worker.side)++g.blockedSites;
    worker.orders.pop_front();
}
void Game::updatePulses(){
    pulses.erase(std::remove_if(pulses.begin(),pulses.end(),[&](const PulseTile& tile){
        bool spent=false;
        for(auto& e:all){
            if(e.side==tile.side||ceasefire(e.side,tile.side)||!e.up()||!trainedUnit(e.k)||e.plane()||e.reboot||
               sq(e.p-tile.p)>pulseRadius*pulseRadius)continue;
            if(tile.water!=(targetClass(e)!=OnLand))continue;
            if(tile.stasis)e.slowedUntil=ticks+8*ticksPerSecond;
            else hit(e,pulseDamage,tile.side);
            spent=true;
        }
        if(spent)fx.push_back({tile.p,tile.p,0,pulseRadius,.95f,.95f,tile.side,true});
        return spent;
    }),pulses.end());
}
static void repairAlly(const Game& g,Entity& engineer,Entity& ally){
    if(ally.up()&&ally.hp<ally.type().hp&&dist(engineer.p,ally.p)<=max(3.8f,ally.type().size+1)+1.5f){
        ally.hp=min(ally.type().hp,ally.hp+dt*repairRate(g,engineer));
        ally.repairFlash=engineer.repairFlash=.24f;
    }
}
static bool battalionMove(Game& g,Entity& e){
    auto& d=e.duty;
    if(!d.slot||d.move==Maneuver::None||d.move==Maneuver::Blocked||e.wave||e.partner)return false;
    float stop=1;
    if(d.move==Maneuver::Engage||d.move==Maneuver::Repair){
        auto* target=g.get(d.target);
        if(!target)return false;
        if(d.move==Maneuver::Repair){
            if(e.k!=Engineer||target->side||!target->up())return false;
            repairAlly(g,e,*target);
            stop=3.8f;
        }else{
            if(g.seen(*target,0)!=2||!g.canHit(e,*target))return false;
            if(dist(e.p,target->p)<=e.type().range)return true;
            stop=.1f;
        }
    }else if(d.move==Maneuver::Withdraw||d.move==Maneuver::NoService)stop=.5f;
    g.steer(e,d.destination,stop);
    return true;
}
void Game::walk(Entity& e){
    e.moving=false;
    if(evacuate(e))return;
    if((e.k==Engineer||e.k==Salvager)&&recovery.work(*this,e))return;
    if(e.boarding()){
        auto* ferry=get(e.orders.front().focus);
        if(!ferry||!ferry->loading)e.orders.clear();
        return;
    }
    if(e.inbound()){
        auto& order=e.orders.front();
        auto* ship=get(order.focus);
        if(!ship||!ship->up()||ship->k!=Leviathan||ship->side!=e.side){
            e.orders.clear();
            return;
        }
        order.p=ship->p;
        if(dist(e.p,ship->p)>ship->type().size){
            steer(e,ship->p,0);
            return;
        }
        e.carrier=ship->id;e.p=ship->p;e.returning=false;
        e.orders.clear();
        return;
    }
    if(transport(e.k)&&!e.partner){shuttle(e);if(e.fetch||e.returning||e.orders.empty())return;
        for(auto& a:all)if(a.carrier==e.id)return;
    }
    if(e.k==Bomber&&e.returning){
        Entity* pad=nullptr;
        for(auto& f:all)if(f.side==e.side&&f.up()&&(f.k==Field||f.k==Leviathan)&&(!pad||sq(f.p-e.p)<sq(pad->p-e.p)))pad=&f;
        if(pad){
            steer(e,pad->p,2.5f);
            if(dist(e.p,pad->p)<3&&e.cd<=0)e.returning=false;
        }
        return;
    }
    if(e.escort){
        auto* lead=get(e.partner);
        if(!lead||!lead->up()||lead->reboot)return;
        if(e.k==Engineer)repairAlly(*this,e,*lead);
        if(lead->k==Engineer&&(lead->orders.empty()||
           (!lead->orders.front().focus&&!lead->orders.front().construction)))repairAlly(*this,*lead,e);
        // Stay on legal terrain. Shuttles handle island crossings separately.
        if(canFollow(nav,e,lead->p))steer(e,lead->p,spacing(e,*lead));
        return;
    }
    if(e.duty.slot&&battalionMove(*this,e))return;
    if(e.orders.empty())return;
    auto& o=e.orders.front();
    // Disarming needs a deliberate move onto a public mine marker.
    // The engineer stops outside the trigger radius while tools recharge.
    if(e.k==Engineer&&!o.focus&&o.pulse<0&&!o.construction&&!o.patrol&&o.beacon<0&&
       !pulses.empty()&&sq(o.p-e.p)<49){
        for(auto it=pulses.begin();it!=pulses.end();++it){
            if(it->side==e.side||ceasefire(e.side,it->side)||sq(it->p-o.p)>1.5f*1.5f||sq(it->p-e.p)>25)continue;
            if(e.abilityReady>ticks)return;
            if(!e.side||e.sight==2)fx.push_back({e.p,it->p,2,.2f,.35f,.35f,e.side,false});
            pulses.erase(it);e.abilityReady=ticks+4*ticksPerSecond;e.repairFlash=.5f;
            e.orders.pop_front();
            if(!e.side){recovery.message="Mine cleared. Tools ready in 4s.";recovery.eventTick=ticks;}
            return;
        }
    }
    if(o.pulse>=0){buildPulse(*this,e,o);return;}
    if(o.planned!=MeshCount){
        if(dist(e.p,o.p)>=6){
            steer(e,nav.snap(o.p,e.type().domain),0);
            return;
        }
        if(!fundSite(e))return;
    }
    Entity* a=get(o.focus);
    // Losing visual contact leaves a waypoint. A hidden boarding, move or
    // destruction must not update that waypoint or reveal the target's fate.
    if(a&&a->side!=e.side&&seen(*a,e.side)!=2){o.focus=0;a=nullptr;}
    if(o.focus&&(!a||(a->carrier&&a->plane()))){e.orders.pop_front();return;}
    float stop=o.patrol&&!a?.35f:1.2f;
    if(a){
        if(o.repair){
            if(!a->up()||a->side!=e.side||e.k!=Engineer){e.orders.pop_front();return;}
            repairAlly(*this,e,*a);
            if(a->hp<a->type().hp)steer(e,o.p,max(3.8f,a->type().size+1));
            // A damaged engineer visiting a depot still gets its own service.
            else if(a->k==Depot&&e.hp<e.type().hp)o.repair=false;
            else e.orders.pop_front();
            return;
        }else if(e.k==Engineer&&a->side==e.side&&a->mobile()&&a->id!=e.id){
            // Stay with a moving ally. A following waypoint releases the escort at full HP.
            stop=max(3.8f,a->type().size+1);
            repairAlly(*this,e,*a);
        }else if(o.construction){
            if(a->progress>=1){e.orders.pop_front();return;}
            stop=dist(e.p,a->p)<6?3.5f:0.f;
        }else if(a->side==e.side)stop=max(4.f,a->type().size+e.type().size);
        else{
            if(!canHit(e,*a)){e.orders.pop_front();return;}
            // The navigation goal may be on another shoreline. Only the
            // actual distance to the contact determines whether to stop.
            stop=0;
        }
        o.p=e.k==Behemoth?nav.snapLand(a->p,e.p):nav.snap(a->p,e.type().domain);
        if(a->side!=e.side&&dist(e.p,a->p)<=e.type().range)return;
    }
    if(e.waits(nav))return;
    if(o.beacon>=0){
        const auto& b=beacons[o.beacon];
        if(dist(e.p,b.p)<=Beacon::radius){
            if(b.owner==e.side&&b.scoring())e.orders.pop_front();
            else steer(e,o.p,stop);
            return;
        }
        stop=min(stop,max(.05f,Beacon::radius-dist(b.p,o.p)-.2f));
    }
    if(dist(e.p,o.p)<=stop+.15f){
        if(a){
            if(a->side!=e.side){e.orders.pop_front();return;}
            if(!a->mobile()&&!o.construction){
                bool service=a->k==Depot||(e.plane()&&(a->k==Field||a->k==Leviathan));
                if(!service||e.hp>=e.type().hp||dist(e.p,a->p)>=a->serviceRadius())
                    e.orders.pop_front();
                return;
            }
            // A final escort persists. A visit followed by more work ends on
            // arrival, after any repairs or construction have finished.
            if(e.orders.size()>1&&a->progress>=1&&
                !(e.k==Engineer&&a->mobile()&&a->hp<a->type().hp))e.orders.pop_front();
        }else{
            // A single patrol point is a sentry post. Keep the slot reserved
            // and return to it after displacement. A queued move releases it.
            if(o.patrol&&e.orders.size()==1)return;
            Order done=o;e.orders.pop_front();
            if(done.patrol&&!e.orders.empty()&&std::all_of(e.orders.begin(),e.orders.end(),
                [](auto& step){return step.patrol;}))e.orders.push_back(done);
        }
    }else steer(e,o.p,stop);
}
TargetClass Game::targetClass(const Entity& e)const{
    if(e.plane())return InAir;
    if(submarine(e.k))return Submerged;
    if(e.type().domain==Sea)return OnWater;
    if(!e.mobile())return e.wet?OnWater:OnLand;
    if(e.type().domain!=Land&&nav.depth[nav.cell(e.p)]<0)return OnWater;
    return OnLand;
}
bool Game::canHit(const Entity& a,const Entity& b) const {
    return a.side!=b.side&&!ceasefire(a.side,b.side)&&a.up()&&b.active()&&b.reboot<=0&&a.reboot<=0&&
        (targets(a.k,a.wet)&targetClass(b))!=0;
}
Entity* Game::protector(const Entity& b){
    // Only one emitter can take a hit. Overflow goes to hull even in an overlap.
    Entity* best=nullptr;
    for(auto& e:all)if(e.shield>0&&e.up()&&e.disabledUntil<=ticks&&(e.k!=Fortress||e.deployed)&&e.side==b.side&&(!best||best->shield<e.shield)){
        float radius=e.shieldReach();
        if(sq(e.p-b.p)<=radius*radius)best=&e;
    }
    return best;
}
void Game::hit(Entity& b,float amount,int source){
    if(b.hp<=0||b.reboot>0||(b.carrier&&b.plane())||ceasefire(source,b.side))return;
    if(b.mobile()&&!b.plane()&&b.type().domain!=Sea)amount*=nav.terrain(b.p).damage;
    if(space.protectedAt(*this,b.side,b.p)){amount*=.75f;b.absorbed=.44f;}
    if(auto* emitter=protector(b)){
        float stopped=min(amount,emitter->shield);
        emitter->shield-=stopped;amount-=stopped;
        emitter->shieldDelay=6;
        emitter->absorbed=b.absorbed=.44f;
        if(amount<=0)return;
    }
    amount*=b.protection();
    if(b.guardUntil>ticks||(b.k==Vanguard&&b.abilityUntil>ticks))amount*=.7f;
    if(b.k==Phantom&&b.abilityUntil>ticks)amount*=.65f;
    if((b.k==Swarm||b.k==Kraken)&&b.drones&&amount>=10){
        --b.drones;amount*=.75f;
        if(b.nextDrone<=ticks)b.nextDrone=ticks+ticksPerSecond*(b.k==Swarm?3:5);
    }
    b.hp-=amount;b.hit=.13f;
    if(b.hp>0)return;
    if(b.k==Engineer)saveBuildOrders(b);
    if(b.partner)unpair(b);
    if(b.side==0||b.sight==2){
        float ttl=!b.mobile()||flagship(b.k)?2.2f:1.35f;
        fx.push_back({b.p,b.p,airY(b.k),b.type().size,ttl,ttl,b.side,true});
    }
    if(b.k==Core){
        auto& t=team[b.side];
        if(t.nuke.core==b.id&&t.nuke.stage!=NukeStage::Incoming){
            if(t.nuke.stage==NukeStage::Building&&!t.nuke.paused)t.reserved-=nukePower;
            t.nuke={};
        }
    }
    if(b.k==HQ&&(practice||!vulnerableHQ(mode)||time<recoveryLimit())){
        if(!b.side)++career.recalls;
        // Emergency recall keeps early losses recoverable. Keep the queue and
        // grid intact, and pause movement, construction and combat for 20s.
        b.hp=b.type().hp;b.reboot=practice?20.f:clamp(recoveryLimit()-time,0.f,20.f);b.p=nav.home(seat(b.side,b.wing));
        if(!b.fixed)b.orders.clear();
        b.moving=false;
        return;
    }
    if(trainedUnit(b.k)){
        if(b.k==Truck&&!b.side&&b.suppliedBy)fieldNotice(*this,"Supply truck lost. Check links with Ctrl+J.");
        awardKill(source,b);
        ++armies[b.side].lost[b.k];
        if(!b.side)++career.losses;
    }
    if(b.k==Power&&b.progress>=1)
        for(auto& a:all)if(a.active()&&!a.plane()&&sq(b.p-a.p)<81)hit(a,395,source);
    if(b.k==Depot)shelter(b,true);
    if(transport(b.k)||b.k==Valkyrie){
        // Unlike Stop, a hull loss keeps the agreed destination for every
        // rider still ashore. A replacement need not know about the old hull.
        int waiting=0,lost=0;
        const bool routed=b.hasDrop;
        if(transport(b.k)&&b.loading)for(auto& a:all)
            if(a.up()&&a.boarding()&&a.orders.front().focus==b.id){
                ++waiting;
                a.orders.clear();
                if(b.hasDrop)command(a,b.drop,false,0,false,b.dropBeacon);
            }
        cancelLift(b);
        for(auto& a:all)if(a.carrier==b.id&&a.hp>0){
            ++lost;
            awardKill(source,a,&b);
            ++armies[a.side].lost[a.k];
            if(!a.side)++career.losses;
            a.hp=0;if(a.partner)unpair(a);
        }
        if(!b.side&&(lost||waiting||b.fetch)){
            recovery.eventTick=ticks;
            recovery.message=string(b.title())+" lost";
            if(lost)recovery.message+=" with "+std::to_string(lost)+" aboard";
            if(waiting)recovery.message+=". "+std::to_string(waiting)+(routed?" rerouted.":" ashore. Choose a destination.");
            else if(!lost&&b.fetch)recovery.message+=". Pickup still requested.";
        }
    }
    if(b.k==Leviathan){
        launch(b);
        for(auto& a:all)if(a.inbound()&&a.orders.front().focus==b.id)a.orders.clear();
    }
}
float salvoScale(Kind k,TargetClass target,bool surface){
    if(k==Fortress)return target==InAir?.6f:1.f;
    if(!flagship(k))return 1.f;
    TargetClass primary=k==Tempest?InAir:OnLand;
    if(k==Leviathan&&(surface||target==OnWater))primary=OnWater;
    return target==primary?1.f:.4f;
}
void Game::fight(Entity& e){
    if(!e.type().damage||(e.k==Bomber&&e.returning))return;
    if(e.disabledUntil>ticks||(e.k==Fortress&&!e.deployed)||((e.k==Kraken||e.k==Swarm)&&!e.drones))return;
    bool split=flagship(e.k)||e.k==Fortress;
    if(split?(e.landCd>0&&e.waterCd>0&&e.airCd>0):e.cd>0)return;
    int focus=e.orders.empty()?0:e.orders.front().focus;
    const bool siege=e.experimental&&e.k==Arty;
    // A manually aimed salvo should wait for the designated contact, even
    // with a nearer target in range. A friendly escort order is not a target.
    const auto* designated=siege?get(focus):nullptr;
    bool locked=designated&&designated->side!=e.side;
    struct Aim {Entity* target=nullptr;float rank=1e9f;};
    Aim normal,land,water,air;
    float r=e.type().range;
    for(int index:nearby.query(all,e.p,r)){
        auto& a=all[index];
        if(locked&&a.id!=focus)continue;
        if(!a.active()||a.side==e.side||seen(a,e.side)!=2||!canHit(e,a))continue;
        float d=sq(a.p-e.p);
        if(d>r*r)continue;
        float rank=d;
        if(e.k==Cruiser&&a.plane())rank-=600;
        if(submarine(a.k))rank-=500;
        if(e.k==Mole&&!a.mobile())rank-=500;
        if(e.formation==HunterPack)rank=a.hp*.1f+a.id*.0001f;
        if(e.k==Bomber&&!a.mobile())rank-=500;
        if(a.id==focus)rank-=10000;
        // Focus affects its own class only. A surface contact still matters
        // to the Leviathan's main attack while its water cooldown is running.
        Aim* aim=&normal;
        if(split){
            auto kind=targetClass(a);
            aim=kind==OnLand?&land:kind==OnWater?&water:&air;
        }
        if(rank<aim->rank)*aim={&a,rank};
    }
    float facing=0;
    auto fire=[&](Aim aim,float& cooldown,float scale){
        if(!aim.target||cooldown>0)return;
        auto& a=*aim.target;
        // An earlier hit may have triggered a reactor explosion.
        if(split&&!canHit(e,a))return;
        float priority=a.id==focus?2.f:scale;
        if(!e.moving&&!e.fixed&&priority>facing){
            e.face=atan2f(a.p.x-e.p.x,e.p.z-a.p.z);
            facing=priority;
        }
        cooldown=reloadDelay(e)*(e.formation==SiegeLine?.8f:1.f)*(veteran(e)>=3?.92f:1.f);
        if(coast::battery(*this,e))cooldown*=.85f;
        if(siege){
            barrages.push_back({a.p,e.id,e.side,ticks+barrageDelay});
            if(!e.side||e.sight==2)
                fx.push_back({e.p,nav.bounds(e.p+norm(a.p-e.p)*6),1.5f,18,.45f,.45f,e.side,false});
            return;
        }
        if(e.k==Mole){
            e.abilityUntil=ticks;
            if(!a.mobile()&&a.k!=HQ&&e.abilityReady<=ticks){
                a.disabledUntil=max(a.disabledUntil,ticks+6*ticksPerSecond);
                e.abilityReady=ticks+ticksPerSecond*(18-e.tier);
            }
        }
        if(e.k==Swarm||e.k==Kraken){
            // A marked target gets every drone. Without a focus order,
            // divide this launch among up to four identified enemies.
            Entity* wave[4]={&a};
            int size=1;
            if(a.id!=focus&&e.formation!=HunterPack)for(auto& other:all){
                if(size>=min(4,e.drones))break;
                if(other.id!=a.id&&canHit(e,other)&&seen(other,e.side)==2&&sq(other.p-e.p)<=r*r)wave[size++]=&other;
            }
            int drones=e.drones;
            for(int j=0;j<size;++j){
                auto& target=*wave[j];
                if(!canHit(e,target)||!e.drones)continue;
                int assigned=drones/size+(j<drones%size);
                float damage=strikeDamage(e,target)/e.drones;
                if(!e.side||!target.side||(e.sight==2&&target.sight==2)){
                    for(int d=0;d<assigned;++d){
                        V launch=e.p+unit((j+d*size)*2*pi/drones+e.id*.73f+time*(e.k==Kraken?.54f:1.12f))*4.3f;
                        fx.push_back({launch,target.p,airY(e.k)+.5f,airY(target.k)+.65f,.17f,.17f,e.side,false});
                    }
                }
                damageFrom(e,target,assigned*damage);
            }
            return;
        }
        if(!e.side||!a.side||(e.sight==2&&a.sight==2))
            fx.push_back({e.p,a.p,airY(e.k)+1,airY(a.k)+.65f,.17f,.17f,e.side,false});
        float dmg=strikeDamage(e,a)*scale;
        auto strike=[&](Entity& target,float damage){
            if(target.hp<=0)return;
            damageFrom(e,target,damage);
        };
        if(e.k==Bomber){
            e.returning=true;
            for(auto& b:all)if(b.id!=a.id&&sq(a.p-b.p)<20&&canHit(e,b))strike(b,dmg*.52f);
        }
        if(e.k==Arty)field.blast(*this,a.p,e.side);
        strike(a,dmg);

    };
    if(!split){fire(normal,e.cd,1.f);return;}
    bool surface=water.target!=nullptr;
    fire(land,e.landCd,salvoScale(e.k,OnLand,surface));
    fire(water,e.waterCd,salvoScale(e.k,OnWater,surface));
    fire(air,e.airCd,salvoScale(e.k,InAir,surface));
}
float strikeDamage(const Entity& e,const Entity& a){
    if(e.experimental&&e.k==Arty)return skyfall.damage;
    float dmg=e.type().damage*(e.stance==Stance::Attack?1.1f:1.f);
    if(veteran(e)>=1)dmg*=1.05f;
    if(e.inspired)dmg*=1.06f;
    if(e.formation==HunterPack)dmg*=1.15f;
    if(e.k==Swarm||e.k==Kraken)dmg*=float(e.drones);
    if(e.k==Phantom&&!a.mobile())dmg*=1.35f;
    if(e.k==Turret||e.k==Flak)dmg*=1.f+.25f*(e.level()-1);
    if((e.k==Ship||e.k==Arty||e.k==Bomber)&&!a.mobile())dmg*=1.55f;
    if((e.k==Ship||e.k==Arty)&&a.moving&&a.type().speed>6)dmg*=.38f;
    if(e.k==Cruiser&&!a.plane())dmg*=.48f;
    if((e.k==Gunship&&(a.k==Tank||a.k==Arty))||(e.k==Boat&&submarine(a.k))||
       (e.k==Sub&&(a.k==Ship||a.k==Cruiser))||(e.k==Raider&&(a.k==Mine||a.k==Arty)))dmg*=1.7f;
    return dmg;
}
static void updateBarrages(Game& g){
    if(g.barrages.empty())return;
    for(auto& shot:g.barrages){
        int left=shot.until-g.ticks;
        if(left>0&&left!=7)continue;
        // The shell pattern stays fixed through a save and resume.
        for(int i=0;i<7;++i){
            V ray=unit(shot.source*.37f+i*pi/3);
            V p=i?g.nav.bounds(shot.p+ray*(i%2?6.f:9.f)):shot.p;
            if(left>0)g.fx.push_back({g.nav.bounds(p-ray*3),p,20,.3f,.6f,.6f,shot.side,false});
            else{
                float ttl=i?1.1f:1.7f;
                g.field.blast(g,p,shot.side);
                g.fx.push_back({p,p,0,i?1.55f:3.6f,ttl,ttl,shot.side,true});
            }
        }
        if(left>0)continue;
        // Resolve the footprint once, where it was marked. Units can flee,
        // and destroying the gun cannot recall a salvo already in flight.
        // Take a snapshot before a destroyed depot can release its occupants.
        vector<std::pair<Entity*,float>> victims;
        for(auto& target:g.all){
            if(target.side==shot.side||!target.active()||target.reboot>0)continue;
            float d=sq(target.p-shot.p);
            if(d>=barrageRadius*barrageRadius||!(targets(Arty)&g.targetClass(target)))continue;
            victims.push_back({&target,skyfall.damage*(1-.75f*sqrtf(d)/barrageRadius)});
        }
        auto* gun=g.get(shot.source);
        for(auto [target,damage]:victims){
            if(gun&&gun->side==shot.side)g.damageFrom(*gun,*target,damage);
            else g.hit(*target,damage,shot.side);
        }
    }
    g.barrages.erase(std::remove_if(g.barrages.begin(),g.barrages.end(),
        [&](const Barrage& b){return b.until<=g.ticks;}),g.barrages.end());
}
void Game::updateAreas(){
    constexpr int repair=int(Satellite::Repair);
    constexpr float radius=satelliteSpecs[repair].radius;
    // Resolve the interval that just ended, including the final tick of a pass.
    if(fallout.empty()&&std::none_of(team,team+players,[&](const Side& s){
        return s.satellites[repair].until>=ticks;
    }))return;
    vector<std::pair<Entity*,int>> exposed;
    for(auto& e:all){
        if(!e.mobile()||!e.up()||e.reboot>0)continue;
        const auto& pass=team[e.side].satellites[repair];
        if(pass.until>=ticks&&e.hp<e.type().hp&&sq(e.p-pass.p)<=radius*radius){
            e.hp=min(e.type().hp,e.hp+orbitalRepairRate*dt);
            e.repairFlash=.24f;
        }
        // Overlapping zones deal one tick. Credit the first active source.
        auto zone=std::find_if(fallout.begin(),fallout.end(),[&](const Fallout& area){
            return area.until>=ticks&&!ceasefire(area.side,e.side)&&sq(e.p-area.p)<=nukeRadius*nukeRadius;
        });
        if(zone!=fallout.end())exposed.emplace_back(&e,zone->side);
    }
    // Snapshot before losses can release embarked units. Overlaps count once.
    for(auto [unit,source]:exposed)hit(*unit,falloutDps*dt,source);
    fallout.erase(std::remove_if(fallout.begin(),fallout.end(),[&](const Fallout& zone){
        return zone.until<=ticks;
    }),fallout.end());
}
void Game::updateNukes(){
    for(int s=0;s<players;++s){
        auto& n=team[s].nuke;
        if(n.paused||(n.stage!=NukeStage::Building&&n.stage!=NukeStage::Incoming))continue;
        bool building=n.stage==NukeStage::Building;
        // Pace is a whole percent. Round to hundredths of a tick so long
        // projects and the warning finish on the exact simulation step.
        constexpr float units=100.f/dt;
        n.remaining=max(0.f,roundf(n.remaining*units)-(building?rules.pace:100))/units;
        if(n.remaining>0)continue;
        if(building){
            n.stage=NukeStage::Ready;
            if(auto* core=get(n.core))core->ticket=0;
            continue;
        }
        fx.push_back({n.target,n.target,0,nukeRadius,5,5,s,true,true});
        fallout.push_back({n.target,ticks+falloutSeconds*ticksPerSecond,s});
        field.blast(*this,n.target,s,true);
        // Collect targets first. Destroying a carrier releases its planes,
        // which were still on deck at impact regardless of their spawn order.
        vector<std::pair<Entity*,float>> victims;
        for(auto& e:all)if(e.active()){
            float d=dist(e.p,n.target);
            if(d<nukeRadius)victims.push_back({&e,1200.f*(1-d/nukeRadius)});
        }
        for(auto [target,damage]:victims)hit(*target,damage,s);
        n={};
    }
}
void Game::step(){
    if(winner>=0)return;
    time=(++ticks)*dt;
    if(hasDiplomacy())updatePact(*this);
    combatNotices.erase(std::remove_if(combatNotices.begin(),combatNotices.end(),
        [&](const auto& n){return n.until<=time;}),combatNotices.end());
    pickups.erase(std::remove_if(pickups.begin(),pickups.end(),[&](auto& p){return p.until<=time;}),pickups.end());
    for(auto& a:fx)a.time-=dt;
    fx.erase(std::remove_if(fx.begin(),fx.end(),[](auto& a){return a.time<=.0001f;}),fx.end());
    // A commander can think between the normal display scans. Resolve
    // current vision before it consults contacts, including support wings.
    bool planning=!practice&&teams&&ticks%60==1;
    for(int s=0;!practice&&s<players;++s)planning|=bots[s]&&time>=team[s].think;
    if(planning||ticks%3==1||std::any_of(team,team+players,[&](const Side& s){
        return s.satellites[int(Satellite::Recon)].until==ticks;
    }))scan();
    field.step(*this);
    specialists();
    economy();
    shareProduction();
    shareConstruction();
    if(opener.active&&ticks%10==1)runOpening();
    updateCrew(*this);
    career.update(*this);
    for(int s=0;s<players;++s){
        team[s].metal+=team[s].income*dt;
        if(!practice&&bots[s]&&time>=team[s].think){
            bot(s);
            if(space.drops.enabled)space.drops.scout(*this,s);
        }
    }
    if(career.enabled||rareEnabled())updateResources(*this);
    if(teams&&!practice&&ticks%60==1){
        for(int s=0;s<players;++s)if(s||allyAuto)
            for(int wing=1;wing<teamSize();++wing)supportWing(s,1+(wing-1+ticks/60)%(teamSize()-1));
    }
    size_t start=all.size();
    nearby.build(all,nav.W,nav.H);
    if(ticks%ticksPerSecond==1)reinforceBattalions();
    if(ticks%(ticksPerSecond/2)==1)drillBattalions();
    for(size_t i=0;i<start;++i){
        Entity& e=all[i];
        if(e.partner&&(e.hp<=0||e.reboot||e.progress<1||!get(e.partner)))unpair(e);
        if(e.hp<=0||(e.carrier&&!e.plane()))continue;
        e.hit=max(0.f,e.hit-dt);e.cd-=dt;
        if(flagship(e.k)||e.k==Fortress){
            e.landCd=max(0.f,e.landCd-dt);
            e.waterCd=max(0.f,e.waterCd-dt);
            e.airCd=max(0.f,e.airCd-dt);
        }
        e.repairFlash=max(0.f,e.repairFlash-dt);
        e.absorbed=max(0.f,e.absorbed-dt);
        if(e.disabledUntil>ticks)continue;
        if(e.carrier)continue; // Cooldowns continue on deck. No movement or combat.
        if(e.shieldLimit()>0&&e.up()){
            if(e.shieldDelay>0)e.shieldDelay=max(0.f,e.shieldDelay-dt);
            else{
                float recharge=e.k==ShieldHub?40.f+10.f*(e.level()-1):20.f;
                e.shield=min(e.shieldLimit(),e.shield+dt*recharge*(1+.1f*career.tech(e.side,Fortification)));
            }
        }
        if(e.reboot>0){
            e.reboot=!practice&&time>=recoveryLimit()?0.f:max(0.f,e.reboot-dt);
            if(e.reboot>0)continue;
        }
        if(e.type().domain==Sea&&e.mobile()&&e.hp<e.type().hp&&inSurge(e)){
            e.hp=min(e.type().hp,e.hp+6*dt);
            e.repairFlash=.15f;
        }
        // Recheck prerequisites (such as a replacement Core) before payment.
        if(e.upgradePending&&team[e.side].metal>=e.upgradeCost()&&
           (!career.enabled||team[e.side].crystals>=crystalCost(e)))upgrade(e);
        if(e.mobile()){
            bool working=!e.orders.empty();
            walk(e);
            if(e.k==Fortress&&e.moving){e.idleSince=ticks;e.deployed=false;}
            if(e.k==Eclipse&&e.orders.empty()&&!e.partner&&!e.wave){
                // Circle the last ordered position. New orders break orbit.
                if(e.idleSince==0){e.pickup=e.p;e.idleSince=ticks;}
                float angle=time*.46f+e.id;
                float radius=min(4.f,(ticks-e.idleSince)*dt*2);
                e.p=nav.bounds(e.pickup+unit(angle)*radius,1.5f);
                e.face=pi+angle;
            }else if(e.k==Eclipse)e.idleSince=0;
            if(working&&!e.wave&&!e.carrier&&e.orders.empty())e.finishedTick=ticks;
            clearGround(e);
        }
        if(!e.mobile()||producer(e.k))industry(e);
    }
    // Finish the production tick before resolving losses and the next power budget.
    updateAreas(); // A fresh impact creates a zone for subsequent intervals.
    if(!pulses.empty())updatePulses();
    updateNukes();
    updateBarrages(*this);
    nearby.build(all,nav.W,nav.H);
    for(size_t i=0;i<start;++i)if(all[i].up())fight(all[i]);
    // Short separation impulses keep a group readable when it reaches a shared target.
    for(auto& a:all)if(a.up()&&a.mobile()){
        V push{};
        // Earlier neighbors may already have shifted by .19 this tick.
        for(int index:nearby.query(all,a.p,(a.type().size+nearby.radius)*.9f+.25f)){
            auto& b=all[index];
            if(b.id==a.id||!b.active()||a.plane()!=b.plane())continue;
            V v=a.p-b.p;
            float r=(a.type().size+b.type().size)*.9f;
            if(sq(v)<r*r){
                float d=len(v);
                push+=(d<.001f?unit(a.id*1.85f):v/d)*(r-d);
            }
        }
        V n=nav.bounds(a.p+norm(push)*min(.19f,.24f*len(push)),1.5f);
        if(nav.ok(nav.cell(n),a.type().domain))a.p=n;
    }
    // Synchronize after movement and separation, independent of spawn order.
    for(auto& plane:all)if(plane.carrier&&plane.plane()){
        if(auto* ship=get(plane.carrier))plane.p=ship->p;
        else plane.carrier=0;
    }
    nearby.clear();
    recovery.step(*this);
    for(auto& e:all)if(e.hp<=0&&e.k==Engineer&&!e.orders.empty())saveBuildOrders(e);
    all.erase(std::remove_if(all.begin(),all.end(),[](auto& a){return a.hp<=0;}),all.end());
    score();
    if(convoy.enabled)convoy.step(*this);
    if(voyage.active())voyage.step(*this);
    if(winner>=0)veteranFinish();
}
}
