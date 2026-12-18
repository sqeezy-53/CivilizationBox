#include "game.h"
#include <QtTest/QTest>
#include <iostream>
int diagnostics(Game &a, QString dir) {
    QDir().mkpath(dir);
    a.resize(1280, 720);
    a.show();
    a.opt = SettingsData{};
    a.prefs.setValue("latest", 99);
    auto paint = [&] {
        a.repaint();
        QApplication::processEvents();
    };
    auto shot = [&](QString name) {
        paint();
        if (!a.grab().save(dir + "/" + name + ".png"))
            exit(3);
    };
    auto click = [&](double x, double y) {
        paint();
        QTest::mouseClick(&a, Qt::LeftButton, {}, QPoint(qRound(x * a.ui), qRound(y * a.ui)));
        paint();
    };
    auto check = [](bool pass, const char *s) {
        std::cout << (pass ? "PASS " : "FAIL ") << s << std::endl;
        if (!pass)
            exit(4);
    };
    if (qEnvironmentVariableIsSet("CBOX_ROAD_CHECK")) {
        Config cfg;
        cfg.size = 128;
        cfg.preset = 10;
        World world;
        world.generate(cfg);
        world.beasts.clear();
        for (int p = 0; p < 128 * 128; p++) {
            auto &t = world.map[p];
            t = Tile{};
            t.g = p % 128 >= 60 && p % 128 < 65 ? River : Plain;
            t.h = 50;
            t.f = 85;
            t.m = 52;
            t.t = 55;
        }
        world.found(world.at(54, 64), 0, 40);
        world.found(world.at(70, 64), 1, 40);
        for (auto &t : world.towns) {
            t.tech = (1 << Masonry) | (1 << Engineering);
            t.stock[Wood] = 150;
            t.stock[Stone] = 150;
            t.stock[Food] = 500;
            t.labor = 90;
        }
        a.start(std::move(world));
        a.rate = 0;
        paint();
        a.focus(a.w.at(62, 64), 44);
        a.zoom = a.target;
        QTest::keyClick(&a, Qt::Key_B);
        a.mouse = {a.sw / 2, a.sh / 2};
        shot("proposal");
        click(a.sw / 2, a.sh / 2);
        check(a.w.spans.size() == 1, "bridge tool");
        for (int i = 0; i < 60 && a.w.spans.front().stage < 3; ++i)
            a.w.tick();
        check(a.w.spans.front().stage == 3, "bridge built");
        a.inspect = Nothing;
        a.toast.clear();
        shot("bridge");
        for (int r : {8, 1, 2, 3, 4, 5, 6, 7, 0}) {
            a.speed(r);
            int start = a.w.day;
            a.acc = 0;
            for (int j = 0; j < 100; ++j)
                a.step(.05);
            check(a.w.day - start == int(speeds[r] * 4), "calendar speed");
        }
        if (!qEnvironmentVariableIsSet("CBOX_RATE_CHECK"))
            return 0;
        a.resize(3440, 1440);
        cfg.size = 512;
        World load;
        load.generate(cfg);
        load.cap = 25000;
        load.rules[Ageing] = load.rules[Hunger] = load.rules[Birth] = false;
        for (int y = 26; y < 500 && load.people.size() < 25000; y += 42)
            for (int x = 26; x < 500 && load.people.size() < 25000; x += 42)
                load.found(load.at(x, y), (x + y) % 4, min(200, 25000 - int(load.people.size())));
        for (int j = 0; j < 20; ++j)
            load.tick();
        a.start(std::move(load));
        a.focus(a.w.at(236, 236), 11);
        a.zoom = a.target;
        paint();
        QTest::keyClick(&a, Qt::Key_F3);
        check(a.monitor && a.w.people.size() == 25000, "F3 load");
        std::cout << "viewport " << a.width() << "x" << a.height() << std::endl;
        for (int r : {4, 5, 6, 7}) {
            a.focus(a.w.at(236,236),11);
            a.speed(r);
            a.acc = 0;
            int day = a.w.day, frames = a.paints;
            QElapsedTimer elapsed;
            elapsed.start();
            double prev = 0, x = a.cx;
            a.held.insert(Qt::Key_Right);
            while (a.w.day-day < int(speeds[r]*ticksPerSecond*2) && elapsed.elapsed()<3000) {
                double now = elapsed.nsecsElapsed() * 1.e-9;
                a.step(min(.12, now - prev));
                prev = now;
                paint();
                if (elapsed.elapsed() < int(prev * 1000) + 16)
                    QTest::qWait(1);
            }
            a.held.clear();
            double seconds = elapsed.nsecsElapsed() * 1.e-9;
            std::cout << speeds[r] << "x measured " << (a.w.day - day) / seconds / ticksPerSecond
                      << "x paints/s " << (a.paints - frames) / seconds << std::endl;
            check(a.cx > x && a.w.day > day && a.paints > frames, "camera and clock");
        }
        shot("F3");
        return 0;
    }
    if (qEnvironmentVariableIsSet("CBOX_SEA_CHECK")) {
        if (QGuiApplication::platformName() != "offscreen" &&
            !QCoreApplication::arguments().contains("--no-audio"))
            a.audio.init();
        World sea;
        sea.scenario(2);
        a.start(std::move(sea));
        a.clean = true;
        a.opt.names = false;
        int kinds = 0, crops = 0, goods = 0, swim = 0, passengers = 0, landed = 0, kids = 0;
        bool saved = false, night = false;
        QSet<int> playing, chats, asleep;
        auto view = [&](int p, QString name) {
            a.focus(p, 42);
            a.zoom = a.target;
            a.acc = .6;
            shot(name);
            for (int j = 0; j < 6; j++) {
                a.rate = 0;
                a.step(.016);
                QTest::qWait(16);
            }
            a.acc = 0;
        };
        for (int i = 0; i < 240; i++) {
            int old = a.w.towns.size();
            a.w.tick();
            for (auto &v : a.w.fleet)
                if (!v.crew.empty() && v.step > 1) {
                    if (!(kinds & (1 << v.kind)))
                        view(v.route[v.step], "ship-" + a.num(v.kind));
                    kinds |= 1 << v.kind;
                    if (!saved && v.kind == Ferry) {
                        World copy;
                        auto bytes = a.w.pack();
                        saved = copy.unpack(bytes) && copy.pack() == bytes;
                        if (saved)
                            a.w = std::move(copy);
                        break;
                    }
                }
            for (auto &t : a.w.fields)
                crops |= 1 << t.stage;
            for (auto &p : a.w.people) {
                if (p.moved == a.w.day && p.town >= 0) {
                    if (p.town >= old)
                        landed++;
                    else
                        passengers++;
                }
                if (p.job == Child && p.act == Playing && p.pos != p.prev) {
                    kids++;
                    playing.insert(p.id);
                }
                if (p.job == Child && p.act == Talking && p.goal >= 0 && a.w.dist(p.pos, p.goal) == 1)
                    chats.insert(p.id);
                if (p.job == Child && p.inside && p.act == Resting && a.w.night())
                    asleep.insert(p.id);
                if (p.act == Playing && a.w.map[p.pos].water() && !a.w.map[p.pos].road && !swim++)
                    view(p.pos, "swimming");
            }
            if (!night && a.w.day % Year == 24 && !a.w.lamps.empty()) {
                view(a.w.lamps.front().pos, "street");
                night = true;
            }
        }
        for (auto &l : a.w.links)
            if (l.sea)
                goods += l.moved;
        std::cout << "fleet " << kinds << " crops " << crops << " goods " << goods << " passenger arrivals "
                  << passengers << " new town arrivals " << landed << " swim " << swim << " child moves "
                  << kids << " unique " << playing.size() << " talking " << chats.size() << " sleeping "
                  << asleep.size() << " audio " << a.audio.phase << std::endl;
        check(saved && kinds == 15 && crops == 15 && goods > 0 && passengers > 0 && landed > 0 && swim > 0 &&
                  kids > 0 && !chats.empty() && !asleep.isEmpty() && !playing.intersect(asleep).isEmpty(),
              "archipelago");
        return 0;
    }
    if (qEnvironmentVariableIsSet("CBOX_SKY_CHECK")) {
        a.clean = true;
        if (!QCoreApplication::arguments().contains("--no-audio"))
            a.audio.init();
        for (int mode : {0, 4}) {
            World demo;
            demo.scenario(mode);
            while (demo.day < (mode ? 5 * Year : 0) || demo.day % Year != 24)
                demo.tick();
            a.start(std::move(demo));
            a.rate = 0;
            a.clean = true;
            a.focus(a.w.towns.front().pos, 32);
            a.zoom = a.target;
            a.w.weather = Fair;
            shot(mode ? "city" : "village");
        }
        for (int kind : {Downpour, Thunderstorm, Snowstorm}) {
            if (kind == Snowstorm)
                for (auto &u : a.w.map)
                    u.t = 8;
            a.w.setSky(kind, 10);
            for (int i = 0; i < 3; i++) {
                a.w.day++;
                a.w.forecast();
            }
            for (int i = 0; i < 24; i++) {
                a.motionTime += .02;
                a.step(.02);
                QTest::qWait(16);
            }
            shot(kind == Snowstorm ? "snow" : kind == Thunderstorm ? "storm" : "rain");
        }
        std::cout << "Audio device " << bool(a.audio.io) << " samples " << a.audio.phase << std::endl;
        return 0;
    }
    auto item = [&](QString s) {
        paint();
        for (auto &r : a.regions)
            if (r.tip == s) {
                auto p = r.r.center();
                click(p.x(), p.y());
                return;
            }
        std::cerr << "missing button " << s.toStdString() << std::endl;
        exit(5);
    };
    a.art.logo.scaled(256, 256).save(dir + "/icon.png");
    shot("menu");
    a.setPage(Create);
    shot("create");
    item("Создать мир");
    check(a.page == Play && a.w.n == 256, "create from preview");
    shot("world");
    item("Земля");
    auto brush = [&](int i) {
        paint();
        for (auto &r : a.regions)
            if (r.tool == i) {
                auto pt = r.r.center();
                click(pt.x(), pt.y());
                return;
            }
        exit(6);
    };
    shot("dock720");
    brush(Land);
    click(a.sw / 2, a.sh / 2);
    int p = a.w.at(128, 128);
    check(a.w.map[p].g == Plain, "paint land");
    brush(Water);
    click(a.sw / 2, a.sh / 2);
    check(a.w.map[p].water(), "paint water");
    QTest::keyClick(&a, Qt::Key_Z, Qt::ControlModifier);
    check(a.w.map[p].g == Plain, "undo");
    QTest::keyClick(&a, Qt::Key_Y, Qt::ControlModifier);
    check(a.w.map[p].water(), "redo");
    QTest::keyClick(&a, Qt::Key_Z, Qt::ControlModifier);
    item("Народы");
    brush(People);
    for (int i = 0; i < 3; i++)
        click(a.sw / 2, a.sh / 2);
    check(a.w.people.size() == 15 && a.rate == 0, "place while paused");
    World reference = a.w;
    for (int tick = 0; tick < Year; tick++)
        reference.tick();
    QTest::keyClick(&a, Qt::Key_Space);
    for (int i = 0; i < 600; i++)
        a.step(.1);
    check(a.w.day == Year, "one year in 60 seconds at 1x");
    check(a.w.pack() == reference.pack(), "calendar, residents and stocks match 48 direct ticks");
    check(!a.w.towns.empty() && !a.w.towns[0].houses.empty() && a.w.towns[0].state,
          "run time, build, govern");
    QTest::keyClick(&a, Qt::Key_S, Qt::ControlModifier);
    auto b = a.w.pack();
    const auto villageSave = b;
    a.w.tick();
    a.load(1);
    check(a.w.pack() == b, "manual save and reload");
    a.setPage(Menu);
    paint();
    QTest::keyClick(&a, Qt::Key_Escape);
    paint();
    check(a.page == Play && a.back == Play && a.w.pack() == b, "resume from title");
    auto before = a.zoom;
    QPointF cursor(a.width() * .6, a.height() * .48);
    auto oldCell = a.under(cursor / a.ui);
    QWheelEvent wheel(cursor, cursor, QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false);
    QApplication::sendEvent(&a, &wheel);
    a.step(.08);
    check(a.zoom > before && a.under(cursor / a.ui) == oldCell, "cursor anchored zoom");
    a.setPage(Scenarios);
    a.scenario = 4;
    shot("scenarios");
    item("Начать");
    a.resize(1920, 1080);
    a.zoom = a.target = 24;
    paint();
    shot("town");
    World saved = a.w;
    for (int i = 0; i < 4; i++)
        a.w.tick();
    a.refresh();
    shot("night");
    a.start(std::move(saved));
    a.zoom = a.target = 24;

    item("Осмотр");
    int visibleId = 0;
    QPointF at;
    for (auto &hit : a.actorHits) {
        auto center = hit.feet - QPointF(0, hit.width * .43);
        if (QRectF(a.sw / 2 - 160, a.sh / 2 - 140, 320, 280).contains(center) && !a.covered(center)) {
            a.mouse = center;
            if (a.hoverCitizen() == hit.id) {
                at = center;
                visibleId = hit.id;
                break;
            }
        }
    }
    check(visibleId > 0, "visible resident under cursor");
    click(at.x(), at.y());
    check(a.inspect == Citizen && a.selected == visibleId, "inspect visible sprite by clicking");
    shot("person");

    a.zoom = a.target = 42;
    shot("street-clean");
    a.zoom = a.target = 24;
    item("Семья");
    check(a.dossier == 1, "family tab");
    shot("family");
    item("Жизнь");
    check(a.dossier == 2, "life tab");
    item("Житель");
    item("Вселиться  ·  WASD + E");
    check(a.w.controlled == a.selected, "possession");
    auto *controlled = a.w.person(a.selected);
    int origin = controlled->pos;
    a.speed(0);
    for (int f = 0; f < 45; f++)
        a.step(1. / 60);
    paint();
    for (int dx = -5; dx <= 5 && a.route.empty(); dx++)
        for (int dy = -4; dy <= 4 && a.route.empty(); dy++) {
            int dest = a.w.offset(origin, dx, dy);
            if (abs(dx) + abs(dy) < 5 || dest < 0 || !a.w.map[dest].land() || a.w.map[dest].road == 3)
                continue;
            auto point = a.screen(dest);
            if (!a.covered(point))
                click(point.x(), point.y());
        }
    check(!a.route.empty(), "pedestrian path planned");
    int end = a.route.front();
    a.toast.clear();
    a.step(.05);
    shot("walking");
    for (int i = 0; i < 150 && !a.route.empty(); i++)
        a.step(.12);
    check(a.w.person(a.selected)->pos == end && end != origin, "reach destination on pause");
    check(a.w.person(a.selected)->prev == end, "manual step stays put on release");
    QTest::keyClick(&a, Qt::Key_2);
    check(a.rate == 2, "speed shortcut");
    QTest::keyClick(&a, Qt::Key_Escape);
    check(!a.w.controlled, "release possession");
    QTest::keyClick(&a, Qt::Key_Tab);
    check(a.compact, "hide toolbar");
    QTest::keyClick(&a, Qt::Key_Tab);
    check(!a.compact, "restore toolbar");
    a.choose(Water);
    QTest::keyClick(&a, Qt::Key_Q);
    check(a.tool == Look, "return to inspect shortcut");
    a.choose(Look);
    a.selected = 0;
    a.focus(a.w.towns[0].pos, 24);
    a.zoom = a.target;
    a.inspect = City;
    shot("city");
    item("Склад");
    check(a.dossier == 1, "city inventory tab");
    item("Развитие");
    check(a.dossier == 2, "city technology tab");
    item("Город");
    for (int j = 0; j < Year * 18; j++)
        a.w.tick();
    a.refresh();
    a.setPage(Stats);
    shot("stats");
    a.stat = 2;
    shot("peoples");
    a.stat = 10;
    shot("ecology");
    a.stat = 0;
    a.setPage(Journal);
    shot("journal");
    a.setPage(Saves);
    shot("saves");
    a.setPage(RulesPage);
    shot("rules");
    a.setPage(Settings);
    shot("settings");
    a.setPage(Play);
    a.choose(Look);
    a.tab = 0;
    a.resize(2560, 1440);
    a.cx = a.cy = 128;
    a.zoom = a.target = 5;
    shot("wide");
    a.layer = 1;
    a.refresh();
    shot("borders");
    check(!a.borders.isNull(), "political map");
    a.layer = 0;
    a.refresh();
    for (int lang = 0; lang < 2; lang++) {
        a.opt.en = lang;
        bool ok = true;
        for (int j = 0; j < Grounds; j++)
            ok &= !a.biome(j).isEmpty();
        for (int j = 0; j < Resources; j++)
            ok &= !a.resource(j).isEmpty();
        for (int j = 0; j < Buildings; j++)
            ok &= !a.building(j).isEmpty();
        for (int j = 0; j < 17; j++)
            ok &= !a.metric(j).isEmpty();
        for (int j = 0; j <= Child; j++)
            ok &= !a.job(j).isEmpty();
        for (int j = 0; j < EventCount; j++)
            ok &= !a.eventText({0, j, -1, -1, 0}).isEmpty();
        check(ok, lang ? "English labels" : "Russian labels");
    }
    a.opt.en = false;
    a.resize(3440, 1440);
    a.zoom = a.target = 13;
    a.tab = 2;
    shot("ultrawide");
    a.tab = 8;
    a.search = "Город";
    a.findObjects();
    check(!a.matches.empty(), "world search");
    shot("search");
    a.tab = 2;
    a.search.clear();
    a.opt.en = true;
    a.setPage(Menu);
    shot("english");
    a.opt.en = false;
    a.setPage(Play);
    a.resize(1920, 1080);
    a.focus(a.w.towns[0].pos);
    paint();
    for (double z : {5., 18.}) {
        a.zoom = a.target = z;
        QElapsedTimer tm;
        tm.start();
        int frames = 90;
        for (int j = 0; j < frames; j++) {
            a.step(.016);
            a.repaint();
        }
        std::cout << "offscreen paint + tick 1920x1080 zoom " << z << " frames " << frames << " ms "
                  << tm.elapsed() << " pop " << a.w.people.size() << std::endl;
    }
    a.setPage(Play);
    a.cfg.size = 512;
    a.testing = false;
    a.begin(-1);
    a.testing = true;
    QElapsedTimer timeout;
    timeout.start();
    while (a.pending.valid() && timeout.elapsed() < 15000) {
        a.step(.01);
        QTest::qWait(2);
    }
    check(!a.pending.valid() && a.w.n == 512 && a.rate == 0, "asynchronous generation");
    a.opt.en = true;
    a.preferences(true);
    a.opt.en = false;
    a.preferences(false);
    check(a.opt.en, "settings persisted");
    a.clock += 122;
    a.step(.01);
    World restored;
    check(restored.load(a.path(0)) && restored.pack() == a.w.pack(), "automatic save");
    a.layer = 0;
    a.inspect = Nothing;
    a.tab = 0;
    paint();
    a.choose(Water);
    auto original = a.w.map;
    click(a.sw * .5, a.sh - 124);
    check(a.w.map == original, "UI swallows world clicks");
    a.choose(Land);
    a.apply(0);
    a.finishStroke();
    a.choose(Copy);
    a.apply(0);
    a.choose(Paste);
    a.apply(a.w.n * a.w.n - 1);
    a.finishStroke();
    check(a.w.map.back().g == Plain && a.w.valid(), "edge-safe copy and paste");
    a.opt.en = false;
    a.resize(1920, 1080);
    World kingdoms;
    Config conf;
    conf.preset = 10;
    conf.size = 128;
    kingdoms.generate(conf);
    a.start(std::move(kingdoms));
    a.radius = 2;
    for (int i = 0; i < 4; i++) {
        a.choose(People + i);
        for (int j = 0; j < 4; j++)
            a.apply(a.w.at(39 + 45 * (i % 2), 43 + 40 * (i / 2)));
        a.finishStroke();
    }
    a.choose(Look);
    for (int i = 0; i < 96; i++)
        a.w.tick();
    check(a.w.towns.size() == 4 && a.w.sovereign(0) && a.w.sovereign(3), "four player camps become kingdoms");
    a.focus(a.w.towns[0].pos, 29);
    a.zoom = a.target;
    a.refresh();
    shot("village");
    auto &village = a.w.towns[0];
    int address = -1;
    for (int j = 0; j < int(village.houses.size()); j++)
        if (village.houses[j].capacity() && village.residents[j]) {
            address = j;
            break;
        }
    check(address >= 0, "inhabited house in player village");
    a.selected = 0;
    a.inspect = BuildingInfo;
    a.sub = address;
    shot("residence");
    a.choose(Look);

    QTest::keyClick(&a, Qt::Key_F4);
    item("Объявить войну");
    check(a.w.status(0, 1) == AtWar, "declare through council");
    item("Карта отношений");
    a.cx = a.cy = 64;
    a.zoom = a.target = 8;
    for (int j = 0; j < 30; j++)
        a.w.tick();
    check(a.w.wars.back().expense > 0, "supply losses on map");
    a.speed(7);
    a.save(2);
    auto conflict = a.w.pack();
    a.load(2);
    check(a.w.pack() == conflict, "save at 50x and resume");
    QTest::keyClick(&a, Qt::Key_F4);
    item("Заключить мир");
    check(a.w.status(0, 1) == Truce, "sign peace through council");
    item("Войны");
    shot("archive");
    item("Время");
    item("1");
    int now = a.w.day;
    for (int j = 0; j < 500 && a.skipEnd; j++)
        a.step(.016);
    check(a.w.day == now + Year && !a.skipEnd, "exact year skip");
    QTest::keyClick(&a, Qt::Key_F4);
    item("100");
    QTest::keyClick(&a, Qt::Key_Escape);
    check(!a.skipEnd, "cancel skip");
    World demo;
    demo.scenario(7);
    a.start(std::move(demo));
    a.w.command(4, 5, Tense);
    a.toast.clear();
    a.setPage(Council);
    shot("council");
    item("Матрица");
    shot("matrix");
    item("Войны");
    shot("wars");
    item("Отношения");
    item("Карта отношений");
    a.cx = a.cy = 128;
    a.zoom = a.target = 3.5;
    shot("diplomacy");
    check(!a.w.wars.empty(), "kingdoms demo war");
    auto &war = a.w.wars.front();
    p = a.w.towns[war.a].pos;
    int q = a.w.towns[war.b].pos;
    a.cx = (p % 256 + q % 256) * .5;
    a.cy = (p / 256 + q / 256) * .5;
    a.zoom = a.target = min(10., 560. / max(1, a.w.dist(p, q)));
    shot("assembly");
    for (int j = 0; j < 25; j++) {
        a.w.tick();
        if (j == 11)
            shot("march");
    }
    a.layer = 13;
    a.refresh();
    shot("conflict");
    a.observe(0);
    a.zoom = a.target = 46;
    shot("watch");
    item("Следить · " + a.w.title(a.w.wars[0].a));
    check(a.viewMode == 3, "follow first army");
    shot("army");
    a.viewMode = 0;
    for (int k = 0; k < 8; k++) {
        a.w.tick();
        if (k % 2 == 1)
            shot("battle-" + a.num(k));
    }
    check(a.w.wars.front().end < 0, "armies still in conflict");

    a.w.finish(a.w.wars.front(), false);
    a.viewMode = 4;
    for (int k = 0; k < 8; k++) {
        a.w.tick();
        a.camera(.2);
    }
    shot("return");
    for (int k = 0; k < 9; k++) {
        a.w.tick();
        a.camera(.2);
    }
    check(a.w.returning.empty(), "return finished on map");
    shot("peace");
    a.watchWar = -1;
    a.focus(a.w.towns[0].pos, 26);
    a.zoom = a.target;
    a.selected = 0;
    a.inspect = Realm;
    shot("realm");
    QTimer answer;
    QObject::connect(&answer, &QTimer::timeout, &a, [] {
        if (auto *dialog = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
            dialog->setTextValue("Лазурь");
            dialog->accept();
        }
    });
    answer.start(15);
    item("Переименовать державу");
    answer.stop();
    World renamed;
    check(renamed.unpack(a.w.pack()) && renamed.title(0) == "Лазурь", "rename realm in inspector and reload");
    a.choose(Look);
    a.tab = 8;
    a.search = "Лазурь";
    a.findObjects();
    item("Держава  ·  Лазурь");
    check(a.inspect == Realm && a.selected == 0, "open realm from results");
    for (auto &resident : a.w.people)
        if (resident.home >= 0 && resident.workplace >= 0) {
            int city = resident.town;
            for (int k : {0, 1}) {
                a.selected = resident.id;
                a.inspect = Citizen;
                a.dossier = 0;
                a.scroll = 0;
                int index = k ? resident.workplace : resident.home;
                item(QString(k ? "Работа" : "Дом") + "   ·   " +
                     a.building(a.w.towns[city].houses[index].kind) + "   #" + a.num(index + 1) + "   ›");
                check(a.inspect == BuildingInfo && a.sub == index && a.selected == city,
                      k ? "find workplace" : "find home");
            }
            break;
        }
    a.choose(Look);
    World sea;
    sea.scenario(9);
    a.start(std::move(sea));
    a.layer = 10;
    a.refresh();
    a.zoom = a.target = 3.6;
    a.cx = a.cy = 128;
    shot("shipping");
    a.layer = 0;
    a.refresh();
    for (int type : {int(Forest), int(Peak), int(Sand)}) {
        int best = -1, score = -1;
        for (int p = 0; p < int(a.w.map.size()); p++)
            if (a.w.map[p].g == type) {
                int count = 0;
                for (int j = -6; j <= 6; j++)
                    for (int k = -6; k <= 6; k++) {
                        int b = a.w.offset(p, j, k);
                        if (b >= 0 && a.w.map[b].g == type)
                            count++;
                    }
                if (count > score) {
                    best = p;
                    score = count;
                }
            }
        if (best >= 0) {
            a.focus(best, 17);
            a.zoom = a.target;
            shot(type == Forest ? "forest" : type == Peak ? "mountains" : "coast");
        }
    }
    World sandbox;
    sandbox.generate(conf);
    a.start(std::move(sandbox));
    a.zoom = a.target = 30;
    a.radius = 3;
    a.tab = 9;
    int site = a.w.at(64, 64);
    auto power = [&](int i) {
        if (timed(i)) {
            a.w.clearHazards(site, 4);
            a.pulse = -1;
        }
        if (timed(i)) {
            brush(i);
            check(a.tool == i, "select disaster via dock");
            for (auto &region : a.regions)
                if (region.tool == i) {
                    a.mouse = region.r.center();
                    break;
                }
            a.hoverStart = a.clock - 1;
            shot("tip-" + a.num(i));
            a.mouse = a.screen(site);
            shot("preview-" + a.num(i));
        } else
            a.choose(i);
        a.apply(site);
        if (timed(i)) {
            check(!a.w.hazards.empty() && a.w.hazards.back().kind == i, "event scheduled");
            shot("start-" + a.num(i));
            World savedEvent;
            check(savedEvent.unpack(a.w.pack()) && savedEvent.hazards.back().kind == i,
                  "recover active event");
            for (int t = 0; t < 70; t++)
                savedEvent.tick();
            check(savedEvent.hazards.empty() && savedEvent.valid(), "effect completes after load");
            for (int t = 0; t < 7; t++)
                a.w.tick();
            a.refresh();
            shot("active-" + a.num(i));
        }

        a.finishStroke();
        a.refresh();
    };
    power(Pop);
    check(a.w.map[site].g == Hill && !a.w.map[site].plant, "blast crater");
    power(Wildfire);
    power(Quake);
    check(a.w.map[site].g == Hill, "quake ridge");
    power(Whiteout);
    check(a.w.map[site].g == Snow, "blizzard cold");
    power(Cleanse);
    check(a.w.map[site].g == Plain && a.w.hazards.empty(), "restore event");
    power(Deluge);
    check(a.w.map[site].water(), "flood centre");
    for (int t = 0; t < 30; t++)
        a.w.tick();
    check(!a.w.map[site].water(), "water recedes");
    power(Deluge);
    power(Island);
    check(a.w.map[site].land(), "island emerges");
    power(Caldera);
    check(a.w.map[site].g == Lava, "volcano centre");
    power(Meteor);
    check(a.w.map[site].ore == Gems && a.w.map[site].qty == 9, "meteor deposit");
    a.clock += .33;
    shot("meteor");
    power(Drought);
    check(a.w.map[site].m == 0, "dry soil");
    power(WildBloom);
    check(a.w.map[site].f == 100 && a.w.map[site].plant == 8, "bloom");
    power(Prism);
    check(a.w.map[site].g == Crystal && a.w.map[site].plant == 9 && a.w.map[site].ore == Gems &&
              a.w.map[site].qty >= 6,
          "crystal grove with ore");
    World copy;
    check(copy.unpack(a.w.pack()) && copy.map == a.w.map && copy.log.back().arg == Prism,
          "powers round trip");
    a.opt.en = true;
    a.tab = 5;
    shot("magic-en");
    for (int k = 0; k < 11; k++)
        check(a.art.animals[k][0] != a.art.animals[k][0].flipped(Qt::Horizontal), "directional fauna art");
    a.opt = SettingsData{};
    auto prior = a.grab().toImage();
    QTest::keyClick(&a, Qt::Key_F7);
    check(a.grab().toImage() == prior, "no F7 activity overlay");
    World cityDemo;
    cityDemo.scenario(4);
    for (int k = 0; k < 110; k++)
        cityDemo.tick();
    for (int kind : {Pop, Meteor, Caldera, Deluge, Quake, Drought, Wildfire, Whiteout}) {
        World example;
        if (kind == Pop)
            check(example.unpack(villageSave), "reload player-built village");
        else
            example = cityDemo;
        a.start(std::move(example));
        a.rate = 0;
        auto &home = a.w.towns.front();
        int center = home.pos;
        if (kind == Caldera)
            center = a.w.offset(center, 3, 0);
        if (kind == Wildfire)
            center = home.houses.front().pos;
        a.focus(center, kind == Pop ? 36 : 24);
        a.zoom = a.target;
        a.radius = kind == Pop ? 6 : 9;
        a.tab = 9;
        brush(kind);
        check(a.tool == kind, "dock selects populated scenario tool");
        int residents = home.count, buildings = home.houses.size();
        if (kind == Pop || kind == Meteor)
            shot("before-" + a.num(kind));
        click(a.sw / 2, a.sh / 2);
        check(!a.w.hazards.empty() && a.w.hazards.back().pos == center, "click lands at preview centre");
        if (kind == Meteor)
            check(home.count == residents && int(home.houses.size()) == buildings, "meteor delay");
        int steps = kind == Pop ? 0 : kind == Caldera ? 18 : kind == Drought ? 25 : kind == Wildfire ? 5 : 7;
        for (int k = 0; k < steps; k++)
            a.w.tick();
        a.refresh();
        if (kind == Pop)
            a.clock += .33;
        else
            a.toast.clear();
        a.mouse = QPointF(0, 0);
        int deaths = 0, broken = 0, food = 0;
        for (auto &e : a.w.log)
            if (e.pos == center && (e.arg & 15) == kind - Meteor) {
                if (e.kind == Damage) {
                    deaths += (e.arg >> 4) & 32767;
                    broken += e.arg >> 19;
                }
                if (e.kind == CropLoss)
                    food += e.arg >> 4;
            }
        std::cout << "impact " << kind << " residents " << residents << " -> " << home.count << " buildings "
                  << buildings << " -> " << home.houses.size() << " deaths " << deaths << " destroyed "
                  << broken << " food " << food << std::endl;
        if (kind == Pop || kind == Meteor)
            check(deaths > 0 && broken > 0 && home.count < residents && int(home.houses.size()) < buildings,
                  "population and buildings lost");
        if (kind == Caldera)
            check(broken && deaths && a.w.map[center].g == Lava, "lava destroys neighbourhood");
        if (kind == Deluge)
            check(broken && a.w.map[center].water(), "flood washes away homes");
        if (kind == Quake || kind == Wildfire)
            check(broken, "physical structure destroyed");
        if (kind == Drought || kind == Whiteout)
            check(food > 0, "crop losses logged");
        shot("town-" + a.num(kind));
        if (kind == Pop) {
            a.setPage(Journal);
            shot("losses");
        }
        World reload;
        check(reload.unpack(a.w.pack()) && reload.map == a.w.map &&
                  reload.people.size() == a.w.people.size() &&
                  reload.towns.front().houses.size() == home.houses.size(),
              "damage survives load");
        for (int k = 0; k < 90; k++)
            reload.tick();
        check(reload.valid() && reload.consistent() && reload.hazards.empty(),
              "post disaster simulation stable");
        auto &rebuilt = reload.towns.front();
        std::cout << "after 90 ticks " << kind << " residents " << rebuilt.count << " buildings "
                  << rebuilt.houses.size() << std::endl;
        if (kind == Caldera)
            check(rebuilt.count && reload.map[rebuilt.pos].land(), "plaza relocated off lava");
        if (kind == Pop)
            check(rebuilt.count && rebuilt.houses.size() > home.houses.size(),
                  "village starts rebuilding after blast");
        if (kind == Meteor) {
            check(rebuilt.beds() > home.beds() && rebuilt.count > home.count,
                  "survivors upgrade homes after meteor");
            for (int k = 90; k < 720; k++)
                reload.tick();
            const auto &later = reload.towns.front();
            std::cout << "after 720 ticks " << kind << " residents " << later.count << " buildings "
                      << later.houses.size() << std::endl;
            check(later.houses.size() > home.houses.size() && reload.valid() && reload.consistent(),
                  "new construction after meteor");
        }
    }
    QTest::keyClick(&a, Qt::Key_8);
    check(a.rate == 8 && a.prefs.value("worldRate").toInt() == 8, "quarter speed shortcut and preference");
    a.prefs.sync();
    {
        Game reopened(true);
        check(reopened.rate == 8 && reopened.lastRate == 8, "restore speed in a new game window");
    }
    World probe;
    probe.generate(conf);
    a.start(std::move(probe));
    check(a.rate == 8, "keep selected speed across worlds");
    const int baseDay = a.w.day;
    for (int j = 0; j < 50; j++)
        a.step(.05);
    const double motion = a.motionTime;
    a.speed(0);
    for (int j = 0; j < 100; j++)
        a.step(.05);
    check(a.w.day == baseDay && abs(a.acc - .5) < 1e-6 && a.motionTime == motion,
          "pause preserves partial tick");
    QTest::keyClick(&a, Qt::Key_Space);
    for (int j = 0; j < 50; j++)
        a.step(.05);
    check(a.rate == 8 && a.w.day == baseDay + 1, "resume quarter speed");
    for (int i : {1, 2, 3, 4, 5, 6, 7}) {
        a.speed(i);
        int start = a.w.day;
        for (int j = 0; j < 50; j++)
            a.step(.05);
        check(a.w.day - start == int(2 * speeds[i]), "2.5 seconds at selected speed");
    }
    a.speed(2);
    World grove;
    Config plain;
    plain.size = 128;
    plain.preset = 10;
    grove.generate(plain);
    grove.beasts.clear();
    int oak = grove.at(64, 64);
    grove.map[oak].plant = 4;
    grove.map[oak].age = 60;
    a.start(std::move(grove));
    a.rate = 0;
    a.opt.lights = false;
    a.focus(oak, 40);
    a.zoom = a.target;
    auto crown = [&] { return a.grab(QRect(a.width() / 2 - 46, a.height() / 2 - 80, 92, 104)).toImage(); };
    auto still = crown();
    for (int j = 0; j < 8; j++) {
        a.clock += .42;
        check(still == crown(), "tree pixels stable with effects on");
    }
    a.w.map[oak].plant = 0;
    check(still != crown(), "tree visible inside sampled region");
    a.focus(oak, 56);
    a.zoom = a.target;
    int col = -4;
    for (int ore : {Stone, Clay, Iron, Gold, Gems}) {
        auto &tile = a.w.map[oak + col];
        tile = {Plain, 60, 55, 50, 80};
        tile.ore = ore;
        tile.qty = 100;
        Tile sparse = tile;
        sparse.qty = 6;
        check(a.art.deposit(tile, oak + col) != a.art.deposit(sparse, oak + col),
              "low and rich ore sprites differ");
        a.w.map[oak + col + 2 * a.w.n] = sparse;
        col += 2;
    }
    a.refresh();
    a.choose(Look);
    click(a.sw * .5, a.sh * .5);
    check(a.inspect == Cell && a.selected == oak && a.w.map[oak].ore == Iron, "select iron deposit");
    shot("minerals");
    World daily;
    daily.scenario(4);
    while (daily.day < Year * 8 + 30)
        daily.tick();
    a.resize(1600, 900);
    a.start(std::move(daily));
    a.rate = 2;
    a.opt.names = false;
    a.opt.lights = true;
    a.opt.notify = false;
    a.clean = true;
    a.focus(a.w.towns[0].pos, 38);
    a.zoom = a.target;
    paint();
    int start = a.w.day;
    vector<int> candidates;
    for (auto &person : a.w.people)
        if (!person.town && person.job != Child && !a.w.onDuty(person.id))
            candidates.push_back(person.id);
    check(candidates.size() >= 3, "three subjects available");
    QRandomGenerator draws(1890);
    vector<int> sample;
    for (int i = 0; i < 3; i++) {
        int next = draws.bounded(int(candidates.size()));
        sample.push_back(candidates[next]);
        candidates.erase(candidates.begin() + next);
    }
    QFile diary(dir + "/routine.csv");
    check(diary.open(QFile::WriteOnly | QFile::Text), "open activity trace");
    QTextStream out(&diary);
    out << "tick,id,job,activity,position,home,workplace,destination,inside,energy,hunger,working\n";
    int nightCount = 0, awake = 0, workCount = 0, commuting = 0;
    QSet<int> observed;
    bool realTime = QGuiApplication::platformName() == "wayland";
    QElapsedTimer animation;
    animation.start();
    for (int frame = 1; frame <= Year * 25; frame++) {
        a.step(.05);
        if (realTime) {
            paint();
            int wait = frame * 50 - int(animation.elapsed());
            if (wait > 0)
                QTest::qWait(wait);
        }
        if (frame % 25)
            continue;
        int hour = a.w.day % Year, indoors = 0, workers = 0, going = 0, housed = 0;
        for (int id : sample)
            if (auto *p = a.w.person(id)) {
                out << hour << ',' << p->id << ',' << a.job(p->job) << ',' << p->act << ',' << p->pos << ','
                    << p->home << ',' << p->workplace << ',' << p->goal << ',' << p->inside << ','
                    << p->energy << ',' << p->hunger << ',' << (p->act == Working && p->taskEnd > a.w.day)
                    << '\n';
            }
        for (auto &p : a.w.people) {
            if (p.town < 0 || a.w.onDuty(p.id))
                continue;
            if (p.town == 0) {
                indoors += p.inside;
                going += p.commute > 0;
                housed += p.home >= 0;
            }
            if (p.act != Working || p.taskEnd <= a.w.day || p.goal < 0 || p.prev != p.pos || p.inside)
                continue;
            if (p.town == 0)
                ++workers;
            if (p.job > Doctor || p.job == Scout || observed.contains(p.job))
                continue;
            if (p.job == Logger && !a.w.map[p.goal].tree())
                continue;
            if (p.job == Builder && p.goal != a.w.towns[p.town].site)
                continue;
            if (p.job == Fisher && a.w.map[p.goal].road != 3)
                continue;
            if (p.job == Miner && !a.w.map[p.goal].qty && a.w.map[p.goal].h <= 53)
                continue;
            if (p.job == Scholar || p.job == Doctor || p.job == Trader || p.job == Maker || p.job == Farmer) {
                if (p.workplace < 0 || a.w.towns[p.town].houses[p.workplace].pos != p.goal)
                    continue;
            }
            observed.insert(p.job);
            auto cx = a.cx, cy = a.cy, zoom = a.zoom;
            a.focus(p.pos, 59);
            a.zoom = a.target;
            shot("work-" + a.num(p.job));
            double fraction = a.acc;
            a.acc = .57;
            shot("motion-" + a.num(p.job));
            a.acc = fraction;
            a.cx = cx;
            a.cy = cy;
            a.zoom = a.target = zoom;
        }
        if (hour == 24 || hour == 0 || hour == 38 || hour == 19) {
            std::cout << "1x hour " << hour << " town " << a.w.towns.front().count << " housed " << housed
                      << " inside " << indoors << " returning " << going << " working " << workers
                      << std::endl;
            shot(hour == 0 ? "daylight" : hour == 24 ? "sleep" : hour == 38 ? "morning" : "evening");
        }
        if (hour == 24)
            nightCount = indoors;
        if (!hour)
            awake = housed - indoors;
        workCount += workers;
        commuting += going;
    }
    std::cout << "cycle " << a.w.day - start << " ticks " << animation.elapsed() << " ms, observed jobs "
              << observed.size() << std::endl;
    check(a.w.day == start + Year && awake > 0 && nightCount > 0 && commuting && workCount &&
              observed.size() >= 3,
          "1x sleep, wake, commute and work");
    a.clean = false;
    a.compact = true;
    a.rate = 0;
    for (auto &p : a.w.people)
        if (!p.town && p.inside) {
            a.inspect = Citizen;
            a.dossier = 0;
            a.selected = p.id;
            a.scroll = 0;
            a.focus(p.pos, 42);
            a.zoom = a.target;
            shot("sleep-inspector");
            a.inspect = BuildingInfo;
            a.selected = 0;
            a.sub = p.home;
            shot("house-inspector");
            break;
        }
    return 0;
}

int motion(Game &a, QString dir) {
    QDir().mkpath(dir);
    a.resize(1280, 720);
    a.show();
    a.repaint();
    QApplication::processEvents();
    World initial;
    initial.scenario(4);
    a.start(std::move(initial));
    a.zoom = a.target = 46;
    a.opt.notify = false;
    a.opt.names = false;
    a.compact = true;
    a.mouse = {-500, -500};
    for (int f = 0; f < 180; f++) {
        a.step(1. / 30);
        if (!a.grab().save(dir + QString("/%1.png").arg(f, 3, 10, QChar('0'))))
            return 1;
    }
    int steps = 0, stops = 0, roof = 0, shared = 0, maxStack = 0, road = 0, back = 0;
    int outdoorPeak = 0, terrain = 0;
    QHash<int, int> previous;
    for (int i = 0; i < 120; i++) {
        a.w.tick();
        QHash<int, int> crowd, street;
        for (auto &p : a.w.people) {
            if (!p.inside)
                outdoorPeak = max(outdoorPeak, ++street[p.pos]);
            if (p.pos != p.prev && a.w.map[p.pos].tree())
                ++terrain;
            if (p.pos == p.prev)
                stops++;
            else {
                steps++;
                back += previous.value(p.id, -1) == p.pos;
                roof += a.w.map[p.pos].road == 3;
                road += a.w.map[p.pos].road == 1 || a.w.map[p.pos].road == 2;
            }
            previous[p.id] = p.prev;
            int count = ++crowd[p.pos];
            if (count > 1)
                shared++;
            maxStack = max(maxStack, count);
        }
    }
    std::cout << "steps " << steps << " stops " << stops << " on buildings " << roof << " roads " << road
              << " turnarounds " << back << " shared " << shared << " peak stack " << maxStack
              << " outdoor peak " << outdoorPeak << " tree arrivals " << terrain << std::endl;
    return 0;
}
int profileGame(Game &a) {
    a.resize(3440, 1440);
    a.show();
    a.repaint();
    QApplication::processEvents();
    World world;
    world.scenario(4);
    a.start(std::move(world));
    for (int k : {2, 4, 5, 6, 7}) {
        a.speed(k);
        int startDay = a.w.day;
        QElapsedTimer watch;
        watch.start();
        for (int i = 0; i < 120; i++)
            a.step(1. / 60);
        std::cout << "speed " << speeds[k] << " days " << a.w.day - startDay << " ms " << watch.elapsed()
                  << std::endl;
    }
    for (int l : {0, 1}) {
        a.layer = l;
        a.refresh();
        a.zoom = a.target = l ? 4 : 20;
        QElapsedTimer watch;
        watch.start();
        for (int i = 0; i < 20; i++)
            a.territory();
        std::cout << "territory 20 ms " << watch.elapsed() << std::endl;
        a.costs.fill(0);
        a.profiling = true;
        double sim = 0;
        vector<double> frames;
        for (int j = 0; j < 180; j++) {
            watch.restart();
            a.step(.016);
            sim += watch.nsecsElapsed();
            a.repaint();
            frames.push_back(watch.nsecsElapsed() / 1e6);
        }
        a.profiling = false;
        std::cout << "profile ms per frame: simulation " << sim / 180e6
                  << " terrain+overlay actors buildings people hud mini ";
        for (auto cost : a.costs)
            std::cout << cost / 180e6 << " ";
        std::cout << std::endl;
        std::sort(frames.begin(), frames.end());
        double sum = 0;
        for (auto x : frames)
            sum += x;
        std::cout << "layer " << l << " avg " << sum / 180 << " p99 " << frames[178] << " low1 equivalent "
                  << 2000 / (frames[178] + frames[179]) << std::endl;
    }
    QElapsedTimer watch;
    watch.start();
    a.save(1);
    auto write = watch.nsecsElapsed();
    World b;
    watch.start();
    bool ok = b.load(a.path(1));
    std::cout << "file save incl preview ms " << write / 1e6 << " read ms " << watch.nsecsElapsed() / 1e6
              << " valid " << ok << std::endl;
    return ok ? 0 : 1;
}
