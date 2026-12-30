// These small, unprompted cues use real readings only. Larger versions
// in the theatre are isolated from the director, readings and counters.
#include "life_art.h"

static void extra_arms(int t, int extension) {
    int x = actor_x(BOT), y = actor_y(BOT);
    for (int d = -1; d <= 1; d += 2) {
        int u = x + d * (26 + extension), v = y - 2 + wave(t * 3 + 4 * d);
        chip(u - 12, y + 8, 25, 10, STEEL, SKYBLUE);
        for (int k = 0; k < 4; k++) paint(u - 9 + k * 5, y + 11 + (t + k) % 2, 4, 3, k == (t / 2) % 4 ? MINT : CREAM);
        hand(BOT, x + d * 22, y + 13, u, v + 4, 4);
        if (extension > 14) hand(BOT, x + d * 14, y + 19, x + d * (9 + wave(t)), y + 22 + wave(t * 2 + 4 * d), 2);
    }
}
static void ration(int i, int x, int y, int t) {
    unsigned c = trim(i);
    if (i == BOT) {
        paint(x - 4, y - 15, 8, 5, INK);
        chip(x - 10, y - 12, 20, 26, STEEL, CREAM);
        paint(x - 7, y - 9, 14, 19, INK);
        paint(x - 5, y + 4, 10, 4, RUBY);
        if (t % 10 < 6) paint(x - 2, y - 7, 4, 8, GOLD);
    } else if (i == FOX) {
        chip(x - 2, y - 6, 17, 14, AMBER, CREAM);
        chip(x - 11, y - 10, 21, 23, 0xbf5842, CREAM);
        paint(x - 8, y - 6, 15, 15, 0x602932);
        paint(x - 6, y + 5, 11, 3, GOLD);
        if (t < 22) paint(x + 4, y - 18 + t % 9, 3, 4, SALMON);
    } else {
        chip(x - 6, y - 16, 12, 12, 0x643e88, CREAM);
        disc(x, y + 3, 12, INK);
        disc(x, y + 3, 10, 0x664d91);
        paint(x - 7, y + 7, 15, 4, c);
        paint(x - 7, y, 2, 5, CREAM);
        paint(x - 6, y - 15, 13, 2, 0xebaf67);
    }
}
static void score(int who, int t, int n) {
    int x = actor_x(who), y = 115 - hold_at(t, 5 + who, 34, 6, 37) + wave(t);
    reach(who, x + 18, y + 15, 4);
    chip(x - 23, y - 15, 46, 30, 0x363054, trim(who));
    number(x, y + 1, n, 4, CREAM);
    for (int d = -1; d <= 1; d += 2) star(x + d * 28, y, 3, GOLD);
}
void life_work(void) {
    int t = show.t, a = life.now.a, b = life.now.b;
    scene_id_t id = life.now.id;
    switch (id) {
    case MANY_HANDS:
        act(BOT, t < 26 ? POSE_TYPE : POSE_BLISS, 1, t, 0, 0);
        cast();
        extra_arms(t, hold_at(t, 2, 29, 5, 21));
        break;
    case BIG_JOB: {
        int n = life.now.detail;
        act(FOX, t < 16 ? POSE_TYPE : t < 27 ? POSE_PEEK : POSE_SQUINT, 1, t, 0, 0);
        cast();
        paper_pile(112, 145, hold_at(t, 1, 30, 8, n));
        if (t > 9 && t < 26) {
            int k = (t - 9) % 9, x = 85 + 3 * k, y = 138 - n * 4 - arc(18, k, 9);
            reach(FOX, x, y + 6, 3);
            page(x, y, wave(t), false);
        }
        if (t > 22 && t < 31) emote(FOX, DOTS, t - 22);
        break;
    }
    case WIN_STREAK:
        for (int i = 0; i < 3; i++)
            if (involved(i))
                act(i, i == a ? (t < 14 ? POSE_SHY : POSE_DANCE) : POSE_LAUGH, sign_to(i, a), t, 0,
                    -arc(i == a ? 14 : 6, (t + i * 3) % 14, 11));
        cast();
        if (t > 4 && t < 40) {
            for (int i = 0; i < 3; i++)
                if (i != a && involved(i)) score(i, t, life.now.detail);
            if (t > 15 && t < 33) emote(a, LOVE, t - 15);
            for (int j = 0; j < 20; j++) {
                int x = DESK_X(a) - 51 + (j * 61) % 102;
                paint(x, 51 + (j * 13 + 4 * t) % 89, 3, 4, trim(j % 3));
            }
        }
        break;
    case RESERVES:
        for (int i = 0; i < 3; i++)
            if (involved(i))
                act(i, t < 10 ? POSE_PEEK : t < 21 ? POSE_SQUINT : t < 29 ? POSE_NOM : POSE_SHY, side(i), t, 0, 0);
        cast();
        for (int i = 0; i < 3; i++)
            if (involved(i) && t > 4 && t < 35) {
                int x = actor_x(i) + side(i) * (34 - hold_at(t, 14, 24, 5, 24)), y = 143 - arc(7, t - 13, 9);
                reach(i, x + side(i) * 8, y + 6, 4);
                ration(i, x, y, t);
                if (t >= 28) emote(i, DOTS, t - 28);
            }
        break;
    case SYNC:
        for (int i = 0; i < 3; i++) {
            bool pause = t >= 19 && t < 34;
            act(i, pause ? POSE_PEEK : POSE_TYPE, t < 25 ? side(i) : -side(i), t, 0, pause ? 0 : wave(t * 3) / 2);
            show.body[i].av->frame = show.frame;
        }
        cast();
        for (int i = 0; i < 3; i++) {
            if (t >= 19 && t < 34) {
                if (t >= 21 + i * 2) emote(i, DOTS, t - 21 - i * 2);
            } else {
                int x = actor_x(i);
                chip(x - 25, 155, 50, 13, STEEL, SKYBLUE);
                for (int k = 0; k < 7; k++)
                    paint(x - 21 + k * 6, 159 + (k + t) % 2, 4, 4, (k + 2 * t) % 7 ? CREAM : trim(i));
                for (int d = -1; d <= 1; d += 2) reach(i, x + 12 * d, 148 + wave(t * 4) * d, 3);
            }
        }
        break;
    case PEEK: {
        int d = sign_to(a, b), lean = hold_at(t, 3, 24, 8, 24);
        act(a, t < 24 ? POSE_PEEK : POSE_SHY, d, t, d * lean, -lean / 3);
        if (t > 17 && t < 27) act(b, POSE_PEEK, -d, t, 0, 0);
        cast();
        if (t > 10 && t < 19) emote(a, QUESTION, t - 10);
        if (t > 20 && t < 31) emote(b, DOTS, t - 20);
        break;
    }
    default:
        cast();
        break;
    }
}
void life_ambient(void) {
    const work_signals_t *w = &life.signals;
    int t = show.frame % 3600;
    if (w->jobs >= 2) extra_arms(t, 16);
    if (w->papers > 0) paper_pile(115, 144, w->papers);
    for (int i = 0; i < 3; i++) {
        if (!(w->low & SEAT(i))) continue;
        int k = (t + 51 * i) % 171;
        if (k >= 16) continue;
        int x = DESK_X(i) + side(i) * 42, y = 124 - arc(4, k, 16);
        chip(x - 5, y - 8, 11, 17, INDIGO, trim(i));
        paint(x - 2, y - 4, 5, 5, 0xff9469);
        paint(x - 2, y + 3, 5, 2, 0xff9469);
    }
}
static void laser(int t) {
    int k = show.frame % 42;
    int x = life.laser_x, y = life.laser_y;
    if (rehearsing()) {
        x = lerp(103, 272, t - 3, 11) - lerp(0, 182, t - 14, 6);
        y = 124 - arc(31, t - 4, 9);
    }
    int d = x >= DESK_X(FOX) ? 1 : -1;
    int r = hold_at(t, 1, 13, 6, 100);
    int target = LV_CLAMP(38, x - d * 32, 360);
    int tx = lerp(DESK_X(FOX), target, r, 100);
    int ty = lerp(129, LV_CLAMP(76, y + 16, 135), r, 100) - arc(12, t - 3, 7);
    act(FOX, t < 4 ? POSE_TRACK : t < 15 ? POSE_PANIC : POSE_SHY, d, t, tx - DESK_X(FOX), ty - 129);
    cast();
    if (t < 16) {
        int u = lerp(tx + d * 18, x, r, 100), v = lerp(ty + 15, LV_CLAMP(56, y + 7, 160), r, 100);
        if (t >= 3) reach(FOX, u, v + wave(k), 6);
        disc(x, y, 7, 0xb12850);
        disc(x, y, 5, 0xff2740);
        disc(x, y, 2, CREAM);
        for (int j = -1; j <= 1; j += 2) paint(x + 9 * j, y - 1, 2, 3, SALMON);
    }
    if (t > 14 && t < 21) emote(FOX, QUESTION, t - 14);
}
void life_play(void) {
    int a = life.now.a, t = show.t;
    if (life.now.id == DOT) {
        laser(t);
        return;
    }
    if (life.now.id == TREAT) {
        int goal = DESK_X(a), start = rehearsing() ? goal + 35 : life.food_x;
        int x = lerp(start, goal + side(a) * 12, show.sub, 33);
        int y = lerp(12, 138, show.sub * show.sub, 32 * 32);
        if (t > 16) y = 138;
        act(a, t < 17 ? POSE_TRACK : POSE_NOM, sign_to(goal, start), t, 0, -arc(9, t - 11, 8));
        cast();
        if (t >= 11 && t < 24) reach(a, x + side(a) * 10, 145, 4);
        biscuit(x, y, LV_CLAMP(0, (t - 17) / 3, 3));
        if (t >= 19 && t < 28) {
            emote(a, LOVE, t - 19);
            paint(x - 5, 148 + t % 4, 3, 3, GOLD);
            paint(x + 6, 152, 2, 2, GOLD);
        }
        return;
    }
    bool caught = life.now.id == BUSTED;
    int level = rehearsing() ? 1 + t / 7 : life.now.detail;
    for (int i = 0; i < 3; i++)
        if (involved(i)) {
            int k = t - 2 * abs(i - a);
            if (k < 0) continue;
            int pose = caught       ? (k < 8    ? POSE_PANIC
                                       : k < 16 ? POSE_SHY
                                                : POSE_FOCUS)
                       : level > 2  ? POSE_GLARE
                       : level == 2 ? POSE_SQUINT
                                    : POSE_PEEK;
            act(i, pose, i == a ? side(i) : sign_to(i, a), t, 0, -arc(caught ? 11 : 4, k, 7));
        }
    cast();
    for (int i = 0; i < 3; i++)
        if (involved(i)) {
            if (caught && t >= 14 && t < 27) {
                int x = DESK_X(i);
                for (int d = -1; d <= 1; d += 2) reach(i, x + 10 * d, 149 + wave(t * 3 + i) * d, 3);
            }
            if (i == a && t > 4 && t < 20)
                emote(i, caught ? BANG : level > 2 ? ANGER : level == 2 ? DOTS : QUESTION, t - 4);
        }
    if (!caught && t < 15) {
        int x = DESK_X(a), y = 46;
        for (int i = 0; i < 2; i++) {
            int k = t - i * 4;
            if (k > 0 && k < 9) {
                for (int d = -1; d <= 1; d += 2) {
                    int r = 9 + k * 3;
                    stroke(x + d * r, y - 6, x + d * (r + 4), y, 3, GOLD);
                    stroke(x + d * (r + 4), y, x + d * r, y + 6, 3, CREAM);
                }
            }
        }
    }
    if (caught && t < 10) {
        int x = DESK_X(a) + side(a) * 27;
        biscuit(x, 143 + lerp(0, 55, t - 3, 6), 1);
    }
}
