// The office is painted once at each change of light or occupancy.
// RGB565 scenery uses the same two-pixel grid as the plane and the props.
#include "office.h"

static uint16_t *art;
static unsigned seed;
static int rnd(int n) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 12) % n;
}
static uint16_t rgb(unsigned c) { return ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 31); }
static void box(int x, int y, int w, int h, unsigned color) {
    uint16_t c = rgb(color);
    int x1 = x + w, y1 = y + h;
    if (x1 > ROOM_W) x1 = ROOM_W;
    if (y1 > ROOM_H) y1 = ROOM_H;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (int j = y; j < y1; j++)
        for (int i = x; i < x1; i++) art[j * ROOM_W + i] = c;
}
static void dot(int x, int y, unsigned c) { box(x, y, 1, 1, c); }
static unsigned mix(unsigned a, unsigned b, int step, int n) {
    unsigned r = 0;
    for (int k = 0; k <= 16; k += 8) r |= (((a >> k & 255) * (n - step) + (b >> k & 255) * step) / n) << k;
    return r;
}
static void band(int y, int height, unsigned a, unsigned b) {
    for (int i = 0; i < height; i += 3) box(0, y + i, 400, 3, mix(a, b, i, height));
}
static void disc(int x, int y, int radius, unsigned c) {
    for (int j = -radius; j <= radius; j++) {
        int i = radius;
        while (i * i + j * j > radius * radius) i--;
        box(x - i, y + j, 2 * i + 1, 1, c);
    }
}
static void star(int x, int y, unsigned c) {
    box(x - 1, y, 3, 1, c);
    box(x, y - 2, 1, 5, c);
    dot(x, y, 0xfffbe4);
}
static const unsigned ink = 0x15142c, edge = 0x41243c, wood = 0x9c4e3a;
static void skyline(int light) {
    // Morning, evening, moonlight.
    const unsigned sky[][6] = {{0x348bbd, 0x75d7df, 0xffe8b0, 0x78a6bd, 0x477496, 0x2c496a},
                               {0x3b357b, 0xc56998, 0xffbb76, 0x995079, 0x5b4279, 0x323360},
                               {0x101137, 0x242b66, 0x795297, 0x453f79, 0x2b305e, 0x1b2046}};
    const unsigned *s = sky[light];
    band(0, 55, s[0], s[1]);
    band(55, 48, s[1], s[2]);
    for (int i = 0; i < 138; i++) {
        int x = rnd(400), y = 9 + rnd(75);
        if (light && i % 13 == 0)
            star(x, y, 0xffe8bb);
        else if (light)
            dot(x, y, i % 3 ? 0xacbafa : 0xfff3c3);
    }
    // Bright, stepped cloud banks with sunlit edges.
    for (int i = 0; i < 13; i++) {
        int x = rnd(425) - 26, y = 24 + rnd(57);
        unsigned c = light == 2 ? 0x423970 : light ? 0xf68c92 : 0xe1f7e7;
        for (int j = 0; j < 6; j++) {
            int h = 2 + rnd(7), w = 5 + rnd(18);
            box(x + 6 * j, y - h, w, h, c);
            box(x + 6 * j, y - 1, w, 1, light == 2 ? 0x6b5086 : 0xffdda7);
        }
        box(x - 9, y + 3, 19, 1, c);
        box(x + 31, y + 6, 9, 1, c);
    }
    int sun = light == 2 ? 13 : 18, cy = light == 1 ? 72 : 42;
    disc(306, cy, sun + 3, light == 2 ? 0x645f9f : 0xffbd77);
    disc(306, cy, sun, 0xffefb1);
    if (light == 2) {
        disc(311, cy - 4, 11, 0x292e68);
        star(318, cy - 10, 0xffeab0);
    } else {
        box(282, cy + 9, 24, 2, 0xffcd85);
        box(314, cy + 4, 18, 1, 0xffd996);
    }
    // Distant mountains and three parallax layers of roofs.
    for (int x = 0; x < 400; x++) {
        int r = x % 87, peak = (r > 43 ? 87 - r : r) / 2 + rnd(3);
        box(x, 97 - peak, 1, 23 + peak, s[3]);
    }
    for (int layer = 0; layer < 3; layer++) {
        int baseline = 109 + layer * 14;
        for (int x = -8; x < 400;) {
            int w = 7 + rnd(13), y = baseline - 9 - rnd(24);
            unsigned wall = s[3 + layer];
            box(x, y, w, baseline - y, wall);
            box(x, y, w, 1, mix(wall, s[2], 1, 3));
            box(x + w - 3, y + 1, 3, baseline - y, mix(wall, ink, 1, 5));
            if (rnd(3)) box(x + 2, y - 3, w / 2, 3, wall);
            if (!rnd(4)) {
                box(x + w / 2, y - 11, 1, 11, wall);
                dot(x + w / 2, y - 11, 0xff9577);
            }
            for (int j = y + 3; j < baseline - 1; j += 4)
                for (int k = x + 2; k < x + w - 3; k += 4)
                    if (!rnd(3)) box(k, j, 2, 2, light && rnd(2) ? 0xffcb83 : mix(wall, 0x8ae6fb, 1, 2));
            x += w + rnd(3);
        }
    }
    // Two landmark spires, beacon at the top of each.
    for (int i = 0; i < 2; i++) {
        int x = i ? 250 : 96, y = i ? 67 : 58;
        box(x, y - 11, 1, 16, s[4]);
        box(x - 1, y - 11, 3, 2, 0xff7168);
        box(x - 3, y, 7, 14, s[4]);
        box(x - 6, y + 5, 13, 47, s[4]);
        box(x - 7, y + 5, 15, 1, 0xffb19c);
        for (int k = 0; k < 8; k++) box(x - 4, y + 8 + 4 * k, 9, 1, k % 3 ? 0x78b4da : 0xffc588);
    }
}
static void vine(int x, int y, int len) {
    for (int k = 0; k < len; k++) {
        x += rnd(3) - 1;
        box(x, y, 1, 5, 0x28505a);
        int z = x - (k % 2 ? 4 : 0);
        box(z, y, 5, 3, 0x176061);
        box(z + 1, y + 3, 3, 2, 0x165058);
        box(z, y, 4, 1, k % 3 ? 0x5dbe79 : 0xb6d76e);
        box(z + 1, y + 1, 2, 2, 0x38916a);
        y += 4;
    }
}
static void lamp(int x, int y) {
    box(x - 1, 0, 2, y, ink);
    box(x - 3, y - 3, 6, 6, 0xb16942);
    disc(x, y + 7, 6, 0xffb74b);
    disc(x, y + 7, 4, 0xfff4a5);
    for (int i = 0; i < 8; i++) {
        box(x - i - 4, y + i, 8 + 2 * i, 1, ink);
        box(x - i - 2, y + i, 5 + i, 1, 0x6b3843);
        dot(x - i, y + i, 0xc57347);
    }
    box(x - 12, y + 7, 24, 2, 0xf8974b);
    box(x - 10, y + 9, 20, 1, 0xffea8c);
    dot(x - 9, y + 14, 0xffce70);
    dot(x + 7, y + 17, 0xffce70);
}
static void window(void) {
    box(0, 0, 400, 8, ink);
    box(0, 6, 400, 1, 0x995041);
    box(0, 132, 400, 26, 0x211c38);
    box(0, 130, 400, 4, ink);
    box(0, 132, 400, 1, 0x97504b);
    for (int i = 0; i < 4; i++) {
        int x = 2 + 132 * i;
        box(x - 4, 0, 9, 133, ink);
        box(x - 2, 7, 4, 123, edge);
        box(x + 1, 7, 1, 123, 0x744051);
    }
    // Suspended enamel clock and two strands of warm fairy lights.
    for (int i = 0; i < 2; i++) {
        int start = i ? 238 : 0;
        for (int k = 0; k < 162; k++) {
            int y = 5 + k * (162 - k) / 434;
            box(start + k, y, 1, 2, ink);
            if (k % 18 == 10) {
                box(start + k - 1, y + 1, 3, 3, 0x763c46);
                box(start + k - 2, y + 4, 5, 3, 0xff9c54);
                box(start + k - 1, y + 3, 3, 5, 0xffdf81);
                dot(start + k, y + 5, 0xfffee1);
            }
        }
    }
    box(175, 0, 2, 13, ink);
    box(222, 0, 2, 13, ink);
    box(162, 10, 76, 31, ink);
    box(164, 8, 72, 35, ink);
    box(164, 11, 72, 28, 0xc67847);
    box(166, 10, 68, 31, 0xf7ac68);
    box(166, 12, 68, 27, 0x241b36);
    box(168, 11, 64, 29, 0x241b36);
    dot(164, 24, 0xffffab);
    dot(235, 24, 0xffffab);
    lamp(29, 35);
    lamp(370, 35);
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 5; j++) vine(i ? 396 - 4 * j : 3 + 4 * j, 0, 16 - 3 * j + rnd(3));
        vine(i ? 265 : 134, 0, 11);
        vine(i ? 260 : 139, 0, 6);
    }
}
static void books(int x, int y, int count) {
    const unsigned colors[] = {0xb84948, 0x437fa3, 0xf6a654, 0x477b68, 0x925079};
    for (int i = 0; i < count; i++) {
        int xx = x + rnd(5), w = 14 + rnd(7);
        y -= 5;
        box(xx, y, w, 5, ink);
        box(xx, y, w, 4, colors[i % 5]);
        box(xx + 3, y + 1, w - 4, 2, 0xffdc9a);
        box(xx + 1, y, 1, 4, 0xffb368);
    }
}
static void plant(int x, int y) {
    for (int i = 0; i < 13; i++) {
        int dx = rnd(25) - 12, h = 8 + rnd(18);
        for (int k = 0; k < h; k++) {
            int xx = x + k * dx / h;
            int r = k < h / 2 ? 1 : k < h - 2 ? 3 : 2;
            box(xx - r, y - 9 - k, 2 * r, 1, i % 2 ? 0x237667 : 0x24475b);
            box(xx - r, y - 9 - k, r, 1, k < h - 3 ? 0x49a569 : 0xafd46c);
        }
    }
    box(x - 8, y - 11, 16, 11, ink);
    box(x - 7, y - 9, 14, 8, 0xae5345);
    box(x - 6, y - 9, 7, 7, 0xe9834c);
    box(x - 9, y - 12, 18, 3, 0xffad62);
}
static void monitor(int x, int y) {
    box(x - 2, y - 11, 4, 11, ink);
    box(x - 7, y - 2, 14, 2, 0x597089);
    box(x - 14, y - 29, 28, 22, ink);
    box(x - 13, y - 28, 26, 19, 0x435373);
    box(x - 12, y - 27, 24, 17, 0x122039);
    dot(x + 10, y - 9, 0x43ffcf);
    for (int j = 0; j < 5; j++) {
        int a = x - 10 + (j % 3) * 2;
        box(a, y - 25 + j * 3, 3, 1, 0xe78594);
        box(a + 4, y - 25 + j * 3, 4 + rnd(7), 1, j % 2 ? 0x86daeb : 0x63f5c1);
    }
}
static void desk(int absent) {
    // One worn oak workbench. Inset brass nameplates sit below the action.
    box(0, 151, 400, 89, ink);
    band(152, 23, 0x964033, 0xdb8550);
    for (int j = 0; j < 130; j++) box(rnd(400), 153 + rnd(20), 2 + rnd(16), 1, j % 2 ? 0x9e4939 : 0xe89756);
    box(0, 174, 400, 2, 0xffb76c);
    box(0, 176, 400, 3, wood);
    box(0, 179, 400, 2, edge);
    band(182, 38, 0x602e3a, 0x341e33);
    for (int i = 0; i < 3; i++) {
        int x = DESK_X(i);
        box(x - 43, 164, 86, 3, wood);
        box(x - 36, 167, 72, 2, 0x7a3935);
        box(x - 63, 182, 126, 36, ink);
        box(x - 62, 183, 124, 34, 0x9d5245);
        box(x - 60, 184, 120, 32, 0x201c35);
        for (int side = -1; side <= 1; side += 2) {
            box(x + side * 55 - 1, 199, 3, 3, 0x9b5e48);
            box(x + side * 55 - 1, 199, 2, 1, 0xffb572);
        }
        if (absent & (1 << i)) {
            books(x - 23, 165, 5);
            plant(x + 13, 165);
        }
    }
    box(0, 220, 400, 20, 0x151329);
    box(0, 220, 400, 1, 0x884740);
    plant(10, 154);
    books(1, 166, 3);
    monitor(140, 154);
    monitor(260, 154);
    plant(390, 158);
    books(370, 166, 2);
    // Coffee cup, pencil jar and a small ringed planet on a stand.
    box(113, 156, 12, 12, ink);
    box(114, 157, 10, 10, 0xe56949);
    box(114, 157, 3, 9, 0xff9a56);
    box(114, 157, 10, 2, 0xffe9a9);
    box(124, 159, 4, 6, 0xffbd6a);
    box(124, 160, 3, 3, wood);
    box(276, 150, 2, 14, 0xffb657);
    box(279, 146, 2, 16, 0x51bfad);
    box(282, 149, 2, 14, 0xf37374);
    box(274, 156, 11, 12, ink);
    box(275, 157, 9, 10, 0x54789b);
    box(275, 157, 9, 2, 0x96dfdc);
    box(377, 130, 2, 26, ink);
    disc(378, 137, 7, 0x854f9f);
    disc(376, 135, 5, 0xe696bc);
    for (int i = -11; i <= 11; i++) box(378 + i, 137 - i / 3, 1, 2, 0xffc677);
}
void room_paint(uint16_t *pixels, int lighting, int absent) {
    art = pixels;
    seed = 42;
    // Clear gaps between buildings, including on the first PSRAM allocation.
    box(0, 0, ROOM_W, ROOM_H, ink);
    skyline(lighting);
    window();
    desk(absent);
}
