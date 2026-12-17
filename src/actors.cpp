#include "game.h"

QPointF Game::residentPoint(const Person &a) const {
    // Smooth phase within a simulation step. Offset lanes remain stable across ticks.
    bool manual = a.id == w.controlled && controlPrev >= 0 && clock - controlTime < .11;
    int p = manual ? controlPrev : a.id == w.controlled ? a.pos : a.prev;
    double f = manual ? clamp((clock - controlTime) / .11, 0., 1.) : clamp(acc, 0., 1.);
    bool moving = w.dist(p, a.pos) == 1;
    auto pt = moving ? screen(p) * (1 - f) + screen(a.pos) * f : screen(a.pos);
    auto h = hash32(a.id);
    return pt + QPointF((int(h % 19) - 9) * .022 * zoom, (int(h / 19 % 13) - 6) * .022 * zoom);
}
int Game::hoverCitizen() const {
    double best = 1.0;
    int id = 0;
    for (auto it = actorHits.rbegin(); it != actorHits.rend(); it++) {
        auto d = mouse - it->feet;
        double x = d.x() / (it->width * .36), y = (d.y() + it->width * .43) / (it->width * .56);
        if (x * x + y * y < best) {
            best = x * x + y * y;
            id = it->id;
        }
    }
    return id;
}
void Game::actors() {
    double z = zoom;
    struct Item {
        QPointF pt;
        const Person *person;
        const QImage *sprite;
        double size;
        int category;
    };
    vector<Item> queue;
    queue.reserve(512);
    if (z >= 10 && z * opt.detail >= 350) {
        for (int y = max(0, int(cy - sh / (2 * z)) - 3); y < min(w.n, int(cy + sh / (2 * z)) + 4); ++y)
            for (int x = max(0, int(cx - sw / (2 * z)) - 3); x < min(w.n, int(cx + sw / (2 * z)) + 4); ++x) {
                int p = y * w.n + x;
                auto &u = w.map[p];
                if (!u.tree())
                    continue;
                auto h = hash32(p);
                auto pt =
                    screen(p) + QPointF((int(h % 19) - 9) * .026 * z, (int(h / 20 % 15) - 7) * .029 * z);
                bool beside = false;
                for (int dx : {-1, 0, 1})
                    for (int dy : {-1, 0, 1}) {
                        int q = w.offset(p, dx, dy);
                        if (q >= 0 && w.map[q].road == 3)
                            beside = true;
                    }
                queue.push_back(
                    {pt, nullptr, &art.plants[u.plant],
                     (beside ? .61 : 1.) * z * (1.55 * (u.age < 14 ? .64 : 1.) * .81 + h % 31 * .017), -3});
            }
    }

    auto visible = [&](QPointF p, double m) {
        return p.x() > -m && p.x() < sw + m && p.y() > -m && p.y() < sh + 2 * m;
    };
    auto stamp = [&](const QImage &im, QPointF pt, double width, double anchor) {
        int wi = max(2, qRound(width)), hi = max(2, qRound(width * im.height() / im.width()));
        g->drawImage(QRect(qRound(pt.x() - wi * .5), qRound(pt.y() - hi * anchor), wi, hi), im);
    };
    actorHits.clear();
    if (facing.size() > max(qsizetype(4096), qsizetype(w.people.size() * 2)))
        facing.clear();
    for (auto &t : w.towns) {
        if (!t.count)
            continue;
        auto pt = screen(t.pos);

        if (z > 8 && visible(pt, 3 * z)) {
            g->fillRect(QRectF(pt.x(), pt.y() - 2 * z, max(1., .11 * z), z * 2), rgb(0x39263c));
            for (int j = 0; j < 6; j++) {
                double dy = sin(clock * 2.7 + j * .5) * z * .06;
                g->fillRect(QRectF(pt.x() + z * j / 6, pt.y() - 2 * z + dy, z / 6 + .5, z * .6),
                            flag(w.color(t.realm)));
            }
            g->fillRect(QRectF(pt.x() + z * .37, pt.y() - 1.85 * z, z * .26, z * .26), rgb(0xfff0c2));
        }
        for (auto &h : t.houses) {
            auto b = screen(h.pos);
            double size = max(5., z * (2.08 + .14 * h.level));
            if (!visible(b, size))
                continue;
            queue.push_back({b + QPointF(0, z * .43), nullptr,
                             &art.facade(t.race, h.kind, h.pos + t.custom, h.level + (t.epoch() >= 4)), size,
                             h.kind});
        }
        if (t.site >= 0 && z > 6) {
            auto b = screen(t.site);
            g->fillRect(QRectF(b.x() - z, b.y() - .2 * z, z * 2, z * .4), Color(87, 58, 50, 154));
            g->fillRect(QRectF(b.x() - z, b.y() - .2 * z, z * min(2., t.labor / 10.), z * .15), gold());
        }
    }
    if (animalLeft.size() > 20000)
        animalLeft.clear();
    if (z > 5)
        for (auto &b : w.beasts) {
            auto t = screen(b.pos);
            if (!visible(t, 2 * z))
                continue;
            double f = clamp(acc, 0., 1.);
            if (w.dist(b.pos, b.prev) == 1)
                t = t * f + screen(b.prev) * (1 - f);
            int pose = b.pos == b.prev ? 0 : int((w.day + f) * 2 + b.id) % 2;
            int dx = b.pos % w.n - b.prev % w.n;
            if (dx)
                animalLeft[b.id] = dx < 0;
            auto &mirrored = art.left[b.type][pose];
            auto &im = art.animals[b.type][pose];
            if (mirrored.isNull())
                mirrored = im.flipped(Qt::Horizontal);
            queue.push_back({t, nullptr, animalLeft.value(b.id) ? &mirrored : &im,
                             z * (b.type == 0 || b.type == 7 ? .72 : .94), -1});
        }
    if (z > 2)
        for (auto &a : w.people) {
            if (a.inside)
                continue;
            if (w.onDuty(a.id))
                continue;
            auto p = residentPoint(a);
            if (!visible(p, 2 * z))
                continue;
            double scale = a.job == Child ? .56 : .78;
            queue.push_back({p, &a, nullptr, max(5., z * scale), -1});
        }
    std::stable_sort(queue.begin(), queue.end(), [](auto &a, auto &b) { return a.pt.y() < b.pt.y(); });
    int highlight = inspect == Citizen ? selected : -1;
    for (auto &i : queue) {
        auto b = i.pt;
        double s = i.size;
        QElapsedTimer jobTime;
        if (profiling)
            jobTime.start();
        if (!i.person) {
            if (i.category < 0) {
                stamp(*i.sprite, b, s, i.category == -3 ? .83 : .79);
                continue;
            }
            // Dim a roof while a followed resident is walking behind it.
            auto *a = w.person(highlight);
            bool behind = false;
            if (a) {
                QPointF d = b - residentPoint(*a);
                behind = d.y() >= 0 && d.y() < s && abs(d.x()) < s * .48;
            }
            if (behind)
                g->setOpacity(.42);
            stamp(*i.sprite, b, s, .93);
            if (i.category == Mill && z > 7) {
                g->save();
                g->translate(b.x() - s * .14, b.y() - s * .57);
                g->rotate(opt.fx ? fmod(clock * 34, 90.) : 0.);
                for (int j = 0; j < 4; j++) {
                    g->rotate(90);
                    g->fillRect(QRectF(-.04 * s, -.39 * s, .08 * s, .4 * s), rgb(0x482f38));
                    g->fillRect(QRectF(-.07 * s, -.37 * s, .08 * s, .26 * s), rgb(0xffdf99));
                }
                g->restore();
            }
            if (i.category == House && opt.fx && z > 15 && w.season() == 3)
                g->fillRect(QRectF(b.x() - s * .36, b.y() - s * .39, s * .72, .04 * s),
                            Color(233, 250, 255, 190));
            if (profiling)
                costs[2] += jobTime.nsecsElapsed();
            if (behind)
                g->setOpacity(1.);
            if (z > 10 && opt.fx && (i.category == House || i.category == Workshop)) {
                double f = fmod(clock * .41 + b.x() * .013, 1.);
                g->fillRect(QRectF(b.x() + z * (.58 + f * .4), b.y() - z * (1.68 + f), z * .19, z * .19),
                            Color(240, 240, 217, int(104 - 98 * f)));
            }
            continue;
        }
        const auto &a = *i.person;
        int from = a.id == w.controlled ? a.pos : a.prev;
        bool manual = a.id == w.controlled && controlPrev >= 0 && clock - controlTime < .11;
        if (manual)
            from = controlPrev;
        int dx = a.pos % w.n - from % w.n, dy = a.pos / w.n - from / w.n;
        bool moving = (dx || dy) && abs(dx) <= 1 && abs(dy) <= 1;
        int face = facing.value(a.id, 0);
        if (moving) {
            face = dx > 0 ? 1 : dx < 0 ? 3 : dy > 0 ? 0 : 2;
            facing.insert(a.id, face);
        }
        double phase = manual ? (clock - controlTime) / .11 : (w.day + clamp(acc, 0., 1.)) * .65;
        int pose = moving ? 1 + (int(phase * 8) + a.id) % 8 : 0;
        if (z > 8) {
            g->setPen(Qt::NoPen);
            g->setBrush(Color(31, 28, 45, 75));
            g->drawEllipse(b, s * .31, s * .105);
            if (a.id == highlight) {
                g->setPen(QPen(gold(), 2));
                g->setBrush(Color(255, 215, 100, 45));
                g->drawEllipse(b, s * .49, s * .22);
            }
        }
        if (z > 9)
            stamp(art.character(a, face, pose), b, s, .91);
        else
            stamp(art.folk[a.race][pose % 2], b, s, .89);
        if (z > 22 && !moving && a.id != w.controlled) {

            if (a.act == Working && a.taskEnd > w.day) {
                double t = sin((w.day + fmod(acc, 1.)) * 3 + a.id);
                g->setPen(QPen(rgb(0x5d422e), max(1., z * .045)));
                auto hand = b + QPointF(s * .23, -s * .4);
                auto tip = hand + QPointF(s * .31, s * (.22 * t - .19));
                g->drawLine(hand, tip);
                if (a.job == Fisher) {
                    g->setPen(QPen(muted(), 1));
                    g->drawLine(tip, b + QPointF(s * .88, 0));
                } else if (a.job == Trader || a.job == Maker) {
                    g->fillRect(QRectF(tip.x() - s * .12, tip.y(), s * .24, s * .18), rgb(0xb77345));
                    g->fillRect(QRectF(tip.x(), tip.y(), s * .04, s * .18), gold());
                } else if (a.job == Farmer) {
                    for (int i = 0; i < 3; i++)
                        g->fillRect(QRectF(tip.x() + i * s * .06, tip.y(), s * .035, s * .14), gold());
                } else if (a.job == Logger || a.job == Miner || a.job == Builder) {
                    g->fillRect(QRectF(tip.x() - s * .12, tip.y(), s * .24, s * (a.job == Miner ? .05 : .1)),
                                muted());
                    if (a.job == Logger)
                        g->fillRect(QRectF(tip.x(), tip.y(), s * .15, s * .16), rgb(0xe4eced));
                }
            }
        }
        if (z > 16 && a.amount) {
            double side = face == 3 ? 1 : -1;
            auto loc = b + QPointF(side * s * .31, -s * .43);
            g->fillRect(QRectF(loc.x() - s * .12, loc.y() - s * .16, s * .24, s * .28), rgb(0x5e392e));
            g->fillRect(QRectF(loc.x() - s * .09, loc.y() - s * .12, s * .18, s * .13),
                        rgb(a.cargo == Wood    ? 0xbe7744
                            : a.cargo == Stone ? 0xababbb
                                               : 0xf0b14b));
            g->fillRect(QRectF(loc.x() - s * .1, loc.y() + s * .02, s * .2, s * .045), gold());
        }
        if (opt.activities && z >= 24 && a.id != w.controlled) {
            QRectF badge(b.x() - 7, b.y() - s * 1.05 - 13, 14, 14);
            box(badge, rgb(0x102336), 4, a.act == Resting ? gold() : mint());
            if (a.commute && a.act != Resting)
                icon(badge.adjusted(2, 2, -2, -2), art.house[a.race][House]);
            else if (a.act == Working && !moving && a.taskEnd > w.day) {
                int type = array<int, 13>{Farm,   Mill,    Mine,     House,  Port,   Workshop, Market,
                                          Garden, Library, Hospital, Palace, Palace, School}[a.job];
                icon(badge.adjusted(1, 1, -1, -1), art.house[a.race][type]);
            } else
                text(badge, word("›|●|!|…|▣|★|?|+", "›|●|!|…|▣|★|?|+", a.act), 11, gold());
        }
        if (opt.fx && moving && z > 18 && w.map[a.pos].road == 1) {
            double f = fmod(phase * 2, 1.);
            g->fillRect(QRectF(b.x() - dx * z * .32, b.y() - z * .18 * f, z * .1, z * .1),
                        Color(255, 221, 162, int(125 * (1 - f))));
        }
        if (a.id == highlight) {
            if (a.goal >= 0 && a.goal != a.pos && z >= 14 && !w.controlled) {
                auto dest = screen(a.goal);
                g->setBrush(Qt::NoBrush);
                g->setPen(QPen(mint(), 1.7, Qt::DashLine));
                g->drawEllipse(dest, z * .35, z * .35);
            }
        }
        if (profiling)
            costs[3] += jobTime.nsecsElapsed();
        actorHits.push_back({b, a.id, s});
    }
    // Keep the walk markers legible even when a tall roof covers the street.
    if (w.controlled && !route.empty()) {
        g->save();
        auto ink = Color(39, 29, 34, 215);
        double r = clamp(z * .068, 1.6, 4.);
        g->setPen(QPen(ink, 1.5));
        g->setBrush(Color(255, 235, 159, 245));
        for (auto p : route) {
            auto pt = screen(p);
            if (visible(pt, z))
                g->drawEllipse(pt, r, r);
        }
        auto end = screen(route.front());
        double ring = max(6., z * .29);
        g->setBrush(Qt::NoBrush);
        g->setPen(QPen(ink, 4));
        g->drawEllipse(end, ring, ring);
        g->setPen(QPen(gold(), 2));
        g->drawEllipse(end, ring, ring);
        g->restore();
    }
    if (auto *a = w.person(highlight); a && z > 2) {
        auto at = residentPoint(*a);
        double y = at.y() - max(11., z * (a->job == Child ? 1.05 : 1.3));
        g->setPen(QPen(rgb(0x342335), 1.5));
        g->setBrush(gold());
        g->drawPolygon(QPolygonF{{at.x() - 6, y}, {at.x() + 6, y}, {at.x(), y + 7}});
    }
}
