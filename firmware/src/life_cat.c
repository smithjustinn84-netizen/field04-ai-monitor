#include "life_art.h"
#include "office_cat.h"

// Reuse the resident's exact markings and sleepy poses. In the walking
// cycle the white feet move in opposing pairs under the lifted body.
static void walk_paws(int k) {
    static const int step[] = {-2, -1, 1, 2, 1, -1};
    for (int i = 0; i < 4; i++) {
        int at = (k + (i == 0 || i == 3 ? 3 : 0)) % 6;
        int x = (int[]){5, 11, 17, 22}[i] + step[at];
        int y = 20 - (at >= 1 && at < 3);
        rows(x, y, i % 2 ? "01110\n07330\n03330\n.000." : "01110\n07110\n07770\n.000.");
    }
}
static void resident(int x, int feet, int dir, int t, bool walk, bool sleeping) {
    int stride = (unsigned)t % 6;
    bool purr = life.purr > 0;
    bool blink = sleeping || purr || t % 19 == 11;
    int head = walk ? (stride % 3 == 0) : t % 14 == 8;
    kitten(head, sleeping, blink, wave(t / 2) / 3);
    if (walk) walk_paws(stride);
    for (int j = 0; j < 24; j++)
        for (int i = 0; i < 32; i++) {
            if (!coat[j][i] || (walk && j == 23 && (i == 4 || i == 16))) continue;
            int u = dir < 0 ? i : 31 - i;
            int y = feet - 48 + 2 * j;
            if (walk && j < 20) y -= stride % 3 == 1 ? 2 : 0;
            paint(x - 32 + u * 2, y, 2, 2, fur[coat[j][i] - 1]);
        }
    if (feet < 197) life_cat_hit(x, feet - 17);
}
static void chair(int x, int k) {
    chip(x - 23, 92, 46, 61, 0x6a3c6d, 0xb06475);
    chip(x - 17, 98, 34, 45, 0x91577d, 0xb86573);
    for (int i = 0; i < 3; i++) paint(x - 12, 106 + 8 * i, 24, 2, 0x66345f);
    chip(x - 29, 144, 58, 12, 0xaf534b, 0xff9978);
    paint(x - 4, 156, 8, 8, INK);
    stroke(x - 18, 165, x + 18, 165, 4, INK);
    for (int d = -1; d <= 1; d += 2) {
        disc(x + 18 * d, 167, 4, INK);
        disc(x + 18 * d, 167, 2, k % 2 ? STEEL : SKYBLUE);
    }
}
static void sock(int x, int y) {
    chip(x - 6, y - 11, 13, 19, GRAPE, PINK);
    chip(x - 12, y + 1, 19, 11, PINK, GRAPE);
    paint(x - 4, y - 5, 9, 11, GRAPE);
    paint(x - 3, y - 3, 8, 2, GOLD);
    paint(x - 10, y + 5, 4, 4, CREAM);
    paint(x - 4, y - 9, 9, 3, CREAM);
}
static void rounds(moment_t m) {
    int t = show.t, a = m.a, b = m.b, d = sign_to(b, a);
    int start = DESK_X(b), end = DESK_X(a), q = show.sub;
    int x = lerp(start - d * 37, end - d * 16, q - 13, 54);
    int y = lerp(202, 168, t - 2, 6) - arc(18, t - 7, 7) - arc(14, t - 27, 7) + lerp(0, 38, t - 49, 6);
    if (t >= 5 && t < 29) act(b, t < 18 ? POSE_PEEK : POSE_BLISS, sign_to(start, x), t, 0, -arc(5, t - 14, 7));
    if (t >= 22) act(a, t < 33 ? POSE_PEEK : POSE_BLISS, -d, t, 0, arc(5, t - 34, 10));
    cast();
    if (t < 2) return;
    shadow(x, 168, 18);
    resident(x, y, d, t, t >= 6 && t < 34, false);
    if (t >= 34 && t < 48) {
        reach(a, x + d * 9, y - 34 - abs(wave(t)), 3);
        love_pixel(x + d * 16, y - 52 + wave(t), 1, PINK);
    }
}
static void stolen_chair(int t) {
    int shift = hold_at(t, 7, 42, 8, 49);
    act(FOX,
        t < 14   ? POSE_PANIC
        : t < 30 ? POSE_GLARE
        : t < 39 ? POSE_SHY
                 : POSE_TRACK,
        1, t, -shift * 3 / 5, -arc(17, t - 5, 11) - arc(10, t - 39, 10));
    cast();
    int x = 131 - shift;
    if (t > 5 && t < 51) {
        chair(x, show.t);
        resident(x, lerp(207, 145, t - 7, 9) - arc(22, t - 8, 10) + lerp(0, 59, t - 41, 9), -1, t, false,
                 t >= 23 && t < 43);
    }
    if (t >= 18 && t < 29) emote(FOX, ANGER, t - 18);
    if (t >= 30 && t < 40) {
        reach(FOX, x - 14, 113 - abs(wave(t)), 3);
        love_pixel(x + 8, 98 + wave(t), 1, PINK);
    }
}
static void cup(int a, int t) {
    int home = (int[]){101, 245, 362}[a];
    int x = home + hold_at(t, 24, 39, 5, a == JELLY ? 16 : 18);
    if (t < 20 || t >= 45) {
        if (rehearsing() && !(life.signals.awards & SEAT(a))) cup_prize(home, 159, 0);
        return;
    }
    int tilt = hold_at(t, 24, 39, 4, 2);
    cup_prize(x, 159 - arc(8, t - 24, 6) - arc(15, t - 38, 7), tilt);
    if (t >= 21 && t < 30) {
        int u = home - 17 + arc(6, t - 21, 8);
        stroke(u - 15, 151, u, 145, 6, INK);
        disc(u, 145, 5, INK);
        disc(u, 145, 3, CREAM);
    }
    burst(x, 157, t - 29, GOLD);
    if (t >= 38 && t < 45) reach(a, x - 7, 139 + arc(7, t - 38, 6), 6);
}
static void chase(int t) {
    int d = t < 22 ? 1 : -1;
    int x = lerp(228, 344, show.sub - 9, 35) - lerp(0, 96, show.sub - 44, 38);
    int k = t < 22 ? t - 11 : t - 26;
    int y = lerp(201, 167, t - 2, 5) - arc(37, k, 10) + lerp(0, 43, t - 47, 7);
    act(JELLY, t < 22 ? POSE_BLISS : t < 30 ? POSE_PANIC : POSE_LAUGH, sign_to(332, x), t, 0, -arc(20, t - 16, 13));
    cast();
    if (t >= 2 && t < 53) {
        int u = x + d * (30 - arc(15, k, 10)), v = 134 - arc(28, k, 10) + wave(t);
        if (t < 10) reach(JELLY, u, v + 10, 4);
        sparkle_pal(u, v, t);
        shadow(x, 168, 19);
        resident(x, y, d, t, t < 40, false);
        if (k >= 4 && k < 9) burst(u, v, k - 4, GOLD);
    }
    if (t >= 39 && t < 48) emote(JELLY, LOVE, t - 39);
}
void life_resident(void) {
    moment_t m = life.now;
    int a = m.a, t = show.t, home = DESK_X(a);
    if (m.id == CAT_WALK) {
        rounds(m);
        return;
    }
    if (m.id == CAT_CHAIR) {
        stolen_chair(t);
        return;
    }
    if (m.id == CAT_STAR) {
        chase(t);
        return;
    }
    int dir = m.id == CAT_CUP ? 1 : side(a);
    int x = home - dir * (m.id == CAT_GIFT ? 37 : m.id == CAT_COG ? 24 : m.id == CAT_NAP ? 0 : 3);
    int y = lerp(201, 168, t - 3, 7) - arc(13, t - 6, 9);
    x -= dir * lerp(30, 0, t - 5, 12);
    y += lerp(0, 44, t - (moments[m.id].duration - 9), 7);
    bool nap = m.id == CAT_NAP;
    if (t >= 7) {
        int pose = t < 17             ? POSE_PEEK
                   : nap              ? (t < 26 ? POSE_PANIC : POSE_BLISS)
                   : m.id == CAT_GIFT ? (t < 30 ? POSE_SQUINT : POSE_SHY)
                   : t < 26           ? POSE_FOCUS
                   : t < 33           ? POSE_PANIC
                   : m.id == CAT_COG  ? POSE_BLISS
                                      : POSE_GLARE;
        act(a, pose, sign_to(home, x), t, 0, -arc(8, t - 22, 9));
    }
    cast();
    if (t < 2) return;
    if (m.id == CAT_COG) {
        chip(205, 140, 47, 25, STEEL, SKYBLUE);
        for (int i = 0; i < 2; i++) {
            int u = 217 + 21 * i, v = 152;
            int r = t >= 19 && t <= 36 ? 0 : t % 6;
            disc(u, v, 11, INK);
            disc(u, v, 8, SKYBLUE);
            for (int j = 0; j < 4; j++)
                paint(u - 2 + wave(j * 4 + r) * 2, v - 2 + wave(j * 4 + 4 + r) * 2, 5, 5, STEEL);
            disc(u, v, 3, INK);
        }
        if (t >= 20 && t < 33) {
            stroke(187, 151, 217, 152, 7, INK);
            stroke(187, 151, 217, 152, 4, CREAM);
            sparkles(217, 146, t - 20, GOLD);
        }
        if (t >= 27 && t < 36) emote(BOT, BANG, t - 27);
    }
    if (nap) {
        chip(home - 30, 154, 60, 14, STEEL, SKYBLUE);
        for (int j = 0; j < 8; j++) paint(home - 26 + j * 7, 157, 5, 4, j % 2 ? CREAM : CYAN);
        if (t >= 20 && t < 28) emote(a, QUESTION, t - 20);
    }
    resident(x, y, dir, t, t > 5 && t < 17, nap && t >= 22);
    if (m.id == CAT_COG && t >= 31 && t < 41) {
        reach(BOT, x + 10, 135 - abs(wave(t)), 3);
        love_pixel(x - 8, 124 + wave(t), 1, MINT);
    }
    if (!rehearsing() && favorite() == a && t >= 17 && t < 25 && m.id != CAT_CUP)
        love_pixel(x - 20, y - 27 - (t - 17) * 2, 1, PINK);
    if (nap && t >= 26 && t < 47) {
        reach(a, x + dir * 11, 135 - abs(wave(t)), 4);
        love_pixel(x - 29, 128 - (t - 26) % 9 * 2, 1, PINK);
    }
    if (m.id == CAT_CUP) {
        cup(a, t);
        if (t >= 30 && t < 40) emote(a, ANGER, t - 30);
    }
    if (m.id == CAT_GIFT && t < 46) {
        int u = x + 18 * dir + lerp(0, 22 * dir, t - 19, 10), v = lerp(y - 17, 155, t - 19, 10) - arc(12, t - 19, 10);
        if (t >= 29) reach(a, u + 8 * dir, 152, 3);
        sock(u, v);
        if (t >= 24 && t < 32) emote(a, QUESTION, t - 24);
        if (t >= 32 && t < 44) emote(a, LOVE, t - 32);
    }
}
