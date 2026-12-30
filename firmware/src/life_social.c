// Two-character scenes use a shared contact point. Distant partners meet
// above the middle desk, leaving the third character's face in view.
#include "life_art.h"

static void punch(int i, int x, int y, int bend, int roll) {
    reach(i, x, y, bend);
    disc(x, y, 9, INK);
    disc(x, y, 7, trim(i));
    paint(x - 4, y - 5, 6, 3, CREAM);
    for (int j = 0; j < 3; j++) paint(x - 4 + 3 * j, y + roll * 2, 1, 3, INDIGO);
}
static void greeting(moment_t m) {
    int a = m.a, b = m.b, t = show.t, d = sign_to(a, b), c = 3 - a - b;
    bool third = m.id == JOIN_IN;
    int x = (DESK_X(a) + DESK_X(b)) / 2, y = abs(a - b) == 2 ? 70 : 112;
    int approach = hold_at(t, 3, 35, 6, 10);
    bool high = t >= 22 && t < 34;
    int clap = arc(7, t - 13, 5) + arc(7, t - 22, 5);
    act(a, t < 7 ? POSE_PEEK : t < 15 ? POSE_FOCUS : POSE_BLISS, d, t, d * approach, -clap);
    act(b, t < 6 ? POSE_NORMAL : t < 11 ? POSE_PEEK : t < 22 ? POSE_BLISS : POSE_LAUGH, -d, t, -d * approach, -clap);
    if (third && t >= 6) {
        int dir = sign_to(DESK_X(c), x);
        act(c,
            t < 11   ? POSE_PEEK
            : t < 24 ? POSE_GLARE
            : t < 31 ? POSE_PANIC
                     : POSE_LAUGH,
            dir, t, dir * hold_at(t, 17, 38, 6, 14), -arc(26, t - 25, 12));
    }
    cast();
    if (t < 4 || t >= 42) return;
    for (int i = 0; i < 2; i++) {
        int who = i ? b : a, dir = i ? -d : d;
        int r = hold_at(t, 4 + i * 3, 34 + i * 2, 6, 100);
        int pull = arc(16, t - 14, 7);
        int u = lerp(actor_x(who) + dir * 21, x - dir * (8 + pull), r, 100);
        int v = lerp(146, y - 10 * high + (high ? arc(9, t - 24, 6) : 0) + pull * dir / 2, r, 100);
        if (r) punch(who, u, v, 5, high ? 1 : 0);
    }
    if (third) {
        if (t >= 12 && t < 22) emote(c, ANGER, t - 12);
        int r = hold_at(t, 24, 35, 6, 100);
        if (r) punch(c, lerp(actor_x(c), x, r, 100), lerp(151, y + 3, r, 100), abs(a - b) == 2 ? 6 : 43, 0);
        burst(x, y, t - 30, PINK);
    }
    if (t < 19)
        burst(x, y, t - 13, MINT);
    else
        burst(x, y - 9, t - 22, GOLD);
    if (t > 26 && t < 39) love_pixel(x, y - 22 - t + 26, t < 36 ? 2 : 1, PINK);
    if (t > 31 && t < 39 && !third)
        for (int i = 0; i < 2; i++) star(x + (i ? 19 : -19), y - 19, 3, GOLD);
}
void parcel(int x, int y, int t) {
    chip(x - 13, y - 6, 26, 21, 0xd84160, 0xff8d8b);
    chip(x - 16, y - 11, 32, 10, 0xed5671, 0xffac88);
    paint(x - 2, y - 10, 5, 23, GOLD);
    paint(x - 2, y - 9, 2, 22, CREAM);
    for (int d = -1; d <= 1; d += 2) {
        int k = wave(t) / 3;
        disc(x + 5 * d, y - 14 + k, 5, INK);
        disc(x + 5 * d, y - 14 + k, 4, GOLD);
        disc(x + 6 * d, y - 14 + k, 2, 0xaf4463);
    }
    paint(x - 3, y - 15, 7, 6, GOLD);
}
static void offering(moment_t m) {
    int a = m.a, b = m.b, d = sign_to(a, b), t = show.t, sub = show.sub;
    bool peace = m.id == PEACE, close = m.detail >= 4;
    int recoil = arc(6, t - 24, 5);
    int pass = hold_at(t, 4, 17, 6, 8);
    act(a,
        t < 5                   ? POSE_FOCUS
        : t < (peace ? 30 : 15) ? (peace ? POSE_SHY : POSE_PEEK)
                                : POSE_BLISS,
        d, t, d * pass, peace ? arc(7, t - 6, 16) : -arc(6, t - 24, 9));
    if (t >= 6)
        act(b,
            t < 15                  ? (peace ? POSE_GLARE : POSE_PEEK)
            : t < 26                ? POSE_TRACK
            : t < (peace ? 31 : 28) ? POSE_SQUINT
            : peace                 ? POSE_BLISS
                                    : POSE_NOM,
            -d, t, hold_at(t, 10, 32, 6, 6) * d, -recoil);
    cast();
    int x0 = actor_x(a) + d * 32, x1 = actor_x(b) - d * 32, dt = sub - 26;
    int x = lerp(x0, x1, dt, 22);
    int y = 142 - hold_at(t, 4, 34, 6, 10) - arc(abs(a - b) == 2 ? 73 : 44, dt, 22) + recoil;
    if (t >= 5 && t < 17) reach(a, x0, y + 7, 4);
    if (t >= 18 && t < 33) reach(b, x1, 140 + recoil, 6);
    if (t >= 4 && t < 35) {
        if (peace)
            parcel(x, y, t);
        else
            biscuit(x + lerp(0, 24 * d, t - 26, 6), y + lerp(0, 6, t - 26, 6), t > 32 ? 2 : t > 29 ? 1 : 0);
    }
    if (!peace && t >= 14 && t < 35) {
        int u = actor_x(a) + d * (29 - hold_at(t, 17, 30, 7, 20));
        reach(a, u, 144, 4);
        biscuit(u, 137, LV_CLAMP(0, (t - 26) / 3, 3));
    }
    if (peace && t >= 8 && t < 17) emote(a, DOTS, t - 8);
    if (peace && t >= 18 && t < 24) emote(b, QUESTION, t - 18);
    if (peace && t >= 34 && t < 42) {
        sparkles(x1, 131, t - 34, GOLD);
        love_pixel(x1, 119 - (t - 34) * 3, 2, PINK);
    }
    if (t >= 26 && t < 33) burst(x1, 132, t - 26, peace ? PINK : GOLD);
    if (t >= (peace ? 33 : 29) && t < (peace ? 45 : 39)) {
        emote(b, LOVE, t - 28);
        if ((peace || close) && t >= 33) emote(a, LOVE, t - 33);
    }
}
static void cheering(moment_t m) {
    int a = m.a, b = m.b, t = show.t, d = sign_to(a, b);
    act(a, t < 9 ? POSE_PEEK : t > 36 ? POSE_BLISS : POSE_LAUGH, d, t, d * hold_at(t, 4, 35, 6, 7), -arc(7, t % 9, 9));
    if (t > 6)
        act(b,
            t < 14   ? POSE_PEEK
            : t < 23 ? POSE_SHY
                     : POSE_DANCE,
            -d, t, 0, arc(5, t - 13, 7) - arc(17, t - 22, 10) - arc(8, t - 32, 8));
    cast();
    if (t >= 6 && t < 37) {
        for (int s = -1; s <= 1; s += 2) {
            int x = actor_x(a) + s * 37, y = 133 - hold_at(t, 6, 32, 5, 35) + wave(t + s * 4);
            reach(a, x, y, 5);
            for (int k = -3; k <= 3; k++) {
                stroke(x, y, x + k * 4, y - 11 + abs(k) * 2, 4, k & 1 ? trim(a) : GOLD);
                paint(x + k * 4, y - 12 + abs(k) * 2, 3, 3, k & 1 ? CREAM : SALMON);
            }
        }
    }
    if (t >= 10 && t < 19) emote(b, QUESTION, t - 10);
    if (t >= 22 && t < 36) emote(a, LOVE, t - 22);
    sparkles(actor_x(b), 97, t - 22, PINK);
    if (t >= 18 && t < 37) {
        int x = actor_x(b), y = actor_y(b) - 38 - arc(16, t - 18, 12);
        for (int k = -1; k <= 1; k++) stroke(x + 9 * k, y - 5 + abs(k) * 3, x + 7 * k, y + 2, 6, GOLD);
        chip(x - 13, y, 26, 8, AMBER, GOLD);
        disc(x, y + 1, 3, RUBY);
    }
}
static void tug(moment_t m) {
    int a = m.a, b = m.b, t = show.t, d = sign_to(a, b);
    int midpoint = (DESK_X(a) + DESK_X(b)) / 2, high = abs(a - b) == 2;
    int pull = lerp(0, -13, t - 12, 4) + lerp(0, 29, t - 17, 4) - lerp(0, 30, t - 22, 4) + lerp(0, 14, t - 26, 3);
    int x = midpoint + d * pull, y = (high ? 78 : 128) - arc(53, t - 28, 12);
    if (high) y = 76 - arc(20, t - 28, 12);
    act(a,
        t < 10   ? POSE_BLISS
        : t < 27 ? POSE_GLARE
        : t < 36 ? POSE_PANIC
                 : POSE_HIT,
        d, t, d * (pull / 3 + hold_at(t, 6, 30, 5, 10)), arc(8, t - 38, 5));
    act(b,
        t < 10   ? POSE_PEEK
        : t < 27 ? POSE_GLARE
        : t < 36 ? POSE_PANIC
                 : POSE_HIT,
        -d, t, d * (pull / 3 - hold_at(t, 7, 31, 5, 10)), arc(8, t - 38, 5));
    cast();
    if (t < 28 && t > 3)
        for (int i = 0; i < 2; i++) {
            int who = i ? b : a;
            int r = lerp(0, 100, t - (i ? 6 : 3), 5);
            if (r) reach(who, lerp(actor_x(who), x + (i ? 10 : -10) * d, r, 100), lerp(144, y, r, 100), 9);
        }
    if (t >= 3 && t < 41) cup_prize(x, y, t < 28 ? 0 : (t - 28) % 3);
    if (t >= 13 && t < 25) {
        emote(a, ANGER, t - 13);
        emote(b, ANGER, t - 13);
    }
    burst(x, high ? 75 : 128, t - 28, GOLD);
    if (t >= 38 && t < 44) {
        emote(a, DOTS, t - 38);
        emote(b, DOTS, t - 38);
    }
}
static void race(moment_t m) {
    int a = m.a, b = m.b, t = show.t;
    for (int i = 0; i < 2; i++) {
        int who = i ? b : a, d = sign_to(who, i ? a : b);
        int pose = t < 9 ? POSE_GLARE : t < 33 ? POSE_TYPE : t < 39 ? POSE_PANIC : i ? POSE_GLARE : POSE_BLISS;
        act(who, pose, d, t, d * (t < 33 ? 4 : 0), t >= 9 && t < 33 ? wave(t * 4 + i) / 2 : -arc(8, t - 33, 7));
    }
    cast();
    for (int i = 0; i < 2; i++) {
        int who = i ? b : a, x = actor_x(who);
        if (t < 5 || t >= 45) continue;
        chip(x - 31, 81, 62, 10, INDIGO, STEEL);
        int len = LV_CLAMP(0, lerp(0, 56, t - 9, 24 + i) + wave(t + 7 * i), t >= 33 ? (i ? 51 : 56) : 56);
        if (t >= 33) len = i ? 51 : 56;
        paint(x - 28, 84, len, 4, trim(who));
        if (t >= 9 && t < 33) {
            for (int k = -1; k <= 1; k += 2) {
                int y = 151 + wave(t * 4 + 3 * i) * k;
                reach(who, x + k * (10 + wave(t + 3 * i)), y, 4);
                stroke(x + k * 25, 144, x + k * 35, 137 + (t % 2) * 4, 2, GOLD);
            }
            chip(x - 27, 156, 54, 11, STEEL, SKYBLUE);
            for (int k = 0; k < 7; k++)
                paint(x - 23 + k * 7, 158 + (t + k + i) % 2, 5, 4, (t + k + i) % 3 ? CREAM : trim(who));
        }
    }
    if (t >= 34 && t < 45) {
        cup_prize(actor_x(a), 69, 0);
        emote(b, ANGER, t - 34);
    }
}
static void crossfire(moment_t m) {
    int a = m.a, b = m.b, c = 3 - a - b, t = show.t;
    for (int j = 0; j < 2; j++) {
        int who = j ? b : a, d = sign_to(who, c);
        if (t < 12)
            act(who, t < 5 ? POSE_PEEK : POSE_SQUINT, sign_to(who, j ? a : b), t, 0, arc(6, t - 5 - 2 * j, 5));
        else
            act(who,
                t < 22   ? POSE_THROW
                : t < 31 ? POSE_TRACK
                         : POSE_LAUGH,
                d, t - 12, d * arc(6, t - 15, 6), t >= 31 ? -abs(wave(t * 2)) : 0);
    }
    if (t >= 25)
        act(c, t < 31 ? POSE_PEEK : t < 37 ? POSE_HIT : POSE_GLARE, sign_to(c, a), t - 25, 0, -arc(8, t - 31, 6));
    cast();
    if (t < 10 && t >= 3) emote(a, IDEA, t - 3);
    for (int j = 0; j < 2; j++) {
        int who = j ? b : a, d = sign_to(who, c), k = show.sub - 38;
        if (t >= 12 && t < 32)
            plane(lerp(DESK_X(who) + 30 * d, DESK_X(c) - 14 * d, k, 24),
                  126 - arc(abs(who - c) == 2 ? 65 : 38, k, 24) - j * 12, d, lerp(-3, 4, k, 24), 3, k > 1);
        if (t >= 32 && t < 45)
            plane(DESK_X(c) + d * (12 + (t - 32) * 3), 126 - j * 15 + (t - 32) * (t - 32) / 2, -d, 3, 2, false);
    }
    burst(actor_x(c), 117, t - 31, GOLD);
    if (t >= 37 && t < 46) emote(c, ANGER, t - 37);
}
static void defense(moment_t m) {
    int a = m.a, b = m.b, d = sign_to(a, b), t = show.t, k = show.sub - 38;
    bool shield = m.id == SHIELD;
    // A rival cuts the tip off a folded plane. Codex instead telescopes
    // an armoured wall, waits a beat, then lets the folded nose spring back.
    int blocker = shield ? a : b, thrower = shield ? b : a;
    if (shield) d = -d;
    act(thrower,
        t < 11   ? POSE_FOCUS
        : t < 20 ? POSE_THROW
        : t < 32 ? POSE_TRACK
        : t < 40 ? POSE_PANIC
                 : POSE_HIT,
        d, t < 11 ? t : t - 10, d * arc(6, t - 16, 6), -arc(8, t - 39, 5));
    if (t > 4)
        act(blocker, t < 14 ? POSE_GLARE : t < 29 ? POSE_SQUINT : POSE_BLISS, -d, t, -d * hold_at(t, 8, 34, 6, 5), 0);
    cast();
    int x = actor_x(blocker) - 42 * d, home = actor_x(thrower) + 29 * d;
    if (t >= 6 && t < 14) emote(blocker, shield ? IDEA : DOTS, t - 6);
    if (t >= 14 && t < 40) {
        int r = hold_at(t, 14, 34, 5, 100);
        int u = lerp(actor_x(blocker) - d * 23, x, r, 100);
        reach(blocker, u, 144, 4);
        if (shield) {
            int h = r * 71 / 100;
            chip(x - 7, 158 - h, 15, h, STEEL, MINT);
            for (int j = 0; j < h - 6; j += 10) {
                paint(x - 5, 153 - j, 11, 2, INK);
                paint(x - 4, 149 - j, 4, 4, SKYBLUE);
                paint(x + 3, 149 - j, 2, 2, GOLD);
            }
            if (h > 60) {
                disc(x, 116, 10, INK);
                disc(x, 116, 8, MINT);
                stroke(x - 4, 116, x, 120, 3, STEEL);
                stroke(x, 120, x + 5, 111, 3, STEEL);
            }
        } else {
            for (int s = -1; s <= 1; s += 2) {
                int opening = 9 - arc(9, t - 25, 8);
                stroke(u + s * 7, 141, u, 126, 5, INK);
                stroke(u, 126, u - s * opening, 103, 5, INK);
                stroke(u, 126, u - s * opening, 103, 3, CREAM);
                disc(u + s * 7, 141, 6, INK);
                disc(u + s * 7, 141, 4, RUBY);
                disc(u + s * 7, 141, 2, INK);
            }
        }
    }
    if (t >= 9 && t < 30)
        plane(lerp(home, x - d * (shield ? 19 : 7), k, 20), 121 - arc(abs(a - b) == 2 ? 61 : 24, k, 20), d,
              lerp(-3, 3, k, 20), 3, k > 0);
    burst(x - 12 * d, 121, t - 29, GOLD);
    if (t >= 30 && t < 40) {
        int u = show.sub - 60;
        plane(lerp(x - 18 * d, home, u, 19), 121 - arc(abs(a - b) == 2 ? 65 : 31, u, 19), -d, lerp(-4, 5, u, 19),
              shield ? 3 : 2, true);
        if (!shield) page(x + wave(t), 118 + u * u / 6, wave(t), false);
    }
    if (t >= 40 && t < 47) {
        burst(home, 121, t - 40, RUBY);
        emote(blocker, LOVE, t - 40);
    }
}
void life_social(void) {
    moment_t m = life.now;
    switch (m.id) {
    case HANDSHAKE:
    case JOIN_IN:
        greeting(m);
        break;
    case SHARE:
        if (m.guest) {
            guest_delivery(m.guest, m.a, m.b, false);
            break;
        }
        offering(m);
        break;
    case PEACE:
        if (m.guest) {
            guest_delivery(m.guest, m.a, m.b, true);
            break;
        }
        offering(m);
        break;
    case CHEER:
        cheering(m);
        break;
    case RACE:
        race(m);
        break;
    case CUP_DUEL:
        tug(m);
        break;
    case SCHEME:
        crossfire(m);
        break;
    default:
        defense(m);
        break;
    }
}
