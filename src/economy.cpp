#include "world.h"
void World::work(Person &a, Town &t) {
    if (a.job == Builder && !a.amount && !spans.empty() && buildSpan(a, t))
        return;
    if (a.amount) {
        if (a.act != Hauling)
            a.last = -1;
        a.act = Hauling;
        if (a.goal < 0 || !map[a.goal].land()) {
            a.goal = t.pos;
            int closest = dist(a.pos, t.pos) + 4;
            int facility = a.cargo == Wood                                          ? Mill
                           : a.cargo == Stone || a.cargo == Iron || a.cargo == Gems ? Mine
                                                                                    : Market;
            for (auto &h : t.houses)
                if (h.kind == Store || h.kind == facility || h.kind == Farm) {
                    if (h.kind == Farm && a.job != Farmer)
                        continue;
                    int d = dist(h.pos, a.pos);
                    if (d < closest) {
                        closest = d;
                        a.goal = h.pos;
                    }
                }
        }
        a.pos = approach(a, a.goal, 1);
        if (dist(a.pos, a.goal) <= 1) {
            t.add(a.cargo, a.amount);
            a.amount = 0;
            a.goal = -1;
            a.blocked = 0;
        } else if (a.pos == a.prev && ++a.blocked >= 5) {
            a.blocked = 0;
            // Isolated outposts can leave parcels for a local collector.
            if (dist(a.pos, t.pos) <= 4) {
                t.add(a.cargo, a.amount);
                a.amount = 0;
            }
            a.goal = -1;
        }
        return;
    }
    if (a.goal < 0 && a.taskEnd > day && a.avoid >= 0) {
        a.act = Seeking;
        return;
    }
    a.act = Working;
    int jobSite = t.site;
    if (a.job == Builder && !t.homeless && (t.site < 0 && t.labor >= 12)) {
        int lamp = lampTask(a.town);
        if (lamp >= 0 && lamp != a.avoid)
            jobSite = lamp;
    }
    if (a.goal < 0 || !map[a.goal].land() || (a.job == Builder && jobSite >= 0 && a.goal != jobSite)) {
        a.goal = t.pos;
        a.taskEnd = 0;
        int best = -100;
        int range = a.job == Scout ? 16 : a.job == Miner || a.job == Logger ? 10 : 6;
        for (int k = 0; k < 8; k++) {
            int j = offset(t.pos, rnd(2 * range + 1) - range, rnd(2 * range + 1) - range);
            if (j < 0 || !map[j].land() || map[j].road == 3)
                continue;
            auto &u = map[j];
            int v = (j == a.avoid ? -90 : 0) + rnd(15) - dist(j, a.pos) - min(12, int(traffic[j]) * 4) +
                    (a.job == Logger && u.plant >= 2 && u.age >= 15 ? 65
                     : a.job == Miner && u.qty                      ? 65
                     : a.job == Farmer                              ? u.f
                                                                    : 0);
            if (v > best) {
                best = v;
                a.goal = j;
            }
        }
        if (a.job == Logger || a.job == Miner) {
            int score = INT_MAX;
            for (int dy = -10; dy <= 10; ++dy)
                for (int dx = -10; dx <= 10; ++dx) {
                    int q = offset(a.pos, dx, dy);
                    if (q < 0 || q == a.avoid || dist(q, t.pos) > 18 || map[q].road || !map[q].land())
                        continue;
                    if (a.job == Logger ? (!map[q].tree() || map[q].age < 15) : !map[q].qty)
                        continue;
                    int cost = dist(q, a.pos) * 4 + int(hash32(q + a.id) % 7);
                    if (cost < score && entrance(q) >= 0) {
                        score = cost;
                        a.goal = q;
                    }
                }
        }
        if (a.job == Builder && jobSite >= 0)
            a.goal = jobSite;
        if (a.job != Miner && a.job != Logger && a.workplace >= 0 && a.workplace < int(t.houses.size()) &&
            t.houses[a.workplace].profession() == a.job && t.houses[a.workplace].pos != a.avoid &&
            (a.job != Farmer || rnd(4) != 0))
            a.goal = t.houses[a.workplace].pos;
    }
    int reach = map[a.goal].tree() || map[a.goal].road == 3 || a.goal == jobSite ? 1 : 0;
    if (dist(a.pos, a.goal) > reach) {
        a.pos = approach(a, a.goal, reach);
        if (a.pos == a.prev)
            a.blocked++;
        else
            a.blocked = 0;

        if (a.blocked >= 4) {
            a.avoid = a.goal;
            if (a.workplace >= 0 && a.workplace < int(t.houses.size()) && t.houses[a.workplace].pos == a.goal)
                a.workplace = -1;
            a.goal = -1;
            a.blocked = 0;
            a.taskEnd = day + 2;
            return;
        }
        if (a.goal < 0 || dist(a.pos, a.goal) > reach)
            return;
    }
    a.blocked = 0;
    if (a.taskEnd <= day) {
        a.taskEnd = day + 2 + int(a.pos != a.prev) + (a.id % 2);
        return;
    }
    if (day + 1 < a.taskEnd)
        return;
    a.taskEnd = 0;
    a.avoid = -1;
    int resource = a.goal;
    a.goal = -1;
    auto &u = map[resource];
    int power = 1 + (a.trait == 1 || a.trait == 8 || a.gift || a.skill > 75 || t.stock[Tools] > 10 ||
                     (a.trait == 10 && !rnd(3)));
    if (a.trait == 2 && !rnd(3))
        return;
    if (!rnd(10))
        a.skill = min(a.skill + 1, 100);
    auto carry = [&](int i, int q) {
        a.cargo = i;
        a.amount = q;
        a.goal = -1;
    };
    switch (a.job) {
    case Farmer: {
        bool plot = map[resource].road == 3 && std::any_of(t.houses.begin(), t.houses.end(), [&](auto &h) {
                        return h.kind == Farm && h.pos == resource;
                    });
        if (plot) {
            auto *crop = fieldAt(resource);
            if (!crop) {
                fields.push_back({resource, 0, day});
                crop = &fields.back();
            }
            if (localTemp(resource) < 1 && season() == 3)
                break;
            if (crop->stage < 2) {
                if (crop->stage == 0 || crop->last < day) {
                    ++crop->stage;
                    crop->last = day;
                }
                break;
            }
            if (crop->stage == 2)
                break;
            crop->stage = 0;
            crop->last = day;
        }

        int value = (u.f * 2 + u.m) / 3 + (t.b[Farm] ? 25 : 0) + (t.knows(Agriculture) ? 13 : 0) +
                    (a.race == 1 ? 14 : 0) + t.b[Well] * 8 +
                    (wetSky()       ? 16
                     : weather == 3 ? -35
                                    : 0);
        if (temp(a.pos) < 8 || temp(a.pos) > 94)
            value /= 3;
        if (weather == 4 && u.g == Swamp)
            value /= 3;
        if (rnd(110) < max(18, value))
            carry((plot ? hash32(resource) % 3 : rnd(3)) ? Grain : Veg,
                  (1 + power + (t.b[Farm] > 1)) * (plot ? 4 : 1));
        break;
    }
    case Logger:
        if (u.plant >= 2 && u.age >= 15) {
            carry(Wood, 4 + power + t.b[Mill] * 2);
            u.plant = 0;
            mark(resource);
        } else if (!rnd(3) && rules[Spread] && u.f > 10 && !u.road) {
            // Plant beside the worker, never under an arriving resident.
            for (int d : {1, -1, n, -n}) {
                int q = resource + d;
                if (q < 0 || q >= n * n || dist(q, resource) != 1 || !map[q].walk() || map[q].road ||
                    map[q].plant || !plantingSpace(q))
                    continue;
                map[q].plant = 3;
                map[q].age = 0;
                mark(q);
                break;
            }
        }
        break;
    case Miner:
        if (u.qty) {
            int q = min<int>(u.qty, power + (t.race == 2 ? 3 : 1) + t.b[Mine]);
            u.qty -= q;
            carry(u.ore, q);
            mark(resource);
        } else if (u.h > 53 && !rnd(3)) {
            u.h--;
            carry(Stone, 2 + t.b[Mine]);
            mark(resource);
        }
        break;
    case Builder:
        if (resource != t.site && installLamp(a.town, resource))
            break;
        if (t.site >= 0 && dist(a.pos, t.site) > 1)
            break;
        t.labor += power + (t.knows(Engineering) ? 2 : 0) + (a.trait == 11);
        break;
    case Fisher:
        if (t.b[Port] && !snowfall() && std::any_of(t.houses.begin(), t.houses.end(), [&](auto &h) {
                return h.kind == Port && dist(a.pos, h.pos) <= 1;
            }))
            carry(Fish, power + 1);
        break;
    case Maker:
        if (t.b[Workshop] && t.stock[Iron] && t.stock[Wood] && t.stock[Tools] < t.count) {
            t.spend(Iron, 1);
            t.spend(Wood, 1);
            t.add(Tools, 1 + t.knows(Metal));
        } else if (t.stock[Veg] > 5 && t.spend(Veg, 2))
            t.add(Cloth, 1);
        break;
    case Trader:
        if (t.b[Market] && t.stock[Cloth] > 3 && t.spend(Cloth, 1))
            t.wealth = min(1000000, t.wealth + 1);
        break;
    case Scout:
        if (u.plant == 6 || u.plant == 7) {
            carry(Food, 2);
            u.plant = 0;
            mark(resource);
        } else if (u.g >= Fairy && u.plant) {
            carry(Mana, 1);
            u.plant = 0;
            mark(resource);
        }
        break;
    case Scholar:
        if (rules[Science] && t.tech < 1023)
            t.research += power + t.b[Library] + t.b[School] + (a.trait == 0);
        break;
    case Doctor:
        if (t.b[Hospital] && t.stock[Food] > t.count)
            a.hp = min(100, a.hp + 5);
        break;
    case Guard:
        if (t.unrest > 0 && !rnd(a.trait == 5 ? 3 : 6))
            t.unrest--;
        break;
    case King:
        t.labor++;
        break;
    }
}
void World::build(int i) {
    auto &t = towns[i];
    if (t.plan < 0) {
        if (t.houses.size() >= 256)
            return;
        int k = -1;
        // Reuse construction crews first for housing, then reserve space for incoming supplies.
        bool rebuilding = false;
        for (auto e = log.rbegin(); e != log.rend() && day - e->day <= Year * 3; ++e)
            if (e->kind == Damage && (e->arg >> 19) > 0 && dist(e->pos, t.pos) < 12) {
                rebuilding = true;
                break;
            }
        if (rebuilding && t.labor < 60 && t.stock[Tools] > 5 && t.count >= 10) {
            t.spend(Tools, 1);
            t.labor += min(4, t.count / 10);
        }
        if (day && (t.homeless || (rebuilding && t.labor >= 60)) && t.knows(Masonry) && t.stock[Wood] >= 10 &&
            t.stock[Stone] >= 10 && t.labor >= 60) {
            for (auto &b : t.houses)
                if (b.kind == House && b.level < 3) {
                    t.spend(Wood, 10);
                    t.spend(Stone, 10);
                    t.labor -= 60;
                    ++b.level;
                    ++t.b[House];
                    return;
                }
        }
        if (!t.b[Farm])
            k = Farm;
        else if (t.homeless || t.beds() < t.count + 2 || !t.b[House])
            k = House;
        else {
            for (auto j : {Store, Well, Mill, Mine, Workshop, Market, Port, Library, Temple, School, Hospital,
                           Palace, Garden}) {
                if (t.b[j] || (j == Port && !t.knows(Navigation)) ||
                    (j == Palace && (!t.state || t.count < 50)) || (j == Hospital && !t.knows(Medicine)) ||
                    (j == School && !t.knows(Education)))
                    continue;
                if (j == Port) {
                    bool coast = false;
                    for (int x = -8; x <= 8; x++)
                        for (int y = -8; y <= 8; y++) {
                            int p = offset(t.pos, x, y);
                            if (p >= 0 && map[p].water())
                                coast = true;
                        }
                    if (!coast)
                        continue;
                }
                k = j;
                break;
            }
            // Expand busy workplaces when the town can afford a second site.
            // Jobs are limited per level, not per town.
            if (k < 0 && day && t.stock[Wood] >= 12 && t.stock[Stone] >= 6) {
                array<int, Child + 1> demand{};
                for (auto &resident : people)
                    if (resident.town == i)
                        ++demand[resident.job];
                for (int type : {Farm, Mill, Mine, Workshop, Market, Hospital, Library}) {
                    HouseData site{0, type};
                    if (!t.b[type])
                        continue;
                    int seats = t.b[type] * site.jobs();
                    if (type == Library)
                        seats += t.b[School] * site.jobs();
                    if (demand[site.profession()] > seats) {
                        k = type;
                        break;
                    }
                }
            }
            if (k < 0 && t.b[Farm] < 1 + t.count / 28)
                k = Farm;
            // Add storage when harvested supplies risk spoilage.
            int limit = 60 + t.count * 3 + t.b[Store] * 180;
            // Salvaged materials and food compete for covered space during reconstruction.
            bool crowded =
                rebuilding &&
                t.stock[Wood] + t.stock[Stone] + t.stock[Food] + t.stock[Grain] + t.stock[Tools] > limit;
            if (k < 0 && day && t.stock[Wood] >= 18 && t.stock[Stone] >= 10 &&
                (crowded || t.stock[Grain] > limit || t.stock[Wood] > limit || t.stock[Food] >= limit))
                k = Store;
            if (k < 0 && t.beds() < t.count + 8)
                k = House;
            if (k < 0) {
                if (t.knows(Masonry) && t.labor >= 60 && t.stock[Stone] > 22 && t.stock[Wood] > 22)
                    for (auto &h : t.houses)
                        if (h.level < 3) {
                            t.spend(Stone, 10);
                            t.spend(Wood, 10);
                            t.labor -= 60;
                            h.level++;
                            t.b[h.kind]++;
                            break;
                        }
                return;
            }
        }
        int best = -1000000, j = -1;
        int radius = min(28, 5 + int(sqrt(t.houses.size()) * 2));
        for (int x = -radius; x <= radius; x++)
            for (int y = -radius; y <= radius; y++) {
                int p = offset(t.pos, x, y);
                if (p < 0 || !map[p].land() || map[p].road || map[p].tree() || (!x && !y) ||
                    (!traffic.empty() && traffic[p]))
                    continue;
                int d = dist(t.pos, p);
                if (k == Port) {
                    bool ok = false;
                    for (int s : {1, -1, n, -n})
                        if (p + s >= 0 && p + s < n * n && dist(p, p + s) == 1 && map[p + s].water())
                            ok = true;
                    if (!ok)
                        continue;
                }
                bool busy = false;
                for (auto &h : t.houses)
                    if (dist(p, h.pos) < 3) {
                        busy = true;
                        break;
                    }
                if (busy || entrance(p) < 0)
                    continue;
                int street = 0;
                for (int s : {1, -1, n, -n})
                    if (p + s >= 0 && p + s < n * n && map[p + s].road == 1)
                        street = 16;
                int zone = k == Farm                                 ? 0
                           : k == House                              ? 1
                           : k == Workshop || k == Mine || k == Mill ? 2
                           : k == Market || k == Store               ? 3
                           : k == Port                               ? 4
                           : k == Palace                             ? 5
                                                                     : 6;
                double angle = (t.pos % 100) * .29 + zone * 2.39;
                int radial = zone == 0 ? 7 : zone == 2 ? 5 : zone == 1 ? 4 : 2;
                int score = street - d * 6 -
                            int(abs(x - cos(angle) * radial) + abs(y - sin(angle) * radial)) * 5 -
                            abs(int(map[p].h) - map[t.pos].h) * 2 + int(hash32(p + t.custom) % 27) +
                            (k == Farm                    ? map[p].f
                             : k == House && map[p].plant ? 22
                             : k == Mine && map[p].qty    ? 70
                                                          : 0) +
                            rnd(7);
                if (score > best) {
                    best = score;
                    j = p;
                }
            }
        if (j < 0)
            return;
        t.frame = 0;
        t.site = j;
        t.plan = k;
    }
    int k = t.plan, p = t.site;
    if (!map[p].land() || map[p].road == 3 || std::any_of(temporary.begin(), temporary.end(), [&](auto &e) {
            return e.kind == Wildfire && e.pos == p;
        })) {
        t.plan = t.site = -1;
        return;
    }
    if (!traffic.empty() && traffic[p] && t.frame > 0)
        return;
    if (map[p].tree() || (!traffic.empty() && traffic[p])) {
        t.plan = t.site = -1;
        return;
    }
    int cost = k == House || k == Farm ? 6 : k == Palace ? 22 : 9;
    int clay = min(t.bricks, cost / 3);
    cost -= clay;
    int stone = k == Farm ? 0 : cost / 2;
    if (t.stock[Wood] < cost || t.stock[Stone] < stone || t.labor < cost * 2)
        return;
    auto route = street(t.pos, p, false);
    if (route.empty()) {
        t.site = t.plan = -1;
        return;
    }
    if (day && k == House && t.count >= 12 && !t.homeless && t.frame == 1) {
        bool assigned = false, present = false;
        for (auto &a : people)
            if (a.town == i && a.job == Builder && !aboard.contains(a.id)) {
                assigned = true;
                if (dist(a.pos, p) <= 1 && a.act == Working)
                    present = true;
            }
        if (assigned && !present)
            return;
    }
    if (day && k == House && t.frame < 2) {
        ++t.frame;
        return;
    }
    t.frame = 0;
    t.bricks -= clay;
    t.spend(Wood, cost);
    t.spend(Stone, stone);
    t.labor -= cost * 2;
    t.b[k]++;
    t.houses.push_back({p, k});
    map[p].plant = 0;
    map[p].road = 3;
    int front = offset(p, 0, 1);
    if (front >= 0 && map[front].tree()) {
        map[front].plant = 0;
        mark(front);
    }
    mark(p);
    for (int cur : route) {
        auto &u = map[cur];
        if (u.road || u.g == Peak || u.g == Lava)
            continue;
        if (u.water())
            continue;
        u.road = 1;
        t.b[Road]++;
        u.plant = 0;
        mark(cur);
    }
    if (k == Palace || k == Port)
        event(Monument, i, k);
    t.plan = t.site = -1;
}
void World::economy() {
    for (int i = 0; i < int(towns.size()); i++) {
        auto &t = towns[i];
        if (!t.count) {
            if (t.state) {
                loseCapital(i);
                event(Lost, i);
            }
            continue;
        }
        int store = 60 + t.count * 3 + t.b[Store] * 180;
        if (t.b[Mill]) {
            int bake = min({t.flour, 2 * t.b[Mill], max(0, (store - t.stock[Food]) / 2)});
            t.flour -= bake;
            t.add(Food, bake * 2);
            int grind = min({t.stock[Grain], 2 * t.b[Mill], max(0, 30 - t.flour)});
            t.spend(Grain, grind);
            t.flour += grind;
        }
        if (t.knows(Masonry) && t.bricks < 18 && t.stock[Wood] > 12 && t.spend(Clay, 2)) {
            t.spend(Wood, 1);
            t.bricks += 3;
        }
        if (t.recovery > day && day % 6 == 0)
            t.unrest = max(0, t.unrest - 2);
        for (int k : {Fish, Grain, Veg}) {
            int q = min(t.stock[k], max(0, store - t.stock[Food]));
            if (q) {
                t.spend(k, q);
                t.add(Food, q);
            }
        }
        if (day % 12 == 0) {
            for (int j = 0; j < Resources; j++)
                if (t.stock[j] > store * 2)
                    t.spend(j, (t.stock[j] - store * 2 + 1) / 2);
            if (t.stock[Food] > store / 2)
                t.spend(Food, t.stock[Food] / 30);
            bool poor = t.stock[Food] < t.count / 2 && rules[Hunger];
            if (poor && !t.crisis)
                event(Shortage, i);
            t.crisis = poor;
            t.unrest = clamp(t.unrest + (poor ? 16 : -3), 0, 100);
            if (day % Year == 0 && t.b[Temple] && t.stock[Food] > t.count * 3 && t.spend(Food, t.count)) {
                t.unrest = max(0, t.unrest - 20);
                if (day % (Year * 10) == 0)
                    event(Festival, i);
            }
        }
        if (!t.state && t.realm == i && t.count >= 12 && rules[States]) {
            registerRealm(i);
            event(Kingdom, i);
        }
        if (t.b[Market] && day % Year == 0) {
            for (int k : {Gold, Gems})
                if (t.spend(k, 1))
                    t.wealth = min(1000000, t.wealth + (k == Gold ? 10 : 20));
        }
        if (t.state && !person(t.leader)) {
            Person *best = nullptr;
            int rank = -1;
            for (auto &a : people)
                if (a.town == i && a.job != Child) {
                    int strength = a.skill + (t.leader && (a.pa == t.leader || a.pb == t.leader) ? 150 : 0);
                    if (strength > rank) {
                        rank = strength;
                        best = &a;
                    }
                }
            if (best) {
                for (auto &r : crowns)
                    if (r.city == i && r.end < 0)
                        r.end = day;
                if (crowns.size() >= 16384)
                    std::erase_if(crowns, [&](auto &r) { return r.end >= 0 && r.end < day - 48; });
                if (crowns.size() < 16384)
                    crowns.push_back({i, best->id, best->family, day});
                t.leader = best->id;
                best->job = King;
                best->appointed = day;
                event(Crowned, i, best->id);
            }
        }
        if (t.count && day % 3 == 0) {
            t.labor = min(800, t.labor + 1);
            build(i);
        }
        if (rules[Science] && t.tech < 1023) {
            t.research += fast;
            int cost = (75 + std::popcount(unsigned(t.tech)) * 48) / fast;
            constexpr int deps[]{0, 0, 2, 1, 1, 2, 8, 6, 32, 72};
            if (t.research >= cost) {
                int best = -1, score = -1;
                for (int k = 0; k < Techs; k++)
                    if (!t.knows(k) && (t.tech & deps[k]) == deps[k]) {
                        int rank = rnd(8) +
                                   (array<int, 4>{Commerce, Magic, Metal, Engineering}[t.race] == k ? 9 : 0);
                        if (rank > score) {
                            best = k;
                            score = rank;
                        }
                    }
                if (best >= 0) {
                    t.tech |= 1 << best;
                    t.research -= cost;
                    event(Discovery, i, best);
                }
            }
        }
        if (t.custom == 1 && day % 12 == 0 && rules[Spread]) {
            int j = offset(t.pos, rnd(15) - 7, rnd(15) - 7);
            if (plantingSpace(j) && !map[j].plant) {
                map[j].plant = 6;
                map[j].age = 1;
                mark(j);
            }
        }
        if (t.knows(Magic) && day % 12 == 0 && t.spend(Mana, 1)) {
            for (auto &a : people)
                if (a.town == i)
                    a.hp = min(100, a.hp + 4);
        }
        if (day % 12 == 0 && t.stock[Tools] > 0 && t.count > 5)
            t.spend(Tools, min(t.stock[Tools], 1 + t.count / 90));
        if (t.b[Hospital] && day % 12 == 0)
            for (auto &a : people)
                if (a.town == i && a.hunger < 70)
                    a.hp = min(100, a.hp + 2);
    }
}
void World::settle(int i) {
    auto &t = towns[i];
    if (int(towns.size()) >= min(96, n / 3 + 1) || t.count < 52 || day - t.lastColony < Year * 8 ||
        t.stock[Food] < 100 || t.stock[Wood] < 40 || t.stock[Stone] < 24)
        return;
    t.lastColony = day;
    for (int k = 0; k < 18; k++) {
        int j = offset(t.pos, rnd(101) - 50, rnd(101) - 50);
        if (j < 0 ||
            std::any_of(
                towns.begin(), towns.end(), [&](auto &u) { return dist(j, u.pos) < 19; }) ||
            near(j, 21) >= 0 || !map[j].land() || map[j].f < 34)
            continue;
        bool sailed = path(t.pos, j, false, 4500).empty();
        if (sailed)
            continue;
        int dest = towns.size(), race = t.race, r = t.realm;
        t.spend(Food, 65);
        t.spend(Wood, 36);
        t.spend(Stone, 24);
        t.spend(Tools, min(5, t.stock[Tools]));
        found(j, race, 0);
        towns[dest].stock[Tools] = 0;
        towns[dest].realm = r;
        recordChange(dest, -1, towns[r].polity, Colonisation);
        int count = 0;
        for (auto &a : people)
            if (a.town == i && !onDuty(a.id) && !aboard.contains(a.id) && a.job != King && a.job != Child) {
                if (a.mate)
                    if (auto *m = person(a.mate))
                        m->mate = 0;
                a.town = dest;
                a.moved = day;
                a.pos = a.prev = arrival(j, a.id, 2);
                a.goal = a.workplace = a.home = -1;
                a.inside = a.commute = a.taskEnd = a.blocked = 0;
                a.last = a.avoid = -1;
                a.mate = 0;
                if (++count == 10)
                    break;
            }
        census();
        event(Expedition, dest, i);
        break;
    }
}
void World::sail(Link &l) {
    l.previous = l.leg;
    if (!l.sea && (!rules[Trade] || l.relation < 0 || status(towns[l.a].realm, towns[l.b].realm) == AtWar)) {
        if (l.captain || !l.docked() ||
            std::any_of(l.cargo.begin(), l.cargo.end(), [](int c) { return c > 0; }))
            releaseCargo(l);
        return;
    }
    if (l.route.size() < 2 || !rules[Trade] || l.relation < 0)
        return;
    auto &from = towns[l.direction > 0 ? l.a : l.b];
    auto &to = towns[l.direction > 0 ? l.b : l.a];
    if (!from.count || !to.count || status(from.realm, to.realm) == AtWar)
        return;
    // A ship waits at its berth for the seasonal market.
    if (l.docked() && day % 12 != 1)
        return;
    if (l.sea && l.built && (!from.b[Port] || !to.b[Port]))
        return;
    if (!l.sea || (from.b[Port] && to.b[Port])) {
        if (l.docked() && !l.captain && std::all_of(l.cargo.begin(), l.cargo.end(), [](int c) { return !c; }))
            return;
        if (l.sea && !l.built) {
            if (from.stock[Wood] < 10 || from.stock[Tools] < 1)
                return;
            from.spend(Wood, 10);
            from.spend(Tools, 1);
            l.built = 1;
        }
        if (!l.captain) {
            Person *driver = nullptr;
            int best = INT_MAX;
            for (auto &a : people) {
                if (a.town != (l.direction > 0 ? l.a : l.b) || a.job == Child || a.job == King || a.amount ||
                    onDuty(a.id) || aboard.contains(a.id) || a.id == controlled || a.id == from.leader)
                    continue;
                if (!l.sea && (a.inside || a.commute || (a.job == Builder && a.act == Hauling)))
                    continue;
                int score = dist(a.pos, l.route[l.leg]) + (a.job == Trader ? 0 : 24) + (a.inside ? 12 : 0);
                if (score < best) {
                    driver = &a;
                    best = score;
                }
                if (!score)
                    break;
            }
            if (!driver)
                return;
            l.captain = driver->id;
            aboard.insert(driver->id);
            driver->inside = driver->commute = driver->taskEnd = 0;
            driver->goal = -1;
            driver->act = Hauling;
        }
    }
    int pace =
        l.sea ? (from.knows(Transit) ? 3 : 2) : (1 + int(from.knows(Transit)) + int(pavedAt(l.route[l.leg])));
    if (weather == 4 || weather == Thunderstorm)
        pace = 1;
    for (int i = 0; i < pace; i++) {
        int next = l.leg + l.direction;
        if (next < 0 || next >= int(l.route.size()) || (!l.sea && !map[l.route[next]].walk()) ||
            (l.sea && l.built && next && next + 1 < int(l.route.size()) && !navigable(l.route[next])))
            break;
        bool bridgeStep = !l.sea && (map[l.route[l.leg]].road == 2 || map[l.route[next]].road == 2);
        if (bridgeStep && i > 0)
            break;
        l.leg = next;
        if (bridgeStep)
            break;
    }
    if (auto *a = person(l.captain))
        a->pos = l.route[l.leg];
    if (l.leg != 0 && l.leg != int(l.route.size()) - 1)
        return;
    for (int k = 0; k < Resources; k++) {
        int q = l.cargo[k];
        if (!q)
            continue;
        to.stock[k] = min(1000000, to.stock[k] + q);
        l.moved = min(1000000000, l.moved + q);
        from.wealth = min(1000000, from.wealth + q);
        from.exports += q;
        to.imports += q;
        l.cargo[k] = 0;
    }
    if (auto *a = person(l.captain)) {
        if ((l.direction > 0 ? l.b : l.a) == a->town) {
            a->pos = a->prev = arrival(to.pos, a->id, 3);
            a->goal = -1;
            a->act = Seeking;
            aboard.remove(a->id);
            l.captain = 0;
        }
    }
    l.direction = -l.direction;
}
void World::trade(Link &l) {
    auto &a = towns[l.a];
    auto &b = towns[l.b];
    if (!a.count || !b.count)
        return;
    int relation = status(a.realm, b.realm);
    if (relation == AtWar) {
        l.relation = -70;
        return;
    }
    if (relation == Truce)
        l.relation = max(0, l.relation);
    if (relation == Allied || agreement(a.realm, b.realm))
        l.relation = max(70, l.relation);
    int old = l.relation;
    bool tension =
        dist(a.pos, b.pos) < 14 + (a.count + b.count) / 14 && a.realm != b.realm && a.race != b.race;
    l.relation = clamp(old + (rules[Conflict] && tension && (a.crisis || b.crisis || !a.b[Market]) ? -8
                              : rules[Trade]                                                       ? 3
                                                                                                   : 1),
                       -100, 100);
    if (old > -30 && l.relation <= -30)
        event(Dispute, l.a, l.b);
    if (old < 0 && l.relation >= 0)
        event(Treaty, l.a, l.b);

    if (l.relation < 0) {
        a.unrest = min(100, a.unrest + 3);
        b.unrest = min(100, b.unrest + 3);
        return;
    }
    if (!rules[Trade])
        return;
    int q = 2 + a.b[Market] + b.b[Market] + a.knows(Transit) * 3 + a.knows(Commerce) + b.knows(Commerce) +
            (a.custom == 0 || b.custom == 0);
    if (!l.sea && l.route.size() > 1 && l.docked() && !l.captain &&
        std::all_of(l.cargo.begin(), l.cargo.end(), [](int c) { return !c; })) {
        for (int k = 0; k < Resources; k++) {
            int diff = a.stock[k] - b.stock[k];
            if (abs(diff) < q * 3 ||
                (k == Food && (diff > 0 ? a : b).stock[k] < (diff > 0 ? a : b).count * 2))
                continue;
            l.direction = diff > 0 ? 1 : -1;
            l.previous = l.leg = diff > 0 ? 0 : int(l.route.size()) - 1;
            break;
        }
    }
    for (int k = 0; k < Resources; k++) {
        int delta = a.stock[k] - b.stock[k];
        if (abs(delta) < q * 3)
            continue;
        auto &from = delta > 0 ? a : b;
        auto &to = delta > 0 ? b : a;
        if (k == Food && from.stock[k] < from.count * 2)
            continue;
        if (l.sea || l.route.size() >= 2) {
            if (!l.docked() || (delta > 0) != (l.direction > 0) || l.cargo[k])
                continue;
            int room = l.sea ? 96 : 32;
            for (int carried : l.cargo)
                room -= carried;
            int shipment = min({q * (l.sea ? 4 : 1), abs(delta) / 2, max(0, room)});
            if (k == Food)
                shipment = min(shipment, from.stock[k] - from.count);
            from.stock[k] -= shipment;
            l.cargo[k] = shipment;
        } else if (from.stock[k] >= q && to.stock[k] <= 1000000 - q) {
            from.stock[k] -= q;
            to.stock[k] += q;
            from.exports += q;
            to.imports += q;
            l.moved = min(1000000000, l.moved + q);
            from.wealth = min(1000000, from.wealth + q);
        }
    }
    if (rules[Science] && l.relation >= 60) {
        if (a.tech & ~b.tech)
            b.research += 5;
        if (b.tech & ~a.tech)
            a.research += 5;
    }
    if (laws[Borders] && relation == Allied && l.relation == 100 && a.race == b.race && a.state && b.state &&
        b.count * 3 < a.count && b.crisis) {
        transfer(l.b, a.realm, Merger);
    }
}
void World::politics() {
    std::erase_if(links, [this](auto &l) { return !towns[l.a].count || !towns[l.b].count; });
    int size = towns.size();
    for (int i = 0; i < size; i++) {
        if (!towns[i].count)
            continue;
        if (rules[Migration] && day % Year == 0) {
            settle(i);
            auto &origin = towns[i];
            if ((origin.crisis || origin.unrest >= 55) && origin.count > 4) {
                for (auto &l : links) {
                    int j = l.a == i ? l.b : l.b == i ? l.a : -1;
                    if (j < 0 || l.sea || l.relation < 0)
                        continue;
                    auto &dest = towns[j];
                    if (dest.count >= dest.beds() || dest.stock[Food] < dest.count * 2)
                        continue;
                    int emigrants = 0;
                    for (auto &a : people)
                        if (a.town == i && !onDuty(a.id) && !aboard.contains(a.id) && a.job != King &&
                            (a.hunger > 35 || origin.unrest >= 55) && a.job != Child) {
                            a.town = j;
                            a.moved = day;
                            a.prev = a.pos = arrival(dest.pos, a.id, 3);
                            a.goal = a.workplace = a.home = -1;
                            a.inside = a.commute = a.taskEnd = a.blocked = 0;
                            a.last = a.avoid = -1;
                            if (a.mate) {
                                if (auto *m = person(a.mate))
                                    m->mate = 0;
                                a.mate = 0;
                            }
                            if (++emigrants >= min(4, origin.count / 4))
                                break;
                        }
                    if (emigrants) {
                        census();
                        event(Resettle, j, i);
                        break;
                    }
                }
            }
        }
        auto &t = towns[i];
        if (t.realm != i && rules[States] &&
            (!towns[t.realm].count ||
             (laws[Borders] && !laws[Pacifist] &&
              ((laws[Revolt] && day >= t.recovery && t.unrest >= 55) ||
               (laws[Fragment] && day >= t.recovery && dist(t.pos, towns[t.realm].pos) > 38 && t.count > 50 &&
                (t.crisis || t.unrest > 40 || (t.custom != towns[t.realm].custom && t.unrest > 15))))))) {
            int former = t.realm;
            transfer(i, i, Rebellion);
            if (sovereign(former)) {
                // A coordinated split creates a succession crisis even at long range.
                int rising = 0;
                for (auto &province : towns)
                    if (province.realm == former && !province.state && province.count &&
                        province.unrest >= 55 && province.recovery <= day)
                        ++rising;
                auto &parent = towns[former];
                if (rules[Conflict] && parent.recovery <= day &&
                    (rising >= 2 || (!parent.crisis && dist(parent.pos, t.pos) <= 38 &&
                                     parent.stock[Food] > parent.count)) &&
                    command(former, i, AtWar, 3)) {
                    parent.recovery = day + Year * 3;
                } else {
                    auto &peace = pact(former, i);
                    peace.until = day + Year * 8;
                    peace.score = 20;
                }
            }
        }
        if (!rules[Trade] && !rules[Conflict])
            continue;
        if (day % Year != 12)
            continue;
        int degree = 0;
        for (auto &l : links)
            if (l.a == i || l.b == i)
                degree++;
        if (degree >= 4)
            continue;
        int best = -1, d = 100000;
        for (int j = 0; j < i; j++) {
            auto &b = towns[j];
            if (!b.count)
                continue;
            int rank = dist(t.pos, b.pos) + (day > Year ? rnd(70) : 0);
            if (rank >= d)
                continue;
            if (std::any_of(links.begin(), links.end(), [&](auto &l) { return l.a == i && l.b == j; }))
                continue;
            d = rank;
            best = j;
        }
        if (best < 0 || dist(t.pos, towns[best].pos) > 180)
            continue;
        auto &b = towns[best];
        Link l{i, best, 0, 0, false, {}};
        l.route = path(t.pos, b.pos, false, 24000, true);
        if (l.route.empty() && t.b[Port] && b.b[Port]) {
            int x = t.pos, y = b.pos;
            for (auto &h : t.houses)
                if (h.kind == Port)
                    x = h.pos;
            for (auto &h : b.houses)
                if (h.kind == Port)
                    y = h.pos;
            l.route = path(x, y, true, 100000);
            l.sea = true;
        }
        if (!l.route.empty()) {
            links.push_back(l);
            event(Treaty, i, best);
        }
    }
    council();
    for (auto &l : links)
        trade(l);
}
