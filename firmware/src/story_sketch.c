// Small friendly interludes. The office director owns time and eligibility.
#include "sketch.h"
#include "office_cat.h"
#include "life.h"
#include <stdlib.h>

// Spectators stay in their normal pose if asleep, absent or visiting.
static bool here(int who) { return (show.gag.cast & SEAT(who)) != 0; }
static int step(int t, int at, int len, int from, int to) { return lerp(from, to, t - at, len); }
static void love(int x, int y, int r, unsigned c) {
    static const char *bits[] = {"01100110", "11111111", "11111111", "11111111", "01111110", "00111100", "00011000"};
    for (int pass = 0; pass < 2; pass++)
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 8; i++)
                if (bits[j][i] == '1') {
                    int b = pass ? 0 : 1;
                    paint(x + (i - 4) * r - b, y + (j - 3) * r - b, r + 2 * b, r + 2 * b,
                          pass ? ((j == 1 || j == 2) && i == 1 ? CREAM : c) : INK);
                }
}
static void visor(int t, int style) {
    if (!here(BOT)) return;
    int x = show.body[BOT].x - 3, y = show.body[BOT].y - 5 + ((show.frame + 12) % 24 > 15) * 3;
    paint(x - 22, y - 7, 47, 17, 0x0b1827);
    if (style == 0) {
        for (int d = -1; d <= 1; d += 2) paint(x + d * 13 - 6, y, 12, 3, MINT);
    } else if (style == 1) {
        love(x, y, 2, 0xff79a6);
        for (int d = -1; d <= 1; d += 2)
            for (int i = 0; i < 3; i++) paint(x + d * (12 + 3 * i), y + 3, 1, 3, 0xf777a2);
    } else if (style == 2) {
        for (int j = 0; j < 2; j++) {
            int px = x - 11 + 22 * j;
            if (j && t < 27) continue;
            for (int k = 0; k < 3; k++) disc(px + (k - 1) * 5, y - 3 - (k == 1 ? 2 : 0), 2, MINT);
            paint(px - 4, y + 1, 9, 5, MINT);
            paint(px - 2, y, 5, 7, MINT);
        }
    } else {
        for (int d = -1; d <= 1; d += 2) {
            paint(x + d * 13 - 6, y - 4, 12, 3, MINT);
            paint(x + d * 13 - 2, y - 1, 4, 7, MINT);
        }
    }
}
static void cat_cast(int t) {
    if (t >= 8 && t < 17) act(BOT, POSE_TYPE, 1, t, 0, -1);
    if (t >= 17 && t < 27) act(BOT, POSE_TYPE, 1, t, 0, -arc(6, t - 17, 10));
    if (t >= 27 && t < 57) act(BOT, POSE_TYPE, 1, t, 0, t >= 33 && t < 51 ? 1 : 0);
    if (t >= 57) act(BOT, POSE_TYPE, -1, t, 0, -arc(4, t - 57, 6));
    if (here(FOX) && t >= 53 && t < 62) act(FOX, POSE_PEEK, 1, t, 4, 0);
    if (here(FOX) && t >= 62 && t < 73) act(FOX, POSE_LAUGH, 1, t, 2, -abs(wave(t)));
    if (here(JELLY) && t >= 11 && t < 27) act(JELLY, POSE_PEEK, -1, t, -2, 0);
    if (here(JELLY) && t >= 27 && t < 37) act(JELLY, POSE_BLISS, -1, t, -2, 0);
}
static void cat_scene(int t) {
    if (t < 3) return;
    // Peep over the desk, spring up, and occupy the warmest spot.
    int x = step(t, 15, 9, 250, 202);
    int y = 199 - step(t, 3, 6, 0, 20) - step(t, 15, 9, 0, 14) - arc(24, t - 15, 9) + arc(3, t - 24, 5);
    y += step(t, 69, 8, 0, 55); // Slip back under the desk before the cut.
    life_cat_hit(x, y - 17);
    bool rest = t >= 39;
    int tap = (t - 32) % 8;
    int head = (t >= 12 && t < 16) || (t >= 24 && t < 27) || (t >= 32 && t < 39 && tap < 4);
    shadow(x, 168, step(t, 12, 11, 11, 25) - step(t, 70, 7, 0, 25));
    if (t >= 24 && t < 31) visor(t, 2);
    if (t >= 31 && t < 39) visor(t, 0);
    if (t >= 39 && t < 57) visor(t, 1);
    if (t >= 57 && t < 73) visor(t, 0);
    if (t >= 15 && t < 19)
        for (int k = 0; k < 3; k++) stroke(249 + 5 * k, 159 + k * 3, 255 + 5 * k, 165 + k * 3, 2, CREAM);
    if (t >= 23 && t < 27)
        for (int d = -1; d <= 1; d += 2) stroke(x + d * 30, 156, x + d * 36, 152, 2, GOLD);
    if (t >= 11 && t < 17) emote(BOT, QUESTION, t - 11);
    if (t >= 59 && t < 70) emote(BOT, DOTS, t - 59);
    if (here(JELLY) && t >= 28 && t < 36) emote(JELLY, LOVE, t - 28);
    int curl = t % 18;
    kitten(head, rest, rest || (t >= 11 && t <= 12) || (t >= 29 && t <= 31) || t == 36,
           curl < 5    ? -1
           : curl < 10 ? 0
           : curl < 15 ? 1
                       : 0);
    for (int j = 0; j < 24; j++)
        for (int i = 0; i < 32; i++) {
            int yy = y - 48 + 2 * j;
            if (coat[j][i] && yy <= 174) paint(x - 32 + 2 * i, yy, 2, 2, fur[coat[j][i] - 1]);
        }
    if (t >= 33 && t < 57) {
        int q = step(t, 33, 5, 0, 100) - step(t, 53, 4, 0, 100);
        int u = lerp(176, 187 + wave((t - 33) * 2), q, 100);
        int v = lerp(151, 138 + wave(t * 2) / 3, q, 100);
        hand(BOT, 173, 149, u, v, q * 4 / 100);
    }
    if (t >= 39 && t < 55) {
        int k = (t - 39) % 9;
        love(162 - wave(k / 2), 128 - 3 * k, k > 7 ? 1 : 2, 0xff79a6);
    }
}
static void coffee_cast(int t) {
    if (t < 11) {
        act(FOX, POSE_BLISS, 1, t, 0, step(t, 1, 6, 0, 6) - step(t, 8, 3, 0, 4));
        act(BOT, POSE_PEEK, -1, t, 0, 0);
    }
    if (t >= 11 && t < 28) act(BOT, POSE_FOCUS, -1, t, -2, 0);
    if (t >= 13 && t < 29) act(FOX, POSE_PEEK, 1, t, 0, -arc(4, t - 14, 8));
    if (t >= 29 && t < 55) act(FOX, POSE_BLISS, 1, t, 2, -arc(3, t - 34, 7));
    if (t >= 50 && t < 68) act(BOT, t < 57 ? POSE_PEEK : POSE_SHY, -1, t, 0, t >= 57 ? 2 : 0);
    if (t >= 55 && t < 68) act(FOX, POSE_PEEK, 1, t, 4, -arc(5, t - 55, 7));
    if (t >= 68 && t < 72) act(FOX, POSE_BLISS, 1, t, 0, -arc(6, t - 68, 5));
    if (here(JELLY) && t >= 52 && t < 67) act(JELLY, POSE_PEEK, -1, t, -2, 0);
}
static void rover(int x, int y, int t) {
    shadow(x, y + 6, 15);
    for (int d = -1; d <= 1; d += 2) {
        disc(x + d * 8, y + 4, 5, INK);
        disc(x + d * 8, y + 4, 3, 0x537891);
        disc(x + d * 8, y + 4, 1, CREAM);
        paint(x + d * 8 - 1 + wave(3 * t) / 2, y + 2, 2, 2, MINT);
    }
    paint(x - 16, y - 5, 32, 9, INK);
    paint(x - 14, y - 4, 28, 6, 0x527a94);
    paint(x - 15, y - 4, 30, 2, CREAM);
    paint(x - 12, y - 2, 24, 2, 0xc9e3e8);
    paint(x - 14, y - 2, 3, 4, MINT);
    paint(x + 11, y - 2, 3, 4, PINK);
    for (int i = 0; i < 3; i++) paint(x + i * 4 - 5, y - 1, 2, 2, (t / 3) % 3 == i ? MINT : INK);
}
static void coffee_scene(int t) {
    int x = step(t, 12, 16, 183, 119) + step(t, 42, 13, 0, 65);
    int k = t - 26, v = step(k, 2, 10, 0, 100) - step(k, 21, 10, 0, 100);
    int mx = step(t, 12, 16, 183, 119) - v * 47 / 100;
    int my = 148 - v * 9 / 100 + step(t, 47, 11, 0, 11);
    int base = 161 + step(t, 45, 13, 0, 20) + step(11 - t, 0, 7, 0, 20);
    if (t >= 4 && t < 57) rover(x, base, t);
    if (t >= 4 && t < 77) {
        if (t < 15) {
            my = step(t, 4, 8, 140, 148) - arc(5, t - 4, 8);
            mx = step(t, 4, 8, 213, 183);
            hand(BOT, 216, 149, mx + 10, my, 4);
        }
        if (t >= 27 && t < 60) {
            int extend = step(t, 27, 4, 0, 100) - step(t, 56, 4, 0, 100);
            hand(FOX, 88, 149, lerp(88, mx + 11, extend, 100), lerp(149, my, extend, 100), 3);
        }
        coffee_cup(mx, my, t % 15);
    } else if (t >= 77)
        coffee_cup(119, 159, t % 15);
    if (t >= 3 && t < 11) emote(BOT, IDEA, t - 3);
    if (t >= 19 && t < 28) emote(FOX, BANG, t - 19);
    if (t >= 28 && t < 36) star(104, 132, 2 + abs(wave(t)), GOLD);
    if (t >= 39 && t < 51) love(94 + wave(t / 2), 114 - 3 * (t - 39), t > 48 ? 1 : 2, 0xff82ac);
    if (t >= 54 && t < 66) emote(FOX, LOVE, t - 54);
    if (t >= 59 && t < 68) emote(BOT, DOTS, t - 59);
    if (t >= 69 && t < 79) {
        for (int d = -1; d <= 1; d += 2) {
            int q = (t - 69) % 4;
            stroke(68 + d * 39, 105 + q * 7, 68 + d * (45 + q), 102 + q * 7, 2, GOLD);
        }
    }
}

static void signal_cast(int t) {
    if (t >= 6 && t < 20) act(JELLY, POSE_PEEK, -1, t, -1, -arc(6, t - 7, 13));
    if (t >= 20 && t < 64) act(JELLY, POSE_BLISS, -1, t, 0, -2 - abs(wave(t)) * 2);
    if (t >= 64 && t < 74) act(JELLY, POSE_PEEK, 1, t, 1, 0);
    if (here(BOT) && t >= 13 && t < 26) act(BOT, POSE_PEEK, 1, t, 1, 0);
    if (here(BOT) && t >= 26 && t < 49) act(BOT, POSE_FOCUS, 1, t, 1, 0);
    if (here(BOT) && t >= 49 && t < 63) act(BOT, POSE_SHY, 1, t, 0, 1);
}
static void signal_scene(int t) {
    int xx = show.pilot_x, yy = show.pilot_y;
    if (t >= 16 && t < 29) {
        int k = t - 16;
        for (int j = 0; j < 3; j++) {
            int age = k - 3 * j;
            if (age >= 0 && age < 7) star(xx - 19 - 3 * j, yy + age * 2, age < 3 ? 4 : 2, j == 1 ? PINK : CYAN);
        }
    }
    if (t >= 22 && t < 64) {
        int a = step(t, 22, 6, 0, 100) - step(t, 58, 6, 0, 100);
        int x = lerp(307, 279 + wave(t * 2) * 2, a, 100), y = lerp(149, 99 + wave(t), a, 100);
        hand(JELLY, 304, 149, x, y, 7);
        if (t >= 27 && t < 57) {
            int k = (t - 27) % 12;
            int px = lerp(x, xx + 8, k, 11), py = lerp(y - 6, yy + 13, k, 11) - arc(4, k, 11);
            bubble(px, py, 8);
            love(px, py, 1, 0xff83c6);
        }
    }
    if (here(BOT) && t >= 13 && t < 20) emote(BOT, QUESTION, t - 13);
    if (t >= 32 && t < 40) visor(t, 0);
    if (t >= 39 && t < 61) {
        int k = t - 39;
        love(xx + 24, yy - 7 - wave(k), k <= 3 || k >= 19 ? 1 : 2, 0x7cf3d1);
        if (k >= 5 && k < 13) star(xx + 37, yy - 16, 3, CREAM);
    }
    if (t >= 49 && t < 61) visor(t, 1);
    if (t >= 60 && t < 69) emote(JELLY, LOVE, t - 60);
    if (here(BOT) && t >= 63 && t < 72) emote(BOT, DOTS, t - 63);
}
void story_sketch(void) {
    int t = show.t;
    switch (show.gag.kind) {
    case KEYBOARD_CAT:
        cat_cast(t);
        cast();
        cat_scene(t);
        break;
    case COFFEE_TRUCE:
        coffee_cast(t);
        cast();
        coffee_scene(t);
        break;
    case SIGNAL_HOME:
        signal_cast(t);
        cast();
        signal_scene(t);
        break;
    default:
        break;
    }
}
