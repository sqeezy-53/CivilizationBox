#include "world.h"

FieldCycle *World::fieldAt(int p) {
    for (auto &f : fields)
        if (f.pos == p)
            return &f;
    return nullptr;
}

// A port searches only on departure. The frontier contains water tiles only.
static vector<int> shoreline(World &w, int port, bool fishing, int &landing) {
    QHash<int, int> prev;
    vector<int> queue{port};
    prev.insert(port, -1);
    for (int k = 0; k < int(queue.size()) && k < (fishing ? 320 : 6000); ++k) {
        int p = queue[k];
        bool stop = fishing && w.dist(p, port) >= 5;
        for (int d : {1, -1, w.n, -w.n}) {
            int q = p + d;
            if (q < 0 || q >= w.n * w.n || w.dist(q, p) > 1 || prev.contains(q))
                continue;
            if (w.navigable(q)) {
                prev.insert(q, p);
                queue.push_back(q);
            } else if (!fishing && k > 0 && w.map[q].walk() && !w.map[q].road && w.dist(q, port) > 16 &&
                       w.near(q, 15) < 0 && w.map[q].f > 35) {
                if (!w.path(port, q, false, 12000).empty())
                    continue;
                landing = q;
                stop = true;
                break;
            }
        }
        if (stop) {
            vector<int> route;
            for (; p >= 0; p = prev.value(p))
                route.push_back(p);
            std::reverse(route.begin(), route.end());
            return route;
        }
    }
    return {};
}

void World::seafaring() {
    if (day % 12 == 0)
        std::erase_if(fields, [&](auto &f) { return map[f.pos].road != 3; });
    for (auto &f : fields)
        if (f.stage == 2 && day - f.last >= 3 && localTemp(f.pos) > 0)
            f.stage = 3;
    auto previous = std::move(aboard);
    aboard.clear();
    for (auto &l : links)
        if (l.captain) {
            if (!person(l.captain))
                l.captain = 0;
            else
                aboard.insert(l.captain);
        }
    for (auto &v : fleet)
        for (int id : v.crew)
            aboard.insert(id);
    for (int id : previous)
        if (!aboard.contains(id))
            if (auto *a = person(id); a && a->town >= 0 && !map[a->pos].land())
                a->pos = a->prev = arrival(towns[a->town].pos, id, 3);
    int size = towns.size();
    if (day % 12 == 3) {
        for (int i = 0; i < size; i++) {
            auto &t = towns[i];
            if (!t.count || !t.b[Port])
                continue;
            int port = -1;
            for (auto &h : t.houses)
                if (h.kind == Port) {
                    port = h.pos;
                    break;
                }
            if (port < 0)
                continue;
            for (int kind : {Skiff, Ferry, Survey, Settlers}) {
                if (std::any_of(fleet.begin(), fleet.end(),
                                [&](auto &v) { return v.town == i && v.kind == kind; }))
                    continue;
                if (kind == Ferry && !std::any_of(links.begin(), links.end(),
                                                  [&](auto &l) { return l.sea && (l.a == i || l.b == i); }))
                    continue;
                if (kind >= Survey && (!rules[Migration] || t.count < 35 || !t.knows(Navigation)))
                    continue;
                if (kind == Settlers && !std::any_of(fleet.begin(), fleet.end(), [&](auto &v) {
                        return v.town == i && v.kind == Survey && v.land >= 0 && v.route.empty();
                    }))
                    continue;
                int wood = array<int, 4>{4, 8, 12, 16}[kind];
                if (t.stock[Wood] < wood + 6 || t.labor < wood)
                    continue;
                t.spend(Wood, wood);
                t.labor -= wood;
                Voyage v;
                v.kind = kind;
                v.home = port;
                v.town = i;
                fleet.push_back(v);
                break;
            }
        }
    }
    for (auto &v : fleet) {
        int i = v.town;
        auto &t = towns[i];
        if (v.route.empty()) {
            if (!t.count || !t.b[Port] || day % 12 != 4 + v.kind || weather == Thunderstorm ||
                weather == Snowstorm)
                continue;
            if (v.kind == Survey && v.land >= 0 && near(v.land, 15) < 0)
                continue;
            if (v.kind >= Survey && !rules[Migration])
                continue;
            v.dest = -1;
            v.land = -1;
            if (v.kind == Ferry) {
                if (!rules[Migration] || t.count < 15)
                    continue;
                int demand = 0;
                for (auto &l : links)
                    if (l.sea && l.relation >= 0 && (l.a == i || l.b == i)) {
                        int j = l.a == i ? l.b : l.a;
                        if (!towns[j].count || towns[j].beds() <= towns[j].count ||
                            status(t.realm, towns[j].realm) == AtWar)
                            continue;
                        int score = 100 * min(5, towns[j].beds() - towns[j].count) + l.relation -
                                    int(l.route.size()) / 4;
                        if (score <= demand)
                            continue;
                        demand = score;
                        v.dest = j;
                        v.route = l.route;
                        if (i == l.b)
                            std::reverse(v.route.begin(), v.route.end());
                    }
            } else if (v.kind == Settlers) {
                if (t.count < 36 || t.stock[Food] < 90 || t.stock[Wood] < 28 || t.stock[Stone] < 12 ||
                    towns.size() >= 512)
                    continue;
                for (auto &s : fleet)
                    if (s.town == i && s.kind == Survey && s.land >= 0 && s.route.empty() &&
                        near(s.land, 15) < 0) {
                        v.land = s.land;
                        v.route = path(v.home, v.land, true, 18000);
                        break;
                    }
            } else
                v.route = shoreline(*this, v.home, v.kind == Skiff, v.land);
            if (v.route.size() < 2) {
                v.route.clear();
                continue;
            }
            int seats = array<int, 4>{1, 4, 2, 6}[v.kind];
            for (auto &a : people)
                if (a.town == i && !aboard.contains(a.id) && !onDuty(a.id) && !a.amount &&
                    a.id != controlled && a.job != King && a.job != Child && a.id != t.leader && !a.inside &&
                    (v.kind != Skiff || a.job == Fisher) && (v.kind != Ferry || v.crew.empty() || !a.mate)) {
                    v.crew.push_back(a.id);
                    if (int(v.crew.size()) == seats)
                        break;
                }
            if (v.kind == Ferry && v.crew.size() == 1 && towns[v.dest].beds() - towns[v.dest].count >= 2) {
                for (auto &a : people)
                    if (a.town == i && a.mate && a.id != v.crew.front() && a.mate != v.crew.front()) {
                        auto *b = person(a.mate);
                        auto ready = [&](auto &c) {
                            return c.town == i && !aboard.contains(c.id) && !onDuty(c.id) && !c.amount &&
                                   c.id != controlled && c.job != King && c.job != Child && c.id != t.leader;
                        };
                        if (b && ready(a) && ready(*b)) {
                            v.crew.push_back(a.id);
                            v.crew.push_back(b->id);
                            break;
                        }
                    }
            }
            if (int(v.crew.size()) < (v.kind == Settlers ? 4 : v.kind == Ferry ? 2 : 1)) {
                v.crew.clear();
                v.route.clear();
                v.land = -1;
                continue;
            }
            if (v.kind == Settlers) {
                t.spend(Food, 45);
                t.spend(Wood, 20);
                t.spend(Stone, 10);
            }
            if (v.kind != Settlers)
                for (int j = int(v.route.size()) - 2; j >= 0; j--)
                    v.route.push_back(v.route[j]);
            v.prev = v.step = 0;
            for (int id : v.crew)
                aboard.insert(id);
        }
        v.prev = v.step;
        int pace = array<int, 4>{1, 2, 3, 1}[v.kind];
        bool abort = !t.count || !t.b[Port] || !person(v.crew.front());
        for (int j = 0; j < pace && !abort && v.step + 1 < int(v.route.size()); j++) {
            int p = v.route[v.step + 1];
            if (v.step + 2 < int(v.route.size()) && !navigable(p) &&
                !(v.kind == Ferry && v.step + 1 == int(v.route.size() / 2))) {
                abort = true;
                break;
            }
            ++v.step;
            if (v.kind == Skiff && v.step == int(v.route.size() / 2))
                v.fish = 4 + hash32(day + i) % 6;
            if (v.kind == Ferry && v.step == int(v.route.size() / 2) && towns[v.dest].count) {
                auto &target = towns[v.dest];
                while (v.crew.size() > 1 && target.beds() - target.count >= int(v.crew.size()) - 1) {
                    int id = v.crew.back();
                    v.crew.pop_back();
                    aboard.remove(id);
                    if (auto *a = person(id)) {
                        a->town = v.dest;
                        a->moved = day;
                        a->home = a->workplace = a->goal = -1;
                        a->prev = a->pos = arrival(p, id, 3);
                        a->act = Seeking;
                        target.count++;
                        t.count--;
                    }
                }
            }
        }
        if (!abort && v.step + 1 < int(v.route.size())) {
            for (int id : v.crew)
                if (auto *a = person(id)) {
                    a->prev = a->pos = v.route[v.step];
                    a->inside = a->commute = a->taskEnd = 0;
                    a->goal = -1;
                }
            continue;
        }
        int dest = i, home = t.pos;
        if (v.kind == Skiff && !abort)
            t.add(Fish, v.fish);
        if (v.kind == Settlers) {
            if (!abort && v.land >= 0 && map[v.land].walk() && near(v.land, 15) < 0 && towns.size() < 512) {
                dest = towns.size();
                home = v.land;
                int race = t.race, realm = t.realm;
                found(home, race, 0);
                towns[dest].stock.fill(0);
                towns[dest].realm = realm;
                recordChange(dest, -1, towns[realm].polity, Colonisation);
                event(Expedition, dest, i);
            }
            towns[dest].add(Food, 45);
            towns[dest].add(Wood, 20);
            towns[dest].add(Stone, 10);
        }
        for (int id : v.crew) {
            aboard.remove(id);
            if (auto *a = person(id)) {
                if (dest != i) {
                    a->moved = day;
                    a->town = dest;
                    a->home = a->workplace = -1;
                    towns[i].count--;
                    towns[dest].count++;
                }
                a->prev = a->pos = arrival(home, id, 3);
                a->goal = -1;
                a->act = Seeking;
            }
        }
        if (abort)
            v.land = -1;
        v.crew.clear();
        v.route.clear();
        v.step = v.prev = v.fish = 0;
    }
    std::erase_if(fleet, [&](auto &v) { return !towns[v.town].count || !towns[v.town].b[Port]; });
}
