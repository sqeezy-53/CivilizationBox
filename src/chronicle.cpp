#include "world.h"
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    World w;
    if (argc == 2) {
        if (!w.load(argv[1]))
            return 1;
        std::cout << "migrated day " << w.day << " people " << w.people.size() << "\n";
        World z;
        if (!z.unpack(w.pack()))
            return 2;
        for (int j = 0; j < 100; j++)
            z.tick();
        return !z.valid();
    }
    if (argc != 4)
        return 2;
    int scenario = atoi(argv[1]), years = atoi(argv[2]), seed = atoi(argv[3]);
    if (scenario < 0 || scenario > 13 || years < 1 || years > 10000)
        return 2;
    if (scenario == 13) {
        Config c;
        c.preset = 10;
        c.size = 512;
        w.generate(c);
        w.cap = 24000;
        w.rules[Ageing] = w.rules[Hunger] = false;
        for (int y = 30; y < 500; y += 47)
            for (int x = 30; x < 500; x += 47)
                w.found(w.at(x, y), (x + y) % 4, 200);
    } else
        w.scenario(scenario);
    w.rng = seed;
    int peak = 0;
    QElapsedTimer tm;
    tm.start();
    std::cout << "scenario " << scenario << " rng " << seed << " map seed " << w.cfg.seed << " start "
              << w.people.size() << std::endl;
    for (int y = 1; y <= years; y++) {
        for (int i = 0; i < Year; i++)
            w.tick();
        if (!w.valid()) {
            std::cerr << "invalid " << y << std::endl;
            return 3;
        }
        if (y % 100 == 0 || y == years) {
            World z;
            if (!z.unpack(w.pack()))
                return 4;
            w = std::move(z);
        }
        peak = max(peak, int(w.people.size()));
        if (y == 10 || y == 100 || y == 500 || y == 1000 || y == 2600 || y == years) {
            int houses = 0, upgraded = 0, housed = 0, jobs = 0, indoors = 0, epoch = 0;
            for (auto &t : w.towns) {
                epoch = max(epoch, t.epoch());
                for (auto &h : t.houses) {
                    houses++;
                    upgraded += h.level > 1;
                }
            }
            for (auto &a : w.people) {
                housed += a.home >= 0;
                jobs += a.workplace >= 0;
                indoors += a.inside;
            }
            std::cout << " buildings " << houses << " upgraded " << upgraded << " housed " << housed
                      << " jobs " << jobs << " inside " << indoors << " topEpoch " << epoch << " ";
            int states = 0, poor = 0, changed = 0, allies = 0;
            for (auto &t : w.towns) {
                states += t.state;
                poor += t.count && t.crisis;
            }
            for (auto &p : w.deals)
                allies += p.allied;
            for (auto &c : w.wars)
                changed += c.province != -1;
            std::cout << "year " << y << " pop " << w.people.size() << " peak " << peak << " states "
                      << states << " pacts " << allies << " wars " << w.wars.size() << " transfers "
                      << changed << " shortages " << poor << " beasts " << w.beasts.size() << " reigns "
                      << w.crowns.size() << " ms " << tm.elapsed() << std::endl;
        }
    }
}
