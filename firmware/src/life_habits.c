// Quiet, character-specific business. Each prop has a wind-up, a reveal
// and time for a reaction before it leaves the desk.
#include "life_art.h"

static void crane(int x, int y, int t) {
    int flap = wave(t * 2);
    stroke(x - 8, y - 1, x - 18, y - 9, 4, INK);
    stroke(x - 8, y - 1, x - 18, y - 9, 2, CREAM);
    stroke(x + 7, y, x + 14, y - 14, 5, INK);
    stroke(x + 7, y, x + 14, y - 14, 3, CREAM);
    paint(x + 13, y - 16, 8, 5, INK);
    paint(x + 14, y - 15, 6, 2, GOLD);
    for (int j = 0; j < 10; j++) {
        paint(x - 12 + j, y - 3 + j, 25 - 2 * j, 1, INK);
        if (j > 0 && j < 9) paint(x - 10 + j, y - 3 + j, 21 - 2 * j, 1, j < 5 ? CREAM : SKYBLUE);
    }
    for (int j = 0; j < 14; j++) {
        int yy = y - 3 - (14 - j) * (12 + flap) / 14;
        paint(x - 9 + j, yy, 2, y - yy, INK);
        if (j > 1 && j < 13) paint(x - 9 + j, yy + 2, 2, LV_MAX(y - yy - 3, 1), j > 8 ? SKYBLUE : CREAM);
    }
}
static void bird(int x, int y, int t, int dir) {
    int k = wave(t * 2);
    stroke(x - 12 * dir, y + 4, x - 3 * dir, y, 5, INK);
    disc(x, y, 9, INK);
    disc(x, y, 7, 0x328bd7);
    disc(x + dir * 2, y + 2, 5, CREAM);
    disc(x + dir * 6, y - 6, 7, INK);
    disc(x + dir * 6, y - 6, 5, CYAN);
    paint(x + dir * 8 - 1, y - 8, 3, 3, INK);
    stroke(x + dir * 11, y - 4, x + dir * 16, y - 4, 3, GOLD);
    stroke(x - dir * 3, y, x - dir * 10, y + k * 2, 7, INK);
    stroke(x - dir * 3, y, x - dir * 10, y + k * 2, 4, SKYBLUE);
}
static void doodle(int x, int y, int t) {
    chip(x - 19, y - 21, 38, 42, CREAM, GOLD);
    if (t >= 5) {
        chip(x - 14, y - 11, 28, 18, SKYBLUE, STEEL);
        chip(x - 11, y - 8, 22, 11, INDIGO, INK);
        paint(x - 1, y - 16, 2, 6, INK);
        disc(x, y - 16, 2, RUBY);
    }
    if (t >= 11) {
        for (int d = -1; d <= 1; d += 2) {
            paint(x + d * 5 - 2, y - 5, 4, 4, MINT);
            paint(x + d * 4 - 3, y + 7, 6, 3, INK);
            stroke(x + d, y + 6, x + d * 7, y + 10, 3, INK);
            paint(x + d * 7, y + 8, 3, 3, INK);
        }
        paint(x - 2, y + 11, 4, 2, RUBY);
    }
    if (t >= 18) love_pixel(x + 10, y - 13, 1, RUBY);
}
static void fox_habit(scene_id_t id, int t) {
    int bob = wave(t * 2) / 2;
    switch (id) {
    case ORIGAMI: {
        int fold = t < 15 ? wave(t * 2) : 0;
        act(FOX, t < 16 ? POSE_FOCUS : t < 27 ? POSE_BLISS : POSE_PEEK, 1, t, 3, t < 15 ? abs(fold) : 0);
        if (involved(BOT) && t >= 6)
            act(BOT, t < 20 ? POSE_GLARE : t < 30 ? POSE_PEEK : POSE_SHY, -1, t, hold_at(t, 6, 28, 6, 5), 0);
        cast();
        if (t < 3 || t >= 36) break;
        int x = 95 + lerp(0, 24, t - 16, 10), y = 154 - lerp(0, 37, t - 14, 9) - arc(21, t - 21, 14);
        if (t < 20) {
            for (int d = -1; d <= 1; d += 2) reach(FOX, x + (11 + fold) * d, y, 3);
            if (t < 10)
                page(x, y - 2, fold, false);
            else if (t < 16)
                plane(x, y, 1, -1, 2, false);
        }
        if (t >= 16) crane(x, y, t);
        if (t >= 10 && t < 18 && involved(BOT)) emote(BOT, ANGER, t - 10);
        if (t >= 24 && t < 32 && involved(BOT)) emote(BOT, DOTS, t - 24);
        sparkles(x, y, t - 17, CYAN);
        break;
    }
    case BIRD: {
        int x = lerp(-15, 98, show.sub, 23) + lerp(0, 75, show.sub - 43, 22);
        int y = lerp(33, 75, t, 12) + wave(t) - lerp(0, 89, t - 21, 9);
        int d = x < 68 ? -1 : 1;
        if (t >= 3)
            act(FOX,
                t < 21   ? POSE_TRACK
                : t < 26 ? POSE_PANIC
                         : POSE_PEEK,
                d, t, LV_CLAMP(-6, (x - 68) / 5, 9) * hold_at(t, 1, 26, 6, 10) / 10, -arc(12, t - 18, 9));
        cast();
        if (t < 31) bird(x, y, t, 1);
        if (t >= 12 && t < 21) love_pixel(48, 87, 1, PINK);
        if (t >= 25 && t < 32) emote(FOX, QUESTION, t - 25);
        break;
    }
    case MUGS:
        act(FOX, t < 24 ? POSE_BLISS : t < 32 ? POSE_PANIC : POSE_PEEK, 1, t, 0, -arc(6, t - 24, 6));
        cast();
        for (int j = 0; j < 4; j++) {
            int age = t - 4 - 5 * j;
            if (age < 0) break;
            int x = lerp(70, 98, age, 5) + wave(t + j) / 2 * (j > 0);
            int y = lerp(147, 158 - 17 * j, age, 5) - arc(17, age, 5) + lerp(0, 79, t - 31, 6);
            if (age < 5) reach(FOX, x - 8, y + 2, 3);
            coffee_cup(x, y, (t + 2 * j) % 15);
        }
        if (t >= 24 && t < 32) emote(FOX, BANG, t - 24);
        break;
    case DOODLE: {
        act(FOX, t < 19 ? POSE_SQUINT : POSE_LAUGH, 1, t, 0, t < 18 ? abs(bob) : -abs(bob));
        cast();
        int r = hold_at(t, 15, 33, 6, 46), x = 103, y = 147 - r;
        if (t >= 3 && t < 39) {
            reach(FOX, x - 13, y + 14, 3);
            doodle(x, y, t);
            if (t < 18) {
                int u = x + wave(t) * 2;
                stroke(u, y + 4, u + 11, y - 22, 5, INK);
                stroke(u, y + 3, u + 11, y - 21, 3, GOLD);
                reach(FOX, u + 7, y - 9, 4);
            }
        }
        sparkles(x, y - 5, t - 20, GOLD);
        break;
    }
    case PAPER_NAP: {
        int r = hold_at(t, 6, 31, 6, 8);
        act(FOX,
            t < 9    ? POSE_SQUINT
            : t < 32 ? POSE_BLISS
            : t < 37 ? POSE_PANIC
                     : POSE_SHY,
            1, t, r / 2, -arc(9, t - 31, 6));
        show.body[FOX].squash = r;
        cast();
        paper_pile(75, 168, hold_at(t, 1, 35, 5, 5));
        if (t >= 12 && t < 31) {
            int k = (t - 12) % 10;
            int x = 100 + k, y = 123 - 3 * k;
            paint(x, y, 10, 2, CREAM);
            stroke(x + 8, y, x + 1, y + 9, 2, CREAM);
            paint(x, y + 9, 10, 2, CREAM);
            bubble(76, 137, 3 + k / 2);
        }
        if (t >= 32 && t < 39) emote(FOX, BANG, t - 32);
        break;
    }
    default: {
        int r = hold_at(t, 6, 27, 6, 10);
        act(FOX, t < 8 ? POSE_PEEK : t < 18 ? POSE_FOCUS : POSE_SHY, t < 16 ? -1 : 1, t, r, 0);
        cast();
        if (t > 2 && t < 33) {
            int x = lerp(81, 37, t - 5, 10), y = 144 - arc(16, t - 5, 10);
            if (t < 19) {
                reach(FOX, x, y + 5, 4);
                biscuit(x, y, 0);
            }
            // Curl a broad cream-tipped tail over the contraband.
            for (int pass = 0; pass < 2; pass++)
                for (int j = 0; j < 11; j++) {
                    int u = 56 - j * 3, v = 156 - arc(16, j, 15) + wave(t + j) / 2;
                    disc(u, v, 5 + arc(6, j, 12) - pass * 2,
                         pass ? (j > 7   ? CREAM
                                 : j > 3 ? 0xff933a
                                         : 0xc74634)
                              : INK);
                }
            if (t >= 18 && t < 29) {
                paint(33, 155, 4, 3, GOLD);
                paint(41, 157, 2, 2, GOLD);
                emote(FOX, DOTS, t - 18);
            }
        }
        break;
    }
    }
}
static void bot_habit(scene_id_t id, int t) {
    int bob = wave(t);
    act(BOT,
        t < 7    ? POSE_PEEK
        : t < 23 ? POSE_FOCUS
        : t < 31 ? POSE_BLISS
                 : POSE_PEEK,
        id == OIL ? -1 : 1, t, 0, id == OIL && t < 18 ? bob / 2 : 0);
    cast();
    switch (id) {
    case ROBOT: {
        int x = 259 + lerp(0, 28, t - 24, 10), y = 151 - arc(22, t - 24, 10);
        if (t >= 3 && t < 38) {
            if (t < 20) {
                reach(BOT, x - 9, y - 8 + bob * 2, 3);
                stroke(x - 7, y - 10 + bob, x + 6, y - 25 + bob, 4, INK);
                stroke(x - 7, y - 10 + bob, x + 6, y - 25 + bob, 2, GOLD);
            }
            bot_pal(x, y, t, t >= 19);
            sparkles(x, y - 14, t - 17, MINT);
            if (t >= 26 && t < 35) love_pixel(x, y - 25, 1, PINK);
        }
        break;
    }
    case ALIGN:
        for (int i = 0; i < 3; i++) {
            int progress = lerp(0, 100, t - 4 - 6 * i, 5);
            int x = lerp(209 + i * 19, 222 + i * 14, progress, 100), y = lerp(i == 1 ? 146 : 161, 157, progress, 100);
            if (progress && progress < 100) reach(BOT, x, y - 6, 6);
            chip(x - 6, y - 6, 13, 13, i == 0 ? RUBY : i == 1 ? SKYBLUE : GOLD, CREAM);
            if (t >= 22 && t < 31) paint(x - 7, y - 11, 14, 1, MINT);
        }
        sparkles(232, 143, t - 22, MINT);
        break;
    case OIL: {
        int x = 162, y = 145 + (t < 19 ? wave(2 * t) : 0);
        reach(BOT, x - 11, y - 6, 4);
        disc(x, y, 10, INK);
        disc(x, y, 7, SKYBLUE);
        disc(x, y, 4, STEEL);
        if (t < 15 && t % 6 < 4)
            for (int i = 0; i < 3; i++) paint(x - 17 + i * 5, 119 + 4 * i, 3, 6, SALMON);
        if (t >= 6 && t < 29) {
            int px = x - 19, py = 112 + arc(4, t - 9, 6);
            reach(BOT, px - 4, py + 4, 8);
            chip(px - 10, py - 7, 21, 18, RUBY, SALMON);
            paint(px - 3, py - 12, 6, 6, STEEL);
            stroke(px + 8, py, px + 19, py - 4, 4, INK);
            stroke(px + 8, py, px + 19, py - 4, 2, CREAM);
            if (t >= 12 && t < 20) disc(x, py + lerp(0, 27, t - 12, 8), 3, GOLD);
        }
        sparkles(x, y, t - 19, MINT);
        break;
    }
    case KEYBOARD:
        if (t > 2 && t < 34) {
            int y = 151 - arc(7, t - 15, 7);
            chip(164, y, 72, 16, STEEL, SKYBLUE);
            for (int i = 0; i < 9; i++) {
                int dy = lerp(-21, 0, t - i - 7, 4);
                if (t < i + 7) dy = 0;
                chip(167 + i * 7, y + 1 + dy, 8, 10, t >= i + 7 ? ((t / 2 + i) % 2 ? MINT : PINK) : 0x70869a, CREAM);
            }
            int u = lerp(168, 232, t - 3, 16);
            if (t < 19) {
                reach(BOT, u, 140, 7);
                paint(u - 1, 141, 3, 9, GOLD);
            }
            sparkles(200, 146, t - 18, MINT);
        }
        break;
    case PADDLE: {
        if (t < 4 || t >= 37) break;
        int k = (t - 4) % 14;
        int x = 200 - 2, y = 124 + ((show.frame + 12) % 24 > 15) * 3;
        paint(x - 23, y - 8, 48, 18, 0x0b1827);
        for (int i = -3; i <= 3; i++) paint(x, y + i * 2, 1, 1, STEEL);
        paint(x - 20, y - 3 + bob, 3, 7, MINT);
        paint(x + 18, y - 3 - bob, 3, 7, PINK);
        paint(x - 16 + (k < 7 ? k : 14 - k) * 4, y + wave(t * 2), 4, 4, CREAM);
        if (t >= 26) emote(BOT, LOVE, t - 26);
        break;
    }
    case MEASURE: {
        int x = 154, y = 144, r = hold_at(t, 3, 24, 6, 78);
        if (r) {
            reach(BOT, x, y, 4);
            reach(BOT, x + r, y, 4);
            chip(x, y - 6, r + 5, 14, GOLD, CREAM);
            for (int i = 2; i < r; i += 4) paint(x + i, y - 4, 1, (i - 2) % 12 ? 3 : 7, INK);
            chip(x + r - 5, y - 10, 17, 19, STEEL, SKYBLUE);
            if (t > 11 && t < 24) emote(BOT, QUESTION, t - 11);
        }
        break;
    }
    default:
        break;
    }
}

static void jelly_habit(scene_id_t id, int t) {
    int shift = hold_at(t, 4, 33, 6, 9);
    if (id == INVERT) {
        int spin = LV_CLAMP(0, (t - 7) / 3, 2) + LV_CLAMP(0, (t - 27) / 3, 2);
        act(JELLY, spin == 2 ? POSE_SQUINT : POSE_PANIC, -1, t, 0, -2 * shift + wave(t));
        show.body[JELLY].turn = spin % 4;
        cast();
        if (spin == 2) {
            bubbles(299, 135, t);
            if (t >= 20) emote(JELLY, IDEA, t - 20);
        }
        return;
    }
    if (id == GRAVITY) {
        int lift = hold_at(t, 8, 27, 6, 56);
        act(JELLY, t < 8 ? POSE_FOCUS : t < 28 ? POSE_PANIC : POSE_HIT, -1, t, wave(t), -lift + arc(7, t - 33, 6));
        cast();
        if (t >= 4 && t < 39) {
            for (int i = 0; i < 3; i++) {
                int x = i == 1 ? 373 : 288 + 9 * i;
                int y = 151 - hold_at(t, 3 + i * 2, 25 + i * 2, 7, 45 + i * 9) + wave(t + 4 * i);
                if (i == 0) page(x, y, wave(t), false);
                if (i == 1) biscuit(x, y, 0);
                if (i == 2) chip(x - 6, y - 6, 13, 13, PINK, CREAM);
            }
            if (t >= 15 && t <= 24) emote(JELLY, BANG, t - 15);
            burst(331, 151, t - 33, CYAN);
        }
        return;
    }
    act(JELLY,
        t < 8                  ? POSE_PEEK
        : id == TWIN && t < 29 ? POSE_PANIC
        : t < 17               ? POSE_TRACK
                               : POSE_BLISS,
        -1, t, id == TWIN ? shift : 0, -shift + wave(t));
    cast();
    if (id == SHINY) {
        for (int j = 0; j < 3; j++) {
            int k = t - j * 5 - 2;
            if (k < 0 || t >= 35) continue;
            int x = lerp(258 + j * 12, 297 + j * 11, k, 11), y = lerp(95 + j * 11, 156, k, 11) - arc(13, k, 11);
            if (k < 10) reach(JELLY, x + 3, y + 3, 9);
            for (int i = 0; i < 9; i++) {
                int w = 9 - abs(3 - i);
                paint(x - w, y - 7 + 2 * i, 2 * w + 1, 2, INK);
                if (i > 0 && i < 8)
                    paint(x - w + 2, y - 7 + 2 * i, 2 * w - 3, 2,
                          i < 3    ? CREAM
                          : j == 0 ? CYAN
                          : j == 1 ? PINK
                                   : GOLD);
            }
            star(x - 5, y - 6, 3 + wave(t + j) / 2, CREAM);
        }
        if (t >= 21 && t < 32) emote(JELLY, LOVE, t - 21);
    } else if (id == MOON) {
        int x = 306, y = 42;
        disc(x, y, 15, INK);
        disc(x, y, 13, 0xffeda8);
        disc(x + 6, y - 4, 10, 0x524470);
        paint(x - 9, y - 3, 3, 4, INK);
        if (t >= 8 && t < 33) {
            int k = (t - 8) % 12;
            int q = t < 20 ? k : 11 - k;
            int px = lerp(318, x, q, 11), py = lerp(101, y + 19, q, 11);
            if (t < 20)
                bubble(px, py, 4 + k % 3);
            else
                love_pixel(px, py, 1, PINK);
            for (int j = 0; j < 3; j++) paint(x + 19 + j * 5, y - 2 - j * 2, 2, (t + j) % 4 + 3, GOLD);
        }
        if (t >= 30 && t < 39) emote(JELLY, LOVE, t - 30);
    } else if (id == TWIN) {
        int k = hold_at(t, 8, 28, 6, 53);
        if (k) {
            int x = 331 - k, y = 127 - wave(t);
            little(JELLY, x, y, t < 21 ? POSE_PEEK : POSE_LAUGH, t, 2);
            sparkle_pal(x - 12, y + 22, t);
            if (t >= 17 && t < 26) emote(JELLY, QUESTION, t - 17);
        }
        burst(303, 119, t - 9, CYAN);
        burst(306, 119, t - 32, PINK);
    } else if (id == ADOPT) {
        int x = lerp(265, 302, t - 4, 14) + wave(t);
        int y = lerp(27, 123, t - 4, 14) - arc(14, t - 19, 10) + wave(t + 3);
        if (t >= 14 && t <= 35) reach(JELLY, x, y + 11, 5);
        if (t >= 4 && t < 39) {
            sparkle_pal(x, y - lerp(0, 115, t - 31, 7), t);
            if (t >= 18 && t <= 30) love_pixel(344, 75 - wave(t), 2, PINK);
        }
    }
}
void life_habit(void) {
    scene_id_t id = life.now.id;
    if (id <= TAIL_STASH)
        fox_habit(id, show.t);
    else if (id <= MEASURE)
        bot_habit(id, show.t);
    else
        jelly_habit(id, show.t);
}
