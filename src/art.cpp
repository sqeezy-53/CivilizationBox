#include "art.h"
namespace {
struct Pixel : QPainter {
    Pixel(QImage &img, int w, int h) {
        img = QImage(w, h, QImage::Format_ARGB32_Premultiplied);
        img.fill(0);
        begin(&img);
        setPen(Qt::NoPen);
    }
    void box(int x, int y, int w, int h, int c) { fillRect(x, y, w, h, rgb(c)); }
    void poly(int c, std::initializer_list<QPoint> points) {
        setBrush(rgb(c));
        drawPolygon(QPolygon(points));
    }
    void oval(int x, int y, int w, int h, int c) {
        setBrush(rgb(c));
        drawEllipse(x, y, w, h);
    }
    void dot(int x, int y, int c) { box(x, y, 1, 1, c); }
};
constexpr int ink = 0x202231, light = 0xffefb9;
void tree(QImage &im, int k, int v = 0) {
    Pixel p(im, 18, 24);
    p.setBrush(Color(11, 38, 53, 78));
    p.drawEllipse(2, 19, 16, 5);
    p.fillRect(4, 21, 11, 2, Color(10, 30, 40, 65));
    if (k == 1 || k == 8 || k == 7 || k == 9) {
        for (int i = 0; i < 4; i++) {
            int x = 3 + i * 3, y = 18 - i % 3;
            p.box(x, y, 1, 4, 0x427146);
            p.box(x + 1, y + 1, 1, 2, 0xa9d653);
            if (k > 1) {
                p.box(x - 1, y - 1, 3, 2, k == 7 ? 0xd15848 : k == 8 ? 0xffbe61 : 0xa275ed);
                p.dot(x, y - 1, light);
            }
        }
        return;
    }
    p.box(7, 12, 4, 10, 0x503635);
    p.box(8, 15, 1, 6, 0xb37644);
    if (k == 4) {
        for (int i = 0; i < 3; i++) {
            int y = 18 - i * 5, w = 8 - i * 2;
            p.poly(0x173f42, {{9, y - 10}, {9 - w, y}, {9, y + 2}, {10 + w, y}});
            p.poly(0x267054, {{9, y - 10}, {10 - w, y - 1}, {10, y}, {9 + w, y - 2}});
            p.poly(v == 1 ? 0x87bf7b : 0x66ac68, {{9, y - 10}, {11 - w, y - 2}, {8, y - 4}});
            for (int j = 0; j < w - 2; j += 3) {
                int dx = (j + v) % 2 ? j : -j;
                p.box(9 + dx, y - 3, 2, 2, 0x317959);
                p.dot(8 + dx, y - 4, v == 2 ? 0xa4ce71 : 0x80b873);
            }
        }
        return;
    }
    if (k == 5) {
        for (int i : {-1, 1}) {
            p.poly(0x16604c, {{9, 9}, {9 + 5 * i, 6}, {9 + 9 * i, 9}, {9 + 8 * i, 14}, {9 + 6 * i, 10}});
            p.poly(0x66a941, {{9, 9}, {9 + 2 * i, 4}, {9 + 6 * i, 3}, {9 + 8 * i, 6}, {9 + 5 * i, 5}});
            p.box(9 + i, 9, 2, 2, 0xe89c41);
        }
        return;
    }
    if (k == 2)
        p.translate(0, 8), p.scale(1, .65);
    p.oval(1, 7, 16, 11, 0x194840);
    p.oval(4, 3, 10, 13, 0x194840);
    for (int j = 0; j < 7; j++) {
        int x = array<int, 7>{4, 10, 8, 2, 8, 5, 4}[j], y = array<int, 7>{11, 9, 5, 7, 8, 3, 4}[j];
        x += int(hash32(j + v * 11) % 3) - 1;
        y -= v == 1 ? 2 : v == 2 ? -1 : 0;
        int leaf = array<int, 4>{0x519c45, 0x368752, 0x79a73c, 0x41996b}[v];
        p.oval(x, y, 7, 6, rgb(leaf).lighter(j > 4 ? 122 : j >= 2 ? 100 : 75).rgb());
        p.box(x + 2, y, 2, 1, rgb(leaf).lighter(144).rgb());
        p.dot(x + 5, y + 2, 0xb7d863);
        p.box(x + 1, y + 1, 3, 2, j >= 2 ? 0x88ca53 : 0x5da643);
        if (k == 6)
            p.box(x + 2, y + 2, 2, 2, 0xff7954);
    }
}
void building(QImage &im, int r, int k, int variant = 0, bool alternate = false) {
    Pixel p(im, 28, 32);
    int roof = array<int, 4>{0xc9583c, 0x218978, 0x415c85, 0x96405b}[r];
    int sun = array<int, 4>{0xff9a5c, 0x8ede7a, 0x7db0c4, 0xef8753}[r];
    int side = array<int, 4>{0xad6949, 0x826245, 0x706075, 0x804335}[r];
    int wall = array<int, 4>{0xf2bc75, 0xe3ce93, 0xb0a0a0, 0xc28950}[r];
    if (variant % 4 == 1) {
        roof = rgb(roof).darker(125).rgb();
        sun = rgb(sun).darker(115).rgb();
    }
    if (variant % 4 == 2) {
        roof = rgb(roof).lighter(122).rgb();
        wall = rgb(wall).lighter(116).rgb();
    }
    if (variant % 4 == 3) {
        roof = rgb(roof).darker(155).rgb();
        wall = rgb(wall).darker(120).rgb();
    }
    if (alternate) {
        roof = array<int, 4>{0x985938, 0x296858, 0x574b76, 0x773d42}[r];
        sun = array<int, 4>{0xeeb667, 0xc0e777, 0x9ca6c8, 0xe1935d}[r];
        wall = blend(rgb(wall), rgb(0xffdfaa), .32).rgb();
    }
    p.setBrush(Color(29, 31, 49, 89));
    p.drawEllipse(1, 25, 27, 7);
    p.fillRect(4, 27, 20, 4, Color(25, 27, 42, 72));
    if (k == House) {
        int tier = variant / 8, design = variant % 8;
        bool stone = tier == 2 || (tier == 1 && design >= 4) || r == 2;
        int left = tier == 0 ? 4 + (design & 1) : 2, right = 27 - left;
        int y = tier == 2 ? 12 : tier == 1 ? 16 : 18 + (design % 3);
        int beam = stone ? 0x656071 : 0x603429;
        int plaster = stone ? (r == 2 ? 0xa9a2a3 : 0xd9c7ab) : wall;
        int width = right - left + 1;
        p.box(left - 1, y, width + 2, 30 - y, ink);
        p.box(left, y, width, 29 - y, plaster);
        p.box(right - 4, y, 5, 29 - y, stone ? 0x998e89 : side);
        for (int row = y + 2; row < 28; row += 3) {
            if (stone) {
                for (int x = left + ((row % 2) * 2); x < right - 2; x += 5)
                    p.box(x, row, 3, 1, 0xb29f95);
            } else
                p.box(left, row, width, 1, side);
        }
        for (int x : {left, right - 1})
            p.box(x, y, 2, 29 - y, beam);
        int door = design % 3 == 0 ? left + 3 : design % 3 == 1 ? right - 7 : 11;
        p.box(door, 22, 6, 8, ink);
        p.box(door + 1, 23, 4, 6, 0x87432d);
        p.box(door + 1, 23, 1, 6, 0xc17b45);
        p.dot(door + 4, 26, 0xffd86d);
        p.box(door - 1, 29, 8, 1, 0xc4ad8e);
        auto window = [&](int x, int top) {
            p.box(x - 1, top - 1, 5, 6, beam);
            p.box(x, top, 3, 4, ink);
            p.box(x, top, 3, 3, 0xffbc62);
            p.dot(x, top, light);
            p.box(x + 1, top, 1, 3, side);
            p.box(x - 1, top + 4, 5, 1, 0x53333a);
        };
        for (int x : {left + 3, right - 5})
            if (x + 3 < door || x > door + 6)
                window(x, 23);
        if (tier == 2) {
            p.box(left - 1, 20, width + 2, 2, beam);
            for (int x : {5, 12, 19})
                window(x, 15);
            if (design & 2) {
                p.box(1, 19, 25, 1, ink);
                for (int x = 3; x < 25; x += 3)
                    p.box(x, 17, 1, 3, beam);
            }
        }
        int chimney = design & 1 ? 5 : 19;
        p.box(chimney, y - 9, 4, 9, ink);
        p.box(chimney + 1, y - 8, 2, 7, 0xb36a4a);
        p.box(chimney - 1, y - 9, 6, 2, 0xe29c66);
        int ridge = design % 4 == 0 ? 3 : design % 4 == 1 ? 9 : design % 4 == 2 ? 14 : 6;
        int high = max(1, y - (r == 2 ? 6 : 8 + int(design % 3)));
        int peak = design & 1 ? 11 : 15;
        for (int row = high; row <= y; row++) {
            int l = (peak - ridge / 2) * (y - row) / (y - high) + (left - 2) * (row - high) / (y - high);
            int rr = peak + ridge / 2 + (right + 2 - peak - ridge / 2) * (row - high) / (y - high);
            p.box(l, row, rr - l + 1, 1, ink);
            p.box(l + 1, row, rr - l - 1, 1, roof);
            p.box(l + 1, row, max(1, (rr - l) / 3), 1, sun);
            if ((row - high) % 3 == 2)
                p.box(l + 3, row, max(1, rr - l - 4), 1, rgb(roof).darker(125).rgb());
        }
        // Broken highlights on overlapping rows of tiles.
        for (int j = high + 1; j < y; ++j) {
            int l = (peak - ridge / 2) * (y - j) / (y - high) + (left - 2) * (j - high) / (y - high);
            int rr = peak + ridge / 2 + (right + 2 - peak - ridge / 2) * (j - high) / (y - high);
            if ((j - high) % 3 == 1)
                for (int x = l + 3 + j % 2; x < rr - 1; x += 4) {
                    p.dot(x, j, rgb(roof).darker(125).rgb());
                    p.box(x + 1, j, 2, 1, blend(rgb(roof), rgb(sun), .48).rgb());
                }
        }
        p.box(peak - ridge / 2, high, ridge, 1, sun);
        p.box(left - 2, y + 1, width + 4, 1, ink);
        p.box(left, y + 2, width, 1, beam);
        p.box(door + 1, 24, 4, 1, 0x5d3633);
        p.dot(door + 3, 23, light);
        p.box(door, 30, 6, 1, 0x877075);
        if (r == 0) {
            for (int x : {left, right - 2})
                for (int j = 0; j < 3; j++)
                    p.dot(x + j, y + 3 + (x == left ? 2 - j : j), beam);
        } else if (r == 1) {
            for (int j = 0; j < 5; j++) {
                p.box(left + j / 2, y + 2 + j, 2, 2, j % 2 ? 0x398555 : 0x689d38);
                if (j % 2)
                    p.dot(left + j / 2, y + 2 + j, 0xffddb1);
            }
            p.box(peak, high - 3, 1, 4, 0xffda73);
            p.box(peak - 1, high - 2, 3, 1, light);
        } else if (r == 2) {
            for (int x : {left, right - 1})
                for (int j = y + 2; j < 28; j += 3) {
                    p.box(x - 1, j, 4, 3, 0x514961);
                    p.box(x - 1, j, 3, 2, 0x9593a0);
                    p.box(x - 1, j, 2, 1, 0xcac1b9);
                }
            for (int x = left; x < right; x += 4)
                p.dot(x, y, 0xffce70);
        } else {
            for (int x : {left, right - 2}) {
                p.poly(ink, {{x - 1, y + 1}, {x + 1, y - 6}, {x + 4, y + 1}});
                p.poly(light, {{x, y}, {x + 1, y - 5}, {x + 3, y}});
            }
        }
        if (tier > 0) {
            p.box(door - 1, 21, 8, 2, ink);
            p.box(door, 21, 6, 1, sun);
            p.box(door - 1, 23, 1, 5, beam);
            p.box(door + 6, 23, 1, 5, beam);
        }
        if (alternate) {
            int x = door + 3;
            p.poly(ink, {{x - 6, y + 2}, {x, y - 6}, {x + 6, y + 2}});
            p.poly(plaster, {{x - 4, y + 1}, {x, y - 4}, {x + 4, y + 1}});
            p.box(x - 1, y - 2, 3, 3, beam);
            p.dot(x, y - 1, light);
            for (int j : {-1, 1})
                p.box(x + j * 4, y + 2, 1, 6, beam);
        } else if (design >= 4) {
            int x = design & 1 ? 17 : 9;
            p.poly(ink, {{x - 5, y + 1}, {x, y - 6}, {x + 5, y + 1}});
            p.poly(plaster, {{x - 3, y}, {x, y - 4}, {x + 3, y}});
            p.box(x - 1, y - 2, 3, 3, ink);
            p.dot(x, y - 1, light);
        }
        if (design % 2 == 0) {
            int x = door > 11 ? left : right - 5;
            p.box(x, 28, 6, 2, 0x774331);
            p.box(x, 27, 6, 1, 0x58823c);
            p.dot(x + 1, 26, 0xff9473);
            p.dot(x + 4, 26, light);
        } else {
            p.box(door - 1, 21, 8, 1, beam);
            p.box(door - 1, 20, 8, 1, sun);
        }
        return;
    }
    if (k == Farm || k == Garden) {
        p.box(1, 15, 26, 14, 0x794736);
        for (int y = 15; y < 29; y += 3)
            for (int x = 2; x < 26; x += 3) {
                p.box(x, y, 2, 2,
                      k == Farm ? (variant % 3 == 0   ? 0xd69234
                                   : variant % 3 == 1 ? 0x9aaf43
                                                      : 0xce6536)
                                : 0x459845);
                p.box(x, y - 1, 2, 1, k == Farm ? 0xffda66 : 0xff9bae);
            }
        for (int x = 0; x < 28; x += 6)
            p.box(x, 23, 2, 7, 0xae7143);
        p.box(0, 25, 27, 2, 0xffcf82);
        if (k == Farm) {
            int x = variant % 2 ? 5 : 21;
            p.box(x, 9, 1, 11, ink);
            p.box(x - 3, 13, 7, 1, ink);
            p.box(x - 1, 12, 3, 4, 0x7d4754);
            p.box(x - 1, 10, 3, 2, wall);
            p.box(x - 2, 9, 5, 1, 0xe99d37);
            p.box(x - 1, 8, 3, 1, light);
            for (int j : {1, 19})
                p.box(j, 27, 4, 1, 0x794736);
        }
        return;
    }
    if (k == Well) {
        p.box(6, 21, 16, 8, ink);
        p.box(7, 22, 14, 5, 0x99949a);
        p.box(8, 20, 12, 2, 0x489cbd);
        p.box(7, 12, 2, 10, side);
        p.box(19, 12, 2, 10, side);
        p.poly(roof, {{3, 15}, {14, 8}, {25, 15}});
        return;
    }
    if (k == Mine) {
        p.poly(ink, {{1, 29}, {2, 19}, {8, 14}, {11, 8}, {18, 10}, {26, 20}, {27, 29}});
        p.poly(0x7d7380, {{2, 28}, {5, 18}, {13, 10}, {22, 16}, {25, 28}});
        p.poly(0xb9a296, {{5, 22}, {7, 15}, {13, 10}, {17, 14}});
        p.box(8, 18, 12, 11, ink);
        p.box(6, 16, 16, 3, side);
        p.box(7, 19, 2, 10, sun);
        p.box(19, 19, 2, 10, sun);
        for (int x : {8, 19}) {
            p.box(x, 17, 1, 1, ink);
            for (int j = 0; j < 4; j++)
                p.box(x + (x == 8 ? j : -j), 22 - j, 2, 1, 0xb87b4d);
        }
        for (int j = 0; j < 4; j++) {
            p.box(10 - j, 24 + j * 2, 8 + 2 * j, 1, 0x8e5840);
            for (int x : {11 - j, 16 + j})
                p.box(x, 23 + 2 * j, 1, 2, 0xc0b8a4);
        }
        p.box(5, 18, 3, 6, ink);
        p.box(5, 20, 3, 3, 0xff983b);
        p.box(6, 20, 1, 2, light);
        p.box(21, 24, 6, 4, ink);
        p.box(22, 25, 4, 2, 0xaa7249);
        p.dot(22, 23, light);
        p.box(23, 22, 2, 2, 0x88afba);
        for (int x : {22, 25})
            p.box(x, 28, 2, 2, ink);
        for (int i = 0; i < 5; i++)
            p.box(10 + i, 14 - i / 2, 2, 1, 0xf7c75d);
        return;
    }
    if (k == Temple || k == Palace) {
        for (int x : {2, 17, 9}) {
            int y = x == 9 ? 8 : 15;
            p.box(x, y, 9, 29 - y, ink);
            p.box(x + 1, y + 1, 7, 27 - y, side);
            p.box(x + 1, y + 1, 4, 27 - y, wall);
            p.poly(roof, {{x - 1, y + 1}, {x + 4, y - 8}, {x + 10, y + 1}});
            p.poly(sun, {{x, y}, {x + 4, y - 8}, {x + 4, y}});
            p.box(x + 3, y + 3, 2, 4, ink);
            p.dot(x + 3, y + 4, light);
        }
        p.box(11, 22, 5, 7, ink);
        p.box(10, 21, 7, 1, 0xffce73);
        return;
    }
    if (k == Market) {
        p.box(3, 14, 2, 15, side);
        p.box(23, 14, 2, 15, side);
        p.box(2, 23, 24, 6, side);
        p.box(3, 25, 22, 2, wall);
        for (int x : {5, 13, 21})
            p.box(x, 24, 1, 5, ink);
        p.box(6, 8, 16, 1, ink);
        p.box(9, 7, 10, 1, wall);
        p.box(13, 3, 1, 5, side);
        p.box(14, 3, 6, 3, sun);
        p.dot(16, 4, light);
        for (int x = 2; x < 26; x += 4) {
            p.box(x, 9, 4, 9, (x / 4) % 2 ? light : roof);
            p.box(x, 17, 4, 2, (x / 4) % 2 ? wall : side);
            p.box(x + 1, 21, 3, 2, (x / 4) % 2 ? 0xfb7058 : 0xabca4a);
        }
        return;
    }
    if (k == Hospital) {
        roof = 0x9b4950;
        sun = 0xf5806d;
        wall = 0xffefcf;
    }
    if (k == Port) {
        roof = 0x376b8c;
        sun = 0x6bb2cc;
    }
    if (k == Library) {
        roof = 0x524479;
        sun = 0xb584b3;
    }
    int h = k == Library || k == School ? 16 : k == Store ? 8 : 10 + variant / 4;
    int y = 28 - h;
    p.box(3, y, 22, h + 2, ink);
    p.box(4, y, 20, h, side);
    p.box(4, y, 13, h, wall);
    p.box(4, y + 1, 20, 2, 0x68423a);
    p.box(9, 21, 5, 8, 0x472d31);
    p.box(10, 22, 2, 6, side);
    p.dot(12, 25, light);
    for (int x : {5, 15, 20}) {
        p.box(x, 20, 3, 5, ink);
        p.box(x, 21, 2, 3, 0xffc15c);
        p.dot(x, 21, light);
    }
    if (k == Workshop || k == Mill) {
        p.box(19, y - 9, 4, 9, ink);
        p.box(20, y - 8, 3, 8, 0x91634e);
        p.box(18, y - 10, 6, 2, 0xd39166);
    }
    int high = y - (r == 2 ? 6 : 9 + variant % 3);
    p.poly(ink, {{0, y + 2}, {10, high - 1}, {19, high - 1}, {28, y + 2}});
    p.poly(roof, {{1, y}, {10, high}, {18, high}, {27, y}});
    p.poly(sun, {{1, y}, {10, high}, {16, high}, {9, y}});
    for (int j = high + 2; j < y; j += 3)
        p.box(10, j, 9, 1, side);
    p.box(1, y, 26, 2, ink);
    p.box(2, y, 10, 1, sun);
    if (variant & 4) {
        p.poly(ink, {{3, y}, {9, y - 7}, {15, y}});
        p.poly(wall, {{5, y}, {9, y - 5}, {13, y}});
        p.box(8, y - 3, 3, 3, ink);
        p.dot(9, y - 2, light);
    }
    if (variant & 8) {
        for (int x : {4, 16, 23})
            p.box(x, y + 2, 1, 27 - y, ink);
        p.box(4, 26, 20, 1, side);
        p.box(15, 24, 7, 2, 0x538748);
        p.dot(17, 24, light);
        p.dot(20, 24, 0xf56b60);
    }
    if (r == 1) {
        p.box(16, high - 3, 1, 4, 0xf9c461);
        p.box(14, high - 2, 5, 1, 0xf9c461);
    }
    if (r == 3)
        for (int x : {2, 23})
            p.poly(light, {{x, y + 1}, {x + 1, y - 6}, {x + 3, y + 1}});
    if (k == Market || k == Hospital || k == Port || k == School || k == Library) {
        for (int x = 3; x < 25; x += 3)
            p.box(x, y + 1, 3, 4, x % 2 ? light : k == Hospital ? 0xe15045 : roof);
    }
    if (k == Palace || k == Temple || k == Port) {
        p.box(9, 0, 1, 10, ink);
        p.box(10, 0, 7, 3, sun);
        p.box(10, 3, 5, 1, roof);
    }
    if (k == Mill && !variant)
        for (int j = 0; j < 4; j++) {
            p.translate(10, 14);
            p.rotate(90);
            p.translate(-10, -14);
            p.box(9, 4, 2, 10, ink);
            p.box(8, 4, 2, 7, light);
        }
    if (k == Port) {
        for (int x = 1; x < 27; x += 4) {
            p.box(x, 26, 3, 4, 0xb37549);
            p.box(x, 29, 1, 3, ink);
        }
        p.box(3, 5, 5, 21, ink);
        p.box(4, 8, 3, 17, 0xf3dbb1);
        for (int y : {11, 17, 23})
            p.box(4, y, 3, 3, 0xba5045);
        p.box(2, 5, 7, 4, ink);
        p.box(3, 6, 5, 2, light);
        p.poly(roof, {{1, 5}, {5, 1}, {10, 5}});
    }
    if (k == Hospital) {
        p.box(11, 6, 3, 9, light);
        p.box(8, 9, 9, 3, light);
    }
    if (k == Workshop) {
        p.box(17, 24, 9, 5, ink);
        p.box(19, 25, 5, 3, 0xf66c33);
        p.box(20, 26, 3, 2, light);
    }
    if (k == School || k == Library) {
        p.box(6, 14, 16, 5, ink);
        for (int x = 7; x < 22; x += 3) {
            p.box(x, 15, 2, 3, 0x639ca8);
            p.dot(x, 15, light);
        }
        p.box(5, 19, 18, 1, side);
        p.box(10, 8, 7, 5, ink);
        p.box(11, 9, 5, 3, k == School ? 0xf9bd54 : 0x84e1cb);
        p.box(13, 9, 1, 3, side);
    }
    if (k == Store) {
        p.box(9, 15, 9, 5, ink);
        p.box(10, 16, 7, 3, wall);
        p.box(11, 17, 5, 1, side);
        p.box(3, 25, 4, 5, ink);
        p.box(3, 26, 4, 3, 0x9c5e38);
        p.box(3, 27, 4, 1, 0xe6b566);
        for (int x : {18, 22}) {
            p.box(x, 25, 5, 5, ink);
            p.box(x + 1, 26, 3, 3, 0xc4773c);
            for (int j = 0; j < 3; j++)
                p.dot(x + 1 + j, 26 + j, light);
        }
        p.box(6, 22, 12, 7, ink);
        p.box(7, 23, 10, 6, side);
        p.box(7, 25, 10, 1, wall);
    }
}
} // namespace
Art::Art() {
    for (int i = 0; i < 3; i++) {
        Pixel p(post[i], 12, 24);
        p.box(3, 17, 7, 3, ink);
        p.box(5, i == 2 ? 6 : 13, 3, i == 2 ? 12 : 5, ink);
        p.box(5, 14, 1, 4, 0xa46e42);
        if (i == 2) {
            p.box(2, 2, 9, 7, ink);
            p.box(4, 3, 5, 5, 0xa98450);
            p.box(4, 1, 5, 1, 0xc17b46);
        } else
            p.box(3, 12, 6, 2, i ? 0xffcd6b : 0xae4934);
    }
    // Sub-tile detail is sampled once per patch, in world coordinates.
    for (int v = 0; v < 32; v++) {
        Pixel p(meadow[v], 24, 24);
        for (int j = 0; j < 5; ++j) {
            U h = hash32(v * 91 + j);
            int x = 2 + h % 18, y = 3 + h / 32 % 18;
            p.fillRect(x - 1, y, 4, 1, Color(25, 75, 60, 48));
            p.fillRect(x, y - 1, 1, 2, Color(27, 99, 51, 86));
            p.fillRect(x + 2, y - 2, 1, 2, Color(235, 249, 114, 106));
            if (!j && v % 4 == 0) {
                p.box(x - 1, y - 2, 2, 2, v % 8 ? 0xffcc53 : 0xffac92);
                p.dot(x - 1, y - 3, light);
                p.dot(x + 3, y - 1, light);
            }
            if (j == 1 && v % 5 == 1) {
                p.box(x, y - 1, 3, 2, 0x737e6c);
                p.box(x, y - 1, 2, 1, 0xcac798);
            }
        }
    }
    for (int v = 0; v < 16; ++v) {
        Pixel p(ripples[v], 24, 24);
        for (int j = 0; j < 3; ++j) {
            U h = hash32(v * 53 + j);
            int x = h % 15, y = 2 + h / 16 % 19;
            p.fillRect(x, y, 5, 1, Color(10, 73, 109, 40));
            p.fillRect(x + 3, y - 1, 4, 1, Color(199, 255, 244, 56));
        }
    }
    for (int i = 0; i < 4; i++)
        for (int v = 0; v < 4; v++)
            tree(canopy[i][v], i + 3, v);
    {
        Pixel p(halo, 48, 48);
        QRadialGradient lightPool(24, 24, 24);
        lightPool.setColorAt(0, Color(255, 215, 112, 175));
        lightPool.setColorAt(.38, Color(255, 153, 51, 78));
        lightPool.setColorAt(1, Color(255, 151, 46, 0));
        p.fillRect(0, 0, 48, 48, lightPool);
    }
    for (int i = 1; i <= 9; i++)
        tree(plants[i], i);
    for (int r = 0; r < 4; r++) {
        for (int k = 0; k < Buildings; k++)
            building(house[r][k], r, k);
        for (int step = 0; step < 2; step++) {
            Pixel p(folk[r][step], 14, 18);
            int skin = array<int, 4>{0xf9ae73, 0xffdb9e, 0xd08b56, 0x91c05c}[r];
            int hair = array<int, 4>{0x8e452b, 0xffcd6b, 0xb95127, 0x43314a}[r];
            int cloth = array<int, 4>{0x417ecc, 0x21895e, 0x86609c, 0xb94a35}[r];
            p.box(4, 13 + step, 2, 3, ink);
            p.box(8, 14 - step, 2, 3, ink);
            p.box(3, 8, 8, 6, ink);
            p.box(4, 10, 6, 3, cloth);
            p.box(5, 10, 1, 3, light);
            p.box(2, 10 + step, 2, 3, skin);
            p.box(10, 11 - step, 2, 3, skin);
            p.box(3, 2, 8, 8, ink);
            p.box(4, 3, 6, 6, skin);
            p.box(3, 2, 8, 3, hair);
            p.box(4, 1, 6, 2, hair);
            p.box(3, 4, 2, 3, hair);
            p.dot(6, 6, ink);
            p.dot(9, 6, ink);
            if (r == 1) {
                p.box(1, 5, 3, 1, skin);
                p.box(2, 6, 2, 1, skin);
                p.box(5, 3, 6, 1, 0xfff0a2);
            }
            if (r == 2) {
                p.box(4, 8, 7, 3, hair);
                p.box(6, 9, 3, 3, 0xec7d26);
                p.box(3, 2, 8, 3, 0x647585);
                p.box(3, 4, 8, 1, light);
            }
            if (r == 3) {
                p.box(4, 7, 1, 2, light);
                p.box(9, 7, 1, 2, light);
                p.box(6, 0, 3, 4, 0xb24f36);
            }
        }
    }
    for (int k = 0; k < 11; k++)
        for (int s = 0; s < 2; s++) {
            Pixel p(animals[k][s], 18, 16);
            int c = array<int, 11>{0xffe5b6, 0xc17b42, 0xfff8e6, 0xe4cfa7, 0xf07739, 0x73788d,
                                   0x704638, 0x6091c0, 0x61d8e6, 0x6da33e, 0xd885ff}[k];
            if (k == 8) {
                p.poly(c, {{1, 4}, {5, 7}, {10, 5}, {15, 8}, {9, 11}, {5, 9}, {1, 12}});
                p.box(7, 8, 4, 1, light);
                p.box(2, 5 + s, 1, 5, c);
                p.dot(12, 7, ink);
                continue;
            }
            if (k == 7 || k == 10) {
                p.poly(c, {{1, 3 + s * 6}, {9, 7}, {16, 3 + s * 6}, {9, 11}});
                p.box(10, 6, 3, 3, c);
                p.dot(12, 6, ink);
                if (k == 7) {
                    p.box(8, 9, 5, 1, light);
                    p.box(13, 7, 2, 1, 0xf5ab46);
                    p.box(4, 4 + s * 5, 3, 1, 0x35557e);
                    continue;
                }
            }
            p.box(4 + s, 11, 2, 4 - s, ink);
            p.box(10 - s, 11, 2, 3 + s, ink);
            int shade = rgb(c).darker(145).rgb();
            p.box(6 - s, 11, 2, 3, shade);
            p.box(12 + s, 11, 2, 3, shade);
            p.oval(2, 6, 12, 7, shade);
            p.oval(2, 5, 11, 7, c);
            p.box(5, 6, 5, 1, rgb(c).lighter(116).rgb());
            if (k == 2)
                for (int x = 3; x < 11; x += 3)
                    p.oval(x, 4, 4, 4, c);
            p.box(10, 5, 6, 6, c);
            p.box(13, 9, 3, 2, blend(rgb(c), rgb(light), .65).rgb());
            p.box(12, 10, 2, 1, shade);
            p.dot(14, 7, ink);
            if (k == 0)
                p.box(1, 7 + s, 3, 3, 0xfff6dd);
            if (k == 1)
                for (int x : {4, 7, 9})
                    p.dot(x, 8 + x % 2, light);
            p.box(15, 9, 2, 1, ink);
            if (k != 9) {
                p.box(10, 4, 2, 3, c);
                p.box(13, 4, 2, 3, c);
            }
            if (k == 0 || k == 1) {
                p.box(10, 1, 2, 5, c);
                p.box(14, 0, 1, 6, c);
                if (k)
                    p.box(8, 2, 8, 1, c);
            }
            if (k == 4 || k == 5) {
                p.box(0, 5 + s, 4, 4, c);
                p.box(0, 5 + s, 2, 3, k == 4 ? light : ink);
            }
            if (k == 3)
                p.box(6, 7, 4, 3, ink);
            if (k == 9)
                p.oval(2, 5, 10, 8, 0x306849);
        }
    {
        Pixel p(peak, 26, 27);
        p.poly(0x3e4b62, {{0, 23}, {12, 1}, {25, 23}, {18, 26}, {6, 25}});
        p.poly(0x948b90, {{1, 22}, {12, 2}, {16, 19}, {12, 16}, {8, 24}});
        p.poly(0xc9ae97, {{3, 19}, {12, 2}, {9, 16}, {7, 15}});
        p.poly(0xfaf5e0, {{6, 12}, {12, 1}, {19, 13}, {14, 10}, {12, 14}, {10, 10}});
    }
    summit[0] = peak;
    summit[1] = peak.flipped(Qt::Horizontal);
    {
        Pixel p(summit[2], 26, 27);
        p.poly(0x48576a, {{0, 22}, {9, 7}, {14, 11}, {18, 6}, {26, 23}, {16, 26}, {6, 25}});
        p.poly(0x9b9792, {{1, 22}, {9, 7}, {7, 20}, {13, 15}, {10, 24}});
        p.poly(0xb7af97, {{9, 21}, {18, 6}, {15, 18}, {13, 17}});
        p.poly(0xe4e6d9, {{5, 13}, {9, 7}, {13, 13}, {9, 11}, {8, 14}});
        p.box(15, 10, 5, 2, 0xd4e1d8);
    }

    {
        Pixel p(ship, 24, 24);
        p.poly(0x593439, {{0, 16}, {24, 16}, {19, 21}, {5, 21}});
        p.box(3, 17, 18, 2, 0xe59756);
        p.box(10, 1, 2, 17, ink);
        p.poly(light, {{12, 3}, {22, 15}, {12, 15}});
        p.poly(0xffcf80, {{9, 6}, {9, 15}, {2, 15}});
        p.box(12, 1, 6, 2, 0xf25941);
    }
    {
        for (int k = 0; k < 5; k++) {
            Pixel boat(boats[k], 28, 26);
            int paint = array<int, 5>{0x7ecfc7, 0xd97550, 0x68a9da, 0xac77b6, 0xffcb70}[k];
            boat.poly(ink, {{1, 16}, {28, 15}, {23, 23}, {6, 23}});
            boat.box(6, 19, 17, 3, 0x89503c);
            boat.box(4, 17, 21, 2, paint);
            if (k != Skiff) {
                boat.box(12, 2, 2, 15, ink);
                boat.poly(light, {{14, 3}, {25, 15}, {14, 15}});
                boat.box(14, 2, 7, 2, paint);
                if (k >= Survey)
                    boat.poly(paint, {{11, 6}, {11, 15}, {3, 15}});
            }
            if (k == Settlers || k == Freighter) {
                boat.box(4, 12, 6, 5, 0xa56840);
                boat.box(4, 13, 6, 1, light);
            }
            for (int x = 7; x <= (k == Ferry ? 20 : 7); x += 4) {
                boat.box(x, 13, 3, 4, ink);
                boat.box(x, 12, 2, 2, 0xf5c880);
            }
        }
        for (int crop = 0; crop < 3; crop++)
            for (int stage = 0; stage < 4; stage++) {
                Pixel field(crops[crop][stage], 28, 32);
                field.box(1, 15, 26, 14, 0x784633);
                for (int y = 16; y < 29; y += 4)
                    for (int x = 2; x < 26; x += 4) {
                        field.box(x, y, 3, 2, 0xac6742);
                        if (stage)
                            field.box(x + 1, y + 1 - stage, 2, stage, stage == 1 ? 0xf9cd7c : 0x72aa40);
                        if (stage == 3)
                            field.box(x, y - 3, 3, 3, array<int, 3>{0xe98e46, 0xffdb64, 0xdca14a}[crop]);
                    }
                field.box(0, 26, 28, 2, 0xd19956);
                for (int x = 1; x < 28; x += 6)
                    field.box(x, 24, 2, 6, 0x84503b);
            }
        Pixel p(logo, 32, 32);
        p.poly(0xe89550, {{1, 10}, {16, 17}, {16, 31}, {1, 23}});
        p.poly(0xac5542, {{16, 17}, {31, 10}, {31, 23}, {16, 31}});
        p.poly(0x57c699, {{1, 10}, {16, 3}, {31, 10}, {16, 18}});
        p.poly(0xffe6a3, {{3, 10}, {16, 15}, {29, 10}, {16, 17}});
        p.box(15, 5, 2, 7, ink);
        p.poly(0x237459, {{10, 9}, {16, 0}, {22, 9}});
        p.poly(0xabdf67, {{10, 8}, {16, 0}, {16, 7}});
        p.box(5, 16, 3, 3, 0xffc761);
        p.box(21, 19, 3, 2, 0x713845);
    }
    {
        Pixel p(gem, 16, 16);
        p.poly(0x773ea0, {{1, 8}, {9, 0}, {15, 7}, {9, 16}});
        p.poly(0xd993ff, {{2, 8}, {9, 1}, {7, 11}});
        p.box(6, 5, 3, 3, light);
    }
    sky = landscape();
}
QImage Art::landscape() {
    QImage img;
    Pixel p(img, 720, 360);
    U seed = 95431;
    auto rnd = [&](int n) {
        seed = hash32(seed);
        return int(seed % U(n));
    };
    for (int y = 0; y < 360; y++) {
        Color c = y < 120   ? blend(rgb(0x24386c), rgb(0xd67a89), y / 120.)
                  : y < 197 ? blend(rgb(0xd67a89), rgb(0xffcd86), (y - 120) / 77.)
                            : blend(rgb(0x4087a1), rgb(0x162e55), (y - 197) / 158.);
        p.fillRect(0, y, 720, 1, c);
    }
    for (int i = 0; i < 105; i++) {
        int x = rnd(720), y = rnd(75);
        p.dot(x, y, 0xffe6c1);
        if (i % 12 == 0) {
            p.box(x - 1, y, 3, 1, light);
            p.box(x, y - 2, 1, 5, light);
        }
    }
    for (int i = 95; i > 31; i--) {
        p.setBrush(Color(255, 191, 114, 3));
        p.drawEllipse(QPoint(450, 139), i, i);
    }
    p.oval(419, 108, 62, 62, 0xffefac);
    for (int i = 0; i < 36; i++) {
        int x = rnd(720), y = 29 + rnd(137), w = 14 + rnd(50);
        for (int k = 0; k < 8; k++) {
            int dx = rnd(w), h = 1 + rnd(8);
            p.box(x + dx, y - h, w / 2, h, y < 97 ? 0x985e88 : 0xe98781);
            p.box(x + dx, y, w / 2, 1, 0xffbd91);
        }
    }
    for (int layer = 0; layer < 4; layer++) {
        double drift = 0;
        for (int x = 0; x < 720; x++) {
            drift = drift * .88 + rnd(5) - 2;
            double h = abs(sin(x * .026 + layer * 7.41)) * .4 + abs(cos(x * .049 + layer * 3.1)) * .18 + .31;
            int y =
                191 + layer * 6 - int((110. - layer * 21) * h * min(1., abs(x - 450) / 145.)) + int(drift);
            p.box(x, y, 1, 212 - y, array<int, 4>{0xb6637e, 0x89577a, 0x614d74, 0x3c426a}[layer]);
            if (layer > 1 && rnd(3) == 0)
                p.box(x, y - rnd(4), 1, 6, 0x3c426a);
        }
    }
    for (int y = 212; y < 360; y++) {
        p.fillRect(0, y, 720, 1, blend(rgb(0x63859f), rgb(0x12304d), (y - 212) / 120.));
        for (int i = 0; i < 30; i++) {
            int x = rnd(720), w = rnd(16);
            p.fillRect(x, y, w, 1, Color(155, 217, 234, rnd(85)));
        }
        p.fillRect(450 - rnd(40), y, rnd(49), 1, Color(255, 201, 133, rnd(225)));
    }
    for (int k = 0; k < 8; k++) {
        int x = 375 + rnd(85), y = 68 + rnd(43);
        p.box(x, y, 3, 1, ink);
        p.box(x + 3, y + 1, 2, 1, ink);
        p.box(x + 5, y, 3, 1, ink);
    }
    auto tower = [&](int x, int y, int w, int h) {
        p.box(x, y, w, h, 0x513852);
        p.box(x, y, w / 2, h, 0xca8066);
        p.box(x, y, 3, h, 0xffbe76);
        for (int a = y + 6; a < y + h - 2; a += 10)
            for (int b = x + 3; b < x + w - 2; b += 5) {
                p.box(b, a, 2, 5, ink);
                if (rnd(2))
                    p.box(b, a + 1, 1, 3, light);
            }
        p.box(x - 2, y - 2, w + 4, 5, 0x49324b);
        p.box(x - 2, y - 1, w + 4, 1, 0xe29268);
        p.poly(0x2a3051, {{x - 4, y - 2}, {x + w / 2, y - w * 2}, {x + w + 4, y - 2}});
        p.poly(0xa04559, {{x - 3, y - 3}, {x + w / 2, y - w * 2}, {x + w / 3, y - 3}});
        p.box(x + w / 2, y - w * 2 - 12, 1, 14, ink);
        p.box(x + w / 2 + 1, y - w * 2 - 12, 9, 4, 0xff5750);
        p.box(x + w / 2 + 9, y - w * 2 - 11, 6, 3, 0xdc4446);
    };
    tower(572, 121, 22, 93);
    tower(552, 151, 21, 69);
    tower(599, 139, 14, 68);
    tower(533, 165, 17, 60);
    tower(577, 164, 18, 50);
    tower(614, 168, 18, 53);
    for (int x = 486; x < 720; x++) {
        int y = int(268 - 62 * sin((x - 486) * .013) - .15 * (x - 486)) + rnd(6);
        int h = 41 + int(5 * sin(x * .21)) + rnd(4);
        p.box(x, y, 1, h, 0x302a49);
        p.box(x, y, 1, h - 5 - rnd(9), 0x554061);
        p.box(x, y, 1, 10 + rnd(17), 0x244858);
        p.box(x, y, 1, 9, 0x40846a);
        p.box(x, y, 1, 3, 0xe2bc61);
        if (!rnd(5))
            p.drawImage(QRect(x - 9, y - 20, 18, 24), plants[4]);
        if (!rnd(12))
            p.drawImage(QRect(x - 13, y - 25, 27, 31), house[0][House]);
    }
    p.drawImage(QRect(385, 221, 33, 33), ship);
    p.drawImage(QRect(449, 212, 15, 15), ship);
    for (int i = 0; i < 72; i++) {
        int x = 260 + rnd(470);
        int y = 340 + int(29 * sin(x * .016)) + rnd(32);
        if (x > 600)
            y -= int((x - 600) * .53);
        int s = 22 + rnd(46);
        p.drawImage(QRect(x - s / 2, y - s, s, s * 4 / 3), plants[i % 2 ? 4 : 3]);
    }
    for (int x = 0; x < 720; x++) {
        int y = 351 + int(8 * sin(x * .038)) - max(0, x - 570) / 3 - rnd(6);
        p.box(x, y, 1, 370 - y, 0x10283a);
        if (!rnd(5))
            p.dot(x, y - 1, 0xffb873);
    }
    p.end();
    return img;
}
Color Art::color(const World &w, int p, int layer) {
    const Tile &t = w.map[p];
    int g = t.g;
    static constexpr int palette[]{0x18517b, 0x258fa4, 0x52bad1, 0x389bc1, 0xf2d387, 0x88ba60, 0x53985b,
                                   0x959c57, 0x948b82, 0xdfae61, 0xb7b951, 0x549672, 0x9db496, 0xd1e4dc,
                                   0x258553, 0x643e50, 0x6bbfa4, 0x927acb, 0xc96bad};
    Color c = rgb(palette[g]);
    if (layer >= 4 && layer <= 6) {
        int v = layer == 4 ? w.temp(p) : layer == 5 ? t.m : t.f;
        return blend(rgb(0x253961), rgb(layer == 4 ? 0xff763e : layer == 5 ? 0x38d8ed : 0xb8e854), v * .01);
    }
    if (layer == 7)
        return t.qty ? rgb(t.ore == Gold   ? 0xffcb43
                           : t.ore == Iron ? 0xf08e78
                                           : 0xc2ecfa)
                     : rgb(t.water() ? 0x15344a : 0x35474f);
    if (layer == 3)
        return c;
    if (t.road == 1 || t.road == 2)
        return rgb(t.road == 2 ? 0x765049 : 0xd5ad73);
    if (g <= Sea) {
        c = t.h < 41 ? blend(rgb(0x12375f), rgb(0x206b91), t.h / 41.)
                     : blend(rgb(0x237fa1), rgb(0x61d4bd), (t.h - 41) / 9.);
        for (int d : {1, -1, w.n, -w.n})
            if (p + d >= 0 && p + d < w.n * w.n && !w.map[p + d].water()) {
                c = rgb(0x79dabe);
                break;
            }
    }
    if (g == Ocean) {
        int margin = min({p % w.n, p / w.n, w.n - 1 - p % w.n, w.n - 1 - p / w.n});
        c = blend(rgb(0x12375f), c, margin / 13.);
    }
    if (t.plant >= 3 && t.plant <= 6)
        c = blend(c, rgb(0x1d6e47), .27);
    int delta = int(hash32(p) % 11) - 5 + (t.water() ? 0 : (int(t.h) - 60) / 3);
    return Color(clamp(c.red() + delta, 0, 255), clamp(c.green() + delta, 0, 255),
                 clamp(c.blue() + delta, 0, 255));
}
QImage Art::terrain(const World &w, int layer) {
    QImage im(w.n, w.n, QImage::Format_RGB32);
    auto ptr = reinterpret_cast<QRgb *>(im.bits());
    for (int p = 0; p < w.n * w.n; p++)
        ptr[p] = color(w, p, layer).rgb();
    return im;
}
const QImage &Art::facade(int race, int kind, int seed, int level) {
    int v = (hash32(seed) % 8) + (level >= 3 ? 16 : level > 1 ? 8 : 0);
    if (kind == House && (hash32(seed) & 8)) {
        auto &c = cottages[race][v];
        if (c.isNull())
            building(c, race, kind, v, true);
        return c;
    }
    auto &result = variants[race][kind][v];
    if (result.isNull())
        building(result, race, kind, kind == Mill && !v ? 1 : v);
    return result;
}

const QImage &Art::deposit(const Tile &tile, int pos) {
    // Absolute stock bands also work for deposits created by an event.
    int ore = tile.ore, band = tile.qty <= 12 ? 0 : tile.qty <= 50 ? 1 : 2, v = hash32(pos) % 3;
    auto &im = outcrops[ore][band][v];
    if (!im.isNull())
        return im;
    Pixel p(im, 24, 22);
    p.setBrush(Color(24, 28, 42, 87));
    p.drawEllipse(1, 15, 22, 6);
    int vein = ore == Gems   ? 0x5de9dd
               : ore == Gold ? 0xffbe28
               : ore == Iron ? 0x85a9cc
               : ore == Clay ? 0xf28a51
                             : 0xc2bdb2;
    int rock = ore == Clay ? 0x975033 : ore == Iron ? 0x484560 : 0x696374;
    for (int j = 0; j <= band + 1; j++) {
        int x = array<int, 4>{6 + v, 16 - v, 12, 6 + v * 2}[j], y = array<int, 4>{17, 18, 15, 13}[j];
        int h = ore == Clay ? 4 + j : 5 + j * 2;
        p.poly(ink,
               {{x - 5, y}, {x - 4, y - h + 2}, {x, y - h - 1}, {x + 4, y - h + 1}, {x + 6, y}, {x, y + 2}});
        p.poly(rock, {{x - 4, y}, {x - 3, y - h + 2}, {x, y - h}, {x + 3, y - h + 2}, {x + 4, y}});
        p.poly(rgb(rock).lighter(143).rgb(),
               {{x - 4, y - 1}, {x - 3, y - h + 2}, {x, y - h}, {x + 2, y - h + 2}});
        if (ore == Gems) {
            p.poly(0x144e66, {{x - 2, y}, {x - 3, y - h}, {x, y - h - 4}, {x + 3, y - h}, {x + 2, y}});
            p.box(x - 2, y - h, 3, h - 1, vein);
            p.box(x + 1, y - h, 1, h - 1, 0x249bba);
            p.box(x - 1, y - h - 1, 1, h / 2 + 1, 0xdfffff);
        } else if (ore == Clay) {
            p.box(x - 3, y - 2, 7, 2, vein);
            p.box(x - 2, y - 4, 5, 1, 0xffc28a);
        } else if (ore == Stone) {
            p.box(x - 2, y - h + 2, 3, 1, vein);
            p.box(x + 1, y - 2, 3, 1, 0x878492);
        } else {
            for (int i = 0; i < 4; i++)
                p.box(x - 3 + i * 2, y - 2 - i + (i == 2), 2, 2, vein);
            p.dot(x - 1, y - 3, light);
            p.dot(x + 2, y - 4, 0xffffff);
            if (ore == Iron)
                p.box(x - 2, y - 1, 3, 1, 0xbb6841);
        }
    }
    return im;
}
