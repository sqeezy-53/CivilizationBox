#include "world.h"
#include <iostream>
using std::cout;
void require(bool ok, const char *label) {
    if (!ok) {
        std::cerr << "FAIL " << label << std::endl;
        exit(1);
    }
}
World seedWorld(int count, int seed = 1, int preset = 10) {
    World w;
    Config cfg;
    cfg.size = count > 10 ? 256 : 128;
    cfg.seed = seed;
    cfg.preset = preset;
    w.generate(cfg);
    for (int i = 0; i < count; i++) {
        int p = -1;
        if (preset == 10)
            p = w.at(25 + 24 * (i % 4), 42 + 24 * (i / 4));
        else
            for (int k = 0; k < 2000; k++) {
                int q = w.suitable(w.rnd(w.n * w.n), i % 4, 6);
                if (q >= 0 && w.near(q, 18) < 0) {
                    p = q;
                    break;
                }
            }
        require(p >= 0, "site");
        w.found(p, i % 4, i % 3 == 0 ? 44 : 22);
    }
    for (int d = 0; d < 6; d++)
        w.tick();
    require(w.consistent(), "initial ownership");
    return w;
}
int states(const World &w) {
    int s = 0;
    for (int i = 0; i < int(w.towns.size()); i++)
        s += w.sovereign(i);
    return s;
}
int owner(const World &w, int city) {
    int t = w.atlas()[w.towns[city].pos];
    return t < 0 ? -1 : w.towns[t].realm;
}
void settle(World &w, int score) {
    require(w.command(0, 1, AtWar), "declare");
    auto &c = w.wars.back();
    c.score = score;
    w.finish(c, true, Advantage);
    require(w.consistent(), "treaty invariants");
}
void tests() {
    auto a = seedWorld(3);
    a.transfer(2, 1);
    auto before = a.towns[2];
    auto people = a.people;
    auto map = a.map;
    settle(a, 12);
    require(a.towns[2].realm == 0 && a.cities(0).size() == 2 && a.cities(1).size() == 1 && owner(a, 2) == 0 &&
                before.count == a.towns[2].count && before.stock == a.towns[2].stock &&
                before.custom == a.towns[2].custom && before.houses.size() == a.towns[2].houses.size() &&
                a.changes.back().war == 0 && a.changes.back().cause == Conquest && a.map == map,
            "A");
    for (size_t i = 0; i < people.size(); i++)
        require(a.people[i].id == people[i].id && a.people[i].town == people[i].town &&
                    a.people[i].family == people[i].family,
                "A people");
    cout << "PASS A city transfer and identity\n";
    auto b = seedWorld(3);
    b.command(1, 2, Allied);
    b.accords.push_back(514);
    int id = b.towns[1].polity;
    settle(b, 15);
    require(!b.sovereign(1) && b.lives[id].end == b.day && owner(b, 1) == 0 && !b.command(1, 2, AtWar) &&
                b.accords.empty() && b.status(1, 2) == Neutral && b.wars[0].end >= 0,
            "B");
    cout << "PASS B absorption\n";
    auto c = seedWorld(4);
    c.transfer(2, 1);
    c.transfer(3, 1);
    settle(c, 22);
    require(c.cities(0).size() == 3 && states(c) == 2, "C");
    cout << "PASS C multiple cities\n";
    auto d = seedWorld(4);
    d.transfer(2, 1);
    id = d.towns[1].polity;
    QString realmName = d.title(1);
    d.towns[1].unrest = 62;
    d.command(1, 3, Allied);
    settle(d, 24);
    require(d.title(2) == realmName && d.sovereign(2) && d.towns[2].polity == id &&
                d.lives[id].capital == 2 && owner(d, 1) == 0 && d.status(2, 3) == Allied &&
                d.status(1, 3) == Neutral,
            "D");
    cout << "PASS D relocated capital and alliances\n";
    auto e = seedWorld(2);
    settle(e, 2);
    require(states(e) == 2 && e.wars.front().province < 0 && e.status(0, 1) == Truce, "E");
    cout << "PASS E no change\n";
    a.transfer(2, 2);
    require(a.sovereign(2) && owner(a, 2) == 2 && a.changes.back().cause == Independence, "F");
    cout << "PASS F independence\n";
    World copy;
    require(copy.unpack(d.pack()) && copy.pack() == d.pack() && copy.atlas() == d.atlas() &&
                copy.consistent() && copy.returning == d.returning,
            "G");
    cout << "PASS G reload\n";
    auto snapshot = b.pack();
    b.finish(b.wars[0], true);
    require(snapshot == b.pack(), "H");
    cout << "PASS H idempotent\n";
    auto natural = seedWorld(5, 11);
    for (int k = 0; k < Year * 60; k++)
        natural.tick();
    require(natural.consistent() && std::any_of(natural.changes.begin(), natural.changes.end(),
                                                [](auto &m) { return m.war >= 0 && m.cause == Conquest; }),
            "I");
    cout << "PASS I autonomous conquest\n";
    auto f = seedWorld(3);
    f.transfer(2, 1);
    f.towns[1].crisis = true;
    f.towns[1].unrest = 95;
    settle(f, 24);
    require(f.sovereign(2) && !f.sovereign(1) && f.towns[1].realm == 0, "fragmentation");
    cout << "PASS fragmentation\n";
    auto bad = b;
    bad.towns[1].realm = 1;
    bad.towns[1].state = true;
    require(!copy.unpack(bad.pack()), "invalid polity");
    cout << "PASS invalid ownership rejected\n";
    auto locked = seedWorld(2);
    locked.laws[Borders] = false;
    settle(locked, 25);
    require(locked.sovereign(1) && locked.wars[0].province == -1, "law forbids transfers");
    auto invalid = locked;
    invalid.treaties[0].claim = 1;
    require(!copy.unpack(invalid.pack()), "no claim after settlement");
    auto cease = seedWorld(2);
    require(cease.command(0, 1, AtWar), "declare cease test");
    cease.wars[0].score = 25;
    cease.laws[Pacifist] = true;
    cease.enforce();
    require(cease.treaties[0].reason == LawChange && cease.sovereign(1) && cease.consistent(),
            "peace law protects cities");
    auto independent = seedWorld(2);
    int old = independent.towns[1].polity;
    independent.command(0, 1, Union);
    independent.transfer(1, 1);
    require(independent.lives[old].end >= 0 && independent.towns[1].polity != old && independent.consistent(),
            "separate reign after restoration");
    cout << "PASS laws, expired claims and new identities\n";
}
void run(int count, int seed, int preset, int years) {
    auto w = seedWorld(count, seed, preset);
    int initial = states(w);
    require(initial == count, "initial states");
    int isolated = 0;
    for (int k = 1; k < count; k++)
        isolated += w.path(w.towns[0].pos, w.towns[k].pos, false, 100000).empty();
    for (int y = 1; y <= years; y++) {
        for (int j = 0; j < Year; j++)
            w.tick();
        if (!w.valid() || !w.consistent()) {
            std::cerr << "invalid " << seed << " year " << y << "\n";
            exit(2);
        }
        if (y != 10 && y != 50 && y != 100 && y != 500 && y != 1000 && y != years)
            continue;
        World copy;
        require(copy.unpack(w.pack()) && copy.pack() == w.pack() && w.delegates == copy.delegates &&
                    w.returning == copy.returning,
                "checkpoint");
        w = std::move(copy);
        int ended = 0, peace = 0, absorbed = 0, broken = 0, partial = 0, days = 0, low = 999, high = 0,
            changed = 0, returned = 0, fallen = 0, free = 0, unions = 0, colonies = 0, born = 0, other = 0,
            relocated = 0;
        vector<int> moved(w.wars.size()), lost(moved), split(moved);
        for (auto &m : w.changes) {
            if (m.cause == Extinction) {
                fallen++;
                if (m.war >= 0)
                    lost[m.war]++;
                continue;
            }
            if (m.cause == Relocation)
                relocated++;
            if (m.cause == Colonisation)
                colonies++;
            if (m.cause == Accession)
                born++;
            if (m.cause == Liberation || m.cause == Rebellion || m.cause == Independence)
                free++;
            if (m.from < 0 || m.to < 0 || m.from == m.to)
                continue;
            if (m.war < 0) {
                other++;
                if (m.cause == Merger && w.lives[m.from].capital == m.city)
                    unions++;
                continue;
            }
            changed++;
            moved[m.war]++;
            split[m.war] += m.cause == Liberation;
            returned += m.cause == Restitution;
        }
        for (int i = 0; i < int(w.wars.size()); i++) {
            auto &c = w.wars[i];
            if (c.end < 0)
                continue;
            int span = c.end - c.start;
            days += span;
            low = min(low, span);
            high = max(high, span);
            ended++;
            if (!moved[i])
                peace++;
            else if (split[i])
                broken++;
            else if (lost[i])
                absorbed++;
            else
                partial++;
        }
        cout << seed << "," << preset << "," << isolated << "," << initial << "," << y << "," << states(w)
             << "," << w.towns.size() << "," << w.wars.size() << "," << ended << "," << peace << ","
             << ended - peace << "," << changed << "," << fallen << "," << absorbed << "," << partial << ","
             << broken << "," << free << "," << unions << "," << other << "," << colonies << "," << born
             << "," << relocated << "," << returned << "," << (ended ? double(days) / ended : 0) << ","
             << (ended ? low : 0) << "," << high << std::endl;
    }
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc == 5)
        run(atoi(argv[1]), atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
    else
        tests();
}
