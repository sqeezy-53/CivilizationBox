#include "world.h"

// One congestion snapshot per day. Counts include earlier reservations in this tick.
// Rebuilt from citizen positions after loading, never part of the save format.
void World::beginTraffic() {
    if (traffic.size() != map.size()) {
        traffic.assign(map.size(), 0);
        trafficCells.clear();
    }
    for (int p : trafficCells)
        traffic[p] = 0;
    trafficCells.clear();
    for (auto &a : people)
        if (!a.inside && !traffic[a.pos]++)
            trafficCells.push_back(a.pos);
}
// Walkable perimeter squares are entrances. A diagonal requires an open side.
int World::entrance(int building, int from, bool exiting) const {
    int best = -1, score = INT_MAX;
    for (int dir = 0; dir < 8; dir++) {
        int dx = array<int, 8>{0, -1, 1, 0, -1, 1, 1, -1}[dir],
            dy = array<int, 8>{1, 0, 0, -1, 1, 1, -1, -1}[dir];
        int q = offset(building, dx, dy);
        if (q < 0 || !map[q].walk())
            continue;
        if (dx && dy && !map[offset(building, dx, 0)].walk() && !map[offset(building, 0, dy)].walk())
            continue;
        int load = traffic.empty() ? 0 : traffic[q];
        if (exiting && load >= 2)
            continue;
        int s = (from >= 0 ? dist(q, from) * 10 : 0) + (map[q].road ? 0 : 2) + (dx && dy ? 2 : 0) +
                (exiting ? load * 12 : 0);
        if (s < score) {
            score = s;
            best = q;
        }
    }
    return best;
}
int World::approach(Person &a, int dest, int reach) {
    int p = a.pos;
    if (dest < 0 || dist(p, dest) <= reach)
        return p;
    int x = p % n, y = p / n, tx = dest % n, ty = dest / n;
    auto length = [&](int nx, int ny) {
        int dx = abs(nx - tx), dy = abs(ny - ty);
        return max(dx, dy) * 10 + min(dx, dy) * 4;
    };
    auto open = [&](int j) { return j >= 0 && map[j].walk(); };
    int base = length(x, y), best = p, minimum = base + 24;
    // Prefer streets, discourage traffic through a packed plaza and avoid cutting corners.
    for (int dir = 0; dir < 8; dir++) {
        int index = (dir + (a.id & 7)) & 7;
        int dx = array<int, 8>{0, 1, 1, 1, 0, -1, -1, -1}[index],
            dy = array<int, 8>{-1, -1, 0, 1, 1, 1, 0, -1}[index];
        int j = at(x + dx, y + dy);
        if (!open(j) || traffic[j] >= 2)
            continue;
        if (dx && dy && (!open(at(x + dx, y)) || !open(at(x, y + dy))))
            continue;
        int score = length(x + dx, y + dy) + (dx && dy ? 4 : 0) - (map[j].road ? 5 : 0) - (lit(j)?3:0) +
                    min(22, int(traffic[j]) * 10) + (j == a.last ? 26 : 0);
        if (score < minimum) {
            minimum = score;
            best = j;
        }
    }
    // A small bounded detour is enough for the gaps between blocks, riverbanks and headlands.
    if (best == p || best == a.last || length(best % n, best / n) >= base) {
        struct Hop {
            int x, y, first;
        };
        array<Hop, 289> queue;
        int count = 1;
        queue[0] = {0, 0, -1};
        bool seen[289]{};
        seen[144] = true;
        bool solved = false;
        for (int k = 0; k < count && !solved; k++) {
            auto cur = queue[k];
            for (int d = 0; d < 4; d++) {
                int dx = cur.x + array<int, 4>{1, 0, -1, 0}[d], dy = cur.y + array<int, 4>{0, 1, 0, -1}[d];
                if (abs(dx) > 8 || abs(dy) > 8)
                    continue;
                int key = 144 + dx + 17 * dy;
                if (seen[key])
                    continue;
                seen[key] = true;
                int j = at(x + dx, y + dy);
                if (!open(j) || (k == 0 && (traffic[j] >= 2 || j == a.last)))
                    continue;
                int first = k == 0 ? j : cur.first;
                if (max(abs(x + dx - tx), abs(y + dy - ty)) <= reach ||
                    (base > 80 && length(x + dx, y + dy) < base)) {
                    best = first;
                    solved = true;
                    break;
                }
                queue[count++] = {dx, dy, first};
            }
        }
        if (!solved) {
            // Release the previous tile after waiting so a cul-de-sac remains escapable.
            a.last = -1;
            return p;
        }
    }
    if (best == p)
        return p;
    // Slow to single steps at the bridge approaches as well as on the deck.
    auto nextToBridge = [&](int tile) {
        for (auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            int neighbor = offset(tile, dx, dy);
            if (neighbor >= 0 && map[neighbor].road == 2)
                return true;
        }
        return false;
    };
    // A faster second step only on a straight, clear paved stretch.
    if (((a.id + day) & 1) && pavedAt(p) && pavedAt(best) && !traffic[best] && dist(best, dest) > reach) {
        int step = best - p, q = best + step;
        if ((abs(step) == 1 || abs(step) == n) && q >= 0 && q < n * n && dist(q, best) == 1 && pavedAt(q) &&
            !traffic[q] && dist(q, dest) < dist(best, dest) && !nextToBridge(p) && !nextToBridge(q))
            best = q;
    }
    if (traffic[best] >= 2 && traffic[best] >= traffic[p])
        return p;
    if (traffic[p])
        traffic[p]--;
    if (!traffic[best]++)
        trafficCells.push_back(best);
    a.last = p;
    return best;
}

int World::arrival(int p, int id, int radius) {
    if (!radius)
        return p;
    int best = p, low = INT_MAX;
    for (int k = 0; k < 32; k++) {
        U v = hash32(U(id) * 37 + k);
        int q = offset(p, int(v % (2 * radius + 1)) - radius, int((v >> 12) % (2 * radius + 1)) - radius);
        if (q < 0 || !map[q].walk())
            continue;
        int load = traffic.empty() ? 0 : traffic[q];
        if (load < low) {
            best = q;
            low = load;
            if (!load)
                break;
        }
    }
    if (!traffic.empty() && !traffic[best]++)
        trafficCells.push_back(best);
    return best;
}
#include <queue>
// Bounded least-cost street. Reusing an existing street is cheaper than clearing a new one.
vector<int> World::street(int a, int b, bool bridge) const {
    using Entry = std::pair<int, int>;
    std::priority_queue<Entry, vector<Entry>, std::greater<Entry>> queue;
    constexpr int width = 65;
    array<int, width * width> from, price;
    price.fill(INT_MAX);
    auto idx = [&](int p) { return (p / n - a / n + 32) * width + p % n - a % n + 32; };
    price[idx(a)] = 0;
    queue.emplace(0, a);
    while (!queue.empty()) {
        auto [cost, p] = queue.top();
        queue.pop();
        if (cost != price[idx(p)])
            continue;
        if (p == b) {
            vector<int> result;
            while (p != a) {
                result.push_back(p);
                p = from[idx(p)];
            }
            return result;
        }
        for (int d : {1, -1, n, -n}) {
            int q = p + d;
            if (q < 0 || q >= n * n || dist(q, p) > 1 || dist(a, q) > 32)
                continue;
            auto &u = map[q];
            if (u.road == 3 || (!u.land() && !(u.water() && bridge)))
                continue;
            int next = cost + (u.road ? 2 : u.water() ? 28 : u.plant ? 9 : 7) + abs(int(u.h) - map[p].h) / 3;
            int j = idx(q);
            if (next >= price[j])
                continue;
            from[j] = p;
            price[j] = next;
            queue.emplace(next, q);
        }
    }
    return {};
}
