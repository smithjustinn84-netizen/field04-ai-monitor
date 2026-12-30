#include "decor.h"
#include "office_cat.h"

enum {
    BLACK = 0x14132c,
    PEARL = 0xfff6db,
    GOLD = 0xffcb54,
    HONEY = 0xcb653e,
    STEEL = 0x424668,
    SILVER = 0x9198ba,
    MINT = 0x55f4bd,
    CORAL = 0xff6e6b,
    SKY = 0x75dfff
};
const char *const furnishings[] = {"Auto", "Classic", "Reading lamp", "Arcade", "Bookshelf", "Orrery", "Royal desk"};
const char *const growth[] = {"Kitten", "Scout", "Office cat", "Chief mouser"};
int cat_level(int turns) {
    return (turns >= 5) + (turns >= 25) + (turns >= 100);
}

// A rack of three machines. A running light travels down the bays. Only a
// confirmed successful workflow gets all three green lights.
void draw_server(pixel_box b, int x, int y, int status, unsigned tick) {
    unsigned c = status == GH_PASS      ? MINT
                 : status == GH_FAIL    ? (tick % 10 < 6 ? CORAL : 0xb23e48)
                 : status == GH_RUNNING ? GOLD
                                        : SILVER;
    b(x + 3, y + 1, 23, 26, BLACK);
    b(x + 5, y, 19, 29, BLACK);
    b(x + 4, y + 3, 21, 22, 0x353755);
    b(x + 5, y + 1, 19, 2, 0xb5c6d5);
    b(x + 4, y + 4, 1, 20, SILVER);
    b(x + 23, y + 3, 2, 22, 0x21233e);
    for (int i = 0; i < 3; i++) {
        int top = y + 4 + i * 7;
        b(x + 6, top, 16, 6, BLACK);
        b(x + 7, top + 1, 14, 1, STEEL);
        for (int j = 0; j < 4; j++) b(x + 8 + 2 * j, top + 3, 1, 2, 0x566284);
        b(x + 17, top + 2, 3, 3, status == GH_RUNNING && tick / 2 % 3 != (unsigned)i ? STEEL : c);
        b(x + 18, top + 2, 1, 1, PEARL);
    }
    b(x + 6, y + 25, 16, 1, c);
    b(x + 7, y + 28, 14, 1, 0x252344);
    if (status == GH_FAIL && tick % 10 < 6) {
        b(x + 26, y + 1, 2, 5, CORAL);
        b(x + 26, y + 7, 2, 2, PEARL);
    }
}

void draw_furniture(pixel_box b, int x, int y, int style, int owner, unsigned tick) {
    static const unsigned colors[3] = {0xff9966, 0x50eacb, 0xb69dff};
    unsigned c = colors[owner];
    // All objects fit a 28 x 28 pixel cabinet.
    b(x + 2, y + 25, 24, 3, BLACK);
    b(x + 3, y + 25, 22, 1, 0xffcc85);
    b(x + 4, y + 26, 21, 1, HONEY);
    switch (style) {
    case 2: // articulated lamp with a pool of light on an open book
        b(x + 18, y + 21, 8, 4, BLACK);
        b(x + 19, y + 22, 6, 2, c);
        b(x + 20, y + 9, 4, 13, BLACK);
        b(x + 21, y + 10, 1, 11, SILVER);
        b(x + 12, y + 6, 10, 4, BLACK);
        b(x + 13, y + 7, 9, 1, PEARL);
        b(x + 7, y + 4, 8, 4, BLACK);
        b(x + 5, y + 7, 12, 4, BLACK);
        b(x + 3, y + 10, 16, 4, BLACK);
        b(x + 8, y + 5, 6, 3, c);
        b(x + 6, y + 8, 10, 3, c);
        b(x + 4, y + 11, 14, 2, c);
        b(x + 7, y + 13, 8, 2, GOLD);
        b(x + 9, y + 13, 4, 3, PEARL);
        b(x + 4, y + 16, 1, 3, GOLD);
        b(x + 16, y + 16, 1, 3, GOLD);
        b(x + 2, y + 21, 15, 4, BLACK);
        b(x + 3, y + 21, 6, 2, PEARL);
        b(x + 10, y + 21, 6, 2, PEARL);
        break;
    case 3: // miniature arcade
        b(x + 4, y + 1, 20, 24, BLACK);
        b(x + 5, y + 2, 18, 4, c);
        b(x + 7, y + 3, 6, 1, PEARL);
        b(x + 15, y + 3, 5, 1, PEARL);
        b(x + 6, y + 7, 16, 10, 0x302f58);
        for (int i = 0; i < 3; i++) {
            int u = x + 7 + 5 * i + (tick / 3 % 2);
            b(u, y + 9, 3, 2, i == 1 ? CORAL : GOLD);
            b(u + 1, y + 8, 1, 1, PEARL);
        }
        b(x + 7 + tick / 2 % 11, y + 14, 4, 1, MINT);
        b(x + 3, y + 18, 22, 7, BLACK);
        b(x + 4, y + 19, 20, 3, c);
        b(x + 7, y + 16, 2, 5, BLACK);
        b(x + 6, y + 15, 4, 3, CORAL);
        b(x + 17, y + 19, 2, 1, PEARL);
        b(x + 20, y + 19, 2, 1, GOLD);
        break;
    case 4: // two rows of books with gilded spines
        b(x + 1, y + 2, 26, 23, BLACK);
        for (int j = 0; j < 2; j++) {
            b(x + 2, y + 12 + j * 11, 24, 2, HONEY);
            b(x + 2, y + 12 + j * 11, 24, 1, GOLD);
            for (int i = 0; i < 5; i++) {
                int h = 5 + (i * 3 + j * 2) % 5, u = x + 4 + i * 4, v = y + 12 + j * 11 - h;
                b(u, v, 3, h, (i + j) % 3 == 0 ? c : (i + j) % 3 == 1 ? CORAL : SKY);
                b(u, v + 1, 3, 1, PEARL);
            }
        }
        b(x + 2, y + 2, 24, 1, c);
        break;
    case 5: { // brass model of the solar system
        static const int dx[16] = {11, 10, 8, 4, 0, -4, -8, -10, -11, -10, -8, -4, 0, 4, 8, 10};
        b(x + 12, y + 14, 4, 10, BLACK);
        b(x + 13, y + 15, 2, 8, GOLD);
        b(x + 7, y + 22, 14, 3, BLACK);
        b(x + 9, y + 23, 10, 2, HONEY);
        for (int i = 0; i < 16; i++) b(x + 13 + dx[i], y + 11 + dx[(i + 4) % 16] / 2, 2, 1, GOLD);
        b(x + 9, y + 7, 10, 9, BLACK);
        b(x + 10, y + 8, 8, 7, GOLD);
        b(x + 12, y + 7, 4, 9, GOLD);
        b(x + 11, y + 9, 3, 2, PEARL);
        int i = tick / 2 % 16, u = x + 12 + dx[i], v = y + 10 + dx[(i + 4) % 16] / 2;
        b(u - 1, v - 1, 6, 6, BLACK);
        b(u, v, 4, 4, c);
        b(u, v, 2, 1, PEARL);
        break;
    }
    case 6: // gilded high-back chair
        b(x + 4, y + 8, 20, 17, BLACK);
        b(x + 5, y + 9, 18, 15, GOLD);
        b(x + 7, y + 11, 14, 13, 0x982957);
        for (int i = 0; i < 3; i++) {
            b(x + 4 + 8 * i, y + 3 - (i == 1) * 2, 4, 7, BLACK);
            b(x + 5 + 8 * i, y + 4 - (i == 1) * 2, 2, 6, GOLD);
            b(x + 5 + 8 * i, y + 14, 2, 2, PEARL);
        }
        b(x + 2, y + 19, 24, 5, BLACK);
        b(x + 3, y + 20, 22, 2, c);
        b(x + 12, y + 6, 4, 4, c);
        break;
    default:
        b(x + 6, y + 21, 16, 4, BLACK);
        b(x + 7, y + 22, 14, 2, c);
        b(x + 9, y + 14, 10, 7, BLACK);
        b(x + 10, y + 15, 8, 5, STEEL);
        b(x + 11, y + 16, 5, 1, PEARL);
    }
}

void draw_cat(pixel_box b, int x, int floor, int age, unsigned tick, bool flip, bool walking) {
    int pose = walking ? (int)(tick / 2 % 2) : (int)(tick / 10 % 2);
    kitten(pose, !walking && tick % 89 > 72, tick % 31 < 2, (int)(tick / 4 % 3) - 1);
    int width = 24 + age * 5, height = 18 + age * 4;
    int top = floor - height - (walking && pose);
    for (int j = 0; j < height; j++) {
        for (int i = 0; i < width; i++) {
            int n = coat[j * 24 / height][i * 32 / width];
            if (n) b(x + (flip ? width - 1 - i : i) - width / 2, top + j, 1, 1, fur[n - 1]);
        }
    }
    if (walking) {
        static const int stride[8] = {3, 1, -1, -3, -3, -1, 1, 3};
        for (int i = 0; i < 2; i++) {
            int phase = (tick + 4 * i) % 8, offset = flip ? stride[phase] : -stride[phase];
            b(x - 8 + i * 11 + offset, floor - 1 - (phase >= 4) * 2, 5, 2, PEARL);
        }
    }
    if (age > 0) {
        int u = x + (flip ? 1 : -1) * width / 6;
        b(u - 4, floor - 4, 9, 2, age == 1 ? CORAL : age == 2 ? SKY : GOLD);
        b(u, floor - 3, 2, 2, PEARL);
    }
}

void draw_paper(pixel_box b, int x, int y, unsigned tick) {
    int t = (tick / 3) % 12;
    b(x + 6, y + 1, 16, 13, BLACK);
    b(x + 7, y + 2, 14, 9, PEARL);
    b(x + 2, y + 8, 24, 14, BLACK);
    b(x + 3, y + 9, 22, 10, STEEL);
    b(x + 5, y + 10, 18, 1, SILVER);
    b(x + 20, y + 12, 3, 2, t % 2 ? MINT : GOLD);
    b(x + 5, y + 15, 18, 4, BLACK);
    b(x + 6, y + 17, 16, 4 + t / 2, PEARL);
    b(x + 8, y + 18, 9, 1, HONEY);
    for (int i = 0; i < t / 4 + 1; i++) b(x + 8, y + 20 + 2 * i, 12, 1, STEEL);
}
