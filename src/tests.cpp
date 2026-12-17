#include "world.h"
#include <iostream>
using std::cout;
int checks = 0;
void check(bool good, const char *name) {
    if (!good) {
        std::cerr << "FAIL " << name << '\n';
        exit(1);
    }
    cout << "PASS " << name << std::endl;
    checks++;
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    World w;
    Config c;
    c.size = 128;
    c.preset = 10;
    if (argc > 1) {
        if (argc != 3)
            return 1;
        int mode = atoi(argv[1]);
        int years = atoi(argv[2]);
        if (mode < 0 || mode > 10 || mode == 7 || years < 1 || years > 20000)
            return 1;
        QElapsedTimer tm;
        tm.start();
        if (mode == 10) {
            for (int n : {128, 256, 512, 1024, 2048}) {
                c.size = n;
                c.preset = 1;
                tm.restart();
                w.generate(c);
                auto ms = tm.elapsed();
                tm.restart();
                auto data = w.pack();
                auto save = tm.elapsed();
                tm.restart();
                World copy;
                bool ok = copy.unpack(data);
                cout << n << " generation " << ms << " ms pack " << save << " ms load " << tm.elapsed()
                     << " ms bytes " << data.size() << " valid " << ok << std::endl;
                if (!ok)
                    return 1;
            }
            return 0;
        }
        if (mode == 8) {
            c.size = 512;
            w.generate(c);
            for (int y = 30; y < 500; y += 47)
                for (int x = 30; x < 500; x += 47)
                    w.found(w.at(x, y), (x + y) % 4, 105);
            w.rules[Hunger] = false;
            w.rules[Ageing] = false;
        } else if (mode == 9) {
            c.size = 256;
            c.preset = 4;
            w.generate(c);
            for (int i = 0; i < 32; i++) {
                int p = w.suitable(w.rnd(w.n * w.n), i % 4, 8);
                if (p >= 0 && w.near(p, 14) < 0)
                    w.found(p, i % 4, 12);
            }
        } else
            w.scenario(mode);
        cout << "scenario " << mode << " start " << w.people.size() << " towns " << w.towns.size()
             << " generation ms " << tm.elapsed() << std::endl;
        tm.restart();
        int peak = w.people.size();
        for (int y = 1; y <= years; y++) {
            if (mode == 3)
                w.climate = (y / 10 % 2 ? 25 : -15);
            for (int j = 0; j < Year; j++)
                w.tick();
            peak = max(peak, int(w.people.size()));
            if (!w.valid()) {
                std::cerr << "invalid at " << y << std::endl;
                return 1;
            }
            if (y % 10 == 0 && mode == 2) {
                World tmp;
                if (!tmp.unpack(w.pack()))
                    return 2;
                w = std::move(tmp);
            }
            if (y == 1 || y == 10 || y == years || y % 100 == 0) {
                int buildings = 0, ships = 0;
                for (auto &t : w.towns)
                    buildings += t.houses.size();
                for (auto &l : w.links)
                    ships += l.sea;
                cout << y << " years pop " << w.people.size() << " peak " << peak << " live towns "
                     << w.history.back().value[6] << " states " << w.history.back().value[5] << " animals "
                     << w.beasts.size() << " buildings " << buildings << " links " << w.links.size()
                     << " sea " << ships << " ms " << tm.elapsed() << std::endl;
            }
        }
        return 0;
    }
    w.generate(c);
    World b;
    b.generate(c);
    check(w.pack() == b.pack(), "deterministic generation");
    check(w.at(-1, 4) == -1 && w.offset(127, 1, 0) == -1 && w.at(127, 127) == 16383, "bounds");
    check(w.path(0, 129).size() == 3, "land path");
    for (int j = 0; j < 128; j++)
        w.map[j * 128 + 60].g = Sea;
    check(w.path(0, 127).empty() && w.path(60, 128 * 5 + 60, true).size() == 6,
          "channel blocks land and allows sailing");
    w.spawn(4000, 0, 20);
    w.spawn(4020, 1, 20);
    w.tick();
    check(w.towns.size() == 2 && w.towns[0].state, "autonomous settlement and state");
    check(w.people[0].hunger > 0 && w.people[0].mate, "needs and couples");
    check(std::any_of(w.people.begin(), w.people.end(), [](auto &a) { return a.job == Builder; }), "jobs");
    int food = w.towns[0].stock[Food];
    for (int i = 0; i < 48; i++)
        w.tick();
    check(!w.towns[0].houses.empty() && w.towns[0].b[Farm], "paid construction");
    check(w.history.back().used[Food] > 0 && w.history.back().made[Grain] > 0 &&
              w.history.back().made[Food] > 0 && w.towns[0].stock[Food] != food,
          "production and consumption");
    check(!w.links.empty() && w.links[0].moved > 0, "trade");
    for (int i = 0; i < 480; i++)
        w.tick();
    check(w.towns[0].tech != 0 && w.links[0].relation > 0, "technology and diplomacy");
    check(std::any_of(w.people.begin(), w.people.end(), [](auto &a) { return a.gen > 1 && a.pa && a.pb; }),
          "birth and ancestry");
    check(w.valid() && b.unpack(w.pack()), "round trip");
    for (int i = 0; i < 90; i++) {
        w.tick();
        b.tick();
    }
    check(w.pack() == b.pack(), "deterministic continuation");
    auto raw = w.pack();
    raw[59] ^= 1;
    check(!b.unpack(raw) && !b.unpack(raw.left(100)) && b.pack() == w.pack(), "corrupt save isolation");
    QTemporaryDir d;
    QString file = d.filePath("test.cbox");
    check(w.save(file) && b.load(file), "file save");
    w.tick();
    check(w.save(file) && b.load(file + ".bak") && b.day == w.day - 1, "backup");
    w.rules.fill(false);
    int n = w.people.size();
    for (int i = 0; i < 48; i++)
        w.tick();
    check(int(w.people.size()) == n && w.weather == 0, "world rules");
    w.people[0].hp = 0;
    w.tick();
    check(int(w.people.size()) == n - 1, "death");
    World v;
    v.generate(c);
    int center = v.at(64, 64);
    v.found(center, 2, 16);
    auto &t = v.towns[0];
    t.stock[Wood] = 0;
    t.labor = 100;
    v.build(0);
    check(t.houses.empty() && t.plan == Farm, "wood shortage blocks building");
    t.stock[Wood] = 50;
    v.build(0);
    check(t.houses.size() == 1 && t.stock[Wood] < 50 && t.labor < 100, "building debits material and time");
    v.rules[States] = false;
    v.rules[Science] = false;
    v.rules[Birth] = false;
    v.rules[Weather] = false;
    for (int i = 0; i < 200; i++)
        v.tick();
    check(!t.state && !t.tech && v.people.size() <= 16, "disable science, births, states");
    int old = v.temp(center);
    v.climate += 15;
    check(v.temp(center) == old + 15, "global temperature");
    int point = v.at(10, 10);
    v.map[point].h = 54;
    v.disaster(point, false);
    check(v.map[point].g == Swamp && v.map[point].m == 100, "flood raises humidity");
    v.disaster(point, true);
    check(v.map[point].g == Lava && !v.map[point].land(), "eruption changes terrain");
    v.cap = v.people.size();
    v.spawn(center, 2, 8);
    check(int(v.people.size()) == v.cap, "population cap");
    v.map[center].g = Peak;
    World bad = v;
    bad.people[0].pos = -1;
    check(!w.unpack(bad.pack()), "invalid position rejected");
    bad = v;
    bad.people[1].id = bad.people[0].id;
    check(!w.unpack(bad.pack()), "duplicate id rejected");
    bad = v;
    bad.towns[0].stock[Gold] = -8;
    check(!w.unpack(bad.pack()), "negative stock rejected");
    v.generate(c);
    v.found(center, 0, 20);
    v.found(center + 20, 1, 18);
    v.towns[1].realm = 0;
    v.towns[1].unrest = 75;
    v.politics();
    check(v.towns[1].realm == 1 && v.towns[1].state, "independence from unrest");
    v.towns[0].stock[Wood] = 100;
    v.towns[1].stock[Wood] = 0;
    Link l{0, 1, 0, 0, false, {}};
    v.rules[Trade] = false;
    v.trade(l);
    check(v.towns[1].stock[Wood] == 0, "trade disabled");
    v.rules[Trade] = true;
    v.trade(l);
    check(v.towns[1].stock[Wood] > 0 && v.towns[1].stock[Wood] + v.towns[0].stock[Wood] == 100,
          "trade conserves wood");
    Link ship{0, 1, 80, 0, true, {center, center + 1, center + 2, center + 3, center + 4}};
    v.towns[1].stock[Wood] = 0;
    v.towns[0].stock[Wood] = 100;
    v.trade(ship);
    check(ship.cargo[Wood] > 0 && v.towns[1].stock[Wood] == 0 &&
              v.towns[0].stock[Wood] + ship.cargo[Wood] == 100,
          "cargo waits for ship");
    v.day = 1;
    v.sail(ship);
    v.links.push_back(ship);
    check(b.unpack(v.pack()) && b.links.back().leg == 2 && b.links.back().cargo == ship.cargo,
          "save during voyage");
    b.sail(b.links.back());
    check(b.towns[1].stock[Wood] == ship.cargo[Wood] && !b.links.back().cargo[Wood] &&
              b.links.back().direction == -1,
          "unload at destination");
    v.rules[Hunger] = false;
    v.rules[Ageing] = false;
    v.people.front().hunger = 99;
    v.tick();
    check(!v.people.front().hunger, "hunger switch clears starvation");
    c.preset = 9;
    v.generate(c);
    v.spawn(center, 1, 5);
    check(v.people.empty() && std::all_of(v.map.begin(), v.map.end(), [](auto &t) { return t.water(); }),
          "ocean has no settlers");
    v.animal(center, 8);
    int fish = v.beasts.size();
    v.animal(center, 4);
    check(int(v.beasts.size()) == fish, "animal habitat");
    c.preset = 1;
    v.generate(c);
    b.generate(c);
    check(b.map == v.map, "repeatable continents");
    c.seed++;
    b.generate(c);
    check(b.map != v.map, "seed changes geography");
    v.scenario(2);
    for (int i = 0; i < Year * 35; i++)
        v.tick();
    check(std::any_of(v.links.begin(), v.links.end(), [](auto &l) { return l.sea && l.moved > 0; }),
          "sea trade on archipelago");
    bool inherited = false;
    for (auto &a : v.people)
        if (a.pa && v.person(a.pa) && v.person(a.pb) &&
            (a.trait == v.person(a.pa)->trait || a.trait == v.person(a.pb)->trait))
            inherited = true;
    check(inherited, "traits inherited from parents");
    World grid;
    Config flat;
    flat.size = 128;
    flat.preset = 10;
    grid.generate(flat);
    int source = grid.at(20, 20);
    int target = source + 6;
    grid.spawn(source, 0, 1);
    grid.map[source + 1].road = 3;
    auto walking = grid.path(source, target, false, 200, true);
    check(walking.size() == 9 && std::find(walking.begin(), walking.end(), source + 1) == walking.end(),
          "walk around buildings");
    auto &citizen = grid.people[0];
    bool avoids = true;
    for (int j = 0; j < 20 && citizen.pos != target; j++) {
        grid.beginTraffic();
        citizen.pos = grid.approach(citizen, target);
        avoids &= grid.map[citizen.pos].road != 3;
    }
    check(avoids && citizen.pos == target, "resident detour reaches goal");
    grid.scenario(4);
    int crossings = 0, steps = 0, treeHits = 0, peakOutdoor = 0;
    for (int j = 0; j < 120; j++) {
        grid.tick();
        QHash<int, int> streetLoad;
        for (auto &c : grid.people) {
            if (!c.inside)
                peakOutdoor = max(peakOutdoor, ++streetLoad[c.pos]);
            if (c.pos != c.prev) {
                treeHits += grid.map[c.pos].tree();
                steps++;
                crossings += grid.map[c.pos].road == 3;
            }
        }
    }
    check(!treeHits, "no arrivals on tree trunks");
    check(peakOutdoor <= 6, "no mass crowd at city start or during commutes");
    check(steps > 10000 && crossings * 1000 < steps, "town movement stays off roofs");
    World k;
    k.generate(c);
    k.found(center, 0, 36);
    k.found(center + 21, 1, 24);
    k.found(center - 24, 2, 18);
    for (int j = 0; j < 20; j++)
        k.tick();
    check(k.sovereign(0) && k.sovereign(1) && k.sovereign(2), "three kingdoms");
    check(k.command(0, 1, Allied) && k.status(1, 0) == Allied, "reciprocal alliance");
    check(!k.command(0, 1, AtWar), "ally cannot be challenged");
    k.command(0, 1, Neutral);
    check(k.status(0, 1) == Neutral, "dissolve alliance");
    k.command(0, 1, Friendly);
    k.command(0, 1, Friendly);
    check(k.status(0, 1) == Friendly, "friendship");
    check(k.command(0, 1, AtWar) && k.status(1, 0) == AtWar, "start conflict");
    k.council();
    check(k.wars.back().expense > 0, "conflict consumes food");
    World reload;
    check(reload.unpack(k.pack()) && reload.status(0, 1) == AtWar && reload.pack() == k.pack(),
          "save active war");
    k.command(1, 0, Peace);
    check(k.status(0, 1) == Truce && k.towns[1].recovery > k.day && !k.command(0, 1, AtWar),
          "armistice and recovery");
    reload.rules[Conflict] = false;
    reload.tick();
    check(reload.wars.back().end == reload.day, "peace enforced on tick");
    check(k.command(0, 2, Union) && k.towns[2].realm == 0, "merge");
    k.transfer(2, 2);
    check(k.sovereign(2), "restore independence");
    k.command(0, 2, AtWar);
    k.laws[Pacifist] = true;
    k.enforce();
    check(k.status(0, 2) == Truce, "peaceful law");
    k.laws[Pacts] = false;
    check(!k.command(0, 2, Allied), "alliances prohibited");
    reload.rules[Conflict] = true;
    reload.transfer(2, 1);
    reload.wars.back().end = -1;
    reload.wars.back().score = 12;
    reload.finish(reload.wars.back(), true);
    check(reload.towns[2].realm == 0 && reload.wars.back().province == 2, "border settlement");
    int id = k.towns[0].leader;
    auto *king = k.person(id);
    check(king && king->job == King, "living ruler");
    king->hp = 0;
    k.tick();
    check(k.towns[0].leader != id && k.crowns.size() >= 4, "royal succession");
    k.towns[0].b[Mill] = 1;
    k.towns[0].stock[Grain] = 4;
    k.towns[0].stock[Food] = 0;
    k.economy();
    check(k.towns[0].flour > 0, "mill produces flour");
    k.economy();
    check(k.towns[0].made[Food] >= 4, "bake from flour");
    World coast;
    coast.generate(c);
    coast.found(center, 0, 20);
    for (int j = 0; j < 128; j++)
        coast.map[coast.at(66, j)].g = Sea;
    auto atlas = coast.atlas();
    check(atlas[center + 1] == 0 && atlas[center + 3] == -1, "sea blocks influence");
    World recovered;
    QTemporaryDir tmp;
    QString dest = tmp.path() + "/backup.cbox";
    k.save(dest);
    auto oldData = k.pack();
    k.tick();
    k.save(dest);
    check(recovered.load(dest + ".bak") && recovered.pack() == oldData, "restore previous world");
    World access;
    access.generate(c);
    access.map[center + 1].road = 3;
    auto road = access.street(center, center + 3, false);
    check(!road.empty() && std::find(road.begin(), road.end(), center + 1) == road.end(),
          "street detours around house");
    World fall;
    fall.scenario(10);
    for (int i = 0; i < 12; i++)
        fall.tick();
    check(fall.sovereign(1) && !fall.wars.empty(), "imperial crisis leads to secession");
    World peaceful;
    peaceful.scenario(12);
    check(!peaceful.command(0, 1, AtWar) && peaceful.wars.empty(), "peaceful scenario");
    World fixed;
    fixed.scenario(4);
    fixed.laws[Borders] = false;
    check(!fixed.command(0, 1, Union), "fixed borders");
    World block;
    c.preset = 10;
    block.generate(c);
    int plaza = block.at(50, 50);
    block.found(plaza, 0, 9);
    auto &town = block.towns.front();
    auto addBuilding = [&](int pos, int type) {
        town.houses.push_back({pos, type});
        town.b[type]++;
        block.map[pos].road = 3;
    };
    addBuilding(plaza + 1, House);
    addBuilding(plaza + 4, Farm);
    for (auto &a : block.people) {
        a.home = 0;
        a.job = Farmer;
        a.family = 1;
    }
    block.assignBuildings();
    check(town.residents[0] == 7 && town.homeless == 2 && block.people[7].home == -1,
          "nine relatives and seven beds");
    check(town.workers[1] == 6 && block.people[6].workplace == -1, "farm has six jobs");
    addBuilding(plaza + 7, House);
    block.assignBuildings();
    check(block.people[7].home == 2 && town.residents[2] == 2, "full family house skipped");
    block.spawn(plaza, 0, 4);
    block.assignBuildings();
    check(town.residents[2] == 6, "one vacancy at nonzero index");
    block.spawn(plaza, 0, 2);
    block.assignBuildings();
    check(town.residents[2] == 7 && town.homeless == 1, "last vacancy reserved exactly once");
    block.people.erase(block.people.begin());
    block.assignBuildings();
    check(town.residents[0] == 7 && town.homeless == 0 && block.people.back().home == 0,
          "vacancy after departure");
    check(town.beds() == 14, "only constructed homes count");
    town.houses[0].level = 2;
    block.assignBuildings();
    check(town.beds() == 21, "upgraded capacity in town total");
    town.houses[0].level = 1;
    block.assignBuildings();
    auto &sleeper = block.people.front();
    sleeper.energy = 6;
    sleeper.pos = plaza - 5;
    block.rules[Birth] = false;
    block.rules[Hunger] = false;
    block.citizens();
    check(sleeper.energy == 6 && !sleeper.inside && sleeper.commute == 1, "no recovery on way home");
    for (int i = 0; i < 12 && !sleeper.inside; i++)
        block.citizens();
    check(sleeper.inside && sleeper.energy > 6 && block.dist(sleeper.pos, plaza + 1) == 1,
          "recovery after entering");
    World restored;
    check(restored.unpack(block.pack()) && restored.people.front().inside, "CBOX007 indoor state");
    for (int i = 0; i < 10; i++)
        block.citizens();
    check(!sleeper.inside && sleeper.energy > 60, "leave after sleep");
    restored.towns[0].houses.clear();
    restored.assignBuildings();
    check(restored.people.front().home == -1 && !restored.people.front().inside &&
              restored.people.front().workplace == -1,
          "eviction and closed workplace");
    block.map[plaza - 1].plant = 3;
    Person walker;
    walker.pos = plaza;
    block.beginTraffic();
    check(block.approach(walker, plaza - 2) != plaza - 1, "tree blocks movement");
    auto around = block.path(plaza, plaza - 2, false, 200, true);
    check(!around.empty() && std::find(around.begin(), around.end(), plaza - 1) == around.end(),
          "path around tree");
    World gathering;
    gathering.scenario(7);
    check(!gathering.delegates.empty(), "actual citizens at event");
    auto participants = gathering.delegates;
    for (int id : participants.keys())
        check(gathering.person(id) != nullptr, "participant identity");
    for (int tick = 0; tick < 12; tick++)
        gathering.tick();
    bool marching = false;
    for (int id : participants.keys())
        if (auto *p = gathering.person(id)) {
            int j = participants.value(id) % 16;
            auto &war = gathering.wars.front();
            marching |= p->pos != war.homes[j] && p->pos != war.posts[j];
        }
    check(marching, "real citizens en route");
    World transit;
    check(transit.unpack(gathering.pack()) && transit.delegates == participants, "load mid march");
    for (int tick = 0; tick < 20; tick++)
        gathering.tick();
    check(gathering.wars.front().end < 0, "campaign lasts through engagement");
    auto total = gathering.people.size();
    gathering.finish(gathering.wars.front(), false);
    check(gathering.delegates.empty() && gathering.people.size() == total,
          "participants return without duplication");
    World back;
    check(back.unpack(gathering.pack()) && !back.returning.empty(), "load returning party");
    for (int tick = 0; tick < 18; tick++)
        back.tick();
    check(back.returning.empty(), "return to civilian tasks");
    World field;
    Config plainTest;
    plainTest.size = 128;
    plainTest.preset = 10;
    field.generate(plainTest);
    field.beasts.clear();
    int origin = field.at(64, 64);
    for (int dx = -12; dx <= 12; dx++)
        for (int dy = -12; dy <= 12; dy++)
            field.map[field.offset(origin, dx, dy)] = {Plain, 60, 55, 50, 80};
    field.found(origin, 0, 6);
    auto &estate = field.towns.front();
    for (auto [dx, type] : {std::pair{1, House}, {3, Store}, {5, Farm}, {9, House}}) {
        estate.houses.push_back({origin + dx, type});
        estate.b[type]++;
        field.map[origin + dx].road = 3;
    }
    field.map[origin + 2].plant = 4;
    field.map[origin + 4].road = 1;
    estate.b[Road] = 1;
    field.animal(origin, 0);
    field.assignBuildings();
    for (int j = 0; j < 6; j++)
        field.people[j].pos = field.people[j].prev = origin + array<int, 6>{0, 2, 6, 6, 7, 8}[j];
    field.people[5].home = 3;
    field.assignBuildings();
    World explosion = field;
    explosion.controlled = explosion.people[0].id;
    check(explosion.trigger(Pop, origin, 2) && !explosion.controlled && explosion.people.size() == 5 &&
              explosion.people.front().hp == 52 && explosion.beasts.empty(),
          "instant blast centre, injured rim, wildlife and control");
    check(explosion.towns[0].b[House] == 1 && explosion.people.back().home == 2 &&
              explosion.map[origin + 1].road == 0 && explosion.map[origin + 3].road == 3,
          "house index remap and outside radius intact");
    World paused;
    check(paused.unpack(explosion.pack()), "paused blast save");
    paused.day++;
    paused.advanceHazards();
    check(paused.people.front().hp == 52 && paused.people.size() == 5, "no replay of instant damage");
    World ashes = field;
    ashes.trigger(Wildfire, origin + 1, 7);
    auto wave = [](World &v, int steps) {
        while (steps--) {
            v.day++;
            v.advanceHazards();
        }
    };
    wave(ashes, 2);
    check(ashes.map[origin + 2].plant == 0 && ashes.towns[0].b[Store] == 1, "fire starts at house and tree");
    World resumeFire;
    check(resumeFire.unpack(ashes.pack()), "save while fire advancing");
    wave(ashes, 2);
    wave(resumeFire, 2);
    check(ashes.towns[0].b[Store] == 0 && ashes.towns[0].stock[Wood] == estate.stock[Wood] / 2 &&
              ashes.towns[0].b[Farm] == 1 && ashes.map == resumeFire.map && resumeFire.towns[0].b[Store] == 0,
          "fire reaches store, consumes goods, stops at road after reload");
    ashes.clearHazards(origin + 1, 8);
    check(ashes.temporary.empty() && ashes.hazards.empty() && ashes.map[origin + 3].road == 0,
          "extinguish without resurrection");
    World waters = field;
    waters.map[origin + 9].h = 85;
    waters.trigger(Deluge, origin, 10);
    wave(waters, 9);
    check(!waters.map[origin + 4].walk() && !waters.towns[0].b[Farm] && waters.map[origin + 9].road == 3,
          "flood blocks road, removes farm and spares high ground");
    wave(waters, 30);
    check(waters.map[origin + 4].walk() && !waters.map[origin + 4].road && !waters.map[origin + 5].road &&
              waters.towns[0].stock[Food] < estate.stock[Food],
          "drainage restores ground without undoing losses");
    World dryLand = field;
    dryLand.trigger(Drought, origin, 8);
    wave(dryLand, 1);
    check(dryLand.towns[0].stock == estate.stock, "no immediate drought losses");
    wave(dryLand, 10);
    int reserve = dryLand.towns[0].stock[Food];
    wave(dryLand, 16);
    check(dryLand.towns[0].stock[Food] < reserve && reserve < estate.stock[Food] &&
              dryLand.people.front().mood < 80 && dryLand.towns[0].b[Farm],
          "drought drains food over time, lowers morale and preserves buildings");
    World razed;
    razed.scenario(4);
    int capital = razed.towns[0].pos;
    razed.trigger(Pop, capital, 32);
    World emptyCity;
    check(!razed.towns[0].count && !razed.towns[0].state && emptyCity.unpack(razed.pack()),
          "capital wiped out remains loadable");
    cout << checks << " checks\n";
}
