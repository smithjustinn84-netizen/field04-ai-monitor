#include "sketch.h"
#include "life.h"
#include <stdlib.h>

static int toward(int a, int b) {
    return a < b ? 1 : -1;
}
static void windup(int a, int b, int t) {
    if (t < 0 || t > 14) return;
    int d = toward(a, b);
    act(a, POSE_THROW, d, t, d * (t < 10 ? -t / 2 : 5), a == JELLY ? -t / 2 : 0);
}
static void held(int a, int b, int t) {
    if (t < 2 || t >= 10) return;
    int d = toward(a, b), hand = t < 8 ? 32 - t : t == 8 ? 26 : 31;
    plane(show.body[a].x + d * hand, 144 - t * 2 - (a == JELLY ? t / 2 : 0), d, -2, 3, false);
}
static void airborne(int a, int b, int sub, int span, int lift) {
    if (sub < 0 || sub >= span) return;
    int d = toward(a, b);
    int x = lerp(DESK_X(a) + d * 37, DESK_X(b) - d * 29, sub, span);
    plane(x, 124 - arc(lift, sub, span), d, 5 * (2 * sub - span) / span, 3, true);
}
static void hit(int actor, int culprit, int k) {
    static const int bounce[] = {1, 5, 7, 6, 4, 1, 0, 2, 1, 0, 0, 0, 0, 0};
    if (k < 0 || k >= 14) return;
    int d = toward(actor, culprit);
    act(actor, POSE_HIT, d, k, -d * bounce[k], -bounce[k] * (actor == JELLY ? 2 : 1));
}
static void laugh(int actor, int at, int k) {
    if (k >= 0) act(actor, POSE_LAUGH, toward(actor, at), k, 0, k % 3 == 1 ? -4 : 0);
}
static void bounce(int a, int b, int sub) {
    if (sub < 0 || sub >= 14) return;
    int d = toward(a, b);
    plane(DESK_X(b) - d * (29 + sub), 124 - 3 * sub + sub * sub / 2, d, 5 - sub * 10 / 13, 3, false);
}
static void single(void) {
    prank_t p = show.gag;
    int a = p.from, b = p.to, t = show.t, d = toward(a, b), land = prank_impact(p);
    bool duck = p.outcome == DUCK, caught = p.outcome == CATCH;
    int victim = duck ? 3 - a - b : b;
    windup(a, b, t);
    // Recognize the thrower, wherever the guest is sitting this time.
    const friendship_t *pair = NULL;
    if ((life.signals.regulars & duo(a, b)) == duo(a, b))
        pair = bond(a, b);
    else if (life.signals.regulars & SEAT(b))
        pair = guest_bond(life.seated[a], b);
    else if (life.signals.regulars & SEAT(a))
        pair = guest_bond(life.seated[b], a);
    if (pair && t >= 4 && t < 14 && (pair->bond <= -4 || (b == BOT && !life.seated[b] && pair->hits)))
        act(b, POSE_GLARE, -d, t, 3 * d, 0);
    if (duck && t >= 15 && t < 33) {
        int drop = lerp(0, 34, t - 17, 4) - lerp(0, 34, t - 24, 5);
        act(b, t < 27 ? POSE_TRACK : POSE_PEEK, t <= 22 ? -d : d, t, 0, drop);
    }
    if (t >= land - (victim == BOT ? 4 : 8) && t < land)
        act(victim, POSE_TRACK, -d, t, 0, victim == JELLY ? -4 : 0);
    if (t >= land) {
        int k = t - land;
        if (caught) {
            if (k < 13) act(b, k < 4 ? POSE_TRACK : POSE_BLISS, -d, k, arc(6, k, 5) * d, 0);
            if (k >= 2 && k < 14) act(a, POSE_PANIC, d, k, 0, -arc(6, k - 2, 6));
        } else {
            hit(victim, a, k);
            if (k >= 2 && k < 14) laugh(a, victim, k - 2);
            if (duck && k < 14) laugh(b, victim, k);
        }
    }
    cast();
    held(a, b, t);
    int lift = duck ? 12 : abs(a - victim) > 1 ? 68 : a == JELLY ? 58 : a == BOT ? 41 : 53;
    airborne(a, victim, show.sub - 20, 2 * (land - 10), lift);
    if (caught && t >= land && t < land + 13) {
        int k = t - land, x = DESK_X(b) - 32 * d, y = 124 + lerp(0, 33, k - 7, 6);
        hand(b, DESK_X(b) - d * 16, 148, x, y + 4, 0);
        plane(x - d * 5, y, d, 1, 3, false);
        if (k >= 3) emote(a, pair && pair->bond >= 4 ? LOVE : QUESTION, k - 3);
    } else if (!caught)
        bounce(a, victim, show.sub - 2 * land);
    if (duck && t >= 28 && t < 35) emote(b, DOTS, t - 28);
}
static void conspiracy(void) {
    int a = show.gag.from, b = show.gag.to, c = 3 - a - b, t = show.t;
    int team[2] = {a, c};
    for (int i = 0; i < 2; i++) {
        int x = team[i], d = toward(x, team[1 - i]);
        if (t < 13)
            act(x, POSE_PEEK, d, t, d * 3, arc(7, t - 4 - i * 3, 5));
        else if (t < 27)
            windup(x, b, t - 12);
        else if (t < 40)
            act(x, POSE_PEEK, toward(x, b), t, 0, 0);
        else
            laugh(x, b, t - 40 + i);
    }
    if (t < 35)
        act(b, POSE_TYPE, 1, t, 0, 0);
    else if (t < 39)
        act(b, POSE_PANIC, t % 2 ? 1 : -1, t, 0, -3);
    else if (t < 53)
        hit(b, a, t - 39);
    else
        act(b, POSE_GLARE, toward(b, a), t, 0, 0);
    cast();
    if (t < 6) emote(a, IDEA, t);
    if (t >= 6 && t < 13) emote(c, IDEA, t - 6);
    for (int i = 0; i < 2; i++) {
        int x = team[i];
        held(x, b, t - 12);
        int lift = abs(x - b) > 1 ? 70 : i ? 38 : 51;
        airborne(x, b, show.sub - 44, 34, lift);
        bounce(x, b, show.sub - 78);
    }
    if (t >= 39 && t < 45) burst(DESK_X(b), 112, t - 39, GOLD);
    if (t >= 52) emote(b, ANGER, t - 52);
}
static void war(void) {
    int a = show.gag.from, b = show.gag.to, c = 3 - a - b, t = show.t;
    // First shot, a quick retort, the bystander joining in, then crossfire.
    const int volleys[][4] = {{a, b, 10, 20}, {b, a, 25, 36}, {c, b, 31, 43},
                              {a, c, 40, 53}, {b, c, 45, 55}, {c, a, 48, 60}};
    if (t < 15) windup(a, b, t);
    if (t >= 15 && t < 20) act(b, POSE_TRACK, toward(b, a), t, 0, 0);
    if (t >= 20 && t < 23) hit(b, a, t - 20);
    if (t >= 23 && t < 29) windup(b, a, t - 15);
    if (t >= 21 && t < 36) windup(c, b, t - 21);
    if (t >= 20 && t < 29) laugh(a, b, t - 20);
    if (t >= 30 && t < 36) act(a, POSE_TRACK, toward(a, b), t, 0, 0);
    if (t >= 36 && t < 40) hit(a, b, t - 36);
    if (t >= 40 && t < 44) windup(a, c, t - 30);
    if (t >= 35 && t < 43) windup(b, c, t - 35);
    if (t >= 43 && t < 48) hit(b, c, t - 43);
    if (t >= 38 && t < 53) windup(c, a, t - 38);
    if (t >= 53 && t < 62) hit(c, a, t - 53);
    if (t >= 60 && t < 65) hit(a, c, t - 60);
    if (t >= 48 && t < 62) windup(b, c, t - 48);
    int peg = ceiling_peg(b);
    if (t >= PLANE_STICKS)
        for (int i = 0; i < 3; i++)
            act(i, POSE_TRACK, DESK_X(i) < peg ? 1 : -1, t, 0, 0);
    cast();
    for (unsigned i = 0; i < sizeof volleys / sizeof *volleys; i++) {
        int f = volleys[i][0], to = volleys[i][1], start = volleys[i][2], end = volleys[i][3];
        if (!i || i == 2 || i == 5 || (i == 1 && t >= 23)) held(f, to, t - start + 10);
        airborne(f, to, show.sub - start * 2, 2 * (end - start), abs(f - to) > 1 ? 68 : i % 2 ? 36 : 52);
        bounce(f, to, show.sub - end * 2);
    }
    if (t >= 51 && t < 58) held(b, c, t - 48);
    if (t >= 58) {
        int s = show.sub - 116, d = peg > DESK_X(b) ? 1 : -1;
        int y = lerp(123, 33, s, 14);
        int x = lerp(DESK_X(b) + d * 33, peg, s, 14);
        plane(x, y, d, -8 + (t >= PLANE_STICKS ? wave(t * 3) / 2 : 0), 3, t < PLANE_STICKS);
        if (t >= PLANE_STICKS) burst(peg, 27, t - PLANE_STICKS, GOLD);
        if (t >= 67) emote(b, DOTS, t - 67);
    }
}
static void machine(int t, int d) {
    if (t < 6 || t >= 75) return;
    int x = 200 + d * 41, y = lerp(209, 151, t - 6, 10) + lerp(0, 55, t - 66, 9);
    int barrel = lerp(2, 22, t - 14, 9), fire = (show.sub - 56) % 5;
    bool hot = t >= 28 && t < 57;
    if (hot && fire < 2) barrel -= 4;
    // A tank tread, two brass wheels, pivoting receiver, striped muzzle
    // and a feed hopper that empties as Codex lets rip.
    paint(x - 23, y + 5, 46, 12, INK);
    paint(x - 20, y + 7, 40, 7, 0x42627e);
    for (int j = -1; j <= 1; j += 2) {
        disc(x + j * 14, y + 11, 6, INK);
        disc(x + j * 14, y + 11, 4, 0xeb9741);
        disc(x + j * 14, y + 11, 2, INK);
    }
    paint(x - 10, y - 11, 20, 19, INK);
    paint(x - 7, y - 11, 14, 17, 0x99cce2);
    int yy = y - 20;
    if (t > 12) {
        int ammo = lerp(0, 5, t - 13, 10) - lerp(0, 5, t - 28, 29);
        for (int i = 0; i < ammo; i++) {
            paint(x - 11, yy - 10 - i * 4, 22, 5, INK);
            paint(x - 10, yy - 9 - i * 4, 20, 2, CREAM);
        }
        paint(x - 12, yy - 12, 24, 9, INK);
        paint(x - 10, yy - 10, 20, 5, 0xf7a746);
    }
    int mx = x + barrel * d;
    stroke(x, yy, mx, yy, 16, INK);
    stroke(x, yy, mx, yy, 11, 0x537a92);
    stroke(x, yy - 3, mx, yy - 3, 3, 0xd7f9fb);
    paint(mx - 4, yy - 10, 9, 21, INK);
    paint(mx - 2, yy - 8, 5, 17, GOLD);
    paint(mx - 2, yy - 4, 5, 3, 0xcd5443);
    paint(mx - 2, yy + 3, 5, 3, 0xcd5443);
    disc(x, yy, 12, INK);
    disc(x, yy, 9, 0x668aa7);
    disc(x, yy, 6, 0x21314b);
    disc(x, yy, 4, t >= 23 ? MINT : GOLD);
    if (hot && fire < 3) {
        star(mx + 8 * d, yy - 1, 10 - fire * 2, GOLD);
        paint(mx + d * 12, yy - 8, 3, 3, CREAM);
    }
    if (t >= 9 && t < 20) star(x - d * 9, y - 12 - (t % 3) * 3, 5, MINT);
}
static void payback(void) {
    int t = show.t, b = show.gag.to, d = toward(BOT, b), home = DESK_X(b);
    if (t < 9)
        act(BOT, POSE_PEEK, d, t, 0, 0);
    else if (t < 23)
        act(BOT, POSE_TYPE, d, t, d * 4, (t % 2) * 2);
    else
        act(BOT, t < 66 ? POSE_GLARE : POSE_BLISS, d, t, t >= 28 && t < 57 && t % 3 == 0 ? -d * 5 : 0, 0);
    int recoil = t >= 39 && t < 65 ? wave(t * 3) : 0;
    if (t < 32)
        act(b, POSE_TYPE, -d, t, 0, 0);
    else if (t < 39)
        act(b, POSE_TRACK, -d, t, 0, 0);
    else if (t < 64)
        act(b, POSE_HIT, -d, (t - 39) % 8, recoil, lerp(0, 12, t - 40, 16));
    else
        act(b, t < 72 ? POSE_PANIC : POSE_SHY, -d, t, 0, lerp(12, -12, t - 64, 5) + lerp(0, 12, t - 72, 6));
    if (b == FOX && (show.gag.cast & SEAT(JELLY))) {
        if (t < 37)
            act(JELLY, t < 21 ? POSE_TYPE : POSE_PEEK, -1, t, 0, 0);
        else
            laugh(JELLY, FOX, t - 37);
    }
    cast();
    if (t >= 8 && t < 15) emote(BOT, IDEA, t - 8);
    if (t >= 31 && t < 39) emote(b, BANG, t - 31);
    if (b == FOX && (show.gag.cast & SEAT(JELLY)) && t >= 39 && t < 70) bubbles(329, 103, t);
    machine(t, d);
    // Eleven separate impacts, piled in staggered rows. The crest then
    // subsides so the fox's ears and an extremely guilty face reappear.
    static const int stack[][2] = {{-29, 160}, {0, 160},  {29, 161},  {-14, 148}, {16, 148}, {-30, 137},
                                   {0, 136},   {29, 137}, {-16, 124}, {15, 124},  {0, 111}};
    for (int i = 0; i < 11; i++) {
        int k = show.sub - 56 - 5 * i;
        if (k < 0) break;
        int tx = home + stack[i][0], ty = stack[i][1];
        if (k < 22) {
            int x = lerp(200 + d * 66, tx, k, 22);
            int y = lerp(130, ty, k, 22) - arc(24 + (i * 13) % 35, k, 22);
            plane(x, y, d, lerp(-5, 6, k, 22), 3, true);
        } else {
            int time = (k - 22) / 2;
            int slide = LV_MAX(0, t - 65 + (i % 3));
            int x = tx + (i % 2 ? -1 : 1) * slide;
            int y = ty - arc(6, time, 5) + slide * slide / 2;
            plane(x, y, d, (i % 3 - 1) * 3 + LV_MIN(slide / 2, 5), 4, false);
            if (k < 28) star(x + 7 * d, y - 7, 6 - (k - 22) / 2, GOLD);
        }
    }
    if (t >= 68 && t < 78) emote(b, DOTS, t - 68);
}
void plane_sketch(void) {
    switch (show.gag.kind) {
    case PLANE:
        single();
        break;
    case PLOT:
        conspiracy();
        break;
    case WAR:
        war();
        break;
    case LAUNCHER:
        payback();
        break;
    default:
        cast();
        break;
    }
}
