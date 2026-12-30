// Short duets for a split office. Props move on half beats while the
// actors hold their expressions. Nothing here updates a session or a meter.
#include "sketch.h"
#include "guest_props.h"
#include <stdlib.h>

typedef struct {
    int a, b;    // instigator and partner
    int x, u, d; // their desk centres and the direction of travel
    int t, s;    // beat and half beat
} duet_t;

bool guest_smooth(gag_t k, int t) {
    switch (k) {
    case INKOGNITO:
        return (t >= 9 && t < 21) || (t >= 36 && t < 47);
    case FROG_PRINCE:
        return (t >= 10 && t < 23) || (t >= 30 && t < 42) || (t >= 47 && t < 59);
    case MAESTRO:
        return t >= 10 && t < 37;
    case POPCORN:
        return t >= 10 && t < 22;
    case ZERO_G:
        return (t >= 8 && t < 21) || (t >= 45 && t < 56);
    case FLOWER_POWER:
        return (t >= 7 && t < 19) || (t >= 46 && t < 60);
    case ROCKET_FUEL:
        return (t >= 8 && t < 22) || (t >= 44 && t < 56);
    case AUTO_PAT:
        return t >= 8 && t < 24;
    case DUCK_DROP:
        return (t >= 9 && t < 28) || (t >= 41 && t < 69);
    default:
        return false;
    }
}
static bool regular(int id, int who) { return id == who && !show.body[id].av->role; }
static int recoil(int t, int range) {
    return t < 0 || t >= 6 ? 0 : (int[]){range, range / 2, -range / 2, -range / 3, range / 4, 0}[t];
}
static void sparkle(int x, int y, int t) {
    for (int n = 0; n < 3; n++) {
        int age = (t + 5 * n) % 15;
        if (age < 11) star(x + (n - 1) * 19 + wave(t + n), y - 2 * age, age < 5 ? 3 : 2, n % 2 ? CREAM : GOLD);
    }
}
static void music_note(int x, int y, unsigned color);
static void signal_start(int who, int t) {
    if (show.gag.payback || t >= 8) return;
    player_t p = show.body[who];
    int x = p.x, y = p.y, d = p.av->direction;
    switch (show.gag.kind) {
    case INKOGNITO:
        emote(who, DOTS, t);
        break;
    case STATIC_CLING:
        for (int i = -1; i < 2; i += 2)
            star(x + i * (17 + wave(t)), y - (who == PILOT ? 21 : 32) - t, 2 + t % 3, i < 0 ? CYAN : PINK);
        break;
    case FROG_PRINCE:
        sparkle(x, y + 15, t);
        break;
    case MAESTRO:
        music_note(x + d * 32, y - (who == PILOT ? 9 : 36) - t * 2, GOLD);
        break;
    case POPCORN:
        for (int j = 0; j < 2; j++) {
            int age = (t + j * 4) % 8, u = x + d * (10 + age * 2);
            disc(u, y + 7 - 3 * age, 2 + age / 2, 0x725875);
            disc(u - 1, y + 6 - 3 * age, 1 + age / 2, 0xffceae);
        }
        break;
    case FLOWER_POWER:
    case ROCKET_FUEL:
        emote(who, LOVE, t);
        break;
    case COPYCAT:
        for (int i = -1; i < 2; i += 2) {
            int u = x + i * (13 + t);
            paint(u, y - 20, 2, 7, MINT);
            paint(u - (i == 1 ? 5 : 0), y - 20, 7, 2, MINT);
        }
        break;
    case DUCK_DROP:
        for (int i = 1; i < 4; i++) bubble(x + d * (19 + i * 6), y - 2 * t - 6 * i, i + 1);
        break;
    default:
        emote(who, IDEA, t);
    }
}

// Sonnet's fountain pen leaks. A moustache has a life of its own.
static void moustache(int x, int y, int size) {
    for (int side = -1; side <= 1; side += 2) {
        int w = size * 3;
        for (int pass = 0; pass < 2; pass++) {
            unsigned c = pass ? INK : 0xffe5bd;
            int rim = pass ? 0 : 2;
            for (int i = 0; i <= 9; i++) {
                int xx = x + side * w * i / 9, yy = y + (int[]){0, -1, -1, -1, 0, 1, 2, 2, 2, 1}[i] * size / 4;
                int r = (int[]){3, 5, 6, 6, 6, 5, 5, 4, 3, 2}[i] * size / 6 + rim;
                disc(xx, yy, r, c);
            }
            stroke(x + side * w, y + size / 4, x + side * (w + 3), y - size / 2, 3 + rim * 2, c);
            stroke(x + side * (w + 3), y - size / 2, x + side * (w - 1), y - size, 3 + rim * 2, c);
        }
        if (size >= 5) paint(x + side * 5 - 2, y - 4, 5, 2, 0x6e5a82);
    }
}
static void inkognito(duet_t q) {
    int a = q.a, b = q.b, t = q.t, d = q.d, s = q.s;
    int reach = arc(8, t - 7, 7) - arc(5, t, 8);
    int flick = arc(8, t - 32, 8) - arc(4, t - 27, 6);
    act(a,
        t < 10   ? POSE_PEEK
        : t < 15 ? POSE_THROW
        : t < 35 ? POSE_LAUGH
        : t < 47 ? POSE_PANIC
        : t < 51 ? POSE_HIT
                 : POSE_SHY,
        d, t, d * (reach - recoil(t - 47, 7)), -arc(5, t - 7, 6));
    act(b,
        t < 16   ? POSE_NORMAL
        : t < 21 ? POSE_TRACK
        : t < 25 ? POSE_HIT
        : t < 32 ? POSE_PEEK
        : t < 40 ? POSE_GLARE
                 : POSE_LAUGH,
        -d, t < 21 ? t : t - 21, d * (recoil(t - 21, 8) - flick), -arc(5, t - 34, 7));
    cast();
    player_t p = show.body[a], v = show.body[b];
    signal_start(a, t);
    if (t >= 4 && t < 15) {
        int px = p.x + 24 * d, py = p.y + 13;
        int end = px + d * (t < 9 ? -3 : 17), y = py - (t < 9 ? 25 : 17);
        hand(a, p.x + 14 * d, p.y + 17, px, py, 1);
        stroke(px, py, end, y, 7, INK);
        stroke(px, py, end, y, 4, 0x2fa59f);
        disc(end, y, 4, INK);
        disc(end, y, 2, GOLD);
        if (t < 10) disc(end, y - 5, 3, INK);
    }
    if (t >= 10 && t < 21) {
        for (int i = 2; i >= 0; i--) {
            int k = s - 20 - 2 * i;
            int x = lerp(q.x + 45 * d, q.u, k, 22);
            int y = a == PILOT ? lerp(p.y - 5, 138, k, 22) + arc(9, k, 22) : lerp(121, 138, k, 22) - arc(53, k, 22);
            disc(x, y, 7 - i * 2, 0xffecda);
            disc(x, y, 6 - i * 2, INK);
            if (!i) paint(x - 3, y - 3, 3, 2, 0x9cecff);
        }
    }
    if (t >= 21 && t < 37) {
        int y = v.y + (regular(b, BOT) ? 7 : 11);
        moustache(v.x, y, lerp(2, 7, t - 21, 2) - lerp(0, 1, t - 24, 2));
        burst(v.x, y, t - 21, PINK);
        if (t >= 25 && t < 33) emote(b, regular(b, BOT) ? DOTS : QUESTION, t - 25);
        if (t >= 32) {
            if (regular(b, FOX)) {
                for (int i = -1; i <= 1; i++)
                    stroke(v.x - 17 * d, y + 3 * i, v.x - (18 + 3 * (t - 32)) * d, y + i * 9, 2, CREAM);
            } else if (regular(b, JELLY))
                bubble(v.x, y, lerp(5, 24, t - 32, 5));
            else
                hand(b, v.x - 19 * d, v.y + 21, v.x - 12 * d, y + 3, 4);
        }
    }
    if (t >= 37 && t < 47) {
        int k = s - 74;
        int x = lerp(q.u - 6 * d, q.x, k, 20);
        int y = 138 - arc(57, k, 20) - lerp(0, 6, k, 20);
        if (a == PILOT) {
            // Climb beside the saucer before curling over its rim.
            x = lerp(q.u - 6 * d, q.x + 41 * d, k, 15) - lerp(0, 41 * d, k - 15, 5);
            y = lerp(138, p.y + 5, k, 15);
        }
        if (regular(b, JELLY)) bubble(x, y, a == PILOT ? lerp(24, 0, k - 9, 5) : 24);
        moustache(x, y, 5 + wave(k) / 3 - (a == PILOT && k > 13));
    }
    if (t >= 47 && t < 60) {
        int fall = lerp(0, 21, t - 55, 5);
        int size = a == PILOT ? 4 : 6;
        moustache(p.x, p.y + 7 + fall, lerp(size, 1, t - 56, 4));
        burst(p.x, p.y + 10, t - 47, CYAN);
        if (t >= 50) emote(a, DOTS, t - 50);
    }
}

// A charge from Neon's cube. Even a metal chassis gets a bad hair day.
static void bolt(int x, int y, int u, int v, int t) {
    for (int pass = 0; pass < 2; pass++) {
        int px = x, py = y;
        for (int i = 1; i <= 9; i++) {
            int xx = lerp(x, u, i, 9),
                yy = lerp(y, v, i, 9) - arc(show.gag.rider ? -24 : 32, i, 9) +
                     (i == 9 ? 0 : (i % 2 ? 1 : -1) * (7 + wave(i + 2 * t)));
            stroke(px, py, xx, yy, pass ? 2 : 6, pass ? CREAM : 0x9744d9);
            px = xx;
            py = yy;
        }
    }
}
static void static_cling(duet_t q) {
    int t = q.t, a = q.a, b = q.b, d = q.d, k = t - 17;
    act(a,
        t < 11   ? POSE_PEEK
        : t < 19 ? POSE_THROW
        : t < 43 ? POSE_LAUGH
                 : POSE_SHY,
        d, t, d * (arc(9, t - 12, 7) - arc(5, t - 4, 9)), -arc(5, t - 12, 8));
    act(b,
        t < 13   ? POSE_NORMAL
        : k < 0  ? POSE_TRACK
        : k < 6  ? POSE_HIT
        : k < 19 ? POSE_PANIC
        : k < 28 ? POSE_SQUINT
                 : POSE_GLARE,
        -d, k, k >= 0 && (k < 6 || (k >= 19 && k < 27)) ? (k % 2 ? 4 : -4) : 0, -arc(13, k, 8) - arc(6, k - 20, 6));
    cast();
    player_t p = show.body[a], v = show.body[b];
    signal_start(a, t);
    if (t >= 4 && t < 22) {
        int x = p.x + d * lerp(0, 35, t - 4, 8), y = p.y + 24 - lerp(0, 33, t - 4, 8);
        if (a == PILOT) y = p.y + 10 - lerp(0, 19, t - 4, 8);
        hand(a, p.x + d * 15, p.y + 17, x, y + 5, 3);
        int r = lerp(6, 12, t - 4, 8) - lerp(0, 8, t - 18, 4);
        for (int i = 0; i < 3; i++)
            paint(x - r + i * 2, y - r + i * 2, 2 * r + 1 - 4 * i, 2 * r + 1 - 4 * i,
                  (unsigned[]){INK, PINK, 0xb351bc}[i]);
        star(x, y, r - 2, CYAN);
        if (t >= 9 && t < 15) sparkle(x, y - 9, t);
        if (t >= 14) bolt(x, y, lerp(x, q.u, t - 14, 3), v.y - 20, t);
    }
    if (k >= 0 && k < 32) {
        int h = lerp(5, 32, k, 3) - lerp(0, 33, k - 24, 8), y = v.y - 23;
        for (int i = -3; i <= 3; i++) {
            int x = v.x + 8 * i, top = y - (h * (11 - abs(i))) / 11 + wave(k + 2 * i + 6) / 2;
            int lean = 3 * i + wave(k + 3 * i + 10) / 2;
            for (int j = 0; j < 3; j++) {
                int r = 7 - j * 2;
                unsigned c = j == 0 ? INK : j == 1 ? 0xff922c : 0xffed57;
                int span = LV_MAX(1, y - top);
                for (int l = 0; l < span - j * 2; l++) {
                    int width = r - r * l / span;
                    paint(x + lean * l / span - width, y - l, 2 * width + 1, 1, c);
                }
            }
            if (i % 2 == 0 && k < 21) star(x + lean, top - 2, 2 + k % 2, CYAN);
        }
        if (k >= 4 && k < 28) {
            int x = v.x + 29 * d + wave(t), py = y - h + 7 - arc(13, k - 20, 8);
            if (regular(b, BOT)) {
                // His antenna has magnetized every loose screw.
                for (int i = 0; i < 2; i++) {
                    int u = x - 4 * d + i * 9, h = py + i * 8 + wave(k + i * 7);
                    stroke(u, h, u + 3 * d, h - 11, 7, INK);
                    stroke(u, h, u + 3 * d, h - 11, 4, 0x93ccdd);
                    disc(u, h, 6, INK);
                    disc(u, h, 4, 0xd8faff);
                    stroke(u - 2, h + 2, u + 2, h - 2, 2, 0x4861ab);
                }
            } else if (regular(b, JELLY)) {
                bubble(x, py, 11);
                star(x, py, 5, GOLD);
            } else {
                page(x, py, d * 3, false);
                paint(x - 3, py - 7, 7, 3, PINK);
            }
        }
        burst(v.x, y, k, GOLD);
        if (k > 7 && k < 19) emote(b, BANG, k - 8);
    }
    if (k >= 32 && k < 40) {
        int x = v.x + d * 12;
        stroke(x, v.y - 26, x + 3 * d, v.y - 40, 5, INK);
        stroke(x, v.y - 26, x + 3 * d, v.y - 40, 3, GOLD);
        star(x + 3 * d, v.y - 40, 3, CYAN);
        emote(b, ANGER, k - 32);
    }
}

// Fable reads one page too far. The prince jumps out for a biscuit.
static void biscuit(int x, int y, int r) {
    disc(x, y, r + 2, INK);
    disc(x, y, r, 0xd4692e);
    disc(x - 1, y - 1, r - 1, 0xffbc68);
    for (int i = -1; i <= 1; i++) paint(x + 3 * i - 1, y + (i ? -3 : 1), 3, 3, 0x633243);
}
static void frog_prince(duet_t q) {
    int a = q.a, b = q.b, d = q.d, t = q.t, k = t - 23, s = q.s;
    act(a,
        t < 10   ? POSE_FOCUS
        : t < 19 ? POSE_PANIC
        : t < 42 ? POSE_PEEK
        : t < 55 ? POSE_LAUGH
                 : POSE_NOM,
        d, t, -d * recoil(t - 11, 7), -arc(5, t - 56, 6));
    act(b,
        t < 14   ? POSE_NORMAL
        : k < 0  ? POSE_TRACK
        : k < 5  ? POSE_HIT
        : k < 12 ? POSE_PEEK
        : k < 23 ? POSE_PANIC
                 : POSE_GLARE,
        -d, k, -d * arc(7, k - 10, 9), -arc(6, k - 14, 7));
    show.body[b].squash = arc(4, k, 6);
    cast();
    player_t v = show.body[b], p = show.body[a];
    int ex = q.u - d * 47, ey = 156;
    signal_start(a, t);
    if (t < 31) {
        shadow(ex, 167, 10);
        biscuit(ex, ey, 7);
    }
    int perch = a == PILOT ? 30 : 16;
    int x = p.x + d * perch, y = p.y + (a == PILOT ? 3 : 13);
    if (t >= 6 && t < 63) {
        if (t < 11) {
            y -= arc(11, t - 6, 6);
            sparkle(x, y - 9, t - 6);
        } else if (t < 23) {
            x = lerp(q.x + d * perch, q.u, s - 22, 24);
            y = a == PILOT ? lerp(p.y, 87, s - 22, 24) + arc(16, s - 22, 24)
                           : lerp(139, 87, s - 22, 24) - arc(43, s - 22, 24);
        } else if (t < 47) {
            x = v.x;
            y = v.y - 42 + 3 * show.body[b].squash;
            if (k >= 7 && k < 19) {
                int reach = lerp(0, 12, s - 60, 9) - lerp(0, 12, s - 70, 11);
                int u = lerp(x, ex, reach, 12), h = lerp(y + 6, ey, reach, 12);
                stroke(x, y + 5, u, h, 7, 0x69223d);
                stroke(x, y + 5, u, h, 4, 0xff6997);
                disc(u, h, 4, PINK);
                if (k < 17) biscuit(k < 12 ? ex : u, k < 12 ? ey : h, 7);
            }
            if (k >= 17 && k < 22) {
                biscuit(x, y + 8, 6 - (k - 17));
                for (int i = -1; i <= 1; i++) paint(x + i * (k - 14), y + 8 + 2 * (k - 17), 3, 3, GOLD);
            }
        } else {
            x = lerp(q.u, p.x + perch * d, s - 94, 24);
            y = lerp(87, y, s - 94, 24) - arc(a == PILOT ? -16 : 44, s - 94, 24) + lerp(0, 10, t - 59, 4);
        }
        bool hopping = (t >= 11 && t < 23) || (t >= 47 && t < 59);
        mascot(PRINCE, x, y, 1, t < 8 || t >= 60 ? 1 : 2, hopping);
        if (k >= 0 && k < 5) burst(x, y + 10, k, MINT);
    }
    if (k >= 3 && k < 9) emote(b, QUESTION, k - 3);
    if (k >= 15 && k < 23) emote(b, BANG, k - 15);
    if (t >= 51 && t < 65) emote(b, regular(b, BOT) ? DOTS : ANGER, t - 51);
    if (t >= 60 && t < 66) sparkle(p.x + d * perch, p.y + 7, t);
}

static void music_note(int x, int y, unsigned color) {
    for (int j = 0; j < 2; j++) {
        int r = j ? 0 : 2;
        unsigned c = j ? color : INK;
        disc(x - 3, y + 5, 4 + r, c);
        paint(x - r, y - 10 - r, 3 + 2 * r, 16 + 2 * r, c);
        paint(x - r, y - 10 - r, 8 + 2 * r, 4 + 2 * r, c);
        paint(x + 6 - r, y - 8 - r, 3 + 2 * r, 5 + 2 * r, c);
    }
    paint(x - 5, y + 3, 3, 2, CREAM);
}
static void scorecard(int x, int y, int score) {
    paint(x - 3, y, 7, 26, INK);
    paint(x - 1, y, 3, 25, 0xf6a953);
    for (int i = 0; i < 3; i++) {
        int u = 17 - 2 * i, v = 14 - 2 * i;
        unsigned c = i == 0 ? INK : i == 1 ? 0xf04768 : CREAM;
        paint(x - u, y - v + 3, 2 * u + 1, 2 * v - 5, c);
        paint(x - u + 3, y - v, 2 * u - 5, 2 * v + 1, c);
    }
    int l = x - (score > 9 ? 6 : 0);
    for (int i = 0; i <= (score > 9); i++, l += 11) {
        if (i && score == 10) {
            paint(l - 4, y - 7, 9, 15, INK);
            paint(l - 1, y - 4, 3, 9, CREAM);
        } else {
            paint(l - 2, y - 7, 4, 15, INK);
            paint(l - 4, y - 5, 3, 3, INK);
            paint(l - 4, y + 5, 9, 3, INK);
        }
    }
}
static void maestro(duet_t q) {
    int a = q.a, b = q.b, d = q.d, t = q.t, s = q.s, k = t - 20;
    int score = regular(b, BOT) ? 1 : regular(b, JELLY) ? 11 : 10;
    bool dance = k >= 0 && k < 21;
    act(a,
        t < 8        ? POSE_PEEK
        : t < 41     ? POSE_THROW
        : t < 48     ? POSE_PEEK
        : score == 1 ? POSE_SHY
                     : POSE_BLISS,
        d, t, d * (t < 41 ? wave(t) : 0), -arc(5, t - 9, 7));
    act(b,
        t < 14       ? POSE_NORMAL
        : k < 0      ? POSE_TRACK
        : dance      ? POSE_DANCE
        : score == 1 ? POSE_GLARE
                     : POSE_BLISS,
        -d, k, dance ? 3 * wave(k * 2) : 0, dance ? -arc(15, k % 7, 7) : 0);
    show.body[a].squash = arc(score == 1 ? 5 : 3, t - 48, 12);
    cast();
    player_t p = show.body[a], v = show.body[b];
    signal_start(a, t);
    if (t >= 6 && t <= 41) {
        int x = p.x + d * 26, y = p.y + 5 + wave(t * 2), end = x + d * (14 + wave(t * 2 + 3)),
            h = y - 26 + wave(t * 2) * 2;
        hand(a, p.x + d * 17, p.y + 17, x, y, 3);
        stroke(x, y, end, h, 5, INK);
        stroke(x, y, end, h, 2, CREAM);
        star(end, h, 4, GOLD);
    }
    for (int i = 0; i < 4; i++) {
        int m = s - 20 - 10 * i;
        if (m < 0 || m >= 24) continue;
        // Dive below the clock before the notes drift into the next bay.
        int h = a == PILOT ? lerp(p.y - 13, 65, m, 3) + lerp(0, 31, m - 3, 17)
                           : lerp(107, 96, m, 20) - arc(31, m, 20);
        music_note(lerp(q.x + 38 * d, q.u, m, 20), h - lerp(0, 22, m - 19, 5), (unsigned[]){GOLD, CYAN, PINK, MINT}[i]);
    }
    if (dance) {
        sparkle(v.x, v.y - 39, k);
        for (int i = -1; i <= 1; i += 2) {
            int x = v.x + i * 40, y = v.y + 2 + wave(k * 2 + (i == 1 ? 7 : 0)) * 4;
            music_note(x, y, i > 0 ? PINK : CYAN);
        }
    }
    if (t >= 43 && t < 62) {
        int x = v.x - d * 37, y = v.y - lerp(0, 53, t - 43, 4) + lerp(0, 50, t - 58, 4);
        hand(b, v.x - 18 * d, v.y + 14, x, y + 21, 5);
        scorecard(x, y, score);
        if (t >= 48) emote(a, score == 1 ? DOTS : LOVE, t - 48);
    }
}

// Carbon meant to toast one kernel. The last one takes its time.
static void kernel(int x, int y, int r) {
    for (int j = 0; j < 2; j++) {
        int w = r - j;
        unsigned c = j ? 0xffd267 : 0x64303b;
        disc(x - r / 2, y, w, c);
        disc(x + r / 2, y, w, c);
        disc(x, y - r / 2, w, c);
    }
    disc(x - 1, y - r / 2, r - 2, CREAM);
    paint(x + r / 2 - 1, y, 2, 2, 0xd1772a);
}
static void carton(int x, int y, int h) {
    for (int j = 0; j < h; j++) {
        int w = 10 + j / 6;
        paint(x - w, y - j, w * 2 + 1, 1, INK);
        if (j < 2) continue;
        for (int i = -w + 2; i <= w - 2; i++) paint(x + i, y - j, 1, 1, (i + 18) / 4 % 2 ? 0xe63b4e : 0xffecc3);
    }
    paint(x - 13, y - h, 27, 3, INK);
    paint(x - 11, y - h, 23, 2, CREAM);
}
static void popcorn(duet_t q) {
    int a = q.a, b = q.b, t = q.t, d = q.d, k = t - 24;
    int tub = q.u - d * 52;
    int wiggle = k >= 0 && k < 8 ? (k % 2 ? 3 : -3) : 0;
    act(a,
        t < 11   ? POSE_SQUINT
        : t < 19 ? POSE_THROW
        : t < 31 ? POSE_PANIC
        : t < 49 ? POSE_LAUGH
                 : POSE_PEEK,
        d, t, d * (arc(7, t - 9, 9) - recoil(t - 24, 7)), -arc(5, t - 10, 8));
    act(b,
        k < -8   ? POSE_NORMAL
        : k < 0  ? POSE_PEEK
        : k < 5  ? POSE_HIT
        : k < 17 ? POSE_PANIC
        : k < 29 ? POSE_NOM
                 : POSE_BLISS,
        -d, k, wiggle, -arc(15, k, 7) - arc(10, k - 30, 8));
    cast();
    player_t v = show.body[b], p = show.body[a];
    signal_start(a, t);
    if (t < 52) {
        carton(tub, 167, lerp(3, 19, t, 5) - lerp(0, 16, t - 47, 5));
        if (t >= 4 && k < 0) {
            disc(tub, 146, 4, INK);
            disc(tub, 145, 3, GOLD);
        }
    }
    if (t >= 9 && k < 0) {
        int m = q.s - 20;
        for (int i = 5; i >= 0; i--) {
            int z = m - i;
            if (z < -2) continue;
            int x = lerp(p.x + d * 12, tub, z, 23), y = lerp(p.y + 8, 144, z, 23) - arc(42, z, 23);
            if (a == PILOT) {
                int edge = q.x + 51 * d;
                x = z < 5 ? lerp(p.x + d * 12, edge, z, 5) : lerp(edge, tub, z - 5, 18);
                y = lerp(p.y, 144, z, 23) - arc(12, z, 23);
            }
            y += wave(z + 3 * i + 8) / 2;
            int r = 8 - i;
            disc(x, y, r + 1, 0xaa2039);
            disc(x, y, r, 0xff6632);
            disc(x - 1, y - 1, r - 2, GOLD);
        }
    }
    burst(tub, 145, k, GOLD);
    if (k >= 0 && k < 30) {
        for (int i = 0; i < 13; i++) {
            int m = k - i % 7;
            if (m < 0 || m > 13) continue;
            int x = lerp(tub, q.u + d * (40 - (i * 29) % 71), m, 13);
            int y = lerp(143, 157, m, 13) - arc(48 + (i * 19) % 48, m, 13);
            kernel(x, y, 4 + (i % 3));
        }
        int layers = lerp(0, 4, k, 9) - lerp(0, 4, k - 19, 10);
        for (int j = 0; j < layers; j++)
            for (int i = 0; i < 8 - j; i++)
                kernel(q.u - 42 + 6 * j + 12 * i + wave(t + i) / 2, 163 - 9 * j + wave(i + j) * 2 / 3, 6);
        if (k >= 7 && k < 16) emote(b, regular(b, FOX) ? LOVE : BANG, k - 7);
    }
    if (k >= 24 && k < 34) {
        int x = lerp(tub, q.u, k - 24, 10);
        kernel(x, lerp(155, 133, k - 24, 10) - arc(62, k - 24, 10), 7);
    }
    if (k >= 34) {
        burst(v.x, v.y + 10, k - 34, GOLD);
        emote(b, LOVE, k - 34);
    }
}

static void satellite(int x, int y, int t) {
    for (int i = -1; i < 2; i += 2) {
        int u = x + 17 * i;
        paint(u - 10, y - 2, 21, 5, INK);
        paint(u - 8, y - 7, 17, 15, INK);
        paint(u - 6, y - 5, 13, 11, 0x4861ab);
        for (int j = -1; j <= 1; j++) paint(u + j * 5 - 1, y - 4, 3, 9, (t / 2 + j) % 3 == 0 ? CYAN : 0x76a9ff);
        paint(u - 6, y, 13, 1, INK);
    }
    paint(x - 10, y - 8, 21, 17, INK);
    paint(x - 8, y - 6, 17, 12, 0xff9729);
    paint(x - 8, y - 6, 14, 8, GOLD);
    disc(x, y, 5, INK);
    disc(x, y, 3, CYAN);
    paint(x - 1, y - 1, 2, 2, CREAM);
    paint(x - 4, y - 10, 9, 2, CREAM);
}
// Astra's orbiting satellite forgets to switch gravity back on.
static void zero_g(duet_t q) {
    int t = q.t, k = t - 21, a = q.a, b = q.b, d = q.d, s = q.s;
    int rise = lerp(0, 34, k, 10) - lerp(0, 34, s - 92, 9) + arc(8, k - 30, 7);
    int turn = k < 7 ? 0 : k < 11 ? 1 : k < 23 ? 2 : k < 26 ? 3 : 0;
    act(a,
        t < 10   ? POSE_THROW
        : k < 0  ? POSE_PEEK
        : k < 17 ? POSE_LAUGH
        : k < 28 ? POSE_PANIC
                 : POSE_SHY,
        d, t, d * arc(7, t - 6, 7), 0);
    act(b,
        t < 13   ? POSE_NORMAL
        : k < 0  ? POSE_PEEK
        : k < 26 ? POSE_PANIC
        : k < 33 ? POSE_HIT
                 : POSE_SQUINT,
        -d, k, rise ? wave(t) : 0, -rise);
    show.body[b].turn = d > 0 ? turn : (4 - turn) % 4;
    show.body[b].squash = arc(6, k - 29, 4);
    cast();
    player_t v = show.body[b];
    signal_start(a, t);
    if (t >= 8 && t < 56) {
        int m = lerp(0, 24, s - 16, 24) - lerp(0, 24, s - 90, 22);
        int x = lerp(q.x + (a == PILOT ? 55 * d : 0), q.u, m, 24);
        int y = a == PILOT ? lerp(51, 61, m, 24) + arc(13, m, 24)
                           : lerp(92, 61, m, 24) - arc(10, m, 24);
        y += lerp(0, 6, k - 23, 5) - lerp(0, 6, k, 7);
        if (k >= 0 && k < 25) {
            for (int i = -1; i <= 1; i += 2) {
                for (int j = 0; j < 18; j++) {
                    int u = x + i * (8 + 2 * j);
                    if ((j + t) % 4 != 0) paint(u, y + 6 + 5 * j, 3, 4, j % 3 ? CYAN : CREAM);
                }
                star(x + i * 39, y + 34 + (t % 9) * 5, 3, CYAN);
            }
            int f = 10 + 28 * k / 24;
            page(v.x + wave(f) * 11, v.y + wave(f + 4) * 8, 3 * wave(f) / 2, false);
            int bx = v.x + wave(f + 7) * 11, by = v.y + wave(f + 11) * 8;
            if (regular(b, FOX))
                coffee_cup(bx, by, k);
            else if (regular(b, JELLY)) {
                mascot(DUCKLING, bx, by, -d, 1, k % 5 < 2);
                bubble(bx, by, 13);
            } else
                biscuit(bx, by, 6);
        }
        satellite(x, y, t);
    }
    if (regular(b, FOX) && !show.mini && (k < 0 || k >= 25)) {
        int lift = lerp(0, 8, k + 7, 7) - lerp(0, 8, k - 25, 7);
        coffee_cup(lerp(119, v.x + 44, lift, 8), lerp(159, v.y, lift, 8), t);
    }
    if (k >= 29 && k < 40) {
        burst(v.x, 160, k - 29, CYAN);
        for (int i = 0; i < 3; i++) star(v.x + 6 * wave(i * 5 + t), v.y - 42 + wave(t + i * 5 + 4), 4, GOLD);
        if (k >= 35) emote(a, DOTS, k - 35);
    }
}

static void daisy(int x, int y, int r) {
    for (int i = 0; i < 8; i++) {
        int dx = (int[]){10, 7, 0, -7, -10, -7, 0, 7}[i], dy = (int[]){0, 7, 10, 7, 0, -7, -10, -7}[i];
        int u = x + dx * r / 10, v = y + dy * r / 10;
        disc(u, v, r * 3 / 5 + 2, INK);
        disc(u, v, r * 3 / 5, 0xff7198);
        disc(u - 1, v - 1, r / 3, 0xffd7d0);
    }
    disc(x, y, r + 1, INK);
    disc(x, y, r - 1, GOLD);
    if (r > 6) {
        for (int i = -1; i < 2; i += 2) paint(x + 3 * i - 1, y - 3, 2, 3, INK);
        paint(x - 2, y + 3, 5, 1, INK);
        paint(x - 3, y + 2, 1, 1, INK);
        paint(x + 3, y + 2, 1, 1, INK);
    }
}
// A seed takes root. The bee changes allegiance after the sneeze.
static void flower_power(duet_t q) {
    int t = q.t, a = q.a, b = q.b, d = q.d, k = t - 24, s = q.s;
    act(a,
        t < 9    ? POSE_PEEK
        : t < 19 ? POSE_THROW
        : t < 42 ? POSE_LAUGH
        : t < 57 ? POSE_PANIC
                 : POSE_BLISS,
        d, t, d * (arc(8, t - 7, 8) - recoil(t - 58, 6)), 0);
    act(b,
        t < 16   ? POSE_NORMAL
        : k < 0  ? POSE_TRACK
        : k < 12 ? POSE_PEEK
        : k < 21 ? POSE_SQUINT
        : k < 26 ? POSE_HIT
                 : POSE_SHY,
        -d, k, d * (arc(6, k - 15, 6) - recoil(k - 21, 12)), -arc(8, k - 19, 7));
    cast();
    player_t v = show.body[b], p = show.body[a];
    signal_start(a, t);
    int x = v.x, y = v.y - 55;
    if (t >= 7 && t < 19) {
        int m = s - 14;
        int u = lerp(q.x + 12 * d, q.u, m, 24);
        int h = a == PILOT ? lerp(p.y + 6, 100, m, 24) : lerp(144, 100, m, 24) - arc(46, m, 24);
        disc(u, h, 6, INK);
        disc(u, h, 4, 0x66bf57);
        paint(u - 2, h - 2, 3, 2, 0xf4ff9e);
        star(u - 5 * d, h, 3, GOLD);
    }
    if (t >= 19 && t < 46) {
        int h = lerp(v.y - 29, y, t - 19, 6);
        stroke(x, v.y - 26, x, h, 7, INK);
        stroke(x, v.y - 26, x, h, 4, 0x6ecb53);
        if (t >= 22)
            for (int i = -1; i <= 1; i += 2) {
                stroke(x, h + 16, x + i * 11, h + 12, 8, INK);
                stroke(x, h + 16, x + i * 11, h + 12, 5, MINT);
            }
        if (k >= 0) daisy(x + wave(t) / 2, h, lerp(4, 12, k, 4) - lerp(0, 2, k - 4, 3));
        if (k >= 0 && k < 10) sparkle(x, h, k);
    }
    if (k >= 21 && k < 36) {
        for (int i = 0; i < 11; i++) {
            int dx = ((i * 13) % 33) - 16;
            int px = x + dx * (k - 21) / 3, py = y + lerp(0, 105, k - 21, 14) - arc(18 + i % 3 * 7, k - 21, 14);
            disc(px, py, 4, 0xd24566);
            disc(px - 1, py - 1, 3, i % 2 ? PINK : CREAM);
        }
    }
    if (t >= 30 && t < 70) {
        int m = lerp(0, 28, s - 92, 28);
        int bx = lerp(q.u + 42 * d, p.x + (a == PILOT ? 41 : -35) * d, m, 28);
        int by = lerp(122, 78, t - 30, 10) + wave(t) + arc(20, m, 28);
        if (a == PILOT) by -= lerp(0, 38, m, 28);
        mascot(HONEYBEE, bx, by, m >= 28 && a != PILOT ? d : -d, 2, t % 2);
        if (t >= 59) emote(a, LOVE, t - 59);
        if (t >= 36 && t < 44) emote(b, BANG, t - 36);
    }
}

// The fallback visitor takes a scan, prints a mask and copies every
// move a beat too late. Draw into the prop layer, never swap the actors.
static void mask(int x, int y, avatar_t source, int height) {
    source.frame = 3;
    const avatar_tile_t *tile = avatar_tile(&source);
    int scale = show.gag.rider ? 2 : 3, w = 14 * scale - 1, h = scale * height;
    if (!show.gag.rider) {
        paint(x - 3, y + 12, 7, LV_MIN(19, 165 - y - 12), INK);
        paint(x - 1, y + 12, 3, LV_MIN(17, 164 - y - 12), 0xffb15e);
    }
    int top = y - 13 * scale + 1;
    paint(x - w - 2, top - 2, 2 * w + 4, h + 5, INK);
    paint(x - w, top, 2 * w, h + 1, 0xc6a2ff);
    paint(x - w + 3, top + 2, 2 * w - 6, h - 2, 0x211f40);
    for (int j = 0; j < height; j++)
        for (int i = 0; i < AV_W; i++) {
            unsigned c = tile->data[j][i];
            if (c == UINT32_MAX) continue;
            int u = x + scale * (i - 14), v = y + scale * (j - 13);
            if (i > 0 && i < AV_W - 1) paint(u, v + 2, scale, scale, c);
        }
    for (int i = -1; i <= 1; i += 2)
        for (int k = -1; k <= 1; k += 2) {
            int u = x + i * w, v = top + (k == 1 ? h : 0);
            stroke(u, v, u - i * 9, v, 3, 0xe8b2ff);
            stroke(u, v, u, v - k * 9, 3, 0xe8b2ff);
        }
    if (height < 20) paint(x - w + 1, top + h, 2 * w - 2, 2, MINT);
}
static int mimic_pose(int k) {
    return k < 7 ? POSE_PEEK : k < 15 ? POSE_PANIC : k < 22 ? POSE_GLARE : k < 31 ? POSE_DANCE : POSE_SQUINT;
}
static int mimic_hop(int k) { return arc(15, k - 6, 6) + arc(10, k - 20, 6) + arc(9, k - 26, 6); }
static void copycat(duet_t q) {
    int a = q.a, b = q.b, t = q.t, d = q.d, k = t - 20;
    act(a,
        t < 9    ? POSE_PEEK
        : t < 20 ? POSE_SQUINT
        : k < 37 ? POSE_PEEK
                 : POSE_SHY,
        d, t, d * (arc(6, t - 9, 11) + arc(9, k - 16, 8)), -mimic_hop(k - 3));
    act(b,
        t < 11   ? POSE_NORMAL
        : t < 20 ? POSE_TRACK
        : k < 37 ? mimic_pose(k)
                 : POSE_LAUGH,
        -d, k, -d * arc(9, k - 13, 8), -mimic_hop(k));
    cast();
    player_t p = show.body[a], v = show.body[b];
    signal_start(a, t);
    if (t >= 9 && t < 20) {
        int x = lerp(q.x + d * (a == PILOT ? 35 : 15), q.u, t - 9, 5), y = lerp(97, 150, t - 14, 6);
        if (a == PILOT) y = lerp(p.y, 97, t - 9, 5) + lerp(0, 53, t - 14, 6);
        for (int i = -1; i <= 1; i += 2) {
            stroke(p.x + d * 16, p.y - 3, x + i * 33, y, 2, 0xb979ff);
            star(x + i * 33, y, 3, MINT);
        }
        paint(x - 32, y - 1, 65, 3, MINT);
        paint(x - 32, y, 65, 1, CREAM);
    }
    if (k >= 0 && k < 41) {
        avatar_t copy = *v.av;
        copy.pose = mimic_pose(k - 3);
        copy.direction = d;
        copy.beat = LV_MAX(0, k - 3);
        int drop = lerp(0, 19, k - 36, 5);
        if (a != PILOT) hand(a, p.x + 20 * d, p.y + 14, p.x, p.y + 28, 0);
        mask(p.x, p.y + drop, copy, lerp(2, 20, k, 4) - lerp(0, 18, k - 36, 5));
        if (k >= 12 && k < 19) emote(b, QUESTION, k - 12);
        if (k >= 29 && k < 36) emote(b, ANGER, k - 29);
    }
    if (k >= 41) emote(a, DOTS, k - 41);
}

// The regulars' three replies can also start a new exchange.
static void rocket_fuel(duet_t q) {
    int t = q.t, s = q.s, k = t - 23, a = q.a, b = q.b, d = q.d;
    int buzz = k >= 4 && k < 22;
    act(a,
        t < 12   ? POSE_PEEK
        : k < 4  ? POSE_BLISS
        : k < 16 ? POSE_PANIC
                 : POSE_LAUGH,
        d, t, d * arc(10, t - 6, 14), 0);
    act(b,
        t < 12   ? POSE_NORMAL
        : k < 0  ? POSE_PEEK
        : k < 4  ? POSE_NOM
        : k < 13 ? POSE_PANIC
        : k < 22 ? POSE_TYPE
        : k < 29 ? POSE_SQUINT
                 : POSE_SHY,
        -d, k, buzz ? (k % 2 ? 5 : -5) : 0, buzz ? -arc(14, (k - 4) % 6, 6) : 0);
    show.body[b].squash = arc(6, k - 22, 8);
    if (buzz) show.body[b].av->frame *= 5;
    cast();
    player_t v = show.body[b], p = show.body[a];
    signal_start(a, t);
    int reach = lerp(0, 28, s - 16, 28) - lerp(0, 28, s - 88, 24);
    int start = show.mini ? q.x + 46 * d : 119;
    int x = lerp(start, q.u - d * 11, reach, 28), y = lerp(159, 142, reach, 28) - arc(19, reach, 28);
    if (t >= 6 && t < 57) {
        if (t < 10 || t >= 55)
            hand(a, p.x + d * 20, p.y + 20, x - d * 9, y + 2, 3);
        else if (t < 21 || t >= 44) {
            // Steam jet on the saucer. Reverse thrust for the return.
            int dir = t < 21 ? d : -d;
            paint(x - 14, y + 6, 29, 6, INK);
            paint(x - 12, y + 7, 25, 3, CYAN);
            int flame = 13 + wave(t);
            stroke(x - 13 * dir, y + 8, x - (13 + flame) * dir, y + 8, 6, 0xff5632);
            stroke(x - 13 * dir, y + 8, x - (8 + flame) * dir, y + 8, 3, GOLD);
        } else {
            int hold = lerp(0, 21, t - 24, 5) - lerp(0, 21, t - 39, 4);
            x -= d * hold;
            y += hold / 2;
            hand(b, v.x - 16 * d, v.y + 20, x, y + 2, 3);
        }
    }
    coffee_cup(x, y, t);
    if (k >= 0 && k < 4) emote(b, LOVE, k);
    if (buzz) {
        for (int i = -1; i <= 1; i += 2) {
            int x = v.x + 40 * i;
            for (int j = 0; j < 4; j++) {
                int y = v.y - 19 + ((t * 7 + 13 * j) % 47);
                paint(x - 4, y, 7 + t % 3 * 3, 2, j % 2 ? CYAN : CREAM);
            }
            stroke(v.x + 19 * i, v.y - 35, v.x + 24 * i, v.y - 48, 5, GOLD);
            stroke(v.x + 24 * i, v.y - 48, v.x + 13 * i, v.y - 46, 4, GOLD);
            stroke(v.x + 13 * i, v.y - 46, v.x + 19 * i, v.y - 57, 4, CREAM);
        }
        if (k < 11)
            emote(a, BANG, k - 4);
        else {
            for (int j = 0; j < 4; j++) {
                int age = (t + 3 * j) % 11;
                page(v.x + ((j % 2) ? 1 : -1) * (30 + 2 * age), 157 - 7 * age, wave(t + j), false);
            }
        }
    }
    if (k >= 29 && k < 37) emote(b, DOTS, k - 29);
}
static void glove(int x, int y, int d) {
    // Yoke, four fingers and thumb. Broad white pads with a blue cuff.
    for (int pass = 0; pass < 2; pass++) {
        int rim = pass ? 0 : 2;
        unsigned c = pass ? 0xb2d7ee : INK;
        paint(x - 16 - rim, y - 11 - rim, 32 + rim * 2, 9 + rim * 2, c);
        for (int i = 0; i < 4; i++) {
            int u = x - 12 + 8 * i;
            disc(u, y - 4, 4 + rim, c);
            if (pass) {
                paint(u - 3, y - 8, 6, 6, CREAM);
                paint(u - 2, y - 2, 4, 2, CREAM);
            }
        }
        disc(x - 16 * d, y - 7, 6 + rim, c);
    }
    paint(x - 10, y - 19, 21, 9, INK);
    paint(x - 8, y - 17, 17, 5, 0x4684cb);
    paint(x - 6, y - 16, 7, 2, CYAN);
    disc(x - 16 * d, y - 8, 4, CREAM);
}
static void auto_pat(duet_t q) {
    int t = q.t, d = q.d, a = q.a, b = q.b;
    int k = t - 24, m = t - 36;
    int squash = arc(5, k, 6) + arc(8, m, 6);
    act(a, t < 10 ? POSE_GLARE : t < 42 ? POSE_FOCUS : POSE_BLISS, d, t, d * arc(6, t - 6, 9), 0);
    act(b,
        t < 14   ? POSE_NORMAL
        : t < 24 ? POSE_PEEK
        : squash ? POSE_SQUINT
        : t < 36 ? POSE_PANIC
        : t < 45 ? POSE_SHY
                 : POSE_BLISS,
        -d, k, 0, -arc(5, k - 6, 6) - arc(10, m - 6, 6));
    show.body[b].squash = squash;
    cast();
    player_t p = show.body[a], v = show.body[b];
    signal_start(a, t);
    if (t >= 7 && t < 52) {
        int reach = lerp(0, 24, q.s - 16, 24) - lerp(0, 24, t - 43, 9);
        int x = lerp(p.x + d * 31, q.u, reach, 24), y = lerp(134, 87, reach, 24) - arc(28, reach, 24);
        y += lerp(0, 10, t - 20, 4) + 3 * squash - arc(15, k - 5, 7) - lerp(0, 15, t - 41, 4);
        int h = p.x + 30 * d;
        int top = lerp(113, 67, reach, 24);
        stroke(h, 146, h, top, 11, INK);
        stroke(h, 146, h, top, 7, 0x7192bd);
        stroke(h, top, x, top, 11, INK);
        stroke(h, top, x, top, 7, 0xaed8dd);
        stroke(h, top - 2, x, top - 2, 2, CREAM);
        for (int j = 0; j < abs(x - h); j += 14) paint(h + j * d - 1, top - 4, 3, 9, 0x486682);
        disc(h, top, 7, INK);
        disc(h, top, 5, 0x79b1df);
        disc(h, top, 3, MINT);
        for (int j = 0; j < 6; j++) {
            int v0 = lerp(top, y - 16, j, 6), v1 = lerp(top, y - 16, j + 1, 6);
            int u0 = j % 2 ? -5 : 5;
            stroke(x + u0, v0, x - u0, v1, 5, INK);
            stroke(x + u0, v0, x - u0, v1, 2, GOLD);
        }
        glove(x, y, d);
        if (squash) burst(v.x, y, t < 36 ? k : m, CYAN);
    }
    if (t >= 46 && t < 58) {
        emote(b, LOVE, t - 46);
        if (t >= 51) emote(a, LOVE, t - 51);
    }
}
// Gemini's bubble delivery. One bath toy is followed by its family.
static void duck_drop(duet_t q) {
    int a = q.a, b = q.b, d = q.d, t = q.t, k = t - 28, s = q.s;
    act(a,
        t < 9    ? POSE_SQUINT
        : t < 23 ? POSE_THROW
        : t < 39 ? POSE_LAUGH
        : t < 56 ? POSE_PEEK
                 : POSE_PANIC,
        d, t, d * arc(6, t - 6, 9), -arc(8, t - 58, 7));
    act(b,
        t < 14   ? POSE_NORMAL
        : k < 0  ? POSE_TRACK
        : k < 5  ? POSE_HIT
        : k < 16 ? POSE_PEEK
                 : POSE_LAUGH,
        -d, k, d * recoil(k, 5), -arc(5, k - 10, 6));
    show.body[b].squash = arc(4, k, 6);
    cast();
    player_t p = show.body[a], v = show.body[b];
    signal_start(a, t);
    if (t >= 5 && t < 42) {
        int x = lerp(q.x + d * 25, q.u, s - 18, 28);
        int y = lerp(129, 76, s - 18, 28) - arc(19, s - 18, 28) + lerp(0, 12, s - 46, 10);
        if (t < 24) {
            bubble(x, y, lerp(8, 23, t - 5, 4));
            if (t >= 10 && t < 21)
                for (int j = 0; j < 3; j++) bubble(x - (30 + j * 9) * d, y + wave(t + 4 * j) + 3 * j, 5 - j);
        }
        if (k >= 0) y = v.y - 41 + 3 * show.body[b].squash - arc(12, k - 4, 7);
        mascot(DUCKLING, x, y, -d, t < 8 ? 1 : 2, t % 6 < 3);
        if (t >= 24 && t < 29) burst(x, y, t - 22, CYAN);
        if (k >= 6 && k < 13) emote(b, QUESTION, k - 6);
    }
    for (int i = 0; i < 4; i++) {
        int age = s - 84 - 5 * i;
        if (age < 0 || age >= 32) continue;
        int dx = (int[]){0, 24, -24, 5}[i];
        int x = lerp(q.u, p.x + dx, age, 32);
        int y = lerp(86, p.y + (i ? 21 : -41), age, 32) - arc(i ? 40 : 23, age, 32) + wave(age + i);
        if (i && age < 6) bubble(x, y, 11);
        mascot(DUCKLING, x, y, -d, i ? 1 : 2, age % 6 < 3);
    }
    if (t >= 57) {
        for (int i = 0; i < 4; i++) {
            if (s < 116 + 5 * i) continue;
            int x = p.x + (i == 0 ? 0 : i == 1 ? 24 : i == 2 ? -24 : 5), y = p.y + (i == 0 ? -41 : 21) + wave(t + i);
            mascot(DUCKLING, x, y, i % 2 ? 1 : -1, i ? 1 : 2, t % 4 < 2);
        }
        if (t >= 59 && t < 67) emote(a, BANG, t - 59);
    }
}

void guest_sketch(void) {
    int a = show.gag.from, b = show.gag.to;
    duet_t q = {a, b, actor_home(a), actor_home(b), actor_home(b) > actor_home(a) ? 1 : -1, show.t, show.sub};
    switch (show.gag.kind) {
    case INKOGNITO:
        inkognito(q);
        break;
    case STATIC_CLING:
        static_cling(q);
        break;
    case FROG_PRINCE:
        frog_prince(q);
        break;
    case MAESTRO:
        maestro(q);
        break;
    case POPCORN:
        popcorn(q);
        break;
    case ZERO_G:
        zero_g(q);
        break;
    case FLOWER_POWER:
        flower_power(q);
        break;
    case COPYCAT:
        copycat(q);
        break;
    case ROCKET_FUEL:
        rocket_fuel(q);
        break;
    case AUTO_PAT:
        auto_pat(q);
        break;
    case DUCK_DROP:
        duck_drop(q);
        break;
    default:
        cast();
        break;
    }
}
