// Rare ensemble scenes. Extra characters are props drawn on the stage,
// never entries in the live desk, job or alert lists.
#include "life_art.h"
#include "inspector.h"

static void disguise(int i, int t) {
    int x = actor_x(i), y = actor_y(i), top = y - (i == BOT ? 18 : 13);
    int q = hold_at(t, 4 + i, 53 + i, 6, 100);
    if (!q) return;
    int reveal = lerp(0, 19, q, 100);
    for (int j = 0; j < reveal; j++) {
        int w = 22 + LV_MIN(7, j);
        paint(x - w, top + j, 2 * w, 1, INK);
        if (j < 6) paint(x - w + 4, top + j, 2 * w - 8, 1, 0x292746);
    }
    if (q > 75) {
        for (int d = -1; d <= 1; d += 2) {
            int u = x + d * 12, v = top + 8;
            paint(u - 7, v - 3, 14, 8, CREAM);
            paint(u - 2 + 3 * sign_to(i, 1), v - 3, 5, 8, INK);
            stroke(u - d * 8, v - 1, u + d * 7, v - 5, 3, INK);
        }
        chip(x - 23, y + 14, 46, 18, 0x24243c, 0x434161);
        for (int j = 0; j < 3; j++) paint(x - 5 + j * 5, y + 22, 3, 5, STEEL);
        paint(x - 15, y + 17, 30, 3, trim(i));
        for (int j = 0; j < 3; j++) paint(x + 21 + j * 4, y + 18 + wave(j + t), 5, 4, trim(i));
    }
}
static void heist(int t) {
    for (int i = 0; i < 3; i++) {
        int d = sign_to(i, 1);
        act(i,
            t < 38   ? POSE_PEEK
            : t < 52 ? POSE_NOM
                     : POSE_PANIC,
            d, t, d * hold_at(t, 11, 45, 8, 8), t >= 10 && t < 46 ? abs(wave(t + i * 2)) : 0);
    }
    cast();
    for (int i = 0; i < 3; i++) disguise(i, t);
    if (t < 6 || t >= 60) return;
    int x = 138, y = lerp(202, 149, t - 6, 9) + lerp(0, 55, t - 52, 7);
    for (int j = 0; j < 2; j++) {
        int a = j ? JELLY : FOX;
        int k = hold_at(t, 16 + 5 * j, 34 + 4 * j, 9, 100);
        int v = lerp(141, y - 5, k, 100);
        int u = lerp(actor_x(a) + side(a) * 20, x, k, 100);
        if (k) reach(a, u, v, j ? 59 : 7);
        if (t >= 26 + 5 * j && t < 45 + 4 * j)
            biscuit(u, v - 6 - (j ? arc(52, t - 38, 10) : 0), LV_MAX(0, (t - 42 - 4 * j) / 2));
    }
    chip(x - 17, y - 20, 34, 39, 0x88c8d1, CREAM);
    chip(x - 14, y - 15, 28, 30, 0x644152, STEEL);
    if (t < 26) biscuit(x + 5, y - 6, 0);
    if (t < 31) biscuit(x - 4, y + 4, 0);
    paint(x - 13, y - 10, 3, 15, CREAM);
    paint(x + 10, y - 8, 2, 7, CYAN);
    int lid = y - 23 - hold_at(t, 15, 42, 6, 22);
    reach(BOT, x + 16, lid, 11);
    chip(x - 19, lid - 4, 38, 9, AMBER, GOLD);
    disc(x, lid - 6, 5, INK);
    disc(x, lid - 6, 3, GOLD);
    if (t >= 35 && t < 47) emote(BOT, BANG, t - 35);
    if (t >= 46 && t < 57) {
        for (int i = 0; i < 6; i++) paint(62 + i * 4, 137 + (i * 7) % 22, 3, 3, GOLD);
        emote(FOX, DOTS, t - 46);
    }
}
static void wheels(int x, int y, int t) {
    for (int d = -1; d <= 1; d += 2) {
        chip(x + 27 * d - 4, y - 24, 9, 17, 0x92354e, SALMON);
        chip(x + 27 * d - 6, y - 26, 13, 6, INDIGO, 0xd79dbd);
    }
    chip(x - 31, y - 11, 62, 13, RUBY, SALMON);
    for (int d = -1; d <= 1; d += 2) {
        disc(x + 23 * d, y + 5, 6, INK);
        disc(x + 23 * d, y + 5, 3, STEEL);
        paint(x + 23 * d + wave(t) / 2 - 1, y + 4, 2, 2, CREAM);
    }
}
static void games(int t) {
    for (int i = 0; i < 3; i++) {
        int move = hold_at(t, 7 + i * 2, 19 + i, 6, 17 - i * 5);
        int d = i == 2 ? -1 : 1;
        act(i,
            t < 8    ? POSE_GLARE
            : t < 26 ? POSE_WALK
            : t < 41 ? POSE_THROW
            : i == 0 ? POSE_DANCE
                     : POSE_SHY,
            d, t < 25 ? t : t - 25, d * move, -6 - arc(7, t - 8 - i * 2, 7) - arc(9, t - 45 - 2 * i, 8));
    }
    cast();
    if (t < 3 || t >= 62) return;
    for (int i = 0; i < 3; i++) {
        int x = actor_x(i);
        if (t < 26) {
            wheels(x, 159, t);
            if (t > 7 && t < 21)
                for (int j = 0; j < 3; j++) {
                    int u = x - side(i) * 36;
                    stroke(u, 147 + 6 * j, u - side(i) * (10 + j * 2), 147 + 6 * j, 2, j == 1 ? GOLD : CREAM);
                }
        } else if (t >= 42) {
            unsigned c = i == 0 ? GOLD : i == 1 ? 0xd6ecf5 : 0xeb8846;
            int y = lerp(61, 148, t - 42 - i, 7);
            stroke(x - 12, y - 13, x, y, 4, RUBY);
            stroke(x + 12, y - 13, x, y, 4, SKYBLUE);
            disc(x, y, 11, INK);
            disc(x, y, 9, c);
            number(x, y, i + 1, 2, INK);
            sparkles(x, 124, t - 47 - i, GOLD);
        } else {
            int k = show.sub - 53, d = side(i);
            plane(x + d * lerp(20, 62 - i * 5, k, 27), 127 - arc(52 - i * 7, k, 27), d, lerp(-4, 5, k, 27), 2, k >= 4);
        }
    }
    if (t >= 10 && t < 24)
        for (int j = 0; j < 15; j++)
            for (int k = 0; k < 2; k++) paint(133 + 5 * k, 94 + 5 * j, 5, 5, (j + k) % 2 ? INK : CREAM);
    if (t > 49 && t < 62) {
        cup_prize(67, 74, 0);
        for (int j = 0; j < 30; j++) paint(10 + (j * 71) % 380, 37 + ((t - 49) * 7 + j * 9) % 106, 3, 5, trim(j % 3));
    }
}
static void clone(int t) {
    int r = hold_at(t, 8, 44, 8, 100);
    act(BOT, t < 10 ? POSE_FOCUS : t < 22 ? POSE_BLISS : t < 33 ? POSE_PEEK : POSE_GLARE, 1, t, -r / 6, 0);
    cast();
    int x = lerp(211, 258, r, 100);
    if (r > 0) {
        bool snooze = t >= 22;
        int y = snooze ? 145 : 136 - arc(16, t - 8, 9);
        if (snooze) {
            chip(x - 26, y + 9, 52, 11, 0x9585de, CREAM);
            chip(x + 7, y - 4, 21, 18, PINK, CREAM);
        }
        little(BOT, x, y, snooze ? POSE_BLISS : POSE_TYPE, t, 2);
        if (snooze) {
            chip(x - 28, 147, 54, 16, 0x764591, 0xeea9fa);
            for (int k = 0; k < 3; k++) {
                int rise = (t - 22 + 5 * k) % 14, u = x + 14 + rise, v = 111 - 2 * rise;
                paint(u, v, 8, 2, CREAM);
                stroke(u + 7, v, u, v + 7, 2, CREAM);
                paint(u, v + 7, 8, 2, CREAM);
            }
        }
        burst(239, 131, t - 10, CYAN);
        if (t >= 28 && t < 40) emote(BOT, ANGER, t - 28);
    }
}
static void saucer(int x, int y, int t) {
    disc(x, y - 6, 19, INK);
    disc(x, y - 6, 16, CYAN);
    disc(x, y - 6, 13, STEEL);
    disc(x, y - 9, 8, MINT);
    for (int d = -1; d <= 1; d += 2) paint(x + d * 3 - 1, y - 10, 3, 4, INK);
    chip(x - 32, y - 2, 64, 13, GRAPE, PINK);
    chip(x - 21, y + 9, 42, 7, STEEL, CYAN);
    for (int i = 0; i < 6; i++) paint(x - 27 + i * 10, y + 3, 5, 4, (t + i) % 3 ? GOLD : MINT);
}
static void abduction(int t) {
    int x = lerp(439, 332, show.sub, 20) + lerp(0, 117, show.sub - 92, 25), y = 41 + wave(t) / 2;
    int lift = hold_at(t, 14, 34, 10, 81);
    act(JELLY,
        t < 15   ? POSE_PEEK
        : t < 42 ? POSE_PANIC
                 : POSE_HIT,
        -1, t, 0, (lift >= 81 ? -183 : -lift) + arc(7, t - 44, 6));
    cast();
    if (t >= 11 && t < 46) {
        int k = hold_at(t, 11, 41, 4, 100);
        for (int i = 0; i < 14; i++) {
            int half = (13 + i * 2) * k / 100;
            int v = y + 14 + i * 7;
            for (int d = -1; d <= 1; d += 2) {
                paint(x + d * half, v, 2, 7, MINT);
                paint(x + d * (half - 6), v + (t % 3), 2, 3, CYAN);
            }
        }
    }
    saucer(x, y, t);
    if (t >= 26 && t < 34) {
        chip(x - 66, y - 8, 27, 25, CREAM, GOLD);
        for (int d = -1; d <= 1; d += 2) stroke(x - 58, y + 4 + 6 * d, x - 46, y + 4 - 6 * d, 4, RUBY);
    }
    burst(332, 135, t - 44, CYAN);
    if (t >= 48 && t < 57) emote(JELLY, DOTS, t - 48);
}
static void inspection(int t) {
    int x = lerp(-31, 133, t - 2, 17) + lerp(0, 305, t - 47, 16);
    bool walking = t < 20 || t > 47;
    for (int i = 0; i < 3; i++) {
        int k = t - 6 - 4 * i;
        if (k >= 0)
            act(i,
                k < 8    ? POSE_PANIC
                : t < 43 ? POSE_TYPE
                : t < 53 ? POSE_HIT
                         : POSE_PEEK,
                sign_to(DESK_X(i), x), t, 0, -arc(18, k, 8) - arc(6, t - 43, 6));
    }
    cast();
    for (int i = 0; i < 3; i++) {
        int k = t - 6 - 4 * i;
        if (k >= 0 && k < 8) emote(i, BANG, k);
        if (k >= 8 && t < 42) {
            int u = DESK_X(i);
            chip(u - 22, 155, 44, 12, STEEL, SKYBLUE);
            for (int j = 0; j < 7; j++) paint(u - 19 + j * 6, 158 + (t + j) % 2 * 2, 4, 4, j % 3 ? CREAM : GOLD);
            for (int d = -1; d <= 1; d += 2) reach(i, u + 11 * d, 149 + wave(t * 5) * d, 4);
        }
    }
    uint8_t tile[28][28];
    inspector_tile(tile, walking ? t : 5, t >= 25 && t < 43, t < 32 ? 0 : t < 41 ? 1 : 2);
    int feet = 168 - (walking ? abs(wave(t * 2)) / 2 : 0);
    shadow(x, 168, 20);
    for (int j = 0; j < 28; j++)
        for (int i = 0; i < 28; i++)
            if (tile[j][i]) paint(x + (i - 14) * 2, feet - 56 + 2 * j, 2, 2, inspector_colors[tile[j][i]]);
    if (t >= 40 && t < 50) {
        chip(x - 12, 80, 27, 25, CREAM, GOLD);
        for (int d = -1; d <= 1; d += 2) stroke(x - 5, 92 + 6 * d, x + 7, 92 - 6 * d, 4, RUBY);
        burst(x, 92, t - 40, RUBY);
    }
}

static void lava(int t) {
    int r = hold_at(t, 8, 42, 7, 36);
    for (int i = 0; i < 3; i++) {
        int y = i == JELLY ? (-r + wave(t)) : -r - arc(11, t - 10 - i * 2, 8);
        act(i, t < 6 ? POSE_PEEK : i == JELLY ? POSE_BLISS : t > 34 ? POSE_GLARE : POSE_PANIC, side(i), t, 0, y);
    }
    cast();
    if (r > 0) {
        int edge = 179 - r;
        paint(0, edge, 400, r + 1, 0xbd274b);
        for (int j = 0; j < 40; j++) {
            int x = j * 10;
            int height = 3 + wave(t + j * 5) / 2;
            paint(x, edge - height, 10, height + 3, 0xffd153);
            paint(x, edge + 1, 10, 8 - height, 0xff7044);
            paint(x + 1, edge + 2 - height, 6, 1, CREAM);
            int k = (t + j * 11) % 17;
            paint(x, edge + 8 + (j % 3) * 5, 4 + wave(k), 2, SALMON);
            if (k <= 7 && j % 3 == 0) disc(x, edge - arc(11, k, 7), 2, GOLD);
        }
        for (int i = 0; i < 2; i++) {
            int x = DESK_X(i);
            paint(x - 3, edge - 13, 6, 15, INK);
            chip(x - 35, edge - 14, 70, 11, 0x774980, 0xe19fce);
            for (int d = -1; d <= 1; d += 2) {
                reach(i, x + d * 27, edge - 18, 6);
                if (t > 13 && t < 25) stroke(x + d * 31, edge - 21, x + d * 38, edge - 29, 3, GOLD);
            }
        }
        int x = actor_x(JELLY) - 32, y = actor_y(JELLY) + 12;
        reach(JELLY, x + 4, y + 2, 2);
        coffee_cup(x, y, t % 15);
        if (t >= 22 && t < 34) emote(JELLY, LOVE, t - 22);
    }
}
static void tiny(int x, int y, int t, unsigned c) {
    paint(x - 2, y - 7, 5, 5, INK);
    paint(x - 1, y - 7, 3, 3, CREAM);
    paint(x - 2, y - 3, 5, 4, c);
    for (int d = -1; d <= 1; d += 2) paint(x + d * 2, y + ((t / 2) % 2 == (d == 1)), 2, 3, INK);
}
static void city(int t) {
    for (int i = 0; i < 3; i++) {
        if (t >= 9 + 3 * i)
            act(i,
                t < 19 + 3 * i ? POSE_PEEK
                : t < 39       ? POSE_PANIC
                               : POSE_BLISS,
                side(i), t, 0, hold_at(t, 15, 48, 7, 8));
    }
    cast();
    if (t < 3 || t >= 59) return;
    int lift = hold_at(t, 3, 48, 10, 100);
    for (int j = 0; j < 2; j++) {
        int x = j ? 260 : 140;
        for (int i = 0; i < 5; i++) {
            int h = (24 + (17 * i + 7 * j) % 26) * lift / 100, u = x - 26 + 11 * i;
            chip(u, 123 - h, 12, h, STEEL, trim((i + j) % 3));
            for (int k = 5; k < h - 1; k += 6) {
                paint(u + 3, 123 - h + k, 2, 2, (i + k + t / 7) % 4 ? GOLD : SKYBLUE);
                paint(u + 7, 123 - h + k, 2, 2, CREAM);
            }
        }
        if (t > 10 && t < 51) {
            paint(x - 6, 59, 2, 38, INK);
            int w = 14 + wave(t + j);
            chip(x - 4, 59, w + 6, 14, trim(j), CREAM);
            paint(x, 63, LV_MAX(2, w - 4), 3, INK);
        }
    }
    if (t >= 12 && t < 51) {
        for (int j = 0; j < 3; j++) {
            int y = 89 + 4 * j;
            stroke(154, y, 248, y, 2, j == 0 ? CREAM : INK);
        }
        for (int i = 0; i < 8; i++) {
            int x = 151 + ((t * 3 + i * 13) % 94), y = 87 - arc(6, (t + i * 3) % 12, 12);
            tiny(x, y, t + i, trim(i % 3));
        }
        int x = lerp(154, 246, t - 18, 22);
        little(FOX, x, 77, POSE_WALK, t, 1);
        if (t >= 24 && t < 38) emote(FOX, QUESTION, t - 24);
    }
}
static void stare(int t) {
    int r = hold_at(t, 6, 39, 6, 7);
    for (int i = 0; i < 3; i++)
        if (t >= 2 * i) {
            act(i, t < 7 ? POSE_PEEK : POSE_FOCUS, side(i), t, 0, -r);
            if (r == 7) show.body[i].av->frame = 12;
        }
    cast();
    if (r < 5) return;
    for (int i = 0; i < 3; i++) {
        int x = actor_x(i) - 2, y = actor_y(i) - (i == BOT ? 4 : i == FOX ? 1 : 0);
        int width = i == BOT ? 12 : 14;
        for (int d = -1; d <= 1; d += 2) {
            int u = x + d * width;
            disc(u, y, 10, INK);
            disc(u, y, 8, CREAM);
            disc(u, y, 5, i == BOT ? 0x23776a : INK);
            paint(u - 2, y - 3, 3, 3, CREAM);
            if (t == 20 + 3 * i || t == 21 + 3 * i) paint(u - 10, y - 5, 21, 11, INK);
        }
        if (t >= 27 + i * 2 && t < 36 + i) emote(i, DOTS, t - 27 - i * 2);
    }
    // Framing corners point out of the glass.
    for (int i = 0; i < 4; i++) {
        int x = i % 2 ? 389 : 10, y = i < 2 ? 56 : 165;
        stroke(x, y, x + (i % 2 ? -15 : 15), y, 3, CREAM);
        stroke(x, y, x, y + (i < 2 ? 12 : -12), 3, CREAM);
    }
}
static void kids(int t) {
    for (int i = 0; i < 3; i++) {
        if (t > 5 + i * 4)
            act(i,
                t < 22   ? POSE_PEEK
                : t < 41 ? POSE_PANIC
                         : POSE_GLARE,
                t < 34 ? side(i) : -side(i), t, 0, -arc(11, t - 21 - i * 4, 8));
    }
    cast();
    if (t < 4 || t > 58) return;
    for (int i = 0; i < 3; i++) {
        int k = t - 4 - 3 * i;
        if (k < 0) continue;
        int start = DESK_X(i), end = DESK_X((i + 1) % 3), d = sign_to(start, end);
        int x = lerp(start - 33 * d, start + 20 * d, k, 10) + lerp(0, end - start - 20 * d, k - 12, 18) +
                lerp(0, 73 * d, t - 46, 10);
        int y = lerp(204, 154, k, 6) - arc(19, k % 10, 10) + lerp(0, 60, t - 48, 10);
        little(i, x, y, k > 20 ? POSE_LAUGH : POSE_WALK, k, 1);
        if (k >= 15 && k < 26) {
            int px = lerp(x, end, k - 15, 10), py = y - arc(59, k - 15, 10);
            if (i == 0) plane(px, py - 11, d, k - 19, 2, true);
            if (i == 1) bot_pal(px, py - 17, k, true);
            if (i == 2) sparkle_pal(px, py - 15, k);
        }
        if (k >= 26 && k < 36) burst(end, 142, k - 26, trim(i));
    }
    if (t > 39 && t < 49) emote(BOT, ANGER, t - 39);
}
static void blackout(int t) {
    for (int i = 0; i < 3; i++) {
        int pose = t < 10       ? POSE_FOCUS
                   : t < 19     ? POSE_PANIC
                   : i == JELLY ? POSE_BLISS
                   : t < 51     ? POSE_PEEK
                                : POSE_BLISS;
        act(i, pose, side(i), t, 0, -arc(6, t - 9, 8) - (i == JELLY ? hold_at(t, 19, 45, 7, 17) : 0));
    }
    cast();
    if (t >= 10 && t < 52) {
        for (int d = -1; d <= 1; d += 2) {
            int x = 198 + d * 13, y = 124;
            paint(x - 5, y - 5, 11, 10, 0x21957b);
            paint(x - 4, y - 4, 9, 8, MINT);
            paint(x - 3, y - 3, 4, 6, CREAM);
        }
        if (t >= 17) {
            int x = 111, y = lerp(188, 139, t - 17, 7);
            reach(FOX, x - 6, y + 11, 4);
            chip(x - 6, y - 4, 13, 23, 0xffd783, CREAM);
            paint(x, y - 9, 2, 6, INK);
            if (t > 21) {
                disc(x, y - 12, 7, AMBER);
                disc(x, y - 13, 5, GOLD);
                disc(x, y - 12, 3, CREAM);
                stroke(x, y - 13, x + wave(t) / 2, y - 21, 3, GOLD);
                for (int k = 0; k < 7; k++) {
                    int n = (t + 3 * k) % 11;
                    paint(x + wave(t + k * 2) * 2, y - 21 - n * 2, 1, 2, GOLD);
                }
            }
        }
        for (int k = 0; k < 4; k++) {
            int x = 332 + ((k & 1) ? 1 : -1) * (34 + wave(k + t));
            int y = actor_y(JELLY) - 20 + 18 * (k / 2) + wave(k * 4 + t);
            star(x, y, 2 + abs(wave(k + t)) / 2, CYAN);
        }
        if (t > 27 && t < 40) emote(JELLY, IDEA, t - 27);
    }
}
void life_rare(void) {
    int t = show.t;
    switch (life.now.id) {
    case HEIST:
        heist(t);
        break;
    case GAMES:
        games(t);
        break;
    case CLONE:
        clone(t);
        break;
    case UFO:
        abduction(t);
        break;
    case INSPECTOR:
        inspection(t);
        break;
    case LAVA:
        lava(t);
        break;
    case TOWN:
        city(t);
        break;
    case STARE:
        stare(t);
        break;
    case KIDS:
        kids(t);
        break;
    default:
        blackout(t);
        break;
    }
}
