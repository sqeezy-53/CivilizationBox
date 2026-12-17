#include "game.h"
void Game::phenomena() {
    const double z = zoom;
    auto square = [&](QPointF p, double size, Color c) {
        g->fillRect(QRectF(p.x() - size / 2, p.y() - size / 2, size, size), c);
    };
    g->save();
    for (int q : w.vents) {
        auto p = screen(q);
        if (!QRectF(-3 * z, -3 * z, sw + 6 * z, sh + 6 * z).contains(p))
            continue;
        bool active = std::any_of(w.hazards.begin(), w.hazards.end(),
                                  [&](auto &e) { return e.kind == Caldera && e.pos == q; });
        double s = max(1., z / 7);
        for (int k = 0; k < 15; k++) {
            int width = 4 + k * 2 / 3;
            auto b = p + QPointF(0, (k - 13) * s);
            g->fillRect(QRectF(b.x() - width * s, b.y(), width * s * 2, s + 1), rgb(0x342b42));
            g->fillRect(QRectF(b.x() - (width - 1) * s, b.y(), (width - 1) * s, s + 1), rgb(0x786173));
            for (int side : {-1, 1})
                square(b + QPointF(side * s * (1 + k / 2 + int(sin(k))), 0), s * 1.6,
                       active ? rgb(k % 3 ? 0xff6532 : 0xffce65) : rgb(0x554857));
        }
        g->fillRect(QRectF(p.x() - 4 * s, p.y() - 14 * s, 8 * s, 2 * s), active ? gold() : rgb(0x241d35));
    }
    for (auto &cell : w.temporary)
        if (cell.kind == Wildfire) {
            auto foot = screen(cell.pos);
            if (!QRectF(-z, -z, sw + 2 * z, sh + 3 * z).contains(foot))
                continue;
            double unit = max(1., z / 7);
            double height = unit * (4 + 2 * sin(clock * 9 + cell.pos));
            square(foot, unit * 6, Color(111, 44, 32, 175));
            square(foot - QPointF(0, height * .55), unit * 5, rgb(0xe74c25));
            square(foot - QPointF(unit, height), unit * 3, rgb(0xff9a28));
            square(foot - QPointF(0, unit), unit * 3, rgb(0xffed86));
            if (opt.fx)
                square(foot - QPointF(0, height + unit * 4), unit * 3, Color(55, 43, 61, 123));
        }
    blastStart.removeIf([&](auto it) { return clock - it.value() > 2; });
    for (auto &e : w.hazards) {
        auto p = screen(e.pos);
        double radius = (e.r + .5) * z, t = e.age + clamp(acc, 0., 1.), a = t - e.onset(), life = e.life();
        if (e.kind == Pop) {
            t = a = max(t, (clock - blastStart.value(e.pos, clock - 2)) * 8);
            if (t >= life)
                continue;
        }
        if (!QRectF(-radius - 300, -radius - 300, sw + 2 * radius + 600, sh + 2 * radius + 600).contains(p))
            continue;
        double size = clamp(z * .16, 2., 10.);
        g->save();
        g->setOpacity(clamp((life - t) / 4., 0., 1.));
        g->setBrush(Qt::NoBrush);
        auto ring = [&](double r, Color col) {
            g->setPen(QPen(col, size * .65));
            g->drawEllipse(p, r, r);
        };
        if (a < 0) {
            ring(radius, Color(255, 244, 190, 185));
            if (e.kind == Meteor) {
                auto head = p + QPointF(-a * 38, a * 69);
                for (int k = 15; k >= 0; k--)
                    square(head + QPointF(7 * k + sin(k + t * 3) * 4, -11 * k), size * (5 - k * .28),
                           Color(255, 83 + 8 * k, 54, 245 - 13 * k));
                square(head, size * 4, rgb(0xffbb39));
                square(head, size * 2, Qt::white);
            }
            g->restore();
            continue;
        }
        if (e.kind == Wildfire) {
            g->restore();
            continue;
        }
        if (e.kind == Pop || e.kind == Meteor) {
            bool blast = e.kind == Pop;
            ring(radius * min(1.3, a * .35), blast ? rgb(0xff8634) : gold());
            if (a < 1.6 && opt.fx) {
                g->setPen(Qt::NoPen);
                g->setBrush(Color(255, 244, 206, int(95 - 56 * a)));
                g->drawEllipse(p, radius * .85, radius * .85);
            }
            for (int j = 0; j < (opt.fx ? 60 : 12); ++j) {
                double k = j * 2.4, r = radius * (.36 + (j % 8) * .1) * min(1., a * .49);
                auto b = p + QPointF(cos(k) * r, sin(k) * r * .76 - size * a * (1 + j % 4) * .5);
                square(b, size * (1 + j % 5),
                       blast ? Color(185, 75 + j * 2, 48, 172) : Color(99, 76, 81, 151));
                square(b, size, blast ? rgb(0xff8634) : gold());
            }
        } else if (e.kind == Caldera) {
            for (int i = 0; i < 22; i++) {
                double f = fmod(a * .081 + i * .27, 1.);
                square(p + QPointF(sin(i) * z * f * 2, -2 * z - f * 4 * z), size * (2 + 5 * f),
                       Color(55, 43, 61, int(200 * (1 - f))));
                square(p + QPointF(cos(i) * z * f * 4, -2 * z - z * 3 * sin(f * 3.14)), size, rgb(0xffb338));
            }
        } else if (e.kind == Quake) {
            for (int i = -24; i <= 24; i++) {
                auto b = p + QPointF((i / 48. + sin(i * .7) * .07) * radius, i * radius / 26);
                square(b, max(size, radius * .065), rgb(0x472e36));
                if (opt.fx)
                    square(b + QPointF(sin(a + i) * size * 4, -fmod(a + i + 25, 4.) * size), size * 2,
                           Color(246, 202, 143, 147));
            }
        } else if (e.kind == Deluge) {
            for (int j = 0; j < 4; j++)
                ring(radius * fmod(a * .14 + j * .25, 1.), Color(214, 255, 255, 160));
        } else {
            bool snow = e.kind == Whiteout;
            g->setPen(Qt::NoPen);
            g->setBrush(snow ? Color(224, 248, 255, 77) : Color(255, 168, 41, 57));
            g->drawEllipse(p, radius, radius);
            for (int i = 0; i < (opt.fx ? 110 : 22); i++) {
                double f = fmod(i * .618 + a * .085, 1.);
                double dx = sin(i * 4.23) * (1 - abs(f - .5) * .8);
                auto b = p + QPointF(radius * dx, radius * (snow ? 2 * f - 1 : 1 - 2 * f));
                if (snow)
                    square(b + QPointF(sin(i + a) * size * 3, 0), size, Qt::white);
                else
                    g->fillRect(QRectF(b.x(), b.y(), size * 3, size * .7), Color(255, 228, 129, 170));
            }
        }
        g->restore();
    }
    g->restore();
}
