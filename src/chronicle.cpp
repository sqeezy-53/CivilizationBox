#include "world.h"
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    World w;
    if (argc == 2 && QString::fromLocal8Bit(argv[1]) == "--population") {
        Config cfg;
        cfg.size = 512;
        cfg.preset = 10;
        for (int size : {100, 500, 1000, 2500, 5000, 10000, 24000}) {
            w.generate(cfg);
            w.cap = size;
            w.rules[Ageing] = w.rules[Hunger] = w.rules[Birth] = false;
            for (int y = 26; y < 500 && int(w.people.size()) < size; y += 44)
                for (int x = 26; x < 500 && int(w.people.size()) < size; x += 44)
                    w.found(w.at(x, y), (x + y) % 4, min(200, size - int(w.people.size())));
            for (int j = 0; j < 20; j++)
                w.tick();
            vector<double> samples;
            QElapsedTimer clock;
            double sum = 0;
            for (int j = 0; j < 200; j++) {
                clock.start();
                w.tick();
                double dt = clock.nsecsElapsed() * 1e-6;
                samples.push_back(dt);
                sum += dt;
            }
            if (!w.valid() || int(w.people.size()) != size)
                return 3;
            std::sort(samples.begin(), samples.end());
            std::cout << "population " << size << " mean_ms " << sum / 200 << " p99_ms " << samples[197]
                      << " max_ms " << samples.back() << std::endl;
        }
        return 0;
    }
    if (argc == 2) {
        if (!w.load(argv[1]))
            return 1;
        std::cout << "migrated day " << w.day << " people " << w.people.size() << "\n";
        World z;
        if (!z.unpack(w.pack()) || z.people.size() != w.people.size() || z.delegates != w.delegates ||
            z.returning != w.returning || z.wars.size() != w.wars.size() || !z.pack().startsWith("CBOX010"))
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
            if (!z.unpack(w.pack()) || z.people.size() != w.people.size() || z.delegates != w.delegates ||
                z.returning != w.returning || z.wars.size() != w.wars.size() ||
                !z.pack().startsWith("CBOX010"))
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
