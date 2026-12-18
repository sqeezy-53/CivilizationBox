#include "game.h"
#include <span>
void Game::edit(QString label, QString &value) {
    bool ok = false;
    auto s = QInputDialog::getText(this, "Civilization Box", label, QLineEdit::Normal, value, &ok);
    if (ok)
        value = s.trimmed().left(64);
    held.clear();
}
void Game::toggle(int x, int y, int width, QString label, bool &value) {
    btn(
        {double(x), double(y), double(width), 33}, (value ? "✓   " : "○   ") + label,
        [this, &value] {
            value = !value;
            preferences(true);
        },
        value);
}
void Game::bump(int x, int y, int width, QString label, int &value, int low, int high, int by) {
    btn({double(x), double(y), 38, 32}, "−", [this, &value, low, by] {
        value = max(low, value - by);
        preferences(true);
    });
    text({x + 39., double(y), width - 78., 32}, label + "   " + num(value), 15);
    btn({x + width - 38., double(y), 38, 32}, "+", [this, &value, high, by] {
        value = min(high, value + by);
        preferences(true);
    });
}
void Game::slider(int x, int y, int width, QString label, int &value, bool preview) {
    text({double(x), double(y), width * .53, 30}, label, 15, muted(), Qt::AlignLeft | Qt::AlignVCenter);
    QRectF r(x + width * .53, y + 2., width * .39, 28);
    box(r.adjusted(0, 11, 0, -11), rgb(0x2a4054), 3);
    g->fillRect(QRectF(r.left(), r.top() + 11, r.width() * value / 100., 6), mint());
    box({r.left() + r.width() * value / 100. - 5, r.top() + 6, 10, 16}, gold(), 4);
    text({r.right() + 4, r.y(), 36, 28}, num(value), 14);
    area(r, [this, r, &value, preview] {
        value = clamp(qRound((mouse.x() - r.x()) / r.width() * 100), 0, 100);
        if (preview)
            previewDirty = true;
        else
            preferences(true);
    });
}
void Game::modal() {
    g->fillRect(QRectF(0, 0, sw, sh), Color(5, 12, 26, 168));
    panel = {floor(sw / 2 - 470), floor(sh / 2 - 309), 940, 618};
    block(panel);
    box(panel.adjusted(6, 6, -6, -panel.height() + 62), rgb(0x20364d), 8, Color(66, 98, 122));
    g->fillRect(QRectF(panel.left() + 14, panel.top() + 61, 312, 2), mint());
    int x = panel.left() + 30, y = panel.top() + 18;
    text({double(x), double(y), 770, 40},
         word("||Создать мир|Сценарии|Настройки|Миры|Об игре|Законы мира|Статистика|Летопись|Слои "
              "карты|Достижения|Управление|Совет держав",
              "||Create world|Scenarios|Settings|Worlds|About|World rules|Statistics|Chronicle|Map "
              "layers|Achievements|Controls|Council of realms",
              page),
         26, gold(), Qt::AlignLeft | Qt::AlignVCenter, true);
    btn({x + 834., double(y), 46, 38}, "×", [this] { closePanel(); }, false, "Esc", 24);
    g->fillRect(QRectF(x, y + 53, 880, 1), Color(132, 161, 188, 77));
    switch (page) {
    case Council:
        diplomacy();
        break;
    case Create:
        create();
        break;
    case Scenarios:
        scenarios();
        break;
    case Settings:
    case Keys:
        settings();
        break;
    case RulesPage:
        rules();
        break;
    case Saves:
        saves();
        break;
    case Layers:
        layers();
        break;
    case Journal:
        journal();
        break;
    case Stats:
        stats();
        break;
    case Honours:
        honours();
        break;
    case About:
        icon({x + 390., y + 81., 100, 100}, art.logo);
        text({double(x), y + 187., 880, 58}, "Civilization Box", 35, gold(), Qt::AlignCenter, true);
        text({double(x), y + 242., 880, 36},
             "1.0.0-rc4   ·   The Living World   ·   C++20   /   Qt 6   ·   GPL-3.0", 16, mint());
        text({x + 95., y + 304., 690, 130},
             tr2("Нарисуйте берега, поселите несколько народов и наблюдайте за сменой поколений. Поселения "
                 "сами распределяют работу, строят дома, исследуют технологии и торгуют. Откройте летопись, "
                 "чтобы узнать историю своей карты.",
                 "Draw coastlines, place different peoples and watch generations change. Settlements "
                 "distribute jobs, build homes, research technologies and trade. Open the chronicle to "
                 "explore their story."),
             19, muted(), Qt::AlignCenter, false, true);
        pageBtn(x + 320, y + 490, 240, tr2("Достижения", "Achievements"), Honours);
        break;
    }
}
void Game::refreshPreview() {
    Config c = cfg;
    c.size = min(256, c.size);
    preview.generate(c);
    thumb = Art::terrain(preview);
    previewDirty = false;
}
void Game::create() {
    double x = panel.x() + 30, y = panel.y() + 86;
    if (previewDirty)
        refreshPreview();
    auto name = word("Суперконтинент|Континенты|Архипелаг|Большой остров|Малые острова|Пустыня|Мир "
                     "льда|Тропики|Случайный|Пустой океан|Плоский мир",
                     "Supercontinent|Continents|Archipelago|Large island|Small "
                     "islands|Desert|Frozen|Tropics|Random|Ocean|Flat world",
                     cfg.preset);
    btn({x, y, 42, 36}, "‹", [this] {
        cfg.preset = (cfg.preset + 10) % 11;
        previewDirty = true;
    });
    text({x + 44, y, 275, 36}, name, 18, mint(), Qt::AlignCenter, true);
    btn({x + 322, y, 42, 36}, "›", [this] {
        cfg.preset = (cfg.preset + 1) % 11;
        previewDirty = true;
    });
    g->drawImage(QRectF(x, y + 46, 364, 364), thumb);
    btn({x, y + 420, 232, 36}, "Seed    " + QString::number(cfg.seed), [this] {
        QString s = QString::number(cfg.seed);
        edit("Seed", s);
        bool ok;
        U n = s.toUInt(&ok);
        if (ok) {
            cfg.seed = n;
            previewDirty = true;
        }
    });
    btn({x + 239, y + 420, 125, 36}, tr2("Случайный", "Shuffle"), [this] {
        cfg.seed = QRandomGenerator::global()->generate();
        previewDirty = true;
    });
    text({x, y + 465, 364, 37}, tr2("Предпросмотр  ·  до 256 × 256", "Preview  ·  up to 256 × 256"), 14,
         muted());
    x += 403;
    for (int k = 0; k < 5; k++)
        btn(
            {x + k * 96, y, 90, 36}, num(128 << k),
            [this, k] {
                cfg.size = 128 << k;
                previewDirty = true;
            },
            cfg.size == (128 << k));
    for (int i = 0; i < 10; i++)
        slider(
            x, y + 54 + 36 * i, 465,
            word("Уровень воды|Рельеф|Горы|Температура|Влажность|Плодородие|Растительность|Ресурсы|Размер "
                 "островов|Реки и озёра",
                 "Water level|Elevation|Mountains|Temperature|Humidity|Fertility|Vegetation|Resources|Island "
                 "size|Rivers and lakes",
                 i),
            cfg.v[i], true);
    btn({x, y + 423, 474, 33}, tr2("Сбросить параметры", "Reset parameters"), [this] {
        cfg.v = Config{}.v;
        previewDirty = true;
    });
    btn({x, y + 467, 474, 45}, tr2("Создать мир", "Create world"), [this] { begin(-1); }, true, "", 18);
}
void Game::scenarios() {
    double x = panel.x() + 30, y = panel.y() + 87;
    for (int i = 0; i < 13; i++) {
        auto name = word("Начало цивилизации|Четыре народа|Островные королевства|Великая пустыня|Золотой "
                         "век|Новый мир|Волшебные земли|Эпоха королевств|Разделённый континент|Великий "
                         "архипелаг|Распад империи|Мир тысячи лет|Мирная цивилизация",
                         "Dawn of civilization|Four peoples|Island kingdoms|Great desert|Golden age|New "
                         "world|Enchanted lands|Age of kingdoms|Divided continent|Great archipelago|Falling "
                         "empire|A thousand years|Peaceful lands",
                         i);
        btn(
            {x, y + i * 33, 377, 30}, name, [this, i] { scenario = i; }, scenario == i, "", 17,
            &art.house[i % 4][i + 2]);
    }
    text({x, y + 431, 377, 77},
         word("Три лагеря на острове. Проследите за первыми поколениями.|Четыре народа осваивают один "
              "материк.|Гавани и мореходы среди разрозненных островов.|Воды мало. Помогите урожаю пережить "
              "засуху.|Откройте развитые города с сотнями жителей.|1024 × 1024. Целый мир без "
              "обитателей.|Лунные духи, кристаллы и волшебные леса.|Союз и спор за земли. F4 открывает "
              "совет.|Четыре народа делят материк.|Гавани после нескольких лет торговли.|Провинции близки к "
              "отделению.|Тысяча лет симуляции при запуске. Превью показывает исходный мир.|Державы без войн "
              "и восстаний.",
              "Three camps on an island. Follow the first generations.|Four cultures share a "
              "continent.|Harbours among scattered islands.|Water is scarce. Help crops survive.|Explore "
              "established cities and hundreds of citizens.|1024 × 1024 with no inhabitants.|Moon spirits, "
              "crystals and fey woods.|Allies and disputed lands. F4 for council.|Four cultures share the "
              "land.|Mature ports and islands.|Restless provinces.|Simulate 1000 years at start. Preview "
              "shows initial terrain.|No wars or revolts.",
              scenario),
         17, muted(), Qt::AlignCenter, false, true);
    auto &im = scenarioPic[scenario];
    if (im.isNull()) {
        World a;
        a.scenario(scenario == 11 ? 0 : scenario);
        im = Art::terrain(a).scaled(432, 432);
        QPainter q(&im);
        for (auto &t : a.towns)
            q.drawImage(QRect((t.pos % a.n) * 432 / a.n - 10, (t.pos / a.n) * 432 / a.n - 16, 22, 25),
                        art.house[t.race][House]);
    }
    g->drawImage(QRectF(x + 431, y, 432, 432), im);
    btn({x + 431, y + 450, 432, 53}, tr2("Начать", "Begin"), [this] { begin(scenario); }, true, "", 18);
}
void Game::settings() {
    double x = panel.x() + 30, y = panel.y() + 87;
    if (page == Keys) {
        for (int i = 0; i < 7; i++) {
            text({x, y + i * 54, 444, 40},
                 word("Вверх|Влево|Вниз|Вправо|Пауза|Полный экран|Вся карта",
                      "Up|Left|Down|Right|Pause|Fullscreen|Fit map", i),
                 17);
            btn(
                {x + 460, y + i * 54, 260, 40}, keyboard == i ? "…" : QKeySequence(opt.keys[i]).toString(),
                [this, i] { keyboard = i; }, keyboard == i);
        }
        text({x, y + 395, 880, 70},
             tr2("Колесо — масштаб  ·  СКМ — панорама  ·  ПКМ — осмотр  ·  [ ] — размер кисти\nCtrl+S — слот "
                 "1   ·   Ctrl+Z / Y — отменить / повторить   ·   Esc — назад",
                 "Wheel zoom  ·  Middle drag pan  ·  Right inspect  ·  [ ] brush size\nCtrl+S slot 1   ·   "
                 "Ctrl+Z / Y undo / redo   ·   Esc back"),
             16, muted(), Qt::AlignCenter, false, true);
        return;
    }
    btn(
        {x, y, 196, 36}, opt.en ? "English" : "Русский",
        [this] {
            opt.en = !opt.en;
            preferences(true);
        },
        true);
    pageBtn(x + 209, y, 200, tr2("Клавиши", "Controls"), Keys);
    btn(
        {x, y + 47, 196, 33}, tr2("Полный экран", "Fullscreen"),
        [this] {
            isFullScreen() ? showNormal() : showFullScreen();
            preferences(true);
        },
        isFullScreen());
    btn(
        {x + 209, y + 47, 200, 33}, tr2("Без рамки", "Borderless"),
        [this] {
            opt.border = !opt.border;
            setWindowFlag(Qt::FramelessWindowHint, opt.border);
            show();
            preferences(true);
        },
        opt.border);
    for (int i = 0; i < 4; i++) {
        QSize s = array<QSize, 4>{{{1280, 720}, {1920, 1080}, {2560, 1440}, {3440, 1440}}}[i];
        btn(
            {x + i * 104, y + 91, 97, 32}, num(s.width()) + "×" + num(s.height()),
            [this, s] {
                showNormal();
                resize(s);
                preferences(true);
            },
            size() == s, "", 13);
    }
    bump(x, y + 137, 410, tr2("Интерфейс %", "UI %"), opt.scale, 80, 130, 5);
    bump(x, y + 182, 410, tr2("Камера %", "Camera %"), opt.speed, 40, 200, 10);
    bump(x, y + 227, 410, tr2("Масштаб %", "Zoom %"), opt.sens, 40, 200, 10);
    bump(x, y + 272, 410, tr2("Детали %", "Detail %"), opt.detail, 40, 160, 10);
    for (int i = 0; i < 3; i++)
        btn(
            {x + i * 139, y + 316, 132, 34}, num(30 << i) + " FPS",
            [this, i] {
                opt.fps = 30 << i;
                loop.setInterval(1000 / opt.fps);
                preferences(true);
            },
            opt.fps == (30 << i));
    toggle(x, y + 364, 201, tr2("Освещение", "Lighting"), opt.lights);
    toggle(x + 209, y + 364, 201, tr2("Вода", "Water"), opt.water);
    toggle(x, y + 410, 201, tr2("Частицы", "Particles"), opt.fx);
    toggle(x + 209, y + 410, 201, tr2("Имена", "Names"), opt.names);
    toggle(x, y + 456, 201, tr2("Дрожание", "Camera shake"), opt.shake);

    x += 464;
    for (int i = 0; i < 5; i++)
        slider(x, y + i * 45, 406,
               word("Громкость|Музыка|Окружение|Эффекты|Интерфейс", "Master|Music|Ambience|Effects|Interface",
                    i),
               opt.vol[i]);
    toggle(x, y + 249, 408, tr2("Автосохранение каждые 2 мин", "Autosave every 2 min"), opt.autosave);
    toggle(x, y + 295, 408, tr2("Уведомления", "Notifications"), opt.notify);
    toggle(x, y + 341, 408, tr2("Подсказки", "Tooltips"), opt.tips);
    pageBtn(x, y + 405, 408, tr2("Достижения", "Achievements"), Honours);
    btn({x, y + 458, 408, 45}, tr2("Готово", "Done"), [this] { closePanel(); }, true);
}
void Game::saves() {
    double x = panel.x() + 30, y = panel.y() + 86;
    for (int i = 0; i < 6; i++) {
        bool exists = QFile::exists(path(i));
        QString label = prefs
                            .value("name" + num(i), i == 0 ? tr2("Автосохранение", "Autosave")
                                                           : tr2("Мир ", "World ") + num(i))
                            .toString();
        QRectF r(x, y + i * 85, 530, 76);
        box(r, slot == i ? rgb(0x23554f) : rgb(0x202f44), 8, slot == i ? mint() : rgb(0x35455b));
        if (exists) {
            QImage im(path(i) + ".png");
            icon({x + 7, r.y() + 5, 66, 66}, im);
        } else
            icon({x + 17, r.y() + 12, 45, 46}, art.logo);
        text(r.adjusted(90, 5, -12, -36), label, 18, gold(), Qt::AlignLeft | Qt::AlignVCenter, true);
        text(r.adjusted(90, 34, -12, -5),
             exists ? tr2("Год ", "Year ") + num(prefs.value("day" + num(i)).toInt() / Year + 1) + "   ·   " +
                          metric(0) + "  " + prefs.value("pop" + num(i)).toString() + "   ·   " +
                          QFileInfo(path(i)).lastModified().toString("dd.MM hh:mm")
                    : tr2("Свободно", "Empty"),
             14, muted(), Qt::AlignLeft | Qt::AlignVCenter);
        area(r, [this, i] { slot = i; });
    }
    x += 552;
    bool exists = QFile::exists(path(slot));
    auto item = [&](QString label, std::function<void()> cb, bool on = false) {
        btn({x, y, 325, 42}, label, cb, on);
        y += 52;
    };
    auto confirm = [this] {
        return QMessageBox::question(this, "Civilization Box",
                                     tr2("Заменить мир в слоте?", "Overwrite this slot?")) ==
               QMessageBox::Yes;
    };
    if (playing && slot)
        item(
            tr2("Сохранить", "Save"),
            [this, exists, confirm] {
                if (!exists || confirm())
                    save(slot);
            },
            true);
    if (exists) {
        item(tr2("Загрузить", "Load"), [this] { load(slot); }, true);
        item(tr2("Переименовать", "Rename"), [this] {
            QString s = prefs.value("name" + num(slot)).toString();
            edit(tr2("Название", "Name"), s);
            if (!s.isEmpty())
                prefs.setValue("name" + num(slot), s);
        });
        item(tr2("Экспорт", "Export"), [this] {
            QString f = QFileDialog::getSaveFileName(this, "Civilization Box", "world.cbox", "*.cbox");
            if (f.isEmpty())
                return;
            World a;
            bool ok = a.load(path(slot)) && a.save(f);
            toastMsg(ok ? "OK" : tr2("Ошибка", "Error"));
        });
        item(tr2("Удалить", "Delete"), [this] {
            if (QMessageBox::question(this, "Civilization Box",
                                      tr2("Удалить мир и резервную копию?", "Delete world and backup?")) ==
                QMessageBox::Yes) {
                for (QString e : QStringList{"", ".bak", ".png"})
                    QFile::remove(path(slot) + e);
                prefs.remove("name" + num(slot));
            }
        });
    }
    if (QFile::exists(path(slot) + ".bak"))
        item(tr2("Открыть резервную копию", "Open backup"), [this] { load(slot, true); });
    item(tr2("Импортировать и открыть", "Import and open"), [this] {
        QString f = QFileDialog::getOpenFileName(this, "Civilization Box", {}, "*.cbox");
        if (f.isEmpty())
            return;
        World a;
        if (a.load(f)) {
            tutorial = -1;
            start(std::move(a));
        } else
            toastMsg(tr2("Ошибка формата", "Invalid file"));
    });
    text({x, y + 15, 325, 80},
         tr2("Ctrl+S перезаписывает первый ручной слот. Предыдущая версия хранится в .bak.",
             "Ctrl+S overwrites manual slot 1. Its previous version stays in .bak."),
         15, muted(), Qt::AlignCenter, false, true);
}
void Game::rules() {
    double x = panel.x() + 30, y = panel.y() + 90;
    for (int i = 0; i < 4; i++)
        btn({x + i * 222, y, 212, 38},
            word("Стандарт|Мирный|Эволюция|Творчество", "Standard|Peaceful|Evolution|Creative", i),
            [this, i] {
                w.rules.fill(true);
                w.laws = {true, true, true, true, i == 1};
                w.fast = i == 2 ? 3 : 1;
                if (i == 1 || i == 3)
                    w.rules[Conflict] = false;
                if (i == 3)
                    w.rules[Ageing] = w.rules[Hunger] = w.rules[Weather] = false;
                dirty = true;
            });
    y += 62;
    for (int i = 0; i < Rules; i++)
        toggle(x + i % 2 * 445, y + (i / 2) * 50, 432,
               word("Рождения|Старение|Голод|Потомство животных|Рост растений|Колонизация|Наука|Новые "
                    "государства|Конфликты|Торговля|Погода|Сезоны",
                    "Births|Ageing|Hunger|Animal breeding|Plant spread|Colonization|Research|State "
                    "formation|Disputes|Trade|Weather|Seasons",
                    i),
               w.rules[i]);
    bump(x, y + 311, 432, tr2("Лимит жителей", "Population cap"), w.cap, 100, 30000, 500);
    bump(x + 445, y + 311, 432, tr2("Сдвиг температуры", "Temperature shift"), w.climate, -50, 50, 5);
    btn({x, y + 427, 880, 37}, tr2("Дипломатические законы", "Diplomatic laws"), [this] {
        desk = 3;
        setPage(Council);
    });
    text({x, y + 366, 880, 56},
         tr2("Лимит ограничивает появление новых жителей. Уже живущие останутся в мире.",
             "The cap blocks new spawns and births. Existing residents stay."),
         15, muted());
}
void Game::layers() {
    double x = panel.x() + 30, y = panel.y() + 92;
    for (int i = 0; i < 14; i++)
        btn(
            {x + i % 3 * 295, y + i / 3 * 79, 282, 69}, mapName(i),
            [this, i] {
                layer = i;
                refresh();
                setPage(Play);
            },
            layer == i, "", 17,
            i == 0    ? &art.logo
            : i == 10 ? &art.ship
            : i == 7  ? &art.gem
                      : nullptr);
    btn({x + 590, y + 316, 282, 69}, tr2("Заливка ", "Fill ") + num(fill) + "%", [this] {
        fill = (fill + 25) % 125;
        territory();
    });
    text({x, y + 402, 870, 60},
         tr2("Области влияния зависят от численности жителей. Цвет подписей соответствует державе.",
             "Influence grows with population. Labels use realm colours."),
         16, muted());
}
void Game::honours() {
    double x = panel.x() + 30, y = panel.y() + 90;
    for (int i = 0; i < 8; i++) {
        QRectF r(x + i % 2 * 444, y + i / 2 * 120, 431, 103);
        box(r, rgb(0x1d2c43));
        bool done = achieved.contains(i);
        text(r.adjusted(0, 0, -339, 0), done ? "★" : "☆", 38, done ? gold() : muted());
        text(r.adjusted(84, 4, -12, -4),
             word("Первое поселение|Первое королевство|1000 жителей в городе|Мир держав через тысячу "
                  "лет|Четыре народа|Три морских пути|Долгожитель — 100 лет|5000 жителей мира",
                  "First camp|First kingdom|City of a thousand|Kingdoms after a millennium|Four "
                  "peoples|Three sea lanes|A hundred years old|World of five thousand",
                  i),
             17, done ? mint() : muted(), Qt::AlignVCenter | Qt::AlignLeft, true, true);
    }
}
void Game::stats() {
    double x = panel.x() + 30, y = panel.y() + 85;
    for (int i = 0; i < 17; i++)
        btn(
            {x + i % 6 * 147, y + i / 6 * 36, 141, 31}, metric(i), [this, i] { stat = i; }, stat == i, "",
            14);
    y += 121;
    auto get = [this](const Sample &h) {
        return stat < 14    ? h.value[stat]
               : stat == 14 ? h.stock[good]
               : stat == 15 ? h.made[good]
                            : h.used[good];
    };
    if (stat >= 14)
        btn(
            {x + 319, y, 220, 31}, "‹  " + resource(good) + "  ›", [this] { good = (good + 1) % Resources; },
            true);
    text({x, y, 313, 32},
         metric(stat) + "   " +
             (stat == 0           ? num(w.people.size())
              : w.history.empty() ? "—"
                                  : num(get(w.history.back()))),
         19, gold(), Qt::AlignLeft | Qt::AlignVCenter, true);
    QRectF chart(x, y + 43, 552, 276);
    box(chart, rgb(0x0d1828));
    int lo = 0, hi = 1;
    if (stat < 14)
        btn({x + 355, y, 192, 32},
            period ? num(period) + tr2(" лет", " years") : tr2("Вся история", "All years"), [this] {
                period = period == 0 ? 25 : period == 25 ? 100 : period == 100 ? 500 : 0;
            });
    int first = period && stat < 14 ? max(0, int(w.history.size()) - period) : 0;
    auto series = std::span(w.history).subspan(first);
    for (auto &h : series) {
        if (stat >= 1 && stat <= 4)
            for (int r = 1; r <= 4; r++)
                hi = max(hi, h.value[r]);
        lo = min(lo, get(h));
        hi = max(hi, get(h));
    }
    for (int i = 0; i < 5; i++) {
        double yy = chart.y() + 18 + i * 60;
        g->fillRect(QRectF(x + 65, yy, 475, 1), rgb(0x293d53));
        text({x + 1, yy - 13, 61, 26}, num(hi - int((hi - lo) * i * .25)), 13, muted());
    }
    QPolygonF line;
    int j = 0;
    for (auto &h : series)
        line << QPointF(x + 65 + 475. * j++ / max(1, int(series.size()) - 1),
                        chart.top() + 18 + (hi - get(h)) * 240. / (hi - lo));
    g->setRenderHint(QPainter::Antialiasing, true);
    g->setPen(QPen(mint(), 2.3));
    g->drawPolyline(line);
    if (stat >= 1 && stat <= 4)
        for (int k = 1; k <= 4; k++) {
            QPolygonF group;
            int at = 0;
            for (auto &h : series)
                group << QPointF(x + 65 + 475. * at++ / max(1, int(series.size()) - 1),
                                 chart.top() + 18 + (hi - h.value[k]) * 240. / (hi - lo));
            g->setPen(QPen(flag(k - 1), stat == k ? 3 : 1.6));
            g->drawPolyline(group);
            text({x + 208 + 84. * (k - 1), y + 324, 80, 40}, race(k - 1), 14, flag(k - 1));
        }
    if (!series.empty() && chart.contains(mouse)) {
        int at = clamp(qRound((mouse.x() - x - 65) / 475 * (series.size() - 1)), 0, int(series.size()) - 1);
        auto &h = series[at];
        QRectF tip(clamp(mouse.x() - 80, x, x + 390), mouse.y() - 42, 161, 33);
        box(tip);
        text(tip, tr2("Год ", "Year ") + num(h.day / Year + 1) + "  ·  " + num(get(h)), 15, gold());
    }
    g->setRenderHint(QPainter::Antialiasing, false);
    if (w.history.size() < 2)
        text(chart, tr2("Первая точка появится через год", "First sample after a year"), 16, muted());
    text({x, y + 324, 202, 40},
         tr2("Годы  ", "Years  ") + num(w.history.empty() ? 0 : series.front().day / Year) + "  —  " +
             num(w.day / Year),
         15, muted());
    x += 572;
    if (stat == 10) {
        array<int, 11> count{}, energy{}, young{};
        for (auto &b : w.beasts) {
            count[b.type]++;
            energy[b.type] += b.energy;
            young[b.type] += b.age < Year;
        }
        text({x, y, 305, 34}, tr2("Вид · всего / дети / энергия", "Species · count / young / energy"), 14,
             mint());
        for (int i = 0; i < 11; i++) {
            icon({x, y + 34 + i * 29, 28, 28}, art.animals[i][0]);
            text({x + 32, y + 34 + i * 29, 273, 28},
                 beast(i) + "   " + num(count[i]) + " / " + num(young[i]) + " / " +
                     num(energy[i] / max(1, count[i])),
                 14, muted(), Qt::AlignVCenter | Qt::AlignLeft);
        }
        return;
    }
    btn(
        {x, y, 306, 32},
        word("Крупнейшие города|Старейшие державы|Открытия культур|Долгожители",
             "Largest towns|Oldest kingdoms|Culture discoveries|Oldest residents", ranking) +
            "  ›",
        [this] { ranking = (ranking + 1) % 4; }, true);
    if (ranking == 3) {
        vector<const Person *> sorted;
        for (auto &a : w.people)
            sorted.push_back(&a);
        std::partial_sort(sorted.begin(), sorted.begin() + min<size_t>(8, sorted.size()), sorted.end(),
                          [](auto *a, auto *b) { return a->born < b->born; });
        for (int j = 0; j < min(8, int(sorted.size())); j++) {
            auto *a = sorted[j];
            btn(
                {x, y + 42 + j * 41, 306, 36},
                w.pname(a->id, a->race, a->family) + "   " + num((w.day - a->born) / Year),
                [this, id = a->id] {
                    setPage(Play);
                    choose(Look);
                    inspect = Citizen;
                    selected = id;
                    dossier = 0;
                    follow();
                },
                false, "", 15, &art.character(*a, 0, 0));
        }
        return;
    }
    vector<int> v;
    for (int k = 0; k < int(w.towns.size()); k++)
        if (w.towns[k].count && (ranking != 1 || w.towns[k].state))
            v.push_back(k);
    auto score = [this](const Town &t) {
        return ranking == 1   ? (w.day - t.born) / Year
               : ranking == 2 ? std::popcount(unsigned(t.tech))
                              : t.count;
    };
    std::sort(v.begin(), v.end(),
              [this, score](int a, int b) { return score(w.towns[a]) > score(w.towns[b]); });
    for (int k = 0; k < min(int(v.size()), 8); k++) {
        int i = v[k];
        auto &t = w.towns[i];
        btn(
            {x, y + 42 + k * 41, 306, 36}, t.name + "    " + num(score(t)),
            [this, i] {
                setPage(Play);
                choose(Look);
                selected = i;
                dossier = 0;
                inspect = City;
                focus(w.towns[i].pos);
            },
            false, "", 15, &art.house[t.race][House]);
    }
}
void Game::journal() {
    double x = panel.x() + 30, y = panel.y() + 84;
    btn({x, y, 304, 37}, query.isEmpty() ? tr2("Поиск", "Search") : query, [this] {
        edit(tr2("Поиск", "Search"), query);
        scroll = 0;
    });
    btn({x + 315, y, 110, 37}, tr2("Сброс", "Reset"), [this] {
        eventFilter = -1;
        query.clear();
        scroll = 0;
    });
    btn({x + 710, y, 169, 37}, tr2("Архив войн", "War archive"), [this] {
        desk = 2;
        setPage(Council);
    });
    btn({x + 439, y, 263, 37},
        eventFilter < 0           ? tr2("Все события  ›", "All events  ›")
        : eventFilter == Damage   ? tr2("Потери  ›", "Losses  ›")
        : eventFilter == CropLoss ? tr2("Запасы  ›", "Supplies  ›")
                                  : eventText({0, eventFilter, -1, -1, 0}) + "  ›",
        [this] {
            eventFilter = eventFilter + 1 == EventCount ? -1 : eventFilter + 1;
            scroll = 0;
        });
    vector<int> rows;
    for (int i = int(w.log.size()) - 1; i >= 0; i--) {
        auto &e = w.log[i];
        if ((eventFilter < 0 || eventFilter == e.kind) &&
            (query.isEmpty() || eventText(e).contains(query, Qt::CaseInsensitive)))
            rows.push_back(i);
    }
    maxScroll = max(0, (int(rows.size()) - 11) * 36);
    scroll = min(scroll, maxScroll);
    for (int j = 0; j < 11 && j + scroll / 36 < int(rows.size()); j++) {
        auto &e = w.log[rows[j + scroll / 36]];
        QRectF r(x, y + 52 + j * 37, 880, 34);
        box(r, r.contains(mouse) ? rgb(0x35475d) : rgb(0x1a293c), 5);
        text(r.adjusted(7, 0, -746, 0), num(e.day / Year + 1) + "  /  " + num(e.day % Year + 1), 14, gold());
        text(r.adjusted(154, 0, -12, 0), eventText(e), 15, muted(), Qt::AlignVCenter | Qt::AlignLeft);
        if (e.pos >= 0)
            area(r, [this, e] {
                setPage(Play);
                choose(Look);
                focus(e.pos, 17);
                if (e.town >= 0) {
                    selected = e.town;
                    inspect = City;
                }
            });
    }
    text({x, y + 463, 880, 34},
         num(rows.size()) + tr2(" событий   ·   Колесо — листать, нажмите на запись для перехода",
                                " events   ·   Scroll with the wheel, click a location to visit"),
         14, muted());
}
void Game::inspector() {
    if (inspect == Realm && !w.sovereign(selected)) {
        inspect = City;
        scroll = dossier = 0;
    }
    panel = {sw - 354, 85, 340, sh - (compact ? 105 : 281)};
    block(panel);
    box(panel.adjusted(6, 6, -6, -panel.height() + 62), rgb(0x20364d), 8, Color(66, 98, 122));
    g->fillRect(QRectF(panel.left() + 14, panel.top() + 61, 312, 2), mint());
    double x = panel.x() + 15, y = panel.y() + 11;
    bool tabs = (inspect == Citizen && w.person(selected)) || inspect == City;
    double startY = y + (tabs ? 94 : 55);
    if (tabs) {
        for (int i = 0; i < 3; i++) {
            QString name = inspect == Citizen ? word("Житель|Семья|Жизнь", "Resident|Family|Life", i)
                                              : word("Город|Склад|Развитие", "Town|Stock|Progress", i);
            btn(
                {x + 105 * i, y + 54, 99, 32}, name,
                [this, i] {
                    dossier = i;
                    scroll = 0;
                },
                dossier == i, "", 14);
        }
    }
    auto heading = [&](QString label, const QImage *img = nullptr) {
        if (img)
            icon({x, y, 42, 45}, *img);
        text({x + (img ? 49 : 0), y, img ? 216. : 258., 43}, label, 19, gold(),
             Qt::AlignLeft | Qt::AlignVCenter, true);
    };
    btn({x + 271, y + 2, 37, 35}, "×", [this] { choose(Look); });
    g->save();
    g->setClipRect(panel.adjusted(6, tabs ? 103 : 54, -6, -12));
    double line = startY - scroll;
    auto row = [&](QString label, QString value, Color color = rgb(0xeee9d9)) {
        g->fillRect(QRectF(x, line + 23, 309, 1), Color(106, 141, 161, 32));
        text({x, line, 134, 24}, label, 14, rgb(0xb2cadd), Qt::AlignLeft | Qt::AlignVCenter);
        text({x + 137, line, 172, 24}, value, 15, color, Qt::AlignRight | Qt::AlignVCenter, true);
        line += 24;
    };
    auto link = [&](QString label, std::function<void()> cb, bool on = false) {
        if (line >= startY - 6 && line + 32 <= panel.bottom() - 8)
            btn({x, line, 309, 32}, label, cb, on, "", 14);
        line += 37;
    };
    auto titleRow = [&](QString s) {
        text({x, line, 309, 32}, s, 15, mint(), Qt::AlignCenter, true);
        line += 33;
    };
    auto cityLink = [&](int i) {
        if (i >= 0)
            link(w.towns[i].name + "   ›", [this, i] {
                w.controlled = 0;
                selected = i;
                dossier = 0;
                inspect = City;
                following = false;
                scroll = 0;
                focus(w.towns[i].pos, 23);
            });
    };
    auto human = [&](int id, QString role) {
        if (!id)
            return;
        if (auto *a = w.person(id))
            link(role + "   ·   " + w.pname(id, a->race, a->family), [this, id] {
                w.controlled = 0;
                inspect = Citizen;
                selected = id;
                dossier = 0;
                scroll = 0;
                follow();
                lesson(4);
            });
        else {
            auto it = std::find_if(w.dead.begin(), w.dead.end(), [id](auto &a) { return a.id == id; });
            if (it != w.dead.end())
                link(role + "   †   " + w.pname(id, it->race, it->family), [this, id] {
                    inspect = Citizen;
                    selected = id;
                    dossier = 0;
                    scroll = 0;
                    following = false;
                });
        }
    };
    auto head2 = [&](QString name, const QImage *im = nullptr) {
        g->setClipping(false);
        heading(name, im);
        g->setClipRect(panel.adjusted(6, tabs ? 103 : 54, -6, -12));
    };
    if (inspect == Citizen) {
        auto *a = w.person(selected);
        if (!a) {
            head2(tr2("Родословная", "Ancestry"));
            for (auto &d : w.dead)
                if (d.id == selected) {
                    titleRow(w.pname(d.id, d.race, d.family));
                    row(tr2("Прожито лет", "Years lived"), num((d.died - d.born) / Year));
                    row(tr2("Поколение", "Generation"), num(d.gen));
                    human(d.pa, "I");
                    human(d.pb, "II");
                    break;
                }
        } else {
            head2(w.pname(a->id, a->race, a->family), &art.character(*a, 0, 0));
            if (dossier == 0) {
                row(race(a->race), job(a->job), mint());
                if (a->town >= 0)
                    row(tr2("Держава", "Realm"), w.title(w.towns[a->town].realm));
                if (w.delegates.contains(a->id))
                    link(
                        unit(w.delegates.value(a->id) % 16) + tr2(" · наблюдать", " · watch"),
                        [this] { observe(w.delegates.value(selected) / 16); }, true);
                row(tr2("Возраст", "Age"), num((w.day - a->born) / Year) + "   ·   #" + num(a->id));
                QString activity = word("Работа|Еда|Отдых|Общение|Доставка|Игра|Поиск|Под управлением",
                                        "Working|Eating|Resting|Talking|Hauling|Playing|Seeking|Controlled",
                                        a->id == w.controlled ? Steered : a->act);
                if (w.returning.contains(a->id))
                    activity = tr2("Идёт с похода", "Returning");
                else if (w.delegates.contains(a->id))
                    activity = unit(w.delegates.value(a->id) % 16);
                else if (a->inside)
                    activity = tr2("Спит дома", "Sleeping at home");
                else if (a->act == Resting)
                    activity = a->home < 0 ? tr2("Сон · нет жилья", "Sleep · no home")
                                           : tr2("Сон · путь закрыт", "Sleep · blocked");
                else if (a->act == Playing)
                    activity = a->job == Child ? tr2("Играет", "Playing") : tr2("Прогулка", "On a walk");
                else if (a->act == Talking)
                    activity = tr2("Общение с семьёй", "Family time");
                else if (a->act == Seeking && !a->commute && a->taskEnd > w.day)
                    activity = tr2("Ждёт прохода", "Waiting for access");
                else if (a->commute)
                    activity = tr2("Идёт домой", "Going home");
                else if (a->act == Working && a->blocked)
                    activity = tr2("Ищет проход", "Finding route");
                else if (a->act == Working && a->taskEnd <= w.day && a->goal >= 0)
                    activity = tr2("Идёт на работу", "Going to work");
                QString destination;
                if (a->goal >= 0 && a->town >= 0 && !w.onDuty(a->id)) {
                    auto &town = w.towns[a->town];
                    if (a->goal == town.pos)
                        destination = tr2("Площадь", "Plaza");
                    if (a->goal == town.site)
                        destination = tr2("Стройка", "Work site");
                    if (w.map[a->goal].tree())
                        destination = tr2("Дерево", "Tree");
                    for (auto &site : town.houses)
                        if (site.pos == a->goal) {
                            destination = building(site.kind);
                            if (a->act == Playing)
                                activity = site.kind == Market   ? tr2("Посещение рынка", "Market visit")
                                           : site.kind == School ? tr2("Учёба", "School")
                                                                 : tr2("Прогулка", "Walking");
                            break;
                        }
                    if (a->act == Working && a->taskEnd > w.day && !destination.isEmpty())
                        activity = tr2("Работа · ", "Work · ") + destination;
                }
                row(tr2("Занятие", "Action"), activity, gold());
                if (!destination.isEmpty())
                    row(tr2("Цель", "Goal"), destination, mint());
                row(tr2("Черта", "Trait"), trait(a->trait) + (a->gift ? " ✦" : ""));
                line += 5;
                for (int k = 0; k < 4; k++) {
                    emblem({x, line + 3, 17, 17}, k + 6);
                    int v = array<int, 4>{a->hp, a->energy, 100 - a->hunger, a->mood}[k];
                    text({x + 23, line, 93, 23},
                         word("Здоровье|Энергия|Сытость|Настроение", "Health|Energy|Fullness|Mood", k), 14,
                         muted(), Qt::AlignVCenter | Qt::AlignLeft);
                    g->fillRect(QRectF(x + 114, line + 8, 151, 7), rgb(0x30425a));
                    g->fillRect(QRectF(x + 114, line + 8, 1.51 * v, 7),
                                v < 30 ? rgb(0xf58866)
                                       : array<Color, 4>{rgb(0xf18578), gold(), rgb(0xeab77e), mint()}[k]);
                    text({x + 268, line, 40, 22}, num(v), 14);
                    line += 22;
                }
                line += 6;
                cityLink(a->town);
                link(
                    tr2("Камера следует за жителем", "Follow resident"),
                    [this] {
                        if (following)
                            following = false;
                        else
                            follow();
                    },
                    following);
                link(
                    w.controlled ? tr2("Вернуть автономию", "Release")
                                 : tr2("Вселиться  ·  WASD + E", "Possess  ·  WASD + E"),
                    [this] {
                        route.clear();
                        controlPrev = -1;
                        if (w.onDuty(selected)) {
                            toastMsg(tr2("Участник события", "At council"));
                            return;
                        }
                        w.controlled = w.controlled ? 0 : selected;
                        if (auto *who = w.person(w.controlled))
                            who->inside = who->commute = 0;
                        if (w.controlled) {
                            follow();
                            target = 49;
                        }
                    },
                    w.controlled);
                auto location = [&](int index, QString label) {
                    int town = a->town;
                    if (index < 0 || town < 0 || index >= int(w.towns[town].houses.size()))
                        return;
                    link(label + "   ·   " + building(w.towns[town].houses[index].kind) + "   #" +
                             num(index + 1) + "   ›",
                         [this, index, town] {
                             choose(Look);
                             watchWar = -1;
                             inspect = BuildingInfo;
                             selected = town;
                             sub = index;
                             scroll = 0;
                             focus(w.towns[town].houses[sub].pos, 40);
                         });
                };
                if (a->home < 0)
                    row(tr2("Дом", "Home"), tr2("Нет места", "No vacancy"), gold());
                if (a->workplace < 0 && a->job != Child)
                    row(tr2("Работа", "Work"), tr2("Без закрепления", "No fixed site"));
                location(a->home, tr2("Дом", "Home"));
                location(a->workplace, tr2("Работа", "Work"));
                bool fav = std::find(w.favorites.begin(), w.favorites.end(), a->id) != w.favorites.end();
                link(
                    tr2("★   Избранное", "★   Favourite"),
                    [this, fav] {
                        if (fav)
                            std::erase(w.favorites, selected);
                        else
                            w.favorites.push_back(selected);
                    },
                    fav);
                if (a->amount)
                    row(tr2("Несёт", "Carrying"), resource(a->cargo) + " × " + num(a->amount));
                if (a->goal >= 0 && !w.controlled)
                    row(tr2("Назначение", "Destination"), num(a->goal % w.n) + " , " + num(a->goal / w.n));
            }
            if (dossier == 2) {
                row(tr2("Навык", "Skill"), num(a->skill));
                if (a->inside)
                    row(tr2("Место", "Location"), tr2("В доме", "Indoors"));
                if (a->workplace >= 0)
                    row(tr2("Работа", "Workplace"), "#" + num(a->workplace + 1));
                row(tr2("Жильё", "Home"), a->home < 0 ? "—" : "#" + num(a->home + 1));
            }
            if (dossier == 1) {
                titleRow(tr2("Семья", "Family"));
                row(tr2("Поколение", "Generation"), num(a->gen));
                human(a->pa, tr2("Родитель", "Parent"));
                human(a->pb, tr2("Родитель", "Parent"));
                human(a->mate, tr2("Пара", "Partner"));
                for (auto &b : w.people)
                    if (b.pa == selected || b.pb == selected)
                        human(b.id, tr2("Потомок", "Child"));
                for (auto &b : w.dead)
                    if (b.pa == selected || b.pb == selected)
                        human(b.id, tr2("Потомок", "Child"));
            }
            if (dossier == 2) {
                titleRow(tr2("Биография", "Biography"));
                row(tr2("Год рождения", "Born"), num(a->born / Year + 1));
                if (a->moved >= 0)
                    row(tr2("Переезд", "Moved"), num(a->moved / Year + 1));
                if (a->appointed >= 0)
                    row(tr2("Коронация", "Crowned"), num(a->appointed / Year + 1));
                row(tr2("Династия", "Dynasty"), w.pname(a->family + 15, a->race, 0));
                cityLink(a->town);
            }
        }
    }
    if (inspect == Cell) {
        auto &t = w.map[selected];
        if (auto *b = w.spanAt(selected)) {
            head2(b->type == 0   ? tr2("Деревянный мост", "Timber bridge")
                  : b->type == 1 ? tr2("Каменный мост", "Stone bridge")
                                 : tr2("Островной мост", "Island bridge"),
                  nullptr);
            row(tr2("Длина", "Length"), num(b->length));
            row(tr2("Стадия", "Stage"), num(b->stage) + " / 3");
            row(resource(Wood), num(b->wood()));
            row(resource(Stone), num(b->stone()));
            if (b->carrier)
                human(b->carrier, tr2("Строитель", "Builder"));
            cityLink(b->town);
        } else if (auto l = w.lampAt(selected)) {
            head2(tr2("Фонарь", "Street lamp"), &art.post[l->state + 1]);
            row(tr2("Состояние", "Status"), l->state < 0 ? tr2("Повреждён", "Damaged")
                                            : !l->state  ? tr2("План", "Planned")
                                            : w.night()  ? tr2("Горит", "Lit")
                                                         : tr2("Выключен", "Off"));
            row(tr2("Радиус", "Radius"), num(l->radius));
        } else
            head2(t.qty ? resource(t.ore) : biome(t.g), t.qty     ? &art.deposit(t, selected)
                                                        : t.plant ? &art.plants[t.plant]
                                                                  : nullptr);
        if (t.qty) {
            row(tr2("Осталось", "Remaining"), num(t.qty), gold());
            row(tr2("Местность", "Terrain"), biome(t.g));
        }
        row("X  /  Y", num(selected % w.n) + "  /  " + num(selected / w.n));
        row(tr2("Высота", "Elevation"), num(t.h));
        row(mapName(4), num(w.temp(selected) - 35) + " °C");
        row(mapName(5), num(t.m) + "%");
        row(mapName(6), num(t.f) + "%");

        if (t.plant)
            row(tr2("Растение", "Plant"),
                word("|Трава|Куст|Дерево|Ель|Пальма|Яблоня|Гриб|Цветы|Луноцвет",
                     "|Grass|Bush|Tree|Pine|Palm|Apple|Fungus|Flowers|Moonbloom", t.plant));
        cityLink(w.near(selected, 22));
        if (!w.favorites.empty())
            titleRow(tr2("Избранное", "Favourites"));
        for (int id : w.favorites)
            human(id, "★");
    }
    if (inspect == Animal) {
        bool found = false;
        for (auto &b : w.beasts)
            if (b.id == selected) {
                head2(beast(b.type), &art.animals[b.type][0]);
                row("ID", num(b.id));
                row(tr2("Возраст", "Age"), num(b.age / Year));
                row(tr2("Энергия", "Energy"), num(b.energy));
                row(mapName(3), biome(w.map[b.pos].g));
                found = true;
                break;
            }
        if (!found)
            head2(tr2("Жизнь окончена", "Life ended"));
    }
    if (inspect == Ship) {
        auto track = [&] {
            link(
                tr2("Следовать камерой", "Follow camera"),
                [this] {
                    following = !following;
                    cinema = false;
                    watchWar = -1;
                },
                following);
        };
        if (sub <= -2) {
            auto v = std::find_if(w.fleet.begin(), w.fleet.end(),
                                  [&](auto &v) { return v.town == selected && v.kind == -2 - sub; });
            if (v == w.fleet.end())
                titleRow(tr2("Судно недоступно", "Vessel unavailable"));
            else {
                head2(array<QString, 4>{tr2("Рыбацкая лодка", "Fishing boat"), tr2("Паром", "Ferry"),
                                        tr2("Разведка", "Survey"), tr2("Переселенцы", "Settlers")}[v->kind],
                      &art.boats[v->kind]);
                row(tr2("Порт", "Port"), w.towns[v->town].name);
                if (v->route.empty())
                    titleRow(tr2("У причала", "Docked"));
                else {
                    if (v->dest >= 0)
                        row(tr2("Назначение", "Destination"), w.towns[v->dest].name);
                    else {
                        int p = v->kind == Settlers ? v->route.back() : v->route[v->route.size() / 2];
                        row(tr2("Цель", "Target"), num(p % w.n) + " · " + num(p / w.n));
                    }
                    row(tr2("Путь", "Distance"), num(v->step) + " / " + num(v->route.size() - 1));
                    track();
                    for (int id : v->crew)
                        human(id, id == v->crew.front() ? tr2("Капитан", "Captain")
                                                        : tr2("Пассажир", "Passenger"));
                    if (v->kind == Skiff)
                        row(resource(Fish), num(v->fish));
                    if (v->kind == Settlers) {
                        row(resource(Food), "45");
                        row(resource(Wood), "20");
                        row(resource(Stone), "10");
                    }
                }
            }
        } else {
            auto it = std::find_if(w.links.begin(), w.links.end(),
                                   [this](auto &l) { return l.a == selected && l.b == sub; });
            if (it == w.links.end())
                titleRow(tr2("Маршрут закрыт", "Route closed"));
            else {
                auto &l = *it;
                head2(l.sea ? tr2("Торговый корабль", "Merchant ship") : tr2("Караван", "Caravan"),
                      l.sea ? &art.boats[Freighter] : nullptr);
                track();
                row(tr2("Откуда", "Origin"), w.towns[l.direction > 0 ? l.a : l.b].name);
                row(tr2("Куда", "Destination"), w.towns[l.direction > 0 ? l.b : l.a].name);
                row(tr2("Путь", "Distance"), num(l.direction > 0 ? l.leg : int(l.route.size()) - 1 - l.leg) +
                                                 " / " + num(l.route.size() - 1));
                row(tr2("Доставлено", "Delivered"), num(l.moved));
                if (auto *captain = w.person(l.captain))
                    human(captain->id, tr2("Капитан", "Captain"));
                titleRow(tr2("Груз", "Cargo"));
                int total = 0;
                for (int j = 0; j < Resources; j++)
                    if (l.cargo[j]) {
                        row(resource(j), num(l.cargo[j]));
                        total += l.cargo[j];
                    }
                if (!total)
                    titleRow(tr2("Трюм пуст", "Empty hold"));
                cityLink(l.a);
                cityLink(l.b);
            }
        }
    }
    if (inspect >= City) {
        int i = selected;
        auto &t = w.towns[i];
        if (inspect == BuildingInfo && sub < int(t.houses.size()) && sub >= 0) {
            auto &b = t.houses[sub];
            head2(building(b.kind), &art.house[t.race][b.kind]);
            row(tr2("Уровень", "Level"), num(b.level));
            row(tr2("Стиль", "Style"), race(t.race));
            row(tr2("Состояние", "Status"), tr2("Построено", "Complete"));
            if (b.kind == House) {
                row(tr2("Улучшение", "Upgrade"),
                    b.level >= 3                                ? tr2("Макс. уровень", "Max level")
                    : !t.knows(Masonry)                         ? tr2("Нужна кладка", "Masonry needed")
                    : t.stock[Wood] < 10 || t.stock[Stone] < 10 ? tr2("Мало сырья", "Need materials")
                    : t.labor < 60                              ? tr2("Нужен труд", "Needs labour")
                                                                : tr2("Возможно", "Available"),
                    gold());
            }
            if (b.kind == Port) {
                for (auto &v : w.fleet)
                    if (v.town == i) {
                        row(word("Рыбацкая лодка|Паром|Разведчик|Переселенцы",
                                 "Fishing boat|Ferry|Explorer|Colony ship", v.kind),
                            v.crew.empty() ? tr2("У причала", "Docked")
                                           : tr2("На борту ", "Aboard ") + num(v.crew.size()));
                    }
            }
            if (b.kind == Farm) {
                auto *f = w.fieldAt(b.pos);
                row(tr2("Поле", "Field"),
                    word("Подготовка|Посев|Рост|Урожай", "Tilling|Sowing|Growing|Ripe", f ? f->stage : 0));
            }
            int total = 0, in = 0;
            for (auto &a : w.people)
                if (a.town == i && (b.capacity() ? a.home : a.workplace) == sub) {
                    ++total;
                    in += a.inside;
                }
            int places = b.capacity() + b.jobs();
            if (places) {
                row(b.capacity() ? tr2("Жильцы", "Residents") : tr2("Работники", "Workers"),
                    num(total) + " / " + num(places));
                box({x, line + 2, 309, 9}, rgb(0x293f56), 3, Qt::transparent);
                if (total)
                    box({x, line + 2, 309. * total / places, 9}, gold(), 3, Qt::transparent);
                if (b.capacity() && in)
                    box({x, line + 2, 309. * in / places, 9}, mint(), 3, Qt::transparent);
                line += 18;
                row(tr2("Свободно", "Free"), num(places - total));
                {
                    bool door = w.entrance(b.pos) >= 0;
                    row(tr2("Вход", "Doorway"),
                        door ? tr2("Свободен", "Open") : tr2("Заблокирован", "Blocked"),
                        door ? mint() : gold());
                }
                if (b.capacity())
                    row(tr2("Дома / вне дома", "Home / away"), num(in) + " / " + num(total - in));
            }
            cityLink(i);
            for (auto &a : w.people)
                if (a.town == i && (b.capacity() ? a.home : a.workplace) == sub)
                    human(a.id, a.inside && b.capacity() ? tr2("Дома", "Home") : "#" + num(a.id));
        } else if (inspect == Realm) {
            head2("♛  " + w.title(i), &art.house[t.race][Palace]);
            link(
                tr2("Совет держав", "Council"),
                [this, i] {
                    realmA = i;
                    desk = 0;
                    setPage(Council);
                },
                true);
            link(tr2("Переименовать державу", "Rename realm"), [this, i] {
                QString name = w.title(i);
                edit(tr2("Имя державы", "Realm name"), name);
                if (!name.isEmpty()) {
                    w.towns[i].title = name;
                    dirty = true;
                    refresh();
                }
            });
            if (t.polity >= 0)
                link(tr2("История войн и владений", "Wars and territories"),
                     [this, id = t.polity] { openLife(id); });
            row(tr2("Столица", "Capital"), t.name);
            row(tr2("Возраст города", "City age"), num((w.day - t.born) / Year));
            row(tr2("Сила", "Power"), num(w.strength(i)));
            row(tr2("Порядок", "Stability"), num(100 - t.unrest) + "%");
            row(tr2("Эпоха", "Era"),
                word("Поселения|Земледелие|Ремёсла|Города|Королевства|Знания|Чудеса",
                     "Settlers|Agriculture|Crafts|Cities|Kingdoms|Knowledge|Wonders", t.epoch()));
            if (areaSeason != w.day / 12 || areaRevision != w.revision || acres.size() != w.towns.size()) {
                areaSeason = w.day / 12;
                areaRevision = w.revision;
                acres.assign(w.towns.size(), 0);
                auto countLand = [this](const vector<int> &land) {
                    for (int j : land)
                        if (j >= 0)
                            acres[w.towns[j].realm]++;
                };
                if (lands.empty())
                    countLand(w.atlas());
                else
                    countLand(lands);
            }
            row(tr2("Площадь", "Land area"), num(acres[i]) + tr2(" клеток", " tiles"));
            row(tr2("Казна столицы", "Capital wealth"), num(t.wealth));
            row(tr2("Традиция", "Tradition"),
                word("Гильдии|Рощи|Кланы|Кочевья|Мореходы|Сады|Цеха|Старейшины",
                     "Guilds|Groves|Clans|Nomads|Sailors|Gardens|Masons|Elders", t.custom),
                flag(t.custom));
            human(t.leader, job(King));
            int total = 0;
            for (auto &b : w.towns)
                if (b.realm == i)
                    total += b.count;
            row(metric(0), num(total));
            for (int j = 0; j < int(w.towns.size()); j++)
                if (w.towns[j].realm == i && w.towns[j].count)
                    cityLink(j);
            titleRow(tr2("Дипломатия", "Diplomacy"));
            for (int j = 0; j < int(w.towns.size()); j++)
                if (i != j && w.sovereign(j)) {
                    int s = w.status(i, j);
                    if (s != Neutral)
                        row(w.title(j), relation(s), treatyColor(s));
                }
            titleRow(tr2("Правления · годы", "Reigns · years"));
            int shown = 0;
            for (auto it = w.crowns.rbegin(); it != w.crowns.rend() && shown < 12; ++it)
                if (it->city == i) {
                    row(w.pname(it->id, t.race, it->family),
                        num(it->start / Year + 1) + " – " + (it->end < 0 ? "…" : num(it->end / Year + 1)));
                    shown++;
                }
            titleRow(tr2("Торговые пути", "Trade routes"));
            for (auto &l : w.links)
                if (l.a == i || l.b == i) {
                    auto &other = w.towns[l.a == i ? l.b : l.a];
                    row(other.name, num(l.relation) + (l.sea ? " ≋ " : "  ·  ") + num(l.moved));
                }
        } else {
            head2(t.name, &art.house[t.race][House]);
            if (dossier == 0) {
                row(race(t.race),
                    word("Лагерь|Деревня|Большая деревня|Город|Метрополия|Столица",
                         "Camp|Village|Large village|Town|City|Capital", t.level()),
                    flag(w.color(t.realm)));
                row(metric(0), num(t.count));
                for (int k = int(w.treaties.size()) - 1; k >= 0 && w.wars[k].start >= w.day - 180; k--)
                    if (w.treaties[k].claim == i)
                        link(tr2("Оспаривается · к войне", "Disputed · view conflict"),
                             [this, k] { openTreaty(k); });
                for (auto it = w.changes.rbegin(); it != w.changes.rend(); ++it)
                    if (it->city == i && it->to >= 0 && it->from >= 0 && it->from != it->to) {
                        link(date(it->day) + "  ·  " + w.historical(it->from) + " → " + w.historical(it->to),
                             [this, k = it->war] {
                                 if (k >= 0)
                                     openTreaty(k);
                                 else {
                                     desk = 5;
                                     setPage(Council);
                                 }
                             });
                        break;
                    }
                row(tr2("Мест в домах", "House beds"), num(t.beds()));
                row(tr2("Без дома", "Unhoused"), num(t.homeless));
                int indoor = 0, going = 0, outside = 0;
                for (auto &a : w.people)
                    if (a.town == i && !w.onDuty(a.id)) {
                        indoor += a.inside;
                        going += a.commute && a.act == Seeking;
                        outside += !a.inside && a.act == Resting;
                    }
                row(tr2("Дома / в пути", "In / returning"), num(indoor) + " / " + num(going));
                row(tr2("Сон снаружи", "Resting outside"), num(outside), outside ? gold() : mint());
                row(tr2("Основано", "Founded"), num(t.born / Year + 1));
                row(tr2("Строят", "Building"), t.plan < 0 ? "—" : building(t.plan));
                if (w.towns[t.realm].state)
                    link(
                        "♛  " + w.title(t.realm) + "   ›",
                        [this] {
                            selected = w.towns[selected].realm;
                            inspect = Realm;
                            scroll = 0;
                        },
                        true);
                if (t.leader)
                    human(t.leader, job(King));
                if (t.realm != i)
                    link(tr2("Независимость", "Independence"), [this, i] {
                        if (w.laws[Borders] && w.rules[States]) {
                            w.transfer(i, i);
                            dirty = true;
                        } else
                            toastMsg(tr2("Запрещено законами", "Disabled by laws"));
                    });
                if (t.recovery > w.day)
                    row(tr2("Восстановление", "Recovery"), num(t.recovery - w.day));
                row(tr2("Порядок", "Stability"), num(100 - t.unrest) + "%");
                row(metric(9), num(t.wealth));
                for (auto &a : w.people)
                    if (a.town == i && a.id != t.leader) {
                        human(a.id, tr2("Житель", "Citizen"));
                        break;
                    }
                row(tr2("Состояние", "Condition"),
                    t.crisis ? tr2("Дефицит пищи", "Food shortage") : tr2("Стабильно", "Stable"),
                    t.crisis ? rgb(0xf38674) : mint());
                row(resource(Food), num(t.stock[Food]));
                row(resource(Wood), num(t.stock[Wood]));
                row(resource(Stone), num(t.stock[Stone]));
            }
            if (dossier == 1) {
                row(tr2("Ввоз / вывоз", "In / out"), num(t.imports) + " / " + num(t.exports));
                row(tr2("Мука / кирпичи", "Flour / bricks"), num(t.flour) + " / " + num(t.bricks));
                titleRow(tr2("Запас · выпуск · расход", "Stock · made · spent"));
                for (int k : {int(Food), int(Wood), int(Stone), int(Grain), int(Veg), int(Fish), int(Iron),
                              int(Tools), int(Gold), int(Clay), int(Cloth), int(Gems), int(Mana)})
                    row(resource(k), num(t.stock[k]) + "   +" + num(t.made[k]) + "   −" + num(t.used[k]));
            }
            if (dossier == 2) {
                titleRow(metric(12));
                for (int k = 0; k < Techs; k++)
                    row(tech(k), t.knows(k)
                                     ? "✓"
                                     : word("—|—|Кладка|Земледелие|Земледелие|Кладка|Торговля|Кладка + "
                                            "металл|Образование|Торговля + море",
                                            "—|—|Masonry|Agriculture|Agriculture|Masonry|Commerce|Masonry "
                                            "+ metal|Education|Trade + sailing",
                                            k));
                titleRow(tr2("Постройки", "Buildings"));
                for (int k = 0; k < Buildings; k++)
                    if (t.b[k])
                        row(building(k), num(t.b[k]));
            }
        }
    }
    g->restore();
    maxScroll = max(0, int(line + scroll - panel.bottom() + 50));
    scroll = min(maxScroll, scroll);
    if (maxScroll > 0) {
        g->fillRect(QRectF(panel.right() - 6, startY + (panel.height() - 100) * scroll / maxScroll, 3, 33),
                    gold());
        text({x, panel.bottom() - 19, 300, 18}, "⌄", 14, muted());
    }
}
