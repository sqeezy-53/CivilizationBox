#include "game.h"
void Game::toastMsg(QString s) {
    toast = s;
    toastUntil = clock + 3.1;
}
void Game::lesson(int i) {
    if (tutorial == i)
        tutorial++;
}
void Game::focus(int p, double z) {
    if (p < 0)
        return;
    cx = p % w.n + .5;
    cy = p / w.n + .5;
    target = z;
    anchorX = sw * .5;
    anchorY = sh * .5;
}
void Game::follow() {
    if (auto *a = w.person(selected)) {
        following = true;
        target = 31;
        anchorX = sw * .5;
        anchorY = sh * .5;
        if (w.dist(a->pos, w.at(clamp(int(cx), 0, w.n - 1), clamp(int(cy), 0, w.n - 1))) > 50)
            focus(a->pos, 31);
    }
}
void Game::speed(int i) {
    if (i < 0 || i >= int(speeds.size()))
        return;
    if (i) {
        lastRate = i;
        prefs.setValue("worldRate", i);
    }
    rate = i;
    lesson(3);
}
void Game::toggleBridge(){
    bool enable=!bridgeTool;
    choose(Look);
    bridgeTool=enable;
    if(enable) toastMsg(tr2("Наведите на воду между берегами · ЛКМ строить","Hover over water between banks · click to build"));
}
void Game::choose(int i) {
    bridgeTool=false;
    dossier = 0;
    route.clear();
    controlPrev = -1;
    tool = i;
    following = false;
    inspect = Nothing;
    w.controlled = 0;
    search.clear();
}
void Game::setPage(int p) {
    toast.clear();
    if (p == Stats)
        lesson(5);
    if (p == RulesPage)
        lesson(6);
    if (page == Play || page == Menu)
        back = page;
    if (p == Play)
        back = Play;
    if (page == Council) {
        dirty = true;
        w.enforce();
        territory();
    }
    if (page == RulesPage) {
        w.enforce();
        dirty = true;
        refresh();
    }
    if (p == Create) {
        if (playing)
            cfg = w.cfg;
        previewDirty = true;
    }
    if (p == Menu && playing && opt.autosave && dirty)
        save(0);
    if (p == Saves)
        slot = 1;
    page = p;
    scroll = maxScroll = 0;
    held.clear();
    painting = panning = false;
    keyboard = -1;
    if (p == Settings)
        back = playing && back == Play ? Play : Menu;
    update();
}
void Game::closePanel() {
    if (page == Keys) {
        setPage(Settings);
        return;
    }
    if (page != Menu && page != Play) {
        setPage(back);
        return;
    }
    if (page == Menu) {
        if (playing)
            setPage(Play);
        return;
    }
    if (w.controlled) {
        route.clear();
        controlPrev = -1;
        w.controlled = 0;
        following = false;
        return;
    }
    if (inspect != Nothing || tool != Look) {
        choose(Look);
        return;
    }
    setPage(Menu);
}
void Game::start(World &&world) {
    watchWar = -1;
    cinema = false;
    pickRealm = -1;
    detailWar = detailLife = -1;
    treatyNotice = 0;
    areaSeason = -1;
    skipEnd = 0;
    clean = false;
    realmA = 0;
    realmB = 1;
    desk = 0;
    w = std::move(world);
    playing = true;
    page = back = Play;
    compact = false;
    layer = tab = scroll = acc = 0;
    dirty = true;
    search.clear();
    choose(Look);
    held.clear();
    undo.clear();
    redo.clear();
    stroke.clear();
    particles.clear();
    pulse = -1;
    blastStart.clear();
    facing.clear();
    animalLeft.clear();
    scenePoint = -1;
    actorHits.clear();
    controlPrev = -1;
    stamp.clear();
    toast.clear();
    rate = lastRate;
    motionTime = 0;
    lastSave = clock;
    cx = cy = w.n * .5;
    zoom = target = max(.25, min(sw * .92, sh * 1.1) / w.n);
    if (!w.towns.empty()) {
        focus(w.towns[0].pos, clamp(sh / 64., 9., 22.));
        zoom = target;
    }
    refresh();
    update();
}
void Game::save(int i) {
    if (!playing)
        return;
    if (!w.save(path(i))) {
        toastMsg(tr2("Ошибка записи", "Save failed"));
        return;
    }
    prefs.setValue("latest", i);
    prefs.setValue("day" + num(i), w.day);
    prefs.setValue("pop" + num(i), int(w.people.size()));
    prefs.setValue("seed" + num(i), w.cfg.seed);
    prefs.sync();
    Art::terrain(w).scaled(120, 120).save(path(i) + ".png");
    dirty = false;
    lastSave = clock;
    lesson(7);
    if (i || opt.notify)
        toastMsg(tr2("Мир сохранён", "World saved") + "  ·  " + num(i));
}
void Game::load(int i, bool backup) {
    World tmp;
    if (!tmp.load(path(i) + (backup ? ".bak" : ""))) {
        toastMsg(tr2("Файл повреждён или недоступен", "File damaged or missing"));
        return;
    }
    tutorial = -1;
    start(std::move(tmp));
    if (!backup)
        prefs.setValue("latest", i);
    toastMsg(tr2("Мир загружен", "World loaded"));
}
bool Game::covered(QPointF p) const {
    for (auto &r : shields)
        if (r.contains(p))
            return true;
    for (auto &r : regions)
        if (r.r.contains(p))
            return true;
    return false;
}
void Game::inspectAt(int p) {
    following = false;
    scroll = 0;
    dossier = 0;
    inspect = Cell;
    selected = p;
    sub = -1;
    if (int id = hoverCitizen(); id && w.person(id)) {
        selected = id;
        inspect = Citizen;
        lesson(4);
        return;
    }
    if(w.spanAt(p))return;
    for(auto &v:w.fleet)
        if(!v.route.empty() && w.dist(p,v.route[v.step])<=1){
            inspect=Ship;selected=v.town;sub=-2-v.kind;return;
        }
    for (auto &l : w.links)
        if ((l.sea?l.built:l.captain) && w.rules[Trade] && l.relation >= 0 && w.dist(p, l.route[l.leg]) <= 1) {
            inspect = Ship;
            selected = l.a;
            sub = l.b;
            return;
        }
    int closest = 99999;
    for (auto &a : w.people) {
        int d = w.dist(p, a.pos);
        if (d <= int(5 / zoom) && d < closest) {
            closest = d;
            inspect = Citizen;
            selected = a.id;
            lesson(4);
        }
    }
    if (inspect == Citizen)
        return;
    // A neighbouring building's click radius must not swallow a visible vein.
    if (w.lampAt(p))
        return;
    if (p >= 0 && p < int(w.map.size()) && w.map[p].qty && !w.map[p].road && !w.map[p].water())
        return;
    for (int i = 0; i < int(w.towns.size()); i++) {
        auto &t = w.towns[i];
        if (!t.count)
            continue;
        if (w.dist(p, t.pos) <= 1) {
            inspect = City;
            selected = i;
            return;
        }
        for (int j = 0; j < int(t.houses.size()); j++)
            if (w.dist(p, t.houses[j].pos) <= 1) {
                inspect = BuildingInfo;
                selected = i;
                sub = j;
                return;
            }
    }
    for (auto &b : w.beasts)
        if (b.pos == p) {
            inspect = Animal;
            selected = b.id;
            return;
        }
}
void Game::apply(int p) {
    if (p < 0 || w.controlled)
        return;
    if (tool == Look) {
        inspectAt(p);
        return;
    }
    if (tool == Pick) {
        choose(Biome + w.map[p].g);
        return;
    }
    if (tool == Copy) {
        stamp.clear();
        copyR = radius;
        for (int y = -radius; y <= radius; y++)
            for (int x = -radius; x <= radius; x++) {
                int q = w.offset(p, x, y);
                auto u = q < 0 ? Tile{} : w.map[q];
                u.road = 0;
                stamp.push_back(u);
            }
        toastMsg(tr2("Участок скопирован", "Patch copied"));
        return;
    }
    dirty = true;
    int city = w.near(p, 18);
    if (particles.size() < 128)
        particles.push_back({p, clock});
    sound(2);
    if (tool >= People && tool <= Camp) {
        if (int(w.people.size()) >= w.cap) {
            toastMsg(tr2("Достигнут лимит населения", "Population cap reached"));
            return;
        }
        if (!w.map[p].land()) {
            toastMsg(tr2("Выберите сушу", "Choose dry land"));
            return;
        }
        int race = tool == Camp ? clan : tool - People;
        int count = tool == Camp ? 14 : 1 + radius * 2;
        if (tool == Camp && w.near(p, 10) < 0 && w.towns.size() < 512)
            w.found(p, race, min(count, w.cap - int(w.people.size())));
        else
            for (int i = 0; i < count; i++) {
                int j = w.offset(p, w.rnd(2 * radius + 1) - radius, w.rnd(2 * radius + 1) - radius);
                w.spawn(j >= 0 && w.map[j].land() ? j : p, race);
            }
        w.assignBuildings();
        lesson(2);
        return;
    }
    if (tool >= AnimalTool && tool < Meteor) {
        auto n = w.beasts.size();
        w.animal(p, tool - AnimalTool);
        if (w.beasts.size() == n)
            toastMsg(tr2("Неподходящая среда или достигнут лимит", "Wrong habitat or population limit"));
        return;
    }
    if (tool >= Supplies && tool <= Annex) {
        if (city < 0) {
            toastMsg(tr2("Нужно поселение рядом", "Choose a settlement"));
            return;
        }
        auto &t = w.towns[city];
        if (tool == Supplies)
            for (int i = 0; i < Resources; i++)
                t.add(i, 90);
        if (tool == Inspire)
            t.research += 800;
        if (tool == Upgrade) {
            int best = -1, d = 100;
            for (int i = 0; i < int(t.houses.size()); i++) {
                auto &h = t.houses[i];
                if (h.level < 3 && w.dist(p, h.pos) < d) {
                    best = i;
                    d = w.dist(p, h.pos);
                }
            }
            if (best >= 0) {
                auto &h = t.houses[best];
                h.level++;
                t.b[h.kind]++;
                w.assignBuildings();
            } else
                toastMsg(tr2("Нет доступных улучшений", "No upgrade available"));
        }
        if (tool == Annex) {
            int other = -1, d = INT_MAX;
            for (int i = 0; i < int(w.towns.size()); i++)
                if (i != city && w.towns[i].state && w.dist(p, w.towns[i].pos) < d) {
                    d = w.dist(p, w.towns[i].pos);
                    other = i;
                }
            if (other < 0)
                toastMsg(tr2("Нужна соседняя держава", "No other kingdom"));
            else {
                if (w.laws[Borders]) {
                    w.transfer(city, other);
                    w.enforce();
                }
            }
        }
        return;
    }
    if (timed(tool)) {
        if (w.trigger(tool, p, max(1, radius))) {
            if (tool == Pop) {
                blastStart.insert(p, clock);
                for (auto it = w.log.rbegin(); it != w.log.rend() && it->day == w.day; ++it) {
                    if (it->pos != p)
                        continue;
                    if (it->kind == Wonder)
                        break;
                    if (it->kind == Damage) {
                        toastMsg(eventText(*it));
                        sound(Pop);
                        return;
                    }
                }
            }
            toastMsg(toolName(tool) +
                     (rate || tool == Pop ? QString() : tr2(" · Пробел для запуска", " · Space to start")));
            sound(3);
        } else
            toastMsg(tr2("Слишком много событий", "Too many events"));
        return;
    }
    if (tool == Cleanse)
        w.clearHazards(p, radius);
    if (tool == Rain || tool == Blizzard || tool == Cloud || tool == Aura) {
        w.setSky(tool == Rain ? Drizzle : tool == Blizzard ? Snowstorm : tool == Cloud ? Overcast : AuroraSky, 9, p);
        if (tool == Aura || tool == Cloud)
            return;
    }
    if (tool == NextSeason) {
        w.seasonOffset = (w.seasonOffset + 1) % 4;
        refresh();
        return;
    }
    if (tool >= Bless && tool <= Mutate) {
        int n = 0;
        for (auto &a : w.people)
            if (w.dist(p, a.pos) <= radius) {
                if (tool == Heal)
                    a.hp = a.energy = 100;
                if (tool == Mutate)
                    a.trait = (a.trait + 1) % 12;
                if (tool == Bless)
                    a.gift = 1;
                n++;
            }
        toastMsg(tr2("Затронуто жителей  ", "Residents affected  ") + num(n));
        return;
    }
    if (tool == Paste && stamp.empty()) {
        toastMsg(tr2("Сначала скопируйте участок", "Copy a patch first"));
        return;
    }
    auto remember = [&](int j) {
        if (!stroke.contains(j))
            stroke.insert(j, w.map[j]);
        w.mark(j);
    };
    auto terrainTile = [&](Tile &u, int g) {
        u.g = g;
        u.h = g == Ocean ? 22 : g <= Lake ? 46 : g == Peak ? 91 : 63;
        u.f = g <= Lake ? 0 : g == Desert ? 12 : 75;
        u.t = g == Snow ? 6 : g == Desert ? 86 : 56;
        u.m = g == Desert ? 6 : g == Jungle ? 92 : 58;
        u.plant = g == Forest ? 3 : g == Jungle ? 5 : g >= Fairy ? 9 : 0;
        u.age = 42;
        if (g <= Lake || g == Peak || g == Lava) {
            u.qty = 0;
            u.road = 0;
        }
    };
    if (tool >= Meteor && tool <= Island) {
        pulse = p;
        power = tool;
        pulseRadius = radius;
        pulseTime = clock;
        w.event(Wonder, -1, tool, p);
        toastMsg(toolName(tool));
    }
    if (tool == Fill) {
        int src = w.map[p].g, dst = w.map[p].water() ? Plain : Sea;
        vector<int> q{p};
        remember(p);
        terrainTile(w.map[p], dst);
        for (size_t i = 0; i < q.size(); i++)
            for (int d : {1, -1, w.n, -w.n}) {
                int j = q[i] + d;
                if (j >= 0 && j < w.n * w.n && w.dist(q[i], j) == 1 && w.map[j].g == src) {
                    remember(j);
                    terrainTile(w.map[j], dst);
                    q.push_back(j);
                }
            }
        return;
    }
    int r = tool == Paste ? copyR : radius;
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            int j = w.offset(p, x, y);
            if (j < 0 || (!shape && x * x + y * y > r * r + r && tool != Paste))
                continue;
            auto &u = w.map[j];
            remember(j);
            if (tool == Cleanse) {
                if (!u.road) {
                    terrainTile(u, Plain);
                    u.plant = 1;
                    u.qty = 0;
                }
                continue;
            }
            if (tool == Paste)
                u = stamp[(y + r) * (2 * r + 1) + x + r];
            if (tool >= Meteor && tool <= Island) {
                int d = x * x + y * y;
                bool core = d <= r * r / 3;
                if (tool == Island && u.water())
                    terrainTile(u, core ? Plain : Sand);
                if (tool == Prism && u.land() && !u.road) {
                    terrainTile(u, Crystal);
                    u.plant = 9;
                    u.qty = u.ore == Gems ? max(6, int(u.qty)) : 6;
                    u.ore = Gems;
                }
                if (tool == WildBloom && u.land() && !u.road) {
                    u.f = 100;
                    u.m = 88;
                    u.plant = 8;
                    u.age = 42;
                }
                continue;
            }
            if (tool >= Biome)
                terrainTile(u, tool - Biome);
            if (tool >= Land && tool <= Stream)
                terrainTile(u, array<int, 6>{0, Plain, Sea, Ocean, Peak, River}[tool]);
            if (tool == Level)
                terrainTile(u, Plain);
            if (tool == Raise || tool == Lower) {
                int h = clamp(int(u.h) + (tool == Raise ? 6 : -6), 0, 100);
                terrainTile(u, h < 40   ? Ocean
                               : h < 50 ? Sea
                               : h < 54 ? Sand
                               : h < 72 ? Plain
                               : h < 85 ? Hill
                                        : Peak);
                u.h = h;
            }
            if (u.land()) {
                if (tool == Tree && !w.plantingSpace(j))
                    continue;
                if (tool == Tree || tool == Plant) {
                    u.plant = tool == Tree ? 3 + w.rnd(4) : 8;
                    u.age = 32;
                }
                if (tool == Grow) {
                    u.age = 120;
                    if (!u.plant && w.plantingSpace(j))
                        u.plant = 3;
                }
                if (tool == Soil)
                    u.f = 100;
                if (tool == Wet || tool == Rain)
                    u.m = min(100, u.m + 25);
                if (tool == Heat || tool == Chill || tool == Blizzard)
                    u.t = clamp(int(u.t) + (tool == Heat ? 16 : -16), 0, 100);
            }
        }
    lesson(1);
}
void Game::reconcile() {
    w.checkSpans();
    std::erase_if(w.links, [&](auto &l) {
        for (int p : l.route)
            if (l.sea ? !w.map[p].water() && p != l.route.front() && p != l.route.back() : !w.map[p].land()){
                w.releaseCargo(l);return true;}
        return false;
    });
    for (int i = 0; i < int(w.towns.size()); i++) {
        auto &t = w.towns[i];
        if (!w.map[t.pos].land()) {
            int p = w.suitable(t.pos, t.race, 6);
            if (p >= 0)
                t.pos = p;
        }
        for (int j = 0; j < int(t.houses.size()); j++) {
            auto &h = t.houses[j];
            if (w.map[h.pos].land())
                continue;
            t.b[h.kind] = max(0, t.b[h.kind] - h.level);
            for (auto &a : w.people)
                if (a.town == i && a.home >= j)
                    a.home = a.home == j ? -1 : a.home - 1;
            t.houses.erase(t.houses.begin() + j);
            j--;
            if (inspect == BuildingInfo && selected == i)
                inspect = City;
        }
    }
    for (auto &t : w.towns)
        for (auto &h : t.houses)
            if (w.map[h.pos].road != 3) {
                w.map[h.pos].road = 3;
                w.mark(h.pos);
            }
    w.assignBuildings();
    territory();
}
void Game::finishStroke() {
    painting = false;
    if (stroke.empty())
        return;
    vector<Change> v;
    for (auto it = stroke.begin(); it != stroke.end(); ++it)
        if (it.value() != w.map[it.key()])
            v.push_back({it.key(), it.value(), w.map[it.key()]});
    stroke.clear();
    if (v.empty())
        return;
    undo.push_back(std::move(v));
    redo.clear();
    if (undo.size() > 24)
        undo.erase(undo.begin());
    reconcile();
}
void Game::reverse(bool f) {
    auto &src = f ? redo : undo;
    auto &dst = f ? undo : redo;
    if (src.empty()) {
        toastMsg(tr2("История кисти пуста", "Brush history is empty"));
        return;
    }
    for (auto &c : src.back()) {
        w.map[c.p] = f ? c.now : c.old;
        if (w.map[c.p].road == 3)
            w.map[c.p].road = 0;
        w.mark(c.p);
    }
    dst.push_back(std::move(src.back()));
    src.pop_back();
    reconcile();
    dirty = true;
}
void Game::mousePressEvent(QMouseEvent *e) {
    if (pending.valid())
        return;
    mouse = e->position() / ui;
    if (e->button() == Qt::LeftButton || e->button() == Qt::RightButton) {
        for (auto it = regions.rbegin(); it != regions.rend(); it++)
            if (it->r.contains(mouse)) {
                if (e->button() == Qt::RightButton) {
                    if (it->tool >= 0) {
                        int i = it->tool;
                        if (starred.contains(i))
                            starred.remove(i);
                        else
                            starred.insert(i);
                        preferences(true);
                    }
                    return;
                }
                auto cb = it->run;
                sound(1);
                cb();
                update();
                return;
            }
    }
    if (page != Play || skipEnd || covered(mouse))
        return;
    if (e->button() == Qt::MiddleButton) {
        drag = mouse;
        watchWar = -1;
        cinema = false;
        panning = true;
        following = false;
        return;
    }
    int p = under(mouse);
    if (p < 0)
        return;
    if (e->button() == Qt::RightButton) {
        choose(Look);
        inspectAt(p);
        return;
    }
    if (e->button() == Qt::LeftButton) {
        if(bridgeTool){
            auto b=w.crossing(p);
            if(!b.length){toastMsg(tr2("Нужны два берега, технология и материалы","Check banks, technology and supplies"));return;}
            w.spans.push_back(b);dirty=true;bridgeTool=false;
            selected=p;inspect=Cell;scroll=0;return;
        }
        if (pickRealm >= 0 && p < int(lands.size())) {
            int i = lands[p];
            if (i >= 0) {
                int r = w.towns[i].realm;
                if (w.sovereign(r)) {
                    if (!pickRealm) {
                        realmA = r;
                        pickRealm = 1;
                    } else if (r != realmA) {
                        realmB = r;
                        pickRealm = -1;
                        desk = 0;
                        setPage(Council);
                    }
                }
            }
            return;
        }
        if (w.controlled) {
            walkTo(p);
            return;
        }
        painting = (tool >= Land && tool <= Plant) || (tool >= Biome && tool < AnimalTool) ||
                   (tool >= Heat && tool <= Wet);
        apply(p);
        if (!painting)
            finishStroke();
    }
}
void Game::mouseMoveEvent(QMouseEvent *e) {
    hoverStart = clock;
    int prev = playing ? under(mouse) : -1;
    mouse = e->position() / ui;
    if (miniDrag) {
        cx = clamp((mouse.x() - mini.x()) * w.n / mini.width(), 0., double(w.n));
        cy = clamp((mouse.y() - mini.y()) * w.n / mini.height(), 0., double(w.n));
        return;
    }
    if (panning) {
        cx -= (mouse.x() - drag.x()) / zoom;
        cy -= (mouse.y() - drag.y()) / zoom;
        drag = mouse;
        lesson(0);
    }
    if (painting && page == Play && !covered(mouse) && prev != under(mouse)) {
        int end = under(mouse);
        if (prev < 0 || end < 0) {
            apply(end);
            return;
        }
        int length = w.dist(prev, end);
        for (int i = 1; i < length; i += max(1, radius)) {
            double t = double(i) / length;
            int j = w.at(qRound(std::lerp(prev % w.n, end % w.n, t)),
                         qRound(std::lerp(prev / w.n, end / w.n, t)));
            if (j >= 0 && !covered(screen(j)))
                apply(j);
        }
        apply(end);
    }
}
void Game::mouseReleaseEvent(QMouseEvent *) {
    finishStroke();
    panning = miniDrag = false;
}
void Game::wheelEvent(QWheelEvent *e) {
    mouse = e->position() / ui;
    int d = e->angleDelta().y();
    if (!d)
        return;
    if (page != Play || (inspect != Nothing && panel.contains(mouse))) {
        scroll = clamp(scroll - (d > 0 ? 72 : -72), 0, maxScroll);
        return;
    }
    if (covered(mouse))
        return;
    anchorX = mouse.x();
    anchorY = mouse.y();
    target = clamp(target * pow(1.21, d / 120. * opt.sens / 100.), min(sw, sh) / w.n * .62, 65.);
    lesson(0);
}
void Game::focusOutEvent(QFocusEvent *) {
    held.clear();
    finishStroke();
    panning = miniDrag = false;
}
static int cyr(int k) {
    // ру раскладка: Ц Ф Ы В = физ WASD
    switch (k) {
    case 0x0426: return Qt::Key_W;
    case 0x0424: return Qt::Key_A;
    case 0x042b: return Qt::Key_S;
    case 0x0412: return Qt::Key_D;
    }
    return k;
}
void Game::keyReleaseEvent(QKeyEvent *e) {
    if (!e->isAutoRepeat())
        held.remove(cyr(e->key()));
}
void Game::keyPressEvent(QKeyEvent *e) {
    if (pending.valid())
        return;
    int k = cyr(e->key());
    if (keyboard >= 0) {
        if (k != Qt::Key_Escape) {
            int old = opt.keys[keyboard];
            for (auto &j : opt.keys)
                if (j == k)
                    j = old;
            opt.keys[keyboard] = k;
            preferences(true);
        }
        keyboard = -1;
        return;
    }
    if (skipEnd) {
        if (k == Qt::Key_Escape)
            skipEnd = 0;
        return;
    }
    if(page==Play && k==Qt::Key_F3 && !e->isAutoRepeat()){
        monitor=!monitor; sampleTime.restart();sampleFrames=sampleTicks=0;sampleMs=0;performance.clear();return;
    }
    if(page==Play && bridgeTool && k==Qt::Key_Escape){bridgeTool=false;return;}
    if(page==Play && k==Qt::Key_B && !e->isAutoRepeat() && search.isEmpty() && !e->modifiers() && std::find(opt.keys.begin(),opt.keys.end(),k)==opt.keys.end()){
        toggleBridge();return;
    }
    if (page == Play && k == Qt::Key_F6 && !e->isAutoRepeat()) {
        cinema = !cinema;
        cut = 0;
        scene = 0;
        watchWar = -1;
        choose(Look);
        return;
    }
    if (page == Play && k == Qt::Key_Escape && (cinema || watchWar >= 0 || pickRealm >= 0)) {
        watchWar = -1;
        cinema = false;
        pickRealm = -1;
        clean = false;
        following = false;
        return;
    }
    if (page == Play && k == Qt::Key_F10 && !e->isAutoRepeat()) {
        clean = !clean;
        choose(Look);
        return;
    }
    if (page == Play && k == Qt::Key_F4) {
        setPage(Council);
        return;
    }
    if (k == Qt::Key_Escape) {
        closePanel();
        return;
    }
    if (k == opt.keys[5]) {
        isFullScreen() ? showNormal() : showFullScreen();
        preferences(true);
        return;
    }
    if (page != Play)
        return;
    if (e->modifiers() & Qt::ControlModifier) {
        if (k == Qt::Key_S)
            save(1);
        if (k == Qt::Key_Z)
            reverse(false);
        if (k == Qt::Key_Y)
            reverse(true);
        return;
    }
    held.insert(k);
    if (e->isAutoRepeat())
        return;
    if (std::find(opt.keys.begin(), opt.keys.end(), k) == opt.keys.end()) {
        if (k == Qt::Key_Tab)
            compact = !compact;
        if (k == Qt::Key_Q)
            choose(Look);
        if (k >= Qt::Key_0 && k <= Qt::Key_8)
            speed(k - Qt::Key_0);
    }
    if (k == opt.keys[4])
        speed(rate ? 0 : lastRate);
    if (k == opt.keys[6]) {
        target = sh * .85 / w.n;
        cx = cy = w.n * .5;
        anchorX = sw / 2;
        anchorY = sh / 2;
        following = false;
    }
    if (k == Qt::Key_BracketLeft)
        radius = max(0, radius - 1);
    if (k == Qt::Key_BracketRight)
        radius = min(32, radius + 1);
    if (w.controlled && k == Qt::Key_E) {
        auto *a = w.person(w.controlled);
        if (!a || a->town < 0)
            return;
        dirty = true;
        auto &t = w.towns[a->town];
        auto &u = w.map[a->pos];
        for (auto &h : t.houses)
            if (w.dist(h.pos, a->pos) <= 1) {
                if (h.kind == Market && a->hunger > 0 && t.spend(Food, 1)) {
                    a->hunger = max(0, a->hunger - 52);
                    toastMsg(tr2("Обед на рынке", "Market lunch"));
                    return;
                }
                if (a->energy >= 10 &&
                    ((h.kind == Farm && a->job == Farmer) || (h.kind == Port && a->job == Fisher) ||
                     (h.kind == Workshop && a->job == Maker && t.stock[Iron] > 0 && t.stock[Wood] > 0))) {
                    int good = h.kind == Farm ? Grain : h.kind == Port ? Fish : Tools;
                    if (good == Tools) {
                        t.spend(Iron, 1);
                        t.spend(Wood, 1);
                    }
                    a->energy -= 10;
                    t.add(good, 1);
                    toastMsg(resource(good) + " +1");
                    return;
                }
                a->energy = 100;
                toastMsg(building(h.kind) + tr2(" · отдых", " · rested"));
                return;
            }
        for (auto &b : w.people)
            if (b.id != a->id && w.dist(b.pos, a->pos) <= 1) {
                toastMsg(w.pname(b.id, b.race, b.family) + tr2(" — Моё дело — ", " — My trade is ") +
                         job(b.job));
                return;
            }
        if (u.qty) {
            u.qty--;
            t.add(u.ore, 1);
            toastMsg(resource(u.ore) + " +1");
        } else if (u.plant) {
            u.plant = 0;
            t.add(Wood, 1);
            toastMsg(resource(Wood) + " +1");
        } else
            toastMsg(tr2("Рядом ничего нет", "Nothing in reach"));
        w.mark(a->pos);
    }
}
void Game::closeEvent(QCloseEvent *e) {
    if (!testing && playing && opt.autosave && dirty)
        save(0);
    preferences(true);
    e->accept();
}

void Game::walkTo(int dest) {
    auto *a = w.person(w.controlled);
    if (!a || dest < 0)
        return;
    route.clear();
    if (!w.map[dest].walk()) {
        int door = -1, nearest = INT_MAX;
        for (int dx = -1; dx <= 1; dx++)
            for (int dy = -1; dy <= 1; dy++) {
                int p = w.offset(dest, dx, dy);
                if (p < 0 || !w.map[p].walk())
                    continue;
                int d = w.dist(p, a->pos);
                if (d < nearest) {
                    nearest = d;
                    door = p;
                }
            }
        dest = door;
    }
    if (dest == a->pos)
        return;
    route = w.path(a->pos, dest, false, 30000, true);
    if (route.empty()) {
        toastMsg(tr2("Прохода нет", "No route"));
        return;
    }
    std::reverse(route.begin(), route.end());
    route.pop_back();
    following = true;
}
