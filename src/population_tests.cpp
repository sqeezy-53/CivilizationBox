#include "world.h"
#include <iostream>
namespace {
void require(bool ok, const char *label) {
    if (!ok) {
        std::cerr << "FAIL " << label << std::endl;
        exit(1);
    }
}
void survey(int mode, int years) {
    World w;
    w.scenario(mode);
    int start = w.people.size();
    long long indoors = 0, eligible = 0, awake = 0, daytime = 0, moves = 0, reverse = 0, work = 0,
              unhoused = 0, night = 0, joins = 0, married = 0;
    int peak = 0, closed = 0, born = 0;
    QHash<int, int> last;
    for (int k = 0; k < years * Year; k++) {
        w.tick();
        int hour = w.day % Year;
        if (!hour)
            born += w.history.back().value[7];
        QHash<int, int> load;
        for (auto &t : w.towns) {
            for (int i = 0; i < int(t.houses.size()); i++) {
                auto &b = t.houses[i];
                require(t.residents[i] <= b.capacity() && t.workers[i] <= b.jobs(), "reservation overflow");
                if (hour == 24 && w.entrance(b.pos) < 0)
                    ++closed;
            }
        }
        for (auto &a : w.people) {
            if (w.onDuty(a.id) || a.town < 0)
                continue;
            if (!a.inside)
                peak = max(peak, ++load[a.pos]);
            if (a.inside)
                require(a.home >= 0 && w.dist(w.towns[a.town].houses[a.home].pos, a.pos) == 1 &&
                            w.map[a.pos].walk(),
                        "indoor invariant");
            if (a.pos != a.prev) {
                ++moves;
                if (last.value(a.id, -1) == a.pos)
                    ++reverse;
            }
            last[a.id] = a.prev;
            if (a.act == Working && a.taskEnd > w.day && a.goal >= 0)
                work++;
            if (hour == 24) {
                night++;
                if (a.home >= 0) {
                    eligible++;
                    indoors += a.inside;
                } else
                    ++unhoused;
                if (a.mate && a.mate > a.id) {
                    auto *partner = w.person(a.mate);
                    if (partner && partner->home >= 0 && a.home >= 0) {
                        married++;
                        joins += partner->home == a.home;
                    }
                }
            }
            if (!hour) {
                daytime++;
                awake += !a.inside;
            }
        }
        if (k % Year == 0)
            require(w.valid() && w.consistent(), "valid town state");
    }
    std::cout << "world " << mode << " seed " << w.cfg.seed << " years " << years << " start " << start
              << " end " << w.people.size() << " births " << born << " midnight_housed " << eligible
              << " midnight_inside " << indoors << " midnight_unhoused " << unhoused << " noon_awake "
              << awake << "/" << daytime << " moves " << moves << " immediate_returns " << reverse
              << " active_work " << work << " partners_together " << joins << "/" << married << " peak_load "
              << peak << " blocked_doors " << closed << std::endl;
    require(eligible && indoors * 2 > eligible && night && awake * 2 > daytime && work && moves && born > 0 &&
                !w.people.empty(),
            "population cycle");
}
} // namespace
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    World w;
    Config c;
    c.preset = 10;
    c.size = 128;
    w.generate(c);
    w.day = 3;
    int p = w.at(60, 60);
    for (int y = -9; y <= 9; y++)
        for (int x = -9; x <= 9; x++)
            w.map[w.offset(p, x, y)] = {Plain, 60, 55, 50, 80};
    w.found(p, 0, 3);
    auto &t = w.towns[0];
    t.plan = House;
    t.site = p + 5;
    t.labor = 80;
    w.build(0);
    require(t.frame == 1 && t.houses.empty(), "frame is not a home");
    World z;
    require(z.unpack(w.pack()) && z.towns[0].frame == 1 && z.towns[0].site == p + 5, "resume construction");
    z.build(0);
    require(z.towns[0].frame == 2 && !z.towns[0].beds(), "walls without occupancy");
    z.build(0);
    z.assignBuildings();
    require(z.towns[0].beds() == 7 && z.towns[0].stock[Wood] < t.stock[Wood] && z.entrance(p + 5) >= 0,
            "completed home with usable door");
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++)
            if (x || y)
                z.map[z.offset(p + 5, x, y)] = {Forest, 55, 55, 55, 60, 3};
    z.assignBuildings();
    require(z.entrance(p + 5) < 0 && z.towns[0].homeless == 3, "blocked door unavailable");
    z.map[p + 4].plant = 0;
    z.assignBuildings();
    require(z.towns[0].homeless == 0, "reopen door");
    std::cout << "PASS construction stages, save, door obstruction and recovery" << std::endl;
    for (int mode : {0, 2, 4})
        survey(mode, argc > 1 ? atoi(argv[1]) : 10);
    std::cout << "PASS three populated worlds" << std::endl;
}
