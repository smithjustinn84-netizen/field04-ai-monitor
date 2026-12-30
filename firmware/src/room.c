// The office is painted once at each change of light or occupancy.
// RGB565 scenery uses the same two-pixel grid as the plane and the props.
#include "stage.h"
#include "rewards.h"
#include <string.h>

static uint16_t *art;
static sky_mask_t *cutouts;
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
    for (int j = y; j < y1; j++) {
        for (int i = x; i < x1; i++) art[j * ROOM_W + i] = c;
        if (cutouts && j < SKY_H)
            for (int i = x; i < x1; i++) (*cutouts)[j][i >> 4] &= ~(1u << (i & 15));
    }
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
static void skyline(int light, sky_mask_t *mask) {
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
    // Four banks drift in the nearer layer. Keep the same random sequence
    // for the remaining clouds and buildings underneath them.
    for (int i = 0; i < 13; i++) {
        int x = rnd(425) - 26, y = 24 + rnd(57);
        unsigned c = light == 2 ? 0x423970 : light ? 0xf68c92 : 0xe1f7e7;
        for (int j = 0; j < 6; j++) {
            int h = 2 + rnd(7), w = 5 + rnd(18);
            if (i % 3 == 2) continue;
            box(x + 6 * j, y - h, w, h, c);
            box(x + 6 * j, y - 1, w, 1, light == 2 ? 0x6b5086 : 0xffdda7);
        }
        if (i % 3 == 2) continue;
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
    // The moving layer passes in front of the sun and moon, but behind
    // the distant mountains, roofs and all the window hardware.
    if (mask) memset(mask, 0xff, sizeof *mask);
    cutouts = mask;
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
static void desk(int absent, int guests) {
    // One worn oak workbench with a recessed instrument panel at each seat.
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
        box(x - 63, 180, 126, 40, 0x19132c);
        box(x - 63, 181, 126, 37, 0x783948);
        box(x - 62, 181, 124, 37, 0x9e5447);
        box(x - 61, 181, 122, 1, 0xe8975e);
        box(x - 61, 182, 122, 35, 0x1d1a32);
        box(x - 60, 182, 120, 12, 0x372337);
        box(x - 60, 182, 120, 1, 0x61313b);
        box(x - 60, 194, 120, 1, 0x81504c);
        box(x - 57, 187, 3, 3, 0x21172f);
        box(x - 57, 187, 2, 2, 0xaf6351);
        box(x - 57, 187, 2, 1, 0xffc681);
        if (absent & (1 << i)) {
            books(x - 23, 165, 5);
            plant(x + 13, 165);
            // A closed drawer instead of empty gauges on an unoccupied desk.
            box(x - 58, 196, 116, 19, 0x472738);
            box(x - 58, 196, 116, 1, 0x6c3740);
            box(x - 14, 203, 28, 5, ink);
            box(x - 13, 203, 26, 3, 0xa56951);
            box(x - 12, 203, 24, 1, 0xdd9461);
        } else {
            for (int k = 0; k < METER_COUNT; k++) {
                int cx = METER_X(i, k);
                bool shared = (guests & (1 << i)) && k == FIVE_HOUR_SLOT;
                box(cx - 19, 196, shared ? 78 : 38, 20, 0x201d34);
                box(cx - 19, 196, shared ? 78 : 38, 1, 0x35304a);
                if (k) box(cx - 20, 197, 1, 18, 0x4e3443);
                if (shared) break;
            }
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
    // Pencil jar and a small ringed planet on a stand. The mug can move.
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
void room_paint(uint16_t *pixels, int lighting, int absent, int guests, sky_mask_t *sky) {
    art = pixels;
    seed = 42;
    // Clear gaps between buildings, including on the first PSRAM allocation.
    box(0, 0, ROOM_W, ROOM_H, ink);
    skyline(lighting, sky);
    window();
    desk(absent, guests);
    cutouts = NULL;
}

static void prize(int i, int k, int x, int y) {
    for (int v = 0; v < ICON_SIZE; v++) for (int u = 0; u < ICON_SIZE; u++) {
        unsigned c = reward_pixel(i, k, u, v);
        if (c) dot(x + u, y + v, c);
    }
}
void room_rewards(uint16_t *pixels, const int levels[AI_COUNT], sky_mask_t *sky) {
    art = pixels;
    cutouts = sky;
    const int flag[] = {100, 238, 331};
    for (int i = 0; i < AI_COUNT; i++) {
        if (levels[i] > REWARD_PENNANT) {
            box(flag[i] + 1, 7, 1, 11, ink);
            box(flag[i] + 18, 7, 1, 11, ink);
            prize(i, REWARD_PENNANT, flag[i], 18);
        }
    }
    cutouts = NULL;
}

// Reserve the very first and last fill steps for actual 0% and 100%.
static int fill_level(int pct, int steps) {
    if (pct <= 0) return 0;
    if (pct >= 100) return steps;
    return LV_CLAMP(1, (pct * steps + 50) / 100, steps - 1);
}

static void mug(int x, int y, int n, unsigned fill, unsigned shade, int phase) {
    box(x + 4, y - 3, 4, 7, 0x9b6359);
    box(x + 5, y - 3, 3, 5, 0xffcb93);
    box(x + 4, y - 2, 3, 4, 0x251c32);
    box(x - 5, y - 5, 10, 11, 0xad6357);
    box(x - 4, y + 6, 8, 1, 0x774149);
    box(x - 5, y - 5, 9, 10, 0xffdeaa);
    box(x - 4, y - 4, 8, 9, 0x633947);
    box(x - 4, y + 5 - n, 8, n, shade);
    box(x - 3, y + 5 - n, 5, n, fill);
    box(x - 5, y - 5, 10, 1, 0xfff2cf);
    box(x - 4, y - 4, 1, 4, 0xfbf0cf);
    box(x - 5, y + 7, 12, 1, 0xb17355);
    box(x - 5, y + 7, 9, 1, 0xffcf98);
    if (n) {
        box(x - 4, y + 5 - n, 8, 1, 0xffbd67);
        // Let the steam curl without changing the level of the coffee.
        int drift = phase == 1 || phase == 2;
        box(x - 2 + drift, y - 8, 1, 2, 0xefbaa0);
        dot(x - 1 + drift, y - 9 - (phase == 2), 0x986968);
        box(x + 1, y - 9 + (phase == 3), 1, 2, 0xae7e76);
        dot(x + 2 - drift, y - 10, 0x925b63);
    }
}
static void battery(int x, int y, int n, unsigned fill, unsigned shade, int phase) {
    box(x - 2, y - 8, 4, 2, 0x7ca1b5);
    box(x - 2, y - 8, 3, 1, 0xe8fbef);
    box(x - 5, y - 5, 10, 11, 0x6496a2);
    box(x - 4, y - 6, 8, 13, 0x90b6c9);
    box(x - 4, y - 6, 7, 1, 0xeeffff);
    box(x - 5, y - 5, 1, 10, 0xc4f5ee);
    box(x - 4, y - 5, 8, 11, 0x0f2436);
    box(x - 4, y + 6, 8, 1, 0x4e7088);
    for (int j = 0; j < 4; j++) {
        int yy = y + 3 - 3 * j;
        box(x - 3, yy, 6, 2, j < n ? shade : 0x2c435d);
        box(x - 3, yy, 6, 1, j < n ? fill : 0x36506a);
        if (j < n) dot(x - 3 + phase, yy, 0xcaffed);
    }
}
static void flask(int x, int y, int n, unsigned fill, unsigned shade, int phase) {
    box(x - 2, y - 7, 4, 6, 0x9193ef);
    box(x - 1, y - 6, 2, 5, 0x363563);
    box(x - 3, y - 7, 6, 2, 0xaaa2fa);
    box(x - 3, y - 7, 5, 1, 0xf2eaff);
    box(x - 2, y - 9, 4, 2, 0xb05d57);
    box(x - 2, y - 9, 4, 1, 0xffc182);
    static const int widths[] = {3, 4, 5, 6, 6, 6, 6, 6, 5, 4, 3};
    for (int j = 0; j < 11; j++) {
        int w = widths[j], yy = y - 3 + j;
        box(x - w, yy, 2 * w, 1, j < 6 ? 0xbebcff : 0x7378ca);
        if (!j || j == 10) continue;
        bool liquid = j >= 10 - n;
        box(x - w + 1, yy, 2 * w - 2, 1, liquid ? shade : 0x332b59);
        if (liquid) box(x - w + 1, yy, 2 * w - 4, 1, fill);
        if (j == 10 - n) box(x - w + 1, yy, 2 * w - 2, 1, 0xffb5f9);
    }
    box(x - 3, y - 1, 1, 3, 0xfff2cf);
    dot(x - 2, y - 2, 0xfff2cf);
    if (n) dot(x + 1 + (phase & 1), y + 4 - 2 * phase, 0xefe4ff);
    if (n > 5) dot(x, y + 1 - phase, 0xfffafd);
}
void room_meter(uint16_t *pixels, int x, int y, int who, int pct, int phase) {
    static const unsigned bright[] = {0xffab72, 0x66f2c6, 0xc5a8ff};
    static const unsigned dark[] = {0xe9693b, 0x20b79f, 0x8c64e9};
    unsigned fill = pct >= 90 ? 0xff766d : pct >= 75 ? 0xffca59 : bright[who];
    unsigned shade = pct >= 75 ? mix(fill, 0x7f3140, 1, 2) : dark[who];
    art = pixels;
    box(x, y, 13, 1, 0x35304a);
    box(x, y + 1, 13, 17, 0x201d34);
    if (who == AI_CLAUDE) mug(x + 5, y + 10, fill_level(pct, 9), fill, shade, phase);
    if (who == AI_CODEX) battery(x + 6, y + 10, fill_level(pct, 4), fill, shade, phase);
    if (who == AI_GEMINI) flask(x + 6, y + 10, fill_level(pct, 9), fill, shade, phase);
}
