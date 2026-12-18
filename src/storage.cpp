#include "world.h"
#include <QtEndian>
namespace {
struct Archive {
    QByteArray buf;
    qsizetype pos = 0;
    bool transport = true;
    bool marine = true;
    bool atmosphere = true;
    bool population = true;
    bool political = true, expanded = true;
    bool modern = true, living = true, housing = true;
    bool read = false, ok = true, legacy = false;
    void bytes(void *p, qsizetype n) {
        if (!ok)
            return;
        if (read) {
            if (n < 0 || n > buf.size() - pos) {
                ok = false;
                return;
            }
            memcpy(p, buf.constData() + pos, n);
            pos += n;
        } else
            buf.append(static_cast<const char *>(p), n);
    }
    template <class T> void field(T &v) {
        static_assert(std::has_unique_object_representations_v<T>);
        bytes(&v, sizeof v);
    }
    void field(bool &v) {
        u8 b = read ? 0 : u8(v);
        field(b);
        if (b > 1)
            ok = false;
        if (read)
            v = b == 1;
    }
    template <class... T> void fields(T &...v) { (field(v), ...); }
    template <class T> void list(vector<T> &v, int limit) {
        int n = v.size();
        field(n);
        if (!ok || n < 0 || n > limit || (read && qsizetype(n) * qsizetype(sizeof(T)) > buf.size() - pos)) {
            ok = false;
            return;
        }
        static_assert(std::has_unique_object_representations_v<T>);
        if (read)
            v.resize(n);
        if (n)
            bytes(v.data(), sizeof(T) * n);
    }
    void string(QString &s) {
        QByteArray b = s.toUtf8();
        int n = b.size();
        field(n);
        if (!ok || n < 0 || n > 256) {
            ok = false;
            return;
        }
        if (read)
            b.resize(n);
        bytes(b.data(), n);
        if (read)
            s = QString::fromUtf8(b);
    }
    void process(World &w) {
        static_assert(Q_BYTE_ORDER == Q_LITTLE_ENDIAN && sizeof(int) == 4);
        fields(w.cfg, w.rng, w.n, w.day, w.next, w.climate, w.weather, w.cap, w.births, w.record, w.fast,
               w.seasonOffset);
        for (auto &r : w.rules)
            field(r);
        list(w.map, 2048 * 2048);
        if (housing)
            list(w.people, 50000);
        else {
            if (modern) {
                constexpr int length = offsetof(Person, workplace);
                static_assert(length == 120);
                vector<array<char, length>> raw;
                list(raw, 50000);
                w.people.resize(raw.size());
                for (size_t i = 0; i < raw.size(); ++i)
                    memcpy(static_cast<void *>(&w.people[i]), raw[i].data(), length);
            } else {
                constexpr int length = offsetof(Person, blocked);
                vector<array<char, length>> raw;
                list(raw, 50000);
                w.people.resize(raw.size());
                for (size_t i = 0; i < raw.size(); i++)
                    memcpy(static_cast<void *>(&w.people[i]), raw[i].data(), length);
            }
        }
        list(w.dead, 125000);
        list(w.beasts, 10000);
        list(w.history, 8500);
        list(w.log, 21000);
        list(w.favorites, 50000);
        int n = w.towns.size();
        field(n);
        if (!ok || n < 0 || n > 512) {
            ok = false;
            return;
        }
        if (read)
            w.towns.resize(n);
        for (auto &t : w.towns) {
            fields(t.pos, t.race, t.realm, t.born, t.count, t.leader, t.tech, t.research, t.labor, t.plan,
                   t.site, t.wealth, t.unrest, t.lastColony, t.custom, t.state, t.crisis, t.stock, t.made,
                   t.used, t.b);
            list(t.houses, 4096);
            string(t.name);
        }
        n = w.links.size();
        field(n);
        if (!ok || n < 0 || n > 4096) {
            ok = false;
            return;
        }
        if (read)
            w.links.resize(n);
        for (auto &l : w.links) {
            fields(l.a, l.b, l.relation, l.moved, l.sea);
            list(l.route, 100000);
            if (!legacy)
                fields(l.cargo, l.leg, l.direction);
        }
        if (modern) {
            for (auto &b : w.laws)
                field(b);
            for (auto &t : w.towns) {
                string(t.title);
                fields(t.tint, t.crest, t.recovery, t.imports, t.exports, t.flour, t.bricks);
            }
            list(w.deals, 131072);
            if (living) {
                list(w.wars, political ? 65536 : 4096);
                list(w.accords, 131072);
            } else {
                vector<array<int, 9>> old;
                list(old, 4096);
                w.wars.resize(old.size());
                for (size_t i = 0; i < old.size(); i++)
                    memcpy(static_cast<void *>(&w.wars[i]), old[i].data(), 36);
            }
            list(w.crowns, 16384);
            if (expanded) {
                list(w.hazards, 24);
                list(w.temporary, 120000);
                list(w.vents, 512);
                if (political) {
                    for (auto &t : w.towns)
                        field(t.polity);
                    list(w.treaties, 65536);
                    list(w.changes, 1000000);
                    int count = w.lives.size();
                    field(count);
                    if (!ok || count < 0 || count > 262144 || (read && count * 28 > buf.size() - pos)) {
                        ok = false;
                        return;
                    }
                    if (read)
                        w.lives.resize(count);
                    for (auto &l : w.lives) {
                        fields(l.start, l.end, l.capital, l.ruler, l.color, l.lastWar);
                        string(l.name);
                    }
                    if (population)
                        for (auto &t : w.towns)
                            field(t.frame);
                    if (atmosphere) {
                        fields(w.weatherStart, w.weatherEnd, w.nextWeather, w.wind);
                        list(w.lamps, 65536);
                        list(w.snow, 65536);
                        if (marine) {
                            if (transport) {
                                list(w.spans, 4096);
                                list(w.paved, 2048 * 2048);
                            }
                            list(w.fields, 65536);
                            for (auto &l : w.links)
                                fields(l.captain, l.built, l.previous);
                            int boats = w.fleet.size();
                            field(boats);
                            if (!ok || boats < 0 || boats > 2048) {
                                ok = false;
                                return;
                            }
                            if (read)
                                w.fleet.resize(boats);
                            for (auto &v : w.fleet) {
                                fields(v.town, v.kind, v.dest, v.step, v.prev, v.home, v.land, v.fish);
                                list(v.crew, 8);
                                list(v.route, 65536);
                            }
                        }
                    }
                }
            }
        }
    }
};
} // namespace
bool World::valid() const {
    if (n <= 0 || n > 2048 || (!snow.empty() && snow.size() != size_t((n + 7) / 8) * ((n + 7) / 8)) ||
        weatherStart < 0 || weatherStart > day || weatherEnd < 0 || weatherEnd > 100000100 ||
        nextWeather < 0 || nextWeather > 100000100 || wind < -100 || wind > 100)
        return false;
    QSet<int> posts;
    for (auto &l : lamps) {
        if (l.pos < 0 || l.pos >= n * n || l.town < 0 || l.town >= int(towns.size()) || l.radius < 1 ||
            l.radius > 6 || l.state < -1 || l.state > 1 || posts.contains(l.pos))
            return false;
        posts.insert(l.pos);
    }
    if (n < 128 || n > 2048 || (n & (n - 1)) || n != cfg.size || int(map.size()) != n * n || cfg.preset < 0 ||
        cfg.preset > 10 || day < 0 || day > 100000000 || weather < 0 || weather > Mist || cap < 1 ||
        cap > 50000 || fast < 1 || fast > 5 || seasonOffset < 0 || seasonOffset > 3 || climate < -100 ||
        climate > 100 || next < 1 || next > 1000000000)
        return false;
    auto coord = [&](int p) { return p >= 0 && p < n * n; };
    if (!paved.empty() && paved.size() != map.size())
        return false;
    QSet<int> occupiedSpans;
    for (auto &b : spans) {
        if (!coord(b.bank) || (b.step != 1 && b.step != n) || b.town < 0 || b.town >= int(towns.size()) ||
            b.length < 1 || b.length > 16 || !coord(b.end()) || dist(b.bank, b.end()) != b.length + 1 ||
            b.type < 0 || b.type > 2 || b.stage < 0 || b.stage > 3 || b.paid < 0 || b.paid > 1 ||
            b.carrier < 0 || b.carrier >= next || b.length > array<int, 3>{3, 7, 16}[b.type])
            return false;
        for (int p = b.bank + b.step; p < b.end(); p += b.step) {
            if (occupiedSpans.contains(p))
                return false;
            occupiedSpans.insert(p);
        }
    }
    auto town = [&](int i) { return i >= 0 && i < int(towns.size()); };
    for (auto &t : towns)
        if (t.tint < -1 || t.tint > 11 || t.crest < 0 || t.crest > 3 || t.recovery < 0 ||
            t.recovery > day + 500 || t.flour < 0 || t.flour > 1000000 || t.bricks < 0 ||
            t.bricks > 1000000 || t.imports < 0 || t.exports < 0 || t.imports > 1000000000 ||
            t.exports > 1000000000)
            return false;
    for (auto &p : deals)
        if (!town(p.a) || !town(p.b) || p.a >= p.b || p.score < -100 || p.score > 100 || p.allied < 0 ||
            p.allied > 1 || p.until < 0 || p.until > day + 500)
            return false;
    for (auto &h : hazards)
        if (!timed(h.kind) || !coord(h.pos) || h.r < 1 || h.r > 32 || h.age < 0 || h.age >= h.life())
            return false;
    for (int p : vents)
        if (!coord(p))
            return false;
    for (auto &r : temporary) {
        if (!coord(r.pos) || r.until < day || r.until > day + 80 || !timed(r.kind))
            return false;
        for (auto t : {r.before, r.after})
            if (t.g >= Grounds || t.plant > 9 || t.ore >= Resources || t.road > 3)
                return false;
    }
    QSet<int> serving;
    for (int key : accords)
        if (key < 0 || !town(key / 512) || !town(key % 512) || key / 512 >= key % 512)
            return false;
    for (auto &c : wars) {
        if (c.grove != -1 && !coord(c.grove))
            return false;
        for (int j = 0; j < 16; j++)
            if (c.ids[j]) {
                if (!coord(c.grove) || !coord(c.posts[j]) || !coord(c.homes[j]) || c.ids[j] < 1 ||
                    c.ids[j] >= next)
                    return false;
                if (c.end < 0) {
                    if (serving.contains(c.ids[j]))
                        return false;
                    serving.insert(c.ids[j]);
                }
            }
    }
    for (auto &c : wars)
        if (!town(c.a) || !town(c.b) || c.a == c.b || c.start < 0 || c.start > day || c.end < -1 ||
            c.end > day || (c.end != -1 && c.end < c.start) || c.reason < 0 || c.reason > 3 ||
            c.expense < 0 || c.expense > 1000000 || c.score < -100 || c.score > 100 ||
            (c.province != -1 && !town(c.province)) || (c.winner != -1 && !town(c.winner)))
            return false;
    for (auto &r : crowns)
        if (!town(r.city) || r.id <= 0 || r.id >= next || r.start < 0 || r.start > day || r.end > day ||
            r.end < -1)
            return false;
    for (auto v : cfg.v)
        if (v < 0 || v > 100)
            return false;
    for (auto &t : map)
        if (t.g >= Grounds || t.plant > 9 || t.ore >= Resources || t.road > 3)
            return false;
    QSet<int> ids;
    int last = 0;
    for (auto &t : towns) {
        if (t.labor < 0 || t.labor > 10000000 || t.research < 0 || t.research > 1000000000 || t.wealth < 0 ||
            t.wealth > 1000000 || t.unrest < 0 || t.unrest > 100 || !coord(t.pos) || !town(t.realm) ||
            t.race < 0 || t.race > 3 || t.custom < 0 || t.custom > 7 || t.tech < 0 || t.tech > 1023 ||
            t.frame < 0 || t.frame > 2 || t.plan < -1 || t.plan >= Buildings ||
            (t.plan >= 0 && !coord(t.site)) || t.count < 0 || t.count > 50000)
            return false;
        for (int k : t.stock)
            if (k < 0 || k > 1000000)
                return false;
        for (int k : t.b)
            if (k < 0 || k > 100000)
                return false;
        for (auto &h : t.houses)
            if (!coord(h.pos) || h.kind < 0 || h.kind >= Buildings || h.level < 1 || h.level > 3)
                return false;
    }
    for (auto &a : people) {
        if (a.commute < 0 || a.commute > 100 || a.inside < 0 || a.inside > 1 || a.blocked < 0 ||
            a.blocked > 100 || a.taskEnd < 0 || a.taskEnd > day + 500 || a.born < -100000 || a.born > day ||
            a.id <= last || a.family < 0 || a.family >= next || a.hp < 1 || a.hp > 100 || a.hunger < 0 ||
            a.hunger > 100 || a.energy < 0 || a.energy > 100 || a.skill < 0 || a.skill > 100 ||
            a.amount < 0 || a.amount > 100000 || a.gen < 1 || a.gen > 100000 || a.id >= next ||
            !coord(a.pos) || !coord(a.prev) || a.race < 0 || a.race > 3 || a.job < 0 || a.job > Child ||
            a.trait < 0 || a.trait > 11 || a.act < 0 || a.act > Steered || a.cargo < 0 ||
            a.cargo >= Resources || (a.goal != -1 && !coord(a.goal)) || (a.town != -1 && !town(a.town)) ||
            (a.home >= 0 && (!town(a.town) || a.home >= int(towns[a.town].houses.size()))))
            return false;
        last = a.id;
        ids.insert(last);
    }
    for (auto &a : dead) {
        if (a.born < -100000 || a.born > day || a.died > day || a.id < 1 || a.id >= next ||
            ids.contains(a.id) || a.race < 0 || a.race > 3)
            return false;
        ids.insert(a.id);
    }
    for (auto &b : beasts) {
        if (b.age < 0 || b.age > 720 || b.energy < 1 || b.energy > 120 || !coord(b.pos) || !coord(b.prev) ||
            ids.contains(b.id) || b.id >= next || b.type < 0 || b.type > 10)
            return false;
        ids.insert(b.id);
    }
    for (auto &l : links) {
        if (l.leg < 0 || l.leg >= int(l.route.size()) || (l.direction != 1 && l.direction != -1) ||
            l.moved < 0 || l.moved > 1000000000)
            return false;
        for (auto q : l.cargo)
            if (q < 0 || q > 1000000)
                return false;
        if (l.relation < -100 || l.relation > 100 || !town(l.a) || !town(l.b) || l.route.empty())
            return false;
        for (int p : l.route)
            if (!coord(p))
                return false;
    }
    for (auto &e : log)
        if (e.arg < 0 || e.day < 0 || e.day > day || e.kind < 0 || e.kind >= EventCount ||
            (e.town != -1 && !town(e.town)) || (e.pos != -1 && !coord(e.pos)))
            return false;
    for (auto &a : people)
        if (a.mate && !ids.contains(a.mate))
            return false;
    for (auto &h : history) {
        for (int v : h.value)
            if (v < -100000 || v > 1000000000)
                return false;
        for (auto s : {h.stock, h.made, h.used})
            for (int v : s)
                if (v < 0 || v > 1000000000)
                    return false;
    }
    return true;
}
QByteArray World::pack() const {
    Archive a;
    a.process(const_cast<World &>(*this));
    if (!a.ok)
        return {};
    auto data = qCompress(a.buf, 2);
    return "CBOX011" + QCryptographicHash::hash(data, QCryptographicHash::Sha256) + data;
}
bool World::unpack(const QByteArray &b) {
    if (b.size() < 44 || b.size() > 96000000 ||
        (!b.startsWith("CBOX001") && !b.startsWith("CBOX002") && !b.startsWith("CBOX003") &&
         !b.startsWith("CBOX004") && !b.startsWith("CBOX005") && !b.startsWith("CBOX006") &&
         !b.startsWith("CBOX007") && !b.startsWith("CBOX008") && !b.startsWith("CBOX009") &&
         !b.startsWith("CBOX010") && !b.startsWith("CBOX011")) ||
        qFromBigEndian<U>(b.constData() + 39) > 96000000)
        return false;
    auto data = b.mid(39);
    if (QCryptographicHash::hash(data, QCryptographicHash::Sha256) != b.mid(7, 32))
        return false;
    Archive a;
    a.read = true;
    a.transport = b.startsWith("CBOX011");
    a.marine = a.transport || b.startsWith("CBOX010");
    a.atmosphere = a.marine || b.startsWith("CBOX009");
    a.population = a.atmosphere || b.startsWith("CBOX008");
    a.political = a.population || b.startsWith("CBOX007");
    a.expanded = a.political || b.startsWith("CBOX006");
    a.housing = a.expanded || b.startsWith("CBOX005");
    a.living = a.housing || b.startsWith("CBOX004");
    a.modern = a.living || b.startsWith("CBOX003");
    a.legacy = b.startsWith("CBOX001");
    a.buf = qUncompress(data);
    World w;
    a.process(w);
    if (!a.ok || a.pos != a.buf.size() || !w.valid())
        return false;
    if (!a.atmosphere && w.weather) {
        w.weatherStart = w.day;
        w.weatherEnd = w.day + 6;
    }
    for (auto &l : w.links) {
        if (l.previous < 0 || l.previous >= int(l.route.size()))
            return false;
        if (l.captain)
            w.aboard.insert(l.captain);
    }
    for (auto &f : w.fields)
        if (f.pos < 0 || f.pos >= w.n * w.n || f.stage < 0 || f.stage > 3 || f.last < 0 || f.last > w.day)
            return false;
    for (auto &v : w.fleet) {
        if ((!v.route.empty() && (v.crew.empty() || (v.kind == Ferry && v.dest < 0))) || v.home < 0 ||
            v.home >= w.n * w.n)
            return false;
        if (v.kind < 0 || v.kind > Settlers || v.town < 0 || v.town >= int(w.towns.size()) || v.dest < -1 ||
            v.dest >= int(w.towns.size()) || v.step < 0 || v.prev < 0 || v.land < -1 || v.land >= w.n * w.n ||
            v.fish < 0 || v.fish > 30 || (!v.route.empty() && max(v.step, v.prev) >= int(v.route.size())))
            return false;
        for (int p : v.route)
            if (p < 0 || p >= w.n * w.n)
                return false;
        for (int id : v.crew)
            w.aboard.insert(id);
    }
    w.relight();
    if (!a.modern) {
        for (auto &l : w.links) {
            int x = w.towns[l.a].realm, y = w.towns[l.b].realm;
            if (x != y)
                w.pact(x, y).score = l.relation;
        }
        for (int i = 0; i < int(w.towns.size()); i++)
            if (auto *p = w.person(w.towns[i].leader))
                w.crowns.push_back({i, p->id, p->family, max(0, p->appointed)});
    }
    if (!a.living)
        for (auto &c : w.wars)
            if (c.end < 0)
                w.gather(c);
    if (!a.political)
        w.migratePolitics();
    if (!w.consistent())
        return false;
    w.regroup();
    w.assignBuildings(!a.population);
    *this = std::move(w);
    return true;
}
bool World::save(QString path) const {
    auto write = [](QString file, const QByteArray &d) {
        QSaveFile f(file);
        return !d.isEmpty() && f.open(QIODevice::WriteOnly) && f.write(d) == d.size() && f.commit();
    };
    QFile old(path);
    if (old.exists()) {
        if (!old.open(QIODevice::ReadOnly) || old.size() > 96000000)
            return false;
        auto b = old.readAll();
        old.close();
        if (World{}.unpack(b) && !write(path + ".bak", b))
            return false;
    }
    return valid() && consistent() && write(path, pack());
}
bool World::load(QString path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) && f.size() <= 96000000 && unpack(f.readAll());
}
