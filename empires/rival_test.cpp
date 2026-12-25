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
    threat.seen = 0;
    assert(trainingOrder(Tank) == trainingOrder(Infantry));
    threat.seen = 0x11;
    w.links[0][1].peace = 3;
    assert(trainingOrder(Tank) == trainingOrder(Infantry));
    w.links[0][1].peace = 0;
    w.teams = true;
    assert(trainingOrder(Tank) == trainingOrder(Infantry));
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
                assert(t.army >= 0 && t.army <= 99);
                assert(t.workers >= 0 && t.workers <= 6);
                assert(troops(t,Infantry) >= 0);
                if(t.ready>=0)assert(t.pop&&troops(t,t.ready)>0);
                for (int n:t.specialists) assert(n >= 0);
                assert(t.project >= Idle && t.project < Projects);
                assert(t.loyalty >= 0 && t.loyalty <= 100);
                if (!contact && t.owner >= 0 && !w.ally(s,t.owner) && visible(w,s,i)) contact = true;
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
    reinforcements();
    campaigns(0,144);
    campaigns(1,144);
    campaigns(2,144);
}
