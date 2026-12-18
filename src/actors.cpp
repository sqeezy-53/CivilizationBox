#include "game.h"

QPointF Game::residentPoint(const Person &a) const {
    // Smooth phase within a simulation step. Offset lanes remain stable across ticks.
    bool manual = a.id == w.controlled && controlPrev >= 0 && clock - controlTime < .11;
    int p = manual ? controlPrev : a.id == w.controlled ? a.pos : a.prev;
    double f = manual ? clamp((clock - controlTime) / .11, 0., 1.) : clamp(acc, 0., 1.);
    bool moving = w.dist(p, a.pos) == 1 || (w.dist(p, a.pos) == 2 && w.pavedAt(p) && w.pavedAt(a.pos));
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
    double shade = sin((w.day + clamp(acc, 0., 1.)) * 6.28318530718 / Year);
    struct Item {
        QPointF pt;
        const Person *person;
        const QImage *sprite;
        double size;
        int category;
        int chimney = 0;
        int chimneyY = 0;
        int seed = 0;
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
                if (beside)
                    pt = screen(p);
                double size =
                    (beside ? .40 : 1.) * z * (1.55 * (u.age < 14 ? .64 : 1.) * .81 + h % 31 * .017);
                queue.push_back({pt, nullptr, &art.canopy[u.plant - 3][(h >> 9) % 4], size, -3});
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
            if (z > 21 && h.kind == House && hash32(h.pos) % 3 == 0) {
                int dx = (hash32(h.pos) & 4) ? 1 : -1;
                int q = w.offset(h.pos, dx, 1);
                // Keep the entire ornament on a vacant patch outside the facade.
                if (q >= 0 && w.map[q].walk() && !w.map[q].plant && !w.map[q].road && !w.map[q].qty &&
                    t.site != q) {
                    bool clear = true;
                    for (int j = 0; j <= 2; j++)
                        for (int k = -1; k <= 1; k++) {
                            int r = w.offset(q, k, j);
                            if (r >= 0 && (w.map[r].road == 3 || w.map[r].tree()))
                                clear = false;
                        }
                    if (clear) {
                        QPointF base = screen(q);
                        auto part = [&](int x, int y, int width, int height, int c) {
                            g->fillRect(QRectF(base.x() + x * z / 16, base.y() + y * z / 16, width * z / 16,
                                               height * z / 16),
                                        rgb(c));
                        };
                        if (!w.lampAt(q)) {
                            part(-6, 0, 12, 3, 0x82533b);
                            for (int x : {-6, -1, 4}) {
                                part(x, -3, 2, 9, 0x623f35);
                                part(x, -3, 2, 2, 0xffd388);
                            }
                            part(-4, 3, 8, 2, 0x518145);
                            part(1, 2, 2, 2, 0xff9073);
                        }
                    }
                }
            }
            if (h.kind == Farm) {
                auto *f = w.fieldAt(h.pos);
                queue.push_back({b + QPointF(0, z * .43), nullptr,
                                 &art.crops[hash32(h.pos) % 3][f ? f->stage : 0], size, Farm});
                continue;
            }
            queue.push_back(
                {b + QPointF(0, z * .43), nullptr,
                 &art.facade(t.race, h.kind, h.pos + t.custom, h.level + (h.kind != House && t.epoch() >= 4)),
                 size, h.kind});
            if (h.kind == House || h.kind == Workshop) {
                auto &entry = queue.back();
                int design = hash32(h.pos + t.custom) % 8;
                int eave = h.level >= 3 ? 12 : h.level == 2 ? 16 : 18 + design % 3;
                entry.chimney = h.kind == Workshop ? 21 : design & 1 ? 7 : 21;
                entry.chimneyY = h.kind == Workshop ? 8 : eave - 9;
                entry.seed = h.pos;
            }
        }
        if (t.site >= 0 && z > 6) {
            auto b = screen(t.site);
            g->fillRect(QRectF(b.x() - z, b.y() - .2 * z, z * 2, z * .4), Color(87, 58, 50, 154));
            for (int j = 0; j < 3; j++)
                g->fillRect(QRectF(b.x() + z * .42, b.y() + z * (.18 - j * .115), z * .49, z * .09),
                            rgb(j % 2 ? 0xa46239 : 0xe6a45f));
            if (t.plan == House) {
                for (int j : {-1, 1}) {
                    g->fillRect(QRectF(b.x() + j * z * .9, b.y() - z * 1.35, z * .065, z * 1.55),
                                rgb(0x714431));
                    for (int k = 0; k < 3; k++)
                        g->fillRect(
                            QRectF(b.x() + j * z * .9 - .16 * z, b.y() - .45 * z * k, .38 * z, .07 * z),
                            rgb(0xd29258));
                }
                for (int j : {-1, 1}) {
                    g->fillRect(QRectF(b.x() + j * z * .74, b.y() - (.38 + .48 * t.frame) * z, z * .12,
                                       z * (.5 + .48 * t.frame)),
                                rgb(0x875137));
                }
                for (int k = 0; k < t.frame * 4; k++)
                    g->fillRect(QRectF(b.x() - z * .74, b.y() - k * z * .13, z * 1.6, z * .105),
                                rgb(k % 2 ? 0xc5854f : 0xe7ac6e));
                if (t.frame == 2) {
                    g->setPen(QPen(rgb(0x6f4535), z * .12));
                    for (int j : {-1, 1})
                        g->drawLine(b + QPointF(j * z, -z), b + QPointF(0, -1.7 * z));
                }
            }
        }
    }
    for (auto &l : w.lamps) {
        auto pt = screen(l.pos) + QPointF(.33 * w.lampSide(l.pos) * z, .23 * z);
        if (z > 7 && visible(pt, z))
            queue.push_back({pt, nullptr, &art.post[l.state + 1], z * .6, -4});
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
            double stride = motionTime * 8. + b.id;
            bool walking = w.dist(b.pos, b.prev) == 1;
            int pose = walking && sin(stride) > 0;
            if (walking)
                t.ry() -= z * .047 * abs(sin(stride));
            int dx = b.pos % w.n - b.prev % w.n;
            if (dx)
                animalLeft[b.id] = dx < 0;
            auto &mirrored = art.left[b.type][pose];
            auto &im = art.animals[b.type][pose];
            if (mirrored.isNull())
                mirrored = im.flipped(Qt::Horizontal);
            queue.push_back({t, nullptr, animalLeft.value(b.id) ? &mirrored : &im,
                             z * (b.type == 0 || b.type == 7 ? .55
                                  : b.type == 6              ? 1.04
                                                             : .84),
                             -1});
        }
    QSet<int> active;
    if (z > 2)
        for (auto &a : w.people) {
            if (a.inside || abs(a.pos % w.n - cx) > sw / (2 * z) + 5 ||
                abs(a.pos / w.n - cy) > sh / (2 * z) + 5 || w.aboard.contains(a.id))
                continue;
            if (w.onDuty(a.id))
                continue;
            auto p = residentPoint(a);
            if (!visible(p, 2 * z))
                continue;
            if (z >= 30 && a.act == Working && a.pos == a.prev && a.taskEnd > w.day && a.goal >= 0)
                active.insert(a.pos);
            double scale = a.job == Child ? .51 : .71;
            queue.push_back({p, &a, nullptr, max(5., z * scale), -1});
        }
    std::stable_sort(queue.begin(), queue.end(), [](auto &a, auto &b) { return a.pt.y() < b.pt.y(); });
    int highlight = inspect == Citizen ? selected : -1;
    bool vein = inspect == Cell && selected >= 0 && selected < int(w.map.size()) && w.map[selected].qty;
    QPointF mineral = vein ? screen(selected) : QPointF();
    for (auto &i : queue) {
        auto b = i.pt;
        double s = i.size;
        QElapsedTimer jobTime;
        if (profiling)
            jobTime.start();
        if (!i.person) {
            if (i.category < 0) {
                bool overlaps = vein && i.category == -3 && abs(b.x() - mineral.x()) < s * .5 + z * .35 &&
                                b.y() > mineral.y() - .35 * z && b.y() < mineral.y() + s * 1.15;
                if (overlaps)
                    g->setOpacity(.18);
                stamp(*i.sprite, b, s, i.category == -3 ? .83 : .79);
                if (i.category == -3 && !w.snow.empty() && opt.fx) {
                    int q = under(b);
                    if (q >= 0)
                        g->fillRect(QRectF(b.x() - s * .19, b.y() - s * .83, s * .38, s * .09),
                                    Color(238, 248, 255, w.snowDepth(q) * 2));
                }
                if (overlaps)
                    g->setOpacity(1.);
                continue;
            }
            // Dim a roof while a followed resident is walking behind it.
            auto *a = w.person(highlight);
            bool behind = false;
            if (a && !a->inside) {
                QPointF d = b - residentPoint(*a);
                behind = d.y() >= 0 && d.y() < s && abs(d.x()) < s * .48;
            }
            if (!active.empty() && i.category != Farm && i.category != Garden) {
                int site = under(b - QPointF(0, .43 * z));
                if (site >= 0 &&
                    (active.contains(w.offset(site, 0, -1)) || active.contains(w.offset(site, -1, 0)) ||
                     active.contains(w.offset(site, 1, 0))))
                    behind = true;
            }
            if (vein && abs(b.x() - mineral.x()) < s * .5 && b.y() >= mineral.y() && b.y() - mineral.y() < s)
                behind = true;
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
            int roof = under(b - QPointF(0, .43 * z));
            if (i.category == House && opt.fx && z > 12 && roof >= 0 && w.snowDepth(roof))
                g->fillRect(QRectF(b.x() - s * .36, b.y() - s * .39, s * .72, .04 * s),
                            Color(233, 250, 255, 2 * w.snowDepth(roof)));
            if (profiling)
                costs[2] += jobTime.nsecsElapsed();
            if (behind)
                g->setOpacity(1.);
            if (z > 14 && opt.fx && i.chimney && i.seed % 3 != 0) {
                double f = fmod(clock * .41 + hash32(i.seed) % 100 * .01, 1.);
                double unit = s / 28;
                auto p = b + QPointF(unit * (i.chimney - 14), unit * (i.chimneyY - 32 * .93));
                double width = unit * (1.25 + 2.25 * f);
                p.rx() += unit * sin(f * 4 + i.seed) * 1.3;
                if (z > 25) {
                    double t = fmod(f + .5, 1.);
                    g->fillRect(QRectF(p.x() + unit * (3 * t - 1), p.y() - z * .74 * t - unit * 2,
                                       unit * (2 + t), unit * (2 + t)),
                                Color(211, 211, 202, int(88 * (1 - t))));
                }
                g->fillRect(QRectF(p.x() + unit * (4 * f - 1), p.y() - z * .85 * f - width, width, width),
                            Color(255, 244, 218, int(115 * (1 - f))));
            }
            continue;
        }
        const auto &a = *i.person;
        int from = a.id == w.controlled ? a.pos : a.prev;
        bool manual = a.id == w.controlled && controlPrev >= 0 && clock - controlTime < .11;
        if (manual)
            from = controlPrev;
        int dx = a.pos % w.n - from % w.n, dy = a.pos / w.n - from / w.n;
        bool moving =
            (dx || dy) && ((abs(dx) <= 1 && abs(dy) <= 1) || (abs(dx) + abs(dy) == 2 && w.pavedAt(a.pos)));
        int face = facing.value(a.id, 0);
        if (moving) {
            face = dx > 0 ? 1 : dx < 0 ? 3 : dy > 0 ? 0 : 2;
            facing.insert(a.id, face);
        }
        if (!moving && (a.act == Talking || (a.act == Working && a.taskEnd > w.day)) && a.goal >= 0 &&
            w.dist(a.pos, a.goal) == 1) {
            int x = a.goal % w.n - a.pos % w.n, y = a.goal / w.n - a.pos / w.n;
            face = x > 0 ? 1 : x < 0 ? 3 : y > 0 ? 0 : 2;
            facing.insert(a.id, face);
        }
        double phase = manual ? (clock - controlTime) / .11 : motionTime * 1.85;
        if (a.job == Child && a.act == Playing && moving) {
            phase *= 1.45;
            b.ry() -= s * .095 * abs(sin(phase * 3.14159));
        }
        if (a.act == Playing && w.map[a.pos].water() && !w.map[a.pos].road) {
            b.ry() += s * .26 + s * .045 * sin(motionTime * 5 + a.id);
            g->save();
            g->setClipRect(QRectF(b.x() - s, b.y() - s * 1.2, s * 2, s * .8), Qt::IntersectClip);
            stamp(art.character(a, face, 0), b, s, .91);
            g->restore();
            for (int j : {-1, 1})
                g->fillRect(QRectF(b.x() + s * (.33 * j - .18),
                                   b.y() - s * (.42 + .06 * sin(6 * motionTime + j)), s * .36, s * .05),
                            rgb(0xb7f7ee));
            actorHits.push_back({b, a.id, s});
            continue;
        }
        int pose = moving ? 1 + (int(phase * 8) + a.id) % 8 : 0;
        if (z > 8) {
            g->setPen(Qt::NoPen);
            g->setBrush(Color(31, 28, 45, 75));
            g->drawEllipse(b + QPointF(s * shade * .12, 0), s * (.28 + abs(shade) * .10), s * .094);
        }
        if (!moving && z > 12) {
            if (a.act == Resting)
                s *= .86 + .018 * sin(motionTime * 2.8 + a.id);
            else if (a.act == Talking)
                s *= 1. + .04 * sin(motionTime * 6 + a.id);
            else if (a.act == Working && a.taskEnd > w.day && a.goal >= 0)
                b.ry() += s * .047 * sin(motionTime * 8. + a.id);
        }
        if (z > 10 && a.job == Builder && a.act == Hauling && !a.amount) {
            g->fillRect(QRectF(b.x() - .54 * s, b.y() - .67 * s, .43 * s, .49 * s), rgb(0x784431));
            g->fillRect(QRectF(b.x() - .54 * s, b.y() - .59 * s, .43 * s, .10 * s), rgb(0xe5ab60));
        }
        if (z > 9)
            stamp(art.character(a, face, pose), b, s, .91);
        else
            stamp(art.folk[a.race][pose % 2], b, s, .89);
        if (z > 22 && !moving && a.id != w.controlled) {

            if (a.town >= 0 && a.act == Working && a.goal >= 0 && a.taskEnd > w.day &&
                w.dist(a.pos, a.goal) <= 1 &&
                (a.job != Builder || a.goal == w.towns[a.town].site || a.goal == w.lampTask(a.town) ||
                 std::any_of(w.spans.begin(), w.spans.end(), [&](auto &b) { return b.carrier == a.id; })) &&
                (a.job != Fisher || w.map[a.goal].road == 3) && (a.job != Logger || w.map[a.goal].tree()) &&
                (a.job != Miner || w.map[a.goal].qty || w.map[a.goal].h > 53)) {
                g->save();
                if ((face == 3) != (w.map[a.goal].road == 3 && (face == 1 || face == 3))) {
                    g->translate(2 * b.x(), 0);
                    g->scale(-1, 1);
                }
                double t = sin(motionTime * 8. + a.id);
                if (a.job == Builder || a.job == Miner)
                    t = 1 - 2 * pow((1 - t) * .5, 2);
                g->setPen(QPen(rgb(0x5d422e), max(1., z * .045)));
                auto hand = b + QPointF(s * .23, -s * .4);
                auto tip = hand + QPointF(s * .31, s * (.22 * t - .19));
                if (a.job == Fisher || a.job == Miner || a.job == Builder || a.job == Farmer ||
                    a.job == Logger || a.job == Maker) {
                    tip = hand + QPointF(s * (.43 + .06 * t), s * (.37 * t - .22));
                    g->setPen(QPen(rgb(0x392738), max(2., s * .105)));
                    g->drawLine(hand, tip);
                    g->setPen(QPen(rgb(0xd99b58), max(1., s * .055)));
                    g->drawLine(hand, tip);
                }
                if (a.job == Scholar || a.job == Doctor) {
                    double x = hand.x() + s * .02, y = hand.y() + s * t * .09;
                    g->fillRect(QRectF(x, y, s * .36, s * .28), rgb(a.job == Scholar ? 0x704139 : 0xe2e1cd));
                    if (a.job == Scholar) {
                        g->fillRect(QRectF(x, y, s * .33, s * .21), rgb(0xffedb5));
                        g->fillRect(QRectF(x + s * (.15 + .04 * t), y, s * .04, s * .22), rgb(0x866652));
                    } else {
                        g->fillRect(QRectF(x + s * .15, y + s * .04, s * .06, s * .2), rgb(0xc73542));
                        g->fillRect(QRectF(x + s * .08, y + s * .11, s * .2, s * .06), rgb(0xc73542));
                    }
                } else if (a.job == Fisher) {
                    QPointF end = hand + QPointF(.9 * s, -s * (.54 + .08 * t));
                    g->drawLine(hand, end);
                    g->setPen(QPen(rgb(0xc9d9c7), 1));
                    g->drawLine(end, b + QPointF(s * 1.18, 0));
                } else if (a.job == Maker) {
                    g->fillRect(QRectF(tip.x() - .12 * s, tip.y(), s * .26, s * .13), rgb(0x8094ac));
                    g->fillRect(QRectF(b.x() + s * .36, b.y() - s * .19, s * .37, s * .12), rgb(0x46445d));
                    if (t > .75)
                        g->fillRect(QRectF(tip.x() + s * .16, tip.y() - .1 * s, .06 * s, .06 * s), gold());
                } else if (a.job == Trader) {
                    g->fillRect(QRectF(tip.x() - s * .12, tip.y(), s * .24, s * .18), rgb(0xb77345));
                    g->fillRect(QRectF(tip.x(), tip.y(), s * .04, s * .18), gold());
                } else if (a.job == Farmer) {
                    g->fillRect(QRectF(tip.x() - .12 * s, tip.y(), .29 * s, .055 * s), rgb(0x3c2b32));
                    for (int i = 0; i < 3; i++)
                        g->fillRect(QRectF(tip.x() + (i - 1) * s * .095, tip.y(), s * .035, s * .14), gold());
                } else if (a.job == Logger || a.job == Miner || a.job == Builder) {
                    g->fillRect(QRectF(tip.x() - s * .12, tip.y(), s * .24, s * (a.job == Miner ? .05 : .1)),
                                muted());
                    if (a.job == Logger) {
                        g->fillRect(QRectF(tip.x(), tip.y() - .05 * s, s * .19, s * .25), rgb(0xe4eced));
                        g->fillRect(QRectF(tip.x() + .14 * s, tip.y() - .06 * s, s * .06, s * .29),
                                    rgb(0x637b8e));
                    } else if (a.job == Miner) {
                        for (int j : {-1, 1})
                            for (int k = 0; k < 4; k++)
                                g->fillRect(QRectF(tip.x() + j * k * .065 * s, tip.y() + k * k * .012 * s,
                                                   .085 * s, .07 * s),
                                            rgb(0xc4def1));
                    } else {
                        g->fillRect(QRectF(tip.x() - .17 * s, tip.y() - .05 * s, s * .34, s * .18),
                                    rgb(0x474259));
                        g->fillRect(QRectF(tip.x() - .16 * s, tip.y() - .04 * s, s * .32, s * .07),
                                    rgb(0xcecad1));
                    }
                }
                g->restore();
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
        if (opt.fx && moving && z > 18 && w.map[a.pos].road == 1) {
            double f = fmod(phase * 2, 1.);
            g->fillRect(QRectF(b.x() - dx * z * .32, b.y() - z * .18 * f, z * .1, z * .1),
                        Color(255, 221, 162, int(125 * (1 - f))));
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
}
