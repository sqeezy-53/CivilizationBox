#include "world.h"
#include <iostream>
static void require(bool ok, const char *text) {
    std::cout << (ok ? "PASS " : "FAIL ") << text << std::endl;
    if (!ok)
        exit(1);
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    World w;
    int total = 0, events = 0;
    array<int, 10> days{};
    for (int s = 0; s < 5; s++) {
        Config cfg;
        cfg.seed = 3248 + s * 213;
        cfg.size = 128;
        cfg.preset = 1;
        w.generate(cfg);
        for (int i = 1; i <= Year * 20; i++) {
            w.day = i;
            w.forecast();
            days[w.weather]++;
            total++;
            events += w.weather != Fair && w.weatherStart == i;
        }
    }
    std::cout << "100 years, events " << events << " ticks by sky";
    for (auto count : days)
        std::cout << " " << count;
    std::cout << std::endl;
    require(days[Fair] * 100 > 65 * total && days[Fair] * 100 < 93 * total && days[Thunderstorm] &&
                days[Mist],
            "weather frequency");
    for (auto &t : w.map)
        t.t = 90;
    w.snow.clear();
    w.setSky(Snowstorm, 8);
    w.forecast();
    require(w.snow.empty(), "warm ground rejects snow");
    for (auto &t : w.map)
        t.t = 12;
    w.forecast();
    int dust = w.snowDepth(0);
    w.forecast();
    require(dust > 0 && w.snowDepth(0) > dust && w.snowDepth(0) < 100, "gradual snow");
    for (auto &t : w.map)
        t.t = 70;
    w.forecast();
    require(w.snowDepth(0) > 0 && w.snowDepth(0) < dust * 2, "gradual thaw");
    w.scenario(4);
    for (int i = 0; i < Year * 5; i++)
        w.tick();
    int built = 0;
    for (auto &l : w.lamps)
        built += l.state == 1;
    std::cout << "posts " << w.lamps.size() << " built " << built << std::endl;
    require(built > 0, "natural construction");
    while (!w.night())
        w.tick();
    int p = -1;
    for (auto &l : w.lamps)
        if (l.state == 1) {
            p = l.pos;
            break;
        }
    require(p >= 0 && w.lit(p), "street lit at night");
    w.breakLights(p, 12);
    require(!w.lit(p) && w.lampAt(p)->state == -1, "destruction removes light");
    World z;
    require(z.unpack(w.pack()) && z.pack() == w.pack() && !z.lit(p), "save damage and weather");
    for (int i = 0; i < Year * 10 && z.lampAt(p) && z.lampAt(p)->state != 1; i++)
        z.tick();
    require(z.lampAt(p) && z.lampAt(p)->state == 1, "autonomous repair");
    while (z.night())
        z.tick();
    require(!z.lit(p), "lights off during day");
}
