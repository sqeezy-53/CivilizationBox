#include "words.h"
void Game::text(QRectF r, QString s, int px, Color c, int align, bool bold, bool wrap) {
    QFont f("Fira Sans");
    f.setPixelSize(px);
    f.setWeight(bold ? QFont::DemiBold : QFont::Normal);
    g->setFont(f);
    g->setPen(c);
    if (!wrap)
        s = QFontMetrics(f).elidedText(s, Qt::ElideRight, int(r.width()));
    g->drawText(r, align | (wrap ? Qt::TextWordWrap : Qt::TextSingleLine), s);
}
void Game::box(QRectF r, Color fill, int rad, Color line) {
    g->save();
    g->setRenderHint(QPainter::Antialiasing);
    g->setPen(QPen(line, 1));
    g->setBrush(fill);
    g->drawRoundedRect(r, rad, rad);
    g->restore();
}
void Game::block(QRectF r) {
    shields.push_back(r);
    box(r.translated(0, 4), Color(5, 12, 20, 80), 12, Qt::transparent);
    box(r, Color(13, 23, 39, 247), 11, Color(134, 177, 177, 111));
    area(r, [] {});
}
void Game::area(QRectF r, std::function<void()> cb, QString tip, int tid) {
    regions.push_back({r, std::move(cb), tip, tid});
}
void Game::icon(QRectF r, const QImage &im) {
    if (im.isNull())
        return;
    double d = min(r.width() / im.width(), r.height() / im.height());
    QSizeF sz(im.width() * d, im.height() * d);
    g->drawImage(QRectF(r.center() - QPointF(sz.width() / 2, sz.height() / 2), sz), im);
}
void Game::btn(QRectF r, QString label, std::function<void()> cb, bool on, QString tip, int px,
               const QImage *pic, int tid) {
    bool hot = r.contains(mouse);
    Color c = on ? rgb(0x23554f) : hot ? rgb(0x344961) : rgb(0x202f44);
    box(r, c, 7, on ? mint() : hot ? gold() : Color(84, 111, 135, 90));
    QRectF t = r.adjusted(4, 0, -4, 0);
    if (pic) {
        double d = min(r.height() - 6, r.width() * .4);
        icon({r.x() + 5, r.center().y() - d / 2, d, d}, *pic);
        t.setLeft(r.left() + d + 6);
    }
    text(t, label, px, on ? mint() : hot ? gold() : rgb(0xedece3), Qt::AlignCenter, true);
    area(r, std::move(cb), tip.isEmpty() ? label : tip, tid);
}
void Game::pageBtn(int x, int y, int width, QString label, int p) {
    btn({double(x), double(y), double(width), 36}, label, [this, p] { setPage(p); });
}
void Game::paintEvent(QPaintEvent *) {
    paints++;
    QPainter painter(this);
    g = &painter;
    ui = clamp(min(width() / 1460., height() / 880.) * opt.scale / 100., .75,
               min(width() / 1220., height() / 692.));
    sw = width() / ui;
    sh = height() / ui;
    g->scale(ui, ui);
    regions.clear();
    shields.clear();
    if (page == Menu || (page != Play && (!playing || back == Menu)))
        backdrop();
    else {
        render();
    }
    if (pending.valid()) {
        g->fillRect(QRectF(0, 0, sw, sh), Color(5, 12, 26, 174));
        QRectF r(sw / 2 - 210, sh / 2 - 61, 420, 122);
        box(r);
        text(r.adjusted(0, 10, 0, -35),
             tr2("Создаём мир", "Creating world") + QString(int(clock * 3) % 4, '.'), 22, gold(),
             Qt::AlignCenter, true);
        g->fillRect(QRectF(r.x() + 42, r.y() + 83, 336, 4), rgb(0x314155));
        g->fillRect(QRectF(r.x() + 42 + (1 + sin(clock * 4)) * 128, r.y() + 83, 80, 4), mint());
        g = nullptr;
        return;
    }
    if (page == Menu)
        title();
    else if (page == Play) {
        QElapsedTimer hudTime;
        if (profiling)
            hudTime.start();
        hud();
        if (monitor) {
            if (!sampleTime.isValid())
                sampleTime.start();
            ++sampleFrames;
            double seconds = sampleTime.elapsed() * .001;
            if (seconds >= .75) {
                int houses = 0, ships = w.fleet.size();
                for (auto &t : w.towns)
                    houses += t.houses.size();
                for (auto &l : w.links)
                    ships += l.sea && l.built;
                double tps = sampleTicks / seconds;
                performance = QString("%1 FPS   %2 ms    %3 ms/tick\n%4 TPS    %5× → %6×\n")
                                  .arg(sampleFrames / seconds, 0, 'f', 1)
                                  .arg(seconds * 1000 / sampleFrames, 0, 'f', 1)
                                  .arg(sampleMs / max(1, sampleTicks), 0, 'f', 2)
                                  .arg(tps, 0, 'f', 1)
                                  .arg(speeds[rate])
                                  .arg(tps / ticksPerSecond, 0, 'f', 2) +
                              tr2("Жители %1    Животные %2\nЗдания %3    Суда %4",
                                  "People %1    Animals %2\nBuildings %3    Ships %4")
                                  .arg(w.people.size())
                                  .arg(w.beasts.size())
                                  .arg(houses)
                                  .arg(ships);
                sampleTime.restart();
                sampleTicks = sampleFrames = 0;
                sampleMs = 0;
            }
            QRectF r(16, 174, 278, 98);
            box(r, Color(10, 24, 39, 232), 7, mint());
            text(r.adjusted(12, 4, -6, -4), performance.isEmpty() ? QString("F3 …") : performance, 14, mint(),
                 Qt::AlignLeft | Qt::AlignVCenter, false, true);
        }
        if (profiling)
            costs[4] += hudTime.nsecsElapsed();
    } else {
        regions.clear();
        modal();
    }
    if (!toast.isEmpty() && clock < toastUntil) {
        QRectF r(sw / 2 - 216, page == Play ? 77 : panel.y() + 24, 432, 34);
        box(r, Color(10, 24, 39, 242), 8, gold());
        text(r, toast, 15, gold());
    }
    if (opt.tips && !painting)
        for (auto i = regions.rbegin(); i != regions.rend(); i++)
            if (i->r.contains(mouse) && !i->tip.isEmpty()) {
                if ((i->tip.size() > 17 || i->tool >= 0) && clock - hoverStart > .42) {
                    QString s = i->tip;
                    if (i->tool >= 0) {
                        QRectF card(clamp(mouse.x() - 170., 8., sw - 378), sh - 283, 370, 91);
                        box(card, Color(8, 21, 36, 250), 9, mint());
                        text(card.adjusted(12, 4, -12, -59), toolName(i->tool), 17, gold(), Qt::AlignCenter,
                             true);
                        text(card.adjusted(8, 28, -8, -24), s, 14, muted(), Qt::AlignCenter, false, true);
                        text(card.adjusted(6, 66, -6, -2),
                             tr2("ЛКМ применить   ·   ПКМ ★   ·   Кисть ",
                                 "Click to use   ·   Right click ★   ·   Brush ") +
                                 num(radius * 2 + 1),
                             13, mint());
                        break;
                    }
                    int wi = min(390, 24 + int(s.size()) * 8);
                    QRectF r(clamp(mouse.x() + 12., 5., sw - wi - 6),
                             mouse.y() > sh - 72 ? mouse.y() - 59 : mouse.y() + 20, wi, 46);
                    box(r, Color(7, 15, 28, 246), 7);
                    text(r.adjusted(5, 1, -5, -1), s, 13, muted(), Qt::AlignCenter, false, true);
                }
                break;
            }
    g = nullptr;
}
void Game::title() {
    double x = sw * .105, y = sh * .5 - 311;
    icon({x, y, 45, 45}, art.logo);
    text({x + 58, y + 6, 340, 32},
         tr2("А Т Л А С    Ж И В Ы Х    М И Р О В", "A T L A S    O F    L I V I N G    W O R L D S"), 14,
         mint(), Qt::AlignVCenter | Qt::AlignLeft, true);
    QFont f("DejaVu Serif");
    f.setWeight(QFont::Bold);
    f.setPixelSize(60);
    f.setLetterSpacing(QFont::AbsoluteSpacing, -2);
    g->setFont(f);
    g->setPen(rgb(0xffefd2));
    g->drawText(QPointF(x - 3, y + 114), "Civilization");
    g->setPen(gold());
    g->drawText(QPointF(x - 3, y + 175), "Box");
    g->fillRect(QRectF(x + 153, y + 155, 149, 1), gold());
    text({x + 304, y + 140, 38, 28}, "✦", 24, gold());
    y += 218;
    bool has = playing || QFile::exists(path(prefs.value("latest", 0).toInt()));
    auto item = [&](QString label, std::function<void()> action, bool main = false) {
        QRectF r(x, y, 307, 45);
        bool h = r.contains(mouse);
        box(r,
            main ? (h ? rgb(0xffdb91) : gold())
            : h  ? rgb(0x34465a)
                 : Color(21, 34, 54, 213),
            8, main ? gold() : Color(135, 163, 182, 89));
        text(r.adjusted(19, 0, -28, 0), label, 18, main ? rgb(0x302438) : rgb(0xf9eed9),
             Qt::AlignVCenter | Qt::AlignLeft, true);
        text(r.adjusted(250, 0, -6, 0), "›", 26, main ? rgb(0x412b38) : mint());
        area(r, action);
        y += 53;
    };
    if (has)
        item(
            tr2("Продолжить", "Continue"),
            [this] {
                if (playing)
                    setPage(Play);
                else
                    load(prefs.value("latest", 0).toInt());
            },
            true);
    item(tr2("Создать мир", "Create world"), [this] { setPage(Create); }, !has);
    item(tr2("Сценарии", "Scenarios"), [this] { setPage(Scenarios); });
    item(tr2("Загрузить мир", "Load world"), [this] { setPage(Saves); });
    item(tr2("Обучение", "Learn to play"), [this] {
        World a;
        Config c;
        c.preset = 10;
        c.size = 128;
        a.generate(c);
        start(std::move(a));
        zoom = target = 19;
        rate = 0;
        tutorial = 0;
    });
    item(tr2("Настройки", "Settings"), [this] { setPage(Settings); });
    btn({x, y, 148, 40}, tr2("Об игре", "About"), [this] { setPage(About); });
    btn({x + 158, y, 149, 40}, tr2("Выход", "Quit"), [this] { close(); });
    text({sw - 274, sh - 46, 244, 24}, "Civilization Box    /    1.0.0-rc4", 14, rgb(0xffefcf),
         Qt::AlignRight | Qt::AlignVCenter, true);
}
void Game::hud() {
    if (skipEnd) {
        double x = sw / 2 - 210;
        block({x, 22, 420, 82});
        double progress = (w.day - skipStart) / double(skipEnd - skipStart);
        text({x + 8, 29, 235, 40},
             tr2("Год ", "Year ") + num(w.day / Year + 1) + "   ·   " + num(progress * 100) + "%", 18,
             gold());
        btn({x + 250, 31, 155, 35}, tr2("Отмена", "Cancel"), [this] { skipEnd = 0; });
        g->fillRect(QRectF(x + 12, 82, 396 * progress, 6), mint());
        return;
    }
    if (clean)
        return;
    dashboard();
    story();
    if (!compact)
        btn(
            {15, 85, 190, 36}, tr2("♛  Дипломатия  ·  F4", "♛  Diplomacy  ·  F4"),
            [this] { setPage(Council); }, false, "", 15);
    if (!compact) {
        btn(
            {15, 126, 190, 33}, tr2("Мост  ·  B", "Bridge  ·  B"), [this] { toggleBridge(); }, bridgeTool,
            tr2("Проект переправы", "Plan a crossing"), 15);
        QElapsedTimer miniTime;
        if (profiling)
            miniTime.start();
        mini = {22, sh - 166, 144, 144};
        block(mini.adjusted(-8, -8, 8, 8));
        g->drawImage(mini, terrain);
        for (auto &t : w.towns)
            if (t.count)
                g->fillRect(QRectF(mini.x() + (t.pos % w.n) * 144. / w.n - 2,
                                   mini.y() + (t.pos / w.n) * 144. / w.n - 2, 4, 4),
                            flag(w.color(t.realm)));
        g->setPen(QPen(Qt::white, 1.3));
        g->setBrush(Qt::NoBrush);
        g->drawRect(mini.intersected(QRectF(mini.x() + (cx - sw / 2 / zoom) * 144 / w.n,
                                            mini.y() + (cy - sh / 2 / zoom) * 144 / w.n,
                                            sw / zoom / w.n * 144, sh / zoom / w.n * 144)));
        area(
            mini,
            [this] {
                miniDrag = true;
                cx = (mouse.x() - mini.x()) * w.n / 144;
                cy = (mouse.y() - mini.y()) * w.n / 144;
                following = false;
                lesson(0);
            },
            tr2("Перемещение камеры", "Move camera"));
        if (profiling)
            costs[5] += miniTime.nsecsElapsed();
        tools();
    }
    btn(
        {sw - 63, sh - 60, 48, 44}, compact ? "▴" : "▾", [this] { compact = !compact; }, false,
        tr2("Свернуть панели", "Toggle dock"), 23);
    if (inspect != Nothing)
        inspector();
    if (!w.favorites.empty() && inspect == Nothing && tool == Look)
        btn(
            {sw - 64, 78, 49, 39}, "★",
            [this] {
                inspect = Citizen;
                selected = w.favorites.front();
                follow();
            },
            true);
    if (!w.favorites.empty() && inspect == Citizen && !w.controlled) {
        btn(
            {panel.x() - 50, 79, 43, 38}, "★",
            [this] {
                auto it = std::find(w.favorites.begin(), w.favorites.end(), selected);
                selected = it == w.favorites.end() || ++it == w.favorites.end() ? w.favorites.front() : *it;
                scroll = 0;
                follow();
            },
            true, tr2("Следующий избранный", "Next favourite"));
    }
    peek();
    if (layer > 0) {
        QRectF b(15, compact ? 87 : 130, 290, 58);
        block(b);
        text(b.adjusted(0, 0, 0, -26), mapName(layer), 15, gold());
        text(b.adjusted(0, 23, 0, 0),
             word("|Цвет державы · рельеф|Цвет традиции|Биом под курсором|Синий — холод · красный — "
                  "жара|Темнее — суше|Ярче — плодороднее|Золото · железо · прочее|Синий → красный при "
                  "росте|Синий → красный при росте|Голубой — море · жёлтый — суша|Цвет города|Золото — "
                  "выбранная держава|Штриховка — участники войны",
                  "|Realm colours · terrain|Tradition colours|Biome under cursor|Blue cold · red "
                  "hot|Dark is dry|Bright is fertile|Gold · iron · other|Blue → red as it grows|Blue → red "
                  "as it grows|Cyan sea · gold land|Town colours|Gold marks selected realm|Stripes mark "
                  "participants",
                  layer),
             13, muted());
    }
    if (w.people.empty() && w.day == 0 && tutorial < 0 && !compact && opt.tips && inspect == Nothing &&
        layer == 0) {
        QRectF r(sw / 2 - 232, 120, 464, 38);
        box(r, Color(10, 24, 39, 225));
        text(r,
             tr2("Выберите народ, щёлкните по суше и нажмите пробел",
                 "Choose a people, click dry land and press Space"),
             15, mint());
    }
    if (tutorial >= 0) {
        QRectF r(sw / 2 - 250, 120, 500, 63);
        block(r);
        text(r.adjusted(10, 1, -80, -1),
             word("Подвигайте камеру клавишами WASD или колёсиком|Выберите «Земля» и проведите по карте|Во "
                  "вкладке «Народы» поставьте жителей на землю|Включите время кнопкой 1×. Жители сами "
                  "разобьют лагерь|Выберите «Осмотр» и нажмите на жителя|Откройте «График» и вернитесь через "
                  "Esc|Изучите «Законы» и вернитесь через Esc|Сохраните мир сочетанием Ctrl+S|Готово! "
                  "Попробуйте создать свой архипелаг.",
                  "Move with WASD or zoom with the wheel|Select Land and paint on the map|Choose Peoples and "
                  "place settlers|Start time at 1×. They will found a camp|Inspect a resident|Open Stats and "
                  "return with Esc|Open Rules and return with Esc|Save with Ctrl+S|Done! Try creating an "
                  "archipelago.",
                  tutorial),
             15, gold(), Qt::AlignCenter, true, true);
        btn({r.right() - 70, r.y() + 12, 60, 39}, tutorial == 8 ? "OK" : "×", [this] { tutorial = -1; });
    }
    if (w.controlled && (toast.isEmpty() || clock >= toastUntil)) {
        QRectF tip(sw / 2 - 248, 86, 496, 37);
        block(tip);
        text(tip,
             tr2("ЛКМ или WASD — идти   ·   E — действие   ·   Esc — выйти",
                 "Click or WASD to walk  ·  E interact  ·  Esc leave"),
             15, gold(), Qt::AlignCenter, true);
    }
}
void Game::findObjects() {
    matches.clear();
    matchStart = 0;
    if (search.isEmpty())
        return;
    auto add = [&](QString category, QString name, int type, int id) {
        if (name.contains(search, Qt::CaseInsensitive) || category.contains(search, Qt::CaseInsensitive))
            matches.push_back({category + "  ·  " + name, type, id});
    };
    for (int k = 0; k < int(w.wars.size()); k++) {
        auto &c = w.wars[k];
        if (c.end < 0)
            for (int side : {0, 1})
                add(tr2("Армия", "Army"), w.title(side ? c.b : c.a), -1, k * 2 + side);
    }
    for (int i = 0; i < int(w.towns.size()); i++) {
        if (w.sovereign(i))
            add(tr2("Держава", "Realm"), w.title(i), Realm, i);
        add(tr2("Город", "Town"), w.towns[i].name, City, i);
    }
    for (auto &a : w.people)
        add(tr2("Житель", "Citizen"), w.pname(a.id, a.race, a.family) + " #" + num(a.id), Citizen, a.id);
}
void Game::tools() {
    static const vector<vector<int>> tabs{
        {1, 2, 3, 4, 5, 6, 7, 8, 64, Island},
        {10, 11, 12, 13, 66, 69, 70, 71, 72, 73, 74},
        {20, 21, 22, 23, 24, 25, 26, 27, 28},
        {80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90},
        {30, 31, 32, 33, 34, 35, 36},
        {40, 41, 42, 43, 75, 76, 77, 78, 90, WildBloom, Prism},
        {50, 51, 52, 53, 60, 61, 62, 63, 64, 67, 68},
        {},
        {},
        {Pop, Meteor, Wildfire, Caldera, Quake, Deluge, Drought, Whiteout, Cleanse}};
    double span = min(1390., sw - 312.), x = (sw - span) * .5 + 32, y = sh - 185;
    block({x - 12, y, span + 24, 172});
    double slot = span / 11.;
    g->fillRect(QRectF(x, y + 47, span, 1), rgb(0x39516c));
    for (int k = 0; k < 10; k++) {
        QString s = word("Земля|Природа|Народы|Фауна|Климат|Магия|Правка|★|Поиск|Бедствия",
                         "Terrain|Nature|Peoples|Fauna|Climate|Magic|Edit|★|Search|Disasters", k);
        btn(
            {x + k * slot, y + 7, slot - 4, 34}, s,
            [this, k] {
                pickSeed = 0;
                if (k == 8) {
                    edit(tr2("Житель, город, держава, армия или инструмент",
                             "Citizen, town, realm, army or tool"),
                         search);
                    findObjects();
                }
                tab = k;
            },
            tab == k, "", slot > 92 ? 16 : 14);
        if (tab == k)
            g->fillRect(QRectF(x + k * slot + 8, y + 43, slot - 20, 3), mint());
    }
    btn(
        {x + 10 * slot, y + 7, slot, 34}, tr2("Державы", "Realms"), [this] { setPage(Council); }, false,
        tr2("Совет держав · F4", "Council · F4"), slot > 92 ? 15 : 13);
    auto items = tabs[tab];
    if (tab == 7) {
        for (int i : starred)
            items.push_back(i);
        std::sort(items.begin(), items.end());
    }
    if (tab == 8)
        for (int cat = 0; cat < int(tabs.size()); cat++)
            for (int i : tabs[cat])
                if ((toolName(i).contains(search, Qt::CaseInsensitive) ||
                     word("Земля|Природа|Народы|Фауна|Климат|Магия|Правка|★|Поиск|Бедствия",
                          "Terrain|Nature|Peoples|Fauna|Climate|Magic|Edit|★|Search|Disasters", cat)
                         .contains(search, Qt::CaseInsensitive)) &&
                    std::find(items.begin(), items.end(), i) == items.end())
                    items.push_back(i);
    if (tab == 8 && !search.isEmpty()) {
        int count = matches.size();
        if (count) {
            int start = clamp(matchStart, 0, max(0, count - 1));
            double top = y - 131;
            block({x - 12, top, span + 24, 125});
            text({x + 8, top + 3, span - 130, 29},
                 search + "   ·   " + num(start + 1) + " – " + num(min(start + 6, count)) + " / " +
                     num(count),
                 15, gold(), Qt::AlignVCenter | Qt::AlignLeft, true);
            for (int j = 0; j < 6 && start + j < count; j++) {
                auto hit = matches[start + j];
                btn({x + j % 3 * span / 3, top + 36 + 42 * (j / 3), span / 3 - 6, 37}, hit.name, [this, hit] {
                    tab = 0;
                    pickSeed = 0;
                    choose(Look);
                    scroll = 0;
                    watchWar = -1;
                    if (hit.type < 0) {
                        if (hit.id / 2 < int(w.wars.size())) {
                            observe(hit.id / 2);
                            viewMode = 3 + hit.id % 2;
                        }
                        return;
                    }
                    selected = hit.id;
                    inspect = Inspect(hit.type);
                    if (inspect == Citizen) {
                        if (w.person(selected))
                            follow();
                        else
                            inspect = Nothing;
                    } else if (selected < int(w.towns.size()))
                        focus(w.towns[selected].pos, 25);
                    else
                        inspect = Nothing;
                });
            }
            if (count > 6)
                btn({x + span - 100, top + 4, 98, 27}, tr2("Далее ›", "Next ›"),
                    [this, start, count] { matchStart = start + 6 >= count ? 0 : start + 6; });
        }
    }
    if (items.empty())
        text({x, y + 51, span, 70},
             tab == 7 ? tr2("ПКМ по инструменту добавляет его в избранное",
                            "Right-click a tool to add it to favourites")
             : matches.empty()
                 ? tr2("Ничего не найдено", "No matches")
                 : tr2("Выберите объект выше, чтобы перейти к нему", "Select a result above to visit it"),
             15, muted());
    int offset = 0;
    if (items.size() > 11) {
        offset = clamp(pickSeed, 0, int(items.size()) - 10);
        btn({x + span - 49, y + 54, 49, 72}, "›",
            [this, offset, count = int(items.size())] { pickSeed = offset + 10 >= count ? 0 : offset + 10; });
    }
    double width = items.size() > 11 ? (span - 53) / 10 : span / max(1, int(items.size()));
    for (int j = offset; j < min(int(items.size()), offset + (items.size() > 11 ? 10 : 11)); j++) {
        int i = items[j];
        QRectF r(x + width * (j - offset), y + 54, width - 5, 72);
        if (tab == 9) {
            int group = j < 3 ? 0 : j < 5 ? 1 : j < 8 ? 2 : 3;
            if (j == 0 || j == 3 || j == 5 || j == 8) {
                int length = group == 1 ? 2 : group == 3 ? 1 : 3;
                auto color = rgb(array<int, 4>{0xffab76, 0xecc78d, 0x8ddbef, 0x84e5ae}[group]);
                QRectF label(r.x(), y + 49, width * length - 6, 16);
                text(label,
                     word("Разрушение|Геология|Погода|Природа", "Destruction|Geology|Weather|Nature", group),
                     11, color);
                g->fillRect(QRectF(label.x(), y + 65, label.width(), 1), color);
            }
            r.adjust(0, 14, 0, 2);
        }
        bool hot = r.contains(mouse);
        box(r,
            i == tool ? rgb(0x155c5b)
            : hot     ? rgb(0x3e5164)
                      : rgb(0x1d2d42),
            7, i == tool ? mint() : Color(68, 110, 121, 90));
        if (i == tool) {
            g->fillRect(r.adjusted(7, 2, -7, 5 - r.height()), mint());
            for (int j = 0; j < 3; j++)
                g->fillRect(QRectF(r.left() + 6 + j * 2, r.top() + 10 + 2 * j, 2, 10 - 4 * j), gold());
        }
        QRectF ic(r.center().x() - 15, y + 60, 30, 30);
        if (tab == 9)
            ic.translate(0, 10);
        if (i >= Pop && i <= Wildfire) {
            g->save();
            g->translate(ic.topLeft());
            g->scale(2, 2);
            auto pix = [&](int x, int y, int dx, int dy, int c) { g->fillRect(x, y, dx, dy, rgb(c)); };
            if (i == Wildfire) {
                for (int l = 0; l < 12; l++) {
                    int half = l < 7 ? l / 2 + 1 : 5 - (l - 7) / 2;
                    pix(7 - half + l % 2, l + 2, half * 2, 1, l < 6 ? 0xff653b : 0xec4323);
                    if (l > 5)
                        pix(6 - (l - 6) / 3, l + 2, 2 + (l - 6) / 3 * 2, 1, l < 10 ? 0xffab27 : 0xffef91);
                }
                pix(11, 3, 1, 2, 0xffcf51);
                pix(3, 5, 1, 1, 0xff973d);
            }
            if (i == Pop) {
                pix(3, 5, 10, 7, 0x8294aa);
                pix(5, 3, 6, 11, 0x455475);
                pix(9, 2, 3, 2, 0xec6b36);
                pix(7, 5, 2, 7, 0xffe482);
                pix(5, 8, 6, 1, 0xffe482);
                pix(11, 1, 2, 2, 0xffffbf);
            }
            if (i == Quake) {
                for (int y = 1; y < 14; y++) {
                    int x = 6 + (y * 3 / 4) % 4;
                    pix(1, y, x - 2, 1, 0xe8a457);
                    pix(x + 2, y, 13 - x, 1, 0xad6e48);
                }
            }
            if (i == Whiteout)
                for (int k = 0; k < 6; k++) {
                    g->translate(7, 7);
                    g->rotate(60);
                    g->translate(-7, -7);
                    pix(7, 0, 1, 7, 0xd1ffff);
                    pix(5, 2, 5, 1, 0x70deff);
                }
            if (i == Cleanse) {
                pix(6, 1, 3, 13, 0x8deea1);
                pix(1, 6, 13, 3, 0x8deea1);
                pix(6, 6, 3, 3, 0xffffff);
            }
            g->restore();
        } else if (i >= Meteor && i <= Island) {
            g->save();
            g->translate(ic.topLeft());
            g->scale(2, 2);
            auto dot = [&](int x, int y, int dx, int dy, int c) { g->fillRect(x, y, dx, dy, rgb(c)); };
            if (i == Meteor) {
                for (int k = 0; k < 8; k++)
                    dot(3 + k, 9 - k, 4, 3, 0xf16146);
                dot(2, 8, 6, 6, 0xffbb4a);
                dot(3, 9, 3, 3, 0xfff0a2);
            }
            if (i == Caldera) {
                for (int k = 0; k < 6; k++)
                    dot(5 - k, 4 + k * 2, 4 + 2 * k, 2, 0xa48686);
                dot(5, 3, 4, 4, 0xff5532);
                dot(7, 6, 2, 4, 0xffac47);
                dot(4, 1, 1, 1, 0xffbc41);
            }
            if (i == Deluge || i == Island) {
                for (int k = 0; k < 3; k++)
                    dot(1 + k, 9 + k * 2, 12 - k, 1, 0x52dfee);
                if (i == Island) {
                    dot(3, 8, 9, 3, 0xffd57f);
                    dot(7, 4, 1, 5, 0xa36c40);
                    dot(5, 2, 5, 4, 0x58dc7d);
                } else
                    for (int k = 0; k < 3; k++)
                        dot(3 + 4 * k, 1 + k % 2 * 2, 2, 4, 0x56b5ff);
            }
            if (i == WildBloom || i == Drought) {
                if (i == WildBloom)
                    dot(7, 6, 1, 8, 0x64ff92);
                for (int k = 0; k < 8; k++)
                    dot(6 + round(4 * cos(k * .785)), 5 + round(4 * sin(k * .785)), 2, 2,
                        i == Drought ? 0xffa638 : 0xff83c4);
                dot(5, 4, 4, 4, 0xffe26b);
            }
            if (i == Prism)
                for (int k = -6; k <= 6; k++) {
                    int r = (6 - abs(k)) / 2;
                    dot(7 - r, 7 + k, r + 1, 1, 0xffa7ff);
                    dot(8, 7 + k, r, 1, 0x9757e2);
                }
            g->restore();
        } else if (i >= 80 && i <= 90)
            icon(ic, art.animals[i - 80][0]);
        else if (i >= 20 && i < 24)
            icon(ic, art.folk[i - 20][0]);
        else if (i == Mount || i == 68)
            icon(ic, art.peak);
        else if (i == Tree || i == 66 || i == Plant || i == 74 || i == Grow)
            icon(ic, art.plants[i == Plant ? 8 : i == Grow ? 6 : i == 74 ? 5 : 3]);
        else if (i == Camp || i == Supplies || i == Upgrade || i == Inspire)
            icon(ic, art.house[clan][i == Camp       ? House
                                     : i == Upgrade  ? Palace
                                     : i == Supplies ? Store
                                                     : Library]);
        else if (i == Raise || i == Lower || i == Level || i == Stream || i == Bless || i == Heal ||
                 i == Mutate || i == Aura || i == Annex) {
            g->save();
            g->translate(ic.topLeft());
            g->scale(2, 2);
            auto dot = [&](int x, int y, int w, int h, Color c) { g->fillRect(x, y, w, h, c); };
            if (i == Level || i == Lower || i == Raise) {
                for (int h = 0; h < 3; h++) {
                    int y = i == Lower ? 1 : 10;
                    dot(1, y + h, 13, 1, h ? rgb(0x925439) : mint());
                }
                if (i == Level) {
                    dot(2, 5, 11, 2, gold());
                    dot(2, 2, 11, 2, gold());
                } else
                    for (int h = 0; h < 8; h++) {
                        int r = h < 5 ? h : 1;
                        dot(7 - r, i == Lower ? 13 - h : h + 1, 1 + 2 * r, 1, gold());
                    }
            } else if (i == Stream) {
                for (int h = 0; h < 14; h++) {
                    int x = 5 + qRound(3 * sin(h * .55));
                    dot(x - 1, h, 7, 1, mint());
                    dot(x, h, 5, 1, rgb(0x447ccd));
                    dot(x + 1, h, 1, 1, rgb(0x97eaff));
                }
            } else if (i == Annex) {
                dot(2, 1, 1, 13, gold());
                for (int k = 0; k < 10; k++)
                    dot(3 + k, 2 + k / 4, 1, 7 - k / 4, mint());
                dot(5, 4, 3, 3, gold());
            } else if (i == Heal) {
                dot(5, 1, 5, 13, rgb(0xee796c));
                dot(1, 5, 13, 5, rgb(0xee796c));
                dot(7, 3, 1, 9, gold());
                dot(3, 7, 9, 1, gold());
            } else if (i == Mutate) {
                for (int k = 1; k < 14; k++) {
                    int dx = qRound(4 * sin(k * .57));
                    dot(6 + dx, k, 2, 1, mint());
                    dot(6 - dx, k, 2, 1, gold());
                }
            } else if (i == Bless) {
                for (int k = -6; k <= 6; k++) {
                    int r = abs(k) < 2 ? 5 : abs(k) < 4 ? 2 : 0;
                    dot(7 - r, 7 + k, 2 * r + 1, 1, gold());
                }
                dot(6, 6, 3, 3, Qt::white);
            } else
                for (int k = 1; k < 14; k++)
                    dot(k, 4 + qRound(2 * sin(k * .5)), 1, 4 + k % 3, k % 2 ? mint() : rgb(0xc891fa));
            g->restore();
        } else if (i >= 75)
            icon(ic, art.gem);
        else if (i == Rain || i == Cloud || i == Blizzard || i == Heat || i == Chill || i == Soil) {
            auto px = [&](int x, int y, int w, int h, int c) {
                g->fillRect(QRectF(ic.left() + 2 * x, ic.top() + 2 * y, 2 * w, 2 * h), rgb(c));
            };
            if (i == Soil) {
                px(2, 10, 11, 3, 0xba7446);
                px(4, 9, 7, 2, 0xecac62);
                px(7, 4, 1, 6, 0xc0e875);
                px(3, 3, 4, 3, 0x7dc562);
                px(2, 2, 3, 2, 0xc1eb82);
                px(8, 5, 4, 2, 0x46aa76);
                px(10, 3, 3, 3, 0x7cdf93);
            } else if (i == Heat || i == Chill) {
                for (int j = 0; j < 8; j++) {
                    double a = j * .785398;
                    px(6 + qRound(6 * cos(a)), 6 + qRound(6 * sin(a)), 2, 2, i == Heat ? 0xffc448 : 0xa8edff);
                }
                if (i == Heat) {
                    px(3, 5, 8, 4, 0xff8546);
                    px(5, 3, 4, 8, 0xffbd3d);
                    px(4, 4, 6, 5, 0xffd24b);
                    px(5, 4, 3, 2, 0xfff3a5);
                } else
                    for (int j = -4; j <= 4; j++) {
                        px(6 + j, 6 + j, 2, 2, 0x92eaff);
                        px(6 + j, 6 - j, 2, 2, 0x92eaff);
                        px(6 + j, 6, 2, 2, 0xffffff);
                        px(6, 6 + j, 2, 2, 0xffffff);
                    }
            } else {
                px(1, 6, 13, 3, 0x6199c2);
                px(2, 5, 10, 3, 0xbde0ee);
                px(5, 2, 6, 5, 0xdaf6ff);
                px(6, 2, 3, 2, 0xffffff);
                px(10, 4, 3, 3, 0xbde0ee);
                if (i != Cloud)
                    for (int x : {3, 7, 11}) {
                        px(x, 10, 1, 3, i == Rain ? 0x53cafa : 0xffffff);
                        if (i == Blizzard)
                            px(x - 1, 11, 3, 1, 0xddfaff);
                        else
                            px(x - 1, 12, 1, 2, 0x5599d5);
                    }
            }
        } else if (i == Land || i == Water || i == Deep || i >= 60) {
            Color c = i == Land || i == 65    ? rgb(0x93bd5a)
                      : i == Water || i == 61 ? rgb(0x42c7c6)
                      : i == Deep || i == 60  ? rgb(0x24639a)
                      : i == 64 || i == 69    ? gold()
                      : i == 63 || i == 62    ? rgb(0x4ab1db)
                      : i == 73               ? Qt::white
                                              : rgb(0x89b894);
            g->save();
            g->translate(ic.topLeft());
            g->setPen(Qt::NoPen);
            g->setBrush(c.darker(180));
            g->drawPolygon(QPolygon{{1, 10}, {15, 17}, {29, 10}, {29, 20}, {15, 27}, {1, 20}});
            g->setBrush(c.darker(130));
            g->drawPolygon(QPolygon{{1, 10}, {15, 17}, {15, 27}, {1, 20}});
            g->setBrush(c);
            g->drawPolygon(QPolygon{{1, 10}, {15, 3}, {29, 10}, {15, 17}});
            if (i == Land) {
                g->fillRect(QRect(7, 6, 2, 5), rgb(0x589041));
                g->fillRect(QRect(9, 4, 2, 6), rgb(0xbde970));
                g->fillRect(QRect(19, 8, 3, 3), rgb(0xffdd85));
                g->fillRect(QRect(16, 18, 8, 2), rgb(0x664535));
            } else if (i == Water || i == Deep) {
                for (int x : {5, 13, 21})
                    g->fillRect(QRect(x, 8, 4, 2), rgb(0xa6f5f5));
                g->fillRect(QRect(17, 17, 2, 6), rgb(0x53b0c6));
            }
            g->fillRect(QRect(8, 9, 7, 2), c.lighter(135));
            g->fillRect(QRect(16, 12, 4, 1), c.lighter(145));
            g->restore();
        } else {
            static const QMap<int, QString> glyphs{
                {Look, "⌖"},  {Stream, "≋"},     {Raise, "▲"},    {Lower, "▼"},  {Level, "═"}, {Soil, "✿"},
                {Annex, "⚑"}, {Rain, "☂"},       {Blizzard, "❄"}, {Cloud, "☁"},  {Heat, "☀"},  {Chill, "❅"},
                {Wet, "≋"},   {NextSeason, "◷"}, {Heal, "✚"},     {Mutate, "✧"}, {Aura, "✦"},  {Copy, "▣"},
                {Paste, "▤"}, {Fill, "◩"},       {Pick, "⌕"}};
            text(ic, glyphs.value(i, "◆"), 23, i % 2 ? gold() : mint());
        }
        if (starred.contains(i))
            text(r.adjusted(0, 0, -5, -31), "★", 12, gold(), Qt::AlignRight);
        text(r.adjusted(2, tab == 9 ? 33 : 39, -2, 0), toolName(i), width > 94 ? 15 : 13,
             i == tool ? mint() : rgb(0xe9e9de), Qt::AlignCenter, true);
        QString tip = toolName(i) + tr2("  ·  ПКМ в избранное", "  ·  Right-click to star");
        if (i >= People && i < Camp)
            tip = tr2("На суше появятся жители, всего ", "Place settlers on land, group of ") +
                  num(1 + radius * 2);
        if (i == Inspire)
            tip = tr2("Ускорить исследования поселения", "Boost the town’s research");
        if (i >= Meteor && i <= Wildfire)
            tip = word(
                "Удар через 5 тактов. Разрушает кварталы, оставляет руду|Лава уничтожает дома и перекрывает "
                "пути|Вода смывает поля и дома в низинах|Падает урожай, иссякают запасы еды|Возвращает влагу "
                "и плодородие|Создаёт залежи самоцветов для добычи|Поднимает сушу с пляжем|Мгновенный взрыв. "
                "Смертельно в центре|Ломает дома и дороги вдоль трещины|Мороз ранит жителей и портит "
                "урожай|Гасит бедствие и возвращает равнину|Огонь идёт по растениям и постройкам",
                "Impact in 5 ticks. Destroys blocks, leaves ore|Lava destroys homes and blocks paths|Flood "
                "washes away lowland fields and homes|Crops fail and food stocks shrink|Restores soil "
                "moisture and fertility|Creates mineable gems|Raises a sandy island|Instant blast. Lethal at "
                "the centre|Breaks buildings and roads along a fault|Cold hurts residents and spoils "
                "crops|Stops hazards and restores plains|Fire spreads through plants and buildings",
                i - Meteor);
        if (timed(i))
            tip += tr2(" · Радиус ", " · Radius ") + num(max(1, radius));
        if (i == Supplies)
            tip = tr2("Добавить по 90 единиц на склад", "Add 90 of each resource to storage");
        if (i == Upgrade)
            tip = tr2("Повысить уровень ближайшей постройки", "Upgrade the closest building");
        if (i == Camp)
            tip = tr2("Поставьте лагерь выбранного народа", "Found a camp of the selected people");
        if (i == Fill)
            tip = tr2("Связный биом меняется на воду или равнину", "Swap connected biome to sea or plain");
        if (i == Annex)
            tip = tr2("Подчинить поселение ближайшей державе", "Join nearest kingdom");
        if (i >= Land && i <= Level)
            tip = word("Создать равнину|Залить мелководьем|Углубить океан|Поднять горы|Провести "
                       "русло|Повысить рельеф|Понизить рельеф|Выровнять высоту",
                       "Create plain|Paint shallows|Deepen ocean|Raise mountains|Draw a river|Raise "
                       "terrain|Lower terrain|Level altitude",
                       i - 1);
        if (i >= AnimalTool && i <= 90)
            tip = tr2("Добавить животных на карте", "Place wildlife");
        if (i >= Biome && i < 75)
            tip = tr2("Заменить биом под кистью", "Replace biome under brush");
        if (i >= Bless && i <= Aura)
            tip = word("Дать особый дар|Восстановить здоровье|Изменить черту|Создать сияние",
                       "Grant gift|Restore health|Change trait|Create an aurora", i - Bless);
        if (i == tool)
            g->fillRect(QRectF(r.left() + 6, r.bottom() - 4, r.width() - 12, 3), mint());
        area(
            r,
            [this, i] {
                choose(i);
                if (tab == 8)
                    tab = 0;
            },
            tip, i);
    }
    y += 135;
    btn({x, y, 92, 27}, toolName(0), [this] { choose(0); }, tool == 0, "", 13);
    btn({x + 97, y, 36, 27}, "−", [this] { radius = max(timed(tool) ? 1 : 0, radius - 1); });
    text({x + 133, y, 100, 27},
         timed(tool) ? tr2("Радиус ", "Radius ") + num(max(1, radius))
                     : tr2("Кисть ", "Brush ") + num(radius * 2 + 1),
         14, muted());
    btn({x + 233, y, 36, 27}, "+", [this] { radius = min(32, max(timed(tool) ? 1 : 0, radius) + 1); });
    if (timed(tool))
        text({x + 274, y, 51, 27}, "○", 19, mint());
    else
        btn(
            {x + 274, y, 51, 27}, shape ? "□" : "○", [this] { shape ^= 1; }, false,
            tr2("Форма кисти", "Brush shape"), 19);
    btn({x + 330, y, 49, 27}, "↶", [this] { reverse(false); }, false, "Ctrl+Z", 19);
    btn({x + 384, y, 49, 27}, "↷", [this] { reverse(true); }, false, "Ctrl+Y", 19);
    if (tab == 2)
        btn(
            {x + 438, y, 95, 27}, race(clan), [this] { clan = (clan + 1) % 4; }, false,
            tr2("Народ лагеря", "Camp people"), 13);
    int p = under(mouse);
    text({x + span - 305, y, 300, 27},
         p < 0 || covered(mouse) ? toolName(tool)
                                 : biome(w.map[p].g) + "   ·   " + num(p % w.n) + " , " + num(p / w.n) +
                                       "   ·   " + num(w.temp(p) - 35) + " °C",
         14, gold(), Qt::AlignRight | Qt::AlignVCenter);
}
