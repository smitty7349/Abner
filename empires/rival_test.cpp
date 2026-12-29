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
    // No civic orders and a decisive advantage. The rival should take an
    // identified city but never strike the same target through a truce.
    int a = starts[0], b = a+1;
    w.round = 25;
    w.ap = 0;
    w.civ[0].focus = Domination;
    w.civ[0].officers = true;
    w.civ[0].tech = (1<<Writing)|(1<<Tools)|(1<<Steel);
    const int strikeSize = armyLimit(w,0);
    w.tiles[a].army = strikeSize;
    w.tiles[a].workers = 0; // Isolate the cost of hiring a general.
    Tile& city = w.tiles[b];
    city.terrain = 0;
    city.owner = 1;
    city.pop = 2;
    city.army = 1;
    // Isolate the initial sighting from any new discovery through expansion.
    for (auto& t : w.tiles) if (t.owner != 0) t.seen = 0;
    assert(!visible(w,0,b));

    auto hidden = w;
    auto other = w;
    other.tiles[b].army = armyLimit(other,1);
    other.civ[1].money = 500;
    computer(hidden);
    computer(other);
    assert(hidden.tiles[b].owner == 1 && hidden.tiles[b].army == 1);
    assert(other.tiles[b].owner == 1 && other.tiles[b].army == armyLimit(other,1));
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
    Threat attack{};
    auto rivalTarget = w; // The human seat is not the target.
    rivalTarget.first = 2;
    assert(!computerUntilAttack(rivalTarget,attack));
    assert(rivalTarget.tiles[a].army < strikeSize);
    auto independent = w;
    independent.first = independent.players-1;
    independent.tiles[b].owner = -1;
    independent.tiles[b].pop = 0;
    independent.tiles[b].seen = 0x11;
    assert(!computerUntilAttack(independent,attack));
    assert(independent.tiles[a].army < strikeSize); // A neutral guard never prompts a human.
    auto warned = w;
    warned.first = 1; // Solo player in the second seat.
    auto hotseat = warned;
    hotseat.humans = 2;
    assert(!computerUntilAttack(hotseat,attack));
    assert(computerUntilAttack(warned,attack));
    assert(attack.action == DelegateReserve && attack.from == a && attack.to == b && attack.kind == -1);
    assert(warned.rng == w.rng && warned.civ[0].money == w.civ[0].money);
    assert(warned.tiles[b].owner == 1 && warned.tiles[a].army == strikeSize);
    assert(act(warned,attack.action,attack.from,attack.to,attack.kind).empty());
    assert(!computerUntilAttack(warned,attack,true));
    computer(w);
    assert(warned.rng == w.rng && warned.civ[0].money == w.civ[0].money);
    assert(warned.tiles[b].owner == w.tiles[b].owner && warned.tiles[a].army == w.tiles[a].army);
    assert(w.active == 0 && w.round == 25 && !w.ap);
    assert(w.civ[0].money == 115-12); // paid for a general
    assert(w.tiles[a].army < strikeSize && (w.tiles[b].owner == 0 || w.tiles[b].damage));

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
    start(w,77,2,2,1,false,1);
    w.active=1;w.ap=1;w.civ[1].focus=Council;
    computer(w);
    assert(w.links[1][0].offer==3&&!w.links[0][1].open);
}

void recruitment() {
    // Compare otherwise identical orders against identified formations.
    // A loss of contact, a truce or an ally must not provide a counter pick.
    World w;
    start(w, 35, 1, 4, 1, false, 1, 2);
    int a = w.home(0), b = a+1;
    w.civ[0].focus = Science;
    w.civ[0].tech = (1 << (Engines+1))-1;
    w.civ[0].officers = true;
    w.ap = 0; // production is free
    Tile& city = w.tiles[a];
    for (int p=Farm; p<=Grid; ++p) city.built |= buildingBit(p);
    city.army = 2;
    city.specialists = {};
    city.moved[Infantry] = city.army; // Hold the sighting fixed while comparing production choices.
    Tile& threat = w.tiles[b];
    threat.owner = 1;
    threat.terrain = 0;
    threat.army = armyLimit(w,1);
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

void formations() {
    World w;
    start(w,17,0,2,1,false,1);
    const int home = w.home(0), town = home+3;
    w.ap = 0;
    w.civ[0].focus = Domination;
    for (auto& t : w.tiles) { t = {}; t.terrain = 6; }
    for (int i : {home,town,w.home(1)}) {
        auto& t = w.tiles[i];
        t.terrain = 0;
        t.owner = i == w.home(1) ? 1 : 0;
        t.pop = 3;
        t.army = 3;
    }
    // Writing unlocks a single academy for the whole nation.
    auto school = w;
    school.civ[0].tech = 1<<Writing;
    school.tiles[home].built=buildingBit(Barracks)|buildingBit(Garrison);
    computer(school);
    assert(school.tiles[home].project == WarCollege && school.tiles[town].project != WarCollege);
    school.tiles[home].works = workCost(school,WarCollege)-1;
    advance(school);
    assert(school.civ[0].officers && armyLimit(school,0) == 6);

    // A full city must clear room for a finished batch before the turn ends.
    auto& gate = w.tiles[home+1];
    gate.terrain = 0;
    gate.owner = 0;
    gate.army = 1;
    auto blocked = w;
    auto& city = blocked.tiles[home];
    city.project = Army;
    city.works = workCost(blocked,Army);
    // Both exits are open. The later highland post gives more cover and
    // sight than the forest that would win by iteration order alone.
    auto posts = blocked;
    posts.tiles[home+1].army = 0;
    posts.tiles[home-1] = posts.tiles[home+1];
    posts.tiles[home-1].terrain = 1;
    posts.tiles[home+1].terrain = 2;
    computer(posts);
    assert(!posts.tiles[home-1].army && posts.tiles[home+1].army == 2);
    computer(blocked);
    assert(city.army == 1 && city.project == Army && blocked.tiles[home+1].army == 3);
    advance(blocked);
    assert(city.army == 3 && city.project == Idle);

    auto steel = w;
    steel.civ[0].tech = (1<<Tools)|(1<<Steel);
    auto& post = steel.tiles[home];
    post.army = 1;
    post.project = Army;
    post.works = workCost(steel,Army);
    assert(recruit(steel,0) == armyLimit(steel,0));
    computer(steel);
    assert(!post.army && steel.tiles[home+1].army == 2);
    advance(steel);
    assert(post.army == 3 && post.project == Idle);

    // A threatened outpost cannot buy soldiers. With no spare troops and
    // too little money for a city muster, both guards have to hold.
    auto isolated = w;
    isolated.ap = 1;
    isolated.civ[0].money = 20;
    isolated.tiles[home].army = 1;
    isolated.tiles[town].owner = 1;
    isolated.tiles[home+2] = isolated.tiles[town];
    isolated.tiles[home+2].pop = 0;
    isolated.tiles[home+2].seen = 0x11;
    computer(isolated);
    assert(isolated.tiles[home].army == 1 && isolated.tiles[home+1].army == 1);

    // An escorted town retains a guard, but an assembled field force
    // attacks at full strength and can benefit from its general.
    w.first = 1;
    w.round = 25;
    w.civ[0].officers = true;
    w.civ[0].tech = (1<<Writing)|(1<<Tools)|(1<<Steel)|(1<<Engines);
    gate.army = armyLimit(w,0);
    auto& target = w.tiles[home+2];
    target.terrain = 0;
    target.owner = 1;
    target.army = 1;
    target.seen = 0x11;
    Threat strike{};
    assert(hasGeneral(w,gate) && computerUntilAttack(w,strike));
    assert(strike.from == home+1 && strike.to == home+2);
    assert(sentCount(gate,strike.kind,strike.action) == 12);
}

void truce() {
    World w;
    start(w,75,0,2,1,false,1);
    w.first = 1;
    w.civ[0].focus = Council;
    w.civ[0].money = 0;
    w.ap = 1;
    auto& link = w.links[0][1];
    link.war = true;
    link.warStart = 5;
    link.opinion = -40;
    w.links[1][0] = link;
    w.round = link.warStart + truceDelay - 1;
    auto early = w;
    computer(early);
    assert(!early.links[0][1].offer);
    ++w.round;
    auto ai = w;
    computer(w);
    assert(link.war && link.offer == 2 && !link.peace); // Human must accept.
    ai.first = 0;
    ai.round = link.warStart + warFatigue;
    computer(ai);
    assert(!ai.links[0][1].war && ai.links[0][1].peace == 8);
}

void independentMoves() {
    // Six mutually isolated fronts plus a worker. Each guard may take its
    // target once, even when the player has no civic orders. A seventh
    // front has only a tired unit and must stay put.
    for (int difficulty=0;difficulty<3;++difficulty) for (int ap : {0,1}) {
        World w;
        start(w, 17, 0, 2, 1, false, difficulty);
        w.round = 25;
        w.ap = ap;
        w.civ[0].focus = Domination;
        w.civ[0].ore = 0;
        for (auto& t : w.tiles) { t = {}; t.terrain = 6; }
        auto landTile = [&](int i, int owner) -> Tile& {
            auto& t = w.tiles[i];
            t.terrain = 0;
            t.owner = owner;
            t.seen = 0x11;
            return t;
        };
        const int home = w.home(0);
        auto& city = landTile(home,0);
        city.pop = 3;
        city.damage = ap;
        landTile(home-2,0).workers = 1;
        landTile(home-1,-1);
        landTile(home+1,0).terrain = 1;
        landTile(w.home(1),1).pop = 3;
        auto front = [](int n) { return (6 + 2*(n/6))*Cols + 3*(n%6); };
        for (int n=0;n<7;++n) {
            int i = front(n);
            auto& garrison = landTile(i,0);
            garrison.army = n==6 ? 1 : 2;
            garrison.moved[Infantry] = 1;
            landTile(i+1,1);
        }
        // Pausing on several incoming orders must leave enough time to
        // finish the civilian work, without granting any extra actions.
        auto paused = w;
        paused.first = 1;
        Threat attack{};
        int alerts = 0;
        while (computerUntilAttack(paused,attack,alerts > 0)) {
            ++alerts;
            assert(alerts <= 6 && attack.action == AssaultOne);
            assert(paused.tiles[attack.to].owner == 1);
            auto error = act(paused,attack.action,attack.from,attack.to,attack.kind);
            assert(error.empty());
        }
        assert(alerts == 6);
        computer(w);
        assert(paused.ap == w.ap && paused.civ[0].money == w.civ[0].money && paused.rng == w.rng);
        assert(paused.tiles[home].project == city.project && paused.tiles[home+1].improvement == Sawmill);
        assert(w.active == 0 && !w.ap && !city.damage && !w.tiles[home-2].workers);
        assert(w.tiles[home-1].openLand());
        const auto& forest = w.tiles[home+1];
        assert(forest.workers == 1 && !deployable(forest,Worker));
        assert(forest.improvement == Sawmill);
        for (int n=0;n<7;++n) {
            int i = front(n);
            assert(w.tiles[i].army == 1 && !deployable(w.tiles[i]));
            auto& target = w.tiles[i+1];
            assert(target.owner == (n==6 ? 1 : 0));
            assert(target.army == (n==6 ? 0 : 1) && !deployable(target));
        }
    }
}

void labor() {
    World w;
    start(w, 2103, 2, 3, 1, false, 1, 1);
    w.civ[0].focus = Science;
    const int home = w.home(0);
    for (int i:w.nearTiles(home)) w.tiles[i].terrain = 1;
    w.ap = 0;
    auto saving = w;
    saving.civ[0].money = 53;
    const int works = output(w,home).work;
    computer(saving);
    assert(saving.civ[0].money == 45 && output(saving,home).work == works+2);
    int money = w.civ[0].money;
    computer(w);
    assert(!w.ap && deployable(w.tiles[home],Worker) == 2 && !buildsLeft(w.tiles[home]));
    assert(w.civ[0].money == money-48 && output(w,home).work == works+12);
    computer(w);
    assert(w.civ[0].money == money-48 && output(w,home).work == works+12);
}

void desertWorks() {
    World w;
    start(w,51,1,2,1,false,1);
    w.ap = 0;
    for (auto& t : w.tiles) { t = {}; t.terrain = 6; }
    for (int s=0;s<2;++s) {
        auto& seat = w.tiles[w.home(s)];
        seat.terrain = 0;
        seat.owner = s;
        seat.pop = 3;
    }
    const int home = w.home(0);
    w.tiles[home].workers = 1;
    auto& field = w.tiles[home+1];
    field.terrain = 3;
    field.owner = 0;
    field.district = home;
    w.civ[0].ore = 20;
    w.civ[0].money = 115;
    auto expect = [&](int resource,int existing,int wanted) {
        auto trial = w;
        auto& t = trial.tiles[home+1];
        t.resource = resource;
        t.improvement = existing;
        computer(trial);
        assert(t.improvement == wanted && t.road());
        assert(trial.civ[0].money == 115-8-(existing ? 0 : 8));
    };
    w.civ[0].focus = Wealth;
    expect(DuneGold,NoWork,Quarry);
    expect(DuneOasis,NoWork,Crops);
    w.civ[0].tech = 1<<Writing;
    expect(0,NoWork,TradingPost);
    w.civ[0].tech |= (1<<Tools)|(1<<Steel)|(1<<Electricity);
    expect(0,NoWork,TradingPost);
    w.civ[0].focus = Science;
    expect(0,NoWork,SolarFarm);
    expect(DuneGold,TradingPost,TradingPost);
    expect(DuneOasis,SolarFarm,SolarFarm);
    w.civ[0].ore = 1;
    expect(0,NoWork,Quarry);
}

void fisheries() {
    World w;
    start(w,51,0,2,1,false,1);
    w.ap = 0;
    w.civ[0].focus = Science;
    for (auto& t : w.tiles) { t = {}; t.terrain = 6; }
    const int home = w.home(0);
    for (int s = 0; s < 2; ++s) {
        auto& city = w.tiles[w.home(s)];
        city.terrain = 4;
        city.owner = s;
        city.pop = 3;
    }
    auto& city = w.tiles[home];
    city.army = 3;
    city.workers = city.settlers = 1;
    for (int i : {home-1,home+1}) {
        w.tiles[i].owner = 0;
        w.tiles[i].district = home;
    }
    const int before = output(w,home).food;
    auto saving = w;
    saving.civ[0].money = 52;
    computer(saving);
    assert(saving.civ[0].money == 52 && output(saving,home).food == before);
    w.civ[0].money = 61;
    computer(w);
    assert(!w.ap && w.civ[0].money == 53 && output(w,home).food == before+2);
    assert(!city.has(Harbor) && buildsLeft(city) == 2 && deployable(city,Worker) == 1);
    assert(city.army == 3 && city.settlers == 1);
    int sites = 0;
    for (int i : w.nearTiles(home)) {
        const auto& water = w.tiles[i];
        assert(!water.army && !water.workers && !water.settlers && !water.pop);
        if (water.improvement == Fishery) { assert(water.owner == 0); ++sites; }
    }
    assert(sites == 1);
}

void settlement() {
    World w;
    start(w, 51, 0, 2, 1, false, 1);
    w.civ[0].focus = Science;
    w.civ[0].money = 12;
    w.civ[0].ore = 0;
    w.ap = 0;
    const int home = w.home(0), site = home + 3;
    // A fresh nation must train its founders before it can expand.
    assert(!w.tiles[home].settlers);
    auto fresh = w;
    computer(fresh);
    assert(fresh.tiles[home].project == Settlers && towns(fresh,0) == 1);
    for (auto& t : w.tiles) if (t.owner < 0) t.terrain = 6;
    for (int i=home+2; i<=site; ++i) {
        w.tiles[i] = {};
        w.tiles[i].seen = 0x11;
    }
    w.tiles[home].settlers = 1;
    auto waiting = w;
    computer(waiting);
    assert(!waiting.tiles[home].settlers && waiting.tiles[site].settlers == 1);
    assert(waiting.tiles[site].owner == -1 && waiting.tiles[site].camp == 0);
    assert(!deployable(waiting.tiles[site],Settler) && towns(waiting,0) == 1);
    // A worker can hold a neutral site, but can never found a city.
    auto workers = waiting;
    auto& camp = workers.tiles[site];
    camp.settlers = 0;
    camp.moved[Settler] = 0;
    camp.workers = 1;
    workers.ap = 2;
    computer(workers);
    assert(camp.owner == 0 && !camp.pop && towns(workers,0) == 1);
    w.ap = 2;
    computer(w);
    assert(!w.ap && w.civ[0].money == 0 && w.civ[0].ore == 0);
    assert(w.tiles[site].owner == 0 && w.tiles[site].pop && !w.tiles[site].settlers);
    assert(towns(w,0) == 2);
}

void openBorders() {
    World w;
    start(w, 148, 0, 2, 1, false, 1);
    const int home = w.home(0), edge = home+1, town = home+2;
    w.round = 24;
    w.ap = 0;
    w.civ[0].focus = Domination;
    for (int i : w.nearTiles(home)) w.tiles[i].army = 0;
    w.tiles[home].army = 1;
    w.tiles[home].specialists = {};
    w.tiles[home].workers = 0; // Isolate the cost of the occupation.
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
    assert(!deployable(raid.tiles[town]) && !deployable(raid.tiles[town],Worker));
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
    w.tiles[home].army = 3;
    w.tiles[edge].army = 0;
    auto blocked = w;
    for (int i : w.nearTiles(town)) {
        blocked.tiles[i] = Tile{};
        blocked.tiles[i].terrain = 6;
        blocked.tiles[i].seen = 0x11;
    }
    computer(blocked);
    assert(blocked.tiles[town].owner == 1);
    computer(w);
    assert(w.tiles[home].army == 1 && w.tiles[town].owner == 0 && w.tiles[town].army == 2);
}

void roads() {
    World w;
    start(w, 51, 0, 2, 1, false, 1);
    const int home = w.home(0), town = home+3;
    w.ap = 0;
    w.civ[0].focus = Wealth;
    for (int i : w.nearTiles(home)) w.tiles[i].improvement = Crops;
    for (int i=home+1; i<=town; ++i) {
        auto& t = w.tiles[i];
        t.terrain = 0;
        t.owner = 0;
        t.seen = 0x11;
        t.army = 3;
    }
    w.tiles[town].pop = 3;
    w.tiles[town-1].improvement = Crops;
    const int money = w.civ[0].money;
    computer(w);
    assert(!w.ap && w.civ[0].money == money-16);
    assert(w.tiles[town].workers == 1 && !deployable(w.tiles[town],Worker));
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
    w.tiles[edge].army = 3;
    w.civ[0].culture = 10;
    w.civ[0].money = 0;
    auto influence = w;
    // No further expansion sites to stage troops for after acquiring the resource.
    for (int i : w.nearTiles(border)) if (influence.tiles[i].owner < 0) influence.tiles[i].terrain = 6;
    computer(influence);
    assert(influence.tiles[border].owner == 0 && !influence.tiles[border].army);
    assert(!influence.civ[0].culture && !influence.civ[0].money);
    b.camp = 1;
    b.army = 1;
    w.tiles[home].army = 3;
    w.tiles[home].specialists = {};
    w.ap = 0;
    auto peace = w;
    peace.links[0][1].peace = 3;
    computer(peace);
    assert(peace.tiles[border].camp == 1 && peace.tiles[edge].army == 3);
    auto blind = w;
    blind.tiles[border].seen = 0;
    computer(blind);
    assert(blind.tiles[border].camp == 1 && blind.tiles[edge].army == 3);
    computer(w);
    assert(!w.ap && w.tiles[edge].army < 3 && w.civ[0].culture == 10);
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
    w.tiles[middle-4].army = 3;
    w.tiles[dest-1].army = 3;
    w.round = 12; // A second town and a central expedition after the opening.
    w.civ[0].focus = Science;
    w.civ[0].money = 0;
    w.ap = 0;
    const int before = land(w,0);
    computer(w);
    const auto& camp = w.tiles[dest];
    assert(!w.ap && camp.camp == 0 && camp.owner == -1 && camp.army == 3);
    assert(land(w,0) == before && !w.civ[0].money);
    // The expedition can later purchase the site for a new settlement.
    w.civ[0].money = 60;
    w.ap = 1;
    computer(w);
    assert(camp.owner == 0 && camp.camp == -1 && camp.army == 3);
    assert(land(w,0) == before+1 && w.civ[0].money == 48);
}

void reinforcements() {
    // A threatened frontline is farther than one march. Mobilize the
    // reserve through friendly territory without skipping the range check.
    World w;
    start(w, 198, 0, 2, 1, false, 1, 2);
    const int home = w.home(0);
    w.civ[0].focus = Domination;
    w.ap = 0;
    w.round = 24;
    for (int i=home+1;i<=home+9;++i) {
        auto& t = w.tiles[i];
        t.terrain = 0;
        t.owner = i == home+9 ? 1 : 0;
        t.army = t.owner ? 3 : 1;
        t.seen = 0x11;
    }
    w.tiles[home+3].pop = 2;
    w.civ[0].officers = true;
    w.civ[0].tech = (1<<Tools)|(1<<Writing)|(1<<Steel);
    w.tiles[home].army = 9;
    w.tiles[home].specialists = {2,2,0,4};
    auto paved = w;
    for (int i=home+1; i<=home+8; ++i) if (!paved.tiles[i].pop) paved.tiles[i].improvement = Road;
    computer(paved);
    assert(!paved.ap && paved.tiles[home].army == 1);
    assert(paved.tiles[home+8].army == 9 && troops(paved.tiles[home+8],Gun) == 4);
    computer(w);
    assert(w.tiles[home].army == 1);
    assert(w.tiles[home+4].army == 9 && troops(w.tiles[home+4],Gun) == 4);
    assert(deployable(w.tiles[home+4]) == 1);
    assert(!w.ap && w.tiles[home+8].army == 1);
}

void dateLine(int size) {
    World w;
    start(w, 511, 1, 2, 1, false, 1, size);
    w.round = 25;
    w.ap = 0;
    w.civ[0].focus = Domination;
    for (auto& t : w.tiles) { t = {}; t.terrain = 6; }
    // The only adjacent land is on the opposite side of the atlas.
    const int home = w.index(0,11), edge = w.index(w.cols-1,11);
    auto& city = w.tiles[home];
    city.terrain = 0;
    city.owner = 0;
    city.pop = city.army = 3;
    auto& other = w.tiles[edge];
    other.terrain = 0;
    other.owner = 1;
    other.pop = 3;
    auto unseen = w;
    computer(unseen);
    assert(unseen.tiles[edge].owner == 1);
    sight(w);
    auto truce = w;
    truce.links[0][1].peace = truce.links[1][0].peace = 2;
    computer(truce);
    assert(truce.tiles[edge].owner == 1);
    auto exposed = w;
    computer(exposed);
    assert(exposed.tiles[edge].owner == 0 && exposed.tiles[edge].army == 2);
    assert(exposed.tiles[home].army == 1);

    // Artillery may shoot through the seam, but must have a sighting.
    const int far = w.index(w.cols-3,11);
    w.tiles[far] = other;
    w.tiles[far].army = 3;
    other = {};
    other.terrain = 6;
    city.army = city.specialists[Gun-1] = 1;
    w.links[0][1].war = w.links[1][0].war = true;
    sight(w);
    auto blind = w;
    blind.tiles[far].seen = 0;
    computer(blind);
    assert(blind.tiles[far].army == 3);
    computer(w);
    assert(w.tiles[far].army == 2 && city.moved[Gun] == 1);
}

void campaigns(int size, int samples, bool alternate) {
    // The full sample covers 3 climates x 4 lineups x 3 difficulties x 4 seeds.
    // The two extended sizes pair temperate duels, arid free-for-alls and polar teams.
    // All seats negotiate via normal AI rules. A human placeholder would
    // leave proposals unanswered and distort the odds for Concord.
    std::array<int,Draw+1> endings{},rounds{};
    std::array<int,4> nationWins{},startsByNation{};
    int patrols=0,flights=0;
    std::array<int,Projects> deployed{};
    std::array<int,Units> trained{};
    int developed = 0, contacted = 0;
    int shortest=Limit, longest=0, sum=0;
    const bool globe = size >= 3;
    for (int k=0;k<samples;++k) {
        World w;
        const int lineup = globe ? std::min(k*2,3) : (k/3)%4;
        start(w,(alternate?103913:11377)+k*31,k%3,std::min(4,2+lineup),1,lineup==3,globe?k%3:(k/12)%3,size,true);
        assert(w.sizeIndex()==size && w.wraps()==globe);
        // Check a separate set of maps with rotated initiative after tuning.
        if(alternate)w.first=w.active=(k/36)%w.players;
        w.humans=0;
        std::array<bool,Units> queued{};
        std::array<bool,Projects> fielded{};
        bool improved = false, contact = false, naval = false, air = false;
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
                if (!w.inside(i)) {
                    assert(t.owner<0 && t.camp<0 && t.ship<0 && !t.army && !t.workers && !t.settlers);
                    continue;
                }
                assert(t.owner >= -1 && t.owner < w.players);
                assert(t.camp >= -1 && t.camp < w.players);
                if (t.camp >= 0) assert(t.owner == -1 && (t.army || t.workers || t.settlers) && !t.pop && t.terrain != 6);
                assert(t.army >= 0 && t.army <= armyLimit(w,t.side()));
                assert(t.workers >= 0 && t.workers <= 6);
                assert(t.settlers >= 0 && t.settlers <= 6);
                assert(troops(t,Infantry) >= 0);
                if(t.ready>=0)assert(t.pop&&troops(t,t.ready)>0);
                for (int n:t.specialists) assert(n >= 0);
                assert(t.project >= Idle && t.project < Projects);
                assert(t.loyalty >= 0 && t.loyalty <= 100);
                if (!contact && visible(w,s,i) && t.side() >= 0 && !w.ally(s,t.side())) contact = true;
                if (t.improvement != NoWork) improved = true;
                if(t.ship>=0){
                    assert(isShip(t.vessel)&&t.hull>0&&t.hull<=hullMax(t.vessel));
                    fielded[t.vessel]=true;
                    naval=true;
                }
                if(t.pop)for(int p=Fighters;p<Projects;++p)if(isAir(p)&&aircraft(t,p)){
                    fielded[p]=true;air=true;
                }
                if (t.side() == s) for (int type=0;type<Units;++type)
                    assert(t.moved[type] >= 0 && t.moved[type] <= troops(t,type));
                if (t.project) {
                    int unit = trainedKind(t.project);
                    if (unit >= 0) queued[unit] = true;
                }
            }
            advance(w);
        }
        if(w.ending==Draw)assert(w.winner==w.players&&w.round==Limit);
        else{
            assert(w.winner >= 0 && w.winner < w.players && towns(w,w.winner));
            assert(std::find(victoryPaths.begin(),victoryPaths.end(),w.ending)!=victoryPaths.end());
            assert(goal(w,w.winner,w.ending)==100);
        }
        if (globe)
            std::cout << sizes[size] << " seed " << w.seed << " ended on round " << w.round
                      << " with " << wins[w.ending] << (w.ending==Draw?std::string():" for seat "+std::to_string(w.winner)) << std::endl;
        ++endings[w.ending];rounds[w.ending]+=w.round;
        for(int s=0;s<w.players;++s){++startsByNation[s];nationWins[s]+=w.ally(s,w.winner);}
        if(!improved)std::cerr<<"No worker project on map size "<<size<<", seed "<<w.seed<<", round "<<w.round<<std::endl;
        developed += improved;
        for(int p=PatrolBoat;p<Projects;++p)deployed[p]+=fielded[p];
        patrols+=naval;
        flights+=air;
        contacted += contact;
        for (int u=0; u<Units; ++u) trained[u] += queued[u];
        shortest = std::min(shortest,w.round);
        longest = std::max(longest,w.round);
        sum += w.round;
    }
    std::cout << "Campaigns with fleets " << patrols << ", aircraft " << flights << "\n";
    for(int s=0;s<4;++s) std::cout << "Seat " << s << " wins incl. team " << nationWins[s] << "/" << startsByNation[s] << "\n";
    std::cout << samples << " " << sizes[size] << " AI campaigns, " << shortest << " to " << longest
              << " rounds, average " << double(sum)/samples << ".\n";
    std::cout << "Campaigns spotting opponents " << contacted << ", improving tiles " << developed << ", queuing";
    for (int u=0; u<Units; ++u) std::cout << " " << unitNames[u] << " " << trained[u];
    std::cout << "\n";
    for(int p=PatrolBoat;p<Projects;++p)if(isShip(p)||isAir(p))std::cout<<projects[p].name<<" "<<deployed[p]<<" ";
    std::cout<<std::endl;
    assert(developed == samples);
    // Three large-world smoke campaigns per size exercise every climate.
    // Distribution checks below require the full 144-campaign sample.
    if (globe) {
        assert(contacted && patrols && flights && trained[Settler]);
        return;
    }
    // On larger worlds rivals should usually meet before the economic race ends.
    assert(contacted*4 >= samples*3);
    // A city now starts with two workers. Exercise replacement training
    // after a loss rather than requiring redundant hires in every map pool.
    for(int k:{Infantry,Scout,Ranger,Tank,Gun,Settler,Spear,Cavalry,Rifle})assert(trained[k]>0);
    assert(patrols&&flights);
    World replacement;
    start(replacement,35,1,2,1,false,1,size);
    auto& town=replacement.tiles[replacement.home(0)];
    town.workers=0;
    town.built|=(1<<Mill)|(1<<Fort);
    replacement.civ[0].focus=Science;
    replacement.ap=0;
    town.settlers=town.moved[Settler]=1;
    computer(replacement);
    assert(town.project==Workers);
    std::cout << "Draws " << endings[Draw] << std::endl;
    for (int end:victoryPaths) {
        std::cout << wins[end] << " " << endings[end] << " wins, mean round " << double(rounds[end])/std::max(1,endings[end]) << "\n";
        }
    std::cout << std::flush;
    for(int end:victoryPaths){
        assert(endings[end]>0);
    }
}
#include "rival_outcomes_test.inl"
}

int main(int argc,char** argv) {
    rivalOutcomeTests();
    const bool alternate=argc==2&&std::string(argv[1])=="--alternate";
    for (int size=3;size<MapSizes;++size) dateLine(size);
    if (argc==2 && std::string(argv[1])=="--globe") {
        for (int size=3;size<MapSizes;++size) campaigns(size,3,false);
        return 0;
    }
    orders();
    recruitment();
    formations();
    truce();
    independentMoves();
    labor();
    desertWorks();
    fisheries();
    settlement();
    openBorders();
    frontier();
    expedition();
    roads();
    reinforcements();
    for(int size=0;size<3;++size)campaigns(size,144,alternate);
}
