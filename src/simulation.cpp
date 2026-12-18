#include "world.h"
Person *World::person(int id) {
    if (id <= 0)
        return nullptr;
    // IDs can be sparse. Validate the cached slot after deaths or vector compaction.
    if (lookup.empty())
        lookup.resize(65536);
    int &slot = lookup[id & 65535];
    if (slot < int(people.size()) && people[slot].id == id)
        return &people[slot];
    auto i =
        std::lower_bound(people.begin(), people.end(), id, [](const Person &a, int j) { return a.id < j; });
    if (i == people.end() || i->id != id)
        return nullptr;
    slot = int(i - people.begin());
    return &*i;
}
void World::spawn(int p, int race, int count) {
    if (p < 0 || p >= n * n || !map[p].land())
        return;
    int city = near(p, 13, race);
    if (count > 24 && traffic.empty())
        beginTraffic();
    int spread = count > 24 ? 7 : count > 2 ? 2 : 0;
    while (count-- > 0 && int(people.size()) < cap) {
        Person a;
        a.id = next++;
        a.pos = a.prev = arrival(p, a.id, spread);
        a.race = race;
        a.born = day - Year * (17 + rnd(21)) - rnd(Year);
        a.family = a.id;
        a.trait = rnd(12);
        a.gift = rnd(100) < 2;
        a.town = city;
        a.job = rnd(11);
        if (city >= 0)
            towns[city].count++;
        people.push_back(a);
    }
}
void World::found(int p, int race, int count) {
    if (towns.size() >= 512 || p < 0 || !map[p].land())
        return;
    Town t;
    t.pos = p;
    t.race = race;
    t.born = day;
    t.realm = towns.size();
    t.custom = (race + rnd(2) * 4);
    t.name = pname(t.realm + 100, race, 0) + array<QString, 4>{"ford", "lune", "heim", "kar"}[race];
    for (auto &x : towns)
        if (x.name == t.name)
            t.name += QString::number(t.realm + 1);
    t.stock[Wood] = 36;
    t.stock[Stone] = 24;
    t.stock[Food] = max(65, count * 5);
    t.stock[Tools] = 5;
    t.count = 1;
    towns.push_back(t);
    recordChange(t.realm, -1, -1, Foundation);
    event(Founded, t.realm);
    map[p].road = 1;
    map[p].plant = 0;
    mark(p);
    spawn(p, race, count);
    towns.back().count--;
}
void World::census() {
    for (auto &t : towns)
        t.count = 0;
    for (auto &a : people)
        if (a.town >= 0)
            towns[a.town].count++;
}
void World::citizens() {
    beginTraffic();
    int available = cap - int(people.size());
    vector<vector<int>> singles(towns.size());
    // Snapshot positions so followers see the same playground regardless of update order.
    QHash<int, vector<std::pair<int, int>>> playGroups;
    QHash<int, int> playSlot;
    for (auto &kid : people)
        if (kid.job == Child && kid.town >= 0 && !kid.inside && !kid.commute && !aboard.contains(kid.id)) {
            auto &group = playGroups[kid.town];
            playSlot.insert(kid.id, int(group.size()));
            group.emplace_back(kid.id, kid.pos);
        }
    vector<Person> children;
    vector<array<int, 12>> jobs(towns.size());
    for (auto &a : people)
        if (a.town >= 0 && a.job < Child)
            jobs[a.town][a.job]++;
    for (auto &a : people) {
        a.prev = a.pos;
        if (a.town < 0) {
            int i = near(a.pos, 13, a.race);
            if (i < 0) {
                int p = suitable(a.pos, a.race, 4);
                if (p < 0) {
                    a.hp -= 5;
                    continue;
                }
                if (towns.size() < 512) {
                    found(p, a.race, 0);
                    i = towns.size() - 1;
                    singles.emplace_back();
                    jobs.push_back({});
                } else
                    continue;
            }
            a.town = i;
            towns[i].count++;
            if (a.job < Child)
                jobs[i][a.job]++;
        }
        auto &t = towns[a.town];
        if (!rules[Ageing])
            a.born++;
        int age = (day - a.born) / Year;
        if (aboard.contains(a.id)) {
            a.inside = a.commute = 0;
            a.act = Hauling;
            if (rules[Hunger] && day % 2 == 0)
                a.hunger = min(100, a.hunger + 1);
            if (a.hunger >= 55 && t.spend(Food, 1))
                a.hunger -= 50;
            continue;
        }
        if (a.act == Playing && map[a.pos].water() && a.goal >= 0 && map[a.goal].walk() &&
            dist(a.pos, a.goal) == 1) {
            if (day < a.taskEnd && weather == Fair && localTemp(a.pos) > 16 && !night())
                continue;
            a.pos = a.goal;
            a.goal = -1;
            a.taskEnd = 0;
            a.act = Seeking;
        }
        if (!map[a.pos].land() && !onDuty(a.id)) {
            int j = suitable(a.pos, a.race, 4);
            if (j >= 0)
                a.pos = j;
            else {
                a.hp -= 7;
                continue;
            }
        }
        if (rules[Ageing] &&
            age > 69 + int(hash32(a.id) % 22) + (a.gift ? 26 : 0) + (t.knows(Medicine) ? 6 : 0))
            a.hp -= 4;
        if (!rules[Hunger])
            a.hunger = 0;
        else
            a.hunger = min(100, a.hunger + (age < 14 ? 2 : 3));
        if (a.hunger >= 94)
            a.hp -= a.race == 3 || a.trait == 6 ? 1 : 2;
        if (a.hp <= 0)
            continue;
        if (a.job == King && !t.state) {
            a.job = Guard;
            t.leader = 0;
        }
        if (a.job == Doctor && t.b[Hospital] && day % 8 == 0 && t.stock[Food] > t.count) {
            for (int j = 0; j < 4; j++) {
                auto &patient = people[rnd(people.size())];
                if (patient.town == a.town && patient.hp > 0 && patient.hp < 96) {
                    patient.hp += 4;
                    break;
                }
            }
        }
        a.mood = clamp(
            99 + (lit(a.pos) ? 4 : 0) - a.hunger / 2 - t.unrest / 2 -
                (map[a.pos].g == Desert && map[a.pos].m == 0 && !hazards.empty() &&
                         std::any_of(hazards.begin(), hazards.end(),
                                     [&](auto &h) { return h.kind == Drought && dist(a.pos, h.pos) <= h.r; })
                     ? 12
                     : 0) +
                (t.b[Temple] + t.b[Garden]) * 5 - (a.home < 0 ? 15 : 0),
            0, 100);
        if (a.mate) {
            auto *m = person(a.mate);
            if (!m || m->mate != a.id || m->town != a.town)
                a.mate = 0;
        }
        if (age >= 17 && age <= 49 && a.job != Child && !a.mate)
            singles[a.town].push_back(a.id);
        if (a.mate && a.mate < a.id && age >= 18 && age < 49 && rules[Birth] && available > 0 &&
            t.count < t.beds() && t.stock[Food] > t.count && rnd(174) < fast) {
            Person *b = person(a.mate);
            if (b && b->town == a.town && day - b->born < Year * 52) {
                Person c;
                c.id = next++;
                c.town = a.town;
                c.pos = c.prev = traffic[a.pos] >= 2 ? arrival(a.pos, c.id, 1) : a.pos;
                if (c.pos == a.pos && traffic[a.pos] < 2)
                    if (!traffic[a.pos]++)
                        trafficCells.push_back(a.pos);
                c.race = a.race;
                c.pa = a.id;
                c.pb = b->id;
                c.family = b->family;
                c.gen = max(a.gen, b->gen) + 1;
                c.born = day;
                c.trait = rnd(6) ? (rnd(2) ? a.trait : b->trait) : rnd(12);
                c.gift = rnd(200) == 0 || ((a.gift || b->gift) && !rnd(3));
                children.push_back(c);
                births++;
                t.count++;
                available--;
            }
        }
        if (age == 14 && (day - a.born) % Year == 0 && rnd(5) == 0)
            a.trait = rnd(12);
        if (age >= 14 && a.job != King &&
            (a.job == Child || ((day + a.id) % Year == 0 && !a.amount && a.taskEnd <= day && !a.commute) ||
             day - t.born < 2)) {
            auto &j = jobs[a.town];
            if (a.job < Child)
                j[a.job]--;
            int best = -1, score = -100000;
            for (int k = 0; k < 11; k++) {
                int need = array<int, 11>{29, 13, 13, 12, 4, 5, 4, 5, 7, 4, 4}[k];
                if (k == Farmer && t.stock[Food] < t.count * 2)
                    need += 25;
                if (k == Fisher && !t.b[Port])
                    need = 0;
                int v = need * t.count - 100 * j[k] + rnd(60) + (k == a.job ? 65 : 0) +
                        (k == Scholar && a.trait == 7 ? 65 : 0);
                if (v > score) {
                    score = v;
                    best = k;
                }
            }
            if (a.job != best) {
                a.job = best;
                a.workplace = -1;
                if (!a.amount && !a.commute) {
                    a.goal = -1;
                    a.taskEnd = 0;
                    a.blocked = 0;
                }
            }
            j[best]++;
        }
        if (a.id == controlled || onDuty(a.id))
            a.inside = a.commute = 0;
        if ((!a.inside || a.hunger > 90) && a.hunger > 54 && t.spend(Food, 1)) {
            if (a.act == Playing || a.act == Talking)
                a.goal = -1;
            a.hunger -= 52;
            a.act = Eating;
            a.hp = min(100, a.hp + 2);
            if (!onDuty(a.id)) {
                if (a.taskEnd > day)
                    ++a.taskEnd;
                continue;
            }
        }
        if (onDuty(a.id)) {
            travel(a, delegates.value(a.id, returning.value(a.id)));
            continue;
        }
        if (a.id == controlled) {
            a.act = Steered;
            continue;
        }
        int home = a.home >= 0 ? t.houses[a.home].pos : t.pos;
        // The lighting cycle and the personal timetable share the same 48 ticks.
        int hour = (day + Year + int(hash32(a.id) % 5) - 2) % Year;
        bool night = hour >= 20 && hour < 34;
        bool evening = hour >= 12 && hour < 20;
        bool returningSoon = evening && hour + min(8, dist(a.pos, home)) >= 20;
        if (a.inside && !night && a.energy >= 94 && !evening) {
            int exit = entrance(home, a.pos, true);
            if (exit < 0) {
                a.act = Resting;
                continue;
            }
            if (!traffic[exit]++)
                trafficCells.push_back(exit);
            a.pos = a.prev = exit;
            a.inside = a.commute = 0;
            a.last = a.goal = -1;
            a.taskEnd = 0;
            a.act = Seeking;
        }
        bool onTask = (a.act == Working || a.act == Eating) && a.goal >= 0 && !a.amount;
        bool finishWork = onTask && a.taskEnd > day;
        // A scheduled break must not cancel an in-progress trip. A worker
        // close to the destination finishes the shift before heading back.
        bool nearWork = onTask && hour < 17 && dist(a.pos, a.goal) <= 4 && dist(a.pos, home) + hour < 22;
        bool bedtime = night || (a.job == Child && evening && hour >= 16) ||
                       (returningSoon && !finishWork && !nearWork && !a.amount);
        if (a.inside || a.commute || bedtime || a.energy < 12 || (a.act == Resting && a.energy < 80)) {
            if (!a.inside && a.home >= 0 && a.commute < 12) {
                if (!a.commute) {
                    a.last = -1;
                    a.taskEnd = 0;
                    a.blocked = 0;
                }
                a.act = Seeking;
                a.goal = home;
                if (entrance(home) < 0)
                    a.commute = 12;
                else {
                    a.pos = approach(a, home, 1);
                    if (dist(a.pos, home) < dist(a.prev, home))
                        a.commute = 1;
                    else
                        ++a.commute;
                    if (dist(a.pos, home) > 1 || !map[a.pos].walk())
                        continue;
                    a.inside = 1;
                    a.commute = 0;
                    a.goal = -1;
                }
            }
            a.act = Resting;
            a.energy = min(100, a.energy + (a.inside ? 12 : 5));
            if (!night && a.energy >= 94)
                a.commute = 0;
            continue;
        }
        a.energy = max(0, a.energy - (a.trait == 9 || a.race == 3 ? 1 : 2));
        if (!a.amount && !finishWork && !nearWork && evening && (day + a.family) % 4 < 2) {
            int kin = a.mate ? a.mate : (a.pa ? a.pa : a.pb);
            auto *partner = kin ? person(kin) : nullptr;
            if (partner && partner->town == a.town && !partner->inside && dist(a.pos, partner->pos) <= 2) {
                a.act = Talking;
                a.goal = partner->pos;
                a.taskEnd = 0;
                a.mood = min(100, a.mood + 10);
                continue;
            }
        }
        bool breakTime = hour >= 5 && hour <= 10 && (a.id + day / Year) % 3 == 0;
        if (breakTime && a.job != Child && !a.amount && !onTask && weather == Fair && day % Year == 6 &&
            hash32(a.id + day) % 10 == 0 && map[a.pos].walk()) {
            for (int d : {1, -1, n, -n}) {
                int p = a.pos + d;
                if (p >= 0 && p < n * n && dist(p, a.pos) == 1 && map[p].water() && !map[p].road &&
                    map[p].h >= 42 && localTemp(p) > 16) {
                    a.goal = a.pos;
                    a.pos = p;
                    a.act = Playing;
                    a.taskEnd = day + 2;
                    break;
                }
            }
            if (map[a.pos].water())
                continue;
        }
        if (a.job == Child && !evening && !night && !a.amount && playSlot.contains(a.id)) {
            const auto &group = playGroups[a.town];
            int slot = playSlot.value(a.id), first = slot / 4 * 4;
            int count = min(4, int(group.size()) - first);
            int round = day / 6;
            int leader = first + round % count;
            auto [lead, target] = group[leader];
            if (dist(target, home) < 9 && map[target].walk()) {
                // Short conversations only when the children have actually met.
                if (day % 6 == 5 && count > 1) {
                    bool met = false;
                    for (int k = first; k < first + count; ++k) {
                        if (k == slot || dist(a.pos, group[k].second) != 1)
                            continue;
                        a.act = Talking;
                        a.goal = group[k].second;
                        met = true;
                        a.mood = min(100, a.mood + 3);
                        break;
                    }
                    if (met)
                        continue;
                }
                // Rotate leaders. Leave one round for school and public spaces.
                if ((round + first / 4) % 4 != 3) {
                    int q = target;
                    if (lead == a.id || dist(q, a.pos) < 2) {
                        q = -1;
                        for (int k = 0; k < 8; ++k) {
                            auto seed = hash32(U(a.id) * 37 + U(round) * 11 + k);
                            int dest = offset(home, int(seed % 9) - 4, int(seed / 11 % 9) - 4);
                            if (dest >= 0 && map[dest].walk() && !map[dest].water() && traffic[dest] < 2 &&
                                dest != a.last && dest != a.pos) {
                                q = dest;
                                break;
                            }
                        }
                    }
                    if (q >= 0 && q != a.last && traffic[q] < 2) {
                        a.goal = q;
                        a.act = Playing;
                        a.pos = approach(a, q, lead == a.id || q != target ? 0 : 1);
                        if (a.pos != a.prev)
                            a.mood = min(100, a.mood + 2);
                        continue;
                    }
                } else if (day % 6 == 0)
                    a.goal = -1;
            }
        }
        if (!a.amount && !finishWork && !nearWork && ((breakTime && !onTask) || a.job == Child || evening)) {
            if (a.act != Playing || a.goal < 0 || !map[a.goal].land()) {
                a.act = Playing;
                a.goal = home;
                a.taskEnd = 0;
                a.last = -1;
                int wanted = a.job == Child && !evening ? School : evening ? Garden : Market;
                int best = evening ? 4 : 8;
                for (auto &b : t.houses) {
                    int d = dist(a.pos, b.pos);
                    if (b.kind == wanted && d <= best && entrance(b.pos) >= 0) {
                        a.goal = b.pos;
                        best = d;
                    }
                }
                if (a.goal == home && !evening) {
                    int q = offset(home, int(hash32(a.id + day / Year) % 7) - 3,
                                   int(hash32(a.id * 5 + day / Year) % 7) - 3);
                    if (q >= 0 && map[q].walk())
                        a.goal = q;
                }
            }
            a.pos = approach(a, a.goal, 1);
            if (dist(a.pos, a.goal) <= 1) {
                a.mood = min(100, a.mood + 5);
                if (a.job == Child && t.b[School] && !rnd(20) &&
                    std::any_of(t.houses.begin(), t.houses.end(),
                                [&](auto &h) { return h.kind == School && h.pos == a.goal; }))
                    a.skill = min(99, a.skill + 1);
            }
            continue;
        }
        if (a.act == Playing || a.act == Talking) {
            a.goal = -1;
            a.last = -1;
            a.taskEnd = 0;
        }
        work(a, t);
    }
    // Rotate introductions at seasonal gatherings. A surname can survive
    // thousands of years, so compare close ancestry rather than surnames alone.
    bool gathering = day % 12 == 0;
    auto lineage = [&](const Person &a) {
        array<int, 7> kin{a.id, a.pa, a.pb};
        int j = 3;
        for (int id : {a.pa, a.pb}) {
            if (auto *p = person(id)) {
                kin[j] = p->pa;
                kin[j + 1] = p->pb;
            } else if (id) {
                if (familyIndex.size() != qsizetype(dead.size())) {
                    for (int i = int(dead.size()) - 1; i >= 0; i--)
                        familyIndex.insert(dead[i].id, i);
                }
                int i = familyIndex.value(id, -1);
                if (i >= 0 && i < int(dead.size()) && dead[i].id == id) {
                    kin[j] = dead[i].pa;
                    kin[j + 1] = dead[i].pb;
                } else
                    kin[j] = -1;
            }
            j += 2;
        }
        return kin;
    };
    for (auto &v : singles) {
        if (gathering && v.size() > 2)
            std::rotate(v.begin(), v.begin() + 1, v.end());
        for (size_t k = 1; k < v.size(); k += 2) {
            auto &a = *person(v[k]);
            auto &b = *person(v[k - 1]);
            if (a.family == b.family && !gathering)
                continue;
            if (a.pa || b.pa) {
                auto x = lineage(a), y = lineage(b);
                bool related = false;
                for (int id : x)
                    if (id && std::find(y.begin(), y.end(), id) != y.end())
                        related = true;
                if (related)
                    continue;
            }
            {
                a.mate = b.id;
                b.mate = a.id;
            }
        }
    }
    people.insert(people.end(), children.begin(), children.end());
    reap();
}
void World::reap() {
    auto deaths = std::erase_if(people, [&](auto &a) {
        if (a.hp > 0)
            return false;
        familyIndex.insert(a.id, int(dead.size()));
        delegates.remove(a.id);
        returning.remove(a.id);
        dead.push_back({a.id, a.race, a.pa, a.pb, a.family, a.born, day, a.gen});
        if (a.id == controlled)
            controlled = 0;
        return true;
    });
    while (dead.size() > 120000) {
        dead.erase(dead.begin(), dead.begin() + 5000);
        familyIndex.clear();
    }
    census();
    if (!deaths)
        return;
    for (auto &a : people)
        if (a.mate && !person(a.mate))
            a.mate = 0;
}
void World::ecology() {
    for (int i = 0; i < min(n * n / 220, 3000); i++) {
        int p = rnd(n * n);
        auto &t = map[p];
        if (!t.land() || t.road)
            continue;
        if (t.g == Swamp && t.m < 42) {
            t.g = Plain;
            mark(p);
        }
        if (t.g == Plain && temp(p) > 75 && t.m < 20) {
            t.g = Grassland;
            t.f = min(45, int(t.f));
            mark(p);
        }
        if (t.g == Grassland && t.m > 64 && temp(p) < 70) {
            t.g = Plain;
            t.f = max(55, int(t.f));
            mark(p);
        }
        if (wetSky())
            t.m = min(100, t.m + 7);
        if (weather == 3)
            t.m = max(0, t.m - 6);
        if (t.plant) {
            if (++t.age > 220 || temp(p) > 106 || temp(p) < -22) {
                t.plant = 0;
                t.age = 0;
                mark(p);
            } else if (rules[Spread] && t.age > 50 && t.m > 25 && !rnd(4)) {
                int j = offset(p, rnd(5) - 2, rnd(5) - 2);
                if (j >= 0 && map[j].land() && !map[j].plant && !map[j].road && rnd(100) < map[j].f) {
                    if (t.tree() && !plantingSpace(j))
                        continue;
                    map[j].plant = t.plant;
                    map[j].age = 1;
                    mark(j);
                }
            }
        } else if (rules[Spread] && rnd(1000) < t.f) {
            t.plant = 1 + rnd(3);
            if (t.tree() && !plantingSpace(p))
                t.plant = 1;
            t.age = 0;
            mark(p);
        }
    }
    vector<Beast> kids;
    QHash<int, int> prey;
    array<int, 11> density{};
    for (auto &b : beasts)
        density[b.type]++;
    for (int i = 0; i < int(beasts.size()); i++)
        if (beasts[i].type < 4)
            prey[(beasts[i].pos / n / 5) * n + (beasts[i].pos % n / 5)] = i;
    for (auto &b : beasts) {
        if (b.energy <= 0)
            continue;
        b.prev = b.pos;
        b.age++;
        bool aquatic = b.type == 8, pred = b.type >= 4 && b.type <= 6;
        if (!rnd(season() == 3 ? 2 : 3))
            b.energy--;
        if (pred) {
            int j = prey.value((b.pos / n / 5) * n + (b.pos % n / 5), -1);
            if (j >= 0 && beasts[j].energy > 0 && b.energy < 75) {
                b.pos = walk(b.pos, beasts[j].pos);
                if (dist(b.pos, beasts[j].pos) <= 1) {
                    beasts[j].energy = 0;
                    b.energy = 105;
                }
                continue;
            }
        }
        if (!rnd(2)) {
            int best = b.pos, score = -1000;
            for (int k = 0; k < 4; k++) {
                int p = offset(b.pos, rnd(3) - 1, rnd(3) - 1);
                if (p < 0 || !(aquatic ? map[p].water()
                                       : (b.type == 7 || b.type == 10 ? map[p].land() : map[p].walk())))
                    continue;
                int v = (b.type < 4 && prey.contains((p / n / 5) * n + (p % n / 5)) ? 6 : 0) +
                        (b.type == 9 && map[p].g == Desert ? 15 : 0) + rnd(30) -
                        abs(temp(p) - (b.type == 9 ? 75 : 46)) +
                        (map[p].plant && !pred && b.energy < 75 ? 40 : 0);
                if (v > score) {
                    score = v;
                    best = p;
                }
            }
            b.pos = best;
        }
        auto &t = map[b.pos];
        if (aquatic != t.water())
            b.energy -= 12;
        if (!pred && b.energy < 80 && ((aquatic && t.water()) || t.plant)) {
            b.energy += 17;
            if (t.plant && !rnd(6)) {
                t.plant = 0;
                mark(b.pos);
            }
        }
        if (rules[Breed] && density[b.type] < max(8, min(900, n * n / (aquatic ? 270 : 600))) &&
            b.energy > 60 && b.age > 60 && rnd(420) < (pred ? 1 : 2) &&
            beasts.size() + kids.size() < size_t(min(9000, n * n / 80))) {
            density[b.type]++;
            kids.push_back({next++, b.pos, b.pos, b.type, 65, 0});
            b.energy -= 19;
        }
    }
    std::erase_if(beasts, [](auto &b) { return b.energy <= 0 || b.age > 720; });
    beasts.insert(beasts.end(), kids.begin(), kids.end());
}
void World::collect() {
    Sample h{};
    h.day = day;
    h.value[0] = people.size();
    for (auto &a : people)
        h.value[a.race + 1]++;
    for (auto &t : towns) {
        if (t.count) {
            h.value[5] += t.state;
            h.value[6]++;
            h.value[9] += t.wealth;
            h.value[12] += std::popcount(unsigned(t.tech));
        }
        for (int i = 0; i < Resources; i++) {
            h.stock[i] += t.stock[i];
            h.made[i] += t.made[i];
            h.used[i] += t.used[i];
        }
        t.made = {};
        t.used = {};
    }
    h.value[7] = births;
    births = 0;
    h.value[8] = history.empty() ? 0 : h.value[0] - history.back().value[0];
    h.value[10] = beasts.size();
    for (int i = 0; i < 256; i++)
        h.value[11] += temp(hash32(i) % map.size());
    h.value[11] = h.value[11] / 256 - 35;
    h.value[13] = links.size();
    history.push_back(h);
    if (history.size() > 8000)
        history.erase(history.begin(), history.begin() + 400);
    if (h.value[0] >= record + 25) {
        record = h.value[0];
        event(Record, -1, record);
    }
}

void World::disaster(int p, bool lava) {
    if (p < 0 || p >= n * n)
        return;
    int r = lava ? 5 : 3;
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            int j = offset(p, x, y);
            if (j < 0 || map[j].road || x * x + y * y > r * r - rnd(4))
                continue;
            auto &u = map[j];
            if (lava) {
                if (u.water())
                    continue;
                u.g = (abs(x) + abs(y) < 3 ? Lava : Hill);
                u.t = 92;
                u.m = 8;
                u.f = 5;
                u.plant = 0;
                if (rnd(4) == 0) {
                    u.ore = Iron;
                    u.qty = 12 + rnd(47);
                }
            } else {
                if (!u.land() || u.h > 58)
                    continue;
                u.g = Swamp;
                u.m = 100;
                u.f = 90;
                u.plant = 0;
            }
            mark(j);
        }
    event(lava ? Eruption : Flood, -1, 0, p);
    std::erase_if(links, [this](auto &l) {
        if (l.sea)
            return false;
        for (int j : l.route)
            if (!map[j].land())
                return true;
        return false;
    });
}
void World::tick() {
    day++;
    advanceHazards();
    forecast();
    transport();
    streets();
    if (rules[Weather] && day % Year == 1) {
        for (int i = 0; i < 256; i++) {
            int p = rnd(n * n);
            auto &u = map[p];
            if (weather == 4 && u.land() && u.h < 55 && !u.road) {
                disaster(p, false);
                break;
            }
            if (u.g == Lava && !rnd(9)) {
                disaster(p, true);
                break;
            }
        }
    }
    ecology();
    citizens();
    economy();
    for (auto &l : links)
        sail(l);
    if (day % 12 == 0)
        politics();
    else if (!rules[Conflict] || laws[Pacifist])
        enforce();
    seafaring();
    assignBuildings();
    if (day % Year == 0)
        collect();
}

// Keep existing valid reservations first. Vacancy lists are local to each town.
// Assignment is deterministic in ID order, even after loading an overfull house.
void World::assignBuildings(bool allocate) {
    for (auto &t : towns) {
        t.homeless = t.housing = 0;
        t.residents.assign(t.houses.size(), 0);
        t.workers.assign(t.houses.size(), 0);
        t.vacancies.clear();
        for (auto &v : t.openings)
            v.clear();
    }
    for (auto &a : people) {
        if (a.town < 0 || a.town >= int(towns.size())) {
            a.home = a.workplace = -1;
            a.inside = a.commute = 0;
            continue;
        }
        auto &t = towns[a.town];
        int n = t.houses.size();
        int i = a.home, j = a.workplace;
        if (i < 0 || i >= n || entrance(t.houses[i].pos) < 0 || t.residents[i] >= t.houses[i].capacity()) {
            a.home = -1;
            a.inside = a.commute = 0;
        } else {
            ++t.residents[i];
            if (dist(a.pos, t.houses[i].pos) > 1 || !map[a.pos].walk() || a.id == controlled)
                a.inside = 0;
        }
        if (j < 0 || j >= n || entrance(t.houses[j].pos) < 0 || t.houses[j].profession() != a.job ||
            t.workers[j] >= t.houses[j].jobs())
            a.workplace = -1;
        else
            ++t.workers[j];
    }
    if (allocate) {
        // Couples and dependent children can join relatives without displacing other residents.
        for (auto &a : people) {
            if (a.town < 0 || a.home < 0 || a.inside || a.commute)
                continue;
            int relative = a.job == Child ? (a.pa ? a.pa : a.pb) : a.mate;
            if (!relative)
                continue;
            auto *kin = person(relative);
            if (!kin || kin->town != a.town || kin->home < 0 || kin->home == a.home)
                continue;
            auto &t = towns[a.town];
            if (t.residents[kin->home] < t.houses[kin->home].capacity() &&
                entrance(t.houses[kin->home].pos) >= 0) {
                --t.residents[a.home];
                a.home = kin->home;
                ++t.residents[a.home];
            }
        }
    }
    for (auto &t : towns)
        for (int i = int(t.houses.size()) - 1; i >= 0; --i) {
            auto &h = t.houses[i];
            t.housing += h.capacity();
            if (entrance(h.pos) < 0)
                continue;
            if (h.capacity() > t.residents[i])
                t.vacancies.push_back(i);
            if (h.jobs() > t.workers[i])
                t.openings[h.profession()].push_back(i);
        }
    if (!allocate) {
        for (auto &a : people)
            if (a.town >= 0 && a.home < 0)
                towns[a.town].homeless++;
        return;
    }
    // Check candidate routes without allocating a hash table and reconstructing a
    // path for every vacancy. Keep the same four-way order and search budget as path().
    vector<u8> visited;
    vector<int> route;
    auto reachable = [&](int from, int door) {
        if (visited.empty())
            visited.resize(map.size());
        for (int p : route)
            visited[p] = 0;
        route.clear();
        route.push_back(from);
        visited[from] = 1;
        for (int j = 0; j < int(route.size()) && j < 1500; j++) {
            int p = route[j];
            if (p == door)
                return true;
            for (int d : {1, -1, n, -n}) {
                int q = p + d;
                if (q < 0 || q >= n * n || visited[q] || dist(p, q) > 1 || !map[q].walk())
                    continue;
                visited[q] = 1;
                route.push_back(q);
            }
        }
        return false;
    };
    for (auto &a : people) {
        if (a.town < 0 || a.town >= int(towns.size()))
            continue;
        auto &t = towns[a.town];
        if (a.home < 0) {
            auto &v = t.vacancies;
            while (!v.empty() && t.residents[v.back()] >= t.houses[v.back()].capacity())
                v.pop_back();
            if (v.empty())
                ++t.homeless;
            else {
                a.home = v.back();
                for (int id : {a.mate, a.pa, a.pb})
                    if (id)
                        if (auto *p = person(id); p && p->town == a.town && p->home >= 0 &&
                                                  t.residents[p->home] < t.houses[p->home].capacity() &&
                                                  entrance(t.houses[p->home].pos) >= 0) {
                            a.home = p->home;
                            break;
                        }
                ++t.residents[a.home];
            }
        }
        if (a.workplace < 0 && a.job >= 0 && a.job < Child) {
            auto &v = t.openings[a.job];
            if (!v.empty()) {
                auto cost = [&](int i) {
                    return dist(a.home < 0 ? a.pos : t.houses[a.home].pos, t.houses[i].pos) +
                           12 * t.workers[i] / t.houses[i].jobs();
                };
                auto best =
                    std::min_element(v.begin(), v.end(), [&](int i, int j) { return cost(i) < cost(j); });
                int i = *best;
                if (t.houses[i].pos == a.avoid)
                    continue;
                int door = entrance(t.houses[i].pos, a.pos);
                if (door < 0 || (dist(a.pos, door) > 1 && !reachable(a.pos, door)))
                    continue;
                a.workplace = i;
                if (++t.workers[i] >= t.houses[i].jobs())
                    v.erase(best);
            }
        }
    }
}
