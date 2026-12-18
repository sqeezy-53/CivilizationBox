#include "world.h"
namespace {
void restore(World &w, const Recede &patch) {
    if (patch.kind == Wildfire)
        return;
    auto &u = w.map[patch.pos];
    if (u.g != patch.after.g || u.road != patch.after.road)
        return;
    u.g = patch.before.g;
    u.t = patch.before.t;
    u.m = patch.before.m;
    u.f = patch.before.f;
    if (!u.plant)
        u.plant = patch.before.plant;
    u.road = patch.before.road;
    w.mark(patch.pos);
    if (patch.kind == Deluge)
        ++w.revision;
}
} // namespace
bool World::trigger(int kind, int p, int r) {
    if (!timed(kind) || p < 0 || p >= n * n)
        return false;
    // A paused blast has already applied all damage. Only its flash remains.
    if (kind == Pop)
        std::erase_if(hazards, [&](auto &e) { return e.kind == Pop && e.pos == p; });
    if (hazards.size() >= 24) {
        auto flash = std::find_if(hazards.begin(), hazards.end(), [](auto &e) { return e.kind == Pop; });
        if (flash != hazards.end())
            hazards.erase(flash);
    }
    if (hazards.size() >= 24)
        return false;
    hazards.push_back({kind, p, clamp(r, 1, 32)});
    event(Wonder, -1, kind, p);
    if (kind == Pop)
        impact(hazards.back());
    return true;
}
void World::clearHazards(int p, int r) {
    std::erase_if(hazards, [&](auto &e) { return dist(p, e.pos) <= r; });
    std::erase_if(vents, [&](int q) { return dist(p, q) <= r; });
    std::erase_if(temporary, [&](auto &e) {
        if (dist(p, e.pos) > r)
            return false;
        restore(*this, e);
        return true;
    });
}
void World::advanceHazards() {
    if (hazards.empty() && temporary.empty())
        return;
    std::erase_if(temporary, [&](auto &e) {
        if (day < e.until)
            return false;
        restore(*this, e);
        return true;
    });
    for (auto &h : hazards) {
        ++h.age;
        if (h.kind != Pop && h.age >= h.onset())
            impact(h);
        // Once the last lava ring has settled, move a buried plaza to a surviving
        // street or an open spot. Building and delivery routes start at t.pos.
        if (h.kind == Caldera && h.age == h.onset() + 18) {
            for (auto &t : towns) {
                if (!t.count || map[t.pos].g != Lava || dist(h.pos, t.pos) > h.r)
                    continue;
                int best = -1, cost = INT_MAX;
                int limit = h.r + 4;
                for (int y = -limit; y <= limit; y++)
                    for (int x = -limit; x <= limit; x++) {
                        int p = offset(t.pos, x, y);
                        if (p < 0 || !map[p].walk() || map[p].water() || p == t.site)
                            continue;
                        int score = x * x + y * y + (map[p].road ? 0 : 36);
                        if (score >= cost || std::any_of(towns.begin(), towns.end(),
                                                         [&](auto &other) { return p == other.pos; }))
                            continue;
                        best = p;
                        cost = score;
                    }
                if (best < 0)
                    continue;
                t.pos = best;
                t.plan = t.site = -1;
                mark(best);
                ++revision;
            }
        }
    }
    std::erase_if(hazards, [](auto &e) { return e.age >= e.life(); });
    std::erase_if(vents, [&](int p) { return map[p].g != Lava; });
}

void World::impact(const Hazard &h) {
    const int kind = h.kind, phase = h.age - h.onset(), r = h.r;
    const int span = kind == Meteor || kind == Pop ? 1 : kind == Caldera ? 18 : kind == Drought ? 20 : 7;
    bool fire = kind == Wildfire, dry = kind == Drought, frost = kind == Whiteout, flood = kind == Deluge;
    bool pulse = phase % 4 == 0;
    if (!fire && phase >= span && (!pulse || !(dry || frost || flood || kind == Caldera)))
        return;
    if (kind == Caldera && !phase && std::find(vents.begin(), vents.end(), h.pos) == vents.end()) {
        if (vents.size() == 512)
            vents.erase(vents.begin());
        vents.push_back(h.pos);
    }
    if(!phase && !dry && !frost)breakLights(h.pos,r);
    QSet<int> front, hot, ruined, exposed;
    QHash<int, int> harm;
    if (fire) {
        for (auto &e : temporary)
            if (e.kind == Wildfire) {
                hot.insert(e.pos);
                if (e.until == day + 5)
                    front.insert(e.pos);
            }
        if (phase && hot.empty())
            return;
    }
    qint64 food = 0;
    int killed = 0, lost = 0;
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            int p = offset(h.pos, x, y), d = x * x + y * y;
            if (p < 0 || d > r * r + r)
                continue;
            int arrival = int(sqrt(d) * span / (r + 1));
            auto &u = map[p];
            bool core = d <= r * r / 3;
            if (fire) {
                if (hot.contains(p) && !u.land())
                    continue;
                if (hot.contains(p)) {
                    harm[p] = 26;
                    continue;
                }
                if (!u.land() || u.water() || u.road == 1)
                    continue;
                if (phase) {
                    if (!u.plant && u.road != 3)
                        continue;
                    bool connected = false;
                    for (int dx = -1; dx <= 1; dx++)
                        for (int dy = -1; dy <= 1; dy++)
                            connected |= front.contains(offset(p, dx, dy));
                    // Overhanging roofs can ignite across a bare yard, never across a road or water.
                    if (!connected && u.road == 3) {
                        for (int step : {-1, 1})
                            for (int axis : {0, 1}) {
                                int dx = step * axis, dy = step * (1 - axis);
                                int gap = offset(p, dx, dy);
                                if (gap >= 0 && map[gap].land() && !map[gap].road &&
                                    front.contains(offset(p, 2 * dx, 2 * dy)))
                                    connected = true;
                            }
                    }
                    if (!connected)
                        continue;
                } else if (d && (d > 2 || (!u.plant && u.road != 3)))
                    continue;
            } else if (arrival != phase) {
                if (arrival < phase && pulse) {
                    if (kind == Caldera && u.g == Lava)
                        harm[p] = 120;
                    if (flood && u.g == Lake)
                        harm[p] = 14;
                    if ((dry && u.g == Desert) || (frost && u.g == Snow)) {
                        exposed.insert(p);
                        harm[p] = dry ? 0 : 4;
                    }
                }
                continue;
            }
            if (kind == Quake && abs(x - y / 2) > 1)
                continue;
            if (flood && (!u.land() || (!core && u.h > map[h.pos].h + 3)))
                continue;
            if ((dry || frost) && !u.land())
                continue;
            bool patch = fire || dry || flood || frost;
            if (patch && temporary.size() >= 120000)
                continue;
            Tile old = u;
            if (!dry && !frost) {
                if (u.road == 1 || (u.road == 2 && !spanAt(p))) {
                    int city = near(p, 32);
                    if (city >= 0) {
                        auto &count = towns[city].b[u.road == 1 ? Road : Bridge];
                        count = max(0, count - 1);
                    }
                }
                ruined.insert(p);
                if (!paved.empty())
                    paved[p] = 0;
                u.road = 0;
                u.plant = 0;
                u.f = 5;
                u.qty = 0;
            }
            switch (kind) {
            case Pop:
                harm[p] = core ? 110 : 48;
                if (u.land())
                    u.g = Hill;
                break;
            case Meteor:
                harm[p] = d * 4 <= r * r * 3 ? 170 : 85;
                u.g = core ? Crystal : Hill;
                u.ore = core ? Gems : Stone;
                u.qty = (!d || hash32(p) % 6 == 0) ? (core ? 9 : 24) : 0;
                break;
            case Wildfire:
                harm[p] = core ? 110 : 62;
                u.g = Hill;
                u.m = 5;
                break;
            case Quake:
                harm[p] = x == y / 2 ? 125 : 60;
                if (u.land())
                    u.g = Hill;
                break;
            case Caldera:
                u.g = core || x == y % 3 ? Lava : Hill;
                u.t = 96;
                u.m = 9;
                harm[p] = u.g == Lava ? 140 : 55;
                break;
            case Deluge:
                u.g = Lake;
                u.m = 100;
                harm[p] = core ? 75 : 32;
                // Only drain water. Lost fields, roads and homes stay lost.
                old.road = old.plant = 0;
                old.f /= 2;
                break;
            case Drought:
                u.g = Desert;
                u.m = 0;
                u.f /= 4;
                u.t = 92;
                old.plant = u.plant = 0;
                harm[p] = 0;
                exposed.insert(p);
                break;
            case Whiteout:
                u.g = Snow;
                u.t = 0;
                u.m = 80;
                harm[p] = 16;
                exposed.insert(p);
                break;
            }
            if (patch)
                temporary.push_back({p, fire ? day + 6 : day + h.life() - h.age - 1, kind, old, u});
            mark(p);
        }
    if (harm.empty())
        return;
    for (auto &a : people) {
        int pos = a.pos;
        if (a.inside && a.town >= 0 && a.home >= 0 && a.home < int(towns[a.town].houses.size()))
            pos = towns[a.town].houses[a.home].pos;
        if (!harm.contains(pos))
            continue;
        a.hp -= harm.value(pos);
        a.mood = max(0, a.mood - (dry ? 6 : 15));
        if (dry)
            a.hunger = min(100, a.hunger + 3);
        if (a.hp <= 0)
            ++killed;
    }
    std::erase_if(beasts, [&](auto &b) {
        if (!(flood && b.type == 8) && harm.contains(b.pos))
            b.energy -= dry ? 5 : harm.value(b.pos);
        return b.energy <= 0;
    });
    for (int i = 0; i < int(towns.size()); i++) {
        auto &t = towns[i];
        auto spoil = [&](int goods, int amount) {
            int q = min(amount, t.stock[goods]);
            t.spend(goods, q);
            if (goods == Food || goods == Veg || goods == Grain || goods == Fish)
                food += q;
        };
        if (ruined.contains(t.site))
            t.plan = t.site = -1;
        if (ruined.contains(t.pos))
            spoil(Food, t.stock[Food] / 3);
        int fields = 0;
        vector<int> remap;
        for (auto &b : t.houses) {
            if (b.kind == Farm && exposed.contains(b.pos))
                fields++;
            if (!ruined.contains(b.pos))
                continue;
            if (remap.empty()) {
                remap.resize(t.houses.size());
                int nextIndex = 0;
                for (int j = 0; j < int(remap.size()); ++j)
                    remap[j] = ruined.contains(t.houses[j].pos) ? -1 : nextIndex++;
            }
            t.b[b.kind] = max(0, t.b[b.kind] - b.level);
            if (b.kind == Store)
                for (int k = 0; k < Resources; k++)
                    spoil(k, t.stock[k] / 2);
            if (b.kind == Farm) {
                spoil(Grain, 10 * b.level);
                spoil(Food, 5 * b.level);
            }
            ++lost;
        }
        if (pulse && (fields || exposed.contains(t.pos))) {
            int q = fields + max(1, t.count / 6);
            spoil(Food, dry ? q * 2 : q);
            spoil(Grain, q);
        }
        if (remap.empty())
            continue;
        std::erase_if(t.houses, [&](auto &b) { return ruined.contains(b.pos); });
        for (auto &a : people)
            if (a.town == i) {
                auto index = [&](int j) { return j >= 0 && j < int(remap.size()) ? remap[j] : -1; };
                a.home = index(a.home);
                a.workplace = index(a.workplace);
                if (a.home < 0)
                    a.inside = a.commute = 0;
                if (ruined.contains(a.goal)) {
                    a.goal = -1;
                    a.taskEnd = 0;
                }
            }
    }
    if (killed) {
        reap();
        for (int i = 0; i < int(towns.size()); ++i)
            if (!towns[i].count && towns[i].state) {
                loseCapital(i);
                event(Lost, i);
            }
    }
    if (lost || killed)
        assignBuildings();
    if (!ruined.empty() || killed) {
        ++revision;
        checkSpans();
        std::erase_if(links, [&](Link &l) {
            bool closed = !towns[l.a].count || !towns[l.b].count ||
                          (l.sea && (!towns[l.a].b[Port] || !towns[l.b].b[Port]));
            for (int p : l.route)
                if (l.sea ? (p != l.route.front() && p != l.route.back() && !navigable(p)) : !map[p].land())
                    closed = true;
            if (closed)
                releaseCargo(l);
            return closed;
        });
    }
    // Existing event payload: 4 bits for the tool, 15 for residents, 12 for buildings.
    // Append another entry rather than overflow when a long event exceeds one record.
    auto record = [&](int type, qint64 amount) {
        int tag = kind - Meteor;
        for (auto it = log.rbegin(); it != log.rend() && it->day >= day - h.age; ++it) {
            if (it->pos != h.pos)
                continue;
            if (it->kind == Wonder && it->arg == kind)
                break;
            if (it->kind != type || (it->arg & 15) != tag)
                continue;
            if (it->arg + amount > INT_MAX || (type == Damage && ((it->arg >> 4) & 32767) + killed > 32767))
                break;
            it->arg += amount;
            return;
        }
        event(type, -1, int(amount) + tag, h.pos);
    };
    while (food > 0) {
        int portion = min<qint64>(food, INT_MAX >> 4);
        record(CropLoss, qint64(portion) << 4);
        food -= portion;
    }
    if (lost || killed)
        record(Damage, (qint64(lost) << 19) + (killed << 4));
}
