// Quiet office motion is drawn between the static scenery and the characters.
// The room painter leaves a one-bit stencil for the three windows, so a
// passing balloon can disappear behind a tower, the clock, or a single leaf.
#include "sketch.h"

static const sky_mask_t *panes;
static uint32_t departed = UINT32_MAX;

static void sky(int x, int y, int w, int h, unsigned color) {
    int right = LV_MIN(ROOM_W, x + w), bottom = LV_MIN(SKY_H, y + h);
    x = LV_MAX(0, x);
    for (int j = LV_MAX(0, y); j < bottom; j++) {
        const uint16_t *row = (*panes)[j];
        for (int i = x; i < right;) {
            int start = i;
            while (i < right && (row[i >> 4] & (1u << (i & 15)))) i++;
            if (i > start) paint(start, j, i - start, 1, color);
            i++;
        }
    }
}
static void glint(int x, int y, int r, unsigned c) {
    sky(x - r, y, 2 * r + 1, 1, c);
    sky(x, y - r, 1, 2 * r + 1, c);
    sky(x, y, 1, 1, CREAM);
}
static void clouds(int light, uint32_t tick) {
    static const unsigned palette[][3] = {
        {0xb3e4e6, 0xe3f8e7, 0xffedbf}, {0xcb7197, 0xf88d96, 0xffcd93}, {0x37366e, 0x4a407e, 0x79568e}};
    static const int bank[][3] = {{107, 34, 5}, {216, 69, 3}, {358, 60, 4}, {433, 29, 6}};
    const unsigned *c = palette[light];
    for (int i = 0; i < 4; i++) {
        int x = (int)((tick / bank[i][2] + bank[i][0]) % 484) - 68;
        int y = bank[i][1], n = (i & 1) * 5;
        sky(x, y, 42 + n, 2, c[0]);
        sky(x + 6, y - 3, 32, 4, c[1]);
        sky(x + 13 + n, y - 6, 13, 4, c[1]);
        sky(x + 25, y - 4, 9, 3, c[1]);
        sky(x - 5, y + 1, 33 + n, 1, c[2]);
        sky(x + 6, y + 4, 13, 1, c[0]);
        sky(x + 39 + n, y + 4, 11, 1, c[1]);
    }
}

// The trailing pair flap a beat late and take slightly different paths.
static void swallows(int t) {
    static const int wing[] = {-2, -2, -1, 0, 1, 0, -1};
    for (int i = 0; i < 3; i++) {
        int x = 422 - t * 2 + i * 16;
        int y = 56 + (i == 1 ? 7 : i == 2 ? -6 : 0) + wave(t / 4 + i * 3);
        int a = wing[(t + 5 * i) % 7];
        sky(x - 1, y, 3, 1, 0x34455e);
        for (int d = -1; d <= 1; d += 2) {
            sky(x + d * 2, y + a / 2, 1, 1, 0x384e72);
            sky(x + d * 3 - (d < 0), y + a, 2, 1, 0x384e72);
            sky(x + d * 4, y + a - 1, 1, 1, 0xfff6da);
        }
    }
}

static void balloon(int t) {
    int x = t - 26, y = 53 + wave(t / 9) + wave(t / 4) / 2;
    static const int radius[] = {4, 7, 8, 9, 9, 10, 10, 10, 10, 10, 9, 9, 8, 8, 7, 6, 5, 4, 3};
    for (int j = 0; j < 19; j++) {
        int r = radius[j], yy = y - 10 + j;
        sky(x - r, yy, 2 * r + 1, 1, 0x743c5e);
        sky(x - r + 1, yy, 2 * r - 1, 1, j < 11 ? 0xff7662 : 0xde504e);
        sky(x - r / 2, yy, 2 + r / 5, 1, j < 11 ? 0xffedb4 : 0xffb66b);
        sky(x + r / 3, yy, r / 3, 1, j < 11 ? 0xffbd76 : 0xe99562);
    }
    sky(x - 5, y - 11, 11, 1, 0x884354);
    sky(x - 3, y - 11, 6, 1, 0xffbe79);
    sky(x - 3, y + 8, 7, 1, 0x703753);
    sky(x - 2, y + 9, 1, 4, 0x69334e);
    sky(x + 2, y + 9, 1, 4, 0x69334e);
    sky(x - 3, y + 13, 7, 4, 0x713c50);
    sky(x - 2, y + 14, 4, 2, 0xd27c4f);
    sky(x - 3, y + 13, 7, 1, 0xffc679);
    if (t % 31 < 5) sky(x, y + 9, 1, 3, 0xfff795);
}

// A propeller-driven evening commuter, with a bright cabin and two fins.
static void airship(int t) {
    int x = 430 - t, y = 57 + wave(t / 6);
    sky(x + 15, y - 7, 4, 15, 0x633859);
    sky(x + 13, y - 6, 4, 13, 0xf49a68);
    int blade = 1 + (t % 3) * 2;
    sky(x + 21, y - blade, 1, 2 * blade + 1, 0x684361);
    sky(x + 18, y, 5, 1, CREAM);
    sky(x - 8, y + 6, 15, 5, 0x522e52);
    for (int k = 0; k < 4; k++) sky(x - 6 + k * 3, y + 7, 2, 2, k == t / 7 % 4 ? CREAM : 0xffb863);
    static const int profile[] = {7, 10, 13, 15, 16, 17, 17, 17, 17, 16, 15, 13, 10, 7};
    for (int j = 0; j < 14; j++) {
        int w = profile[j];
        sky(x - w, y + j - 7, 2 * w, 1, 0x633859);
        sky(x - w + 1, y + j - 7, 2 * w - 2, 1, j < 2 ? 0xffdd97 : j < 7 ? 0xffac68 : 0xbd515c);
    }
    sky(x - 14, y, 25, 1, 0xffebad);
    sky(x - 11, y - 4, 9, 1, 0xfff9ca);
    sky(x + 6, y - 2, 3, 5, 0xffebad);
    if (t % 19 < 3) glint(x - 17, y, 1, 0xffad86);
}

static void visitor(int t) {
    // Slow down to peek at the desks, then zip out over the last tower.
    int x = t < 97 ? 2 * t - 18 : t < 150 ? 176 + (t - 97) / 2 : 202 + 3 * (t - 150);
    int y = 56 + wave(t / 3) + (t >= 97 && t < 150 ? arc(9, t - 97, 53) : 0);
    if (show.gag.kind == SIGNAL_HOME) {
        // Continue an existing flyby, or peek out from behind the clock.
        if (t < 0) { x = 197; y = 25; }
        t = show.t;
        show.pilot_x = x = lerp(x, 303, t, 18) + lerp(0, 116, t - 61, 16);
        show.pilot_y = y = lerp(y, 56 + wave(t / 3), t, 8);
    }
    sky(x - 11, y - 1, 23, 6, 0x191d4b);
    sky(x - 8, y - 6, 17, 8, 0x242453);
    sky(x - 6, y - 8, 13, 9, 0x93edff);
    sky(x - 4, y - 9, 9, 1, 0xc5ffff);
    sky(x - 5, y - 7, 11, 7, 0x4687bf);
    sky(x - 5, y - 6, 2, 3, 0xe5ffff);
    sky(x - 2, y - 5, 6, 5, 0xbfa0ff);
    sky(x - 3, y - 4, 8, 3, 0xbfa0ff);
    for (int k = 0; k < 2; k++) sky(x - 1 + k * 4, y - 4, 1, t % 39 < 3 ? 1 : 2, INK);
    sky(x - 11, y, 23, 4, 0x8176db);
    sky(x - 13, y + 1, 27, 2, 0xbab8ff);
    sky(x - 9, y + 4, 19, 2, 0x47468d);
    sky(x - 6, y + 6, 13, 1, 0x263263);
    for (int k = 0; k < 5; k++) sky(x - 9 + 4 * k, y + 1, 3, 2, k == (t / 2) % 5 ? CREAM : 0x3c4679);
    sky(x - 4, y + 6, 9, 1, 0x62e0ce);
    if (t % 6 < 3) sky(x - 2, y + 7, 5, 1, 0x5e9aca);
}

static void night_sky(uint32_t tick) {
    static const int stars[][2] = {{49, 36}, {110, 29}, {150, 51}, {222, 53}, {278, 27}, {347, 51}};
    for (int i = 0; i < 6; i++) {
        int phase = (tick + 19 * i) % 107;
        if (phase < 11) glint(stars[i][0], stars[i][1], phase < 3 || phase > 7 ? 1 : 2, 0xffd68e);
    }
    int t = (tick + 34) % 831;
    if (show.gag.kind == SIGNAL_HOME) return;
    if (t < 226 && departed != (tick + 34) / 831) visitor(t);
    int streak = t - (t < 510 ? 290 : 639);
    if (streak < 0 || streak > 25) return;
    // The shrinking tail clears the same window pane as its head.
    static const unsigned trail[] = {0xffefb9, 0xffc38c, 0xd999b6, 0x966fad, 0x745c9b, 0x514886};
    for (int k = 5; k >= 0; k--) {
        int q = streak - k;
        if (q < 0 || q > 20) continue;
        int x = (t < 510 ? 148 : 384) - 5 * q, y = 24 + q * 2;
        sky(x, y, 3, 1, trail[k]);
        sky(x + 3, y - 1, 2, 1, trail[k]);
        if (k == 0) glint(x, y, 2, 0xffde9b);
    }
}

static void warm_lights(int light, uint32_t tick) {
    // A passing reflection in the windows of the two landmark towers.
    for (int i = 0; i < 2; i++) {
        int q = (tick + 71 * i) % 151;
        if (q < 24) paint((i ? 250 : 96) - 4, (i ? 75 : 66) + 4 * (q / 3), 9, 1, light ? 0xffe7a0 : 0xcafcf7);
    }
    // Occasionally glint along the real string lights, away from the ivy.
    int t = tick % 159;
    if (t < 30) {
        bool right = (tick / 159) % 2;
        int k = right ? 118 - (t / 6) * 18 : 46 + (t / 6) * 18;
        int x = (right ? 238 : 0) + k, y = 10 + k * (162 - k) / 434;
        if (t % 6 < 4) {
            paint(x - 1, y, 3, 1, 0xfffee1);
            paint(x, y - 1, 1, 3, 0xfffee1);
        }
    }
    // Dust catches the pendant lamps in a small pool of warm light.
    for (int i = 0; i < 4; i++) {
        int age = (tick + i * 23) % 79;
        if (age > 43) continue;
        int x = (i & 1 ? 370 : 29) + (i < 2 ? 6 : -5) + wave(age / 3 + i * 5);
        sky(x, 48 + age / 2, 1, 1, age < 23 ? CREAM : light ? 0xc28186 : 0xffd77e);
    }
}

void sky_draw(const sky_mask_t *skyline, int light, uint32_t tick) {
    panes = skyline;
    clouds(light, tick);
    if (light == 0) {
        int t = (tick + 68) % 985;
        if (t < 234) swallows(t);
        if (t >= 385 && t < 837) balloon(t - 385);
    } else if (light == 1) {
        int t = (tick + 73) % 916;
        if (t < 460) airship(t);
    } else night_sky(tick);
    if (show.gag.kind == SIGNAL_HOME) {
        uint32_t flight = (tick + 34) / 831;
        int phase = (tick + 34) % 831;
        bool passing = light == 2 && phase < 226 && flight != departed;
        visitor(passing ? phase : -1);
        // The scene freezes ambient time. Don't teleport the same craft
        // back to its old position when it has just left the window.
        if (passing && show.t >= 77) departed = flight;
    }
    warm_lights(light, tick);
}
