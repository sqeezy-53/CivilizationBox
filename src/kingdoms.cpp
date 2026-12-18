#include "world.h"
#include <queue>

Pact &World::pact(int a, int b) {
    if (a > b)
        std::swap(a, b);
    for (auto &p : deals)
        if (p.a == a && p.b == b)
            return p;
    return deals.emplace_back(Pact{a, b});
}
int World::status(int a, int b) const {
    if (a == b)
        return Peace;
    for (auto i = wars.rbegin(); i != wars.rend() && i->start >= day - 180; ++i)
        if (i->end < 0 && ((i->a == a && i->b == b) || (i->a == b && i->b == a)))
            return AtWar;
    if (a > b)
        std::swap(a, b);
    for (auto &p : deals)
        if (p.a == a && p.b == b)
            return p.until > day    ? Truce
                   : p.allied       ? Allied
                   : p.score >= 40  ? Friendly
                   : p.score >= 10  ? Peace
                   : p.score <= -45 ? Rival
                   : p.score <= -12 ? Tense
                                    : Neutral;
    return Neutral;
}
int World::strength(int i) const {
    int power = 0;
    for (auto &t : towns)
        if (t.realm == i && t.count)
            power += int(sqrt(t.count) * 4) + t.epoch() * 2 + min(t.stock[Food], t.count) / 10 +
                     (100 - t.unrest) / 10;
    return power;
}
void World::finish(Campaign &c, bool settle, int reason) {
    if (c.end >= 0)
        return;
    c.end = day;
    for (int j = 0; j < 16; j++)
        if (int id = c.ids[j]) {
            delegates.remove(id);
            if (auto *p = person(id)) {
                c.posts[j] = p->pos;
                returning.insert(id, int(&c - wars.data()) * 16 + j);
                p->prev = p->pos;
                p->act = Resting;
                p->goal = -1;
                p->blocked = p->taskEnd = 0;
            }
        }
    auto &p = pact(c.a, c.b);
    p.score = 12;
    p.until = day + Year * 3;
    for (int i : {c.a, c.b})
        towns[i].recovery = day + Year * 2;
    int index = int(&c - wars.data());
    auto &t = treaties[index];
    t.reason = reason;
    t.claim = -1;
    if (settle && laws[Borders] && sovereign(c.a) && sovereign(c.b))
        resolve(c, index);
    event(WarEnded, c.a, c.b);
    revision++;
}
bool World::command(int a, int b, int action, int cause) {
    if (!sovereign(a) || !sovereign(b) || a == b)
        return false;
    int st = status(a, b);
    if (st == AtWar) {
        if (action != Peace)
            return false;
        for (auto &c : wars)
            if (c.end < 0 && ((c.a == a && c.b == b) || (c.a == b && c.b == a)))
                finish(c, false);
        return true;
    }
    if (st == Truce && action != Union)
        return false;
    auto &p = pact(a, b);
    if (action == AtWar) {
        if (!rules[Conflict] || laws[Pacifist] || st == Allied)
            return false;
        for (auto &c : wars)
            if (c.end < 0 && (c.a == a || c.a == b || c.b == a || c.b == b))
                return false;
        if (wars.size() >= 65536)
            return false;
        treaties.push_back({towns[a].polity, towns[b].polity});
        wars.push_back({a, b, day, cause});
        gather(wars.back());
        regroup();
        std::erase(accords, min(a, b) * 512 + max(a, b));
        p.score = -85;
        event(WarStarted, a, b);
    } else if (action == Union) {
        if (!laws[Borders])
            return false;
        transfer(b, a, Merger);
        enforce();
    } else {
        if (action == Allied && !laws[Pacts])
            return false;
        p.allied = action == Allied;
        p.score = action == Allied    ? 85
                  : action == Neutral ? 0
                  : action == Peace   ? 20
                                      : clamp(p.score + (action == Friendly ? 30 : -30), -100, 100);
        if (action == Peace || action == Allied)
            p.until = 0;
        event(action == Allied ? Alliance : p.score < 0 ? Dispute : Treaty, a, b);
    }
    revision++;
    return true;
}
void World::enforce() {
    for (auto it = wars.rbegin(); it != wars.rend() && it->start >= day - 180; ++it)
        if (auto &c = *it;
            c.end < 0 && (!sovereign(c.a) || !sovereign(c.b) || !rules[Conflict] || laws[Pacifist]))
            finish(c, false, !sovereign(c.a) || !sovereign(c.b) ? Vanished : LawChange);
    if (!laws[Borders])
        for (auto &t : treaties)
            if (t.claim >= 0) {
                t.claim = -1;
                revision++;
            }
    if (!laws[Pacts])
        for (auto &p : deals)
            p.allied = 0;
}
void World::council() {
    enforce();
    for (auto iter = wars.rbegin(); iter != wars.rend() && iter->start >= day - 180; ++iter)
        if (auto &c = *iter; c.end < 0) {
            for (int i : {c.a, c.b}) {
                auto &t = towns[i];
                int cost = min(t.stock[Food], 2 + t.count / 10);
                t.spend(Food, cost);
                c.expense += cost;
                t.unrest = min(100, t.unrest + 9);
                t.labor = max(0, t.labor - 4);
            }
            // Remote provinces contribute with diminishing returns.
            auto mandate = [&](int i) {
                auto &seat = towns[i];
                int local = int(sqrt(seat.count) * 4) + seat.epoch() * 2 +
                            min(seat.stock[Food], seat.count) / 10 + (100 - seat.unrest) / 10;
                return local + int(sqrt(max(0, strength(i) - local)));
            };
            int delta = mandate(c.a) - mandate(c.b);
            for (int j = 0; j < 16; j++)
                if (auto *p = person(c.ids[j]))
                    if (dist(p->pos, c.posts[j]) <= 1 && p->energy > 25)
                        delta += (j < 8 ? 1 : -1) * array<int, 7>{3, 2, 2, 3, 2, 1, 4}[role(j)];
            if (day - c.start < 24)
                continue;
            // Food, exhaustion and the standing of the two realms matter even when
            // the integer strength difference is smaller than one full point.
            int balance = delta + (towns[c.b].unrest - towns[c.a].unrest) / 4 +
                          8 * (int(towns[c.b].crisis) - int(towns[c.a].crisis));
            if (c.reason == 3)
                balance -= 6;
            int gain = clamp(qRound(balance / 6.), -5, 5);
            c.score = clamp(c.score + gain + rnd(3) - 1, -90, 90);
            int age = day - c.start, margin = abs(c.score);
            int winner = c.score > 0 ? c.a : c.b, loser = winner == c.a ? c.b : c.a;
            int claim = age >= 48 && margin >= 6 && laws[Borders] ? candidate(loser, winner, margin) : -1;
            auto &t = treaties[int(&c - wars.data())];
            if (t.claim != claim) {
                t.claim = claim;
                revision++;
            }
            if (age >= 84 && margin >= 22)
                finish(c, true, Advantage);
            else if (age >= 120 && towns[c.a].crisis && towns[c.b].crisis)
                finish(c, true, Exhaustion);
            else if (age >= 156)
                finish(c, true, Deadline);
        }
    QSet<int> seen;
    for (auto &l : links) {
        int i = towns[l.a].realm, j = towns[l.b].realm;
        if (i == j || !sovereign(i) || !sovereign(j))
            continue;
        int key = min(i, j) * 512 + max(i, j);
        if (seen.contains(key))
            continue;
        seen.insert(key);
        auto &a = towns[i], &b = towns[j];
        auto &p = pact(i, j);
        int state = status(i, j);
        if (state == AtWar || state == Truce)
            continue;
        bool pressure = dist(a.pos, b.pos) < 26 + int(sqrt(a.count) + sqrt(b.count)) && a.custom != b.custom;
        bool shortage = a.crisis || b.crisis;
        int drift = (a.custom == b.custom ? 2 : 0) + (l.moved && rules[Trade] ? 2 : 0) + (p.allied ? 2 : 0) -
                    (pressure ? 5 : 0) - (shortage ? 4 : 0);
        p.score = clamp(p.score + drift, -100, 100);
        if (p.allied && p.score < 10) {
            p.allied = 0;
            event(Dispute, i, j);
        }
        if (!p.allied && p.score >= 75 && laws[Pacts])
            command(i, j, Allied);
        if (p.score <= -60 && (pressure || shortage) && day >= a.recovery && day >= b.recovery)
            command(i, j, AtWar, shortage ? 2 : 1);
    }
}
vector<int> World::atlas() const {
    // Multi-source growth. A tile is claimed once, from an already claimed neighbour.
    int maximum = 0;
    for (auto &t : towns)
        maximum = max(maximum, 100 + int(sqrt(t.count) * 20));
    vector<vector<std::pair<int, int>>> buckets(maximum + 1);
    vector<int> owner(map.size(), -1);
    vector<quint16> best(map.size(), 0);
    for (int i = 0; i < int(towns.size()); i++)
        if (towns[i].count) {
            int score = 100 + int(sqrt(towns[i].count) * 20), p = towns[i].pos;
            buckets[score].emplace_back(p, i);
            best[p] = 65535;
        }
    for (int score = maximum; score > 0; --score)
        for (auto [p, i] : buckets[score]) {
            if (owner[p] != -1 || !map[p].land() || map[p].water())
                continue;
            owner[p] = i;
            for (int d : {1, -1, n, -n}) {
                int j = p + d;
                if (j < 0 || j >= n * n || owner[j] != -1 || !map[j].land() || map[j].water() ||
                    dist(p, j) > 1)
                    continue;
                auto &u = map[j];
                int next = score -
                           (u.road          ? 6
                            : u.g == Hill   ? 16
                            : u.g == Forest ? 12
                                            : 9) -
                           abs(int(u.h) - map[p].h) / 3;
                if (next > best[j]) {
                    best[j] = next;
                    buckets[next].emplace_back(j, i);
                }
            }
        }
    return owner;
}
void World::regroup() {
    delegates.clear();
    returning.clear();
    for (int i = 0; i < int(wars.size()); i++)
        if (wars[i].end < 0)
            for (int j = 0; j < 16; j++)
                if (wars[i].ids[j] && person(wars[i].ids[j]))
                    delegates.insert(wars[i].ids[j], i * 16 + j);
    for (int i = int(wars.size()) - 1; i >= 0 && wars[i].start >= day - 180; i--) {
        auto &c = wars[i];
        if (c.end < 0 || day - c.end >= 16)
            continue;
        for (int j = 0; j < 16; j++)
            if (c.ids[j] && !onDuty(c.ids[j]) && person(c.ids[j]))
                returning.insert(c.ids[j], i * 16 + j);
    }
}
void World::gather(Campaign &c) {
    int left = towns[c.a].pos, right = towns[c.b].pos;
    int origin = at((left % n + right % n) / 2, (left / n + right / n) / 2), best = -1;
    auto open = [&](int p) { return p >= 0 && map[p].walk() && !map[p].road; };
    for (int k = 0; k < 256; k++) {
        U h = hash32(origin + k);
        int p = offset(origin, int(h % 41) - 20, int(h / 41 % 41) - 20);
        if (!open(p))
            continue;
        int score = 0;
        for (int y = -4; y <= 4; y++)
            for (int x = -9; x <= 9; x++) {
                int q = offset(p, x, y);
                if (open(q))
                    score += map[q].plant ? 2 : 3;
            }
        if (score > best) {
            best = score;
            c.grove = p;
        }
        if (score > 445)
            break;
    }
    if (c.grove < 0)
        c.grove = left;
    QSet<int> taken;
    auto slot = [&](int x, int y) {
        for (int d = 0; d < 6; d++)
            for (int v = -d; v <= d; v++)
                for (int u = -d; u <= d; u++) {
                    int p = offset(c.grove, x + u, y + v);
                    if (open(p) && !taken.contains(p)) {
                        taken.insert(p);
                        return p;
                    }
                }
        return c.grove;
    };
    for (int side : {0, 1}) {
        int idx = side * 8, sign = side ? 1 : -1;
        for (auto &a : people) {
            if (a.town != (side ? c.b : c.a) || a.id == controlled || a.job == King || a.job == Child ||
                a.amount || aboard.contains(a.id) || onDuty(a.id))
                continue;
            int j = idx % 8, y = (j % 4) * 2 - 3;
            c.ids[idx] = a.id;
            c.homes[idx] = a.pos;
            c.posts[idx] = slot(sign * (1 + j / 4 * 2), y);
            a.inside = a.commute = 0;
            a.goal = c.posts[idx];
            a.act = Resting;
            if (++idx == (side + 1) * 8)
                break;
        }
    }
}

// Strategic transit uses a fixed travel interval. Over water a unit is drawn on a boat.
// A slot always refers to the same person, including on the journey home.
void World::travel(Person &a, int key) {
    auto &c = wars[key / 16];
    int j = key % 16;
    bool back = c.end >= 0;
    int age = day - (back ? c.end : c.start), from = back ? c.posts[j] : c.homes[j],
        to = back ? c.homes[j] : c.posts[j];
    int duration = back ? 16 : 21;
    if (age <= duration) {
        double f = clamp((age - (back ? 1 : 4)) / double(duration - (back ? 1 : 4)), 0., 1.);
        int p = at(qRound(std::lerp(double(from % n), double(to % n), f)),
                   qRound(std::lerp(double(from / n), double(to / n), f)));
        if (!map[p].walk() && !map[p].water()) {
            for (int d : {1, -1, n, -n})
                if (p + d >= 0 && p + d < n * n && dist(p, p + d) == 1 && map[p + d].walk()) {
                    p += d;
                    break;
                }
        }
        if (!map[p].walk() && !map[p].water())
            p = a.pos;
        a.pos = p;
        a.act = f == 0 ? Resting : Seeking;
        a.goal = to;
        if (back && age >= duration) {
            returning.remove(a.id);
            a.act = Working;
            a.goal = -1;
            a.energy = max(32, a.energy);
            if (!map[p].walk())
                a.pos = a.prev = arrival(towns[a.town].pos, a.id, 4);
        }
        return;
    }
    a.act = (age + j * 3) % 23 < 4 ? Resting : Working;
    a.energy = clamp(a.energy + (a.act == Resting ? 5 : -1), 0, 100);
    int post = c.posts[j];
    int step = ((age + j * 2) % 12 < 5 && a.act == Working) ? (j < 8 ? 1 : -1) : 0;
    int dest = offset(post, step, 0);
    a.goal = dest >= 0 && map[dest].walk() ? dest : post;
    a.pos = approach(a, a.goal);
}
