#include "world.h"
namespace {
void restore(World &w, const Recede &patch) {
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
}
} // namespace
bool World::trigger(int kind, int p, int r) {
    if (!timed(kind) || p < 0 || p >= n * n || hazards.size() >= 24)
        return false;
    hazards.push_back({kind, p, clamp(r, 1, 32)});
    event(Wonder, -1, kind, p);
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
        int phase = ++h.age - h.onset();
        if (phase < 0)
            continue;
        int span = h.kind == Pop || h.kind == Meteor ? 1
                   : h.kind == Caldera               ? 18
                   : h.kind == Drought               ? 20
                                                     : 7;
        if (phase >= span)
            continue;
        if (h.kind == Caldera && !phase && std::find(vents.begin(), vents.end(), h.pos) == vents.end()) {
            if (vents.size() == 512)
                vents.erase(vents.begin());
            vents.push_back(h.pos);
        }
        int r = h.r;
        for (int y = -r; y <= r; ++y)
            for (int x = -r; x <= r; ++x) {
                int p = offset(h.pos, x, y), d = x * x + y * y;
                if (p < 0 || d > r * r + r || int(sqrt(d) * span / (r + 1)) != phase)
                    continue;
                auto &u = map[p];
                Tile old = u;
                U k = hash32(p + h.pos);
                if (u.road == 3 || u.road == 2)
                    continue;
                bool core = d <= r * r / 3;
                switch (h.kind) {
                case Meteor:
                    u.g = core ? Crystal : Hill;
                    u.plant = 0;
                    u.ore = core ? Gems : Stone;
                    u.qty = core ? 9 : 24;
                    u.f = 9;
                    u.road = 0;
                    break;
                case Pop:
                    if (u.land()) {
                        u.g = Fairy;
                        u.plant = k % 3 ? 8 : 0;
                        u.f = 92;
                        u.m = 66;
                    }
                    break;
                case Caldera:
                    u.g = core || abs(x - (y % 3)) < 1 ? Lava : Hill;
                    u.road = 0;
                    u.plant = 0;
                    u.t = 96;
                    u.m = 9;
                    u.f = 6;
                    break;
                case Quake:
                    if (u.land() && abs(x - y / 2) <= 1) {
                        u.road = 0;
                        u.g = Hill;
                        u.f = 22;
                    }
                    break;
                case Deluge:
                    if (u.land()) {
                        u.g = Lake;
                        u.m = 100;
                        u.plant = 0;
                    }
                    break;
                case Drought:
                    if (u.land()) {
                        u.g = Desert;
                        u.m = 0;
                        u.f /= 4;
                        u.t = 92;
                        u.plant = 0;
                    }
                    break;
                case Whiteout:
                    if (u.land()) {
                        u.g = Snow;
                        u.t = 0;
                        u.m = 80;
                    }
                    break;
                }
                if (u == old)
                    continue;
                if (h.kind == Quake || h.kind == Deluge || h.kind == Whiteout || h.kind == Drought) {
                    if (temporary.size() >= 120000) {
                        u = old;
                        continue;
                    }
                    temporary.push_back({p, day + h.life() - h.age - int(k % 5), h.kind, old, u});
                }
                mark(p);
            }
        if (!phase)
            ++revision;
    }
    std::erase_if(hazards, [](auto &e) { return e.age >= e.life(); });
    std::erase_if(vents, [&](int p) { return map[p].g != Lava; });
}
