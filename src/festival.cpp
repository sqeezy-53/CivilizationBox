#include "game.h"
void Game::observe(int i) {
    choose(Look);
    watchWar = i;
    cinema = false;
    viewMode = 0;
    layer = 0;
    refresh();
    auto &c = w.wars[i];
    focus(c.end < 0 && c.grove >= 0 ? c.grove : w.towns[c.a].pos, 46);
}
void Game::camera(double dt) {
    if (cinema && clock >= cut) {
        cut = clock + 8;
        int p = -1;
        following = false;
        int mode = scene++ % 4;
        if (mode == 0)
            for (auto &c : w.wars)
                if (c.end < 0) {
                    p = c.grove;
                    break;
                }
        if (mode == 2)
            for (auto &l : w.links)
                if (l.sea && l.leg >= 0 && l.leg < int(l.route.size())) {
                    p = l.route[l.leg];
                    break;
                }
        if (mode == 3 && !w.people.empty()) {
            selected = w.people[hash32(scene) % w.people.size()].id;
            following = true;
            target = 40;
        } else if (p < 0 && !w.towns.empty())
            p = w.towns[(scene / 4 + mode) % w.towns.size()].pos;
        if (p >= 0) {
            scenePoint = p;
            target = mode == 0 ? 43 : mode == 2 ? 17 : 28;
            if (scene == 1)
                focus(p, target);
        }
    }
    if (cinema && !following && scenePoint >= 0) {
        double ease = 1 - exp(-dt * 2.);
        cx += (scenePoint % w.n + .5 - cx) * ease;
        cy += (scenePoint / w.n + .5 - cy) * ease;
    }
    if (watchWar < 0 || watchWar >= int(w.wars.size()) || following)
        return;
    auto &c = w.wars[watchWar];
    int p = viewMode == 2 ? w.towns[c.b].pos : viewMode == 1 || c.end >= 0 ? w.towns[c.a].pos : c.grove;
    if (p < 0)
        return;
    double f = min(1., dt * 5);
    cx += (p % w.n + .5 - cx) * f;
    cy += (p / w.n + .5 - cy) * f;
}
void Game::story() {
    if (pickRealm >= 0) {
        text({sw / 2 - 160, 90, 320, 36},
             pickRealm ? tr2("Выберите вторую державу", "Pick second realm")
                       : tr2("Выберите первую державу", "Pick first realm"),
             18, gold());
        return;
    }
    if (watchWar < 0 || watchWar >= int(w.wars.size())) {
        if (!compact && !layer && !w.controlled) {
            int id = -1;
            for (int j = int(w.wars.size()) - 1; j >= 0 && w.wars[j].start >= w.day - 180; j--)
                if (w.wars[j].end < 0) {
                    id = j;
                    break;
                }
            if (id >= 0)
                btn({15, 128, 190, 35}, tr2("✦ Наблюдать", "✦ Watch"), [this, id] { observe(id); }, true);
        }
        return;
    }
    auto &c = w.wars[watchWar];
    double y = layer ? 202 : 135;
    block({15, y, 316, 176});
    text({22, y + 6, 302, 28}, w.title(c.a) + "   ✦   " + w.title(c.b), 17, gold(), Qt::AlignCenter, true);
    text(
        {22, y + 34, 302, 25},
        word("Воля игрока|Спор за земли|Дефицит|Отделение", "Decree|Territory|Shortage|Secession", c.reason) +
            "  ·  " + num((c.end < 0 ? w.day : c.end) - c.start) + tr2(" дн.", " days"),
        14, muted());
    text({22, y + 59, 302, 25},
         (c.end < 0 ? relation(AtWar) : relation(Truce)) + "   ·   " + resource(Food) + " −" + num(c.expense),
         15, mint());
    for (int i = 0; i < 3; i++)
        btn(
            {23 + i * 101., y + 90, 96, 34}, i ? w.title(i == 1 ? c.a : c.b) : tr2("Встреча", "Meet"),
            [this, i] {
                choose(Look);
                viewMode = i;
                target = i ? 24 : 46;
            },
            viewMode == i, "", 13);
    btn(
        {23, y + 130, 120, 34}, tr2("Участник", "Citizen"),
        [this] {
            auto &c = w.wars[watchWar];
            for (int id : c.ids)
                if (w.person(id)) {
                    selected = id;
                    inspect = Citizen;
                    following = true;
                    target = 55;
                    return;
                }
        },
        false, "", 14);
    btn({150, y + 130, 95, 34}, tr2("Архив", "Archive"), [this] {
        desk = 2;
        setPage(Council);
    });
    btn({252, y + 130, 70, 34}, "Esc", [this] {
        watchWar = -1;
        following = false;
    });
}
void Game::banners() {
    double z = zoom;
    for (auto it = w.wars.rbegin(); it != w.wars.rend() && it->start >= w.day - 180; it++) {
        auto &c = *it;
        double t = w.day + clamp(acc, 0., 1.) - c.start;
        bool peace = c.end >= 0;
        if (peace && w.day - c.end > 12)
            continue;
        auto mid = screen(c.grove < 0 ? w.towns[c.a].pos : c.grove);
        g->save();
        auto cloth = [&](QPointF p, int i, double size) {
            g->save();
            g->translate(p);
            g->scale(size / 30, size / 30);
            g->fillRect(QRectF(-2, -56, 4, 56), rgb(0x342638));
            g->fillRect(QRectF(-1, -55, 1, 55), gold());
            auto col = flag(w.color(i));
            for (int k = 0; k < 13; k++) {
                int y = int(3 * sin(t * .9 + k * .38));
                g->fillRect(QRectF(k * 2, y - 54, 2, 20 - abs(6 - k)), k % 4 == 0 ? col.darker(110) : col);
            }
            text({1, -56, 22, 22}, QString("♛◆✦♜").mid(w.towns[i].crest, 1), 16, rgb(0x192139));
            g->restore();
        };
        for (int id : {c.a, c.b}) {
            auto p = screen(w.towns[id].pos);
            cloth(p, id, clamp(z * 1.6, 20., 50.));
            if (peace)
                text({p.x() - 76, p.y() - 113, 152, 29}, tr2("✦ Мир", "✦ Peace"), 18, gold());
        }
        if (peace) {
            for (int id : c.ids)
                if (auto *a = w.person(id)) {
                    auto p = residentPoint(*a);
                    for (int k = 0; k < 5; k++)
                        g->fillRect(QRectF(p.x() + sin(t + k * 4) * z * .48,
                                           p.y() - z * (1 + fmod(t * .18 + k * .23, 1.)), 4, 4),
                                    k % 2 ? mint() : gold());
                }
            g->restore();
            continue;
        }
        if (z < 9) {
            for (int j : {0, 1}) {
                auto p = mid + QPointF(j ? 13 : -23, 10);
                cloth(p, j ? c.b : c.a, 21);
            }
            if (page == Play)
                area(
                    {mid.x() - 28, mid.y() - 38, 62, 54}, [this, i = int(&c - w.wars.data())] { observe(i); },
                    tr2("Наблюдать", "Watch"));
        }
        if (z >= 5) {
            auto rune = [&](QPointF p, double r, Color col) {
                g->setPen(QPen(col, max(1., z * .04)));
                g->setBrush(Color(26, 35, 62, 65));
                g->drawEllipse(p, r, r * .49);
                for (int k = 0; k < 12; k++) {
                    double a = k * .5236 + t * .11;
                    g->fillRect(QRectF(p.x() + r * cos(a) - 2, p.y() + r * .49 * sin(a) - 2, 4, 4), col);
                }
            };
            rune(mid, z * (1.2 + .08 * sin(t * 2)), gold());
            for (int j = 0; j < 16; j++) {
                auto *a = w.person(c.ids[j]);
                if (!a)
                    continue;
                int side = j / 8, id = side ? c.b : c.a, sign = side ? -1 : 1;
                Color col = flag(w.color(id));
                auto p = residentPoint(*a);
                if (!QRectF(-100, -100, sw + 200, sh + 200).contains(p))
                    continue;
                bool move = a->prev != a->pos, rest = a->act == Resting;
                double beat = fmod(t * .27 + j * .36, 1.), bounce = rest ? .04 : move ? .12 : .17;
                double s = z * 1.19;
                g->save();
                g->translate(p);
                g->scale(sign * s / 24, s / 24);
                g->setPen(Qt::NoPen);
                g->setBrush(Color(20, 24, 46, 99));
                g->drawEllipse(QRectF(-9, -2, 18, 5));
                g->translate(0, rest ? 2 : -abs(sin(t * 3 + j)) * bounce * 18);
                auto rect = [&](int x, int y, int w, int h, Color q) { g->fillRect(QRectF(x, y, w, h), q); };
                Color ink = rgb(0x211c33);
                for (int k = 0; k < 7; k++) {
                    int h = int(sin(k * .68 + t * 2 + j) * 2);
                    rect(-6 - k, -15 + h, 2, 12 - k, ink);
                    rect(-6 - k, -14 + h, 2, 10 - k, col.darker(130));
                }
                g->drawImage(QRectF(-12, -26, 24, 28),
                             art.character(*a, 1, move ? 1 + int(t * 8 + j) % 8 : 0));
                rect(-6, -13, 13, 4, ink);
                rect(-5, -13, 12, 3, col);
                rect(2, -11, 5, 5, col.darker(125));
                rect(3, -10, 2, 2, gold());
                rect(-7, -23, 14, 3, ink);
                rect(-6, -23, 12, 2, col);
                rect(-6, -26, 3, 4, col);
                rect(-8, -27, 4, 2, gold());
                if (!rest && !move) {
                    int lift = int(4 * sin(beat * 6.28));
                    rect(6, -11 + lift, 5, 4, ink);
                    rect(7, -10 + lift, 4, 2, col);
                    rect(10, -12 + lift, 3, 3, gold());
                }
                g->restore();
                if (j % 8 == 0 && z >= 9)
                    cloth(p - QPointF(sign * z * .58, 0), id, z * 1.12);
                if (!move && !rest && t > 8 && opt.fx) {
                    auto loc = p * (1 - beat) + mid * beat + QPointF(0, -z * (.6 + sin(beat * 3.14) * 1.25));
                    double d = max(2., z * .12);
                    for (int k = 1; k <= 5; k++) {
                        auto trail = loc + (p - mid) * (.018 * k) + QPointF(0, -z * .32 * k * .18);
                        double r = d * (1. - k * .15);
                        g->fillRect(QRectF(trail.x() - r, trail.y() - r, r * 2, r * 2), col);
                    }
                    g->fillRect(QRectF(loc.x() - d, loc.y() - d, 2 * d, 2 * d), col);
                    g->fillRect(QRectF(loc.x() - .4 * d, loc.y() - .4 * d, d, d), Qt::white);
                }
                actorHits.push_back({p, a->id, s});
            }
            for (int k = 0; k < 14; k++) {
                double a = k * .449 + t * .13, r = z * (.26 + fmod(t * .5 + k * .19, 1.));
                g->fillRect(QRectF(mid.x() + cos(a) * r, mid.y() + sin(a) * r - z * .75, z * .09, z * .09),
                            k % 2 ? gold() : mint());
            }
            // The crystal fills with the two realms' colours on alternating beats.
            if (z >= 9) {
                auto center = mid + QPointF(0, -z * (1.05 + .14 * sin(t * .8)));
                double unit = z / 20;
                for (int y = -11; y <= 11; ++y) {
                    int r = 1 + (11 - abs(y)) * 2 / 3;
                    auto x = center.x(), top = center.y() + y * unit;
                    g->fillRect(QRectF(x - (r + 1) * unit, top, 2 * (r + 1) * unit, unit + 1), rgb(0x302344));
                    for (int side : {-1, 1}) {
                        Color c1 = flag(w.color(side < 0 ? c.a : c.b));
                        g->fillRect(
                            QRectF(x + (side < 0 ? -r * unit : 0), top, r * unit, unit + 1),
                            blend(c1, Qt::white, clamp(.24 + .20 * sin(t * .68 + y * .34 + side), 0., 1.)));
                    }
                    if (abs(y) < 7)
                        g->fillRect(QRectF(x - unit, top, unit * 2, unit + 1), Qt::white);
                }
                if (opt.fx) {
                    double cycle = fmod(t * .16, 1.);
                    auto hue = flag(w.color(int(t * .16) % 2 ? c.a : c.b));
                    hue.setAlpha(int(220 * (1 - cycle)));
                    g->setPen(QPen(hue, max(1., z * .07)));
                    g->setBrush(Qt::NoBrush);
                    g->drawEllipse(mid, z * (1 + cycle * 3), z * (.48 + cycle * 1.44));
                }
            }
        }
        g->restore();
    }
}
