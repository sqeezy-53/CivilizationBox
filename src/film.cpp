#include "game.h"
#include <iostream>
int film(Game &a, QString mode) {
    a.resize(1280, 720);
    a.show();
    a.repaint();
    QApplication::processEvents();
    World v;
    bool stress = mode == "performance", battle = mode.startsWith("war"), close = mode == "war-closeup";
    if (stress) {
        Config c;
        c.preset = 10;
        c.size = 512;
        v.generate(c);
        v.cap = 24000;
        v.rules[Hunger] = v.rules[Ageing] = false;
        for (int y = 30; y < 500; y += 47)
            for (int x = 30; x < 500; x += 47)
                v.found(v.at(x, y), (x + y) % 4, 240);
        for (int j = 0; j < 20; j++)
            v.tick();
    } else
        v.scenario(battle ? 7 : 4);
    a.start(std::move(v));
    auto &w = a.w;
    a.opt.notify = false;
    a.compact = true;
    a.mouse = {-500, -500};
    a.opt.names = false;
    a.opt.lights = false;
    int fps = 24, total = mode == "city-life" ? 61 : mode == "cinematic" ? 27 : battle ? 26 : 14;
    if (battle) {
        a.observe(0);
        a.zoom = a.target = close ? 52 : 5;
        if (!close) {
            a.layer = 13;
            a.refresh();
            a.watchWar = -1;
            auto &event = w.wars.front();
            int x = w.towns[event.a].pos, y = w.towns[event.b].pos;
            a.cx = .5 * (x % w.n + y % w.n) + .5;
            a.cy = .5 * (x / w.n + y / w.n) + .5;
            a.zoom = a.target = min(8., 490. / max(1, w.dist(x, y)));
            a.opt.names = true;
        }
    } else if (stress) {
        a.cx = a.cy = 240;
        a.zoom = a.target = 6;
        a.speed(7);
    } else if (mode == "cinematic") {
        a.cinema = true;
        a.clean = true;
        a.opt.lights = true;
    } else {
        a.zoom = a.target = mode == "city-life" ? 34 : 61;
        a.clean = true;
        a.opt.lights = mode == "city-life";
    }
    QFile out;
    if (!out.open(stdout, QIODevice::WriteOnly))
        return 2;
    for (int f = 0; f < fps * total; f++) {
        if (battle) {
            if (f == fps * 10)
                a.speed(3);
            if (f == fps * 18 && w.wars[0].end < 0)
                w.command(0, 1, Peace);
            if (f == fps * 18) {
                a.speed(1);
                if (close) {
                    a.focus(w.towns[0].pos, 32);
                    a.zoom = a.target;
                }
            }
            if (f == fps * 23) {
                a.clean = false;
                a.desk = 2;
                a.setPage(Council);
            }
            if (close)
                a.clean = f < fps * 15;
        }
        if (stress && f == fps * 6)
            a.target = 14;
        if (mode == "city-life" && f % 288 == 0 && !w.towns.empty() && !w.towns[0].houses.empty()) {
            auto &t = w.towns[0];
            a.focus(t.houses[(f / 288 * 5) % t.houses.size()].pos, 33 + f / 288 % 2 * 10);
        }
        if (mode == "character-animation" && !f) {
            for (auto &p : w.people)
                if (!p.town && p.job == Farmer) {
                    a.selected = p.id;
                    a.following = true;
                    break;
                }
        }
        a.step(1. / fps);
        auto pic = a.grab().toImage().convertToFormat(QImage::Format_RGB32);
        out.write((const char *)pic.constBits(), pic.sizeInBytes());
    }
    std::cerr << mode.toStdString() << " pop " << w.people.size() << " day " << w.day << " valid "
              << w.valid() << std::endl;
    return w.valid() ? 0 : 3;
}
