#include "game.h"
#include <QtTest/QTest>
#include <iostream>

// Replay an unmodified simulation at the same seed. The first pass finds the
// dates of real events. The second runs the game and captures the widget.
static World kingdoms(int n, int seed) {
    World w;
    Config cfg;
    cfg.seed = seed;
    cfg.size = 128;
    cfg.preset = 10;
    w.generate(cfg);
    for (int i = 0; i < n; i++)
        w.found(w.at(25 + 24 * (i % 4), 42 + 24 * (i / 4)), i % 4, i % 3 == 0 ? 44 : 22);
    for (int j = 0; j < 6; j++)
        w.tick();
    return w;
}
int warSession(Game &a, QString dir) {
    QDir().mkpath(dir + "/saves");
    a.opt = SettingsData{};
    a.resize(1920, 1080);
    a.show();
    QApplication::processEvents();
    auto paint = [&] {
        a.repaint();
        QApplication::processEvents();
    };
    auto shot = [&](QString label) {
        paint();
        if (!a.grab().save(dir + "/" + label + ".png"))
            exit(11);
    };
    auto save = [&](QString label) {
        auto file = dir + "/saves/" + label + ".cbox";
        World copy;
        if (!a.w.save(file) || !copy.load(file) || copy.pack() != a.w.pack() || !copy.consistent())
            exit(12);
        std::cout << label.toStdString() << " day " << a.w.day << " wars " << a.w.wars.size() << std::endl;
    };
    auto click = [&](QString label) {
        paint();
        for (auto &r : a.regions)
            if (r.tip == label) {
                auto pt = r.r.center();
                QTest::mouseClick(&a, Qt::LeftButton, {},
                                  QPoint(qRound(pt.x() * a.ui), qRound(pt.y() * a.ui)));
                paint();
                return;
            }
        std::cerr << "missing " << label.toStdString() << std::endl;
        exit(13);
    };
    a.start(kingdoms(2, 17));
    save("01-two");
    auto history = kingdoms(5, 11);
    for (int i = 0; i < Year * 100; i++)
        history.tick();
    int war = -1, life = -1, partial = -1, independent = -1;
    for (auto &m : history.changes) {
        if (m.cause == Extinction && m.war >= 0 && war < 0) {
            war = m.war;
            life = m.from;
        }
        if (m.cause == Rebellion && independent < 0)
            independent = m.day;
    }
    for (int i = 0; i < int(history.wars.size()); i++)
        if (history.wars[i].province >= 0 &&
            std::none_of(history.changes.begin(), history.changes.end(),
                         [i](auto &m) { return m.war == i && m.cause == Extinction; })) {
            partial = history.wars[i].end;
            break;
        }
    if (war < 0 || partial < 0 || independent < 0)
        return 14;
    auto &c = history.wars[war];
    std::cout << "Replay " << war + 1 << " start " << c.start << " end " << c.end << " lost id " << life
              << std::endl;
    a.start(kingdoms(5, 11));
    a.speed(0);
    auto map = [&] {
        a.setPage(Play);
        a.choose(Look);
        a.watchWar = -1;
        a.layer = 1;
        auto p = a.w.towns[c.a].pos, q = a.w.towns[c.b].pos;
        a.cx = max(52., (p % a.w.n + q % a.w.n) * .5 + .5);
        a.cy = (p / a.w.n + q / a.w.n) * .5 + 5;
        a.target = a.zoom = min(11., 480. / max(1, a.w.dist(p, q)));
        a.refresh();
    };
    bool dispute = false;
    while (a.w.day <= max({c.end + 18, partial, independent})) {
        int day = a.w.day;
        if (day == c.start - 1) {
            map();
            shot("01-before");
            save("06-before");
        }
        if (day == c.start + 30) {
            a.observe(war);
            a.zoom = a.target = 46;
            shot("02-active");
        }
        if (day >= c.start && day < c.end && a.w.treaties[war].claim >= 0 && !dispute) {
            map();
            shot("03-disputed");
            save("07-active");
            dispute = true;
        }
        if (day == c.end) {
            if (a.w.lives[life].end != day || a.w.wars[war].province != c.province)
                return 15;
            map();
            shot("04-after");
            save("03-absorption");
            a.selected = c.province;
            a.inspect = City;
            shot("05-owner");
            a.choose(Look);
            a.watchWar = war;
            shot("06-end");
            QTest::keyClick(&a, Qt::Key_F4);
            click("Войны");
            shot("07-wars");
            a.openTreaty(war);
            shot("08-treaty");
            click("До и после");
            shot("15-comparison");
            click("Вернуться к договору");
            click("Границы");
            shot("09-log");
            click("Державы");
            shot("10-realms");
            a.openLife(life);
            shot("11-archive");
            map();
        }
        if (day == partial) {
            save("02-partial");
        }
        if (day == independent) {
            save("04-independence");
        }
        if (day == c.end + 18) {
            save("05-treaty");
        }
        a.w.tick();
    }
    if (!dispute)
        return 16;
    World z;
    if (!z.load(dir + "/saves/03-absorption.cbox"))
        return 17;
    a.start(std::move(z));
    a.speed(0);
    map();
    shot("12-reload");
    a.resize(1280, 720);
    a.openTreaty(war);
    shot("13-detail720");
    a.resize(3440, 1440);
    map();
    shot("14-atlas");
    std::cout << "PASS war session " << QGuiApplication::platformName().toStdString() << std::endl;
    return 0;
}
