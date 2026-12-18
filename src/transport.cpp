#include "world.h"

const Crossing *World::spanAt(int p) const {
    for (auto &b : spans)
        if (b.contains(p))
            return &b;
    return nullptr;
}
bool World::navigable(int p) const {
    if (!map[p].water())
        return false;
    if (spans.empty())
        return true;
    auto b = spanAt(p);
    return !b || b->type > 0;
}

// A proposed crossing is always straight, with two distinct, accessible banks.
Crossing World::crossing(int p, int owner) const {
    Crossing best;
    if (p < 0 || p >= n * n || !map[p].water() || map[p].road || spans.size() >= 4096)
        return best;
    for (int d : {1, n}) {
        int lo = p, hi = p;
        auto seek = [&](int &q, int delta) {
            for (int j = 0; j < 16; ++j) {
                int r = q + delta;
                if (r < 0 || r >= n * n || dist(q, r) != 1)
                    return false;
                q = r;
                if (!map[q].water())
                    return map[q].walk();
                if (map[q].road || spanAt(q))
                    return false;
            }
            return false;
        };
        if (!seek(lo, -d) || !seek(hi, d))
            continue;
        int len = (hi - lo) / d - 1;
        if (len > 16 || (best.length && best.length <= len) || spanAt(p))
            continue;
        int i = owner;
        if (i < 0) {
            i = near(lo, 12);
            if (i < 0)
                i = near(hi, 12);
        }
        if (i < 0 || !towns[i].count)
            continue;
        auto &t = towns[i];
        if (std::any_of(spans.begin(), spans.end(), [&](auto &b) { return b.town == i && b.stage < 3; }))
            continue;
        int type = t.knows(Engineering) && t.knows(Masonry) ? 1 : 0;
        if (len > 7) {
            if (!type || !t.knows(Transit) || !t.knows(Navigation))
                continue;
            type = 2;
        }
        if (!type && (!t.knows(Masonry) || len > 3))
            continue;
        Crossing b{i, lo, d, len, type};
        // Avoid parallel projects competing for the same landing.
        if (std::any_of(spans.begin(), spans.end(), [&](auto &s) {
                return s.step == d && dist(s.bank, lo) < 9 && dist(s.end(), hi) < 9;
            }))
            continue;
        if (!type) {
            auto busy = [&](const auto &v) {
                return std::any_of(v.route.begin(), v.route.end(), [&](int q) { return b.contains(q); });
            };
            if (std::any_of(fleet.begin(), fleet.end(), busy) ||
                std::any_of(links.begin(), links.end(), [&](auto &l) { return l.sea && busy(l); }))
                continue;
        }
        if (t.stock[Wood] < b.wood() || t.stock[Stone] < b.stone())
            continue;
        int bank = dist(t.pos, lo) <= dist(t.pos, hi) ? lo : hi;
        if (dist(t.pos, bank) > 12 || path(t.pos, bank, false, 900, true).empty())
            continue;
        best = b;
    }
    return best;
}
void World::releaseCargo(Link &l) {
    if (auto *p = person(l.captain); p && p->town >= 0) {
        p->pos = p->prev = arrival(towns[p->town].pos, p->id, 2);
        p->act = Seeking;
        p->goal = -1;
    }
    aboard.remove(l.captain);
    l.captain = 0;
    auto &from = towns[l.direction > 0 ? l.a : l.b];
    for (int k = 0; k < Resources; k++)
        from.stock[k] = min(1000000, from.stock[k] + l.cargo[k]);
    l.cargo = {};
    l.leg = l.previous = l.direction > 0 ? 0 : int(l.route.size() - 1);
}
void World::reconnect() {
    ++revision;
    std::erase_if(links, [&](Link &l) {
        auto &a = towns[l.a], &b = towns[l.b];
        if (l.sea && (!l.docked() || l.captain ||
                      std::any_of(l.cargo.begin(), l.cargo.end(), [](int q) { return q > 0; })))
            return false;
        auto route = path(a.pos, b.pos, false, 24000, true);
        if (!l.sea && !route.empty() && (l.captain || !l.docked()) &&
            std::all_of(l.route.begin(), l.route.end(), [&](int p) { return map[p].walk(); }))
            return false;
        if (route.empty() && l.sea)
            return false;
        releaseCargo(l);
        if (route.empty())
            return true;
        l.cargo = {};
        l.captain = l.built = l.leg = l.previous = 0;
        l.direction = 1;
        l.route = std::move(route);
        l.sea = false;
        return false;
    });
}
bool World::buildSpan(Person &a, Town &t) {
    for (auto &b : spans) {
        if (b.town != a.town || b.stage == 3 || (b.carrier && b.carrier != a.id))
            continue;
        int bank = dist(t.pos, b.bank) <= dist(t.pos, b.end()) ? b.bank : b.end();
        if (!b.paid) {
            if (t.stock[Wood] < b.wood() || t.stock[Stone] < b.stone())
                return false;
            a.act = Seeking;
            a.goal = t.pos;
            if (dist(a.pos, t.pos) > 1) {
                a.pos = approach(a, t.pos, 1);
                return true;
            }
            t.spend(Wood, b.wood());
            t.spend(Stone, b.stone());
            b.paid = 1;
        }
        b.carrier = a.id;
        a.goal = bank;
        a.act = Hauling;
        if (dist(a.pos, bank) > 1) {
            a.pos = approach(a, bank, 1);
            if (a.pos == a.prev && ++a.blocked >= 4) {
                b.carrier = 0;
                a.blocked = 0;
                a.goal = -1;
            }
            return true;
        }
        a.act = Working;
        a.taskEnd = day + 1;
        if (++b.stage < 3)
            return true;
        a.goal = -1;
        a.taskEnd = 0;
        b.carrier = 0;
        auto road = [&](int q) {
            if (q < 0 || map[q].road || !map[q].land())
                return;
            map[q].plant = 0;
            map[q].road = 1;
            ++t.b[Road];
            mark(q);
        };
        for (int q = b.bank + b.step; q < b.end(); q += b.step) {
            map[q].road = 2;
            ++t.b[Bridge];
            mark(q);
        }
        for (int q : {b.bank, b.end()}) {
            road(q);
            int i = q == bank ? b.town : near(q, 14);
            if (i == b.town && q != bank) {
                int outside = q + (q == b.bank ? -b.step : b.step);
                if (outside >= 0 && outside < n * n && dist(q, outside) == 1)
                    road(outside);
                i = -1;
            }
            if (i >= 0)
                for (int r : street(towns[i].pos, q, false))
                    road(r);
            if (b.type && !lampAt(q) && lampSide(q))
                lamps.push_back({q, b.town, 3, 0});
        }
        reconnect();
        return true;
    }
    return false;
}
void World::checkSpans() {
    bool changed = false;
    std::erase_if(spans, [&](Crossing &b) {
        bool invalid = !map[b.bank].walk() || !map[b.end()].walk(), damaged = false;
        for (int p = b.bank + b.step; p < b.end(); p += b.step) {
            invalid |= !map[p].water();
            damaged |= map[p].road != 2;
        }
        if (b.carrier) {
            auto *a = person(b.carrier);
            if (!a || a->town != b.town || a->job != Builder || aboard.contains(a->id) || onDuty(a->id))
                b.carrier = 0;
        }
        if (b.stage == 3 && (damaged || invalid)) {
            for (int p = b.bank + b.step; p < b.end(); p += b.step) {
                if (map[p].road == 2)
                    map[p].road = 0;
                mark(p);
            }
            auto &num = towns[b.town].b[Bridge];
            num = max(0, num - b.length);
            b.stage = b.paid = 0;
            changed = true;
        }
        return invalid || (!towns[b.town].count && b.stage != 3);
    });
    if (changed)
        reconnect();
}
void World::transport() {
    checkSpans();
    // Buildings or vegetation can invalidate an overland link even far from bridges.
    std::erase_if(links, [&](Link &l) {
        if (l.sea || l.route.empty())
            return false;
        int next = l.leg + l.direction;
        if (next >= 0 && next < int(l.route.size()) && map[l.route[next]].walk() &&
            (day % 12 || std::all_of(l.route.begin(), l.route.end(), [&](int p) { return map[p].walk(); })))
            return false;
        releaseCargo(l);
        l.route = path(towns[l.a].pos, towns[l.b].pos, false, 24000, true);
        l.direction = 1;
        l.leg = l.previous = 0;
        return l.route.empty();
    });
    for (int i = 0; i < int(towns.size()); ++i) {
        auto &t = towns[i];
        if (!t.count || !t.knows(Masonry))
            continue;
        if ((day + i) % 6 == 0 && t.knows(Engineering) && t.stock[Stone] > 12 && t.labor > 2) {
            for (int k = 0; k < 30; ++k) {
                U h = hash32(day * 47 + i * 23 + k);
                int p = offset(t.pos, int(h % 17) - 8, int(h / 23 % 17) - 8);
                if (p < 0 || map[p].road != 1 || pavedAt(p))
                    continue;
                if (paved.empty())
                    paved.resize(map.size());
                paved[p] = 1;
                t.spend(Stone, 1);
                --t.labor;
                mark(p);
                break;
            }
        }
        if ((day + i) % 24 != 1 || t.count < 10 || t.stock[Wood] < 8 ||
            std::any_of(spans.begin(), spans.end(), [&](auto &b) { return b.town == i && b.stage < 3; }))
            continue;
        Crossing best;
        int value = 0;
        for (int y = -10; y <= 10; ++y)
            for (int x = -10; x <= 10; ++x) {
                int p = offset(t.pos, x, y);
                if (p < 0 || !map[p].walk())
                    continue;
                for (int d : {1, -1, n, -n}) {
                    int q = p + d;
                    if (q < 0 || q >= n * n || !map[q].water() || dist(p, q) != 1)
                        continue;
                    auto b = crossing(q, i);
                    if (!b.length || (p != b.bank && p != b.end()))
                        continue;
                    int far = p == b.bank ? b.end() : b.bank;
                    int other = near(far, 12);
                    bool market =
                        other >= 0 && other != i && dist(towns[other].pos, far) < dist(towns[other].pos, p);
                    bool resource = false;
                    for (int r : {far, far + d, far + 1, far - 1, far + n, far - n})
                        if (r >= 0 && r < n * n && (map[r].qty || map[r].tree()))
                            resource = true;
                    if (!market && !resource && !map[far].road)
                        continue;
                    bool shipping = market && std::any_of(links.begin(), links.end(), [&](auto &l) {
                                        return l.sea && l.moved &&
                                               ((l.a == i && l.b == other) || (l.b == i && l.a == other));
                                    });
                    int score = (shipping ? 10 : 0) + (market ? 45 : 0) + (resource ? 14 : 0) +
                                6 * (map[p].road + map[far].road) - b.length - dist(t.pos, p);
                    if (score <= value || (!market && b.length > 4))
                        continue;
                    auto around = path(p, far, false, 600, true);
                    if (!around.empty() && int(around.size()) <= b.length + 8)
                        continue;
                    value = score;
                    best = b;
                }
            }
        if (best.length)
            spans.push_back(best);
    }
}
