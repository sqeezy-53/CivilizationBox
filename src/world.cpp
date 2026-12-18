#include "world.h"
namespace {
double noise(U seed, double x, double y) {
    int i = floor(x), j = floor(y);
    auto h = [&](U a, U b) { return hash32(seed + a * 321749u + b * 971267u) / 2147483648. - 1; };
    x -= i;
    y -= j;
    x *= x * (3 - 2 * x);
    y *= y * (3 - 2 * y);
    return std::lerp(std::lerp(h(i, j), h(i + 1, j), x), std::lerp(h(i, j + 1), h(i + 1, j + 1), x), y);
}
double field(U s, double x, double y, int oct = 5) {
    double v = 0, a = .56;
    while (oct--) {
        v += noise(s, x, y) * a;
        x = x * 2.08 + 17;
        y = y * 2.08 + 41;
        a *= .51;
        s += 547;
    }
    return v;
}
} // namespace
void World::generate(Config c) {
    *this = World{};
    cfg = c;
    n = c.size;
    rng = c.seed;
    rules.fill(true);
    map.resize(n * n);
    auto v = c.v;
    int mode = c.preset == 8 ? rnd(8) : c.preset;
    double freq = array<double, 11>{3, 4, 7, 5, 12, 4, 4, 5, 4, 4, 4}[mode] * pow(2, (50 - v[8]) / 46.);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            double a = (x + .5) / n, b = (y + .5) / n;
            double u = a * freq, w = b * freq;
            double warp = field(rng + 74, u * .8, w * .8, 3);
            double z = field(rng, u + warp * .74, w + .51 * warp, 6);
            double d = hypot(a - .5, b - .5) * 2;
            double margin = min({a, b, 1 - a, 1 - b});
            double h = 50 + z * (26 + v[1] * .54) +
                       (mode == 0   ? 32 - d * 33
                        : mode == 3 ? 42 - d * 57
                        : mode == 2 ? -3
                        : mode == 4 ? -9
                        : mode == 1 ? 1
                                    : 9) -
                       max(0., .115 - margin) * 360 + 50 - v[0];
            if (mode == 9)
                h = 22;
            if (mode == 10)
                h = 62;
            auto &t = map[y * n + x];
            t.h = clamp(int(h), 0, 100);
            int heat = v[3] + 30 - abs(b - .5) * 115 + warp * 32 - max(0., h - 68) * .59 +
                       (mode == 5   ? 28
                        : mode == 6 ? -53
                        : mode == 7 ? 27
                                    : 0);
            int moist = v[4] + field(rng + 163, u * 1.35, w * 1.35) * 68 +
                        (mode == 5   ? -40
                         : mode == 7 ? 27
                                     : 0);
            t.t = clamp(heat, 0, 100);
            t.m = clamp(moist, 0, 100);
            t.f = clamp(int(v[5] + moist * .7 - abs(heat - 55) * .76 - 12), 0, 100);
            double ridge = abs(field(rng + 615, u * 1.61, w * 1.61, 4));
            t.g = mode == 10                                   ? Plain
                  : h < 41                                     ? Ocean
                  : h < 50                                     ? Sea
                  : h < 52.6                                   ? Sand
                  : h > 62 && ridge < v[2] * .0013 && v[2] > 0 ? (heat > 75 && moist < 18 ? Lava : Peak)
                  : heat < 12                                  ? Snow
                  : heat < 24                                  ? Tundra
                  : moist < 19                                 ? Desert
                  : h > 72 && ridge < .23                      ? Hill
                  : moist > 76 && h < 60                       ? Swamp
                  : moist > 60 && heat > 68                    ? Jungle
                  : moist > 52                                 ? Forest
                  : heat > 60 && moist < 39                    ? Grassland
                                                               : Plain;
            if (t.water())
                t.f = 0;
        }
    if (mode < 9) {
        for (int i = 0; i < n * v[9] / 440; i++) {
            int p = rnd(n * n);
            if (map[p].h < 63)
                continue;
            for (int k = 0; k < n / 4; k++) {
                auto &t = map[p];
                if (t.water())
                    break;
                t.g = River;
                t.f = 0;
                int best = p;
                for (int dx = -1; dx <= 1; dx++)
                    for (int dy = -1; dy <= 1; dy++) {
                        int j = offset(p, dx, dy);
                        if (j < 0)
                            continue;
                        if (map[j].h < map[best].h)
                            best = j;
                        if (map[j].land()) {
                            map[j].m = max<int>(70, map[j].m);
                            map[j].f = max<int>(80, map[j].f);
                        }
                    }
                if (best == p) {
                    int r = 1 + rnd(1 + n / 160);
                    for (int dx = -r; dx <= r; dx++)
                        for (int dy = -r; dy <= r; dy++) {
                            int j = offset(p, dx, dy);
                            if (j >= 0 && dx * dx + dy * dy <= r * r)
                                map[j].g = Lake;
                        }
                    break;
                }
                p = best;
            }
        }
    }
    seedNature();
    collect();
}
void World::seedNature() {
    for (int p = 0; p < n * n; p++) {
        auto &t = map[p];
        if (!t.land())
            continue;
        int chance = t.g == Forest || t.g == Jungle                ? 67
                     : t.g == Snow || t.g == Desert || t.g == Sand ? 2
                     : t.g == Tundra                               ? 10
                                                                   : 21;
        if (rnd(5000) < chance * cfg.v[6]) {
            t.plant = t.g == Jungle   ? 5
                      : t.g == Forest ? (t.t < 47 ? 4 : 3)
                      : t.g == Tundra ? 4
                      : t.g == Swamp  ? 7
                                      : array<int, 9>{1, 1, 1, 2, 2, 3, 6, 8, 8}[rnd(9)];
            t.age = 15 + rnd(140);
        }
        if (rnd(1500) < cfg.v[7] * (t.g == Hill ? 5 : 1)) {
            t.ore = array<int, 9>{Stone, Stone, Stone, Clay, Clay, Iron, Iron, Gold, Gems}[rnd(9)];
            t.qty = 18 + rnd(120);
        }
    }
    for (int i = 0; i < min(n * n / 220, 3000); i++) {
        int p = rnd(n * n);
        animal(p, map[p].water() ? 8 : rnd(10));
    }
}
void World::animal(int p, int type) {
    if (p < 0 || p >= n * n || beasts.size() >= 9000 || (type == 8 ? !map[p].water() : !map[p].land()))
        return;
    beasts.push_back({next++, p, p, type, 60 + rnd(40), rnd(150)});
}
int World::near(int p, int radius, int race) const {
    int result = -1;
    for (int i = 0; i < int(towns.size()); i++) {
        auto &t = towns[i];
        int d = dist(t.pos, p);
        if (t.count && d <= radius && (race < 0 || race == t.race)) {
            result = i;
            radius = d;
        }
    }
    return result;
}
int World::suitable(int p, int r, int radius) {
    int best = -1, score = -1000;
    for (int k = 0; k < 96; k++) {
        int j = k ? offset(p, rnd(radius * 2 + 1) - radius, rnd(radius * 2 + 1) - radius) : p;
        if (j < 0 || !map[j].land())
            continue;
        auto &t = map[j];
        int v = t.f - dist(p, j) * 2 +
                (r == 1 && t.g == Forest                        ? 46
                 : r == 2 && (t.g == Hill || t.qty)             ? 54
                 : r == 3 && (t.g == Plain || t.g == Grassland) ? 38
                                                                : 0);
        if (v > score) {
            best = j;
            score = v;
        }
    }
    return best;
}
void World::scenario(int s) {
    if (s >= 7) {
        scenario(s == 9 ? 2 : s == 11 ? 0 : s == 8 ? 1 : 4);
        if (s == 11) {
            while (day < 1000 * Year)
                tick();
            return;
        }
        if (s == 12) {
            laws[Pacifist] = true;
            rules[Conflict] = false;
            enforce();
        }
        if (s == 8)
            for (int j = 0; j < 120; j++)
                tick();
        if (s == 9)
            for (int j = 0; j < 180; j++)
                tick();
        if (s == 10)
            for (int i = 1; i < min(5, int(towns.size())); i++) {
                transfer(i, 0);
                towns[i].recovery = 0;
                towns[i].unrest = 78;
            }
        if (s == 7) {
            command(0, 1, AtWar, 1);
            command(2, 3, Allied);
            command(4, 5, Tense);
        }
        return;
    }
    Config c;
    c.preset = array<int, 7>{3, 0, 2, 5, 0, 1, 7}[s];
    c.size = s == 5 ? 1024 : 256;
    c.seed = 19443 + 217 * s;
    generate(c);
    if (s == 5) {
        beasts.clear();
        history.clear();
        collect();
        return;
    }
    for (int i = 0; i < (s == 0 ? 3 : s == 4 ? 8 : 4); i++) {
        for (int k = 0; k < 500; k++) {
            int p = suitable(rnd(n * n), i % 4, 9);
            if (p < 0 || near(p, 39) >= 0 || dist(p, n * n / 2 + n / 2) > 100)
                continue;
            if (s == 4 || s == 2) {
                const size_t minimum = s == 2 ? 38 : 85;
                // Choose sites with enough connected, open ground for the starting population.
                vector<int> sites{p};
                QSet<int> seen{p};
                for (size_t u = 0; u < sites.size() && sites.size() < minimum; ++u)
                    for (int d : {1, -1, n, -n}) {
                        int q = sites[u] + d;
                        if (q >= 0 && q < n * n && dist(q, sites[u]) == 1 && dist(q, p) <= 6 &&
                            map[q].walk() && !seen.contains(q)) {
                            sites.push_back(q);
                            seen.insert(q);
                        }
                    }
                if (sites.size() < minimum)
                    continue;
            }
            int dock = -1;
            if (s == 2) {
                bool coast = false;
                for (int x = -5; x <= 5; x++)
                    for (int y = -5; y <= 5; y++) {
                        int q = offset(p, x, y);
                        if (q >= 0 && map[q].water())
                            coast = true;
                    }
                if (!coast)
                    continue;
                // Island towns need real access to a waterfront and room for the first households.
                if (towns.size() == 1 && !path(p, towns.front().pos).empty())
                    continue;
                int landing = -1;
                for (int d = 1; d <= 8 && landing < 0; d++)
                    for (int dx = -d; dx <= d && landing < 0; dx++)
                        for (int dy = -d; dy <= d; dy++) {
                            int q = offset(p, dx, dy);
                            if (q < 0 || !map[q].walk() || dist(p, q) != d || entrance(q) < 0)
                                continue;
                            for (int delta : {1, -1, n, -n}) {
                                int water = q + delta;
                                if (water >= 0 && water < n * n && dist(water, q) == 1 &&
                                    map[water].water() && !street(p, q, false).empty()) {
                                    landing = q;
                                    break;
                                }
                            }
                            if (landing >= 0)
                                break;
                        }
                if (landing < 0)
                    continue;
                if (towns.size() == 1) {
                    int first = -1;
                    for (auto &b : towns.front().houses)
                        if (b.kind == Port)
                            first = b.pos;
                    if (first < 0 || path(first, landing, true, 100000).empty())
                        continue;
                }
                dock = landing;
            }
            if (s == 6) {
                for (int x = -17; x <= 17; x++)
                    for (int y = -17; y <= 17; y++) {
                        int j = offset(p, x, y);
                        if (j >= 0 && map[j].land() && x * x + y * y < 190 + rnd(70)) {
                            map[j].g = Fairy + i % 3;
                            if (!rnd(4))
                                map[j].plant = 9;
                        }
                    }
                animal(p, 10);
            }
            // Reserve the quay while settlers choose their arrival cells.
            if (dock >= 0) {
                if (traffic.empty())
                    beginTraffic();
                traffic[dock] = 2;
            }
            found(p, i % 4, s == 4 ? 95 : s == 2 ? 38 : 9);
            if (dock >= 0)
                traffic[dock] = 0;
            if (s == 4 || s == 2) {
                auto &t = towns.back();
                t.tech = s == 2 ? 79 : 1023;
                t.stock.fill(500);
                t.labor = 3000;
                if (dock >= 0) {
                    t.plan = Port;
                    t.site = dock;
                }
                for (int z = 0; z < (s == 4 ? 43 : 16); z++)
                    build(towns.size() - 1);
            }
            break;
        }
    }
    history.clear();
    collect();
    for (int k = 0; k < (s == 4 || s == 2 ? 52 : 5); k++)
        tick();
}
int World::walk(int p, int dest, bool wet) {
    if (p == dest || dest < 0)
        return p;
    int x = (dest % n > p % n) - (dest % n < p % n), y = (dest / n > p / n) - (dest / n < p / n);
    for (auto [dx, dy] : {std::pair{x, y}, {x, 0}, {0, y}, {x, 1}, {x, -1}, {1, y}, {-1, y}}) {
        int j = offset(p, dx, dy);
        if (j >= 0 && j != p && (wet ? map[j].water() : map[j].walk()))
            return j;
    }
    return p;
}
// Breadth-first routes are built only when a connection changes.
vector<int> World::path(int a, int b, bool sea, int limit, bool pedestrian) const {
    if (a < 0 || b < 0 || a >= n * n || b >= n * n)
        return {};
    // Visit stamps avoid hashing every neighbour and clearing the world for each query.
    static thread_local vector<int> prev, queue;
    static thread_local vector<U> seen;
    static thread_local U generation = 0;
    if (++generation == 0) {
        seen.clear();
        ++generation;
    }
    if (seen.size() < map.size()) {
        seen.resize(map.size());
        prev.resize(map.size());
    }
    seen[a] = generation;
    prev[a] = -1;
    queue.clear();
    queue.push_back(a);
    for (size_t i = 0; i < queue.size() && int(i) < limit; i++) {
        int p = queue[i];
        if (p == b) {
            vector<int> v;
            while (p != -1) {
                v.push_back(p);
                p = prev[p];
            }
            std::reverse(v.begin(), v.end());
            return v;
        }
        for (int d : {1, -1, n, -n}) {
            int j = p + d;
            if (j < 0 || j >= n * n || seen[j] == generation || (d == 1 && j % n == 0) ||
                (d == -1 && p % n == 0))
                continue;
            if (pedestrian && !map[j].walk())
                continue;
            if (j != b && !(sea ? navigable(j) : map[j].land()))
                continue;
            seen[j] = generation;
            prev[j] = p;
            queue.push_back(j);
        }
    }
    return {};
}
QString World::pname(int id, int race, int family) const {
    static const QStringList start[] = {QString("Al Mer Tor Cas Bran Or Lin Vel").split(' '),
                                        QString("Eli Yva Sil Fae Ilu Aes Lio Nai").split(' '),
                                        QString("Dur Gor Brok Dun Khaz Bor Gim Thur").split(' '),
                                        QString("Gha Ur Mog Zog Krag Gar Shar Grum").split(' ')};
    static const QStringList end[] = {
        QString("en an el is ia a o in").split(' '), QString("riel ith ara wyn las rin ael lea").split(' '),
        QString("din rik li mar gar rin or im").split(' '), QString("ka ak ush og ra uk ar iz").split(' ')};
    auto f = [&](U i) {
        i = hash32(i + cfg.seed);
        return start[race][i % 8] + end[race][(i / 8) % 8];
    };
    return f(id) + (family ? " " + f(family + 15) : "");
}
void World::event(int kind, int town, int arg, int p) {
    if (p < 0 && town >= 0)
        p = towns[town].pos;
    log.push_back({day, kind, town, p, arg});
    if (log.size() > 20000)
        log.erase(log.begin(), log.begin() + 1000);
}
