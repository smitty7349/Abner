#include "world.h"

#include <algorithm>
#include <array>

namespace empire {
namespace {
// Cache each topology separately. A Grand edge joins column 71 to zero,
// while the same tile in an Epic world is in the interior.
const std::vector<int>& neighbors(const World& w,int i) {
    static const auto graphs = [] {
        std::array<std::vector<std::vector<int>>, MapSizes> result;
        World shape;
        for (int size=0; size<MapSizes; ++size) {
            shape.layout(size);
            auto& graph = result[size];
            graph.resize(shape.endIndex());
            for (int n=0; n<shape.endIndex(); ++n) if (shape.inside(n))
                graph[n] = shape.nearTiles(n);
        }
        return result;
    }();
    return graphs[w.sizeIndex()][i];
}

// Project only information available to this commander. In particular don't
// use other nations' treasuries or the location of their starting cities.
struct Intel {
    const World& w;
    std::array<bool, N> seen{};
    std::array<int, N> danger{};
    std::array<int, Players> border{};
    std::vector<int> own, cities, settlements, rivals, contacts, crews, builders, reserves, settlers;
    int roads = 0;
    bool site = false;
    explicit Intel(const World& world) : w(world) {
        const int me = w.active;
        for (int y=0; y<w.rows; ++y) for (int i=y*Cols; i<y*Cols+w.cols; ++i) {
            const Tile& t = w.tiles[i];
            seen[i] = t.owner == me || visible(w,me,i);
            // Coastal waters can be owned, but are never land objectives.
            if (!seen[i] || t.terrain == 6) continue;
            const int side = t.side();
            if (side == me) {
                own.push_back(i);
                if (t.pop) cities.push_back(i);
                if (t.workers && buildsLeft(t)) {
                    builders.push_back(i);
                    if (deployable(t,Worker)) crews.push_back(i);
                }
                if (deployable(t) >= 2) reserves.push_back(i);
                if (deployable(t,Settler)) settlers.push_back(i);
                if (t.owner == me && t.road()) ++roads;
            }
            if (t.pop) settlements.push_back(i);
            if (side >= 0 && !w.ally(me,side) && !w.links[me][side].peace) {
                if (t.pop) rivals.push_back(i);
                contacts.push_back(i);
            }
        }
        for (int i : own) {
            if (!site && w.tiles[i].owner == me && nearestCity(i) >= 3) site = true;
            for (int j : neighbors(w,i)) {
                if (!seen[j] || w.tiles[j].terrain == 6) continue;
                const Tile& t = w.tiles[j];
                const int side = t.side();
                if (side < 0 || w.ally(me, side)) continue;
                ++border[side];
                if (w.links[me][side].peace <= 1)
                    danger[i] = std::max(danger[i], t.army);
            }
        }
        // A visible column can now cross open ground and enter a city in
        // one move. Estimate the pressure using sightings, not enemy tech.
        for (int i : cities) for (int j : contacts) {
            if (w.distance(i,j) <= 4) danger[i] = std::max(danger[i],w.tiles[j].army);
        }
    }
    int nearestRival(int tile) const {
        int d = N;
        for (int city : rivals) d = std::min(d, w.distance(tile, city));
        return d;
    }
    int nearestCity(int tile) const {
        int d = N;
        for (int city : settlements) d = std::min(d, w.distance(tile, city));
        return d;
    }
};

// Prerequisites can differ by research branch. Trace the path until an
// unlocked step is available, and use normal research orders to choose it.
void research(World& w, Ending aim) {
    const Nation& civ = w.civ[w.active];
    const int key = aim == Domination ? Steel : aim == Wealth ? Banking : aim == Space ? Rocketry : Philosophy;
    // A settlement with a launch hex can use Navigation while the
    // campaign is still in progress. Inland research stays on its path.
    bool launchSite=false;
    if (!civ.knows(Sailing) && (civ.knows(Engines)||aim==Domination||aim==Wealth)) {
        for (int i=0;i<w.endIndex();++i) if (w.tiles[i].owner==w.active && w.tiles[i].pop && launchWater(w,i)>=0) {
            launchSite=true;
            break;
        }
    }
    for (int target : {int(Tools), int(Writing), key, int(launchSite ? Sailing : Philosophy), int(Philosophy),
                       int(aim == Domination ? Engines : Electricity),
                       int(aim == Domination ? Computing : Electricity), int(launchSite ? Sailing : Rocketry),
                       int(Rocketry), int(Fusion),
                       int(Stars), int(Sailing), int(Banking)}) {
        if (civ.knows(target)) continue;
        for (int i = 0; i < TechCount; ++i) {
            int required = techs[target].need;
            if (required < 0 || civ.knows(required)) break;
            target = required;
        }
        if (civ.research == target) break;
        if (act(w, Research, target).empty()) break;
    }
}

// Keep production moving without erasing progress when threats change.
// A completed city can keep training soldiers for the frontier.
void build(World& w, const Intel& info, Ending aim) {
    const int count = int(info.cities.size());
    const int limit = armyLimit(w,w.active);
    bool academy = w.civ[w.active].officers;
    for (int i : info.cities) if (w.tiles[i].project == WarCollege) academy = true;
    int boats=0;
    std::array<int,Projects> fleet{};
    bool airThreat=false,seaThreat=false,enemySub=false,enemyAA=false;
    for(int i=0;i<w.endIndex();++i){
        const auto& t=w.tiles[i];
        if(t.ship==w.active){++boats;++fleet[t.vessel];}
        if(t.owner==w.active){
            if(isShip(t.project)){++boats;++fleet[t.project];}
            if(isAir(t.project))++fleet[t.project];
            if(t.pop)for(int p=Fighters;p<Projects;++p)if(isAir(p))fleet[p]+=aircraft(t,p);
        }
        if(!visible(w,w.active,i))continue;
        if(t.ship>=0&&!w.ally(w.active,t.ship)&&shipVisible(w,w.active,i)){
            seaThreat=true;enemySub|=t.vessel==Submarine;enemyAA|=t.vessel==Cruiser;
        }
        if(t.side()>=0&&!w.ally(w.active,t.side())&&!w.links[w.active][t.side()].peace){
            airThreat|=t.has(Airbase)||t.has(Airstrip);
            enemyAA|=troops(t,Flak)>0;
        }
    }
    // Only production needs a full roster. Count once after the field
    // orders instead of counting all ranks again after every move.
    std::array<int, Units> ranks{};
    for (int i : info.own) {
        const auto& t = w.tiles[i];
        for (int k = 0; k < Units; ++k) ranks[k] += troops(t,k);
        const int job = trainedKind(t.project);
        if (job >= 0) ranks[job] += batch(w,w.active,job);
    }
    for (int i : info.cities) {
        const Tile& t = w.tiles[i];
        if (t.project != Idle) continue;
        int best = Idle, value = 0;
        const bool frontier = info.danger[i] > 0;
        const bool force = aim == Domination;
        auto consider = [&](Project p, int priority) {
            if (priority > value && check(w, Build, i, p).empty()) {
                best = p;
                value = priority;
            }
        };
        consider(Mill, 100);
        consider(Fort, frontier ? 140 : (force ? 80 : 25));
        if(frontier&&t.army){
            consider(Bastion,108);
            consider(Citadel,92);
        }
        // One academy permanently raises the limit for all cities.
        if (!academy) {
            int school=force ? 113 : frontier ? 107 : 92;
            consider(Barracks,school);
            consider(Garrison,school);
            consider(WarCollege,school);
        }
        consider(School, aim == Space ? 98 : 74);
        consider(Market, aim == Wealth || aim == Council ? 94 : 72);
        consider(Bank, aim == Wealth || w.civ[w.active].money < 80 ? 93 : 68);
        consider(Temple, aim == Culture || t.loyalty < 50 ? 106 : 50);
        consider(Farm, t.pop < 4 ? (aim == Wealth ? 101 : 84) : 40);
        consider(House, t.pop >= 5 ? 91 : 33);
        consider(Harbor, aim == Wealth ? 92 : 65);
        consider(Shelter, t.disaster ? 102 : 61);
        consider(WeatherNet, t.disaster ? 104 : 67);
        consider(University,aim==Space?94:64);
        consider(Institute,aim==Space?90:59);
        consider(Cathedral,aim==Culture?92:45);
        consider(Monument,aim==Culture?91:42);
        consider(ExchangeHall,aim==Wealth?92:44);
        int sea=launchWater(w,i);
        const bool fleetCity=sea>=0&&(force||aim==Wealth||seaThreat||t.has(DeepHarbor));
        if(fleetCity){
            consider(Harbor,seaThreat?99:91);
            consider(DeepHarbor,seaThreat?105:94);
            consider(NavalStation,seaThreat?106:98);
        }
        // Plan from charted coastlines only. A tiny, fully explored lake
        // with no foreign shore does not justify an expedition.
        bool expedition=false, staging=false;
        if(boats<count+int(force)+int(seaThreat)&&sea>=0&&t.has(Harbor)){
            std::array<bool,N> visited{};
            std::vector<int> path{sea};visited[sea]=true;
            bool unexplored=false;
            for(size_t n=0;n<path.size();++n)for(int j:neighbors(w,path[n])){
                if(!w.inside(j)||visited[j])continue;
                visited[j]=true;
                const auto& coast=w.tiles[j];
                if(!(coast.seen&(1<<w.active))){unexplored=true;continue;}
                if(coast.terrain==6)path.push_back(j);
                else if(info.seen[j]&&!coast.pop&&!coast.army&&!coast.workers&&!coast.settlers){
                    if(coast.owner>=0&&w.links[w.active][coast.owner].war)expedition=true;
                    if(coast.owner<0)for(int h:neighbors(w,j))if(info.seen[h]&&w.tiles[h].owner>=0&&
                        w.links[w.active][w.tiles[h].owner].war)expedition=true;
                    if(coast.owner<0&&w.distance(i,j)>=4)staging=true;
                }
            }
            if(path.size()>=4||unexplored||expedition){
                auto launch=[&](Project p,int priority){consider(p,priority-16*fleet[p]);};
                if(enemySub)launch(Destroyer,113);
                if(airThreat)launch(Cruiser,104);
                if(expedition&&t.army>=2)launch(Transport,112);
                // Distinct naval objectives vary by seat and map. Never base
                // a choice on a hidden enemy hull or an uncharted resource.
                // Keep each original port's doctrine stable across save imports.
                int port=(i/Cols)*(w.wraps()?w.cols:widths[2])+i%Cols;
                int doctrine=(w.seed%5+w.active+port)%5;
                if(boats&&t.has(NavalStation)){
                    if(doctrine==0&&seaThreat)launch(Destroyer,110);
                    if(doctrine==1&&fleet[Fighters])launch(Carrier,109);
                    if(doctrine==2&&airThreat)launch(Cruiser,108);
                    if(doctrine==3&&seaThreat)launch(Submarine,107);
                    if(doctrine==4&&!info.rivals.empty())launch(Battleship,107);
                    if(seaThreat&&frontier)launch(Minelayer,109);
                }
                if(boats&&seaThreat)launch(Tender,92);
                if(boats&&fleet[Fighters]+fleet[TorpedoBomber])launch(Carrier,100);
                if(seaThreat){launch(Submarine,103);launch(Destroyer,99);launch(Minelayer,97);}
                if(!info.rivals.empty())launch(Battleship,99);
                if(expedition||seaThreat)launch(Privateer,97);
                launch(PatrolBoat,95);launch(Frigate,90);
                if(unexplored)launch(Galley,force?89:74);
            }
        }
        consider(Airstrip,force?90:65);
        consider(Airbase,force?93:64);
        consider(AirCommand,force?78:48);
        consider(Fighters,frontier?105:73);
        consider(Bombers,force?102:75);
        if(airThreat&&!fleet[Interceptor])consider(Interceptor,106);
        if(seaThreat&&!fleet[TorpedoBomber])consider(TorpedoBomber,103);
        if(enemyAA&&fleet[Bombers]&&!fleet[Electronic])consider(Electronic,99);
        if(!fleet[Spotter])consider(Spotter,force||frontier?91:71);
        if(count>1&&fleet[Airlift]<count/2&&t.army>=3)consider(Airlift,force?87:63);
        if(!fleet[Gunship]&&frontier)consider(Gunship,101);
        consider(Grid, 96);
        consider(Factory, aim == Space || force ? 99 : 90);
        if (ranks[Worker] < 1 + count/3) consider(Workers, ranks[Worker] ? 69 : 97);
        // Count existing settlers and those already in production. Staff one
        // expedition at a time so an obstructed frontier cannot stall every city.
        if (count < prosperityCities(w) && !ranks[Settler])
            consider(Settlers, count == 1 ? 114 : info.site ? 103 : 89);
        if(t.has(DeepHarbor))consider(Barracks,93);
        if(academy&&force){consider(Barracks,63);consider(Garrison,61);consider(WarCollege,60);}
        if (t.army < limit) {
            // Visible local forces matter more than a distant intelligence
            // contact. Avoid committing every idle city to the same counter.
            std::array<int, Worker> foe{};
            for (int j : info.contacts) {
                const int range = w.distance(i,j);
                if (range > 5) continue;
                const auto& enemy = w.tiles[j];
                const int weight = range < 3 ? 2 : 1;
                for (int k=0;k<Worker;++k) foe[k] += weight*troops(enemy,k);
            }
            const int urgency = frontier && t.army < std::max(3,limit/2) ? 123 :
                force && t.army < std::max(2,3*limit/4) ? 83 : t.army <= 2 ? 65 : 15;
            const bool rough = t.terrain == 1 || t.terrain == 2;
            auto train = [&](Project project, int priority) {
                const int kind = trainedKind(project);
                int excess = std::max(0,ranks[kind]/count-2);
                consider(project,urgency+priority-std::min(6,excess));
            };
            // A remote sentry cannot defend this city. Fill thin, quiet
            // garrisons in batches before training individual specialists.
            if (!frontier && troops(t,Infantry) < 2)
                consider(Army,urgency+6+recruit(w,w.active));
            else train(Army, 4 + (t.army < 3 ? 2 : 0));
            train(Rangers, (rough ? 5 : 3) + std::min(9,foe[Infantry]));
            train(Scouts, (ranks[Scout] < count ? 5 : 1) + std::min(10,foe[Gun]+foe[Ranger]));
            train(Tanks, (rough ? 3 : 6) + std::min(11,foe[Ranger]));
            train(Guns, (force && !info.rivals.empty() ? 9 : 2) + std::min(11,foe[Tank]));
            // A missing capability is worth training once. Avoid buying a
            // second support crew before filling out the fighting ranks.
            auto role=[&](Project p,int priority){
                int k=trainedKind(p);
                if(!troops(t,k))train(p,priority-std::min(8,3*ranks[k]));
            };
            if(foe[Cavalry])train(Spears,21);
            if(foe[Tank]||foe[Walker]||foe[Car])train(AntiTanks,19);
            if(foe[Ranger])role(ShieldGuards,18);
            if(airThreat)role(MobileFlak,16);
            if(airThreat&&(ranks[Flak]||t.fighters))role(Radars,14);
            if(!rough)role(Horsemen,foe[Ranger]+foe[Gun]?17:8);
            if(!force||frontier)role(Spears,7);
            role(Rifles,10);
            if(info.roads)role(Cars,8);
            if(expedition||fleet[Transport]||staging)role(Marines,16);
            if(fleet[Airlift])role(Paratroops,13);
            if(t.army>=2){
                if(rough||info.roads)role(Engineers,9);
                if(info.roads&&(force||w.cols>widths[0]))role(Supplies,10);
                if(!info.rivals.empty()){
                    role(Walkers,14);role(Rockets,13);
                    if(!ranks[Walker]&&!ranks[Gun])role(Rams,10);
                }
            }
        }
        if (aim == Space || w.civ[w.active].stage) {
            for (Project p : {Colony, Moon, Station}) consider(p, 120);
        }
        if (best != Idle && act(w, Build, i, best).empty()) {
            if (best == WarCollege) academy = true;
            if (isShip(best)) ++boats;
            if (isShip(best)||isAir(best))++fleet[best];
            const int kind = trainedKind(best);
            if (kind >= 0) ranks[kind] += batch(w,w.active,kind);
        }
    }
}

struct Order {
    int priority = 0;
    Action kind = Claim;
    int i = -1, j = 0, site = -1;
};

// Score only legal orders. Each choice is committed before rescoring,
// so a surprise discovery or a lost assault changes the very next order.
struct Planner {
    const World& w;
    const Intel& info;
    const Ending aim;
    const int me;
    const Nation& civ;
    const int count, target, limit;
    const bool saving, spread;
    const int conversions;
    const bool campaign, civic, field;
    Order best;

    Planner(const World& world, const Intel& intel, Ending plan, int converts, bool civilOrders, bool maneuvers)
        : w(world), info(intel), aim(plan), me(w.active), civ(w.civ[me]),
          count(int(info.cities.size())), target(prosperityCities(w)), limit(armyLimit(w,me)),
          saving(aim == Space && civ.knows(Rocketry) && civ.stage < 3),
          spread(civilOrders && aim == Culture && civ.culture >= 10 && influencedTiles(w,me) < influenceTarget(w)),
          conversions(converts), campaign((aim == Domination && count >= 2) || (aim == Space && civ.stage && !controlsHome(w,me))),
          civic(civilOrders), field(maneuvers) {}

    int incoming(const Tile& t) const {
        int kind = trainedKind(t.project);
        return kind >= 0 && kind < Worker ? batch(w,me,kind) : 0;
    }

    // Break close deployment decisions by the benefit of staffing a visible
    // post. Existing soldiers or workers may already be earning its yield.
    int postValue(const Tile& tile) const {
        if (tile.army) return 0;
        Tile staffed = tile;
        staffed.army = 1;
        const auto bonus = ground(staffed);
        return bonus.attack + bonus.defense + bonus.sight +
               (tile.workers ? 0 : bonus.food + bonus.credits);
    }

    void offer(int weight, Action what, int i, int j = 0, int site = -1) {
        if (weight <= best.priority || !(usesCivicOrder(what) ? civic : field)) return;
        // Do not crowd out recruits with a muster or a transfer.
        if ((what == Muster || what == Rally) && incoming(w.tiles[i])) return;
        if (baseOrder(what) == March && incoming(w.tiles[j])) return;
        if (check(w, what, i, j, site).empty())
            best = {weight, what, i, j, site};
    }

    // A conquest or a larger batch after researching Steel can fill a city
    // after training began. Move the garrison out without canceling the job.
    void clearRoom(int i) {
        const auto& t = w.tiles[i];
        int needed = t.army + incoming(t) - limit;
        if (!field || needed <= 0 || !deployable(t)) return;
        // Steel can bring a batch up to the entire pre-academy limit.
        // Only release the last guard once replacements are ready.
        if (t.army == 1 && (t.damage || t.works < workCost(w,t.project))) return;
        for (int j : neighbors(w,i)) {
            const auto& dest = w.tiles[j];
            if (!info.seen[j] || dest.terrain == 6 || dest.army >= limit || dest.pop) continue;
            if (dest.side() != me && !dest.openLand()) continue;
            offer((dest.side() == me ? 104 : 87) + postValue(dest),needed == 1 ? MarchOne : MarchReserve,i,j);
        }
    }

    void city(int i) {
        const Tile& t = w.tiles[i];
        if(t.wallHit&&t.army<limit){
            offer(165,Rally,i);
            offer(160,Muster,i);
        }
        if (t.damage) offer(105, Repair, i);
        if (t.loyalty < (aim == Wealth ? 60 : 45)) offer(150 - t.loyalty, Festival, i);
        if (t.project >= Station && t.project <= Colony) offer(139, Rush, i);
        else if (t.project && trainedKind(t.project) < 0 && !saving && civ.money >= price(w,t)+70)
            offer(79, Rush, i);
        if (t.army < std::max(2,limit/2) && (count == 1 || info.danger[i] || aim == Domination))
            offer(info.danger[i] ? 110 : 38, Muster, i);
        if (t.has(Temple) && civ.culture > 45 && (aim != Culture || spread) && aim != Council &&
            conversions < (w.difficulty == 2 ? 2 : 1)) {
            for (int j : info.contacts) {
                if (w.distance(i, j) > 3) continue;
                const Tile& dest = w.tiles[j];
                if (dest.owner >= 0 && !w.links[me][dest.owner].trade)
                    offer(dest.pop ? 76 : spread ? 56 : 40, Convert, i, j);
            }
        }
    }

    int improvementBudget() const {
        // Leave room to settle a city, fund a launch or muster a defense.
        return civ.money - (count < target ? 45 : saving ? 40 : 24);
    }

    // Pay for a complete connection when a worker can reach another city.
    // The same route as the player uses includes existing roads and allows
    // existing improvements to keep working under a new road.
    void connectCities() {
        if (count < 2 || info.roads >= count*3 || best.priority >= 96) return;
        const int budget = improvementBudget();
        if (budget < 8) return;
        for (int i : info.crews) {
            if (info.danger[i]) continue;
            const Routes routes(w,i,moveRange(w,i,Worker),true);
            for (int j : info.cities) {
                if (!routes.previous[j] || info.danger[j]) continue;
                auto path = routes.path(j);
                if (path.size() < 3) continue;
                int cost = roadPrice(w,path);
                if (!cost || cost > budget) continue;
                offer(96-cost/8,Pave,i,j);
            }
        }
    }

    // One fishery feeds a growing coastal city without tying up every crew
    // on its waterfront. Workers stay on the adjacent shore.
    void fishery(int city) {
        const auto& town = w.tiles[city];
        const int priority = w.round == 1 && aim != Council ? 124 : 69;
        if (best.priority >= priority || info.danger[city] || town.pop >= capacity(town)) return;
        int worker = -1, site = -1;
        for (int i : neighbors(w,city)) {
            const auto& water = w.tiles[i];
            if (water.owner != me || water.terrain != 6 || (water.district >= 0 && water.district != city)) continue;
            if (water.improvement == Fishery) return;
            if (water.disaster || worker >= 0) continue;
            for (int j : neighbors(w,i)) {
                const auto& shore = w.tiles[j];
                if (shore.owner != me || shore.terrain == 6 || info.danger[j] || !buildsLeft(shore)) continue;
                worker = j;
                site = i;
                break;
            }
        }
        if (worker >= 0) offer(priority,Improve,worker,Fishery,site);
    }

    // Work locally before relocating. A crew can spend its remaining builds
    // after its one move. Only owned sites are eligible for improvements.
    void develop(int i) {
        const auto& t = w.tiles[i];
        if (t.owner != me || t.pop || t.disaster || info.danger[i]) return;
        const bool improved = t.improvement && t.improvement != Road;
        if (improved && (t.terrain != 3 || t.road())) return;
        bool city = false, growing = false;
        for (int j : neighbors(w,i)) {
            const auto& b = w.tiles[j];
            if (b.owner != me || !b.pop) continue;
            city = true;
            if (b.pop < capacity(b)) growing = true;
        }
        int priority = 0, work = NoWork;
        if (improved) {
            // Complete a desert road without replacing a built project.
            work = Road;
            priority = aim == Wealth ? 67 : 46;
        } else if (t.resource == DuneGold) {
            work = Quarry;
            priority = 89;
        } else if (t.resource == DuneOasis) {
            work = Crops;
            priority = 85;
        } else if (t.terrain == 1 && city) {
            work = Sawmill;
            priority = 84;
        } else if ((t.terrain == 2 || t.terrain == 3 || t.resource == 2 || t.resource == 4) &&
                   civ.ore < (aim == Space && civ.knows(Rocketry) && civ.stage < 3 ? 50 : 15)) {
            work = Quarry;
            priority = civ.ore < 5 ? 83 : 49;
        } else if (growing && (t.terrain == 0 || t.terrain == 4 || t.resource == 1)) {
            work = Crops;
            priority = 58;
        } else if (t.terrain == 3 && civ.knows(Electricity) &&
                   ((aim != Wealth && civ.money >= 80) || !civ.knows(Writing))) {
            work = SolarFarm;
            priority = 82;
        } else if (t.terrain == 3 && civ.knows(Writing)) {
            work = TradingPost;
            priority = aim == Wealth ? 82 : 66;
        } else if (city && !t.road() && info.roads < count*(aim == Wealth ? 2 : 1)) {
            work = Road;
            priority = aim == Wealth ? 67 : 46;
        }
        if (!priority) return;
        // Secure a productive tile before the first expansion drains the treasury.
        if (w.round == 1 && city && aim != Council) priority += 55;
        for (int origin : info.builders) {
            if (info.danger[origin]) continue;
            int steps = w.distance(origin,i);
            if (steps <= 1) offer(priority+8-steps,Improve,origin,work,i);
            else if (deployable(w.tiles[origin],Worker)) offer(priority-steps,MoveWorker,origin,i);
        }
    }

    void diplomacy() {
        if (w.round >= 3) {
            if(campaign && w.cols>widths[0] && civ.tax!=2 && civ.money<100 && count>=3)
                offer(96,Taxes,2);
            int govt = aim == Culture ? 2 : aim == Domination ? 3 : 1;
            int faith = aim == Wealth || aim == Council ? 3 : aim == Culture ? 1 : 2;
            if (civ.tax != 2 && (saving || (aim == Wealth && count >= target))) offer(62, Taxes, 2);
            if (civ.govt != govt) offer(71, Government, govt);
            if (civ.faith != faith) offer(66, Belief, faith);
        }
        for (int k = 0; k < w.players; ++k) {
            int side = (w.round+k) % w.players;
            if (w.ally(me, side)||!w.met(me,side)) continue;
            const Treaty& link = w.links[me][side];
            bool hostile = info.border[side] && (aim == Domination || link.opinion < 0);
            const int elapsed = w.round-link.warStart;
            bool seekPeace = aim == Council || ((saving || aim == Wealth) && (link.war || (info.border[side] && !hostile))) ||
                (link.war && aim != Domination && elapsed >= warFatigue);
            if (aim == Space && campaign && info.seen[w.home(me)] && w.tiles[w.home(me)].owner == side) seekPeace = false;
            // One outstanding proposal per player. A human may take several
            // rounds to decide. Never alternate offers and overwrite it.
            if (!link.offer) {
                // Vary the invitation window by campaign and pair, without
                // rerolling on every AI order or pestering a player each round.
                unsigned pairSeed = unsigned(w.seed) + 3*me + 5*side;
                unsigned cycle = (w.round-1)/9;
                unsigned jitter = (pairSeed*cycle*2654435761u)>>30;
                unsigned window = (pairSeed + w.round + jitter) % 9;
                // A diplomatic leader renews passage with computer partners as
                // soon as it expires. Human invitations keep their usual cadence.
                if (!link.war && !link.open && !hostile && link.opinion >= 0 &&
                    ((aim == Council && !w.human(side) && w.round > 1) ||
                     (window == 0 && (link.trade || info.border[side] || aim == Council))))
                    offer(aim == Council ? 97 : 79, OpenBorders, side);
                bool approach = !w.human(side) || w.round == 1 || window == 0 || window == 4;
                if (approach && !link.war && !link.trade && (!hostile || aim == Council))
                    offer(aim == Council ? 95 : 58, Trade, side);
                if (seekPeace && !link.peace && (link.war || (approach && link.trade))) {
                    offer(91, Peace, side);
                    // Aid can unblock talks before war weariness sets in.
                    // Humans decide on a truce for themselves.
                    if (link.war && !w.human(side) && elapsed >= truceDelay &&
                        elapsed < warFatigue && link.opinion < truceOpinion && civ.money > 90)
                        offer(76, Aid, side);
                }
            }
            if (link.war && seekPeace) continue;
            if (aim == Council && civ.money > 90 && !link.embargo && link.opinion < 3)
                offer(74 - link.opinion / 5, Aid, side);
            if (link.peace || w.difficulty == 0 || saving) continue;
            if (!info.border[side] && !(campaign && info.rivals.empty())) continue;
            if (!link.intel && civ.money > 90 && aim != Council) offer(campaign ? 95 : 42, Spy, side);
            if (hostile && civ.money > 120 && w.difficulty == 2 && aim != Council) {
                if (!link.intel && link.trade) offer(47, Sanction, side);
                if (link.intel && (w.round+side)%4 == 0) offer(41, Sabotage, side);
            }
        }
    }

    int landValue(int tile) const {
        const Tile& t = w.tiles[tile];
        const int goods[] = {0, 5, civ.ore < 8 ? 12 : 6, aim == Culture ? 14 : 5, 8,
                             aim == Wealth ? 16 : 12, 11};
        static_assert(std::size(goods) == std::size(resourceNames));
        int value = goods[t.resource] + (t.terrain <= 2 ? 4 : 0);
        if (t.terrain == 4 && (aim == Wealth || me == 0)) value += 6;
        if (t.disaster) value -= 8;
        return value;
    }

    bool hold(int i) const {
        const auto& t = w.tiles[i];
        return t.pop || t.workers || t.settlers || t.improvement || t.resource || info.danger[i];
    }

    // Consider a strike only on a real sighting. The order check still
    // enforces route, terrain, treaties and the same movement costs as a player.
    void attack(int i, int j) {
        const auto& t = w.tiles[i];
        const auto& b = w.tiles[j];
        // A full field formation can take its general into battle. Keep a
        // guard behind in towns and with civilians even at full strength.
        const bool reserve = hold(i) && (t.pop || t.workers || t.settlers || deployable(t)<limit);
        const int available = sentCount(t,-1,reserve ? AssaultReserve : Assault);
        if (b.side() >= 0) {
            const Treaty& p = w.links[me][b.side()];
            if (p.peace) return;
            bool peaceful = aim != Domination && p.opinion >= 0 && !(campaign && j == w.home(me));
            if (peaceful && (p.trade || aim == Council || saving)) return;
            if (p.opinion >= 0 && w.round < 13 - 3*w.difficulty) return;
            if (campaign && b.pop && b.army && w.distance(i,j)==1 && t.army < limit) {
                if (t.pop) offer(105, Muster, i);
                offer(106, Rally, i);
            }
        }
        if (!available || !field) return;
        if(b.wallHit)return;
        if(wallLayers(b)){
            // Siege odds are zero until the last layer falls. Commit if the
            // garrison is beatable, without paying for a delegated battle.
            const auto siege=forecast(w,i,j,-1,reserve);
            if(!b.army||siege.attack*5>=siege.defense*4)
                offer(142+available,reserve?AssaultReserve:Assault,i,j);
            return;
        }
        if (!b.army) {
            // Do not pay a general for an empty hex. Occupy a town in force,
            // but a single sentry is enough to claim an unguarded field.
            if (b.pop) offer(158+available,reserve ? AssaultReserve : Assault,i,j);
            else offer(b.settlers ? 122 : b.workers ? 116 : b.improvement ? 101 : 84,AssaultOne,i,j);
            return;
        }
        const auto f = forecast(w, i, j, -1, reserve);
        int threshold = (aim == Domination ? 53 : 67) - (b.pop ? 8 : 0);
        if (f.odds < threshold || (t.pop && info.danger[i] > b.army + 2)) return;
        int value = f.odds + (b.pop ? 52 : aim == Domination ? 14 : -11);
        if (campaign && b.pop && originalCapital(w,j)) value += 32;
        if (campaign && info.nearestRival(j) < info.nearestRival(i)) value += w.cols>widths[0]?50:22;
        else if (campaign && w.cols > widths[0] && !b.pop && !info.rivals.empty()) value -= 12;
        bool delegate = w.difficulty > 0 && civ.money >= 42 && (b.pop || (!saving && f.odds < 80));
        Action strike = delegate ? (reserve ? DelegateReserve : Delegate) : (reserve ? AssaultReserve : Assault);
        offer(value,strike,i,j);
    }

    void territory(int i) {
        const Tile& t = w.tiles[i];
        const int threat = info.danger[i];
        const bool influence = spread || (civ.money < 57 && civ.culture >= 10);
        if (field && t.camp == me && !t.army && threat && (deployable(t,Worker) || deployable(t,Settler))) {
            for (int j : info.own) {
                const auto& refuge = w.tiles[j];
                if (refuge.owner != me || info.danger[j] || !refuge.army) continue;
                int priority = 125 + int(refuge.pop>0)*6 - w.distance(i,j);
                if (deployable(t,Settler)) offer(priority+1,MoveSettler,i,j);
                if (deployable(t,Worker)) offer(priority,MoveWorker,i,j);
            }
        }
        if (t.pop) {
            if (civic) city(i);
            if (t.project) clearRoom(i);
        }
        else if (civic && t.camp == me) {
            // Expeditions scout for free. Only pay to keep a promising
            // settlement site or a valuable deposit after seeing the area.
            if (count < target && info.nearestCity(i) >= 3 && (!info.site || t.settlers))
                offer((t.settlers ? 122 : 103)+landValue(i),influence ? InfluenceLand : BuyLand,i);
            else if (t.resource && !saving && (influence || civ.money >= 57))
                offer(42+landValue(i),influence ? InfluenceLand : BuyLand,i);
        }
        else if (civic && t.settlers && count < target && info.nearestCity(i) >= 3) {
            offer(120 + landValue(i), Settle, i);
            // A blocked settlement can indicate a city just beyond the fog.
            // Pay the scouting cost before targeting anything in that area.
            if (civ.money >= 8 && best.priority < 75) {
                bool uncharted = false;
                for (int j : neighbors(w,i)) for (int k : neighbors(w,j))
                    if (!info.seen[k] && w.distance(i,k) == 2) uncharted = true;
                if (uncharted) offer(75, Survey, i);
            }
        }
        if (t.owner == me && threat >= t.army && (t.pop || (threat >= 3 && !saving))) {
            offer(t.pop ? 133 : 63, Rally, i);
            if (t.pop) offer(128, Muster, i);
        }
        const bool reserve = hold(i);
        if (field && sentCount(t,-1,reserve ? AssaultReserve : Assault)) {
            const int reach = 2*moveRange(w,i,-1,reserve ? AssaultReserve : Assault);
            for (int j : info.contacts) {
                int d = w.distance(i,j);
                const auto& b = w.tiles[j];
                if (d > 1 && d <= reach && (b.pop || b.camp >= 0 || !b.army)) attack(i,j);
            }
        }
        for (int j : neighbors(w,i)) {
            if (!info.seen[j]) continue;
            const Tile& b = w.tiles[j];
            // Only peaceful acquisitions count. Prefer land with resources
            // and room for a settlement, then unclaimed coastal waters.
            if (spread && t.owner == me && b.owner < 0 && !threat)
                offer((b.terrain == 6 ? 46 : 65) + landValue(j), InfluenceLand, j);
            if (b.terrain == 6 || w.ally(me,b.side())) continue;
            if (b.openLand()) {
                if (!civic) continue;
                if (influence && t.owner == me && count < target && !info.site && !threat)
                    offer(40+15*std::min(3,info.nearestCity(j))+landValue(j),InfluenceLand,j);
                if (reserve && t.army == 1) continue;
                Action advance = reserve ? AdvanceReserve : AdvanceLine;
                if (campaign && info.nearestRival(j) < info.nearestRival(i) && !threat)
                    offer(78 - info.nearestRival(j), advance, i, j);
                if (count < target) {
                    int d = std::min(3, info.nearestCity(j));
                    int value = 28 + d * 15 + landValue(j);
                    // Stop buying border tiles once a colony site is in hand.
                    if (info.site && civ.money < 57) continue;
                    offer(value, threat ? Claim : advance, i, j);
                    if (t.army < 2 && !t.pop) offer(value-20, Rally, i);
                } else if (!saving && (b.resource || info.nearestCity(j) == 1 || aim == Domination))
                    offer(22 + landValue(j), Claim, i, j);
                continue;
            }
            attack(i,j);
        }
    }

    // Head for a visible site. Prefer a purchased site or a friendly escort.
    // Settle and claim are separate civic decisions, rescored after arrival.
    void colonize(int origin) {
        if (count >= target || best.priority >= 125) return;
        if (info.nearestCity(origin) >= 3 && !info.danger[origin]) return;
        const int range = moveRange(w,origin,Settler);
        const Routes routes(w,origin,range,true);
        const bool canBuy = civ.money >= 12 || civ.culture >= 10;
        int distant = -1;
        for (int i=0; i<w.endIndex(); ++i) {
            if (!info.seen[i] || i == origin) continue;
            const auto& t = w.tiles[i];
            if (t.terrain == 6 || t.settlers || t.pop || t.disaster) continue;
            if (t.owner != me && (!canBuy || (t.camp != me && !t.openLand()))) continue;
            if (info.nearestCity(i) < 3) continue;
            if (!routes.previous[i]) {
                if (t.owner == me && (distant < 0 || w.distance(origin,i) < w.distance(origin,distant))) distant = i;
                continue;
            }
            bool exposed = false;
            for (int j : neighbors(w,i)) if (info.seen[j] && w.tiles[j].army && !w.ally(me,w.tiles[j].side())) {
                exposed = true;
                break;
            }
            if (exposed) continue;
            const int value = 99 + landValue(i) + (t.owner == me ? 11 : 0) + (t.army ? 6 : 0);
            offer(value-w.distance(i,origin),MoveSettler,origin,i);
        }
        if (distant < 0 || best.priority >= 89) return;
        auto path = marchPath(w,origin,distant,N,true);
        for (auto it=path.rbegin(); it!=path.rend(); ++it) {
            int i = *it;
            if (i == origin || !routes.previous[i] || info.danger[i] || w.tiles[i].settlers) continue;
            offer(89,MoveSettler,origin,i);
            break;
        }
    }

    // On larger maps send an expedition towards the central resource belt.
    // Route backwards from the objective, treating unexplored land as
    // passable. Replan after each order as scouts uncover the real terrain.
    void expedition() {
        const bool recoverHome = aim == Space && campaign;
        if ((!recoverHome && (w.cols == widths[0] || count < 2)) || best.priority >= 94) return;
        bool pursue = campaign && !info.contacts.empty();
        const int middle = (w.rows/2)*Cols+w.cols/2;
        std::array<bool,N> visited{};
        std::array<int,N> onward{};
        std::array<int,N> queue;
        int tail = 0;
        auto enqueue = [&](int i, int next = -1) {
            if (!visited[i] && (!(w.tiles[i].seen & (1<<me)) || w.tiles[i].terrain != 6)) {
                visited[i] = true;
                onward[i] = next;
                queue[tail++] = i;
            }
        };
        if (campaign) {
            // March toward charted seats even between sightings. Trade and
            // spies can reveal the site. Occupation still needs live sight.
            for (int s=0;s<w.players;++s) {
                if (!w.met(me,s)||(recoverHome && s!=me)) continue;
                int city=w.home(s);
                if (!(w.tiles[city].seen & (1<<me))) continue;
                if (!info.seen[city] || std::find(info.rivals.begin(),info.rivals.end(),city)!=info.rivals.end())
                    enqueue(city);
            }
            if (tail) pursue=true;
        }
        if (pursue) {
            if (!tail) for (int i : info.rivals.empty() ? info.contacts : info.rivals) enqueue(i);
        } else {
            bool arrived=false;
            for (int i : info.own) if (w.distance(middle,i) <= 1) arrived=true;
            if(arrived){
                if(!campaign)return;
                // Keep exploring after contact is lost. Pick a distant
                // uncharted region, never inspect hidden owners or armies.
                int goal=-1,furthest=0;
                for(int i=0;i<w.endIndex();++i)if(w.inside(i)&&!(w.tiles[i].seen&(1<<me))){
                    int d=w.distance(i,w.home(me));
                    if(d>furthest){goal=i;furthest=d;}
                }
                if(goal<0)return;
                enqueue(goal);
            }else{
                enqueue(middle);
                for (int j : neighbors(w,middle)) enqueue(j);
            }
        }
        for (int head=0;head<tail;++head) {
            const int j = queue[head];
            for (int i : neighbors(w,j)) {
                if (visited[i] || !w.inside(i)) continue;
                const auto& t = w.tiles[i];
                if (info.seen[i] && t.terrain == 6) continue;
                if (info.seen[i] && t.side() == me) {
                    if (!info.seen[j] || !w.tiles[j].openLand() || info.danger[i]) continue;
                    if (deployable(t) >= 2) {
                        const auto move = hold(i) ? MarchReserve : March;
                        // Send a column across as much of the charted route as a
                        // normal march allows. Never route through unseen units.
                        if (campaign) {
                            int dest=j;
                            for (int n=1; n<moveRange(w,i,-1,move); ++n) {
                                int step=onward[dest];
                                if (step<0) break;
                                if (!info.seen[step]) {
                                    // Pay for a real survey at the edge of sight, then
                                    // replan. A normal march can cover the new ground.
                                    if (civ.money>=40 && civic) offer(93,Survey,dest);
                                    break;
                                }
                                if (!w.tiles[step].openLand()) break;
                                dest=step;
                            }
                            if (dest!=j) offer(92,move,i,dest);
                        }
                        offer(90,move,i,j);
                    }
                    else {
                        if (t.army >= 3) continue;
                        for (int origin : info.reserves) {
                            if (info.danger[origin]) continue;
                            int bonus = deployable(w.tiles[origin],Scout) ? 3 : 0;
                            offer(88+bonus,hold(origin) ? MarchReserve : March,origin,i);
                        }
                        // Only cities can raise fresh troops. With no ready
                        // reserve, leave the local guard with arriving columns.
                        if (t.pop) offer(86,Muster,i);
                    }
                    if (best.priority >= 86) return;
                } else if (info.seen[i] && t.side() >= 0) {
                    if (pursue && !w.ally(me,t.side()) && !w.links[me][t.side()].peace) enqueue(i,j);
                } else enqueue(i,j);
            }
        }
    }

    // Reinforcements can be several turns behind the front on a vast map.
    // Trace supply routes through friendly territory, then move the largest
    // reserve column as many steps as the same player order permits.
    void reinforce() {
        if (!campaign || w.cols == widths[0] || info.contacts.empty() || best.priority >= 132) return;
        std::array<int,N> next;
        next.fill(-1);
        std::array<int,N> queue;
        int tail = 0;
        for (int i : info.own) if (info.danger[i] && w.tiles[i].army < limit && !incoming(w.tiles[i])) {
            next[i] = i;
            queue[tail++] = i;
        }
        for (int n=0;n<tail;++n) {
            const int i = queue[n];
            for (int j : neighbors(w,i)) if (next[j] < 0 && info.seen[j] &&
                                           w.tiles[j].terrain != 6 && w.tiles[j].side() == me) {
                next[j] = i;
                queue[tail++] = j;
            }
            const auto& t = w.tiles[i];
            int available = deployable(t);
            if (info.danger[i] || available < std::max(3,limit/2)) continue;
            const int priority = 100+available+deployable(t,Gun);
            if (priority <= best.priority) continue;
            int dest = i, step = i;
            int budget = 2*moveRange(w,i,-1);
            while (next[step] != step) {
                budget -= roadLink(w,step,next[step]) ? 1 : 2;
                if (budget < 0) break;
                step = next[step];
                if (w.tiles[step].army < limit && !incoming(w.tiles[step])) dest = step;
            }
            if (dest == i) continue;
            offer(priority,hold(i) ? MarchReserve : March,i,dest);
        }
    }

    // Concentrate reserves just behind the threatened frontier. Also move
    // troops out to new territory, so cities can keep growing in peacetime.
    void march(int dest) {
        const Tile& t = w.tiles[dest];
        if (t.army >= limit || incoming(t)) return;
        const int threat = info.danger[dest];
        int priority = 0;
        if (threat && (t.army <= threat || aim == Domination))
            priority = t.pop ? 123 : aim == Domination ? 96 : 75;
        if (campaign && !info.rivals.empty()) {
            int dist = info.nearestRival(dest);
            if (dist == 1) priority = 114;
            if (!priority && !threat && t.army < std::max(2,limit/3)) {
                for (int j : neighbors(w,dest)) {
                    if (info.seen[j] && w.tiles[j].openLand() &&
                        info.nearestRival(j) < dist) priority = 65 - dist;
                }
            }
        }
        if (!priority && !saving && t.army < 2 && count < target && !info.site) {
            for (int j : neighbors(w,dest)) {
                if (!info.seen[j] || !w.tiles[j].openLand()) continue;
                priority = std::max(priority, 34 + 10 * std::min(3, info.nearestCity(j)) + landValue(j));
            }
        }
        if (!priority) return;
        priority += postValue(t);
        for (int i : info.reserves) {
            const Tile& origin = w.tiles[i];
            if (i == dest || info.danger[i]) continue;
            offer(priority + deployable(origin), hold(i) ? MarchReserve : March, i, dest);
        }
    }
};

bool runTurn(World& w, Threat* threat, bool resume) {
    if (w.winner >= 0 || !towns(w,w.active)) return false;
    const Ending focus = Ending(std::clamp(w.civ[w.active].focus,0,int(Space)));
    const Ending aim = focus == Science ? Space : focus;
    if (!resume) {
        research(w, aim);
        fleetAI(w);
        airAI(w);
        for(int i=0;i<w.endIndex();++i){
            auto& crew=w.tiles[i];
            if(crew.side()!=w.active)continue;
            for(int k:{Supply,Radar,Car,Engineer}){
                if(!deployable(crew,k))continue;
                if(k==Radar&&act(w,Special,i,i,k).empty())continue;
                for(int j:neighbors(w,i))if(w.inside(j)&&act(w,Special,i,j,k).empty())break;
            }
            for(int k:{Rocket,Gun,Ranger}){
                if(!readyCount(crew,k))continue;
                int best=-1,value=0,r=fireRange(w,w.active,k);
                for(int y=std::max(0,i/Cols-r);y<=std::min(w.rows-1,i/Cols+r);++y)
                    for(int x=i%Cols-r;x<=i%Cols+r;++x){
                        int j=w.index(x,y);if(j<0||i==j||!visible(w,w.active,j))continue;
                        auto& target=w.tiles[j];
                        if(!shipVisible(w,w.active,j)&&target.army<2)continue;
                        int weight=target.army+3*!!target.pop+(target.ship>=0?6:0);
                        if(weight>value&&check(w,Special,i,j,k).empty()){value=weight;best=j;}
                    }
                if(best>=0)act(w,Special,i,best,k);
            }
        }
        for (int i=0;i<w.endIndex();++i) {
            const auto& t=w.tiles[i];
            if (t.side()!=w.active || !t.army || choicesLeft(t)<=0) continue;
            // Guard cities first. Field armies favor mobility after a costly fight.
            for (int trait : {t.pop?Bulwark:Medics,Vanguard,t.pop?Medics:Bulwark}) {
                if (choicesLeft(t)<=0) break;
                if (!(t.traits&trait)) promote(w,i,trait);
            }
        }
    }
    int conversions = resume ? threat->conversions : 0;
    // Keep Easy's civic restraint. Allow separate moves even at zero orders.
    // Bound rescoring by the number of groups, with room for new recruits
    // and split commands such as sending one soldier to an exposed outpost.
    const int reserve = resume ? threat->reserve : w.difficulty == 0 ? std::clamp(w.ap-1,0,2) : 0;
    int maneuvers = resume ? threat->maneuvers : w.ap * 2;
    if (!resume) for (const auto& t : w.tiles) if (t.side() == w.active) {
        maneuvers += deployable(t,Worker) + buildsLeft(t) + deployable(t,Settler);
        for (int k=0;k<Worker;++k) maneuvers += deployable(t,k)>0;
    }
    while ((w.ap > reserve || maneuvers > 0) && w.winner < 0) {
        Intel info(w);
        Planner plan(w, info, aim, conversions, w.ap > reserve, maneuvers > 0);
        for (int i : info.own) plan.territory(i);
        if (plan.civic) plan.diplomacy();
        if (plan.field && !info.builders.empty() && plan.improvementBudget() >= 8) {
            plan.connectCities();
            for (int city : info.cities) plan.fishery(city);
            for (int i : info.own) plan.develop(i);
        }
        if (plan.field) {
            for (int origin : info.settlers) plan.colonize(origin);
            if (!info.reserves.empty()) for (int i : info.own) plan.march(i);
            plan.reinforce();
            plan.expedition();
        }
        const auto& pick = plan.best;
        if (pick.i < 0) break;
        if (!usesCivicOrder(pick.kind)) --maneuvers;
        // Pause after the legality check, before any roll, payment or loss.
        // The caller resolves the strike and resumes this turn's same budget.
        const Action action = baseOrder(pick.kind);
        if (threat && w.humans == 1 && (action == Assault || action == Delegate) &&
            w.tiles[pick.j].side() >= 0 && w.human(w.tiles[pick.j].side())) {
            *threat = {pick.kind,pick.i,pick.j,pick.site,reserve,maneuvers,conversions};
            return true;
        }
        if (!act(w, pick.kind, pick.i, pick.j, pick.site).empty()) break;
        if (pick.kind == Convert) ++conversions;
    }
    if(w.winner<0){
        // Units that stayed to defend prepare for the opponent's turn.
        for(int i=0;i<w.endIndex();++i)if(w.tiles[i].side()==w.active)
            for(int k:{Spear,ShieldGuard,Rifle,AntiTank})if(deployable(w.tiles[i],k))act(w,Special,i,i,k);
        build(w, Intel(w), aim);
    }
    return false;
}
}

bool computerUntilAttack(World& w, Threat& threat, bool resume) {
    return runTurn(w,&threat,resume);
}

void computer(World& w) {
    runTurn(w,nullptr,false);
}
}
