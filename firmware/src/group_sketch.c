#include "sketch.h"
#include <stdlib.h>

static void beachball(int x, int y, int t) {
    static const unsigned stripe[] = {0xff5764, CREAM, 0x55bdec, CREAM, GOLD, CREAM};
    disc(x, y, 16, INK);
    for (int j = -13; j <= 13; j++)
        for (int i = -13; i <= 13; i++) {
            if (i * i + j * j > 13 * 13) continue;
            int v = (i + 20 + (j * j) / 22 + t * 2) % 36;
            paint(x + i, y + j, 1, 1, stripe[v / 6]);
        }
    disc(x + wave(t) * 2, y - 5, 4, CREAM);
    paint(x - 9, y - 7, 4, 3, CREAM);
}
static void boss(void) {
    int t = show.t, cast_mask = show.gag.cast;
    int k = t - cues[BOSS].impact;
    for (int i = 0; i < AI_COUNT; i++)
        if (cast_mask & SEAT(i)) {
            int d = i == JELLY ? -1 : 1;
            if (k < 0)
                act(i, POSE_LAUGH, d, t + i * 2, 0, -abs(wave(i * 4 + t * 2)) * 2);
            else if (k < 5)
                act(i, POSE_PANIC, d, k, 0, -arc(12, k, 5));
            else {
                act(i, i == BOT ? POSE_TYPE : POSE_GLARE, d, k, (t + i) % 2, 0);
                show.body[i].av->frame += t * 2;
            }
        }
    cast();
    if (k < 0) {
        int a = show.gag.from, b = show.gag.to;
        int u = show.sub % 24;
        if (show.sub / 24 % 2) {
            int tmp = a;
            a = b;
            b = tmp;
        }
        int x = lerp(DESK_X(a), DESK_X(b), u, 24);
        beachball(x, 91 - arc(28, u, 24), show.sub);
        if (t % 12 < 4) burst(DESK_X(a), 91, t % 12, GOLD);
    } else
        for (int i = 0; i < AI_COUNT; i++)
            if (cast_mask & SEAT(i)) {
                if (k < 5) {
                    emote(i, BANG, k);
                    continue;
                }
                // Every desk suddenly has a keyboard. The nameplates stay truthful.
                int x = DESK_X(i);
                paint(x - 31, 155, 62, 13, INK);
                paint(x - 29, 157, 58, 8, 0x4a6382);
                for (int j = 0; j < 9; j++)
                    paint(x - 26 + 6 * j, 159, 4, 3, (j + t + i) % 4 ? 0xbbdae3 : MINT);
                for (int d = -1; d <= 1; d += 2) {
                    int key = x + d * (14 + wave(t * 3 + i));
                    int y = 148 + ((t + i + (d == 1)) % 2) * 7;
                    hand(i, x + 19 * d, 145, key, y, 1);
                    paint(key + 9 * d, 135 + (t * 3 + i) % 6, 2, 7, 0xfafff4);
                    paint(key + 14 * d, 139 + (t * 3 + i) % 8, 2, 5, GOLD);
                }
                if (k < 18) paint(x + 29, 101 + (k % 6) * 3, 4, 6, CYAN);
            }
}
static void disco(int t) {
    static const unsigned tiles[] = {0x4751a2, 0xb6e8ff, 0xec84f1, 0x7063d6, 0x3cc7ec, 0xffd3ee, 0x6148ab};
    int y = lerp(28, 64, t, 9) - lerp(0, 36, t - 60, 9);
    if (y < 43) return;
    paint(198, 43, 4, y - 43, INK);
    paint(199, 43, 1, y - 43, 0xd5d3ff);
    // Mirrors, a rotating belt of highlights, and soft flecks on the wall.
    for (int n = 0; n < 24 && t >= 7 && t < 63; n++) {
        int x = (n * 67 + t * 3) % 398, yy = 48 + (n * 17) % 96 + wave(t + n);
        paint(x, yy, 5, 3, tiles[(n + t / 3) % 7]);
        if ((n + t) % 8 == 0) star(x, yy, 4, CREAM);
    }
    disc(200, y, 18, INK);
    for (int j = -15; j <= 15; j++)
        for (int i = -15; i <= 15; i++) {
            if (i * i + j * j > 15 * 15) continue;
            int u = i + 32 + t * 2 + (j * j) / 53;
            if (u % 5 == 0 || (j + 16) % 5 == 0) continue;
            int v = (u / 5 + 2 * ((j + 16) / 5)) % 7;
            paint(200 + i, y + j, 1, 1, (i + 6) * (i + 6) + (j + 7) * (j + 7) < 18 ? CREAM : tiles[v]);
        }
    star(189, y - 10, 4 + t % 3, CREAM);
    star(213, y + 10, 6 - t % 3, PINK);
}
void disco_lights(void) {
    int t = show.t;
    if (t >= 8 && t < 61) {
        for (int i = 0; i < AI_COUNT; i++)
            if (show.gag.cast & SEAT(i)) {
                int x = DESK_X(i);
                unsigned color = i == FOX ? GOLD : i == BOT ? MINT : PINK;
                // Pools of colored light and two thin edges, behind the dancers.
                int aim = x + wave(t / 2 + 3 * i) * 3;
                for (int d = -1; d <= 1; d += 2) {
                    stroke(200 + d * 10, 65, aim + d * 43, 161, 2, color);
                    stroke(200 + d * 12, 66, aim + d * 39, 161, 1, 0x9a77ff);
                }
                paint(aim - 45, 161, 91, 3, color);
                paint(aim - 36, 164, 73, 2, 0x8a6cc9);
            }
    }
    disco(t);
}

static void rave(void) {
    int t = show.t;
    if (t >= 8 && t < 61) {
        for (int i = 0; i < AI_COUNT; i++)
            if (show.gag.cast & SEAT(i)) {
                int b = t - 8 + 3 * i, sway = wave(b) * 2;
                int lift = i == FOX ? arc(16, b % 8, 8) : i == BOT ? (b % 4 < 2 ? 6 : 0) : 10 + wave(b) * 3;
                act(i, POSE_DANCE, b % 8 < 4 ? 1 : -1, b, sway, -lift);
            }
    }
    cast();
    if (t >= 9 && t < 60)
        for (int i = 0; i < AI_COUNT; i++)
            if (show.gag.cast & SEAT(i)) {
                int a = (t + 4 * i) % 14;
                int x = DESK_X(i) + (i == FOX ? -1 : 1) * (37 + wave(t)), y = 120 - 4 * a;
                paint(x + 2, y - 9, 3, 11, PINK);
                paint(x + 4, y - 9, 5, 4, PINK);
                disc(x, y + 2, 4, PINK);
                if (a % 7 < 4) star(DESK_X(i) - 35, 100 + a, 4, CYAN);
            }
}
static void copier(void) {
    int t = show.t, s = show.sub;
    int x = lerp(134, 103, t, 8), y = lerp(195, 143, t, 8) + lerp(0, 52, t - 48, 8);
    int lean = lerp(0, 30, t - 5, 6) - lerp(0, 30, t - 22, 7);
    act(FOX,
        t < 10   ? POSE_PEEK
        : t < 23 ? POSE_PANIC
        : t < 50 ? POSE_LAUGH
                 : POSE_SHY,
        1, t, lean, t < 22 ? lerp(0, 10, t - 9, 5) : -arc(10, t - 22, 7));
    for (int i = 1; i < AI_COUNT; i++)
        if (show.gag.cast & SEAT(i)) {
            int hit = i == 1 ? 41 : 47;
            act(i,
                t < hit - 8   ? POSE_TYPE
                : t < hit     ? POSE_TRACK
                : t < hit + 7 ? POSE_PANIC
                              : POSE_GLARE,
                -1, t, 0, -arc(6, t - hit, 6));
        }
    cast();
    paint(x - 40, y - 2, 80, 29, INK);
    paint(x - 37, y, 74, 23, 0x7896ad);
    paint(x - 37, y, 74, 8, 0xe1ede9);
    paint(x - 32, y + 11, 52, 9, 0x14213c);
    paint(x - 27, y + 12, 42, 3, 0x365378);
    paint(x + 25, y + 10, 9, 9, INK);
    paint(x + 27, y + 12, 5, 5, t % 3 ? MINT : GOLD);
    paint(x - 36, y - 3, 72, 4, CYAN);
    if (t >= 11 && t < 23) {
        int scan = 143 - (t - 11) * 3;
        paint(x - 33, scan, 67, 5, 0x38c39c);
        paint(x - 34, scan, 68, 2, 0xceffe4);
        star(x + 32, scan, 5, MINT);
    }
    if (t >= 24 && t < 40) {
        paint(x - 27, y + 14, 42, LV_MIN(19, 3 * (t - 23)), 2 * (t % 2) ? CREAM : 0xd3edf2);
        star(x + 27, y - 2, 5, GOLD);
    }
    for (int i = 1; i < AI_COUNT; i++)
        if (show.gag.cast & SEAT(i)) {
            int launch = i == 1 ? 26 : 28, end = i == 1 ? 41 : 47, duration = 2 * (end - launch),
                k = s - 2 * launch;
            if (k < 0 || t > 58) continue;
            int xx = lerp(114, DESK_X(i) - 38, k, duration),
                yy = 151 - arc(i == 1 ? 56 : 93, k, duration) + lerp(0, 51, t - 52, 6);
            page(xx, yy, k < duration ? wave(t + i) : 1, true);
            if (t >= end && t < end + 6) emote(i, QUESTION, t - end);
        }
}
static void quit(void) {
    int t = show.t;
    int x = t < 15 ? 68 : t < 36 ? lerp(68, -48, t - 16, 14) : lerp(-48, 68, t - 36, 17);
    int gait = (t < 36 ? t - 16 : t - 36);
    bool walk = (t >= 16 && t < 31) || (t >= 36 && t < 54);
    int pose = t < 11   ? POSE_GLARE
               : t < 16 ? POSE_PANIC
               : walk   ? POSE_WALK
               : t < 55 ? POSE_SHY
               : t < 66 ? POSE_BLISS
                        : POSE_SHY;
    act(FOX, pose, 1, walk ? gait : t, x - 68, walk ? -2 * (gait % 2) : -arc(12, t - 11, 7));
    show.body[FOX].mirror = t >= 16 && t < 34;
    cast();
    if (t < 11) {
        // A very short letter of resignation, thrown away with the rest.
        static const char *letter[] = {"1110111010101110111001", "0100101010100100010001", "0100101010100100010001",
                                       "0100111010100100010000", "1110001011101110010001"};
        int top = lerp(177, 146, t, 4);
        paint(39, top - 2, 58, 18, INK);
        paint(41, top, 54, 14, CREAM);
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 22; x++)
                if (letter[y][x] == '1') paint(44 + x * 2 + (x > 2 ? 3 : 0), top + 2 + y * 2, 2, 2, 0x932139);
        paint(36, top + 5, 8, 7, 0xff994f);
        paint(92, top + 5, 8, 7, 0xff994f);
        emote(FOX, ANGER, t);
    }
    if (t >= 11 && t < 36) paper_spray(66, 152, t - 11, 1);
    if (t >= 31 && t < 51) {
        // The only thing that can lure Claude back through the door.
        for (int i = 0; i < 4; i++) {
            int k = (t - 31 + 5 * i) % 20;
            int xx = 110 - k * 6, yy = 133 + wave(k + i);
            paint(xx, yy, 7, 2, 0xffd09d);
            paint(xx - 3, yy + 1, 3, 2, 0xffecbe);
        }
    }
    if (t >= 42 && t < 53) emote(FOX, LOVE, t - 42);
    if (t >= 66) emote(FOX, DOTS, t - 66);
    int reach = lerp(0, 48, t - 51, 6) - lerp(0, 48, t - 64, 6);
    int cx = 119 - reach, cy = 159 - reach / 2;
    if (t >= 50 && t < 71) hand(FOX, 87, 150, cx + 11, cy, 3);
    coffee_cup(cx, cy, show.frame % 15);
}
void group_sketch(void) {
    switch (show.gag.kind) {
    case BOSS:
        boss();
        break;
    case RAVE:
        rave();
        break;
    case COPIER:
        copier();
        break;
    case QUIT:
        quit();
        break;
    default:
        cast();
        break;
    }
}
