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
    if (viewMode >= 3 || (viewMode == 0 && w.day - c.start < 21 && c.end < 0)) {
        int group = armyPoint(c, viewMode == 4);
        if (group >= 0)
            p = group;
        else if (viewMode == 4)
            p = w.towns[c.b].pos;
    }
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
    block({15, y, 316, viewMode >= 3 ? 292. : 218.});
    text({22, y + 6, 302, 28}, party(watchWar, 0) + "   ✦   " + party(watchWar, 1), 17, gold(),
         Qt::AlignCenter, true);
    text(
        {22, y + 34, 302, 25},
        word("Воля игрока|Спор за земли|Дефицит|Отделение", "Decree|Territory|Shortage|Secession", c.reason) +
            "  ·  " + num((c.end < 0 ? w.day : c.end) - c.start) + tr2(" дн.", " days"),
        14, muted());
    text({22, y + 59, 302, 25}, settlement(watchWar), 15, mint());
    for (int i = 0; i < 3; i++)
        btn(
            {23 + i * 101., y + 90, 96, 34}, i ? w.towns[i == 1 ? c.a : c.b].name : tr2("Встреча", "Meet"),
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
            for (int j = 0; j < 16; j++) {
                int id = c.ids[(j + (viewMode == 4 ? 8 : 0)) % 16];
                if (w.person(id)) {
                    selected = id;
                    inspect = Citizen;
                    following = true;
                    target = 55;
                    return;
                }
            }
        },
        false, "", 14);
    btn({150, y + 130, 95, 34}, tr2("Итоги", "Details"), [this] { openTreaty(watchWar); });
    for (int side : {0, 1})
        g->fillRect(QRectF(21 + side * 299., y + 11, 5, 16), flag(w.color(side ? c.b : c.a)));
    for (int side : {0, 1}) {
        int count = 0;
        QStringList names;
        for (int j = side * 8; j < side * 8 + 8; j++)
            if (w.person(c.ids[j]) &&
                (c.end < 0 ? w.delegates : w.returning).value(c.ids[j], -1) == watchWar * 16 + j) {
                count++;
                names << unit(j);
            }
        btn(
            {23 + side * 152., y + 170, 147, 34},
            tr2("Отряд ", "Company ") + num(side + 1) + "  ·  " + num(count),
            [this, side] {
                following = false;
                viewMode = 3 + side;
                target = 36;
            },
            viewMode == 3 + side, tr2("Следить · ", "Follow · ") + w.title(side ? c.b : c.a), 14);
        if (viewMode == 3 + side) {
            int age = w.day - c.start;
            text({23, y + 205, 298, 26},
                 w.title(side ? c.b : c.a) + "  ·  " +
                     word("Сбор|Поход|Сражение|Возвращение|Мир", "Gathering|March|Battle|Returning|Peace",
                          c.end >= 0 ? (count ? 3 : 4)
                          : age < 5  ? 0
                          : age < 21 ? 1
                                     : 2),
                 15, gold());
            for (int line = 0; line < 2; line++)
                text({23, y + 231 + 24 * line, 298, 23}, names.mid(line * 4, 4).join(" · "), 12, mint());
        }
    }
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
        if (peace && w.day - c.end >= 16)
            continue;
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
        int index = int(&c - w.wars.data());
        for (int side : {0, 1}) {
            int realm = side ? c.b : c.a;
            auto color = flag(w.color(realm));
            int center = armyPoint(c, side);
            if (center < 0)
                continue;
            if (z < 9) {
                auto pt = screen(center) + QPointF(side ? 5 : -14, 4);
                cloth(pt, realm, 21);
                if (page == Play)
                    area(
                        {pt.x() - 4, pt.y() - 40, 26, 44},
                        [this, index, side] {
                            observe(index);
                            viewMode = 3 + side;
                        },
                        tr2("Следить за отрядом", "Follow company"));
                continue;
            }
            for (int j = side * 8; j < (side + 1) * 8; j++) {
                int id = c.ids[j];
                if ((peace ? w.returning : w.delegates).value(id, -1) != index * 16 + j)
                    continue;
                auto *a = w.person(id);
                if (!a)
                    continue;
                double f = clamp(acc, 0., 1.);
                auto p = screen(a->prev) * (1 - f) + screen(a->pos) * f;
                if (p.x() < -3 * z || p.y() < -3 * z || p.x() > sw + 3 * z || p.y() > sh + 3 * z)
                    continue;
                int role = World::role(j);
                bool walking = a->pos != a->prev, engaged = !peace && t >= 21 && a->act == Working;
                double beat = t * 1.35 + j * 2.7, swing = max(0., sin(beat)), s = max(z, 15.);
                int face = !engaged && walking && a->prev % w.n != a->pos % w.n
                               ? (a->pos % w.n > a->prev % w.n ? 1 : -1)
                               : (side ? -1 : 1);
                if (w.map[a->pos].water())
                    g->drawImage(QRectF(p.x() - .68 * s, p.y() - .8 * s, 1.36 * s, 1.36 * s), art.ship);
                actorHits.push_back({p, id, s});
                g->save();
                g->translate(p);
                g->scale(face * s / 24, s / 24);
                auto box = [&](int x, int y, int width, int h, Color col) {
                    g->fillRect(QRect(x, y, width, h), col);
                };
                auto ink = rgb(0x242033), steel = rgb(0x93afc3), light = rgb(0xe4eff1), wood = rgb(0x92512c),
                     skin = rgb(0xf8ba84);
                box(-9, -2, 18, 4, Color(22, 20, 36, 90));
                int step = walking ? qRound(3 * sin(beat * 2)) : 0;
                for (int k : {-1, 1})
                    box(k * (4 + step) - 2, -6, 5, 6, ink);
                if (walking)
                    box(-10 - step, -2, 3, 2, rgb(0xe2be81));
                g->translate(engaged ? 2 * swing : 0, walking ? -abs(step) * .6 : a->act == Resting ? 2 : 0);
                box(-7, -16, 13, 12, ink);
                box(-6, -15, 11, 9, color);
                box(-5, -15, 3, 8, color.lighter(145));
                box(-6, -9, 11, 2, ink);
                box(0, -9, 3, 2, gold());
                box(-6, -24, 13, 10, ink);
                box(-3, -22, 9, 7, skin);
                box(3, -20, 2, 3, ink);
                box(-7, -25, 13, 5, ink);
                box(-5, -26, 9, 3, ink);
                Color cap = role == 1 ? color : role == 6 ? gold() : steel;
                box(-5, -24, 10, 4, cap);
                box(-3, -25, 6, 2, cap);
                box(-6, -22, 14, 2, cap);
                box(-5, -21, 3, 5, cap);
                box(-3, -24, 3, 2, light);
                if (role == 4 || role == 6) {
                    box(-3, -29, 5, 4, color);
                    box(-8, -29, 6, 3, color);
                    box(-9, -27, 3, 4, color);
                }
                if (role == 5) {
                    box(6, -46, 2, 44, ink);
                    box(6, -47, 2, 3, gold());
                    for (int k = 0; k < 16; k++) {
                        int h = -43 + qRound(2 * sin(t * .9 + k * .35));
                        box(5 - k, h, 1, 14 - k / 4, color.darker(k % 5 ? 100 : 125));
                        if (abs(k - 7) < 4)
                            box(5 - k, h + 3 + abs(k - 7), 1, 7 - 2 * abs(k - 7), gold());
                    }
                } else if (role == 1) {
                    int pull = engaged ? qRound(swing * 6) : 0;
                    for (int k = -10; k <= 10; k++) {
                        box(13 - k * k / 19, k - 13, 2, 1, wood);
                        box(8 - pull + pull * abs(k) / 10, k - 13, 1, 1, light);
                    }
                    box(3 - pull, -13, 15, 1, ink);
                    box(16 - pull, -14, 3, 3, steel);
                    if (engaged) {
                        double u = fmod(t * .22 + j * .1, 1.);
                        int x = qRound(16 + u * max(8, abs(a->pos % w.n - c.grove % w.n) * 36 - 14)),
                            y = qRound(-13 - 17 * sin(u * 3.14159));
                        box(x, y, 10, 1, ink);
                        box(x + 9, y - 1, 3, 3, light);
                    }
                } else {
                    g->save();
                    g->translate(7, -11);
                    g->rotate(engaged ? 10 + 88 * swing : 16);
                    if (role == 2 || role == 4) {
                        box(-1, -18, 2, 27, wood);
                        box(-2, -21, 4, 5, steel);
                        box(-1, -24, 2, 5, light);
                    } else {
                        box(-2, -16, 4, 16, ink);
                        box(-1, -16, 2, 13, light);
                        box(-4, -4, 8, 2, gold());
                    }
                    g->restore();
                    if (role == 3 || role == 0 || role == 4) {
                        int h = role == 3 ? 15 : 10;
                        box(-5, -15, 11, h, ink);
                        box(-4, -14, 9, h - 2, steel);
                        box(-3, -13, 7, h - 4, color.darker(123));
                        box(0, -12, 1, h - 6, gold());
                        box(-2, -11, 5, 1, gold());
                    }
                    if (engaged && swing > .94) {
                        box(19, -8, 6, 2, light);
                        box(21, -10, 2, 6, gold());
                    }
                }
                box(5, -13, 4, 4, skin);
                g->restore();
            }
        }
        g->restore();
    }
}
QString Game::unit(int j) const {
    return word("Мечник|Лучник|Копейщик|Щитоносец|Стражник|Знаменосец|Командир",
                "Swordsman|Archer|Spearman|Shield bearer|Guard|Standard bearer|Captain", World::role(j));
}
int Game::armyPoint(const Campaign &c, int side) {
    int x = 0, y = 0, count = 0;
    for (int j = side * 8; j < side * 8 + 8; j++) {
        int id = c.ids[j];
        if ((c.end < 0 ? w.delegates : w.returning).value(id, -1) != int(&c - w.wars.data()) * 16 + j)
            continue;
        if (auto *a = w.person(id)) {
            x += a->pos % w.n;
            y += a->pos / w.n;
            count++;
        }
    }
    return count ? w.at(x / count, y / count) : -1;
}
