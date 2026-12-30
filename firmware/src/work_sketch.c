// Props are bound to this desk's real task, including a borrowed seat.
// Keep all motion on the existing 400 x 180 stage and clear it via its span masks.
#include "sketch.h"
#include "decor.h"
#include "life.h"
#include "rewards.h"

static int cues_now[AI_COUNT], styles[AI_COUNT], age, season, weather, build, due;
static bool enabled, preview;
static uint32_t clock_tick;

void work_sync(const state_t *s) {
    preview = false;
    enabled = s->plus;
    if (!enabled) return;
    age = cat_level(s->wins[0] + s->wins[1] + s->wins[2]);
    season = s->season;
    weather = s->weather;
    build = s->build.status;
    due = s->due;
    for (int i = 0; i < AI_COUNT; i++) {
        const office_seat_t *seat = &s->seats[i];
        int level = reward_level(s->wins[i]);
        int option = s->styles[i];
        styles[i] = seat->route && seat->provider != i ? 0 : option >= 1 && option <= level + 1 ? option : level + 1;
        int m = seat->route ? seat->mood : s->ai[i].mood;
        int op = s->tasks[i].op;
        cues_now[i] = m == MOOD_WAITING                                       ? OP_ASK
                      : m == MOOD_IDLE && op == OP_FAILED                     ? OP_FAILED
                      : m == MOOD_WORKING && op >= OP_READ && op <= OP_SEARCH ? op
                                                                              : OP_NONE;
    }
}
void work_time(uint32_t tick) {
    clock_tick = tick;
}
void work_examples(int group) {
    preview = true;
    const int examples[2][3] = {{OP_READ, OP_WRITE, OP_TEST}, {OP_SEARCH, OP_FAILED, OP_ASK}};
    for (int i = 0; i < AI_COUNT; i++) cues_now[i] = examples[group][i];
}
bool work_previewing(void) {
    return enabled && preview;
}
int office_cat_age(void) {
    return enabled ? age : -1;
}
int office_weather(void) {
    return enabled ? weather : 0;
}
int work_op(int who) {
    return enabled ? cues_now[who] : OP_NONE;
}

void work_poses(void) {
    if (!enabled) return;
    for (int i = 0; i < AI_COUNT; i++) {
        if (show.absent & SEAT(i)) continue;
        int t = (show.frame + 7 * i) % 240;
        switch (cues_now[i]) {
        case OP_READ:
            act(i, t % 22 < 5 ? POSE_PEEK : POSE_FOCUS, t % 22 < 11 ? -1 : 1, t, 0, t % 6 == 0);
            break;
        case OP_WRITE:
            act(i, POSE_TYPE, 1, t, 0, (t % 4 == 0));
            break;
        case OP_TEST:
            act(i, t % 24 < 4 ? POSE_PEEK : POSE_SQUINT, 1, t, 0, t % 12 == 10 ? -2 : 0);
            break;
        case OP_SEARCH:
            act(i, POSE_TRACK, i == JELLY ? -1 : 1, t, 0, wave(t / 3) / 2);
            break;
        case OP_FAILED:
            act(i, t % 40 < 12 ? POSE_PANIC : POSE_SQUINT, 1, t, 0, t % 40 < 10 ? t % 2 : 0);
            break;
        }
    }
}
static void reading(int who, int x, int t) {
    int k = t % 22;
    // One page peels up, crosses the spine and settles onto the left pile.
    for (int d = -1; d <= 1; d += 2) {
        hand(who, x + d * 19, 148, x + d * 20, 157, 3);
        page(x + d * 9, 153, d * 2, false);
    }
    int w = lerp(14, -14, k - 5, 10);
    int lift = arc(10, k - 5, 10);
    stroke(x, 162, x + w, 160 - lift, 3, 0x9cb0cd);
    stroke(x, 144, x + w, 142 - lift, 3, INK);
    for (int i = 0; i < 18; i++) stroke(x, 145 + i, x + w, 143 + i - lift, 1, i % 4 == 0 ? 0xffd983 : CREAM);
}
static void typing_fast(int who, int x, int t) {
    // A small angled terminal. Code scrolls above the keys as the paws alternate.
    paint(x - 21, 136, 42, 26, INK);
    paint(x - 19, 138, 38, 21, 0x456487);
    paint(x - 17, 140, 34, 17, 0x13243e);
    for (int i = 0; i < 4; i++) {
        int phase = (t / 4 + i * 3) % 11, y = 141 + i * 4;
        paint(x - 15, y, 4, 2, i % 2 ? PINK : CYAN);
        paint(x - 9, y, 3 + phase, 2, i % 3 ? MINT : GOLD);
        if (phase < 8) paint(x + 6, y, phase + 1, 2, 0x99a6ff);
    }
    paint(x - 24, 161, 48, 6, INK);
    paint(x - 22, 162, 44, 3, 0x7b8bb3);
    for (int i = 0; i < 9; i++) paint(x - 21 + i * 5, 162, 3, 1, i == t % 9 ? GOLD : CREAM);
    for (int d = -1; d <= 1; d += 2)
        hand(who, x + 28 * d, 148, x + d * (17 + (t / 3) % 4), 160 + (t % 2 ? d : -d) * 3, 0);
}
static void testing(int who, int x, int t, bool failed) {
    int ramp = t % 24;
    unsigned lamp = failed ? 0xff614e : CYAN;
    paint(x - 23, 143, 46, 24, INK);
    paint(x - 21, 145, 42, 20, 0x475374);
    paint(x - 19, 147, 38, 11, 0x182238);
    for (int i = 0; i < 4; i++) {
        int h = failed ? 3 : (t + i * 2) % 7 + 1;
        paint(x - 17 + i * 9, 157 - h, 6, h, failed ? 0xad464c : i == ramp / 6 ? GOLD : MINT);
    }
    paint(x - 15, 160, 30, 3, INK);
    paint(x - 14, 161, failed ? 28 : 1 + ramp, 1, lamp);
    if (failed) {
        stroke(x - 5, 144, x + 5, 154, 3, CREAM);
        stroke(x + 5, 144, x - 5, 154, 3, CREAM);
        for (int i = 0; i < 5; i++) {
            int k = (t + i * 6) % 30, u = x + 19 + k / 3 + wave(k / 2 + i), y = 142 - k * 2;
            disc(u, y, 3 + k / 5, INK);
            disc(u, y, 2 + k / 5, k < 12 ? 0xb79caf : 0x827e99);
            disc(u - 1, y - 1, 1 + k / 8, k < 12 ? 0xe7cad1 : 0xacaec5);
        }
        if (t % 10 < 4) star(x + 26, 139, 4, 0xffa526);
    } else {
        paint(x + 12, 136, 9, 8, INK);
        paint(x + 14, 137, 5, 6, t % 8 < 4 ? lamp : 0x2b5487);
        if (t % 8 < 4) star(x + 16, 136, 3, CREAM);
        hand(who, x - 29, 147, x - 23, 158 - ramp % 3, 3);
    }
}
static void searching(int who, int x, int t) {
    int d = who == JELLY ? -1 : 1;
    int lens = x + d * (14 + wave(t / 2)), y = 125 + wave(t / 3);
    hand(who, x + 21 * d, 151, lens + d * 17, y + 19, 1);
    stroke(lens + d * 8, y + 9, lens + d * 19, y + 22, 6, INK);
    stroke(lens + d * 8, y + 9, lens + d * 19, y + 22, 3, 0xbb6e46);
    disc(lens, y, 15, INK);
    disc(lens, y, 13, GOLD);
    disc(lens, y, 11, 0x325887);
    disc(lens + 1, y + 1, 9, 0x4cacc7);
    stroke(lens - 6, y + 2, lens + 2, y - 6, 3, 0xb9f6ff);
    star(lens + 6, y + 4, 3, CREAM);
}
static void raise_hand(int who, int x, int t) {
    int w = wave(t / 2);
    stroke(x + 18, 149, x + 38, 137, 10, INK);
    stroke(x + 18, 149, x + 38, 137, 6, GOLD);
    hand(who, x + 38, 137, x + 44 + w, 108 + w / 2, 1);
    for (int i = -1; i <= 1; i++) stroke(x + 44 + w + i * 6, 97, x + 44 + w + i * 9, 92 + (t / 3) % 2, 2, GOLD);
}
static void visit_desks(void) {
    // Four grounded strides, separated by a pause at each desk. The
    // movement is 2 logical pixels per frame to match the planted paw.
    int t = clock_tick % 774, x = -22;
    bool right = clock_tick / 774 % 2 == 0, walking = true;
    if (t >= 472) return;
    for (int i = 0; i < 3; i++) {
        int steps = i == 0 ? 35 : 66;
        if (t < steps) {
            x += t * 2;
            t = 0;
            break;
        }
        x += steps * 2;
        t -= steps;
        if (t < 80) {
            walking = false;
            t = 0;
            break;
        }
        t -= 80;
    }
    x += 2 * t;
    if (!right) x = ROOM_W - x;
    if (x < -20 || x > 420) return;
    shadow(x, 176, 10 + age * 2);
    draw_cat(paint, x, 176, age, clock_tick, right, walking);
    if (!preview && !life.blocked) life_cat_hit(x, 166 - 2 * age);
}
static void seasonal_trim(void) {
    // Winter lights, spring flowers, summer pennants and autumn bunting.
    for (int side = 0; side < 2; side++)
        for (int i = 0; i < 5; i++) {
            int x = 90 + 16 * i + side * 156;
            int y = 10 + arc(6, i, 4);
            if (season == 0) {
                paint(x - 1, y, 3, 6, INK);
                int r = (clock_tick / 6 + i) % 4 ? 2 : 3;
                disc(x, y + 5, r + 1, INK);
                disc(x, y + 5, r, i % 2 ? CYAN : GOLD);
                paint(x, y + 4, 1, 2, CREAM);
            } else if (season == 1) {
                for (int a = -1; a <= 1; a += 2)
                    for (int b = -1; b <= 1; b += 2) disc(x + 2 * a, y + 2 * b, 2, i % 2 ? PINK : CREAM);
                disc(x, y, 2, GOLD);
            } else {
                for (int j = 0; j < 7; j++)
                    paint(x - 4 + j / 2, y + j, 9 - j, 1,
                          season == 2 ? (i % 2 ? CYAN : CREAM) : (i % 2 ? 0xff8151 : GOLD));
            }
        }
}
static void placard(int x, unsigned edge) {
    paint(x, 7, 79, 34, INK);
    paint(x + 1, 8, 77, 32, edge);
    paint(x + 2, 9, 75, 30, 0x221f39);
    paint(x + 3, 10, 73, 1, 0x45314b);
}
void work_props(void) {
    if (!enabled) return;
    seasonal_trim();
    if (build != GH_OFF) {
        unsigned c = build == GH_FAIL ? 0xff7164 : build == GH_PASS ? MINT : build == GH_RUNNING ? GOLD : 0x777997;
        placard(5, c);
        draw_server(paint, 7, 10, build, show.frame);
    }
    placard(316, due ? GOLD : 0x9ba6c7);
    draw_paper(paint, 319, 10, show.frame);
    for (int i = 0; i < AI_COUNT; i++) {
        if (show.absent & SEAT(i)) continue;
        int x = DESK_X(i), t = (show.frame + 7 * i) % 240;
        if (styles[i] >= 2) draw_furniture(paint, x - 63, 119, styles[i], i, clock_tick);
        switch (cues_now[i]) {
        case OP_READ:
            reading(i, x, t);
            break;
        case OP_WRITE:
            typing_fast(i, x, t);
            break;
        case OP_TEST:
            testing(i, x, t, false);
            break;
        case OP_SEARCH:
            searching(i, x, t);
            break;
        case OP_ASK:
            raise_hand(i, x, t);
            break;
        case OP_FAILED:
            testing(i, x, t, true);
            break;
        }
    }
    if (!preview && !life.blocked) visit_desks();
}
