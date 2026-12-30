// A passing visitor rides the prop layer. The three real desks keep their
// cached sprites, status lights, usage meters and thread links throughout.
#include "life_art.h"
#include <string.h>

static void nameplate(int x, int y, const char *name) {
    // Five columns, seven bits each. Only the fixed cast names are printed.
    static const uint8_t font[26][5] = {
        ['A' - 'A'] = {126, 9, 9, 9, 126},   ['B' - 'A'] = {127, 73, 73, 73, 54}, ['C' - 'A'] = {62, 65, 65, 65, 34},
        ['E' - 'A'] = {127, 73, 73, 73, 65}, ['F' - 'A'] = {127, 9, 9, 9, 1},     ['I' - 'A'] = {65, 65, 127, 65, 65},
        ['L' - 'A'] = {127, 64, 64, 64, 64}, ['N' - 'A'] = {127, 4, 8, 16, 127},  ['O' - 'A'] = {62, 65, 65, 65, 62},
        ['P' - 'A'] = {127, 9, 9, 9, 6},     ['R' - 'A'] = {127, 9, 25, 41, 70},  ['S' - 'A'] = {38, 73, 73, 73, 50},
        ['T' - 'A'] = {1, 1, 127, 1, 1},     ['U' - 'A'] = {63, 64, 64, 64, 63},  ['V' - 'A'] = {31, 32, 64, 32, 31}};
    x -= 3 * (int)strlen(name) - 1;
    for (; *name; name++, x += 6) {
        unsigned letter = (*name & ~32) - 'A';
        if (letter >= 26) continue;
        for (int i = 0; i < 5; i++)
            for (int j = 0; j < 7; j++)
                if (font[letter][i] & (1 << j)) paint(x + i, y + j - 3, 1, 1, CREAM);
    }
}

// A low brass saucer. The name sits in the nose between the two running
// lights, leaving both the clock and the entire desk row unobstructed.
static void skiff(int x, int y, int t, const char *name, unsigned accent) {
    const unsigned copper = 0xbc5347, amber = 0xff894c, steel = 0x5c557c;
    for (int side = -1; side <= 1; side += 2) {
        int u = x + 25 * side, fire = 3 + (t + (side > 0 ? 2 : 0)) % 4;
        paint(u - 8, y + 5, 17, 7, INK);
        paint(u - 6, y + 9, 13, 2, steel);
        paint(u - 5, y + 12, 11, 3, 0x397eb8);
        paint(u - 3, y + 12, 7, fire + 1, CYAN);
        paint(u - 1, y + 12, 3, fire + 3, CYAN);
        paint(u - 1, y + 12, 3, fire, CREAM);
    }
    paint(x - 31, y - 11, 63, 21, INK);
    paint(x - 37, y - 8, 75, 16, INK);
    paint(x - 41, y - 5, 83, 10, INK);
    paint(x - 44, y - 2, 89, 5, INK);
    paint(x - 29, y - 8, 59, 16, copper);
    paint(x - 35, y - 6, 71, 12, amber);
    paint(x - 39, y - 3, 79, 6, GOLD);
    paint(x - 42, y, 85, 1, amber);
    paint(x - 29, y - 9, 59, 6, GOLD);
    paint(x - 29, y - 9, 24, 1, CREAM);
    paint(x - 35, y - 6, 7, 2, CREAM);
    paint(x - 26, y - 5, 53, 10, INK);
    paint(x - 24, y - 6, 49, 12, INK);
    paint(x - 22, y + 5, 45, 1, 0x332d50);
    paint(x - 25, y + 6, 51, 1, amber);
    for (int side = -1; side <= 1; side += 2) {
        int u = x + 31 * side;
        paint(u - 4, y - 2, 9, 6, INK);
        paint(u - 3, y - 3, 7, 8, INK);
        bool lit = ((t / 3) & 1) == (side > 0);
        paint(u - 2, y - 1, 5, 4, lit ? accent : steel);
        if (lit) paint(u - 1, y - 1, 2, 2, CREAM);
    }
    nameplate(x, y, name);
}

void draw_pilot(void) {
    player_t a = show.body[PILOT];
    if (a.x < -AV_W || a.x >= ROOM_W + AV_W) return;
    int d = a.av->direction;
    avatar_t copy = *a.av;
    copy.direction = 1;
    const avatar_tile_t *tile = avatar_tile(&copy);
    for (int j = a.squash; j < AV_H; j++) {
        int row = (j - a.squash) * (AV_H - 1) / (AV_H - 1 - a.squash);
        for (int i = 0; i < AV_W;) {
            unsigned c = tile->data[row][i];
            int end = i + 1;
            while (end < AV_W && tile->data[row][end] == c) end++;
            if (c != UINT32_MAX)
                paint(a.x - AV_W + 2 * (d > 0 ? i : AV_W - end), a.y - AV_H + 2 * j, 2 * (end - i), 2, c);
            i = end;
        }
    }
}

static void wave_hello(int d, int s) {
    player_t a = show.body[PILOT];
    int elbow = a.x + 23 * d, wrist = elbow + d * (5 + wave(2 * s) * 2);
    int top = a.y - 5 + wave(s);
    unsigned sleeve = role_accent(show.gag.rider);
    for (int layer = 0; layer < 2; layer++) {
        unsigned ink = layer ? sleeve : INK;
        int w = layer ? 5 : 8;
        stroke(a.x + d * 13, a.y + 10, elbow, a.y + 11, w, ink);
        stroke(elbow, a.y + 11, wrist, top, w, ink);
        disc(wrist, top, layer ? 4 : 6, ink);
        disc(wrist - 5 * d, top, layer ? 2 : 4, ink);
    }
    paint(wrist - 2, top - 3, 3, 2, CREAM);
}

static void contrail(int d, int elapsed) {
    unsigned accent = role_accent(show.gag.rider);
    for (int i = 0; i < 4; i++) {
        int k = (elapsed + 3 * i) % 12, x = show.pad_x - d * (34 + k * 3), y = show.pad_y + 18 - i * 10;
        if ((d > 0 && x < 0) || (d < 0 && x >= ROOM_W)) continue;
        if (k < 7)
            stroke(x, y, x - d * (14 - k * 2), y, 2, i & 1 ? CREAM : accent);
        else if (k < 10)
            star(x, y, 2, accent);
    }
}

// A previous victim has recognized this particular guest. The plane
// catches the rim and stays lodged there as the visitor beats a retreat.
static void send_back(int b, int d, int t, int s) {
    player_t a = show.body[b];
    int start = a.x - d * 30, end = show.pad_x + d * 41, y = show.pad_y + 18;
    if (t < 7) {
        int x = start + d * arc(11, t, 4) - d * arc(10, t - 3, 4);
        hand(b, a.x - 17 * d, a.y + 17, x, a.y - 5, 4);
        if (t < 4) plane(x, a.y - 12, -d, -2, 3, false);
    }
    if (t >= 4 && t < MAIL_HIT) {
        int span = 2 * (MAIL_HIT - 4), k = s - 8;
        int x = lerp(start, end, k, span), h = lerp(117, y, k, span) - arc(7, k, span);
        plane(x, h, -d, -3, 3, true);
    }
    if (t >= MAIL_HIT) {
        plane(end, y, -d, -2 + wave(t) / 3, 3, false);
        burst(end - 5 * d, y, t - MAIL_HIT, GOLD);
        if (t < MAIL_HIT + 4) emote(PILOT, BANG, t - MAIL_HIT);
    }
}

static void visit(void) {
    static avatar_t pilot;
    prank_t p = show.gag;
    int b = p.to, d = p.outcome & RIGHT_WINDOW ? -1 : 1;
    int t = show.t, s = show.sub;
    bool chase = p.outcome & RETURN_MAIL;
    int end = flight_end(p), depart = end + (chase ? CHASE : 0);
    int feeling = guest_bond(p.rider, b)->bond;
    bool close = rehearsing() ? p.visit == SKY_FIVE : feeling >= 4,
         wary = rehearsing() ? p.visit == CUP_TUSSLE : feeling <= -4;
    pilot = (avatar_t){.role = p.rider, .frame = show.frame, .bg = UINT32_MAX, .mood = MOOD_IDLE};
    show.body[PILOT].av = &pilot;
    show.pad_x = d > 0 ? 81 : ROOM_W - 81;
    show.pad_y = 39 + wave(t) / 2;
    if (t < ARRIVE) {
        int k = LV_MAX(0, 20 - s);
        show.pad_x += d * (arc(7, s - 12, 14) - 140 * k * k / 400);
        show.pad_y -= arc(9, s, 17);
        act(PILOT, t < 8 ? POSE_PEEK : POSE_BLISS, d, t, 0, -arc(7, t - 7, 6));
        act(b,
            t < 7   ? POSE_NORMAL
            : close ? POSE_BLISS
            : wary  ? POSE_GLARE
                    : POSE_TRACK,
            -d, t, 0, close ? -arc(6, t - 7, 6) : 0);
        cast();
        if (t < 8) contrail(d, s);
        if (t >= 8) {
            wave_hello(d, s);
            emote(b, close ? LOVE : wary ? ANGER : QUESTION, t - 8);
        }
        return;
    }
    if (t < end) {
        show.t -= ARRIVE;
        show.sub -= 2 * ARRIVE;
        if (p.visit == SKY_FIVE || p.visit == CUP_TUSSLE)
            sky_greeting(b, d, p.visit == CUP_TUSSLE);
        else if (social_visit(p))
            guest_delivery(p.rider, PILOT, b, p.visit == OLIVE_BRANCH);
        else
            guest_sketch();
        show.t = t;
        show.sub = s;
        return;
    }
    int m = t - end, leave = t - depart, u = s - 2 * depart;
    bool hit = chase && m >= MAIL_HIT;
    int speed = LV_MAX(0, u - 6);
    show.pad_x += d * (arc(7, u, 11) - speed * speed * 3 / 8);
    show.pad_y -= arc(8, u - 3, 23);
    if (hit) show.pad_x -= d * arc(12, m - MAIL_HIT, 8);
    int pose = hit ? (m < MAIL_HIT + 4 ? POSE_HIT : POSE_PANIC) : chase && m >= 7 ? POSE_PEEK : POSE_LAUGH;
    act(PILOT, pose, leave >= 4 ? -d : d, hit ? m - MAIL_HIT : m, 0, hit ? -arc(14, m - MAIL_HIT, 7) : 0);
    int reaction = chase                      ? (m < 4   ? POSE_GLARE
                                                 : m < 7 ? POSE_THROW
                                                 : hit   ? POSE_LAUGH
                                                         : POSE_TRACK)
                   : p.visit == CUP_TUSSLE    ? POSE_SQUINT
                   : social_visit(p) || close ? POSE_BLISS
                                              : POSE_GLARE;
    act(b, leave >= 8 ? POSE_NORMAL : reaction, -d, m, chase ? -d * arc(8, m - 2, 6) : 0,
        hit ? -arc(6, m - MAIL_HIT, 7) : 0);
    cast();
    if (chase) send_back(b, d, m, s - 2 * end);
    if (social_visit(p) && leave < 7) emote(b, p.visit == CUP_TUSSLE ? DOTS : LOVE, leave);
    if (leave >= 5 && leave < 13) contrail(-d, u);
}

void flyby_sketch(void) {
    visit();
    // The cockpit lip is in front. A returning frog can duck into the
    // cabin, and the plane lodges in the rim without covering the name.
    role_t role = show.gag.rider;
    if (show.pad_x >= -44 && show.pad_x < ROOM_W + 44)
        skiff(show.pad_x, show.pad_y + 26, show.frame, role_name(role), role_accent(role));
}
