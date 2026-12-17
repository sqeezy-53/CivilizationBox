#include "game.h"
QString Game::relation(int i) const {
    return word("Нейтралитет|Мир|Дружба|Союз|Напряжение|Соперничество|Война|Перемирие",
                "Neutral|Peace|Friendship|Alliance|Tension|Rivalry|War|Truce", i);
}
Color Game::treatyColor(int i) const {
    return rgb(
        array<int, 8>{0xa4b4c8, 0x68bddd, 0x91dc99, 0x39e4bd, 0xf6b866, 0xf78044, 0xff5669, 0xc0a1ff}[i]);
}
void Game::diplomacy() {
    double x = panel.left() + 30, y = panel.top() + 86;
    vector<int> ids;
    for (int i = 0; i < int(w.towns.size()); i++)
        if (w.sovereign(i))
            ids.push_back(i);
    auto next = [&](int i) {
        auto j = std::find(ids.begin(), ids.end(), i);
        return j == ids.end() || ++j == ids.end() ? ids.front() : *j;
    };
    if (!ids.empty()) {
        if (!w.sovereign(realmA))
            realmA = ids.front();
        if (!w.sovereign(realmB) || realmA == realmB)
            realmB = next(realmA);
    }
    for (int j = 0; j < 5; j++)
        btn(
            {x + j * 177, y, 171, 37},
            word("Отношения|Матрица|Войны|Законы|Время", "Relations|Matrix|Wars|Laws|Time", j),
            [this, j] {
                desk = j;
                scroll = 0;
            },
            desk == j);
    y += 54;
    auto label = [&](QRectF r, QString s, Color c) {
        text(r, s, 16, c, Qt::AlignVCenter | Qt::AlignLeft, true);
    };
    if (desk == 4) {
        text({x, y + 40, 880, 45},
             tr2("Пропустить годы  ·  каждый день будет рассчитан",
                 "Advance years  ·  every day is simulated"),
             20, gold());
        for (int j = 0; j < 5; j++) {
            int years = array<int, 5>{1, 10, 50, 100, 0}[j];
            btn({x + 177 * j, y + 112, 168, 55}, years ? num(years) : tr2("Свой срок", "Custom"),
                [this, years] {
                    int span = years;
                    if (!span) {
                        QString s;
                        edit(tr2("Лет (1–5000)", "Years (1–5000)"), s);
                        span = s.toInt();
                    }
                    if (span < 1 || span > 5000 || w.day + span * Year > 100000000)
                        return;
                    setPage(Play);
                    choose(Look);
                    speed(0);
                    acc = 0;
                    skipStart = w.day;
                    skipEnd = w.day + span * Year;
                });
        }
        text({x, y + 200, 880, 50},
             tr2("Esc прерывает расчёт. Мир останется на паузе.",
                 "Esc stops the simulation. The world stays paused."),
             16, muted());
        return;
    }
    if (desk == 3) {
        for (int i = 0; i < 6; i++) {
            bool &v = i == 5 ? w.rules[Conflict] : w.laws[i];
            auto s = word("Восстания|Распад держав|Изменение границ|Союзы|Мирный режим|Войны",
                          "Rebellions|Breakup|Border changes|Alliances|Peaceful mode|Wars", i);
            btn(
                {x + i % 2 * 445, y + i / 2 * 65, 435, 51}, (v ? "✓   " : "○   ") + s,
                [this, &v] {
                    v = !v;
                    w.enforce();
                    dirty = true;
                },
                v);
        }
        text({x, y + 210, 880, 65},
             tr2("Мирный режим завершает текущие войны и останавливает восстания.",
                 "Peaceful mode ends wars and suppresses revolts."),
             16, muted());
        return;
    }
    if (desk == 2) {
        maxScroll = max(0, int(w.wars.size()) * 109 - 436);
        scroll = clamp(scroll, 0, maxScroll);
        if (w.wars.empty())
            text({x, y + 70, 880, 64}, tr2("В этом мире ещё не было войн", "No wars recorded"), 19, muted());
        g->save();
        g->setClipRect(QRectF(x - 2, y - 2, 885, 441));
        for (int k = scroll / 109; k < min(int(w.wars.size()), scroll / 109 + 5); k++) {
            auto &c = w.wars[w.wars.size() - 1 - k];
            double top = y + k * 109 - scroll;
            int days = (c.end < 0 ? w.day : c.end) - c.start;
            box({x, top, 878, 101}, rgb(0x1b2b40));
            auto name =
                word("Спор двух корон|Разлом|Война долин|Сумерки держав",
                     "Two crowns|The rift|Valley war|Twilight", hash32(c.start + w.cfg.seed + c.a) % 4);
            label({x + 16, top + 6, 635, 28}, name + "   ·   " + w.title(c.a) + "  /  " + w.title(c.b),
                  gold());
            label({x + 16, top + 35, 620, 26},
                  tr2("Год ", "Year ") + num(c.start / Year + 1) + "   ·   " +
                      word("Воля игрока|Спор за земли|Дефицит|Отделение",
                           "Player decree|Territory|Shortage|Secession", c.reason) +
                      "   ·   " + num(days) + tr2(" дн.", " days"),
                  muted());
            label({x + 16, top + 63, 670, 26},
                  tr2("Расход пищи ", "Food spent ") + num(c.expense) + "    ·    " +
                      (c.end < 0        ? relation(AtWar)
                       : c.province < 0 ? tr2("Мир без уступок", "White peace")
                                        : w.towns[c.province].name + " → " + w.title(c.winner)),
                  c.end < 0 ? treatyColor(AtWar) : mint());
            g->fillRect(QRectF(x + 686, top + 51, 171, 6), rgb(0x35485c));
            g->fillRect(QRectF(x + 686, top + 51, min(171., days * 1.35), 6), gold());
            if (top >= y && top + 44 <= y + 437)
                btn({x + 686, top + 8, 171, 32}, tr2("Наблюдать", "Observe"), [this, c] {
                    setPage(Play);
                    for (int i = 0; i < int(w.wars.size()); i++)
                        if (w.wars[i].start == c.start && w.wars[i].a == c.a && w.wars[i].b == c.b) {
                            observe(i);
                            break;
                        }
                });
        }
        g->restore();
        return;
    }
    if (ids.empty()) {
        text({x, y + 74, 880, 60},
             tr2("Дождитесь основания первого государства", "Wait for a kingdom to form"), 18, muted());
        return;
    }
    if (desk == 1) {
        maxScroll = max(0, int(ids.size()) - 9) * 72;
        int start = clamp(scroll / 72, 0, maxScroll / 72);
        for (int j = 0; j < min(9, int(ids.size()) - start); j++) {
            int a = ids[start + j];
            label({x, y + 37 + j * 39, 177, 34}, num(j + 1) + "  " + w.title(a), flag(w.color(a)));
            text({x + 180 + j * 76, y, 70, 30}, num(j + 1), 16, flag(w.color(a)));
            for (int k = 0; k < min(9, int(ids.size()) - start); k++) {
                int b = ids[start + k], st = w.status(a, b);
                QRectF r(x + 180 + k * 76, y + 37 + j * 39, 70, 33);
                box(r, a == b ? rgb(0x172535) : blend(rgb(0x132036), treatyColor(st), .37), 5);
                text(r, a == b ? "—" : relation(st).left(7), 13, treatyColor(st));
                if (a != b)
                    area(
                        r,
                        [this, a, b] {
                            realmA = a;
                            realmB = b;
                            scroll = desk = 0;
                        },
                        w.title(a) + " / " + w.title(b) + " · " + relation(st));
            }
        }
        text({x, y + 394, 880, 36},
             tr2("Выберите ячейку для переговоров  ·  Колесо прокручивает список",
                 "Select a pair  ·  Scroll for more"),
             15, muted());
        return;
    }
    for (int j = 0; j < 2; j++) {
        int i = j ? realmB : realmA;
        auto &t = w.towns[i];
        double left = x + j * 446;
        box({left, y, 432, 207}, rgb(0x182940), 10, flag(w.color(i)));
        auto symbol = QString("♛◆✦♜").mid(t.crest, 1);
        auto dye = flag(w.color(i));
        for (int h = 0; h < 43; h++) {
            int inset = max(0, h - 31);
            g->fillRect(QRectF(left + 15 + inset, y + 10 + h, 38 - 2 * inset, 1), h < 3 ? gold() : dye);
        }
        text({left + 15, y + 9, 38, 38}, symbol, 24, rgb(0x142336));
        btn(
            {left + 64, y + 12, 354, 39}, w.title(i) + "    ›",
            [this, j, id = next(i)] { (j ? realmB : realmA) = id; }, false, "", 18);
        int count = 0, cities = 0;
        for (auto &b : w.towns)
            if (b.realm == i && b.count) {
                count += b.count;
                cities++;
            }
        label({left + 20, y + 59, 390, 29},
              race(t.race) + "   ·   " + num(count) +
                  tr2(" жителей   ·   Городов ", " citizens   ·   Cities ") + num(cities),
              muted());
        label({left + 20, y + 90, 390, 29},
              tr2("Сила ", "Power ") + num(w.strength(i)) + tr2("    Порядок ", "    Stability ") +
                  num(100 - t.unrest) + "%   ·   " + tr2("Эпоха ", "Era ") + num(t.epoch() + 1),
              mint());
        label({left + 20, y + 120, 390, 29},
              tr2("Столица   ", "Capital   ") + t.name + "    ·    " + num(t.wealth) + " ◈", gold());
        for (int z = 0; z < 4; z++)
            btn(
                {left + 13 + z * 103, y + 158, 97, 35},
                word("Имя|Цвет|Герб|Открыть", "Name|Colour|Crest|Inspect", z),
                [this, i, z] {
                    auto &t = w.towns[i];
                    if (z == 0) {
                        auto name = w.title(i);
                        edit(tr2("Имя державы", "Realm name"), name);
                        if (!name.isEmpty())
                            w.towns[i].title = name;
                    }
                    if (z == 1)
                        t.tint = (w.color(i) + 1) % 12;
                    if (z == 2)
                        t.crest = (t.crest + 1) % 4;
                    if (z == 3) {
                        setPage(Play);
                        choose(Look);
                        inspect = Realm;
                        selected = i;
                        focus(t.pos, 11);
                    }
                    dirty = true;
                    w.revision++;
                },
                false, "", 14);
    }
    if (ids.size() < 2) {
        text({x, y + 229, 880, 44}, tr2("Для переговоров нужна вторая держава", "Two kingdoms needed"), 18,
             gold());
        return;
    }
    int st = w.status(realmA, realmB);
    text({x, y + 212, 880, 44}, w.title(realmA) + "    ·    " + relation(st) + "    ·    " + w.title(realmB),
         20, treatyColor(st), Qt::AlignCenter, true);
    for (int i = 0; i < 8; i++) {
        auto s =
            word("Объявить войну|Заключить мир|Создать союз|Нейтралитет|Улучшить отношения|Ухудшить "
                 "отношения|Объединить|Карта отношений",
                 "Declare war|Peace|Ally|Neutral|Improve relations|Worsen relations|Unite|Diplomatic map", i);
        if (i == 3 && st == Allied)
            s = tr2("Разорвать союз", "Break alliance");
        btn(
            {x + i % 4 * 222, y + 263 + i / 4 * 51, 212, 42}, s,
            [this, i] {
                if (i == 7) {
                    layer = 12;
                    setPage(Play);
                    refresh();
                    focus(w.towns[realmA].pos, 4);
                    return;
                }
                if (!w.command(realmA, realmB,
                               array<int, 7>{AtWar, Peace, Allied, Neutral, Friendly, Tense, Union}[i]))
                    toastMsg(tr2("Проверьте законы, союзы и перемирия", "Check laws, alliances and truces"));
                else
                    dirty = true;
            },
            i == 7);
    }
    btn({x, y + 371, 416, 36}, tr2("Выбрать на карте", "Pick on map"), [this] {
        setPage(Play);
        choose(Look);
        layer = 1;
        refresh();
        pickRealm = 0;
    });
    btn({x + 430, y + 371, 445, 36},
        w.agreement(realmA, realmB) ? tr2("Отменить торговый договор", "End trade pact")
                                    : tr2("Торговый договор", "Trade pact"),
        [this, st] {
            if (st == AtWar || !w.rules[Trade]) {
                toastMsg(tr2("Торговля недоступна", "Trade unavailable"));
                return;
            }
            int key = min(realmA, realmB) * 512 + max(realmA, realmB);
            if (!std::erase(w.accords, key))
                w.accords.push_back(key);
            w.event(Treaty, realmA, realmB);
            dirty = true;
        });
    text({x, y + 406, 880, 43},
         tr2("Нажмите на имя, чтобы выбрать державу. При объединении правая держава входит в левую.",
             "Click a name to change selection. Unification joins the right realm to the left."),
         15, muted());
}
