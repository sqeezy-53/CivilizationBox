#include "world.h"
#include <iostream>
static void check(bool result, const char *label) {
    std::cout << (result ? "PASS " : "FAIL ") << label << std::endl;
    if (!result)
        exit(1);
}
static World channel(int width) {
    World w;
    Config cfg;
    cfg.size = 128;
    cfg.preset = 10;
    w.generate(cfg);
    w.beasts.clear();
    for (int p = 0; p < w.n * w.n; p++) {
        auto &tile = w.map[p];
        tile = Tile{};
        tile.g = p % 128 >= 60 && p % 128 < 60 + width ? River : Plain;
        tile.f = 85;
        tile.h = 50;
    }
    w.found(w.at(55, 64), 0, 34);
    w.found(w.at(65 + width, 64), 0, 34);
    for (auto &t : w.towns) {
        t.stock[Wood] = 150;
        t.stock[Stone] = 150;
        t.stock[Food] = 500;
        t.labor = 90;
        t.tech = (1 << Masonry) | (1 << Engineering) | (1 << Transit) | (1 << Navigation);
    }
    w.assignBuildings();
    return w;
}
int main() {
    auto w = channel(4);
    int p = w.at(60, 64);
    auto proposal = w.crossing(p);
    check(proposal.length == 4 && proposal.type == 1, "stone span across channel");
    check(!w.crossing(w.at(50, 64)).length && !channel(17).crossing(p).length,
          "invalid banks and open water");
    check(channel(9).crossing(p).type == 2, "island span");
    auto small = channel(2);
    for (auto &t : small.towns)
        t.tech = 1 << Masonry;
    check(small.crossing(p).type == 0, "timber span");
    small.links.push_back({0, 1, 1, 0, true, {p - 128, p, p + 128}});
    check(!small.crossing(p).length, "low span rejected on shipping lane");
    bool staged = false, done = false;
    for (int i = 0; i < 96 && !done; ++i) {
        w.tick();
        if (w.spans.empty())
            continue;
        auto b = w.spans.front();
        if (b.stage > 0 && b.stage < 3) {
            World copy;
            check(!w.map[b.bank + b.step].walk() && b.paid && b.carrier && copy.unpack(w.pack()) &&
                      copy.pack() == w.pack(),
                  "paid construction survives reload without opening road");
            staged = true;
        }
        done = b.stage == 3;
    }
    check(done && staged, "autonomous construction");
    auto b = w.spans.front();
    int deck = b.bank + b.step;
    check(w.map[b.bank].road == 1 && w.map[b.end()].road == 1 && w.navigable(deck),
          "connected banks and sea clearance");
    auto route = w.path(w.towns[0].pos, w.towns[1].pos, false, 24000, true);
    check(!route.empty() && std::find(route.begin(), route.end(), deck) != route.end(),
          "pedestrian crossing");
    auto &person = w.people.front();
    person.pos = b.bank;
    w.beginTraffic();
    for (int i = 0; i < 12 && person.pos != b.end(); ++i)
        person.pos = w.approach(person, b.end(), 0);
    check(person.pos == b.end(), "resident walks from bank to bank");
    w.links.clear();
    w.links.push_back({0, 1, 30, 0, false, route});
    auto &l = w.links.front();
    w.towns[0].stock[Wood] = 100;
    w.towns[1].stock[Wood] = 0;
    w.trade(l);
    int cargo = l.cargo[Wood];
    w.day += (13 - w.day % 12) % 12;
    w.sail(l);
    check(cargo && l.captain && w.aboard.contains(l.captain) && !w.towns[1].stock[Wood],
          "caravan has real driver and goods");
    World saved;
    check(saved.unpack(w.pack()) && saved.pack() == w.pack(), "transit reload");
    for (int i = 0; i < 200 && !l.moved; ++i) {
        ++w.day;
        w.sail(l);
    }
    check(w.towns[1].stock[Wood] == cargo && l.moved >= cargo, "cargo delivered on arrival");
    w = std::move(saved);
    w.map[deck].road = 0;
    w.transport();
    check(w.spans.front().stage == 0 && w.links.empty() && w.towns[0].stock[Wood] == 100 &&
              w.path(b.bank, b.end()).empty(),
          "damage cancels route and recovers cargo");
    for (int j = 0; j < 120 && w.spans.front().stage < 3; ++j)
        w.tick();
    check(w.spans.front().stage == 3 && w.map[deck].walk(), "autonomous repair");
    // A paved landing must not skip the first tile after the bridge.
    int landing = b.end(), straight = landing + b.step, beyond = straight + b.step;
    int turn = straight + (b.step == 1 ? w.n : 1);
    w.paved.resize(w.map.size());
    for (int p : {landing, straight, beyond, turn}) {
        w.map[p].g = Plain;
        w.map[p].road = 1;
        w.paved[p] = 1;
    }
    Person pedestrian;
    pedestrian.id = (w.day & 1) ^ 1;
    pedestrian.pos = landing;
    w.beginTraffic();
    w.traffic[landing] = 1;
    w.traffic[straight] = w.traffic[beyond] = w.traffic[turn] = 0;
    pedestrian.pos = w.approach(pedestrian, beyond);
    check(pedestrian.pos == straight, "resident takes one step off paved bridge landing");
    check(w.approach(pedestrian, turn) == turn, "resident can turn after the bridge");

}
