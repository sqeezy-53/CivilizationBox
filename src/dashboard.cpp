#include "game.h"
void Game::emblem(QRectF r, int kind) {
    g->save();
    g->translate(r.topLeft());
    g->scale(r.width() / 20, r.height() / 20);
    g->setPen(Qt::NoPen);
    auto bar = [&](int x, int y, int w, int h, int c) { g->fillRect(QRectF(x, y, w, h), rgb(c)); };
    auto poly = [&](std::initializer_list<QPoint> line, int c) {
        g->setBrush(rgb(c));
        g->drawPolygon(QPolygon(line));
    };
    switch (kind) {
    case 0:
        for (int y : {14, 10, 6})
            poly({{1, y}, {10, y - 4}, {19, y}, {10, y + 4}}, y == 6    ? 0x82e0ba
                                                              : y == 10 ? 0x458aa3
                                                                        : 0x506293);
        break;
    case 1:
        bar(2, 3, 16, 15, 0x985e49);
        bar(3, 2, 6, 14, 0xffdb9c);
        bar(11, 2, 6, 14, 0xfff1c5);
        for (int y : {5, 8, 11}) {
            bar(4, y, 4, 1, 0xc58a5d);
            bar(12, y, 4, 1, 0xc58a5d);
        }
        bar(13, 1, 2, 6, 0xe66b58);
        break;
    case 2:
        bar(2, 10, 4, 7, 0x57aba9);
        bar(8, 6, 4, 11, 0x81dca7);
        bar(14, 2, 4, 15, 0xf6c76b);
        bar(2, 10, 4, 2, 0xa0e8fc);
        bar(8, 6, 4, 2, 0xc3ffda);
        bar(14, 2, 4, 2, 0xffe6a8);
        break;
    case 3:
        bar(3, 4, 14, 2, 0xe0ae66);
        bar(9, 2, 2, 15, 0xffdf8e);
        bar(6, 16, 8, 2, 0xe0ae66);
        for (int x : {4, 16}) {
            bar(x, 6, 1, 5, 0xf2cc9c);
            bar(x - 3, 11, 7, 1, 0xffdf8e);
            bar(x - 2, 12, 5, 2, 0xe3984d);
        }
        break;
    case 4:
        bar(2, 2, 16, 16, 0x6292cc);
        bar(2, 2, 3, 16, 0x4974ad);
        bar(6, 2, 8, 6, 0xd3eff6);
        bar(11, 3, 2, 4, 0x315379);
        bar(5, 11, 10, 7, 0xdef1ed);
        bar(7, 13, 6, 1, 0x7394a6);
        bar(7, 15, 4, 1, 0x7394a6);
        break;
    case 5:
        for (int j = 0; j < 8; j++) {
            g->translate(10, 10);
            g->rotate(45);
            g->translate(-10, -10);
            bar(8, 1, 4, 5, 0xa6b8cf);
        }
        g->setBrush(rgb(0xbcd1df));
        g->drawEllipse(QRectF(3, 3, 14, 14));
        g->setBrush(rgb(0x263953));
        g->drawEllipse(QRectF(7, 7, 6, 6));
        break;
    case 6:
        poly({{1, 7}, {4, 4}, {8, 4}, {10, 6}, {12, 4}, {16, 4}, {19, 7}, {19, 11}, {10, 19}, {1, 11}},
             0xe26364);
        bar(4, 6, 3, 2, 0xffb7a0);
        break;
    case 7:
        poly({{9, 1}, {16, 1}, {11, 8}, {17, 8}, {5, 19}, {8, 11}, {3, 11}}, 0xffc963);
        break;
    case 8:
        bar(9, 2, 2, 16, 0xd59344);
        for (int y : {4, 8, 12}) {
            bar(4, y, 4, 3, 0xfac978);
            bar(12, y - 2, 4, 3, 0xffdc89);
        }
        break;
    case 9:
        g->setBrush(rgb(0x83dbc1));
        g->drawEllipse(QRect(2, 2, 16, 16));
        bar(6, 7, 2, 3, 0x214350);
        bar(12, 7, 2, 3, 0x214350);
        bar(7, 13, 6, 1, 0x214350);
        bar(6, 12, 1, 1, 0x214350);
        bar(13, 12, 1, 1, 0x214350);
        break;
    case 10:
        for (int j = 0; j < 8; j++) {
            g->translate(10, 10);
            g->rotate(45);
            g->translate(-10, -10);
            bar(9, 0, 2, 3, 0xffcf72);
        }
        g->setBrush(gold());
        g->drawEllipse(QRect(5, 5, 10, 10));
        break;
    case 11:
        bar(2, 7, 16, 5, 0xbfdce7);
        bar(5, 4, 9, 5, 0xe3f6f7);
        for (int x : {4, 9, 14})
            bar(x, 14, 2, 4, 0x68bde7);
        break;
    }
    g->restore();
}
void Game::dashboard() {
    const double left = 14;
    block({left, 13, 342, 62});
    QRectF brand(left + 6, 19, 49, 49);
    box(brand, brand.contains(mouse) ? rgb(0x3e5366) : rgb(0x22334b), 8);
    icon(brand.adjusted(6, 5, -6, -5), art.logo);
    area(brand, [this] { setPage(Menu); }, tr2("Меню  ·  Esc", "Menu  ·  Esc"));
    text({left + 67, 17, 179, 26},
         tr2("Год ", "Year ") + num(w.day / Year + 1) + "   ·   " + season() + " " + num(w.day % 12 + 1) +
             "/12",
         15, gold(), Qt::AlignLeft | Qt::AlignVCenter, true);
    emblem({left + 67, 46, 16, 16}, w.weather == 1 || w.weather == 4 || w.weather == 2 ? 11 : 10);
    text({left + 89, 40, 145, 27},
         climate() + " · " + (rate ? QString::number(speeds[rate]) + "×" : tr2("Пауза", "Paused")), 13,
         muted(), Qt::AlignLeft | Qt::AlignVCenter);
    area(
        {left + 62, 17, 168, 50}, [] {},
        tr2("День ", "Day ") + num(w.day % Year + 1) + "/48  ·  " + tr2("Зерно ", "Seed ") +
            QString::number(w.cfg.seed));
    QRectF pop(left + 236, 20, 98, 47);
    box(pop, rgb(0x203046), 7, pop.contains(mouse) ? gold() : rgb(0x324358));
    icon({pop.x() + 6, pop.y() + 7, 25, 32}, art.folk[0][0]);
    text(pop.adjusted(30, 0, -2, -13), num(w.people.size()), 16, mint(), Qt::AlignCenter, true);
    int cities = 0;
    for (auto &t : w.towns)
        cities += t.count > 0;
    text(pop.adjusted(29, 22, -2, -1), tr2("Городов ", "Towns ") + num(cities), 11, muted());
    area(pop, [this] { setPage(Stats); }, metric(0));
    double span = min(462., sw - 771.), tx = (sw - span) / 2 - 21;
    block({tx, 13, span, 62});
    double slot = (span - 14) / 9;
    int index = 0;
    for (int i : {0, 8, 1, 2, 3, 4, 5, 6, 7}) {
        QRectF r(tx + 7 + index++ * slot, 22, slot - 2, 41);
        bool on = rate == i;
        if (on || r.contains(mouse))
            box(r, on ? (i ? rgb(0x23584f) : rgb(0x6a4832)) : rgb(0x2a405a), 7,
                on ? (i ? mint() : gold()) : muted());
        if (!i) {
            for (int k : {-1, 1})
                g->fillRect(QRectF(r.center().x() + k * 5 - 2, r.center().y() - 8, 4, 16), gold());
        } else
            text(r, QString::number(speeds[i]) + "×", i == 8 ? 13 : 15, on ? mint() : rgb(0xedefed),
                 Qt::AlignCenter, true);
        area(
            r, [this, i] { speed(i); },
            i ? QString::number(speeds[i]) + "× · " + tr2("Год за ", "Year in ") +
                    QString::number(yearSeconds / speeds[i], 'g', 4) + tr2(" с · Клавиша ", " s · Key ") +
                    num(i)
              : tr2("Пауза · Пробел для паузы и продолжения", "Pause · Space to pause or resume"));
    }
    for (int j = 0; j < 48; j++)
        g->fillRect(QRectF(tx + 9 + (span - 16) / 48 * j, 68, (span - 16) / 48 - 1, 2.4),
                    j <= w.day % Year ? array<Color, 4>{mint(), gold(), rgb(0xff8966), rgb(0x9bdcff)}[j / 12]
                                      : rgb(0x354459));
    double right = sw - 399;
    block({right, 13, 385, 62});
    for (int i = 0; i < 6; i++) {
        int p = array<int, 6>{Layers, Journal, Stats, RulesPage, Saves, Settings}[i];
        QRectF r(right + 6 + i * 62.5, 18, 60, 51);
        bool hot = r.contains(mouse);
        if (hot || (!i && layer))
            box(r, rgb(0x293f56), 6, hot ? gold() : mint());
        emblem({r.center().x() - 11, 22, 22, 22}, i);
        auto label = word("Слои|Вести|График|Законы|Слоты|Опции", "Layers|Log|Stats|Rules|Saves|Options", i);
        text(r.adjusted(0, 27, 0, 0), label, 13, hot ? gold() : rgb(0xe2ebec), Qt::AlignCenter, true);
        area(
            r, [this, p] { setPage(p); },
            word("Слои карты|Летопись мира|Статистика|Правила мира|Сохранить или загрузить мир|Настройки",
                 "Layers|Chronicle|Statistics|Rules|Save and load|Settings", i));
    }
}
void Game::peek() {
    if (!opt.tips || tool != Look || covered(mouse) || w.controlled || painting || panning || zoom < 10)
        return;
    auto *a = w.person(hoverCitizen());
    if (!a || (inspect == Citizen && selected == a->id))
        return;
    auto pt = residentPoint(*a);
    g->setPen(QPen(mint(), 1.7));
    g->setBrush(Qt::NoBrush);
    g->drawEllipse(pt, zoom * .38, zoom * .15);
    if (clock - hoverStart < .14)
        return;
    QRectF r(clamp(mouse.x() + 18, 10., sw - 234), clamp(mouse.y() - 71, 83., sh - 87), 224, 60);
    box(r, Color(13, 25, 41, 245), 8, mint());
    icon({r.x() + 5, r.y() + 4, 43, 51}, art.character(*a, 0, 0));
    text(r.adjusted(54, 4, -6, -30), w.pname(a->id, a->race, a->family), 15, gold(),
         Qt::AlignLeft | Qt::AlignVCenter, true);
    text(r.adjusted(54, 26, -5, -3), job(a->job) + "  ·  " + num((w.day - a->born) / Year), 14, muted(),
         Qt::AlignLeft | Qt::AlignVCenter);
}
