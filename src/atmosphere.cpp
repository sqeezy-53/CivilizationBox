#include "world.h"

void World::setSky(int kind, int duration, int pos) {
    weather = kind;
    weatherStart = day;
    weatherEnd = day + duration;
    wind = int(hash32(cfg.seed + day) % 151) - 75;
    nextWeather = weatherEnd + 10 + hash32(day ^ cfg.seed) % 13;
    if (kind)
        event(Climate, -1, kind, pos);
}

void World::forecast() {
    if (!rules[Weather])
        weather = Fair;
    if (weather && day >= weatherEnd)
        weather = Fair;
    if (rules[Weather] && !weather && day >= nextWeather) {
        // Independent random stream: weather checks never consume citizen decisions.
        U h = hash32(cfg.seed ^ (day * 2718281u));
        int moisture = 0, temperature = 0, count = 0;
        for (int i = 0; i < 64; i++) {
            int p = hash32(h + i) % map.size();
            if (!map[p].land())
                continue;
            moisture += map[p].m;
            temperature += localTemp(p);
            count++;
        }
        moisture /= max(1, count);
        temperature /= max(1, count);
        nextWeather = day + 4;
        if (count && int(h % 100) < clamp(10 + moisture / 3 + (season() == 2 ? 5 : 0), 10, 46)) {
            int pick = hash32(h) % 100;
            int kind = pick < 24                       ? Overcast
                       : pick < 35                     ? Mist
                       : temperature <= 1              ? (pick < 80 ? Flurries : Snowstorm)
                       : moisture < 26                 ? Overcast
                       : pick < 74                     ? Drizzle
                       : pick < 90 || temperature < 12 ? Downpour
                                                       : Thunderstorm;
            setSky(kind, 5 + hash32(h + 71) % 6);
        }
    }
    if (!snowfall() && snow.empty())
        return;
    int width = (n + 7) / 8;
    snow.resize(width * width);
    bool remains = false;
    for (int y = 0; y < width; y++)
        for (int x = 0; x < width; x++) {
            int p = at(min(n - 1, x * 8 + 4), min(n - 1, y * 8 + 4));
            int temp = localTemp(p);
            auto &depth = snow[y * width + x];
            if (snowfall() && temp <= 1)
                depth = min(100, depth + (weather == Snowstorm ? 13 : 6));
            else if (temp > 1)
                depth = max(0, depth - min(15, 2 + temp / 3));
            remains |= depth > 0;
        }
    if (!remains)
        snow.clear();
}

const Lantern *World::lampAt(int p) const {
    for (auto &l : lamps)
        if (l.pos == p)
            return &l;
    return nullptr;
}
void World::relight() {
    illumination.clear();
    if (lamps.empty())
        return;
    illumination.resize(n * n);
    for (auto &l : lamps)
        if (l.state == 1 && map[l.pos].road == 1) {
            for (int y = -l.radius; y <= l.radius; y++)
                for (int x = -l.radius; x <= l.radius; x++) {
                    int q = offset(l.pos, x, y);
                    if (q >= 0 && x * x + y * y <= l.radius * l.radius)
                        illumination[q] = 1;
                }
        }
}
void World::breakLights(int p, int radius) {
    bool changed = false;
    for (auto &l : lamps)
        if (l.state == 1 && dist(p, l.pos) <= radius) {
            l.state = -1;
            changed = true;
        }
    if (changed)
        relight();
}
int World::lampTask(int i) const {
    auto &t = towns[i];
    if (t.stock[Wood] < 5 || t.stock[Stone] < 2)
        return -1;
    for (auto &l : lamps)
        if (l.town == i && l.state != 1)
            return l.pos;
    return -1;
}
bool World::installLamp(int i, int p) {
    auto &t = towns[i];
    if (map[p].road != 1 || t.stock[Wood] < 5 || t.stock[Stone] < 2)
        return false;
    for (auto &l : lamps)
        if (l.town == i && l.pos == p && l.state != 1) {
            t.spend(Wood, l.state < 0 ? 1 : 2);
            t.spend(Stone, 1);
            l.state = 1;
            relight();
            return true;
        }
    return false;
}
// The camera looks north. A tall roof one or two rows south covers the kerb.
int World::lampSide(int p) const {
    for (int side : {1, -1}) {
        bool clear = true;
        for (int dy = 0; dy <= 2; dy++)
            for (int dx : {0, side}) {
                int q = offset(p, dx, dy);
                if (q >= 0 && (map[q].road == 3 || (dy > 0 && map[q].tree())))
                    clear = false;
            }
        if (clear)
            return side;
    }
    return 0;
}
void World::streets() {
    if (std::erase_if(lamps, [&](auto &l) { return !towns[l.town].count || map[l.pos].road != 1; }))
        relight();
    bool moved = false;
    for (auto &l : lamps)
        if (!lampSide(l.pos)) {
            vector<int> open{l.pos};
            for (size_t j = 0; j < open.size() && open.size() < 40; j++) {
                int p = open[j];
                if (lampSide(p) && !lampAt(p)) {
                    l.pos = p;
                    moved = true;
                    break;
                }
                for (int d : {1, -1, n, -n}) {
                    int q = p + d;
                    if (q >= 0 && q < n * n && dist(p, q) == 1 && dist(l.pos, q) <= 4 && map[q].road == 1 &&
                        std::find(open.begin(), open.end(), q) == open.end())
                        open.push_back(q);
                }
            }
        }
    if (moved)
        relight();
    if (day % 6 != 0)
        return;
    for (int i = 0; i < int(towns.size()); i++) {
        auto &t = towns[i];
        if (t.count < 12 || t.homeless || t.stock[Wood] < 12 || t.stock[Stone] < 5)
            continue;
        int target = min(32, 1 + t.count / 24 + t.epoch()), count = 0;
        for (auto &l : lamps)
            if (l.town == i)
                count += l.state == 1 ? 1 : 100;
        if (count >= target)
            continue;
        int site = -1, best = 0;
        auto consider = [&](int origin, int importance) {
            for (int y = -2; y <= 2; y++)
                for (int x = -2; x <= 2; x++) {
                    int p = offset(origin, x, y);
                    if (p < 0 || map[p].road != 1 || lit(p) || (!illumination.empty() && illumination[p]) ||
                        lampAt(p) || !lampSide(p))
                        continue;
                    int score = importance - dist(p, origin);
                    for (int d : {-1, 1, -n, n})
                        if (p + d >= 0 && p + d < n * n && map[p + d].road == 1)
                            score += 2;
                    if (score > best) {
                        best = score;
                        site = p;
                    }
                }
        };
        consider(t.pos, 12);
        for (auto &h : t.houses)
            if (h.kind == Market || h.kind == House)
                consider(h.pos, h.kind == Market ? 11 : 5);
        if (site >= 0)
            lamps.push_back({site, i, t.epoch() >= 3 ? 4 : 3, 0});
    }
}
