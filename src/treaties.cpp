#include "game.h"

QString Game::date(int d) const {
    return d < 0 ? tr2("сейчас", "now") : num(1 + d / Year) + "." + num(d % Year + 1);
}
QString Game::party(int index, int side) const {
    const auto &t = w.treaties[index];
    int id = side ? t.right : t.left;
    return id >= 0 ? w.historical(id) : w.towns[side ? w.wars[index].b : w.wars[index].a].name;
}
QString Game::settlement(int index) const {
    auto &c = w.wars[index];
    auto &t = w.treaties[index];
    if (c.end < 0) {
        if (t.claim >= 0)
            return tr2("Спор за ", "Claim on ") + w.towns[t.claim].name;
        return w.day - c.start < 5 ? tr2("Объявлена", "Declared")
                                   : tr2("Война · расход пищи ", "War · food spent ") + num(c.expense);
    }
    if (c.province < 0)
        return t.reason == Vanished ? tr2("Сторона выбыла", "Party withdrew")
                                    : tr2("Мир без уступок", "Borders unchanged");
    int cities = 0, free = 0;
    bool lost = false, reclaimed = false;
    for (auto &m : w.changes)
        if (m.war == index) {
            cities += m.cause == Conquest || m.cause == Restitution;
            free += m.cause == Liberation;
            lost |= m.cause == Extinction;
            reclaimed |= m.cause == Restitution;
        }
    if (free)
        return tr2("Распад · независимых городов ", "Breakup · independent cities ") + num(free);
    if (lost)
        return tr2("Поглощение · ", "Absorption · ") + party(index, c.winner == c.a) + " → " +
               party(index, c.winner == c.b);
    QString win = party(index, c.winner == c.b);
    return (reclaimed ? tr2("Возврат · ", "Return · ") : QString()) +
           (cities > 1 ? num(cities) + tr2(" города", " cities") : w.towns[c.province].name) + " → " + win;
}
QString Game::changeText(const PoliticalChange &m) const {
    auto kind = word("Основание|Колония|Образование державы|Указ игрока|Независимость|Объединение|Переход по "
                     "договору|Распад|Новая столица|Конец державы|Отделение|Возврат",
                     "Founded|Colony|Realm founded|Player decree|Independence|Union|Cession|Breakup|New "
                     "capital|Dissolution|Secession|Restored",
                     m.cause);
    return date(m.day) + "   ·   " + kind + "   ·   " + w.towns[m.city].name + "    " +
           (m.from < 0 ? "" : w.historical(m.from)) +
           (m.from >= 0 && m.to >= 0 && m.to != m.from ? " → " : "") +
           (m.to >= 0 && m.from != m.to ? w.historical(m.to) : "");
}
void Game::openTreaty(int i) {
    detailWar = i;
    desk = 7;
    setPage(Council);
}
void Game::openLife(int i) {
    detailLife = i;
    desk = 8;
    setPage(Council);
}
void Game::goTown(int i) {
    setPage(Play);
    choose(Look);
    watchWar = -1;
    cinema = false;
    layer = 1;
    refresh();
    focus(w.towns[i].pos, 12);
    inspect = City;
    selected = i;
}
void Game::timeline(double x, double y) {
    int start = scroll / 36, line = 0, visible = 10;
    double base = y + 49;
    auto header = [&](QString s) { text({x, y, 880, 38}, s, 19, gold(), Qt::AlignCenter, true); };
    auto row = [&](QString s, QString tag, auto fn) {
        int n = line++ - start;
        if (n < 0 || n >= visible)
            return;
        QRectF r(x, base + n * 39, 880, 36);
        box(r, r.contains(mouse) ? rgb(0x304962) : rgb(n % 2 ? 0x192a40 : 0x162338), 5);
        text(r.adjusted(11, 0, -169, 0), s, 15, rgb(0xe4e9f2), Qt::AlignLeft | Qt::AlignVCenter);
        text(r.adjusted(712, 0, -10, 0), tag + "  ›", 14, mint(), Qt::AlignRight | Qt::AlignVCenter, true);
        area(r, fn, s);
    };
    auto cityRow = [&](const PoliticalChange &m) {
        row(changeText(m), tr2("К городу", "Visit town"), [this, j = m.city] { goTown(j); });
    };
    if (desk == 9 && detailWar >= 0 && detailWar < int(w.wars.size())) {
        header(tr2("Владения по договору №", "Territory under treaty #") + num(detailWar + 1));
        for (int side : {0, 1}) {
            double left = x + side * 446;
            text({left, y + 42, 430, 29}, side ? tr2("После", "After") : tr2("До", "Before"), 17,
                 side ? mint() : gold());
            g->drawImage(QRectF(left, y + 80, 430, 258), treatyMaps[side]);
        }
        text({x, y + 342, 880, 34}, settlement(detailWar), 17, mint());
        text({x, y + 376, 880, 27},
             tr2("Показана смена владельцев на современных границах городов",
                 "Ownership changes projected on present-day city land"),
             14, muted());
        btn({x + 290, y + 407, 300, 36}, tr2("Вернуться к договору", "Back to treaty"),
            [this] { openTreaty(detailWar); });
        return;
    }
    if (desk == 5) {
        header(tr2("Политические изменения   ·   год.день", "Territorial changes   ·   year.day"));
        for (int k = int(w.changes.size()) - 1; k >= 0; k--) {
            auto &m = w.changes[k];
            if (m.war >= 0)
                row(changeText(m), tr2("Война №", "War #") + num(m.war + 1),
                    [this, i = m.war] { openTreaty(i); });
            else if (m.cause == Extinction)
                row(changeText(m), tr2("Архив", "Archive"), [this, id = m.from] { openLife(id); });
            else
                cityRow(m);
        }
    } else if (desk == 6) {
        header(tr2("Действующие и исчезнувшие державы", "Present and former realms"));
        for (int id = int(w.lives.size()) - 1; id >= 0; --id) {
            auto &l = w.lives[id];
            row("#" + num(id + 1) + "   " + w.historical(id) + "    ·    " + date(l.start) + " — " +
                    date(l.end) + "    ·    ♛ " + w.towns[l.capital].name,
                l.end < 0 ? tr2("Действует", "Active") : tr2("Архив", "Archive"),
                [this, id] { openLife(id); });
        }
    } else if (desk == 7 && detailWar >= 0 && detailWar < int(w.wars.size())) {
        int i = detailWar;
        auto &c = w.wars[i];
        auto &t = w.treaties[i];
        int duration = (c.end < 0 ? w.day : c.end) - c.start;
        header(tr2("Война №", "War #") + num(i + 1) + "    ·    " + date(c.start) + " — " + date(c.end) +
               "    ·    " + num(duration) + tr2(" дн.", " days"));
        for (int side : {0, 1}) {
            int life = side ? t.right : t.left, city = side ? c.b : c.a;
            auto dye = flag(life < 0 ? w.color(city) : w.lives[life].color);
            g->fillRect(QRectF(x + side * 445, y + 48, 7, 38), dye);
            btn({x + side * 445 + 12, y + 48, 420, 38}, party(i, side) + "    ›", [this, life, city] {
                if (life >= 0)
                    openLife(life);
                else
                    goTown(city);
            });
        }
        box({x, y + 97, 879, 102}, rgb(0x142637), 8);
        text({x + 7, y + 100, 865, 32}, settlement(i), 19, mint(), Qt::AlignCenter, true);
        QString cause = word("Указ игрока|Спор за земли|Дефицит|Отделение",
                             "Decree|Territory|Shortage|Secession", c.reason);
        QString end = word(
            "В процессе|Решение игрока|Законы мира|Обоюдный кризис|Перевес|Срок договора|Выбытие "
            "стороны|Старый договор",
            "Active|Player peace|World law|Both in crisis|Decisive lead|Time limit|Party gone|Legacy treaty",
            t.reason);
        text({x + 7, y + 133, 865, 27},
             cause + "    ·    " + end + "    ·    " + resource(Food) + " −" + num(c.expense), 15, muted());
        text({x + 7, y + 161, 865, 30},
             c.end < 0 ? tr2("Претензия не меняет владельца до договора",
                             "Claims do not change ownership until settlement")
                       : tr2("Изменения по итогам договора", "Changes at settlement"),
             14, gold());
        bool compare = c.province >= 0 && t.reason != Legacy;
        if (compare)
            btn({x + 292, y + 209, 287, 37}, tr2("До и после", "Before / after"),
                [this, i] { compareTreaty(i); });
        btn({x, y + 209, compare ? 284. : 433., 37}, tr2("К отрядам и городам", "Groups and towns"),
            [this, i] {
                setPage(Play);
                observe(i);
            });
        btn({x + (compare ? 588. : 444.), y + 209, compare ? 291. : 435., 37},
            tr2("Политическая карта", "Political map"), [this, i] {
                auto &c = w.wars[i];
                goTown(c.province >= 0 ? c.province : c.a);
            });
        base = y + 260;
        visible = 4;
        if (t.claim >= 0)
            row(w.towns[t.claim].name + "  ·  " + w.title(w.towns[t.claim].realm), tr2("Спор", "Disputed"),
                [this, j = t.claim] { goTown(j); });
        for (auto &m : w.changes)
            if (m.war == i) {
                if (m.cause == Extinction)
                    row(changeText(m), tr2("Архив", "Archive"), [this, k = m.from] { openLife(k); });
                else
                    cityRow(m);
            }
        if (!line)
            for (int j : {c.a, c.b})
                row(w.towns[j].name + "   ·   " + w.title(w.towns[j].realm), tr2("К городу", "Visit town"),
                    [this, j] { goTown(j); });
    } else if (desk == 8 && detailLife >= 0 && detailLife < int(w.lives.size())) {
        auto &l = w.lives[detailLife];
        int id = detailLife;
        header(w.historical(id) + "   ·   " + date(l.start) + " — " + date(l.end) + "    ·    " +
               num(((l.end < 0 ? w.day : l.end) - l.start) / Year) + tr2(" лет", " years"));
        int ruler = l.end < 0 ? w.towns[l.capital].leader : l.ruler;
        QString name = "—";
        if (auto *p = w.person(ruler))
            name = w.pname(p->id, p->race, p->family);
        else
            for (auto &p : w.dead)
                if (p.id == ruler)
                    name = w.pname(p.id, p.race, p.family);
        row(tr2("Столица   ", "Capital   ") + w.towns[l.capital].name + "   ·   " + job(King) + "   " + name +
                (ruler ? " #" + num(ruler) : ""),
            l.end < 0 ? tr2("На карту", "Map") : tr2("Бывшая столица", "Former capital"),
            [this, j = l.capital] { goTown(j); });
        for (int j = int(w.wars.size()) - 1; j >= 0; --j) {
            auto &t = w.treaties[j];
            if (t.left != id && t.right != id)
                continue;
            auto &c = w.wars[j];
            if (line < start || line >= start + visible) {
                ++line;
                continue;
            }
            row("№" + num(j + 1) + "  ·  " + party(j, t.left == id) + "   " + date(c.start) + " — " +
                    date(c.end) + "  (" + num((c.end < 0 ? w.day : c.end) - c.start) +
                    tr2(" дн.)  ", " days)  ") + settlement(j),
                tr2("Итоги", "Outcome"), [this, j] { openTreaty(j); });
        }
        for (auto it = w.changes.rbegin(); it != w.changes.rend(); ++it)
            if (it->from == id || it->to == id)
                cityRow(*it);
    }
    if (!line)
        text({x, base, 880, 48}, tr2("Нет записей", "No records"), 17, muted());
    maxScroll = max(0, line - visible) * 36;
    scroll = clamp(scroll, 0, maxScroll);
    if (maxScroll)
        text({x, y + 437, 880, 24},
             tr2("Колесо для прокрутки   ·   ", "Scroll   ·   ") + num(start + 1) + " / " + num(line), 13,
             muted());
}

// Compare only the ownership changed by this treaty. Project onto today's
// catchments, keeping identical terrain, population and scale on both sides.
void Game::compareTreaty(int i) {
    auto &c = w.wars[i];
    vector<int> before(w.towns.size(), -1), after = before;
    for (auto &m : w.changes) {
        if (m.day > c.end)
            break;
        if (m.war == i) {
            if (m.from >= 0 && m.to >= 0 && m.from != m.to)
                before[m.city] = m.from;
        } else if (m.cause != Extinction)
            before[m.city] = m.to;
    }
    after = before;
    QSet<int> changed;
    for (auto &m : w.changes)
        if (m.war == i && m.from >= 0 && m.to >= 0 && m.from != m.to) {
            after[m.city] = m.to;
            changed.insert(m.city);
        }
    auto land = w.atlas();
    int p = w.towns[c.province].pos;
    int x0 = p % w.n, x1 = x0, y0 = p / w.n, y1 = y0;
    for (int j : changed) {
        int q = w.towns[j].pos;
        x0 = min(x0, q % w.n);
        x1 = max(x1, q % w.n);
        y0 = min(y0, q / w.n);
        y1 = max(y1, q / w.n);
    }
    double scale = max((x1 - x0 + 72) / 430., (y1 - y0 + 52) / 258.);
    for (int side : {0, 1}) {
        auto &map = treatyMaps[side];
        map = QImage(430, 258, QImage::Format_RGB32);
        map.fill(rgb(0x10243b));
        auto &owners = side ? after : before;
        for (int y = 0; y < 258; y++)
            for (int x = 0; x < 430; x++) {
                int q = w.at(qRound((x0 + x1) * .5 + (x - 215) * scale),
                             qRound((y0 + y1) * .5 + (y - 129) * scale));
                if (q < 0 || w.map[q].water())
                    continue;
                int town = land[q], id = town >= 0 ? owners[town] : -1;
                Color col = rgb(0x273c48);
                if (id >= 0)
                    col = blend(col, flag(w.lives[id].color), changed.contains(town) ? .84 : .32);
                if (town >= 0 && (q == w.towns[town].pos))
                    col = gold();
                map.setPixelColor(x, y, col);
            }
        QPainter painter(&map);
        painter.setPen(Qt::white);
        for (int j : changed) {
            int q = w.towns[j].pos;
            QPointF center(215 + (q % w.n - (x0 + x1) * .5) / scale,
                           129 + (q / w.n - (y0 + y1) * .5) / scale);
            QRectF box(center.x() - 68, center.y() - 21, 136, 42);
            painter.fillRect(box, rgb(0x122135));
            painter.drawText(box, Qt::AlignCenter, w.towns[j].name + "\n" + w.historical(owners[j]));
        }
    }
    detailWar = i;
    desk = 9;
    scroll = 0;
    maxScroll = 0;
}
