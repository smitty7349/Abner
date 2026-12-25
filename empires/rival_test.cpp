#include "world.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>

using namespace empire;

namespace {
void orders() {
    World w;
    start(w, 921, 0, 4, 1, false, 1);
    // One order and a decisive advantage. The rival should take an
    // identified city but never strike the same target through a truce.
    int a = starts[0], b = a+1;
    w.round = 25;
    w.ap = 1;
    w.civ[0].focus = Domination;
    w.tiles[a].army = 39;
    Tile& city = w.tiles[b];
    city.terrain = 0;
    city.owner = 1;
    city.pop = 2;
    city.army = 1;
    city.seen = 0;
    assert(!visible(w,0,b));

    auto hidden = w;
    auto other = w;
    other.tiles[b].army = 80;
    other.civ[1].money = 500;
    computer(hidden);
    computer(other);
    assert(hidden.tiles[b].owner == 1 && hidden.tiles[b].army == 1);
    assert(other.tiles[b].owner == 1 && other.tiles[b].army == 80);
    assert(hidden.log[0] == other.log[0] && hidden.rng == other.rng);
    assert(hidden.ap == other.ap && hidden.civ[0].money == other.civ[0].money);
    for (int i=0;i<N;++i) if (i != b) {
        assert(hidden.tiles[i].owner == other.tiles[i].owner);
        assert(hidden.tiles[i].army == other.tiles[i].army);
        assert(hidden.tiles[i].project == other.tiles[i].project);
    }

    w.links[0][1].intel = 2;
    assert(visible(w,0,b));
    auto opening = w;
    opening.round = 3;
    computer(opening);
    assert(opening.tiles[b].owner == 1 && opening.tiles[b].army == 1);
    auto peace = w;
    peace.links[0][1].peace = peace.links[1][0].peace = 5;
    computer(peace);
    assert(peace.tiles[b].owner == 1 && peace.tiles[b].army == 1);
    auto ally = w;
    ally.teams = true;
    computer(ally);
    assert(ally.tiles[b].owner == 1 && ally.tiles[b].army == 1);
    computer(w);
    assert(w.active == 0 && w.round == 25 && !w.ap);
    assert(w.civ[0].money == 115-12); // paid for a general
    assert(w.tiles[a].army < 39 && (w.tiles[b].owner == 0 || w.tiles[b].damage));

    start(w, 75, 2, 3, 1, false, 1);
    w.active = 1;
    w.links[1][2].trade = w.links[2][1].trade = 4;
    w.ap = 1;
    w.civ[1].focus = Council;
    computer(w);
    assert(w.links[1][0].offer == 1 && !w.links[1][0].trade);
    assert(w.tiles[starts[1]].project != Idle);
    assert(w.tiles[starts[0]].project == Idle);
    assert(w.tiles[starts[2]].project == Idle);
}

void recruitment() {
    // Compare otherwise identical orders against identified formations.
    // A loss of contact, a truce or an ally must not provide a counter pick.
    World w;
    start(w, 35, 1, 4, 1, false, 1, 2);
    int a = w.home(0), b = a+1;
    w.civ[0].focus = Science;
    w.civ[0].tech = (1 << (Engines+1))-1;
    w.ap = 0; // production is free
    Tile& city = w.tiles[a];
    for (int p=Farm; p<=Grid; ++p) city.built |= 1<<p;
    city.army = 2;
    city.specialists = {};
    Tile& threat = w.tiles[b];
    threat.owner = 1;
    threat.terrain = 0;
    threat.army = 8;
    auto trainingOrder = [&](int hostile) {
        threat.specialists = {};
        if (hostile != Infantry) threat.specialists[hostile-1] = threat.army;
        auto state = w;
        computer(state);
        return state.tiles[a].project;
    };
    assert(trainingOrder(Infantry) == Rangers);
    assert(trainingOrder(Gun) == Scouts);
    assert(trainingOrder(Tank) == Guns);
    assert(trainingOrder(Ranger) == Tanks);
    w.civ[0].tech &= ~(1 << Engines);
    assert(trainingOrder(Ranger) == Scouts);
    for (bool camping : {false,true}) {
        threat.owner = camping ? -1 : 1;
        threat.camp = camping ? 1 : -1;
        assert(trainingOrder(Tank) == Guns);
        threat.seen = 0;
        assert(trainingOrder(Tank) == trainingOrder(Infantry));
        threat.seen = 0x11;
        w.links[0][1].peace = 3;
        assert(trainingOrder(Tank) == trainingOrder(Infantry));
        w.links[0][1].peace = 0;
        w.teams = true;
        assert(trainingOrder(Tank) == trainingOrder(Infantry));
        w.teams = false;
    }
}

void labor() {
    World w;
    start(w, 2103, 2, 3, 1, false, 1, 1);
    w.civ[0].focus = Science;
    const int home = w.home(0), forest = home+1;
    w.tiles[forest].terrain = 1;
    for (int i:nearTiles(home)) if (i != forest) w.tiles[i].improvement = Road;
    w.ap = 1;
    computer(w);
    assert(w.tiles[home].workers == 0 && w.tiles[forest].workers == 1);
    int money = w.civ[0].money, works = output(w,home).work;
    w.ap = 1;
    computer(w);
    assert(w.tiles[forest].improvement == Sawmill);
    assert(w.civ[0].money == money-8 && output(w,home).work == works+2);
}

void openBorders() {
    World w;
    start(w, 148, 0, 2, 1, false, 1);
    const int home = w.home(0), edge = home+1, town = home+2;
    w.round = 24;
    w.ap = 1;
    w.civ[0].focus = Domination;
    for (int i : nearTiles(home)) w.tiles[i].army = 0;
    w.tiles[home].army = 1;
    w.tiles[home].specialists = {};
    w.tiles[edge].army = 1;
    w.tiles[edge].resource = 0;
    auto& b = w.tiles[town];
    b.terrain = 0;
    b.pop = 3;
    b.owner = 1;
    b.army = 0;
    b.workers = 1;
    b.seen = 0x11;
    const int funds = w.civ[0].money;
    // A lone border soldier can walk into an exposed rival city without a
    // general. The lone guard at home should stay even though it is in range.
    auto raid = w;
    computer(raid);
    assert(!raid.ap && raid.tiles[home].army == 1 && !raid.tiles[edge].army);
    assert(raid.tiles[town].owner == 0 && raid.tiles[town].army == 1);
    assert(raid.tiles[town].workers == 1 && raid.civ[0].money == funds);
    auto hidden = w;
    hidden.tiles[town].seen = 0;
    computer(hidden);
    assert(hidden.tiles[town].owner == 1);
    auto truce = w;
    truce.links[0][1].peace = truce.links[1][0].peace = 2;
    computer(truce);
    assert(truce.tiles[town].owner == 1);
    // From farther back, keep a city guard and use the same path check as
    // the player. A coastal gap without a land route blocks the advance.
    w.tiles[home].army = 10;
    w.tiles[edge].army = 0;
    auto blocked = w;
    for (int i : nearTiles(town)) {
        blocked.tiles[i] = Tile{};
        blocked.tiles[i].terrain = 6;
        blocked.tiles[i].seen = 0x11;
    }
    computer(blocked);
    assert(blocked.tiles[town].owner == 1);
    computer(w);
    assert(w.tiles[home].army == 1 && w.tiles[town].owner == 0 && w.tiles[town].army == 9);
}

void roads() {
    World w;
    start(w, 51, 0, 2, 1, false, 1);
    const int home = w.home(0), town = home+3;
    w.ap = 1;
    w.civ[0].focus = Wealth;
    for (int i : nearTiles(home)) w.tiles[i].improvement = Crops;
    for (int i=home+1; i<=town; ++i) {
        auto& t = w.tiles[i];
        t.terrain = 0;
        t.owner = 0;
        t.seen = 0x11;
        t.army = 5;
    }
    w.tiles[town].pop = 3;
    w.tiles[town-1].improvement = Crops;
    const int money = w.civ[0].money;
    computer(w);
    assert(!w.ap && w.civ[0].money == money-16);
    for (int i=home; i<town; ++i) assert(roadLink(w,i,i+1));
    assert(w.tiles[town-1].improvement == Crops);
}

void frontier() {
    World w;
    start(w, 148, 0, 2, 1, false, 1);
    const int home = w.home(0), edge = home+1, border = home+2;
    w.round = 24;
    w.ap = 1;
    w.civ[0].focus = Domination;
    // Only one visible frontier resource. A low treasury favors influence
    // over a paid march. Peace, allies and fog must protect rival camps.
    for (auto& t : w.tiles) if (t.owner != 0) t.seen = 0;
    auto& b = w.tiles[border];
    b.terrain = 0;
    b.resource = 4;
    b.seen = 0x11;
    w.tiles[edge].army = 35;
    w.civ[0].culture = 10;
    w.civ[0].money = 0;
    auto influence = w;
    computer(influence);
    assert(influence.tiles[border].owner == 0 && !influence.tiles[border].army);
    assert(!influence.civ[0].culture && !influence.civ[0].money);
    b.camp = 1;
    b.army = 1;
    w.tiles[home].army = 5;
    w.tiles[home].specialists = {};
    auto peace = w;
    peace.links[0][1].peace = 3;
    computer(peace);
    assert(peace.tiles[border].camp == 1 && peace.tiles[edge].army == 35);
    auto blind = w;
    blind.tiles[border].seen = 0;
    computer(blind);
    assert(blind.tiles[border].camp == 1 && blind.tiles[edge].army == 35);
    computer(w);
    assert(!w.ap && w.tiles[edge].army < 35 && w.civ[0].culture == 10);
    assert(w.links[0][1].opinion < 0);
}

void expedition() {
    World w;
    start(w, 35, 0, 2, 1, false, 1, 1);
    const int middle = (w.rows/2)*Cols + w.cols/2;
    const int dest = middle-1;
    for (auto& t : w.tiles) if (t.owner != 0) t.seen = 0;
    for (int i = middle-4; i <= dest; ++i) {
        auto& t = w.tiles[i];
        t = Tile{};
        t.owner = i == dest ? -1 : 0;
        t.seen = 0x11;
    }
    w.tiles[middle-4].pop = 3;
    w.tiles[middle-4].army = 5;
    w.tiles[dest-1].army = 5;
    w.round = 12; // A second town and a central expedition after the opening.
    w.civ[0].focus = Science;
    w.civ[0].money = 0;
    w.ap = 1;
    const int before = land(w,0);
    computer(w);
    const auto& camp = w.tiles[dest];
    assert(!w.ap && camp.camp == 0 && camp.owner == -1 && camp.army == 5);
    assert(land(w,0) == before && !w.civ[0].money);
    // The expedition can later purchase the site for a new settlement.
    w.civ[0].money = 60;
    w.ap = 1;
    computer(w);
    assert(camp.owner == 0 && camp.camp == -1 && camp.army == 5);
    assert(land(w,0) == before+1 && w.civ[0].money == 48);
}

void reinforcements() {
    // A threatened frontline is farther than one march. Mobilize the
    // reserve through friendly territory without skipping the range check.
    World w;
    start(w, 198, 0, 2, 1, false, 1, 2);
    const int home = w.home(0);
    w.civ[0].focus = Domination;
    w.ap = 1;
    w.round = 24;
    for (int i=home+1;i<=home+9;++i) {
        auto& t = w.tiles[i];
        t.terrain = 0;
        t.owner = i == home+9 ? 1 : 0;
        t.army = t.owner ? 6 : 1;
        t.seen = 0x11;
    }
    w.tiles[home+3].pop = 2;
    w.tiles[home].army = 30;
    w.tiles[home].specialists = {2,2,0,8};
    auto paved = w;
    for (int i=home+1; i<=home+8; ++i) if (!paved.tiles[i].pop) paved.tiles[i].improvement = Road;
    computer(paved);
    assert(!paved.ap && paved.tiles[home].army == 1);
    assert(paved.tiles[home+8].army == 30 && troops(paved.tiles[home+8],Gun) == 8);
    computer(w);
    assert(w.tiles[home].army == 1);
    assert(w.tiles[home+4].army == 30 && troops(w.tiles[home+4],Gun) == 8);
    assert(!w.ap && w.tiles[home+8].army == 1);
}

void campaigns(int size, int samples) {
    // Each size covers 3 climates x 4 lineups x 3 difficulties x 4 seeds.
    // Giving the first seat to computer() simulates its turn through the same
    // public orders. It still receives offers as the designated human seat.
    std::array<int,Legacy+1> endings{};
    std::array<int,Units> trained{};
    int developed = 0, contacted = 0;
    int shortest=Limit, longest=0, sum=0;
    for (int k=0;k<samples;++k) {
        World w;
        const int lineup = (k/3)%4;
        start(w,11377+k*31,k%3,std::min(4,2+lineup),1,lineup==3,(k/12)%3,size);
        std::array<bool,Units> queued{};
        bool improved = false, contact = false;
        for (int turns=0; w.winner < 0 && turns < Limit*w.players; ++turns) {
            int s = w.active, round = w.round, ap = w.ap;
            assert(towns(w,s)>0);
            int allyLand = w.teams ? land(w,s^1) : 0;
            computer(w);
            assert(w.active == s && w.round == round && w.ap >= 0 && w.ap <= ap);
            if (w.teams) assert(land(w,s^1) == allyLand);
            const auto& civ = w.civ[s];
            assert(civ.money >= 0 && civ.ore >= 0 && civ.culture >= 0);
            for (int i=0;i<N;++i) {
                const auto& t = w.tiles[i];
                assert(t.owner >= -1 && t.owner < w.players);
                assert(t.camp >= -1 && t.camp < w.players);
                if (t.camp >= 0) assert(t.owner == -1 && t.army && !t.pop && t.terrain != 6);
                assert(t.army >= 0 && t.army <= 99);
                assert(t.workers >= 0 && t.workers <= 6);
                assert(troops(t,Infantry) >= 0);
                if(t.ready>=0)assert(t.pop&&troops(t,t.ready)>0);
                for (int n:t.specialists) assert(n >= 0);
                assert(t.project >= Idle && t.project < Projects);
                assert(t.loyalty >= 0 && t.loyalty <= 100);
                if (!contact && visible(w,s,i) && t.side() >= 0 && !w.ally(s,t.side())) contact = true;
                if (t.improvement != NoWork) improved = true;
                if (t.project) {
                    int unit = trainedKind(t.project);
                    if (unit >= 0) queued[unit] = true;
                }
            }
            advance(w);
        }
        assert(w.winner >= 0 && w.winner < w.players && towns(w,w.winner));
        assert(w.ending >= Domination && w.ending <= Legacy && goal(w,w.winner,w.ending)>=100);
        ++endings[w.ending];
        if(!improved)std::cerr<<"No worker project on map size "<<size<<", seed "<<w.seed<<", round "<<w.round<<std::endl;
        developed += improved;
        contacted += contact;
        for (int u=0; u<Units; ++u) trained[u] += queued[u];
        shortest = std::min(shortest,w.round);
        longest = std::max(longest,w.round);
        sum += w.round;
    }
    std::cout << samples << " " << sizes[size] << " AI campaigns, " << shortest << " to " << longest
              << " rounds, average " << double(sum)/samples << ".\n";
    std::cout << "Campaigns spotting opponents " << contacted << ", improving tiles " << developed << ", queuing";
    for (int u=0; u<Units; ++u) std::cout << " " << unitNames[u] << " " << trained[u];
    std::cout << "\n";
    assert(developed == samples);
    // On larger worlds rivals should usually meet before the economic race ends.
    assert(contacted*4 >= samples*3);
    for (int n:trained) assert(n > 0);
    for (int end=0; end<=Legacy; ++end) {
        std::cout << wins[end] << " " << endings[end] << "\n";
        if (!size && end != Legacy) assert(endings[end] > 0);
    }
}
}

int main() {
    orders();
    recruitment();
    labor();
    openBorders();
    frontier();
    expedition();
    roads();
    reinforcements();
    campaigns(0,144);
    campaigns(1,144);
    campaigns(2,144);
}
