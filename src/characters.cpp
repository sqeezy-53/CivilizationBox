#include "art.h"
// Pose 0 stands still. Poses 1..8 alternate support, passing foot and heel strike.
// Facing order is south, east, north, west.
const QImage &Art::character(const Person &a, int facing, int pose) {
    int variation = hash32(a.id) % 5;
    int key = ((((a.race * 13 + a.job) * 5 + variation) * 4 + facing) * 9 + pose);
    auto hit = frames.constFind(key);
    if (hit != frames.constEnd())
        return hit.value();
    QImage im(22, 26, QImage::Format_ARGB32_Premultiplied);
    im.fill(0);
    constexpr int outline = 0x241d2c, sun = 0xffeb9c;
    int hair = array<int, 5>{0x803e29, 0x443043, 0xde8f46, 0x583330, 0xc0ad9a}[variation];
    if (a.race == 1)
        hair = array<int, 5>{0xf4dd81, 0xd66a3d, 0x9a583a, 0xe2efca, 0x404a63}[variation];
    if (a.race == 2)
        hair = array<int, 5>{0xbf562c, 0x663124, 0xb0a89f, 0x4c3241, 0xe2a348}[variation];
    if (a.race == 3)
        hair = variation % 2 ? 0xa64138 : 0x493047;
    Color skin =
        rgb(a.race == 3   ? 0x9abc57
            : a.race == 1 ? 0xffce97
                          : array<int, 5>{0xf5a26c, 0xac6749, 0xffbd78, 0xd78255, 0xeeae7a}[variation]);
    Color shirt = rgb(array<int, 13>{0x5da855, 0xb24937, 0x586884, 0x3278ab, 0x3e9bb8, 0xb86637, 0x9c5089,
                                     0x398277, 0x8056a3, 0xe4ded3, 0x526088, 0xd64b49, 0x5a9ec5}[a.job]);
    shirt = blend(shirt, flag(a.race), .09);
    shirt =
        blend(shirt, rgb(array<int, 5>{0xf4ae50, 0x423e79, 0x95e3bd, 0x9c3556, 0x526d83}[variation]), .25);
    auto box = [&](int x, int y, int w, int h, Color c) {
        for (int j = max(y, 0); j < min(y + h, im.height()); j++) {
            auto *row = reinterpret_cast<QRgb *>(im.scanLine(j));
            for (int i = max(x, 0); i < min(x + w, im.width()); i++)
                row[i] = c.rgba();
        }
    };
    Color edge = rgb(outline), locks = rgb(hair), gold = rgb(sun);
    bool side = facing == 1 || facing == 3, back = facing == 2;
    int swing = array<int, 9>{0, -2, -1, 0, 1, 2, 1, 0, -1}[pose];
    int lift = pose == 3 || pose == 7 ? 1 : 0;
    int left = pose >= 2 && pose <= 4 ? 1 : 0, right = pose >= 6 && pose <= 8 ? 1 : 0;
    if (side) {
        box(9 - swing, 18, 3, 6 - right, edge);
        box(10 - swing, 22 - right, 3, 2, edge);
        box(9 + swing, 18, 3, 6 - left, edge);
        box(10 + swing, 22 - left, 3, 2, edge);
        box(10 + swing, 21 - left, 2, 1, rgb(0xb97747));
    } else {
        box(7, 18, 3, 6 - left, edge);
        box(12, 18, 3, 6 - right, edge);
        box(7, 21 - left, 3, 1, rgb(0xb97747));
        box(12, 21 - right, 3, 1, rgb(0xb97747));
    }
    int y = 12 - lift;
    box(6, y, 10, 9, edge);
    box(7, y, 8, 7, shirt.darker(140));
    box(7, y, 6, 6, shirt);
    box(7, y + 5, 8, 2, rgb(0x563444));
    box(10, y + 5, 2, 1, gold);
    if (!back)
        box(8, y + 1, 2, 4, shirt.lighter(138));
    for (int k : {-1, 1}) {
        if (side && k == 1)
            continue;
        int ax = side ? 8 - swing : 9 + 5 * k, ay = y + 1 + (side ? 0 : k * swing / 2);
        box(ax, ay, 4, 6, edge);
        box(ax + 1, ay, 2, 3, shirt);
        box(ax + 1, ay + 3, 2, 2, skin);
    }
    if (!back && !side) {
        if (a.job == Builder || a.job == Maker || a.job == Farmer) {
            Color apron = rgb(a.job == Maker ? 0x694036 : a.job == Builder ? 0x875338 : 0x476976);
            for (int x : {8, 13})
                box(x, y + 1, 1, 4, apron);
            box(8, y + 4, 6, 4, apron);
            box(9, y + 4, 4, 1, apron.lighter(145));
            box(10, y + 6, 3, 1, gold);
        } else if (a.job == Logger || a.job == Scout || a.job == Trader) {
            Color scarf = rgb(a.job == Trader ? 0xffba57 : a.job == Scout ? 0x8bc578 : 0xff7850);
            box(6, y + 2, 10, 1, scarf);
            box(8, y + 3, 2, 2, scarf.darker(125));
        }
    }
    if (a.job == Doctor && !back) {
        box(10, y + 1, 1, 4, rgb(0xd63732));
        box(9, y + 2, 3, 1, rgb(0xd63732));
    }
    int top = 4 - lift;
    box(6, top, 10, 10, edge);
    box(5, top + 2, 12, 6, edge);
    box(7, top + 2, 9, 7, skin.darker(118));
    box(7, top + 2, 8, 6, skin);
    box(6, top + 1, 10, 3, locks);
    box(6, top + 2, 3, 5, locks);
    box(7, top, 7, 1, locks);
    box(7, top + 1, 6, 1, locks.lighter(138));
    if (back) {
        box(6, top + 3, 10, 5, locks);
        box(7, top + 7, 8, 2, locks.darker(125));
        if (variation == 2 || a.race == 1)
            box(8, top + 7, 4, 6, locks.darker(115));
    } else {
        if (side) {
            box(6, top + 3, 5, 5, locks);
            box(9, top + 5, 2, 2, skin);
            box(14, top + 5, 1, 2, edge);
            box(16, top + 6, 1, 1, skin);
        } else {
            box(9, top + 5, 1, 2, edge);
            box(13, top + 5, 1, 2, edge);
            box(15, top + 3, 1, 2, locks);
        }
        if (a.race == 1) {
            box(3, top + 4, 4, 1, skin);
            box(5, top + 5, 3, 1, skin);
        }
        if (a.race == 2) {
            box(7, top + 7, 9, 3, locks);
            box(9, top + 8, 5, 3, locks.lighter(115));
        }
        if (a.race == 3) {
            box(9, top + 7, 1, 2, gold);
            box(14, top + 7, 1, 2, gold);
        }
        if (a.job == Scholar) {
            for (int x : {8, 12}) {
                if (side && x == 8)
                    continue;
                box(x, top + 5, 3, 2, rgb(0x56374b));
                box(x + 1, top + 5, 1, 1, rgb(0xa6e9ea));
            }
        }
    }
    if (a.job == Farmer || a.job == Fisher) {
        Color straw = rgb(a.job == Farmer ? 0xf9bd54 : 0x60b5cc);
        box(6, top - 1, 10, 4, edge);
        box(7, top - 1, 8, 3, straw);
        box(3, top + 2, 16, 2, edge);
        box(4, top + 2, 14, 1, straw);
        box(7, top + 1, 8, 1, straw.darker(170));
        box(7, top, 5, 1, gold);
    } else if (a.job == Miner || a.job == Builder || a.job == Guard) {
        Color cap = rgb(a.job == Builder ? 0xe08d33 : 0x657491);
        box(6, top - 1, 10, 4, edge);
        box(6, top, 10, 3, cap);
        box(5, top + 2, 12, 1, cap.lighter(140));
        if (a.job == Miner)
            box(side ? 14 : 10, top + 1, 3, 2, gold);
    } else if (a.job == King) {
        box(5, top + 1, 12, 2, rgb(0xe28836));
        for (int x : {6, 10, 14})
            box(x, top - 2, 2, 4, rgb(0xffcb52));
        box(10, top + 1, 2, 1, rgb(0xda4842));
    } else if (a.race == 3) {
        box(9, top - 2, 3, 5, locks);
    }
    if (a.job == Trader || a.job == Doctor || a.job == Scholar || a.job == Maker) {
        for (int k = 0; k < 6; k++)
            box(7 + k, y + k, 2, 1, rgb(0x633929));
        box(12, y + 4, 6, 5, edge);
        box(13, y + 5, 4, 3, rgb(a.job == Doctor ? 0xffefe0 : a.job == Scholar ? 0x764a8b : 0xc88142));
        box(14, y + 5, 2, 1, gold);
    }
    if (a.job == Doctor) {
        box(6, top, 10, 3, rgb(0xffebd0));
        box(10, top, 1, 3, rgb(0xcf433a));
        box(9, top + 1, 3, 1, rgb(0xcf433a));
    } else if (a.job == Trader) {
        box(6, top - 1, 9, 3, rgb(0x753564));
        box(6, top + 1, 10, 1, gold);
        box(14, top - 2, 2, 3, rgb(0x6be1cf));
    } else if (a.job == Fisher) {
        box(5, top, 2, 3, rgb(0xeb684b));
        box(4, top - 2, 1, 3, gold);
    }
    if (a.job == Logger) {
        box(6, top + 1, 10, 2, rgb(0xcf5240));
        box(4, top + 2, 3, 2, rgb(0x9c3234));
    }
    if (a.job == Child) {
        box(4, top, 4, 3, locks);
        box(14, top, 4, 3, locks);
        box(6, y, 10, 2, rgb(0xffd664));
    }
    if (facing == 3)
        im = im.flipped(Qt::Horizontal);
    return frames.insert(key, im).value();
}
