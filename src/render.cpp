#include "game.h"
void Game::refresh() {
    terrain = Art::terrain(w, layer);
    groundDetail = {};
    territory();
    w.dirty.clear();
    lastDay = w.day;
}
QPointF Game::screen(int p) const {
    return {sw / 2 + (p % w.n + .5 - cx) * zoom, sh / 2 + (p / w.n + .5 - cy) * zoom};
}
int Game::under(QPointF p) const {
    return w.at(floor(cx + (p.x() - sw / 2) / zoom), floor(cy + (p.y() - sh / 2) / zoom));
}
void Game::backdrop() {
    g->fillRect(QRectF(0, 0, sw, sh), rgb(0x101f33));
    double width = max(sw, sh * 2.0) * 1.025;
    double x = (sw - width) * .57 + sin(clock * .09) * sw * .009;
    g->drawImage(QRectF(x, (sh - width / 2) * .46, width, width / 2), art.sky);
    QLinearGradient shade(0, 0, sw * .74, 0);
    shade.setColorAt(0, Color(6, 15, 34, 252));
    shade.setColorAt(.42, Color(12, 21, 41, 218));
    shade.setColorAt(.85, Color(14, 23, 42, 16));
    shade.setColorAt(1, Qt::transparent);
    g->fillRect(QRectF(0, 0, sw, sh), shade);
    for (int i = 1; i < 72; i++) {
        double x1 = fmod(hash32(i) % 3000 + clock * (4 + i % 5), sw),
               y = fmod(hash32(i + 142) % 2160 + sin(clock + i) * 5, sh);
        g->fillRect(QRectF(x1, y, 2, 2), Color(255, 222, 127, int(85 + 75 * sin(clock + i))));
    }
}
void Game::render() {
    QElapsedTimer paintTime;
    if (profiling)
        paintTime.start();
    actorHits.clear();
    g->fillRect(QRectF(0, 0, sw, sh), rgb(0x12375f));
    if (zoom * w.n < sw || zoom * w.n < sh || cx * zoom < sw / 2 || cy * zoom < sh / 2 ||
        (w.n - cx) * zoom < sw / 2 || (w.n - cy) * zoom < sh / 2)
        for (int i = 1; i < 950; i++) {
            double xpos = fmod(hash32(i + 40) % 5490 + sin(clock * .7 + i) * 3, sw),
                   ypos = fmod(hash32(i + 11) % 3000, sh);
            g->fillRect(QRectF(xpos, ypos, i % 6 + 1, 1),
                        Color(111, 203, 233, 35 + int(sin(clock + i) * 25)));
        }
    if (terrain.isNull() || w.dirty.size() >= w.map.size() ||
        ((layer >= 4 && layer <= 6) && lastDay / 12 != w.day / 12))
        refresh();
    if (lastDay / 12 != w.day / 12 || seenRevision != w.revision)
        territory();
    // Keep nearest-neighbour scaling. Nine small colour patches per tile
    // soften depth steps without filtering the sprites or bleeding across roads.
    const bool patches = zoom > 9 && (layer == 0 || layer == 10);
    if (!patches)
        groundDetail = {};
    bool rebuild = patches && groundDetail.isNull();
    if (rebuild)
        groundDetail = QImage(w.n * 3, w.n * 3, QImage::Format_RGB32);
    auto patch = [&](int p) {
        int x = p % w.n, y = p / w.n;
        auto at = [&](int dx, int dy) {
            int q = w.offset(p, dx, dy);
            return q < 0 || w.map[q].road || w.map[q].water() != w.map[p].water() ? p : q;
        };
        auto pixels = reinterpret_cast<const QRgb *>(terrain.constBits());
        auto mid = [](QRgb a, QRgb b) { return (a & b) + (((a ^ b) & 0xfefefe) >> 1); };
        QRgb c = pixels[p];
        for (int j = -1; j <= 1; ++j) {
            auto *out = reinterpret_cast<QRgb *>(groundDetail.scanLine(y * 3 + 1 + j)) + 3 * x;
            QRgb line = mid(c, mid(c, pixels[at(0, j)]));
            for (int i = -1; i <= 1; i++) {
                QRgb other = mid(pixels[at(i, 0)], pixels[at(i, j)]);
                out[i + 1] = w.map[p].road ? c : mid(line, mid(line, other));
            }
        }
    };
    vector<int> changes;
    for (int p : w.dirty) {
        auto col = Art::color(w, p, layer).rgb();
        if (col != terrain.pixel(p % w.n, p / w.n)) {
            terrain.setPixel(p % w.n, p / w.n, col);
            if (patches && !rebuild)
                changes.push_back(p);
        }
    }
    if (rebuild) {
        for (int p = 0; p < w.n * w.n; ++p)
            patch(p);
    } else
        for (int p : changes)
            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++) {
                    int q = w.offset(p, i, j);
                    if (q >= 0)
                        patch(q);
                }
    w.dirty.clear();
    lastDay = w.day;
    double z = zoom, ox = sw / 2 - cx * z, oy = sh / 2 - cy * z;
    QRectF mapRect(ox, oy, w.n * z, w.n * z);
    g->save();
    if (opt.shake)
        for (auto &h : w.hazards)
            if (h.kind == Quake && h.age >= 2 && h.age < 9) {
                g->translate(round(sin(clock * 64) * 3), round(cos(clock * 41) * 2));
                break;
            }
    g->drawImage(mapRect, patches ? groundDetail : terrain);
    int x0 = max(0, int(-ox / z) - 3), y0 = max(0, int(-oy / z) - 4), x1 = min(w.n, int((sw - ox) / z) + 4),
        y1 = min(w.n, int((sh - oy) / z) + 5);
    auto stampImage = [&](const QImage &im, QPointF pt, double width, double anchor = .75) {
        int wi = max(2, int(round(width))), hi = max(2, int(round(width * im.height() / im.width())));
        if (pt.x() < -wi || pt.x() > sw + wi || pt.y() < -hi || pt.y() > sh + hi)
            return;
        g->drawImage(QRect(qRound(pt.x() - wi * .5), qRound(pt.y() - hi * anchor), wi, hi), im);
    };
    g->save();
    g->setClipRect(mapRect);
    bool detail = z * opt.detail >= 350;
    if ((layer == 0 || layer == 10 || layer == 1 || layer == 2 || layer >= 11) && detail) {
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) {
                int p = y * w.n + x;
                auto &t = w.map[p];
                U h = hash32(p);
                auto pt = screen(p);
                if (opt.fx && !w.snow.empty() && !t.water() && !t.road && w.snowDepth(p))
                    g->fillRect(QRectF(pt.x() - z * .5, pt.y() - z * .5, z + .4, z + .4),
                                Color(230, 242, 255, w.snowDepth(p) * 2));
                if (z > 9 && t.road == 2) {
                    if (w.spanAt(p))
                        continue;
                    bool along = (x > 0 && w.map[p - 1].road) || (x + 1 < w.n && w.map[p + 1].road);
                    g->save();
                    g->translate(pt);
                    if (!along)
                        g->rotate(90);
                    for (int j = -2; j < 2; j++)
                        g->fillRect(QRectF(z * .25 * j, -z * .43, z * .217, z * .86),
                                    rgb((h + j) % 2 ? 0xc68851 : 0xdb9f5e));
                    for (int j : {-1, 1})
                        g->fillRect(QRectF(-z * .51, j * z * .39, z * 1.02, z * .07), rgb(0x603e38));
                    if (z > 16)
                        for (int side : {-1, 1}) {
                            g->fillRect(QRectF(-.5 * z, side * z * .39, z, .035 * z), rgb(0xffc880));
                            g->fillRect(QRectF(-.44 * z, side * z * .39 - .08 * z, .14 * z, .16 * z),
                                        rgb(0x513638));
                            g->fillRect(QRectF(-.42 * z, side * z * .39 - .06 * z, .1 * z, .08 * z),
                                        rgb(0xe9aa61));
                        }
                    g->restore();
                    continue;
                }
                if (z > 12 && !t.road && !t.water()) {
                    if ((z > 23 || (z > 14 && h % 4 == 0)) &&
                        (t.g == Plain || t.g == Forest || t.g == Grassland || t.g == Hill || t.g == Jungle) &&
                        !t.tree())
                        stampImage(art.meadow[h % 32], pt, z, .5);
                    // Irregular strips in the neighbouring biome colour break up straight edges.
                    for (int k = 0; k < 4; k++) {
                        int q = w.offset(p, array<int, 4>{1, -1, 0, 0}[k], array<int, 4>{0, 0, 1, -1}[k]);
                        if (q < 0 || w.map[q].road)
                            continue;
                        auto &adj = w.map[q];
                        bool shore = adj.water();
                        if (!shore && (adj.g == t.g || z < 23 || t.g == Peak || adj.g == Peak ||
                                       adj.g == Lava || t.g == Lava))
                            continue;
                        Color edge = shore ? rgb(0xffdf99) : Color::fromRgb(terrain.pixel(q % w.n, q / w.n));
                        edge.setAlpha(shore ? 215 : 101);
                        for (int j = 0; j < 5; ++j) {
                            double d = z * (.06 + .033 * (hash32(h + j + 7 * k) % 5)),
                                   off = z * (j * .2 - .5);
                            auto strip = [&](double depth, Color c) {
                                g->fillRect(
                                    QRectF(pt.x() + (k < 2 ? (k ? -z * .5 : z * .5 - depth) : off),
                                           pt.y() + (k >= 2 ? (k == 3 ? -z * .5 : z * .5 - depth) : off),
                                           k < 2 ? depth : z * .21, k >= 2 ? depth : z * .21),
                                    c);
                            };
                            if (shore)
                                strip(d + z * .064, Color(155, 113, 60, 106));
                            strip(d, edge);
                        }
                        // Cut a stepped arc into exposed land corners, keeping inland cells intact.
                        if (shore && k < 2)
                            for (int side : {-1, 1}) {
                                int flank = w.offset(p, 0, side);
                                if (flank < 0 || !w.map[flank].water())
                                    continue;
                                Color sea = Color::fromRgb(terrain.pixel(q % w.n, q / w.n));
                                for (int l = 0; l < 4; l++) {
                                    double size = z * array<double, 4>{.31, .18, .10, .045}[l];
                                    double y =
                                        pt.y() + side * z * (.5 - l * .075) - (side > 0 ? z * .078 : 0);
                                    g->fillRect(
                                        QRectF(pt.x() + (k ? -.5 * z : .5 * z - size), y, size, z * .078),
                                        Color(255, 244, 198));
                                    if (l < 3)
                                        g->fillRect(QRectF(pt.x() + (k ? -.5 * z : .5 * z - size * .68), y,
                                                           size * .68, z * .078),
                                                    sea);
                                }
                            }
                    }
                }
                if (z > 9 && t.road == 1) {
                    bool stone = w.pavedAt(p);
                    if (stone) {
                        g->fillRect(QRectF(pt.x() - .5 * z, pt.y() - .5 * z, z, z), rgb(0x807e79));
                        for (int j = 0; j < 3; ++j)
                            for (int i = 0; i < 3; ++i)
                                g->fillRect(QRectF(pt.x() + z * (i / 3. - .49), pt.y() + z * (j / 3. - .49),
                                                   .31 * z, .30 * z),
                                            rgb((h + i + j) % 3 ? 0xb5aa98 : 0xc9beaa));
                    }
                    int exits = 0;
                    for (int k = 0; k < 4; k++) {
                        int q = w.offset(p, array<int, 4>{1, -1, 0, 0}[k], array<int, 4>{0, 0, 1, -1}[k]);
                        if (q < 0 || !w.map[q].road)
                            continue;
                        ++exits;
                        g->fillRect(QRectF(pt.x() + z * (k < 2 ? (k ? -.51 : 0) : -.28),
                                           pt.y() + z * (k >= 2 ? (k == 3 ? -.51 : 0) : -.28), z * .56,
                                           z * .56),
                                    Color(255, 222, 162, stone ? 25 : 94));
                    }
                    if (exits >= 3 && z > 19 && !w.lampAt(p) && h % 3 == 0) {
                        g->fillRect(QRectF(pt.x() + .31 * z, pt.y() - .38 * z, .07 * z, .72 * z),
                                    rgb(0x543728));
                        g->fillRect(QRectF(pt.x() + .12 * z, pt.y() - .34 * z, .42 * z, .13 * z),
                                    rgb(0xe4b166));
                        g->fillRect(QRectF(pt.x() + .22 * z, pt.y() - .18 * z, .36 * z, .08 * z),
                                    rgb(0x94512c));
                    }
                    if (z > 23) {
                        for (int j : {-1, 1}) {
                            int right = w.offset(p, j, 0), down = w.offset(p, 0, j);
                            if (right >= 0 && !w.map[right].road)
                                g->fillRect(
                                    QRectF(pt.x() + (j > 0 ? .40 : -.5) * z, pt.y() - .5 * z, z * .1, z),
                                    Color(116, 76, 45, 68));
                            if (down >= 0 && !w.map[down].road)
                                g->fillRect(
                                    QRectF(pt.x() - .5 * z, pt.y() + (j > 0 ? .40 : -.5) * z, z, z * .1),
                                    Color(116, 76, 45, 68));
                        }
                    }
                    for (int i = 0; i < 4; i++) {
                        U seed = hash32(h + i);
                        g->fillRect(QRectF(pt.x() + z * (int(seed % 72) - 36) * .01,
                                           pt.y() + z * (int(seed / 100 % 72) - 36) * .01, z * .18, z * .105),
                                    Color(107, 51, 43, 59));
                    }
                    continue;
                }
                if (t.water() && !t.road) {
                    if (z > 9) {
                        for (int k = 0; k < 4; k++) {
                            int j = w.offset(p, array<int, 4>{0, 1, 0, -1}[k], array<int, 4>{-1, 0, 1, 0}[k]);
                            if (j < 0 || w.map[j].water())
                                continue;
                            g->save();
                            g->translate(pt);
                            g->rotate(k * 90);
                            for (int l = 0; l < 4; l++) {
                                double depth = z * (.09 + .055 * sin(clock * 1.6 + p * .16 + l * .82));
                                g->fillRect(QRectF(z * (-.5 + .25 * l), -z * .51, z * .261, depth + z * .18),
                                            Color(171, 247, 205, 80));
                                g->fillRect(QRectF(z * (-.5 + .25 * l), -z * .51, z * .261, depth + 1),
                                            Color(255, 251, 211, 183));
                            }
                            g->restore();
                        }
                    }
                    if (z > 14 && h % (z > 23 ? 3 : 9) == 0)
                        stampImage(art.ripples[(h / 3) % 16], pt, z, .5);
                    if (opt.water && h % 11 == 0) {
                        double a = sin(clock * 1.9 + (h % 500) * .15);
                        g->fillRect(QRectF(pt.x() + z * (a * .2 - .4), pt.y(), z * (.47 + .28 * a),
                                           max(1., z * .065)),
                                    Color(196, 255, 255, 85 + int(a * 54)));
                    }
                    continue;
                }
                auto mineral = [&] {
                    if (t.qty && !t.road && z > 8) {
                        auto point = screen(p);
                        if (t.tree())
                            point += QPointF(z * .3, z * .31);
                        stampImage(art.deposit(t, p), point, z * (t.tree() ? .62 : 1.04), .68);
                    }
                };
                if (t.g == Peak) {
                    if (h % 5 == 0 || z >= 14) {
                        pt += QPointF((int(h % 19) - 9) * .035 * z, (int(h / 20 % 15) - 7) * .043 * z);
                        stampImage(art.summit[h % 3], pt, z * (1.22 + (h % 13) * .096));
                    }
                    mineral();
                    continue;
                }
                if (t.qty && !t.road && z > 8) {
                    mineral();
                    if (!t.tree() || z >= 10)
                        continue;
                }
                if (t.g == Lava || ((t.g >= Fairy) && h % 7 == 0)) {
                    g->fillRect(QRectF(pt.x(), pt.y(), z * .28, z * .28),
                                Color(255, 204, 120, 150 + int(90 * sin(clock * 2 + p))));
                }
                if (t.plant && !t.road && ((t.plant >= 3 && t.plant <= 6) || z > 8)) {
                    if (t.tree() && z >= 10)
                        continue;
                    pt += QPointF((int(h % 19) - 9) * .026 * z, (int(h / 20 % 15) - 7) * .029 * z);
                    double scale = (t.plant < 3 || t.plant > 6) ? .92 : 1.55;
                    if (t.age < 14)
                        scale *= .64;

                    stampImage(art.plants[t.plant], pt, z * (scale * .81 + h % 31 * .017), .83);
                } else if (z > 11 && z <= 18 && h % 3 == 0 && !t.road) {
                    g->fillRect(QRectF(pt.x() - z * .25, pt.y(), z * .23, z * .1), Color(255, 246, 173, 70));
                    g->fillRect(QRectF(pt.x() + z * .2, pt.y() - z * .19, z * .12, z * .1),
                                Color(42, 70, 53, 60));
                }
            }
    }
    if (layer == 1 || layer == 2 || layer == 8 || layer == 9 || layer >= 11)
        g->drawImage(mapRect, borders);
    if (profiling)
        costs[0] += paintTime.nsecsElapsed();
    auto vessel = [&](int kind, const vector<int> &route, int from, int to) {
        if (route.empty() || (layer != 0 && layer != 10))
            return;
        double pos = std::lerp(double(from), double(to), clamp(acc, 0., 1.));
        int a = clamp(int(pos), 0, int(route.size()) - 1), b = min(a + 1, int(route.size()) - 1);
        auto p = screen(route[a]), delta = screen(route[b]) - p;
        p += delta * (pos - a);
        if (p.x() < -3 * z || p.y() < -3 * z || p.x() > sw + 3 * z || p.y() > sh + 3 * z)
            return;
        double s = max(10., z * array<double, 5>{1.05, 1.56, 1.78, 2.1, 1.91}[kind]);
        g->save();
        g->translate(p);
        if ((to < from ? -1 : 1) * delta.x() < 0)
            g->scale(-1, 1);
        double wave = sin(motionTime * 4 + route.front());
        if (z > 6 && to != from) {
            g->setPen(QPen(Color(215, 255, 255, 170), max(1., s * .035)));
            for (int j : {-1, 1}) {
                g->drawLine(QPointF(-s * .32, 0), QPointF(-s * (.73 + .1 * wave), j * s * .11));
                if (kind <= Ferry)
                    g->drawLine(QPointF(0, -s * .09), QPointF(s * wave * .24, s * .18 * j));
            }
        }
        g->rotate(wave * 3 + clamp(delta.y() / z, -1., 1.) * 7);
        stampImage(art.boats[kind], QPointF(0, wave * .032 * s), s, .79);
        g->restore();
    };
    for (auto &v : w.fleet)
        vessel(v.kind, v.route, v.prev, v.step);
    for (auto &l : w.links) {
        if (!w.towns[l.a].count || !w.towns[l.b].count)
            continue;
        if (layer == 10) {
            QPolygonF line;
            for (int p : l.route)
                line << screen(p);
            g->setPen(QPen(l.relation < 0 ? rgb(0xf86a62) : l.sea ? rgb(0xa6f4ff) : gold(), 2, Qt::DashLine));
            g->drawPolyline(line);
        }
        if (l.sea && w.rules[Trade] && l.relation >= 0 && (layer == 0 || layer == 10)) {
            if (l.built)
                vessel(Freighter, l.route, l.previous, l.leg);
        }
    }
    // Draw the deck above passing hulls, then carriers and ordinary pedestrians.
    if (layer == 0 || layer == 10 || layer == 1 || layer == 2 || layer >= 11) {
        for (auto &b : w.spans) {
            if (z < 4)
                continue;
            for (int j = 1; j <= b.length; ++j) {
                auto pt = screen(b.bank + j * b.step);
                if (pt.x() < -z || pt.y() < -z || pt.x() > sw + z || pt.y() > sh + z)
                    continue;
                g->save();
                g->translate(pt);
                if (b.step == w.n)
                    g->rotate(90);
                g->scale(z, z);
                auto rect = [&](double x, double y, double dx, double dy, int c) {
                    g->fillRect(QRectF(x, y, dx, dy), rgb(c));
                };
                bool pier = j == 1 || j == b.length || j % 3 == 0;
                if (pier || b.stage < 3) {
                    g->fillRect(QRectF(-.23, .25, .64, .59), Color(11, 31, 43, 91));
                    rect(-.24, -.42, .34, 1.02, b.type ? 0x505664 : 0x653c2a);
                    rect(-.18, -.44, .19, 1, b.type ? 0x949399 : 0xa87243);
                }
                if (b.stage >= 2) {
                    rect(-.51, -.34, 1.02, .76, 0x44333a);
                    if (b.type && !pier) {
                        rect(-.5, .4, 1, .08, 0x5c5760);
                        for (int k : {-1, 1})
                            rect(k < 0 ? -.5 : .33, .47, .17, .1, 0x666773);
                    }
                    for (int k = 0; k < 5; ++k)
                        rect(-.5 + k * .2, -.31, .19, .64,
                             b.type ? ((j + k) % 2 ? 0xa9a398 : 0xc5c0af)
                                    : ((j + k) % 2 ? 0xbb7848 : 0xe1aa67));
                }
                if (b.stage == 3)
                    for (int side : {-1, 1}) {
                        double y = side * .37;
                        rect(-.51, y - .05, 1.02, .1, b.type ? 0x505061 : 0x653a2a);
                        rect(-.51, y - .065, 1.02, .04, b.type == 2 ? 0xffcf70 : 0xefdbaf);
                        rect(-.44, y - .12, .15, .19, 0x493841);
                        rect(-.43, y - .13, .12, .08, 0xf6da98);
                        if (b.type == 2 && pier) {
                            rect(-.17, y - .18, .25, .31, 0x48475b);
                            rect(-.14, y - .21, .19, .15, 0xd4cab6);
                            rect(-.08, y - .16, .07, .07, 0xf5ae45);
                        }
                    }
                g->restore();
            }
        }
        for (auto &l : w.links)
            if (!l.sea && l.captain) {
                auto *a = w.person(l.captain);
                if (!a)
                    continue;
                int last = int(l.route.size()) - 1;
                int previous = clamp(l.previous, 0, last);
                int steps = abs(l.leg - previous);
                int direction = steps ? (previous < l.leg ? 1 : -1) : l.direction;
                double travel = steps * clamp(acc, 0., 1.);
                int completed = min(int(travel), max(0, steps - 1));
                int start = previous + completed * direction;
                int end = clamp(start + direction, 0, last);
                if (start == end)
                    start = clamp(end - direction, 0, last);
                auto heading = screen(l.route[end]) - screen(l.route[start]);
                auto p = steps ? screen(l.route[start]) + heading * (travel - completed)
                               : screen(l.route[l.leg]);
                if (p.x() < -z || p.y() < -z || p.x() > sw + z || p.y() > sh + z)
                    continue;
                int face = heading.x() > 0 ? 1 : heading.x() < 0 ? 3 : heading.y() < 0 ? 2 : 0;
                facing.insert(a->id, face);
                stampImage(art.character(*a, face, steps ? 1 + int(motionTime * 9) % 8 : 0),
                           p, z * .72, .91);
                auto cart = p - heading * .44;
                g->fillRect(QRectF(cart.x() - .23 * z, cart.y() - .16 * z, .46 * z, .16 * z), rgb(0x744632));
                for (int k : {-1, 1})
                    g->fillRect(
                        QRectF(cart.x() + k * .14 * z - .06 * z, cart.y() - .04 * z, .12 * z, .12 * z),
                        rgb(0x372933));
                if (std::any_of(l.cargo.begin(), l.cargo.end(), [](int c) { return c > 0; }))
                    g->fillRect(QRectF(cart.x() - .18 * z, cart.y() - .35 * z, .36 * z, .19 * z),
                                rgb(l.cargo[Food]    ? 0xf4c357
                                    : l.cargo[Stone] ? 0xaaa9ad
                                                     : 0xc5884c));
            }
    }
    if (layer == 0 || layer == 10 || layer == 1 || layer == 2 || layer >= 11) {
        if (profiling)
            paintTime.start();
        actors();
        if (profiling)
            costs[1] += paintTime.nsecsElapsed();
        if (opt.lights) {
            double angle = (w.day + acc) * (6.28318530718 / Year);
            double sun = cos(angle);
            int alpha = qRound(213 * (.5 - .5 * cos(3.14159265 * clamp((.55 - sun) / 1.30, 0., 1.))));
            if (alpha) {
                QLinearGradient moon(0, 0, sw, sh);
                moon.setColorAt(0, Color(4, 8, 29, alpha));
                moon.setColorAt(.42, Color(14, 29, 62, int(alpha * .88)));
                moon.setColorAt(1, Color(4, 8, 25, alpha));
                g->fillRect(mapRect, moon);
            }
            double dusk = max(0., 1. - abs(sun) * 2.1);
            if (dusk > 0)
                g->fillRect(mapRect, Color(255, sin(angle) > 0 ? 137 : 190, 89, int(47 * dusk)));
            if (alpha > 18 && z > 8) {
                g->save();
                g->setOpacity((alpha - 18) / 195.);
                if (w.night())
                    for (auto &l : w.lamps)
                        if (l.state == 1) {
                            auto street = screen(l.pos);
                            double radius = z * l.radius;
                            if (!QRectF(-radius, -radius, sw + 2 * radius, sh + 2 * radius).contains(street))
                                continue;
                            int side = w.lampSide(l.pos);
                            auto foot = street + QPointF(.33 * side * z, .23 * z);
                            // Compress the cached falloff toward nearby walls without hard clip edges.
                            double left = radius, right = radius, front = radius;
                            for (int dy = 0; dy <= l.radius + 1; ++dy)
                                for (int dx = -l.radius; dx <= l.radius; ++dx) {
                                    int q = w.offset(l.pos, dx, dy);
                                    if (q < 0 || w.map[q].road != 3)
                                        continue;
                                    double x = dx - .33 * side;
                                    if (dy <= 2) {
                                        double &reach = x < 0 ? left : right;
                                        reach = min(reach, z * max(.75, abs(x) - .15));
                                    } else if (abs(x) < 1.5)
                                        front = min(front, z * (dy - 1.));
                                }
                            double half = art.halo.width() * .5;
                            for (int col = 0; col < 2; ++col)
                                for (int row = 0; row < 2; ++row)
                                    g->drawImage(QRectF(foot.x() - (col ? 0 : left),
                                                        foot.y() - (row ? 0 : radius), col ? right : left,
                                                        row ? front : radius),
                                                 art.halo, QRectF(col * half, row * half, half, half));
                            if (!side)
                                continue;
                            auto pt = foot - QPointF(0, .673 * z);
                            stampImage(art.halo, pt, z * 1.35, .5);
                            g->fillRect(QRectF(pt.x() - z * .10, pt.y() - z * .12, z * .22, z * .23),
                                        rgb(0xfff5aa));
                        }
                if (w.night())
                    for (auto &t : w.towns)
                        if (t.count && t.b[Port])
                            for (auto &h : t.houses)
                                if (h.kind == Port) {
                                    auto pt = screen(h.pos) + QPointF(-.68 * z, -1.34 * z);
                                    stampImage(art.halo, pt, z * 5, .5);
                                    g->fillRect(QRectF(pt.x() - .09 * z, pt.y() - .09 * z, .18 * z, .18 * z),
                                                rgb(0xffed96));
                                }
                QSet<int> occupied;
                for (auto &a : w.people)
                    if (a.inside && a.town >= 0 && a.home >= 0 && a.home < int(w.towns[a.town].houses.size()))
                        occupied.insert(w.towns[a.town].houses[a.home].pos);
                for (auto &t : w.towns)
                    if (t.count)
                        for (auto &h : t.houses) {
                            auto b = screen(h.pos);
                            if (b.x() < -3 * z || b.y() < -2 * z || b.x() > sw + 3 * z || b.y() > sh + 3 * z)
                                continue;
                            double u = (2.08 + .14 * h.level) * z / 28;
                            if (h.kind == House) {
                                if (!occupied.contains(h.pos))
                                    continue;
                                stampImage(art.halo, b, z * 2.7, .5);
                                int design = hash32(h.pos + t.custom) % 8;
                                int left = h.level == 1 ? 4 + (design & 1) : 2, right = 27 - left;
                                int door = design % 3 == 0 ? left + 3 : design % 3 == 1 ? right - 7 : 11;
                                auto window = [&](int x, int y) {
                                    QPointF p =
                                        b + QPointF((x + 1.5 - 14) * u, z * .43 + (y + 1.5 - 32 * .93) * u);
                                    stampImage(art.halo, p, 14 * u, .5);
                                    g->fillRect(QRectF(p.x() - 1.5 * u, p.y() - 1.5 * u, u, 3 * u),
                                                rgb(0xffef99));
                                    g->fillRect(QRectF(p.x() + .5 * u, p.y() - 1.5 * u, u, 3 * u),
                                                rgb(0xffcc66));
                                };
                                for (int x : {left + 3, right - 5})
                                    if (x + 3 < door || x > door + 6)
                                        window(x, 23);
                                if (h.level >= 3)
                                    for (int x : {5, 12, 19})
                                        window(x, 15);
                            } else if (h.kind == Market || h.kind == Palace || h.kind == Workshop)
                                stampImage(art.halo, b, z * 1.65, .5);
                        }
                g->restore();
            }
            const array<Color, 4> tints{Color(145, 232, 132, 7), Color(255, 215, 95, 11),
                                        Color(243, 137, 53, 24), Color(180, 220, 255, 27)};
            int season = w.season();
            double change = w.rules[Seasons] ? clamp((w.day % 12 + acc - 9.) / 3., 0., 1.) : 0.;
            auto from = tints[season], to = tints[(season + 1) % 4];
            Color tint = blend(from, to, change);
            tint.setAlpha(qRound(std::lerp(from.alpha(), to.alpha(), change)));
            g->fillRect(mapRect, tint);
        }
        if (opt.fx && w.weather) {
            double age = w.day - w.weatherStart + clamp(acc, 0., 1.);
            double fade = clamp(min(age, w.weatherEnd - w.weatherStart - age) / 1.35, 0., 1.);
            bool snow = w.snowfall(),
                 heavy = w.weather == Thunderstorm || w.weather == Downpour || w.weather == Snowstorm;
            if (w.weather == Mist || w.weather == Overcast || heavy || w.wetSky() || snow) {
                g->fillRect(mapRect, w.weather == Mist ? Color(197, 218, 229, int(92 * fade))
                                                       : Color(15, 28, 58, int((heavy ? 72 : 31) * fade)));
            } else
                g->fillRect(mapRect, w.weather == 5 ? Color(132, 70, 218, 49) : Color(232, 142, 36, 51));
            if (w.weather == Thunderstorm && age >= 3 && age < 3.21)
                g->fillRect(mapRect, Color(219, 232, 255, int(155 * (1 - (age - 3) / .21))));
            if (snow || w.wetSky()) {
                g->save();
                g->setOpacity(fade);
                g->setPen(QPen(Color(188, 220, 246, heavy ? 166 : 130), 1.4));
                int total = min(1900, int(sw * sh / (heavy ? 1450 : 4800)));
                for (int i = 0; i < total; i++) {
                    U h = hash32(i + 33);
                    double speed = (snow ? 41 : 520) * (1. + h % 100 * .006);
                    double x = fmod(h % 8192 + motionTime * w.wind * (snow ? .4 : 1.55) +
                                        (snow ? sin(motionTime + i) * 12 : 0),
                                    sw);
                    if (x < 0)
                        x += sw;
                    double y = fmod((h >> 16) % 8192 + motionTime * speed, sh);
                    if (snow) {
                        int p = under({x, y});
                        if (p >= 0 && w.localTemp(p) <= 1)
                            g->fillRect(QRectF(x, y, 2 + i % 3, 2 + i % 3), Color(245, 252, 255, 205));
                    } else {
                        g->drawLine(QPointF(x, y), QPointF(x + w.wind * .035, y + speed * .021));
                        if (i % 11 == 0) {
                            int p = under({x, y});
                            if (p >= 0)
                                g->fillRect(QRectF(x - 3, y + 14, 6, 1),
                                            Color(211, 240, 255, w.map[p].water() ? 190 : 105));
                        }
                    }
                }
                g->restore();
            }
        }
    }
    g->restore();
    if (layer == 1 || layer == 12 || layer == 13) {
        QSet<int> marked;
        auto marker = [&](int i, bool disputed) {
            if (marked.contains(i) || !w.towns[i].count)
                return;
            marked.insert(i);
            auto p = screen(w.towns[i].pos);
            Color color = disputed ? rgb(0xff805d) : gold();
            double size = clamp(zoom * 1.6, 13., 39.) + sin(clock * 3) * 2;
            g->save();
            g->setPen(QPen(rgb(0x132036), 5));
            g->setBrush(Qt::NoBrush);
            g->drawEllipse(p, size, size);
            g->setPen(QPen(color, 2));
            g->drawEllipse(p, size, size);
            g->restore();
            QRectF badge(p.x() - 70, p.y() + size + 3, 140, 26);
            box(badge, rgb(0x122239), 5, color);
            text(badge,
                 disputed ? tr2("Спор за город", "Disputed")
                          : tr2("Владелец · ", "Owner · ") + w.title(w.towns[i].realm),
                 13, color, Qt::AlignCenter, true);
            if (page == Play)
                area(badge, [this, i] { goTown(i); }, w.title(w.towns[i].realm));
        };
        for (auto &t : w.treaties)
            if (t.claim >= 0)
                marker(t.claim, true);
        for (auto it = w.changes.rbegin();
             it != w.changes.rend() && it->day + 2 * Year > w.day && marked.size() < 8; it++)
            if (it->from >= 0 && it->to >= 0 && it->from != it->to)
                marker(it->city, false);
    }
    if (opt.names) {
        vector<QRectF> shown;
        for (auto &t : w.towns) {
            if (!t.count)
                continue;
            bool political = layer == 1 || layer == 12 || layer == 13;
            if (political && z < 7 && !t.state)
                continue;
            auto pt = screen(t.pos);
            QRectF r(pt.x() - 71, pt.y() - max(34., zoom * 3.4), 142, 25);
            if (!r.intersects(QRectF(0, 0, sw, sh)))
                continue;
            if (std::any_of(shown.begin(), shown.end(), [&](auto &u) { return r.intersects(u); }))
                continue;
            shown.push_back(r);
            if (page == Play) {
                int i = int(&t - w.towns.data());
                area(
                    r,
                    [this, i] {
                        choose(Look);
                        selected = i;
                        scroll = 0;
                        inspect = City;
                    },
                    t.name);
            }
            box(r, Color(12, 20, 34, 213), 6, flag(w.color(t.realm)));
            text(r,
                 political && t.state ? "♛ " + w.title(&t - w.towns.data())
                                      : (t.state ? "♛ " : "") + t.name + "  " + num(t.count),
                 political && t.state ? 16 : 13, flag(w.color(t.realm)), Qt::AlignCenter, true);
        }
    }
    phenomena();
    banners();
    g->restore();
    if (page == Play && bridgeTool && !covered(mouse)) {
        int p = under(mouse);
        if (p >= 0) {
            auto b = w.crossing(p);
            auto a = screen(b.length ? b.bank : p), end = screen(b.length ? b.end() : p);
            g->setPen(QPen(b.length ? mint() : rgb(0xff7965), max(2., .38 * z), Qt::DashLine));
            if (b.length) {
                g->drawLine(a, end);
                auto m = (a + end) * .5;
                QRectF label(m.x() - 132, m.y() - z * .6 - 31, 264, 29);
                box(label);
                text(label,
                     num(b.length) + "   ·   " + resource(Wood) + " " + num(b.wood()) + "   " +
                         resource(Stone) + " " + num(b.stone()),
                     14, gold());
            } else
                g->drawLine(a - QPointF(.38 * z, 0), a + QPointF(.38 * z, 0));
        }
    }
    if (page == Play && !covered(mouse) && !w.controlled && tool != Look) {
        int p = under(mouse);
        if (p >= 0) {
            auto pt = screen(p);
            double d = (tool == Look || (tool >= 80 && tool < Meteor) || tool == Pick || tool == Fill
                            ? 1
                            : (timed(tool) ? max(1, radius) : radius) * 2 + 1) *
                       z;
            g->setPen(QPen(QColor(246, 255, 220, 216), 1.6));
            g->setBrush(timed(tool) ? Color(248, 94, 34, 48) : Color(237, 236, 136, 35));
            if (timed(tool)) {
                g->drawLine(pt - QPointF(5, 0), pt + QPointF(5, 0));
                g->drawLine(pt - QPointF(0, 5), pt + QPointF(0, 5));
                if (tool == Quake)
                    g->drawLine(pt - QPointF(.22 * d, .44 * d), pt + QPointF(.22 * d, .44 * d));
            }
            if ((!shape || timed(tool)) && d > z)
                g->drawEllipse(pt, d / 2, d / 2);
            else
                g->drawRect(QRectF(pt.x() - d / 2, pt.y() - d / 2, d, d));
        }
    }
    if (opt.fx && pulse >= 0 && clock - pulseTime < 1.3) {
        double f = (clock - pulseTime) / 1.3, r = (pulseRadius + .5) * z;
        auto p = screen(pulse);
        auto c = rgb(array<int, 7>{0xffc15d, 0xff7344, 0x66eeff, 0xffab5d, 0x84ff91, 0xf38bff,
                                   0x65efdf}[power - Meteor]);
        c.setAlpha(int(245 * (1 - f)));
        g->save();
        g->setPen(QPen(c, 3));
        g->setBrush(Qt::NoBrush);
        g->drawEllipse(p, r * f, r * f);
        for (int i = 0; i < 36; i++) {
            double a = i * .17453 + f, h = r * sqrt(f) * (.55 + .15 * (i % 4));
            auto loc = p + QPointF(h * cos(a), h * sin(a) - sin(f * 3.14) * z * (i % 4) * .35);
            g->fillRect(QRectF(loc, QSizeF(4, 4)), i % 3 ? c : Color(255, 255, 255, c.alpha()));
        }
        g->restore();
    }
    if (opt.fx)
        for (auto &b : particles) {
            auto pt = screen(b.pos);
            double t = clock - b.t;
            for (int i = 0; i < 8; i++)
                g->fillRect(
                    QRectF(pt.x() + cos(i * 13.4) * 40 * t, pt.y() - t * 60 + sin(i * 13.4) * 29 * t, 3, 3),
                    gold());
        }
}

void Game::territory() {
    seenRevision = w.revision;
    if (layer != 1 && layer != 2 && layer != 8 && layer != 9 && layer < 11) {
        borders = {};
        lands.clear();
        return;
    }
    lands = w.atlas();
    borders = QImage(w.n, w.n, QImage::Format_ARGB32_Premultiplied);
    borders.fill(0);
    vector<int> rival(w.towns.size(), -1);
    for (auto &c : w.wars)
        if (c.end < 0) {
            rival[c.a] = c.b;
            rival[c.b] = c.a;
        }
    vector<int> highlight(w.towns.size());
    if (layer == 1 || layer == 12 || layer == 13) {
        for (auto it = w.changes.rbegin(); it != w.changes.rend() && it->day + 2 * Year > w.day; it++)
            if (it->from >= 0 && it->to >= 0 && it->from != it->to)
                highlight[it->city] = 1;
        for (auto &t : w.treaties)
            if (t.claim >= 0)
                highlight[t.claim] = 2;
    }
    vector<Color> palette;
    for (int i = 0; i < int(w.towns.size()); i++) {
        auto &t = w.towns[i];
        Color c = flag(w.color(t.realm));
        if (layer == 2)
            c = flag(t.custom);
        if (layer == 11)
            c = flag(i);
        if (layer == 8 || layer == 9)
            c = blend(rgb(0x398fd0), rgb(0xff754f), layer == 8 ? t.count / 250. : t.wealth / 1200.);
        if (layer == 12)
            c = t.realm == realmA ? gold() : treatyColor(w.status(realmA, t.realm));
        if (layer == 13 && rival[t.realm] < 0)
            c = muted();
        palette.push_back(c);
    }
    auto code = [&](int p) {
        return p < 0 || lands[p] < 0                     ? -1
               : layer == 2                              ? w.towns[lands[p]].custom
               : layer == 11 || layer == 8 || layer == 9 ? lands[p]
                                                         : w.towns[lands[p]].realm;
    };
    for (int p = 0; p < int(lands.size()); p++) {
        int i = lands[p];
        if (i < 0)
            continue;
        int id = code(p), r = w.towns[i].realm;
        bool edge = false, disputed = false;
        for (int d : {1, -1, w.n, -w.n}) {
            int j = p + d;
            if (j < 0 || j >= w.n * w.n || w.dist(j, p) > 1 || code(j) != id)
                edge = true;
            if (rival[r] >= 0 && j >= 0 && j < w.n * w.n && w.dist(j, p) == 1 && lands[j] >= 0 &&
                w.towns[lands[j]].realm == rival[r])
                disputed = true;
        }
        bool rim = highlight[i] &&
                   (p % w.n == 0 || p % w.n == w.n - 1 || p < w.n || p >= w.n * (w.n - 1) ||
                    lands[p - 1] != i || lands[p + 1] != i || lands[p - w.n] != i || lands[p + w.n] != i);
        Color c = rim ? (highlight[i] == 2 ? rgb(0xff805d) : gold()) : disputed ? rgb(0xff475d) : palette[i];
        c.setAlpha(rim ? 240 : edge ? 200 : (highlight[i] ? 155 : layer == 12 ? 125 : 86) * fill / 100);
        reinterpret_cast<QRgb *>(borders.scanLine(p / w.n))[p % w.n] = qPremultiply(c.rgba());
    }
}
