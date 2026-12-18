#pragma once
#include "world.h"
#include <QtGui>
using Color = QColor;
inline Color rgb(int c) {
    return Color::fromRgb(c);
}
inline Color blend(Color a, Color b, double x) {
    x = clamp(x, 0., 1.);
    return Color(int(std::lerp(a.red(), b.red(), x)), int(std::lerp(a.green(), b.green(), x)),
                 int(std::lerp(a.blue(), b.blue(), x)));
}
inline Color flag(int i) {
    return rgb(array<int, 12>{0xff8a59, 0x52edbb, 0x79c6ff, 0xd4a0ff, 0xf6d665, 0xff85b0, 0x76ecff, 0xbbe87a,
                              0xffafa3, 0x988afa, 0x68d694, 0xf9b358}[i % 12]);
}
struct Art {
    QImage summit[3], meadow[32], ripples[16], canopy[4][4], halo, plants[10], folk[4][2], animals[11][2],
        left[11][2], house[4][Buildings], peak, ship, logo, sky, gem;
    QHash<int, QImage> frames;
    QImage post[3], boats[5], crops[3][4];
    QImage outcrops[Resources][3][3], cottages[4][24];
    const QImage &deposit(const Tile &tile, int pos);
    QImage variants[4][Buildings][24];
    const QImage &facade(int race, int kind, int seed, int level);
    const QImage &character(const Person &citizen, int facing, int pose);
    Art();
    QImage landscape();
    static Color color(const World &w, int p, int layer = 0);
    static QImage terrain(const World &w, int layer = 0);
};
