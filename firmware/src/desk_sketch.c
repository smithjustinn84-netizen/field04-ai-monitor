// Small double acts. Coordinates here follow the outline of the hand-drawn desks.
#include "sketch.h"
#include <stdlib.h>

static void coffee(void) {
    int t = show.t;
    if (t < 16)
        act(FOX, POSE_TYPE, 1, t, 0, 0);
    else if (t < 33)
        act(FOX, POSE_PEEK, 1, t, lerp(0, 9, t - 19, 6), 0);
    else
        act(FOX, POSE_TRACK, 1, t, lerp(9, 0, t - 32, 4), 0);
    if (t < 24)
        act(BOT, POSE_PEEK, -1, t, t < 16 ? -t / 3 : -4, 0);
    else if (t < 38)
        act(BOT, POSE_BLISS, -1, t, 0, -(t % 5 == 0 ? 2 : 0));
    else
        act(BOT, POSE_TYPE, 1, t, 0, 0);
    cast();
    // The claw takes the handle. Claude keeps reaching after the mug is gone.
    int x = lerp(119, 194, t - 15, 10), y = lerp(159, 137, t - 15, 9) - arc(7, t - 15, 9);
    if (t >= 37) {
        x = lerp(194, 119, t - 37, 9);
        y = lerp(137, 159, t - 37, 9) - arc(12, t - 37, 9);
    }
    if (t >= 5 && t < 49) {
        int hx = t < 16 ? lerp(171, 132, t - 5, 10) : t >= 46 ? lerp(132, 176, t - 46, 3) : x + 13;
        hand(BOT, 175, 150, hx, t < 16 ? lerp(148, 158, t - 5, 10) : y, 4);
    }
    coffee_cup(x, y, show.frame % 15);
    if (t >= 19 && t < 37) {
        int r = t < 32 ? lerp(90, 121, t - 19, 6) : lerp(121, 91, t - 32, 5);
        hand(FOX, 87, 151, r, 156 + wave(t) * 2 / 3, 2);
        if (t >= 26) emote(FOX, QUESTION, t - 26);
    }
    if (t >= 26 && t < 37) emote(BOT, LOVE, t - 26);
    if (t >= 37 && t < 49) emote(FOX, DOTS, t - 37);
}

static void cursor(int x, int y) {
    static const char *art[] = {"1..........", "11.........", "121........", "1221.......",
                                "12221......", "122221.....", "1222221....", "12222221...",
                                "122222221..", "1222222221.", "12222211111", "1221221....",
                                "121.1221...", "11..1221...", ".....1121..", ".......1..."};
    for (int j = 0; j < 16; j++)
        for (int i = 0; i < 11; i++)
            if (art[j][i] != '.') paint(x + i * 2, y + j * 2, 2, 2, art[j][i] == '1' ? INK : CREAM);
}
static void fishing(void) {
    int t = show.t;
    int pull = t < 22 ? lerp(0, 14, t - 16, 6) : t < 38 ? wave(2 * (t - 22)) * 3 : lerp(7, -19, t - 38, 4);
    if (t < 16)
        act(BOT, POSE_TYPE, 1, t, 0, 0);
    else if (t < 23)
        act(BOT, POSE_TRACK, 1, t, 0, -4);
    else if (t < 44)
        act(BOT, POSE_GLARE, 1, t, pull / 2, -2);
    else
        act(BOT, POSE_PEEK, 1, t, 0, 0);
    act(JELLY,
        t < 18   ? POSE_PEEK
        : t < 28 ? POSE_LAUGH
        : t < 41 ? POSE_SQUINT
        : t < 49 ? POSE_HIT
                 : POSE_SHY,
        -1, t < 41 ? t : t - 41, t < 41 ? pull / 3 : arc(12, t - 41, 8), -arc(11, t - 18, 19));
    cast();
    int cx = 250 + pull, cy = lerp(128, 91, t - 16, 6) + wave(t);
    if (t >= 40) {
        cx = lerp(250, 228, t - 40, 3) + lerp(0, 22, t - 43, 6);
        cy = lerp(91, 128, t - 41, 8) - arc(13, t - 41, 8);
    }
    if (t >= 5 && t < 45) {
        int hx = t < 17 ? lerp(304, 260, t - 5, 12) : t >= 41 ? lerp(248, 313, t - 41, 4) : cx + 14;
        int hy = t < 17 ? lerp(140, 134, t - 5, 12) : t >= 41 ? lerp(96, 145, t - 41, 4) : cy + 6;
        hand(JELLY, show.body[JELLY].x - 20, 147, hx, hy, 15);
    }
    if (t >= 21 && t < 48) {
        // Ratchet and line turn the pointer into the catch of the day.
        int x = show.body[BOT].x + 25, y = 150;
        stroke(x, y, cx + 3, cy + 4, 4, INK);
        stroke(x, y, cx + 3, cy + 4, 2, MINT);
        disc(x, y, 10, INK);
        disc(x, y, 8, 0x638698);
        disc(x, y, 5, 0x1b353f);
        disc(x + wave(t * 3), y + wave(t * 3 + 4), 3, MINT);
    }
    if (t < 50) cursor(cx, cy);
    if (t >= 16 && t < 23) emote(BOT, BANG, t - 16);
    if (t >= 41) burst(cx, cy, t - 41, CYAN);
}
static void laser(void) {
    int t = show.t, s = show.sub;
    int spot = t < 14   ? lerp(117, 26, s - 12, 16)
               : t < 24 ? lerp(26, 117, s - 30, 18)
               : t < 32 ? lerp(117, 51, s - 52, 12)
                        : lerp(51, 71, s - 65, 10);
    int y = t < 33 ? 160 : lerp(160, 133, s - 66, 10);
    int dx = t < 12   ? lerp(0, -5, t - 9, 3)
             : t < 18 ? lerp(-5, -32, t - 12, 6)
             : t < 26 ? lerp(-32, 46, t - 19, 7)
                      : lerp(46, 0, t - 27, 7);
    int lift = arc(23, t - 12, 6) + arc(34, t - 19, 7) + arc(16, t - 27, 7);
    int lean = t == 11 || t == 18 || t == 26 ? 5 : 0;
    int dir = spot >= 68 + dx ? 1 : -1;
    act(FOX, t < 6 ? POSE_TYPE : t < 36 ? POSE_TRACK : t < 45 ? POSE_PANIC : POSE_GLARE, dir, t, dx, lean - lift);
    act(BOT, t < 34 ? POSE_PEEK : POSE_LAUGH, -1, t, 0, t >= 35 && t % 3 == 0 ? -4 : 0);
    cast();
    if (t < 47) {
        int x = lerp(175, 153, t, 6);
        hand(BOT, 181, 150, x + 9, 149, 1);
        paint(x - 7, 143, 16, 9, INK);
        paint(x - 4, 145, 11, 3, 0x94cfe1);
        paint(x - 8, 144, 4, 7, 0xff363d);
        if (t >= 6 && t < 44) {
            int aim = spot + (y < 150 ? 11 : 7);
            if (t < 33)
                for (int xx = x - 12; xx > aim; xx -= 5)
                    paint(xx, y + (148 - y) * (xx - spot) / (x - spot), 3, 1, 0xff4d5e);
            // A white core and two rings keep the dot readable on orange fur.
            disc(spot, y, 6, 0x791038);
            disc(spot, y, 5, 0xff0a35);
            disc(spot, y, 2, 0xfff3e5);
            if (t % 4 < 2) {
                paint(spot - 1, y - 9, 2, 3, 0xff5961);
                paint(spot + 7, y - 1, 3, 2, 0xff5961);
            }
        }
    }
    if (t >= 37 && t < 45) emote(FOX, BANG, t - 37);
    if (t >= 45) emote(FOX, ANGER, t - 45);
}
static void prison(void) {
    int t = show.t, s = show.sub, b = show.gag.to, home = DESK_X(b);
    int dx = t < 18 ? 0 : t < 37 ? wave(t) : 0;
    int rise = t < 37 ? lerp(0, 37, s - 35, 26) : 37;
    if (t >= 37) {
        int k = LV_MIN(10, s - 74);
        rise = 37 - 37 * k * k / 100 + arc(9, s - 84, 9);
    }
    act(b,
        t < 14   ? POSE_TYPE
        : t < 20 ? POSE_TRACK
        : t < 42 ? POSE_PANIC
        : t < 49 ? POSE_HIT
                 : POSE_GLARE,
        1, t < 42 ? t : t - 42, dx, -rise);
    act(JELLY, t < 18 ? POSE_NOM : POSE_LAUGH, -1, t, 0, t >= 18 ? -abs(wave(t * 2)) : 0);
    cast();
    if (t >= 5 && t < 18) {
        int x = lerp(320, home, s - 10, 26), y = 136 - arc(b == FOX ? 72 : 39, s - 10, 26);
        bubble(x, y, lerp(4, 39, s - 10, 26));
        bubble(x + 26, y - 7, 5);
    }
    int y = 129 - rise;
    if (t >= 18 && t < 37) {
        bubble(home + dx, y, 46 + wave(t) / 2);
        for (int d = -1; d <= 1; d += 2) {
            int hy = y + 7 + wave(t * 3 + (d + 1) * 2) * 2;
            hand(b, home + dx + 15 * d, y + 20, home + dx + 30 * d, hy, 0);
        }
    }
    if (t >= 25 && t < 36) emote(b, BANG, t - 25);
    if (t >= 37 && t < 46) {
        int k = t - 37;
        for (int i = 0; i < 12; i++) {
            int xx = home + wave(i) * (10 + k), yy = 92 + wave(i + 3) * (10 + k) + k * k / 2;
            if (k < 4)
                star(xx, yy, 5 - k, CYAN);
            else
                bubble(xx, yy, 10 - k);
        }
    }
    if (t >= 41) burst(home, 158, t - 41, CREAM);
    if (t >= 20 && t < 45) bubbles(332, 102, t);
}
static void smiley(int x, int y, int tilt) {
    for (int j = -15; j <= 15; j++) {
        int xx = x + j * tilt / 15;
        paint(xx - 20, y + j, 41, 1, INK);
        if (abs(j) < 14) paint(xx - 18, y + j, 37, 1, j < -9 ? 0xffc02e : 0xffe351);
    }
    for (int i = -1; i <= 1; i += 2) {
        paint(x + 7 * i - 2, y - 6, 4, 6, INK);
        paint(x + 8 * i - 1, y + 2, 3, 4, INK);
        paint(x + 5 * i - 1, y + 5, 4, 3, INK);
    }
    paint(x - 5, y + 7, 11, 3, INK);
    for (int i = 0; i < 7; i++)
        paint(x + tilt + 11 + i, y + 13 - i, 8 - i, 1, 0xff9f37);
}
static void sticky(void) {
    int t = show.t;
    int lean = t < 18 ? lerp(0, 34, t - 9, 9) : lerp(34, 0, t - 21, 7);
    act(FOX,
        t < 18   ? POSE_PEEK
        : t < 23 ? POSE_SQUINT
        : t < 43 ? POSE_LAUGH
                 : POSE_SHY,
        1, t, lean, t < 23 ? -arc(9, t - 10, 12) : -abs(wave(t * 2)));
    act(BOT, t < 43 ? POSE_TYPE : POSE_GLARE, -1, t, arc(7, t - 18, 6), 0);
    cast();
    if (t >= 5 && t < 47) {
        int x = lerp(97, 200, t - 7, 11), y = lerp(150, 124, t - 6, 12) - arc(19, t - 7, 11);
        if (t >= 39) {
            x = 200 + 2 * wave(t);
            y = lerp(124, 197, t - 39, 8);
        }
        if (t < 27) {
            int hx = t < 19 ? x - 20 : lerp(180, 85, t - 20, 7);
            hand(FOX, 86 + lean, 150, hx, y + 6, 3);
        }
        smiley(x, y, t < 18 ? wave(t) : t >= 39 ? wave(2 * t) : 1);
        if (t >= 18 && t < 24) burst(x + 19, y - 11, t - 18, GOLD);
        if (t >= 24 && t < 38) {
            for (int j = 0; j < 3; j++)
                paint(161 + j * 32, 163 - (t + j) % 5, 7, 2, MINT);
        }
    }
    if (t >= 42) emote(BOT, DOTS, t - 42);
}

static void cookie(int x, int y, int bite) {
    // Cut actual bites from the silhouette so the face shows through.
    for (int j = -11; j <= 11; j++)
        for (int i = -11; i <= 11; i++) {
            int r = i * i + j * j;
            if (r > 121 || (bite > 0 && (i - 5) * (i - 5) + (j + 8) * (j + 8) < 60) ||
                (bite > 1 && (i + 6) * (i + 6) + (j + 6) * (j + 6) < 68))
                continue;
            paint(x + i, y + j, 1, 1, r > 90 ? INK : r > 57 ? 0xc1682d : 0xffcf69);
        }
    paint(x - 4, y + 2, 3, 3, 0x85392c);
    paint(x + 4, y + 1, 3, 3, 0x783035);
    paint(x, y + 6, 2, 2, 0x85392c);
    if (bite < 2) paint(x - 6, y - 5, 3, 3, 0x783035);
    if (!bite) paint(x + 2, y - 6, 3, 4, 0x85392c);
}
static void snack(void) {
    int t = show.t, s = show.sub, a = show.gag.from, b = show.gag.to, d = a < b ? 1 : -1;
    int home = DESK_X(a), there = DESK_X(b) - d * 43;
    act(a, t < 29 ? POSE_PEEK : t < 38 ? POSE_NOM : POSE_SHY, d, t, 0, t >= 29 && t < 38 ? wave(3 * t) / 2 : 0);
    act(b, t < 31 ? POSE_TYPE : t < 40 ? POSE_TRACK : POSE_GLARE, -d, t, 0, 0);
    cast();
    // Cookie on a saucer. If the thief is two desks away, send the arm
    // overhead so it never passes across the non-participant's face.
    paint(there - 13, 164, 26, 4, INK);
    paint(there - 14, 163, 28, 3, CREAM);
    int lift = abs(a - b) > 1 ? 90 : 26;
    int k = s - 36, cx = lerp(there, home + d * 4, k, 22), cy = lerp(154, 138, k, 22) - arc(lift, k, 22);
    if (t >= 6 && t < 32) {
        int h = lerp(home + 20 * d, there - 7 * d, s - 12, 24);
        int v = lerp(151, 154, s - 12, 24) - arc(lift, s - 12, 24);
        if (t >= 18) {
            h = cx + d * 7;
            v = cy + 5;
        }
        int bend = lift * abs(h - home) / abs(there - home);
        hand(a, home + 18 * d, 151, h, v, bend);
    }
    if (t < 36) cookie(cx, cy, (t >= 30) + (t >= 33));
    if (t >= 30) {
        for (int i = 0; i < 12; i++) {
            int age = LV_MIN(7, t - 30 - i % 6);
            if (age < 0) continue;
            int xx = home + (i % 2 ? 1 : -1) * (4 + i * age / 3);
            int yy = 138 + (i < 3 ? 3 * i : age * age / 2);
            paint(xx - 1, yy, 4, 4, 0x833e27);
            paint(xx - 1, yy, 3, 3, 0xffcc6c);
        }
        if (t >= 34 && t < 41) emote(b, QUESTION, t - 34);
        if (t >= 41) emote(b, ANGER, t - 41);
    }
}
static void unplug(void) {
    int t = show.t;
    int x = t < 18 ? 155 : t < 34 ? lerp(155, 113, t - 18, 4) : lerp(113, 155, t - 34, 5);
    int y = 150 - arc(16, t - 18, 7) - arc(8, t - 34, 5);
    int lean = lerp(0, 18, t - 7, 8) - lerp(0, 25, t - 18, 5) + lerp(0, 20, t - 33, 6) - lerp(0, 13, t - 39, 5);
    act(FOX, t < 18 ? POSE_PEEK : t < 36 ? POSE_LAUGH : POSE_SHY, 1, t, lean, -arc(6, t - 18, 6));
    act(BOT,
        t < 18   ? POSE_TYPE
        : t < 37 ? POSE_LIGHTS_OUT
        : t < 48 ? POSE_BOOT
                 : POSE_GLARE,
        -1, t < 37 ? t - 18 : t - 37, arc(6, t - 18, 5),
        t < 18   ? 0
        : t < 37 ? lerp(0, 5, t - 18, 5)
                 : 0);
    cast();
    if (t >= 3 && t < 49) {
        // A red two-pin connector and a real length of slack in the cable.
        paint(162, 142, 12, 17, INK);
        paint(164, 144, 8, 13, 0x879eb1);
        for (int i = -1; i <= 1; i += 2)
            paint(164, 149 + 4 * i, 5, 3, INK);
        stroke(132, 166, x - 18, y + 11, 6, INK);
        stroke(x - 18, y + 11, x - 9, y, 6, INK);
        stroke(132, 166, x - 18, y + 11, 2, 0x605477);
        stroke(x - 18, y + 11, x - 9, y, 2, 0x605477);
        if (t >= 6 && t < 44) {
            int hx = t < 18 ? lerp(92, 145, t - 6, 10) : t < 39 ? x - 10 : lerp(145, 92, t - 39, 5);
            hand(FOX, 86 + lean, 151, hx, y, 2);
        }
        for (int i = -1; i <= 1; i += 2)
            paint(x + 6, y + 4 * i - 1, 9, 3, CREAM);
        paint(x - 9, y - 9, 17, 18, INK);
        paint(x - 7, y - 7, 13, 14, 0xe84245);
        paint(x - 6, y - 6, 10, 3, 0xff9470);
        paint(x - 4, y - 2, 2, 7, 0x952d4a);
        paint(x, y - 2, 2, 7, 0x952d4a);
        if (t >= 18) burst(161, 148, t - 18, GOLD);
        if (t >= 37) burst(162, 148, t - 37, MINT);
    }
    if (t >= 26 && t < 35) emote(FOX, LOVE, t - 26);
    if (t >= 47) emote(BOT, ANGER, t - 47);
}
static void tickle(void) {
    int t = show.t;
    int shake = t >= 19 && t < 32 ? wave(3 * t) : 0;
    int toss = arc(16, t - 31, 7);
    act(FOX,
        t < 16   ? POSE_TYPE
        : t < 21 ? POSE_TRACK
        : t < 32 ? POSE_SQUINT
        : t < 40 ? POSE_PANIC
                 : POSE_SHY,
        1, t, shake - toss, t < 32 ? -arc(12, t - 23, 9) : arc(4, t - 31, 6));
    act(JELLY,
        t < 28   ? POSE_PEEK
        : t < 37 ? POSE_LAUGH
        : t < 46 ? POSE_HIT
                 : POSE_LAUGH,
        -1, t < 37 ? t : t - 37, arc(9, t - 37, 8), -abs(wave(t)));
    cast();
    if (t >= 4 && t < 36) {
        // Feather on the tip of a long, arched tentacle.
        int k = t < 20 ? t - 4 : t < 31 ? 16 : LV_MAX(0, 16 - 4 * (t - 31));
        int x = lerp(307, 93, k, 16) + shake, y = lerp(146, 122, k, 16) - arc(71, k, 16) + shake / 2;
        hand(JELLY, 311, 147, x, y, 82 * k / 16);
        stroke(x - 2, y, x - 20, y + 10, 4, INK);
        for (int j = 0; j < 5; j++) {
            int xx = x - 6 - 3 * j, yy = y + 1 + 2 * j + wave(t * 2) / 2;
            stroke(xx + 2, yy - 4, xx - 2, yy + 5, 4, j % 2 ? PINK : 0xd884ea);
        }
        stroke(x - 5, y + 1, x - 22, y + 10, 2, CREAM);
    }
    if (t >= 31) {
        int k = t - 31;
        burst(96, 137, k, CYAN);
        if (k < 6)
            for (int j = -1; j <= 1; j++)
                stroke(95 + k * 6, 136 + j * k * 3, 118 + k * 6, 136 + j * (6 + k * 3), 3, CREAM);
        if (k < 7) {
            int sub = show.sub - 62;
            page(lerp(102, 315, sub, 13), 136 - arc(79, sub, 13), wave(t), false);
        }
        paper_spray(92, 155, k, 1);
        if (t >= 41) bubbles(330, 97, t);
    }
}
void desk_sketch(void) {
    switch (show.gag.kind) {
    case COFFEE:
        coffee();
        break;
    case FISHING:
        fishing();
        break;
    case LASER:
        laser();
        break;
    case BUBBLE:
        prison();
        break;
    case NOTE:
        sticky();
        break;
    case SNACK:
        snack();
        break;
    case UNPLUG:
        unplug();
        break;
    case TICKLE:
        tickle();
        break;
    default:
        cast();
        break;
    }
}
