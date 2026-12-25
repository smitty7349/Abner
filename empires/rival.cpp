#include "world.h"

#include <algorithm>
#include <array>

namespace empire {
namespace {
const std::vector<int>& neighbors(int i) {
    static const auto graph = [] {
        std::array<std::vector<int>, N> result;
        for (int n = 0; n < N; ++n) result[n] = nearTiles(n);
        return result;
    }();
    return graph[i];
}

// Project only information available to this commander. In particular don't
// use other nations' treasuries or the location of their starting cities.
struct Intel {
    std::array<bool, N> seen{};
    std::array<int, N> danger{};
    std::array<int, Players> border{};
    std::array<int, Units> ranks{};
    std::vector<int> own, cities, settlements, rivals, contacts, crews;
    int roads = 0;
    bool site = false;
    explicit Intel(const World& w) {
        const int me = w.active;
        for (int y=0; y<w.rows; ++y) for (int i=y*Cols; i<y*Cols+w.cols; ++i) {
            const Tile& t = w.tiles[i];
            seen[i] = t.owner == me || visible(w,me,i);
            if (!seen[i]) continue;
            const int side = t.side();
            if (side == me) {
                own.push_back(i);
                if (t.pop) cities.push_back(i);
                if (t.workers) crews.push_back(i);
                if (t.owner == me && t.road()) ++roads;
                for (int k = 0; k < Units; ++k) ranks[k] += troops(t,k);
                int job = trainedKind(t.project);
                if (job >= 0) ranks[job] += batch(w,me,job);
            }
            if (t.pop) settlements.push_back(i);
            if (side >= 0 && !w.ally(me,side) && !w.links[me][side].peace) {
                if (t.pop) rivals.push_back(i);
                contacts.push_back(i);
            }
        }
        for (int i : own) {
            if (w.tiles[i].owner == me && nearestCity(i) >= 3) site = true;
            for (int j : neighbors(i)) {
                if (!seen[j]) continue;
                const Tile& t = w.tiles[j];
                const int side = t.side();
                if (side < 0 || w.ally(me, side)) continue;
                ++border[side];
                if (w.links[me][side].peace <= 1)
                    danger[i] = std::max(danger[i], t.army);
            }
        }
        // A visible column can now cross open ground and enter a city in
        // one order. Estimate the pressure using sightings, not enemy tech.
        for (int i : cities) for (int j : contacts) {
            if (distance(i,j) <= 4) danger[i] = std::max(danger[i],w.tiles[j].army);
        }
    }
    int nearestRival(int tile) const {
        int d = N;
        for (int city : rivals) d = std::min(d, distance(tile, city));
        return d;
    }
    int nearestCity(int tile) const {
        int d = N;
        for (int city : settlements) d = std::min(d, distance(tile, city));
        return d;
    }
};

// Prerequisites can differ by research branch. Trace the path until an
// unlocked step is available, and use normal research orders to choose it.
void research(World& w, Ending aim) {
    const Nation& civ = w.civ[w.active];
    const int key[] = {Steel, Banking, Fusion, Philosophy, Philosophy, Rocketry};
    for (int target : {int(Tools), int(Writing), key[aim], int(Philosophy),
                       int(aim == Domination ? Engines : Electricity),
                       int(aim == Domination ? Computing : Electricity), int(Rocketry), int(Fusion),
                       int(aim == Space ? Banking : Stars), int(Stars)}) {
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
    auto ranks = info.ranks; // include orders placed earlier in this pass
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
        consider(School, aim == Science || aim == Space ? 98 : 74);
        consider(Market, aim == Wealth || aim == Council ? 94 : 72);
        consider(Temple, aim == Culture || t.loyalty < 50 ? 106 : 50);
        consider(Farm, t.pop < 4 ? 84 : 40);
        consider(House, t.pop >= 5 ? 91 : 33);
        consider(Harbor, aim == Wealth ? 92 : 65);
        consider(Grid, 96);
        if (ranks[Worker] < 1 + count/3) consider(Workers, ranks[Worker] ? 69 : 97);
        if (t.army < (force ? 24 : 12)) {
            // Visible local forces matter more than a distant intelligence
            // contact. Avoid committing every idle city to the same counter.
            std::array<int, Worker> foe{};
            for (int j : info.contacts) {
                const int range = distance(i,j);
                if (range > 5) continue;
                const auto& enemy = w.tiles[j];
                const int weight = range < 3 ? 2 : 1;
                for (int k=0;k<Worker;++k) foe[k] += weight*troops(enemy,k);
            }
            const int urgency = frontier && t.army < 5 ? 123 :
                force && t.army < 9 ? 83 : t.army <= 2 ? 65 : 15;
            const bool rough = t.terrain == 1 || t.terrain == 2;
            auto train = [&](Project project, int priority) {
                const int kind = trainedKind(project);
                int excess = std::max(0,ranks[kind]/count-2);
                consider(project,urgency+priority-std::min(6,excess));
            };
            train(Army, 4 + (t.army < 3 ? 2 : 0));
            train(Rangers, (rough ? 5 : 3) + std::min(9,foe[Infantry]));
            train(Scouts, (ranks[Scout] < count ? 5 : 1) + std::min(10,foe[Gun]+foe[Ranger]));
            train(Tanks, (rough ? 3 : 6) + std::min(11,foe[Ranger]));
            train(Guns, (force && !info.rivals.empty() ? 9 : 2) + std::min(11,foe[Tank]));
        }
        if (aim == Space || w.civ[w.active].stage) {
            for (Project p : {Colony, Moon, Station}) consider(p, 120);
        }
        if (best != Idle && act(w, Build, i, best).empty()) {
            const int kind = trainedKind(best);
            if (kind >= 0) ranks[kind] += batch(w,w.active,kind);
        }
    }
}

struct Order {
    int priority = 0;
    Action kind = Claim;
    int i = -1, j = 0;
};

// Score only legal orders. Each choice is committed before rescoring,
// so a surprise discovery or a lost assault changes the very next order.
struct Planner {
    const World& w;
    const Intel& info;
    const Ending aim;
    const int me;
    const Nation& civ;
    const int count, target;
    const bool saving;
    const int conversions;
    const bool campaign;
    Order best;

    Planner(const World& world, const Intel& intel, Ending plan, int converts)
        : w(world), info(intel), aim(plan), me(w.active), civ(w.civ[me]),
          count(int(info.cities.size())), target((aim == Science ? 5 : 4)+(w.cols>widths[0])+(w.cols>widths[1])),
          saving((aim == Wealth && count >= 3) || (aim == Space && civ.knows(Rocketry))),
          conversions(converts), campaign(aim == Domination && count >= 2) {}

    void offer(int weight, Action what, int i, int j = 0) {
        if (weight > best.priority && check(w, what, i, j).empty())
            best = {weight, what, i, j};
    }

    void city(int i) {
        const Tile& t = w.tiles[i];
        if (t.damage) offer(105, Repair, i);
        if (t.loyalty < 45) offer(150 - t.loyalty, Festival, i);
        if (t.project >= Station && t.project <= Colony) offer(139, Rush, i);
        else if (t.project && trainedKind(t.project) < 0 && !saving && civ.money >= price(w,t)+70)
            offer(79, Rush, i);
        if (t.army < 5 && (count == 1 || info.danger[i] || aim == Domination))
            offer(info.danger[i] ? 110 : 38, Muster, i);
        if (t.has(Temple) && civ.culture > 45 && aim != Culture && aim != Council &&
            conversions < (w.difficulty == 2 ? 2 : 1)) {
            for (int j : info.contacts) {
                if (distance(i, j) > 3) continue;
                const Tile& dest = w.tiles[j];
                if (dest.owner >= 0 && !w.links[me][dest.owner].trade)
                    offer(dest.pop ? 76 : 40, Convert, i, j);
            }
        }
    }

    // Pay for a complete connection when a worker can reach another city.
    // The same route as the player uses includes existing roads and allows
    // farms, sawmills and mines to keep working under a new road.
    void connectCities() {
        if (count < 2 || info.roads >= count*3 || best.priority >= 96) return;
        const int budget = civ.money - (count < target ? 45 : 0);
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

    // Send one worker to a safe, useful site. Re-score on arrival, and
    // preserve settlement money instead of carpeting idle land with roads.
    void develop(int i) {
        const auto& t = w.tiles[i];
        if (t.owner != me || t.pop || (t.improvement && t.improvement != Road) ||
            t.disaster || info.danger[i] || info.crews.empty()) return;
        if (civ.money < (count < 3 ? 53 : 8)) return;
        bool city = false, growing = false;
        for (int j : neighbors(i)) {
            const auto& b = w.tiles[j];
            if (b.owner != me || !b.pop) continue;
            city = true;
            if (b.pop < capacity(b)) growing = true;
        }
        int priority = 0, work = NoWork;
        if (t.terrain == 1 && city) {
            work = Sawmill;
            priority = 84;
        } else if ((t.terrain == 2 || t.terrain == 3 || t.resource == 2 || t.resource == 4) &&
                   civ.ore < (aim == Space ? 50 : 15)) {
            work = Quarry;
            priority = civ.ore < 5 ? 83 : 49;
        } else if (growing && (t.terrain == 0 || t.terrain == 4 || t.resource == 1)) {
            work = Crops;
            priority = 58;
        } else if (city && !t.road() && info.roads < count*(aim == Wealth ? 2 : 1)) {
            work = Road;
            priority = aim == Wealth ? 67 : 46;
        }
        if (!priority) return;
        // Secure a productive tile before the first expansion drains the treasury.
        if (w.round == 1 && city && aim != Council) priority += 55;
        if (t.workers) offer(priority+8,Improve,i,work);
        else for (int origin : info.crews)
            offer(priority-distance(origin,i),MoveWorker,origin,i);
    }

    void diplomacy() {
        if (w.round >= 3) {
            if(campaign && w.cols>widths[0] && civ.tax!=2 && civ.money<100 && count>=3)
                offer(96,Taxes,2);
            int govt = aim == Culture ? 2 : aim == Domination ? 3 : 1;
            int faith = aim == Wealth || aim == Council ? 3 : aim == Culture ? 1 : 2;
            if (saving && civ.tax != 2 && (civ.money > 300 || aim == Space)) offer(62, Taxes, 2);
            if (civ.govt != govt) offer(71, Government, govt);
            if (civ.faith != faith) offer(66, Belief, faith);
        }
        for (int k = 0; k < w.players; ++k) {
            int side = (w.round+k) % w.players;
            if (w.ally(me, side)) continue;
            const Treaty& link = w.links[me][side];
            bool hostile = info.border[side] && (aim == Domination || link.opinion < 0);
            bool seekPeace = aim == Council || (saving && info.border[side] && !hostile);
            // One outstanding proposal per player. A human may take several
            // rounds to decide. Never alternate offers and overwrite it.
            if (!link.offer && (!hostile || aim == Council)) {
                if (!link.trade) offer(aim == Council ? 95 : 58, Trade, side);
                if (seekPeace && !link.peace && link.trade) offer(91, Peace, side);
            }
            if (aim == Council && civ.money > 90 && civ.favor < w.scaled(100) && !link.embargo &&
                (link.opinion < 30 || (link.peace && link.trade && civ.money > 200)))
                offer(55 - link.opinion / 5, Aid, side);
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
        const int goods[] = {0, 5, civ.ore < 8 ? 12 : 6, aim == Culture ? 14 : 5, 8};
        int value = goods[t.resource] + (t.terrain <= 2 ? 4 : 0);
        if (t.terrain == 4 && (aim == Wealth || me == 0)) value += 6;
        if (t.disaster) value -= 8;
        return value;
    }

    bool hold(int i) const {
        const auto& t = w.tiles[i];
        return t.pop || t.workers || t.improvement || t.resource || info.danger[i];
    }

    // Consider a strike only on a real sighting. The order check still
    // enforces route, terrain, treaties and the same movement costs as a player.
    void attack(int i, int j) {
        const auto& t = w.tiles[i];
        const auto& b = w.tiles[j];
        const bool reserve = hold(i);
        if (b.side() >= 0) {
            const Treaty& p = w.links[me][b.side()];
            if (p.peace) return;
            bool peaceful = aim != Domination && p.opinion >= 0;
            if (peaceful && (p.trade || aim == Council || saving)) return;
            if (p.opinion >= 0 && w.round < 13 - 3*w.difficulty) return;
            if (campaign && b.pop && b.army && distance(i,j)==1 &&
                t.army < b.army + b.pop + 10 + (b.has(Fort) ? 8 : 0)) {
                offer(105, t.pop ? Muster : Fortify, i);
                if (t.army < 9) offer(106, Rally, i);
            }
        }
        if (t.army <= int(reserve)) return;
        if (!b.army) {
            // Do not pay a general for an empty hex. Occupy a town in force,
            // but a single sentry is enough to claim an unguarded field.
            if (b.pop) offer(158+std::min(t.army,20),reserve ? AssaultReserve : Assault,i,j);
            else offer(b.workers ? 116 : b.improvement ? 101 : 84,AssaultOne,i,j);
            return;
        }
        const auto f = forecast(w, i, j, -1, reserve);
        int threshold = (aim == Domination ? 53 : 67) - (b.pop ? 8 : 0);
        if (f.odds < threshold || (t.pop && info.danger[i] > b.army + 2)) return;
        int value = f.odds + (b.pop ? 52 : aim == Domination ? 14 : -11);
        if (campaign && info.nearestRival(j) < info.nearestRival(i)) value += w.cols>widths[0]?50:22;
        else if (campaign && w.cols > widths[0] && !b.pop && !info.rivals.empty()) value -= 12;
        bool delegate = w.difficulty > 0 && civ.money >= 42 && (b.pop || (!saving && f.odds < 80));
        Action strike = delegate ? (reserve ? DelegateReserve : Delegate) : (reserve ? AssaultReserve : Assault);
        offer(value,strike,i,j);
    }

    void territory(int i) {
        const Tile& t = w.tiles[i];
        const int threat = info.danger[i];
        const bool influence = civ.money < 57 && aim != Culture && civ.culture >= 10;
        if (t.pop) city(i);
        else if (t.camp == me) {
            // Expeditions scout for free. Only pay to keep a promising
            // settlement site or a valuable deposit after seeing the area.
            if (count < target && info.nearestCity(i) >= 3 && !info.site)
                offer(103+landValue(i),influence ? InfluenceLand : BuyLand,i);
            else if (t.resource && !saving && (influence || civ.money >= 57))
                offer(42+landValue(i),influence ? InfluenceLand : BuyLand,i);
        }
        else if (count < target && info.nearestCity(i) >= 3) {
            offer(120 + landValue(i), Settle, i);
            // A blocked settlement can indicate a city just beyond the fog.
            // Pay the scouting cost before targeting anything in that area.
            if (civ.money >= 53 && civ.ore >= 5 && best.priority < 75)
                for (int k = 0; k < N; ++k) if (w.inside(k) && !info.seen[k] && distance(i,k) == 2) {
                    offer(75, Survey, i);
                    break;
                }
        }
        if (t.owner == me && threat >= t.army && (t.pop || (threat >= 3 && !saving))) {
            if (t.pop) offer(133, Rally, i);
            offer(t.pop ? 128 : 63, t.pop ? Muster : Fortify, i);
        }
        const bool reserve = hold(i);
        if (t.army > int(reserve)) {
            for (int j : info.contacts) {
                int d = distance(i,j);
                const auto& b = w.tiles[j];
                if (d > 1 && d <= moveRange(w,i,-1)*2 && (b.pop || b.camp >= 0 || !b.army)) attack(i,j);
            }
        }
        for (int j : neighbors(i)) {
            if (!info.seen[j]) continue;
            const Tile& b = w.tiles[j];
            if (b.terrain == 6 || w.ally(me,b.side())) continue;
            if (b.openLand()) {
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
                    if (t.army < 2 && !t.pop && civ.money >= 26) offer(value-20, Fortify, i);
                } else if (!saving && (b.resource || info.nearestCity(j) == 1 || aim == Domination))
                    offer(22 + landValue(j), Claim, i, j);
                continue;
            }
            attack(i,j);
        }
    }

    // On larger maps send an expedition towards the central resource belt.
    // Route backwards from the objective, treating unexplored land as
    // passable. Replan after each order as scouts uncover the real terrain.
    void expedition(const std::array<bool,N>& moved) {
        if (w.cols == widths[0] || count < 2 || best.priority >= 94) return;
        const bool pursue = campaign && !info.contacts.empty();
        const int middle = (w.rows/2)*Cols+w.cols/2;
        std::array<bool,N> visited{};
        std::array<int,N> queue;
        int tail = 0;
        auto enqueue = [&](int i) {
            if (!visited[i] && (!(w.tiles[i].seen & (1<<me)) || w.tiles[i].terrain != 6)) {
                visited[i] = true;
                queue[tail++] = i;
            }
        };
        if (pursue) {
            for (int i : info.rivals.empty() ? info.contacts : info.rivals) enqueue(i);
        } else {
            bool arrived=false;
            for (int i : info.own) if (distance(middle,i) <= 1) arrived=true;
            if(arrived){
                if(!campaign)return;
                // Keep exploring after contact is lost. Pick a distant
                // uncharted region, never inspect hidden owners or armies.
                int goal=-1,furthest=0;
                for(int i=0;i<N;++i)if(w.inside(i)&&!(w.tiles[i].seen&(1<<me))){
                    int d=distance(i,w.home(me));
                    if(d>furthest){goal=i;furthest=d;}
                }
                if(goal<0)return;
                enqueue(goal);
            }else{
                enqueue(middle);
                for (int j : neighbors(middle)) enqueue(j);
            }
        }
        for (int head=0;head<tail;++head) {
            const int j = queue[head];
            for (int i : neighbors(j)) {
                if (visited[i] || !w.inside(i)) continue;
                const auto& t = w.tiles[i];
                if (info.seen[i] && t.side() == me) {
                    if (!info.seen[j] || !w.tiles[j].openLand() || info.danger[i]) continue;
                    if (t.army >= 2) offer(90,hold(i) ? MarchReserve : March,i,j);
                    else {
                        for (int origin : info.own) {
                            if (moved[origin] || info.danger[origin] || w.tiles[origin].army < 3) continue;
                            int bonus = troops(w.tiles[origin],Scout) ? 3 : 0;
                            offer(88+bonus,hold(origin) ? MarchReserve : March,origin,i);
                        }
                        offer(86,t.pop ? Muster : Fortify,i);
                    }
                    if (best.priority >= 86) return;
                } else if (info.seen[i] && t.side() >= 0) {
                    if (pursue && !w.ally(me,t.side()) && !w.links[me][t.side()].peace) enqueue(i);
                } else enqueue(i);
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
        for (int i : info.own) if (info.danger[i] && w.tiles[i].army < 24) {
            next[i] = i;
            queue[tail++] = i;
        }
        for (int n=0;n<tail;++n) {
            const int i = queue[n];
            for (int j : neighbors(i)) if (next[j] < 0 && info.seen[j] && w.tiles[j].side() == me) {
                next[j] = i;
                queue[tail++] = j;
            }
            const auto& t = w.tiles[i];
            if (info.danger[i] || t.army < 8) continue;
            const int priority = 100+std::min(30,t.army+troops(t,Gun));
            if (priority <= best.priority) continue;
            int dest = i;
            int budget = 2*moveRange(w,i,-1);
            while (next[dest] != dest) {
                budget -= roadLink(w,dest,next[dest]) ? 1 : 2;
                if (budget < 0) break;
                dest = next[dest];
            }
            if (next[dest] != dest && t.army < w.tiles[dest].army/2) continue;
            offer(priority,hold(i) ? MarchReserve : March,i,dest);
        }
    }

    // Concentrate reserves just behind the threatened frontier. Also move
    // troops out to new territory, so cities can keep growing in peacetime.
    void march(int dest, const std::array<bool,N>& moved) {
        const Tile& t = w.tiles[dest];
        const int threat = info.danger[dest];
        int priority = 0;
        if (threat && (t.army < threat || (aim == Domination && t.army < threat + 6)))
            priority = t.pop ? 123 : aim == Domination ? 96 : 75;
        if (campaign && !info.rivals.empty()) {
            int dist = info.nearestRival(dest);
            if (dist == 1 && t.army < 22) priority = 114;
            if (!priority && !threat && t.army < 4) {
                for (int j : neighbors(dest)) {
                    if (info.seen[j] && w.tiles[j].openLand() &&
                        info.nearestRival(j) < dist) priority = 65 - dist;
                }
            }
        }
        if (!priority && !saving && t.army < 2 && count < target && !info.site) {
            for (int j : neighbors(dest)) {
                if (!info.seen[j] || !w.tiles[j].openLand()) continue;
                priority = std::max(priority, 34 + 10 * std::min(3, info.nearestCity(j)) + landValue(j));
            }
        }
        if (!priority) return;
        for (int i : info.own) {
            const Tile& origin = w.tiles[i];
            if (i == dest || moved[i] || origin.army < 3 || info.danger[i]) continue;
            offer(priority + std::min(origin.army,12), hold(i) ? MarchReserve : March, i, dest);
        }
    }
};
}

void computer(World& w) {
    if (w.winner >= 0 || !towns(w,w.active)) return;
    const Ending aim = Ending(std::clamp(w.civ[w.active].focus,0,5));
    research(w, aim);
    std::array<bool,N> moved{};
    int conversions = 0;
    const int budget = std::max(1, w.ap - (w.difficulty == 0 ? 2 : 0));
    for (int step = 0; step < budget && w.ap > 0 && w.winner < 0; ++step) {
        Intel info(w);
        Planner plan(w, info, aim, conversions);
        for (int i : info.own) plan.territory(i);
        plan.diplomacy();
        plan.connectCities();
        for (int i : info.own) plan.develop(i);
        for (int i : info.own) plan.march(i, moved);
        plan.reinforce();
        plan.expedition(moved);
        const auto& pick = plan.best;
        if (pick.i < 0 || !act(w, pick.kind, pick.i, pick.j).empty()) break;
        if (baseOrder(pick.kind) == March) moved[pick.j] = true;
        if (pick.kind == Convert) ++conversions;
    }
    if (w.winner < 0) build(w, Intel(w), aim);
}
}
