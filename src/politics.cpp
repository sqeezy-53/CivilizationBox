#include "world.h"

// Town indices remain stable. A realm's historical identity survives a capital move,
// but a later independence in that same town gets a fresh identity.
QString World::historical(int id) const {
    if (id < 0 || id >= int(lives.size()))
        return "—";
    auto &life = lives[id];
    return life.end < 0 ? title(life.capital) : life.name;
}
vector<int> World::cities(int capital) const {
    vector<int> out;
    for (int i = 0; i < int(towns.size()); i++)
        if (towns[i].realm == capital && towns[i].count)
            out.push_back(i);
    return out;
}
void World::recordChange(int city, int from, int to, int cause, int war) {
    changes.push_back({day, city, from, to, cause, war});
    revision++;
}
void World::registerRealm(int i, int cause, int war, int former) {
    auto &t = towns[i];
    if (t.polity >= 0)
        return;
    if (former >= 0 && color(i) % 12 == color(t.realm) % 12)
        t.tint = (color(i) + 5) % 12;
    if (former >= 0)
        for (int other = 0; other < int(towns.size()); other++)
            if (other != i && sovereign(other) && title(other) == title(i)) {
                t.title = t.name.left(48) + " #" + QString::number(lives.size() + 1);
                break;
            }
    t.state = true;
    t.realm = i;
    t.polity = lives.size();
    lives.push_back({day, -1, i, 0, color(i) % 12, -1, title(i)});
    recordChange(i, former, t.polity, cause, war);
}
void World::retire(int i, int war) {
    auto &t = towns[i];
    if (t.polity >= 0) {
        auto &life = lives[t.polity];
        life.end = day;
        life.ruler = t.leader;
        life.name = title(i);
        life.color = color(i) % 12;
        life.lastWar = war;
        recordChange(i, t.polity, -1, Extinction, war);
    }
    for (auto &r : crowns)
        if (r.city == i && r.end < 0)
            r.end = day;
    if (auto *p = person(t.leader))
        p->job = Guard;
    t.leader = 0;
    t.state = false;
    t.polity = -1;
    std::erase_if(deals, [i](auto &p) { return p.a == i || p.b == i; });
    std::erase_if(accords, [i](int key) { return key / 512 == i || key % 512 == i; });
}
void World::relocate(int old, int dest, int war) {
    auto &a = towns[old], &b = towns[dest];
    for (auto &t : towns)
        if (t.realm == old)
            t.realm = dest;
    b.title = title(old);
    // The title travels with the government. A later secession at the old
    // seat must not create another realm with that reserved title.
    a.title.clear();

    b.tint = color(old) % 12;
    b.crest = a.crest;
    b.state = true;
    b.polity = a.polity;
    b.recovery = max(a.recovery, b.recovery);
    lives[b.polity].capital = dest;
    a.state = false;
    a.polity = -1;
    a.realm = old;
    if (auto *p = person(a.leader))
        p->job = Guard;
    a.leader = 0;
    for (auto &r : crowns)
        if (r.city == old && r.end < 0)
            r.end = day;
    for (auto &p : deals) {
        if (p.a == old)
            p.a = dest;
        if (p.b == old)
            p.b = dest;
        if (p.a > p.b)
            std::swap(p.a, p.b);
    }
    for (auto &key : accords) {
        int x = key / 512, y = key % 512;
        if (x == old)
            x = dest;
        if (y == old)
            y = dest;
        key = min(x, y) * 512 + max(x, y);
    }
    recordChange(dest, b.polity, b.polity, Relocation, war);
}
void World::loseCapital(int i) {
    for (auto &c : wars)
        if (c.end < 0 && (c.a == i || c.b == i))
            finish(c, false, Vanished);
    auto v = cities(i);
    if (!v.empty())
        relocate(i,
                 *std::max_element(v.begin(), v.end(),
                                   [&](int a, int b) { return towns[a].count < towns[b].count; }),
                 -1);
    else
        retire(i, -1);
}
void World::transfer(int i, int to, int cause, int war) {
    if (i < 0 || to < 0 || i >= int(towns.size()) || to >= int(towns.size()) || !towns[i].count)
        return;
    int old = towns[i].realm;
    if (old == to || (to != i && !sovereign(to)))
        return;
    int from = towns[old].polity;
    if (i == to) {
        if (cause == Annexation)
            cause = Independence;
        registerRealm(i, cause, war, from);
        towns[i].unrest = 10;
        towns[i].recovery = day + Year * 3;
        event(Split, i, old);
    } else {
        if (old == i) {
            for (auto &c : wars)
                if (c.end < 0 && (c.a == old || c.b == old))
                    finish(c, false, Vanished);
            retire(old, war);
        }
        for (int j = 0; j < int(towns.size()); j++) {
            auto &t = towns[j];
            if (j != i && (old != i || t.realm != old))
                continue;
            t.realm = to;
            t.unrest = 10;
            t.recovery = day + Year * 5;
            if (t.count)
                recordChange(j, from, towns[to].polity, cause, war);
        }
        if (war < 0)
            event(Union, i, to);
    }
    for (auto &t : treaties)
        if (t.claim == i)
            t.claim = -1;
    for (auto &l : links)
        if (l.a == i || l.b == i || towns[l.a].realm == towns[l.b].realm)
            l.relation = towns[l.a].realm == towns[l.b].realm ? max(0, l.relation) : 0;
}
int World::candidate(int loser, int winner, int margin) const {
    int selected = -1, nearest = INT_MAX;
    for (int j : cities(loser))
        if (j != loser) {
            int d = dist(towns[j].pos, towns[winner].pos);
            if (d < nearest) {
                nearest = d;
                selected = j;
            }
        }
    if (selected < 0) {
        // A remote, stable capital retains independence on a narrow defeat.
        int reach = dist(towns[loser].pos, towns[winner].pos);
        int threshold =
            10 + (reach > 38 ? 4 : 0) + (!towns[loser].crisis && towns[loser].unrest < 50 ? 3 : 0);
        return margin >= threshold ? loser : -1;
    }
    if (margin >= 20 && (towns[loser].crisis || towns[loser].unrest >= 55))
        return loser;
    return selected;
}
void World::resolve(Campaign &c, int index) {
    int margin = abs(c.score);
    if (margin < 6)
        return;
    int win = c.score > 0 ? c.a : c.b, lose = win == c.a ? c.b : c.a;
    int target = candidate(lose, win, margin);
    if (target < 0)
        return;
    c.winner = win;
    c.province = target;
    auto list = cities(lose);
    int owner = towns[win].polity;
    auto handover = [&](int j) {
        int cause = Conquest;
        for (auto it = changes.rbegin(); it != changes.rend(); ++it)
            if (it->city == j && it->from == owner && it->to != owner) {
                cause = Restitution;
                break;
            }
        transfer(j, win, cause, index);
    };
    if (list.size() == 1) {
        handover(lose);
        return;
    }
    if (laws[Fragment] && laws[Revolt] && rules[States] && towns[lose].unrest >= 85 && towns[lose].crisis &&
        margin >= 18) {
        for (int j : list)
            if (j != lose)
                transfer(j, j, Liberation, index);
        handover(lose);
        c.province = lose;
        return;
    }
    if (target == lose) {
        int replacement = -1;
        for (int j : list)
            if (j != lose && (replacement < 0 || towns[j].count > towns[replacement].count))
                replacement = j;
        relocate(lose, replacement, index);
        // The old administrative seat is now an ordinary town.
        towns[lose].realm = replacement;
        lose = replacement;
    }
    handover(target);
    if (margin >= 20 && list.size() >= 3) {
        int nextCity = candidate(lose, win, 6);
        if (nextCity >= 0)
            handover(nextCity);
    }
}
void World::migratePolitics() {
    for (int i = 0; i < int(towns.size()); i++) {
        auto &t = towns[i];
        if (t.state && t.realm == i && t.count) {
            registerRealm(i);
            lives[t.polity].start = t.born;
        } else
            t.state = false;
    }
    changes.clear();
    for (auto &c : wars)
        treaties.push_back({towns[c.a].polity, towns[c.b].polity, c.end < 0 ? Pending : Legacy});
    std::erase_if(deals, [&](auto &p) { return !sovereign(p.a) || !sovereign(p.b); });
    std::erase_if(accords, [&](int p) { return !sovereign(p / 512) || !sovereign(p % 512); });
}
bool World::consistent() const {
    auto realm = [&](int i) { return i >= 0 && i < int(lives.size()); };
    auto city = [&](int i) { return i >= 0 && i < int(towns.size()); };
    auto war = [&](int i) { return i >= 0 && i < int(wars.size()); };
    for (int i = 0; i < int(towns.size()); i++) {
        auto &t = towns[i];
        if (!city(t.realm) || towns[t.realm].realm != t.realm)
            return false;
        if (t.state) {
            if (!sovereign(i) || !realm(t.polity) || lives[t.polity].capital != i ||
                lives[t.polity].end != -1)
                return false;
        } else if (t.polity != -1)
            return false;
    }
    for (int i = 0; i < int(lives.size()); i++) {
        auto &l = lives[i];
        if (!city(l.capital) || l.start < 0 || l.start > day || l.end > day ||
            (l.end != -1 && l.end < l.start) || (l.lastWar != -1 && !war(l.lastWar)) || l.color < 0 ||
            l.color >= 12)
            return false;
        if (l.end < 0 && towns[l.capital].polity != i)
            return false;
    }
    for (auto &p : deals)
        if (!sovereign(p.a) || !sovereign(p.b))
            return false;
    for (int k : accords)
        if (!sovereign(k / 512) || !sovereign(k % 512))
            return false;
    if (treaties.size() != wars.size())
        return false;
    for (int i = 0; i < int(wars.size()); i++) {
        auto &c = wars[i];
        auto &t = treaties[i];
        if ((t.left != -1 && !realm(t.left)) || (t.right != -1 && !realm(t.right)) || t.reason < Pending ||
            t.reason > Legacy || (t.claim != -1 && !city(t.claim)))
            return false;
        if ((c.end < 0) != (t.reason == Pending))
            return false;
        if (c.end < 0 && (!sovereign(c.a) || !sovereign(c.b) || t.left != towns[c.a].polity ||
                          t.right != towns[c.b].polity))
            return false;
        if (c.end < 0 && day - c.start > 180)
            return false;
        if (t.claim >= 0 && towns[t.claim].realm != c.a && towns[t.claim].realm != c.b)
            return false;
        if (c.province >= 0 && (c.end < 0 || (c.winner != c.a && c.winner != c.b)))
            return false;
        if (c.end >= 0 && t.claim != -1)
            return false;
    }
    for (auto &m : changes)
        if (!city(m.city) || m.day < 0 || m.day > day || (m.from != -1 && !realm(m.from)) ||
            (m.to != -1 && !realm(m.to)) || (m.war != -1 && !war(m.war)) || m.cause < Foundation ||
            m.cause > Restitution)
            return false;
    return true;
}
