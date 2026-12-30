#include "life_art.h"

static void breakfast(moment_t m) {
    int t = show.t;
    for (int i = 0; i < 3; i++)
        if (involved(i)) {
            int phase = t - 2 * i;
            int drop = lerp(49, 0, phase, 10);
            act(i,
                phase < 14   ? POSE_SQUINT
                : phase < 26 ? POSE_PEEK
                             : POSE_BLISS,
                side(i), t, 0, drop - arc(7, phase - 9, 8));
        }
    cast();
    if (t >= 5 && t < 22 && involved(FOX)) reach(FOX, 119, 82 + arc(26, t - 4, 18), 5);
    int who = m.a, x = DESK_X(who) + side(who) * 37;
    if (t >= 15 && t < 44) {
        int y = lerp(197, 159, t - 15, 5) + lerp(0, 42, t - 38, 6);
        int u = x + side(who) * 22;
        reach(who, x, y - 14, 3);
        chip(x - 12, y - 31, 25, 33, STEEL, SKYBLUE);
        chip(x - 9, y - 25, 19, 18, 0x562a36, 0xb87845);
        paint(x + side(who) * 6 - 8, y - 26, 22, 6, INK);
        paint(u - 8, y - 22, 12, 3, STEEL);
        if (t > 20 && t < 32) paint(u - 2, y - 23, 3, 18, AMBER);
        coffee_cup(u, y, t > 26 ? t % 15 : 0);
        if (t > 29 && t < 38) emote(who, LOVE, t - 29);
    }
}
static void fries(int x, int y, int n) {
    for (int i = 0; i < n; i++) {
        int px = x - 9 + 4 * i;
        stroke(px, y, px + i - 2, y - 13 - i % 3 * 3, 4, INK);
        stroke(px, y, px + i - 2, y - 13 - i % 3 * 3, 2, GOLD);
    }
    chip(x - 13, y - 4, 26, 17, RUBY, SALMON);
    paint(x - 4, y + 2, 8, 3, CREAM);
}
static void lunch(moment_t m) {
    int a = m.a, b = m.b, d = sign_to(a, b), t = show.t, k = show.sub - 23;
    bool thief = m.id == FRIES;
    int xa = DESK_X(a) + d * 31, xb = DESK_X(b) - d * 31;
    act(a,
        t < 9             ? POSE_PEEK
        : thief && t < 24 ? POSE_SHY
        : t < 26          ? POSE_TRACK
                          : POSE_NOM,
        d, t, d * arc(8, t - 10, 14), 0);
    if (!thief || t > 21)
        act(b,
            t < 12   ? POSE_PEEK
            : t < 25 ? POSE_TRACK
            : thief  ? POSE_GLARE
                     : POSE_BLISS,
            -d, t, 0, -arc(6, t - 22, 7));
    cast();
    if (t < 4 || t > 39) return;
    int x = lerp(xb, xa, k, 25);
    int height = abs(a - b) == 2 ? 79 : 44;
    if (thief) {
        int v = lerp(0, 100, t - 4, 7) - lerp(0, 100, t - 13, 11);
        x = lerp(xa, xb, v, 100);
        int y = 144 - arc(height / 2, t - 13, 11);
        if (t < 29) reach(a, x, y, height / 3);
        fries(xb, 151, t < 13 ? 5 : 4);
        if (t > 11 && t < 32) {
            int u = x + lerp(0, -20 * d, t - 24, 7);
            stroke(u, y - 10, u + d * 5, y + 3, 6, INK);
            stroke(u, y - 10, u + d * 5, y + 3, 3, GOLD);
        }
        if (t > 23 && t < 34) emote(b, ANGER, t - 24);
        if (t > 29 && t < 37) emote(a, DOTS, t - 29);
    } else {
        int y = 145 - arc(height, k, 25);
        if (t < 32) {
            reach(a, xa, 149, 3);
            reach(b, xb, 149, 3);
            biscuit(x, y, t > 29 ? 1 : 0);
            fries(lerp(xa, xb, k, 25), y - 7 - arc(25, k, 25), 5);
        }
        if (t > 26 && t < 38) {
            emote(a, LOVE, t - 26);
            emote(b, LOVE, t - 26);
        }
    }
}
static void blanket(int i, int t) {
    int x = actor_x(i), y = actor_y(i) + 24;
    int r = hold_at(t, 3 + i, 36, 6, 13);
    if (!r) return;
    chip(x - 34, y + 10 - r, 68, r + 5, i == FOX ? 0xb54459 : i == BOT ? 0x2b868c : 0x7140a4, trim(i));
    for (int k = 0; k < 7; k++) {
        paint(x - 30 + k * 9, y + 13 - r, 3, r, trim(i));
        if (k % 2) paint(x - 29 + k * 9, y + 9, 5, 3, CREAM);
    }
    int u = x + 14 * side(i), v = actor_y(i) - 25 - r / 2 + wave(t) / 2;
    for (int j = 0; j < 12; j++) {
        int w = j + 3;
        paint(u - w, v + j, 2 * w + 1, 1, INK);
        if (j > 0) paint(u - w + 2, v + j, 2 * w - 3, 1, j % 5 ? trim(i) : CREAM);
    }
    paint(u - 14, v + 11, 29, 4, CREAM);
    disc(u + 1, v - 1, 4, CREAM);
}
static void routine(moment_t m) {
    int t = show.t, a = m.a;
    for (int i = 0; i < 3; i++)
        if (involved(i)) {
            int d = side(i);
            int k = (t + 3 * i) % 14;
            if (m.id == SUNSET) act(i, t < 26 ? POSE_FOCUS : POSE_BLISS, d, t, d * arc(5, k, 12), 0);
            if (m.id == BLANKETS) act(i, t < 9 ? POSE_SQUINT : POSE_BLISS, d, t, 0, hold_at(t, 6, 36, 6, 3));
            if (m.id == STACKS) act(i, POSE_FOCUS, d, t, 0, abs(wave(t * 2 + i)) / 2);
        }
    if (m.id == TOYS) act(a, t < 22 ? POSE_TRACK : POSE_NOM, side(a), t, 0, -arc(6, t - 21, 7));
    cast();
    for (int i = 0; i < 3; i++)
        if (involved(i)) {
            int d = side(i), x = DESK_X(i) + d * 52;
            if (m.id == BLANKETS) blanket(i, t);
            if (m.id == STACKS || m.id == SUNSET) {
                bool clean = m.id == SUNSET;
                int height = clean ? LV_CLAMP(0, 6 - (t - 5) / 4, 6) : hold_at(t, 3, 31, 7, 6);
                int k = (t + 3 * i) % 9;
                paper_pile(x, 159, height);
                if (t > 4 && t < 29) {
                    int u = x - d * (clean ? k : 8 - k) * 4;
                    int y = 147 - height * 4 - arc(14, k, 8);
                    reach(i, u, y + 9, 2);
                    page(u, y, wave(k), false);
                }
                if (clean && t > 25 && t < 35) sparkles(x, 146, t - 25, GOLD);
            }
        }
    if (m.id == TOYS && t >= 4 && t < 39) {
        int d = side(a), x = actor_x(a) + d * 42, y = 123 + arc(32, t % 12, 12);
        int u = actor_x(a) - d * (32 - hold_at(t, 19, 29, 6, 23));
        reach(a, x, 114, 5);
        stroke(x, 114, x, y, 2, CREAM);
        disc(x, y, 10, INK);
        disc(x, y, 8, RUBY);
        disc(x, y, 4, GOLD);
        paint(x + wave(t), y - 2, 3, 3, CREAM);
        reach(a, u, 151, 4);
        coffee_cup(u, 152 - hold_at(t, 19, 29, 6, 13), t % 15);
    }
}
static void paranormal(moment_t m) {
    int t = show.t, x = lerp(59, 339, t - 10, 35), y = 82 + wave(t / 2);
    for (int i = 0; i < 3; i++)
        if (involved(i) && t >= 10)
            act(i,
                t < 18   ? POSE_PEEK
                : t < 40 ? POSE_PANIC
                         : POSE_SQUINT,
                sign_to(DESK_X(i), x), t, 0, -arc(6, t - 12 - 5 * i, 8));
    cast();
    if (t < 8 || t >= 51) return;
    int u = lerp(0, 17, t - 8, 6) - lerp(0, 17, t - 44, 6);
    if (u > 1) {
        disc(x, y, u, 0x8e95e8);
        disc(x, y, u - 2, 0xc6fffa);
        paint(x - u + 1, y, 2 * u - 1, u, 0xc6fffa);
        for (int j = -1; j <= 1; j++) {
            disc(x + u * j * 2 / 3, y + u + wave(t + j * 3) / 2, u / 3, 0xc6fffa);
            if (j && u > 8) paint(x + j * 6 - 2, y - 4, 4, 7, INDIGO);
        }
        if (u > 9) {
            paint(x - 3, y + 5, 6, 3, INDIGO);
            love_pixel(x + 12, y - 14, 1, PINK);
        }
        page(x - 14, y + 30, wave(t), false);
    }
    if (t >= 25 && t < 33) emote(m.a, BANG, t - 25);
}
static void weather_reaction(moment_t m) {
    int t = show.t;
    if (m.id == RAIN) {
        act(BOT, t < 11 ? POSE_PEEK : t < 25 ? POSE_FOCUS : POSE_BLISS, 1, t, 0, 0);
        cast();
        int r = hold_at(t, 6, 30, 6, 46);
        if (!r) return;
        int x = 219, y = 140 - r;
        reach(BOT, x + 14, 135, 4);
        stroke(x + 14, 135, x + 14, 118, 5, INK);
        stroke(x + 14, 118, x, y - 8, 5, INK);
        stroke(x + 14, 135, x + 14, 118, 2, CREAM);
        stroke(x + 14, 118, x, y - 8, 2, CREAM);
        for (int i = -r; i <= r; i++) {
            int h = (r * r - i * i) * 23 / (r * r);
            paint(x + i, y - h, 1, h + 4, INK);
            if (h > 2) paint(x + i, y - h + 2, 1, h + 1 - abs(i % 15 - 7) / 5, abs(i) > r / 2 ? 0xd34661 : 0xff8457);
        }
        for (int d = -1; d <= 1; d += 2) {
            paint(x + d * r, y, 2, 5, CYAN);
            paint(x + d * r, y + 7 + t % 5 * 2, 2, 4, CREAM);
        }
        if (t >= 19 && t < 29) emote(BOT, DOTS, t - 19);
    } else if (m.id == THUNDER) {
        act(FOX, t < 12 ? POSE_PEEK : t < 25 ? POSE_PANIC : POSE_SHY, 1, t, 0, -arc(24, t - 12, 9));
        cast();
        if (t >= 14 && t < 23) emote(FOX, BANG, t - 14);
        if (t >= 21 && t < 32)
            for (int i = 0; i < 3; i++) paint(98 + 5 * i, 106 + (t + i) % 4 * 2, 3, 7, SKYBLUE);
    } else if (m.id == SNOW) {
        act(JELLY, t < 21 ? POSE_TRACK : t < 31 ? POSE_BLISS : POSE_PANIC, -1, t, -6, -arc(8, t - 12, 16));
        cast();
        if (t >= 5 && t < 35) {
            int x = 286 + wave(t), y = lerp(42, 118, t - 5, 18);
            reach(JELLY, x, lerp(157, 125, t - 9, 10), 7);
            if (t < 31) {
                for (int i = -1; i <= 1; i++) stroke(x - 7 * i, y - 7, x + 7 * i, y + 7, 2, CREAM);
                stroke(x - 9, y, x + 9, y, 2, CREAM);
            } else
                disc(x, y + t - 32, 3, CYAN);
            sparkles(x, y, t - 22, CYAN);
        }
        if (t >= 31 && t < 39) emote(JELLY, QUESTION, t - 31);
    } else {
        int a = m.a;
        act(a, t < 16 ? POSE_TRACK : t < 28 ? POSE_SQUINT : POSE_BLISS, side(a), t, 0, -arc(5, t - 21, 6));
        cast();
        if (t >= 4 && t < 36)
            for (int k = 0; k < 5; k++) {
                int x = DESK_X(a) + wave(t + k) * 2 + 6 * k - 12,
                    y = lerp(38, 95 - k, t - 4 - 2 * k, 13) + lerp(0, 90, t - 28, 8);
                int u = x + wave(t);
                stroke(x - 4, y, u + 5, y - 5, 6, INK);
                stroke(x - 4, y, u + 5, y - 5, 4, k % 2 ? SALMON : GOLD);
                stroke(x - 5, y + 1, u + 2, y - 4, 1, AMBER);
            }
    }
}
void life_day(void) {
    moment_t m = life.now;
    if (m.id == ARRIVAL)
        breakfast(m);
    else if (m.id == LUNCH || m.id == FRIES)
        lunch(m);
    else if (m.id == GHOST)
        paranormal(m);
    else if (m.id >= RAIN)
        weather_reaction(m);
    else
        routine(m);
}
