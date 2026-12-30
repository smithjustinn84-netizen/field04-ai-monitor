#include "life_art.h"

// A cuff below the pilot's chin keeps the sleeve clear of its face.
static void pilot_reach(int d, int x, int y) {
    int shoulder = actor_x(PILOT) + 15 * d, top = actor_y(PILOT) + 11;
    int elbow = shoulder + d * 12;
    hand(PILOT, elbow, top, x, y, 0);
    stroke(shoulder, top, elbow, top, 9, INK);
    stroke(shoulder, top, elbow, top, 6, trim(PILOT));
    paint(elbow - 5 * d - 1, top - 3, 3, 6, CREAM);
}

// The old pranks get a friendly second life. The very same visitor who
// once put a frog on somebody's head now brings them a tiny pet prince.
static void keepsake(role_t role, int x, int y, int age, int d) {
    int t = show.t;
    switch (role) {
    case SONNET:
        chip(x - 15, y - 9, 31, 21, 0xffd6b3, CREAM);
        for (int k = -1; k <= 1; k += 2) {
            stroke(x + k * 12, y - 6, x, y + 2, 3, AMBER);
            stroke(x + k * 12, y - 7, x, y + 1, 2, CREAM);
        }
        love_pixel(x, y + 1, 1, RUBY);
        if (age >= 0 && age < 9) love_pixel(x, y - 11 - age * 2, age < 6 ? 2 : 1, PINK);
        break;
    case NEON:
        disc(x, y, 13, INK);
        disc(x, y, 11, 0x245777);
        disc(x, y, 9, 0x20344f);
        for (int k = 0; k < 2; k++) {
            unsigned c = k ? MINT : INK;
            int w = k ? 4 : 7;
            stroke(x + 3, y - 11, x - 5, y + 1, w, c);
            stroke(x - 5, y + 1, x + 5, y - 1, w, c);
            stroke(x + 5, y - 1, x - 3, y + 11, w, c);
        }
        if (age >= 0 && age < 9)
            for (int k = -1; k <= 1; k += 2) {
                int u = x + 15 * k, v = y + wave(3 * t + k);
                stroke(u, v, u + k * 4, v - 7, 2, CYAN);
                stroke(u + k * 4, v - 7, u + k * 8, v, 2, MINT);
            }
        break;
    case FABLE:
        y -= arc(13, age, 8);
        disc(x, y + 2, 11, INK);
        disc(x, y + 2, 9, 0x6abe59);
        for (int k = -1; k <= 1; k += 2) {
            disc(x + 7 * k, y - 3, 6, INK);
            disc(x + 7 * k, y - 3, 5, MINT);
            disc(x + 7 * k, y - 4, 3, CREAM);
            disc(x + 7 * k + d, y - 4, 2, INK);
            disc(x + 8 * k, y + 7, 4, INK);
            disc(x + 8 * k, y + 7, 3, MINT);
            paint(x + 7 * k - 2, y + 2, 4, 2, PINK);
        }
        chip(x - 5, y - 11, 11, 7, AMBER, GOLD);
        for (int k = -1; k <= 1; k++) paint(x + k * 4 - 1, y - 13, 3, 5, GOLD);
        paint(x - 3, y + 3, 7, 2, INK);
        if (age > 3 && age < 10) stroke(x, y + 4, x + d * arc(17, age - 3, 7), y + 2, 3, RUBY);
        break;
    case OPUS:
        for (int k = -1; k <= 1; k += 2) {
            int u = x + 6 * k, v = y - 2 * k;
            unsigned c = k > 0 ? PINK : GOLD;
            disc(u - 2, v + 6, 6, INK);
            disc(u - 2, v + 6, 4, c);
            paint(u, v - 10, 5, 17, INK);
            paint(u + 1, v - 9, 3, 16, c);
            if (age >= 0 && age < 10) star(u + 10 * k, v - 5 - age * 2, 3, c);
        }
        stroke(x - 4, y - 7, x + 8, y - 11, 7, INK);
        stroke(x - 4, y - 7, x + 8, y - 11, 4, GOLD);
        break;
    case CARBON:
        chip(x - 10, y - 5, 21, 18, RUBY, SALMON);
        for (int k = -1; k <= 1; k++) paint(x + k * 6 - 1, y - 2, 3, 13, CREAM);
        for (int k = -2; k <= 2; k++) {
            int v = y - 8 + abs(k) * 2 - arc(9, age - abs(k) * 2, 7);
            disc(x + 4 * k, v, 5, INK);
            disc(x + 4 * k, v, 4, GOLD);
            disc(x + 4 * k - 1, v - 1, 3, CREAM);
        }
        break;
    case ASTRA:
        disc(x, y, 11, INK);
        disc(x, y, 9, GRAPE);
        disc(x - 2, y - 2, 7, SKYBLUE);
        stroke(x - 15, y + 5, x + 15, y - 5, 5, INK);
        stroke(x - 15, y + 5, x + 15, y - 5, 3, GOLD);
        star(x + 4 * wave(t), y - 3 * wave(t + 3), 3, CREAM);
        break;
    case SOL:
        paint(x - 1, y, 4, 13, MINT);
        stroke(x, y + 12, x + 8, y + 7, 4, 0x50bf73);
        x += wave(t) / 2;
        y -= 3;
        for (int k = 0; k < 8; k++) {
            static const int petal[] = {0, 6, 9, 6, 0, -6, -9, -6};
            int u = x + petal[k], v = y + petal[(k + 2) % 8];
            disc(u, v, 5, INK);
            disc(u, v, 4, k % 2 ? GOLD : 0xffe681);
        }
        disc(x, y, 7, 0x913d39);
        paint(x - 3, y - 2, 2, 3, CREAM);
        paint(x + 2, y - 2, 2, 3, CREAM);
        paint(x - 1, y + 2, 3, 1, CREAM);
        break;
    default: {
        // A pocket-sized version of the silver visitor.
        int bounce = arc(7, age, 7);
        y -= bounce;
        disc(x, y - 11, 3, GOLD);
        paint(x - 1, y - 10, 3, 5, CREAM);
        chip(x - 12, y - 7, 25, 18, 0x998cbe, CREAM);
        chip(x - 9, y - 4, 19, 11, INDIGO, STEEL);
        for (int k = -1; k <= 1; k += 2) {
            paint(x + k * 4 - 1, y, 3, age == 4 ? 1 : 4, CYAN);
            disc(x + 12 * k, y + 5 - bounce, 3, SKYBLUE);
        }
        break;
    }
    }
}

// Pass between two actors, one of whom may be hovering above the desks.
// A wrapped peace gift gets an extra beat of skeptical silence before it pops.
void guest_delivery(int g, int a, int b, bool peace) {
    bool flying = a == PILOT;
    int d = sign_to(actor_home(a), actor_home(b)), t = show.t, s = show.sub;
    int age = t - (peace ? 31 : 26), lean = hold_at(t, 3, 14, 6, 6);
    int hop = arc(8, age, 7), take = arc(5, t - 25, 5);
    act(a,
        t < 4     ? POSE_FOCUS
        : t < 13  ? (peace ? POSE_SHY : POSE_PEEK)
        : age < 0 ? POSE_TRACK
                  : POSE_BLISS,
        d, t, d * lean, arc(5, t - 6, 7) - arc(6, t - 12, 6) - arc(5, age - 3, 7));
    act(b,
        t < 5     ? POSE_NORMAL
        : t < 14  ? (peace ? POSE_GLARE : POSE_PEEK)
        : t < 25  ? POSE_TRACK
        : age < 1 ? POSE_SQUINT
        : age < 5 ? POSE_PANIC
                  : POSE_BLISS,
        -d, t, -d * hold_at(t, 12, 35, 6, 5), take - hop);
    cast();
    if (t < 3) return;
    if (peace && t >= 7 && t < 15) emote(b, QUESTION, t - 7);
    int dt = s - 26, catch_x = actor_x(b) - d * 37;
    int x0 = actor_x(a) + d * (flying ? 31 : 37);
    int y0 = actor_y(a) + (flying ? 1 : 4) + lerp(10, 0, t - 3, 5);
    int x = lerp(x0, catch_x, dt, 26);
    int y = lerp(y0, actor_y(b) + 2, dt, 26) - arc(flying ? 10 : abs(a - b) == 2 ? 65 : 43, dt, 26);
    if (flying && b != BOT) {
        // Take the long route below the clock, then coast just above
        // the middle worker until even the bow on the parcel has cleared.
        if (dt <= 5)
            y = lerp(y0, 66, dt, 5);
        else if (dt <= 17)
            y = lerp(66, 75, dt - 5, 12) - arc(3, dt - 5, 12);
        else
            y = lerp(75, actor_y(b) + 2, dt - 17, 9);
    }
    if (t < 16) {
        if (flying)
            pilot_reach(d, x0, y0 + 8);
        else
            reach(a, x0, y0 + 8, 4);
    }
    if (t >= 19 && age < 13) reach(b, catch_x, actor_y(b) + 10, 3);
    if (age < 13) {
        if (peace && age < 0)
            parcel(x, y, t);
        else
            keepsake(guest_role(g), x, y, age, d);
        if (t >= 5 && t < 13) star(x0 + 13 * d, y0 - 12, 1 + arc(4, t - 5, 8), GOLD);
        if (dt > 1 && dt < 26) {
            unsigned c = role_accent(guest_role(g));
            for (int k = 1; k <= 3; k++) star(x - k * d * 7, y + 2 * k, 4 - k, c);
        }
    }
    if (age >= 0 && age < 5) burst(x, y, age, peace ? PINK : GOLD);
    if (age > 1 && age < 13) sparkles(x, y, age - 2, role_accent(guest_role(g)));
    if (age >= 4 && age < 15) emote(b, LOVE, age - 4);
    if (age >= 7 && age < 16) {
        if (flying)
            love_pixel(actor_x(a) + 33 * d, actor_y(a) - age, 2, PINK);
        else
            emote(a, LOVE, age - 7);
    }
}

static void glove(int x, int y, int d, unsigned c) {
    for (int layer = 0; layer < 2; layer++) {
        unsigned ink = layer ? c : INK;
        int r = layer ? 2 : 4;
        for (int j = -1; j <= 1; j++) {
            int u = x + j * 4;
            stroke(u, y - 2, u, y - 10 + abs(j) * 2, 2 * r, ink);
        }
        disc(x, y, layer ? 6 : 8, ink);
        stroke(x - 4 * d, y + 1, x - 9 * d, y - 3, 2 * r, ink);
    }
    paint(x - 3, y - 4, 6, 2, CREAM);
}
// No empty seat needed. Meet just above the monitor line, below the clock.
// Friends do their two-beat handshake. Rivals both let go at the same time.
void sky_greeting(int b, int d, bool rivals) {
    int t = show.t, s = show.sub;
    int x = (show.pad_x + DESK_X(b)) / 2, y = 82;
    int pull = 0;
    if (rivals) {
        pull =
            step_at(s, 22, 7, 0, -16) + step_at(s, 31, 7, 0, 34) - step_at(s, 39, 7, 0, 33) + step_at(s, 46, 8, 0, 15);
        x += d * pull;
        y += pull / 3;
    }
    int snap = rivals ? arc(13, s - 54, 13) : arc(7, s - 23, 10) + arc(10, s - 41, 13);
    int recoil = arc(20, s - 26, 15);
    int pose = rivals ? (t < 8    ? POSE_FOCUS
                         : t < 27 ? POSE_GLARE
                         : t < 33 ? POSE_PANIC
                                  : POSE_HIT)
                      : (t < 7    ? POSE_PEEK
                         : t < 14 ? POSE_FOCUS
                         : t < 22 ? POSE_BLISS
                                  : POSE_LAUGH);
    act(PILOT, pose, d, t, d * (pull / 2 - (rivals ? snap : 0)), rivals ? snap / 2 : -snap / 2);
    act(b, t < 4 ? POSE_TRACK : pose, -d, t, d * (pull / 2 + (rivals ? snap : 0)), -snap);
    cast();
    if (t < 2 || t >= 43) return;
    int r = hold_at(s, 4, rivals ? 54 : 60, 14, 100);
    int q = hold_at(s, 10, rivals ? 54 : 60, 14, 100);
    int separation = rivals ? 8 : 7 + recoil;
    int ax = lerp(actor_x(PILOT) + 22 * d, x - d * separation, r, 100);
    int ay = lerp(actor_y(PILOT) + 9, y, r, 100);
    int bx = lerp(actor_x(b) - 23 * d, x + d * separation, q, 100);
    int by = lerp(actor_y(b) + 18, y, q, 100);
    if (r) {
        pilot_reach(d, ax, ay);
        if (!rivals) glove(ax, ay, d, trim(PILOT));
    }
    if (q) {
        reach(b, bx, by, 16);
        if (!rivals) glove(bx, by, -d, trim(b));
    }
    if (rivals) {
        if (t < 27)
            cup_prize(ax + d * 8, ay - 3, 0);
        else if (t < 38) {
            int k = s - 54;
            cup_prize(x + wave(k), y - arc(18, k, 22), (k / 3) % 3);
            burst(x, y, t - 27, GOLD);
        }
        if (t >= 11 && t < 23) {
            emote(PILOT, ANGER, t - 11);
            emote(b, ANGER, t - 11);
        }
        if (t >= 34) {
            emote(PILOT, DOTS, t - 34);
            emote(b, DOTS, t - 34);
        }
        if (t >= 38) burst(x, y, t - 38, CYAN);
    } else {
        if (t < 21)
            burst(x, y, t - 12, MINT);
        else
            burst(x, y, t - 22, GOLD);
        if (t >= 22 && t < 37) {
            love_pixel(x, y - 18 - arc(6, t - 22, 15), t < 26 ? 1 : t < 34 ? 3 : 2, PINK);
            for (int side = -1; side <= 1; side += 2) star(x + 19 * side, y - 17, 1 + arc(4, t - 24, 11), GOLD);
        }
        if (t >= 32) emote(b, LOVE, t - 32);
    }
}
