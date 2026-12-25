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

void campaigns() {
    // Exercise 3 climates x 4 lineups x 3 difficulties x 4 independent seeds.
    // Giving the first seat to computer() simulates its turn through the same
    // public orders. It still receives offers as the designated human seat.
    constexpr int samples=144;
    std::array<int,Legacy+1> endings{};
    int shortest=Limit, longest=0, sum=0;
    for (int k=0;k<samples;++k) {
        World w;
        const int lineup = (k/3)%4;
        start(w,11377+k*31,k%3,std::min(4,2+lineup),1,lineup==3,(k/12)%3);
        for (int turns=0; w.winner < 0 && turns < Limit*w.players; ++turns) {
            int s = w.active, round = w.round, ap = w.ap;
            assert(towns(w,s)>0);
            int allyLand = w.teams ? land(w,s^1) : 0;
            computer(w);
            assert(w.active == s && w.round == round && w.ap >= 0 && w.ap <= ap);
            if (w.teams) assert(land(w,s^1) == allyLand);
            const auto& civ = w.civ[s];
            assert(civ.money >= 0 && civ.ore >= 0 && civ.culture >= 0);
            for (auto& t : w.tiles) {
                assert(t.owner >= -1 && t.owner < w.players);
                assert(t.army >= 0 && t.army <= 99);
                assert(t.project >= Idle && t.project < Projects);
                assert(t.loyalty >= 0 && t.loyalty <= 100);
            }
            advance(w);
        }
        assert(w.winner >= 0 && w.winner < w.players && towns(w,w.winner));
        assert(w.ending >= Domination && w.ending <= Legacy && goal(w,w.winner,w.ending)>=100);
        ++endings[w.ending];
        shortest = std::min(shortest,w.round);
        longest = std::max(longest,w.round);
        sum += w.round;
    }
    std::cout << samples << " AI campaigns, " << shortest << " to " << longest
              << " rounds, average " << double(sum)/samples << ".\n";
    for (int end=0; end<=Legacy; ++end) {
        std::cout << wins[end] << " " << endings[end] << "\n";
        if (end != Legacy) assert(endings[end] > 0);
    }
}
}

int main() {
    orders();
    campaigns();
}
