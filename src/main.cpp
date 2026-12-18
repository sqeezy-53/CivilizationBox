#include "game.h"

#include <iostream>
Game::Game(bool test)
    : prefs(QSettings::IniFormat, QSettings::UserScope, QCoreApplication::applicationName(), "settings"),
      testing(test) {
    setWindowTitle("Civilization Box");
    setWindowIcon(QIcon(QPixmap::fromImage(art.logo)));
    setMinimumSize(1024, 600);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    folder = (testing ? qApp->property("testPath").toString()
                      : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)) +
             "/worlds";
    QDir().mkpath(folder);
    preferences(false);
    int stored = prefs.value("worldRate", 2).toInt();
    if (stored > 0 && stored < int(speeds.size()))
        rate = lastRate = stored;
    resize(prefs.value("resolution", QSize(1280, 720)).toSize());
    if (opt.border)
        setWindowFlag(Qt::FramelessWindowHint);
    if (!testing) {
        auto platform = QGuiApplication::platformName();
        if (platform != "offscreen" && platform != "minimal" &&
            !QCoreApplication::arguments().contains("--no-audio"))
            audio.init();
        timer.start();
        connect(&loop, &QTimer::timeout, this, [this] {
            double dt = timer.nsecsElapsed() * 1e-9;
            timer.restart();
            step(min(.12, dt));
            update();
        });
        loop.setTimerType(Qt::PreciseTimer);
        loop.start(1000 / opt.fps);
    }
}
void Game::preferences(bool save) {
    auto get = [&](QString k, auto &v) {
        if (save)
            prefs.setValue(k, v);
        else
            v = prefs.value(k, v).template value<std::decay_t<decltype(v)>>();
    };
#define OPT(x) get(#x, opt.x)
    OPT(en);
    OPT(shake);
    OPT(names);
    OPT(tips);
    OPT(autosave);
    OPT(lights);
    OPT(water);
    OPT(fx);
    OPT(border);
    OPT(notify);
    OPT(fps);
    OPT(scale);
    OPT(sens);
    OPT(speed);
    OPT(detail);
#undef OPT
    for (int i = 0; i < 5; i++)
        get("vol" + num(i), opt.vol[i]);
    for (int i = 0; i < 7; i++)
        get("key" + num(i), opt.keys[i]);
    opt.fps = clamp(opt.fps, 20, 240);
    for (int i = 0; i <= Wildfire; i++) {
        bool v = starred.contains(i);
        get("star" + num(i), v);
        if (v)
            starred.insert(i);
    }
    for (int i = 0; i < 10; i++) {
        bool v = achieved.contains(i);
        get("medal" + num(i), v);
        if (v)
            achieved.insert(i);
    }
    if (save) {
        if (!isFullScreen() && !isMaximized())
            prefs.setValue("resolution", size());
        prefs.setValue("fullscreen", isFullScreen());
        prefs.sync();
    }
}
void Game::sound(int i) {
    audio.play(i);
}
void Game::achievements() {
    int races = 0, size = 0, age = 0, sea = 0, king = 0;
    for (auto &t : w.towns)
        if (t.count) {
            size = max(size, t.count);
            races |= 1 << t.race;
            king += t.state;
        }
    for (auto &a : w.people)
        age = max(age, w.day - a.born);
    for (auto &l : w.links)
        sea += l.sea && l.moved > 0;
    array<bool, 8> cond{!w.towns.empty(), king > 0, size >= 1000,      w.day >= 1000 * Year && king > 0,
                        races == 15,      sea >= 3, age >= 100 * Year, w.record >= 5000};
    for (int i = 0; i < 8; i++)
        if (cond[i] && !achieved.contains(i)) {
            achieved.insert(i);
            prefs.setValue("medal" + num(i), true);
            if (opt.notify)
                toastMsg(tr2("Открыто достижение", "Achievement unlocked") + "  ★ " + num(i + 1));
        }
}
void Game::begin(int which) {
    if (pending.valid())
        return;
    tutorial = -1;
    pauseAfterLoad = which < 0;
    auto gen = [which, c = cfg] {
        World a;
        if (which < 0)
            a.generate(c);
        else
            a.scenario(which);
        return a;
    };
    if (testing || ((which >= 0 && which != 5 && which != 11) || (which < 0 && cfg.size < 512))) {
        start(gen());
        if (pauseAfterLoad) {
            rate = 0;
            tab = 2;
        }
        return;
    }
    pending = std::async(std::launch::async, gen);
}
void Game::step(double dt) {
    clock += dt;
    frame++;
    if (playing && w.weather == Thunderstorm && w.day - w.weatherStart == 3 && acc < .05 && audio.rumble < .1)
        audio.rumble = 1;
    if (playing && audio.io && frame % 8 == 0) {
        int x = clamp(int(cx), 0, w.n - 1), y = clamp(int(cy), 0, w.n - 1);
        double coast = 0, trees = 0, harbor = 0, bazaar = 0, work = 0, walk = 0;
        double close = clamp(zoom / 24., 0., 1.);
        for (int j = -5; j <= 5; j++)
            for (int i = -5; i <= 5; i++) {
                int p = w.at(x + i, y + j);
                if (p < 0)
                    continue;
                coast += w.map[p].water();
                trees += w.map[p].tree();
            }
        for (auto &v : w.fleet)
            if (!v.route.empty() && w.dist(v.route[v.step], w.at(x, y)) < 10)
                harbor = close;
        for (auto &a : w.people)
            if (!a.inside && w.dist(a.pos, w.at(x, y)) < 7) {
                if (a.prev != a.pos)
                    walk = close * (w.map[a.pos].road ? .8 : .4);
                if (a.act != Working || a.taskEnd <= w.day)
                    continue;
                if (a.job == Builder || a.job == Maker)
                    work = close;
                if (a.job == Trader)
                    bazaar = close;
            }
        auto ease = [](double &v, double dest) { v += (dest - v) * .25; };
        ease(audio.woods, min(1., trees / 23));
        ease(audio.shore, min(1., coast / 38));
        ease(audio.port, rate ? harbor : 0);
        ease(audio.market, bazaar);
        ease(audio.hammer, rate ? work : 0);
        ease(audio.steps, rate ? walk : 0);
        ease(audio.nightfall, w.night());
    }
    audio.stream(opt.vol, playing ? w.weather : 0,
                 playing && w.map[w.at(clamp(int(cx), 0, w.n - 1), clamp(int(cy), 0, w.n - 1))].water());
    if (pending.valid()) {
        if (pending.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            start(pending.get());
            if (pauseAfterLoad) {
                rate = 0;
                tab = 2;
            }
        }
        return;
    }
    if (page != Play)
        return;
    if (skipEnd) {
        QElapsedTimer run;
        run.start();
        while (w.day < skipEnd && run.elapsed() < 8)
            w.tick();
        if (w.day >= skipEnd) {
            skipEnd = 0;
            toastMsg(tr2("Время прошло", "Time advanced"));
        }
        dirty = true;
        return;
    }
    int dx = int(held.contains(opt.keys[3]) || held.contains(Qt::Key_Right)) -
             int(held.contains(opt.keys[1]) || held.contains(Qt::Key_Left));
    int dy = int(held.contains(opt.keys[2]) || held.contains(Qt::Key_Down)) -
             int(held.contains(opt.keys[0]) || held.contains(Qt::Key_Up));
    if (!w.controlled || dx || dy)
        route.clear();
    if (dx || dy || !route.empty()) {
        lesson(0);
        if (auto *a = w.person(w.controlled)) {
            if (clock >= nextMove) {
                int j = w.offset(a->pos, dx, dy);
                if (!route.empty()) {
                    j = route.back();
                    route.pop_back();
                }
                auto open = [this](int p) { return p >= 0 && w.map[p].walk(); };
                if (open(j) && w.dist(a->pos, j) == 1 &&
                    (!dx || !dy || open(w.offset(a->pos, dx, 0)) || open(w.offset(a->pos, 0, dy)))) {
                    controlPrev = a->pos;
                    controlTime = clock;
                    a->pos = a->prev = j;
                    dirty = true;
                } else
                    route.clear();
                nextMove = clock + .11;
            }
            following = true;
        } else {
            watchWar = -1;
            cinema = false;
            following = false;
            cx += dx * dt * 6.6 * opt.speed / zoom;
            cy += dy * dt * 6.6 * opt.speed / zoom;
        }
    }
    double z = zoom;
    zoom += min(1., dt * 13) * (target - zoom);
    if (abs(zoom - target) < .001)
        zoom = target;
    cx = clamp(cx + (anchorX - sw / 2) * (1 / z - 1 / zoom), 0., double(w.n));
    cy = clamp(cy + (anchorY - sh / 2) * (1 / z - 1 / zoom), 0., double(w.n));
    camera(dt);
    if (following && inspect == Ship) {
        int p = -1, prev = -1;
        if (sub <= -2) {
            for (auto &v : w.fleet)
                if (v.town == selected && v.kind == -2 - sub && !v.route.empty()) {
                    p = v.route[v.step];
                    prev = v.route[v.prev];
                    break;
                }
        } else
            for (auto &l : w.links)
                if (l.a == selected && l.b == sub) {
                    p = l.route[l.leg];
                    prev = l.route[clamp(l.previous, 0, int(l.route.size() - 1))];
                    break;
                }
        if (p < 0)
            following = false;
        else {
            double f = clamp(acc, 0., 1.);
            auto point = screen(prev) * (1 - f) + screen(p) * f;
            cx += (point.x() - sw / 2) / zoom * min(1., dt * 10);
            cy += (point.y() - sh / 2) / zoom * min(1., dt * 10);
        }
    } else if (following) {
        auto *a = w.person(selected);
        if (a) {
            auto position = residentPoint(*a);
            cx += (position.x() - sw / 2) / zoom * min(1., dt * 10);
            cy += (position.y() - sh / 2) / zoom * min(1., dt * 10);
        } else
            following = false;
    }
    std::erase_if(particles, [this](auto &b) { return clock - b.t > .57; });
    // Only the world clock drives ticks. The presentation clock freezes on pause.
    if (rate)
        motionTime += dt;
    acc += dt * speeds[rate] * ticksPerSecond;
    QElapsedTimer tm;
    tm.start();
    int count = 0;
    while (rate && acc + 1e-10 >= 1 && count++ < 32) {
        int last = w.log.size();
        w.tick();
        for (auto &h : w.hazards)
            if (h.age == h.onset())
                sound(h.kind);
        dirty = true;
        acc = max(0., acc - 1);
        if (w.day % 12 == 0)
            achievements();
        if (opt.notify && clock >= treatyNotice) {
            auto it = w.log.rbegin();
            while (it != w.log.rend() && it->day == w.day && it->kind != WarEnded)
                ++it;
            if (it != w.log.rend() && it->day == w.day) {
                toastMsg(eventText(*it));
                treatyNotice = toastUntil;
            } else if (int(w.log.size()) > last && speeds[rate] <= 5 && w.log.back().kind != Climate)
                toastMsg(eventText(w.log.back()));
        }
        if (int(w.log.size()) > last && w.log.back().kind == Monument)
            sound(3);
        if (tm.elapsed() >= min(10, max(3, 500 / opt.fps)))
            break;
    }
    if (monitor && count) {
        sampleTicks += min(count, 32);
        sampleMs += tm.nsecsElapsed() * 1e-6;
    }
    if (acc > 32)
        acc = 32;
    if (opt.autosave && clock - lastSave >= 120 && dirty)
        save(0);
}
int diagnostics(Game &game, QString dir);
int motion(Game &game, QString dir);
int film(Game &, QString);
int profileGame(Game &a);
int warSession(Game &a, QString dir);
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("CivilizationBox");
    app.setOrganizationName("");
    bool capture = argc > 2 && QString(argv[1]) == "--motion";
    bool profile = argc > 1 && QString(argv[1]) == "--profile";
    bool record = argc > 2 && QString(argv[1]) == "--film";
    bool replay = argc > 2 && QString(argv[1]) == "--war-session";
    bool test = replay || record || profile || capture || (argc > 2 && QString(argv[1]) == "--check-ui");
    if (argc > 1 && QString(argv[1]) == "--smoke") {
        app.setApplicationName("CivilizationBox-QA");
        Game game;
        game.resize(1920, 1080);
        game.show();
        QElapsedTimer measure;
        QTimer::singleShot(600, &game, [&game, &measure] {
            std::cout << "worlds " << game.folder.toStdString() << " settings "
                      << game.prefs.fileName().toStdString() << std::endl;
            if (QFile::exists(game.path(1))) {
                game.load(1);
                if (!game.playing) {
                    qApp->exit(2);
                    return;
                }
                std::cout << "resumed day " << game.w.day << " people " << game.w.people.size() << std::endl;
            } else {
                World initial;
                initial.scenario(4);
                game.start(std::move(initial));
                game.save(1);
                std::cout << "saved day " << game.w.day << " people " << game.w.people.size() << std::endl;
            }
            game.rate = 2;
            game.paints = 0;
            measure.start();
        });
        QTimer::singleShot(4100, &game, [&game, &measure] {
            std::cout << "platform " << QGuiApplication::platformName().toStdString() << " audio "
                      << bool(game.audio.io) << " continued to " << game.w.day << " frames " << game.paints
                      << " ms " << measure.elapsed() << " width " << game.width() << " height "
                      << game.height() << std::endl;
            qApp->quit();
        });
        return app.exec();
    }
    QTemporaryDir scratch(QDir::tempPath() + "/cbox-XXXXXX");
    if (test) {
        if (!scratch.isValid())
            return 2;
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, scratch.path());
        app.setProperty("testPath", scratch.path());
    }
    Game game(test);
    if (replay)
        return warSession(game, argv[2]);
    if (record)
        return film(game, argv[2]);
    if (profile)
        return profileGame(game);
    if (capture)
        return motion(game, argv[2]);
    if (test)
        return diagnostics(game, argv[2]);
    if (game.prefs.value("fullscreen", false).toBool())
        game.showFullScreen();
    else
        game.show();
    return app.exec();
}
