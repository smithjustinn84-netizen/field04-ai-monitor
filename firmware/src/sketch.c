// Pixel props and camera. The same code paints the simulator and the panel.
// Only these short reactions override a pose. Never write to an agent's mood.
#include "sketch.h"
#include "life.h"
#include <stdlib.h>

sketch_t show;

int lerp(int a, int b, int t, int span) {
    return t <= 0 ? a : t >= span ? b : a + (b - a) * t / span;
}
int arc(int height, int t, int span) {
    return t <= 0 || t >= span ? 0 : 4 * height * t * (span - t) / (span * span);
}
int wave(int t) {
    static const int ripple[] = {0, 2, 3, 4, 4, 3, 2, 0, -2, -3, -4, -4, -3, -2};
    return ripple[(unsigned)t % 14];
}
void star(int x, int y, int r, unsigned c) {
    paint(x - r, y - 1, 2 * r + 1, 2, c);
    paint(x - 1, y - r, 2, 2 * r + 1, c);
    paint(x - 1, y - 1, 3, 3, CREAM);
}
void stroke(int x, int y, int u, int v, int size, unsigned c) {
    int len = LV_MAX(abs(x - u), abs(y - v));
    if (!len) {
        paint(x - size / 2, y - size / 2, size, size, c);
        return;
    }
    for (int i = 0; i <= len; i++)
        paint(x + (u - x) * i / len - size / 2, y + (v - y) * i / len - size / 2, size, size, c);
}
void disc(int x, int y, int r, unsigned c) {
    int w = r;
    for (int j = 0; j <= r; j++) {
        while (w * w + j * j > r * r)
            w--;
        paint(x - w, y - j, 2 * w + 1, 1, c);
        if (j) paint(x - w, y + j, 2 * w + 1, 1, c);
    }
}
void shadow(int x, int y, int w) {
    paint(x - w, y, 2 * w, 2, 0x713347);
    paint(x - w + 3, y + 2, 2 * w - 6, 1, 0x8b413d);
}
void burst(int x, int y, int t, unsigned c) {
    if (t < 0 || t > 6) return;
    for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++)
            if (i || j) {
                int r = (i * j ? 5 : 7) + t * (i * j ? 3 : 4);
                int reach = 6 - t;
                stroke(x + i * r, y + j * r, x + i * (r + reach), y + j * (r + reach), t < 4 ? 3 : 2,
                       i * j ? CREAM : c);
            }
}
void emote(int who, int what, int t) {
    player_t a = show.body[who];
    int d = a.x > 350 ? -1 : a.x < 50 ? 1 : a.av->direction;
    int x = a.x + d * 28, y = LV_MAX(58, a.y - 49 - LV_MIN(4, t));
    if (who == PILOT) {
        if (what == LOVE) d = -d; // Leave room for the bee to land.
        x = a.x + d * 43;
        y = LV_MAX(14, a.y - 5 - LV_MIN(4, t));
    }
    // A tiny outlined speech puff with a pointed tail.
    bool model = what == PORTRAIT && show.body[show.gag.to].av->role;
    int w = model ? 17 : what == DOTS ? 15 : 12;
    for (int i = 0; i < 2; i++) {
        unsigned c = i ? CREAM : INK;
        int dx = w - 2 * i, dy = (model ? 16 : 12) - 2 * i;
        paint(x - dx, y - dy + 4, 2 * dx + 1, 2 * dy - 7, c);
        paint(x - dx + 4, y - dy, 2 * dx - 7, 2 * dy + 1, c);
        paint(x - dx + 2, y - dy + 2, 2 * dx - 3, 2 * dy - 3, c);
        for (int j = 0; j < 6 - 2 * i; j++)
            paint(x - d * 6 - 3 + j / 2, y + dy - 1 + j, 7 - j, 1, c);
    }
    if (what == QUESTION) {
        paint(x - 3, y - 7, 7, 2, INK);
        paint(x - 5, y - 5, 3, 3, INK);
        paint(x + 2, y - 5, 3, 4, INK);
        paint(x - 1, y - 2, 5, 3, INK);
        paint(x - 1, y, 3, 3, INK);
        paint(x - 1, y + 5, 3, 3, INK);
    } else if (what == BANG) {
        paint(x - 2, y - 7, 5, 9, 0xd93047);
        paint(x - 2, y + 4, 5, 4, 0xd93047);
    } else if (what == LOVE) {
        paint(x - 6, y - 5, 5, 3, 0xe5385f);
        paint(x + 2, y - 5, 5, 3, 0xe5385f);
        paint(x - 7, y - 3, 15, 4, 0xe5385f);
        for (int j = 1; j <= 6; j++)
            paint(x - 7 + j, y + j, 15 - j * 2, 1, 0xe5385f);
        paint(x - 5, y - 4, 3, 2, 0xffaaaa);
    } else if (what == ANGER) {
        for (int i = -1; i <= 1; i += 2)
            for (int j = -1; j <= 1; j += 2) {
                stroke(x + 2 * i, y + 6 * j, x + 2 * i, y + 2 * j, 3, 0xdd2d4e);
                stroke(x + 2 * i, y + 2 * j, x + 6 * i, y + 2 * j, 3, 0xdd2d4e);
            }
    } else if (what == IDEA) {
        disc(x, y - 2, 6, INK);
        disc(x, y - 2, 4, GOLD);
        paint(x - 2, y + 4, 5, 2, INK);
        paint(x - 2, y - 4, 3, 3, CREAM);
    } else if (model) {
        avatar_t copy = *show.body[show.gag.to].av;
        copy.pose = POSE_NORMAL;
        copy.frame = 4;
        const avatar_tile_t *tile = avatar_tile(&copy);
        for (int j = 0; j < AV_H; j++)
            for (int i = 0; i < AV_W; i++) {
                unsigned c = tile->data[j][i];
                if (c != UINT32_MAX) paint(x - AV_W / 2 + i, y - AV_H / 2 + j, 1, 1, c);
            }
    } else if (what == PORTRAIT) {
        // The culprit's face in a thought bubble connects the two scenes.
        static const char *const mugshots[] = {"2.......2"
                                               "22.....22"
                                               "223333322"
                                               "233333332"
                                               "231333132"
                                               "433333334"
                                               ".4441444."
                                               "..24442.."
                                               "...555...",
                                               "....4...."
                                               "....2...."
                                               ".2333332."
                                               "321111123"
                                               "314111413"
                                               "314111413"
                                               "321141123"
                                               ".2333332."
                                               "...222...",
                                               "....4...."
                                               "..33333.."
                                               ".3222223."
                                               "322222222"
                                               "221222122"
                                               "222212222"
                                               ".5222225."
                                               "..2.2.2.."
                                               ".5..5..5."};
        static const unsigned colors[][6] = {{0, INK, 0xac4338, 0xff802e, 0xffcf8b, 0xdb2c43},
                                             {0, INK, 0x497395, 0xbad1de, MINT, 0},
                                             {0, INK, 0x9879f4, 0x5cb0ff, GOLD, PINK}};
        int id = show.gag.to;
        for (int j = 0; j < 9; j++)
            for (int i = 0; i < 9; i++) {
                int v = mugshots[id][j * 9 + i] - '0';
                if (v > 0) paint(x - 9 + 2 * i, y - 9 + 2 * j, 2, 2, colors[id][v]);
            }
    } else
        for (int j = -1; j <= 1; j++)
            if (t >= 2 * (j + 1)) paint(x + 6 * j - 1, y, 3, 3, INK);
}

// Telescoping steel rings, a fur sleeve, or a pulsing ribbon of suckers.
// Bend is measured up from the straight path, also for a leftward reach.
void hand(int who, int x, int y, int u, int v, int bend) {
    static const unsigned shade[] = {0x9b3634, 0x38546b, 0x522996};
    static const unsigned fill[] = {0xff823e, 0xaccfe1, 0xb592ff};
    static const unsigned light[] = {0xffca77, 0xedfffc, 0xf7b8ff};
    int dx = u - x, dy = v - y, n = LV_MAX(1, LV_MAX(abs(dx), abs(dy)));
    if (show.body[who].av->role) {
        // A borrowed desk doesn't lend its owner's tentacles or metal arms.
        unsigned sleeve = role_accent(show.body[who].av->role);
        stroke(x, y, u, v, 9, INK);
        stroke(x, y, u, v, 6, sleeve);
        disc(u, v, 7, INK);
        disc(u, v, 5, sleeve);
        disc(u - 1, v - 2, 2, CREAM);
        return;
    }
    if ((show.gag.kind >= KEYBOARD_CAT || playing()) && abs(dy) > abs(dx)) {
        for (int j = 0; j < 3; j++)
            for (int i = 0; i <= n; i++) {
                int a = x + dx * i / n - arc(bend, i, n);
                if (who == JELLY) a += wave(i / 4 + show.t) * LV_MIN(10, LV_MIN(i, n - i)) / 11;
                int b = y + dy * i / n;
                int w = who == JELLY ? 6 - 3 * i / n : 5;
                if (j == 0) paint(a - w - 1, b, 2 * w + 3, 2, INK);
                if (j == 1) {
                    paint(a - w, b, 2 * w + 1, 1, shade[who]);
                    paint(a - w + 2, b, 2 * w - 2, 1, fill[who]);
                }
                if (j == 2) {
                    paint(a - w + 2, b, 2, 1, light[who]);
                    if (who == JELLY && i % 7 < 3) paint(a + w - 2, b, 2, 1, PINK);
                    if (who == BOT && i % 7 == 0) paint(a - w, b, 2 * w + 1, 1, 0x527a94);
                }
            }
    } else
        for (int i = 0; i <= n; i += 2) {
            int a = x + dx * i / n, b = y + dy * i / n - arc(bend, i, n);
            if (who == JELLY) b += wave(i / 3 + show.t) * LV_MIN(10, LV_MIN(i, n - i)) / 10;
            bool joint = who == BOT && i % 10 < 4;
            paint(a - 1, b - (joint ? 6 : 4), 3, joint ? 13 : 10, INK);
            paint(a - 1, b - 3, 3, 8, shade[who]);
            paint(a - 1, b - 3, 3, 5, joint ? 0x537891 : fill[who]);
            paint(a - 1, b - 3, 3, 1, light[who]);
            if (who == JELLY && i % 8 == 0) paint(a - 1, b + 2, 3, 2, PINK);
        }
    disc(u, v, 8, INK);
    disc(u, v, 6, shade[who]);
    disc(u, v - 1, 5, fill[who]);
    if (who == BOT) {
        int d = u > x ? 1 : -1;
        for (int s = -1; s <= 1; s += 2) {
            stroke(u, v + 4 * s, u + 7 * d, v + 5 * s, 5, INK);
            stroke(u, v + 4 * s, u + 7 * d, v + 5 * s, 3, light[who]);
        }
        paint(u - 2, v - 2, 5, 5, MINT);
    } else {
        for (int i = -1; i <= 1; i++)
            paint(u + 4 * i - 1, v - 5, 3, 4, light[who]);
        if (who == JELLY) star(u, v, 3, CREAM);
    }
}
void coffee_cup(int x, int y, int phase) {
    paint(x + 6, y - 6, 8, 12, INK);
    paint(x + 6, y - 4, 6, 8, 0xffb464);
    paint(x + 6, y - 2, 4, 4, INK);
    paint(x - 9, y - 9, 18, 17, INK);
    paint(x - 7, y - 7, 14, 14, 0xcf4a3c);
    paint(x - 7, y - 6, 11, 11, 0xff8752);
    paint(x - 9, y - 9, 18, 3, CREAM);
    paint(x - 6, y - 8, 12, 2, 0x844735);
    paint(x - 4, y - 3, 3, 3, CREAM);
    paint(x + 1, y - 3, 3, 3, CREAM);
    paint(x - 3, y, 6, 2, CREAM);
    paint(x - 1, y + 2, 2, 2, CREAM);
    for (int k = 0; k < 2; k++) {
        int py = (phase + 7 * k) % 15, px = x - 3 + 5 * k + wave(py) / 2;
        paint(px, y - 10 - py, 2, 3, 0xffefd0);
        if (py > 3) paint(px - 1, y - 7 - py, 2, 2, 0xffcca4);
    }
}
void plane(int x, int y, int d, int pitch, int size, bool trail) {
    // Size in half grid units. Pleated wing and gold fold read at both sizes.
    static const char art[11][22] = {"11111................", ".122211111...........", "..1222222211111......",
                                     "...12222222222211111.", "....13333333333333331", "...13444444444441111.",
                                     "..13444444411111.....", ".1333444111..........", "111.1341.............",
                                     ".....131.............", "......1.............."};
    const unsigned pal[] = {0, INK, 0xfffae5, 0xe8aa57, 0x92d6ff};
    if (trail)
        for (int k = 0; k < 2; k++) {
            int dx = 6 * size;
            stroke(x - d * dx, y - size * pitch / 2 - 3 + 6 * k, x - d * (dx + 8 - 3 * k),
                   y - size * pitch / 2 - 3 + 6 * k, 2, k ? GOLD : CREAM);
        }
    for (int j = 0; j < 11; j++)
        for (int i = 0; i < 21; i++)
            if (art[j][i] != '.') {
                int dx = (i - 10) * size / 2, dy = (j - 5) * size / 2 + pitch * dx / 10;
                paint(x + d * dx, y + dy, (size + 1) / 2, (size + 1) / 2, pal[art[j][i] - '0']);
            }
}
void page(int x, int y, int tilt, bool copy) {
    int w = copy ? 14 : 9, h = copy ? 17 : 11;
    for (int j = -h; j <= h; j++) {
        int xx = x - w + j * tilt / h;
        paint(xx, y + j, 2 * w + 1, 1, INK);
        if (j > -h + 1 && j < h - 1) paint(xx + 2, y + j, 2 * w - 3, 1, j < -h + 5 ? 0xffd983 : CREAM);
        if (!copy && j >= -4 && j % 4 == 0 && j <= 4) paint(xx + 4, y + j, 9 - (j == 4 ? 3 : 0), 1, 0x6a91af);
    }
    if (copy) {
        // The fox's two triangular ears, pale cheek tufts and startled eyes.
        for (int j = 0; j < 7; j++) {
            paint(x - 9, y - 8 + j, j + 2, 1, 0xa04f40);
            paint(x + 8 - j, y - 8 + j, j + 2, 1, 0xa04f40);
        }
        paint(x - 9, y - 2, 19, 8, 0xec7e44);
        paint(x - 6, y - 4, 13, 12, 0xff9456);
        for (int i = -1; i <= 1; i += 2) {
            paint(x + 4 * i - 1, y, 3, 4, INK);
            paint(x + 6 * i - 3, y + 5, 6, 3, 0xffdda2);
        }
        paint(x - 1, y + 5, 3, 2, INK);
        paint(x - 5, y + 11, 11, 1, 0x537891);
    }
}
void paper_spray(int x, int y, int t, int d) {
    for (int i = 0; i < 8; i++) {
        int k = t - i % 4;
        if (k < 0 || k > 21) continue;
        int speed = 2 + (i * 5) % 4;
        int xx = x + d * ((i % 3 == 0 ? -1 : 1) * speed * k + wave(k + i));
        int yy = y - (11 + i % 5) * k + 3 * k * k / 4;
        if (xx > 145) xx = 145 - (xx - 145) / 2;
        page(xx, yy, wave(k + 3 * i), false);
    }
}
void bubble(int x, int y, int r) {
    if (r < 2) return;
    int width = r, thickness = r > 15 ? 3 : 1;
    for (int i = 0; i <= r; i++) {
        while (width * width + i * i > r * r)
            width--;
        for (int d = -1; d <= 1; d += 2)
            for (int k = 0; k < 2; k++) {
                int a = k ? i : width, b = k ? width : i;
                paint(x - d * a - thickness / 2, y - b, thickness, thickness, d > 0 ? CREAM : CYAN);
                paint(x - d * a - thickness / 2, y + b, thickness, thickness, d > 0 ? CYAN : PINK);
            }
    }
    if (r > 16) {
        int xx = x - r * 7 / 10, yy = y - r * 6 / 10;
        stroke(xx - 3, yy + 5, xx + 4, yy - 3, 4, 0xfffcf9);
        disc(xx + 10, yy - 6, 2, CREAM);
        stroke(x + r * 7 / 10, y + r / 2, x + r * 6 / 10, y + r * 6 / 10, 3, 0xffbcfa);
    } else
        paint(x - r / 2, y - r / 2, 2, 2, CREAM);
}
void bubbles(int x, int y, int t) {
    for (int k = 0; k < 5; k++) {
        int age = (t + 5 * k) % 22;
        bubble(x + (k % 2 ? 1 : -1) * (18 + k * 4) + wave(age), y - age * 3, 3 + k % 3 * 2);
    }
}

void act(int who, int pose, int dir, int t, int dx, int dy) {
    player_t *a = &show.body[who];
    a->x = actor_home(who) + (who == PILOT ? dx * 2 / 3 : dx);
    a->y = who == PILOT ? show.pad_y + dy * 2 / 3 : 129 + dy;
    a->av->pose = pose;
    a->av->direction = dir;
    a->av->beat = LV_MAX(0, t);
}
static bool sipping(void) {
    return !playing() && !life.blocked && !show.gag.kind && !(show.absent & SEAT(FOX)) && !show.body[FOX].av->role &&
           show.body[FOX].av->mood == MOOD_IDLE && (show.frame + 29) % 107 < 22;
}
static bool typing(int who) {
    return !(show.absent & SEAT(who)) && show.body[who].av->mood == MOOD_WORKING;
}
void atmosphere(void) {
    for (int i = 0; i < 2; i++) {
        int x = i ? 250 : 96, y = i ? 56 : 47;
        if ((show.frame + i * 7) % 21 < 4) paint(x - 1, y, 3, 1, 0xfff0a4);
        // A line of code types itself on each monitor while its owners work.
        // Leave the cursor alone for the fishing gag.
        if (!show.gag.kind && (typing(BOT) || typing(i ? JELLY : FOX))) {
            int col = i ? 260 : 140;
            int tick = (show.frame + 14 * i) % 41;
            int len = LV_MIN(12, tick / 2);
            paint(col - 10, 141, 21, 2, 0x122039);
            paint(col - 8, 141, 3, 1, 0xe78594);
            paint(col - 4, 141, len, 1, MINT);
            if (tick < 24 || tick % 8 < 4) paint(col - 3 + len, 141, 1, 2, CREAM);
        }
    }
    shadow(119, 167, 11);
    bool floating_mug = show.gag.kind == ZERO_G && show.gag.to == FOX && !show.body[FOX].av->role;
    if (!floating_mug && show.gag.kind != COFFEE && show.gag.kind != COFFEE_TRUCE && show.gag.kind != QUIT &&
        show.gag.kind != ROCKET_FUEL && !sipping())
        coffee_cup(119, 159, show.frame % 15);
}

bool sketch_smooth(prank_t p, int t) {
    // Keep the character beats at nine fps. Only moving projectiles and
    // fast grabs get an extra in-between drawing on the 55ms timer.
    if (p.rider) return social_visit(p) || t < ARRIVE || t >= flight_end(p) || guest_smooth(p.kind, t - ARRIVE);
    switch (p.kind) {
    case PLANE:
        return t >= 10 && t < prank_impact(p) + 7;
    case PLOT:
        return t >= 21 && t < 40;
    case LAUNCHER:
        return t >= 28 && t < 63;
    case WAR:
        return t >= 9 && t < 66;
    case COPIER:
        return t >= 26 && t < 49;
    case BOSS:
        return t < 25;
    case BUBBLE:
        return t >= 7 && t < 43;
    case TICKLE:
        return t >= 31 && t < 38;
    case SNACK:
        return t >= 7 && t < 28;
    case LASER:
        return t >= 8 && t < 40;
    default:
        return is_signature(p.kind) && guest_smooth(p.kind, t);
    }
}
role_t preview_role(int preview, int column) {
    static const role_t roles[][PREVIEW_COLS] = {{SONNET, OPUS, FABLE, VISITOR}, {NEON, CARBON, ASTRA, SOL}};
    return roles[preview - 1][column];
}

// A temporary cast list above the desks. It uses the same scratch tile
// as the workers, without adding any jobs, values or touch destinations.
static void guest_window(int preview, uint32_t frame) {
    paint(0, 0, ROOM_W, 87, 1 == preview ? 0x241e3b : 0x18253d);
    paint(0, 0, ROOM_W, 18, 0x17152d);
    paint(0, 18, ROOM_W, 1, 0x895761);
    paint(0, 86, ROOM_W, 1, 0xffb76c);
    paint(0, 87, ROOM_W, 2, 0x422037);
    paint(5, 2, 52, 14, 0x473453);
    paint(343, 2, 52, 14, 0x473453);
    for (int i = 0; i < PREVIEW_COLS; i++) {
        int x = 50 + 100 * i;
        avatar_t av = {.role = preview_role(preview, i), .frame = frame + 7 * i, .mood = MOOD_WORKING,
                       .bg = UINT32_MAX};
        unsigned color = role_accent(av.role);
        if (i) paint(x - 50, 24, 1, 57, 0x514163);
        shadow(x, 72, 23);
        int phase = (frame + i * 13) % 39;
        if (phase < 10) star(x + (i & 1 ? 32 : -32), 36, phase < 5 ? 2 : 1, color);
        const avatar_tile_t *tile = avatar_tile(&av);
        for (int j = 0; j < AV_H; j++)
            for (int k = 0; k < AV_W; k++) {
                uint32_t pixel = tile->data[j][k];
                if (pixel != UINT32_MAX) paint(x - AV_W + k * 2, 21 + j * 2, 2, 2, pixel);
            }
    }
}

// The preview borrows the prop renderer and its shared sprite tile only.
// The working cast, hit targets and saved scores are left untouched.
static void preview_scene(const gallery_t *g, int half) {
    paint(0, 0, ROOM_W, 89, 0x17152d);
    paint(79, 0, 242, 86, 0x2d254c);
    for (int i = 0; i < 18; i++) {
        int x = 84 + (37 * i) % 231, y = 4 + (13 * i) % 61;
        if ((i + show.frame / 4) % 7 == 0) star(x, y, 2, GOLD);
        else paint(x, y, 1, 1, 0x886d9d);
    }
    for (int i = 0; i < 2; i++) {
        int x = i ? 321 : 0;
        paint(x + 5, 3, 69, 16, 0x473453);
        paint(x + 5, 60, 69, 21, i ? 0x34536b : 0x693454);
        for (int j = 0; j < 4; j++)
            paint(i ? 312 + j * 2 : 79 + j * 2, 0, 2, 83, j % 2 ? 0x883257 : 0xb74759);
        paint(x + 5, 48, 69, 1, 0x60476c);
    }
    paint(79, 82, 242, 4, 0xaa5258);
    paint(0, 86, ROOM_W, 1, 0xffb76c);
    sketch_t live = show;
    avatar_t cast[AI_COUNT] = {0};
    show = (sketch_t){.mini = true, .gag = g->cue, .t = g->beat, .sub = g->beat * 2 + half, .frame = live.frame};
    for (int i = 0; i < AI_COUNT; i++) {
        if (!(g->cue.cast & SEAT(i))) continue;
        cast[i] = (avatar_t){.who = i, .role = i == g->partner ? REGULAR : g->role, .mood = MOOD_IDLE,
                             .frame = live.frame + 11 * i, .bg = UINT32_MAX};
        show.body[i].av = &cast[i];
    }
    guest_sketch();
    show = live;
}
void draw_sketch(prank_t p, int beat, int half, uint32_t frame, avatar_t actors[AI_COUNT], int absent,
                 const gallery_t *gallery) {
    static avatar_t understudy[AI_COUNT];
    if (rehearsing()) {
        for (int i = 0; i < AI_COUNT; i++)
            understudy[i] = (avatar_t){.who = i, .mood = MOOD_IDLE, .scale = 6, .bg = UINT32_MAX};
        if (life.now.airborne) {
            int crew = partner_of(life.now);
            role_t role = guest_role(life.now.guest);
            p = (prank_t){.kind = signature_of(role, 0),
                          .rider = role,
                          .from = PILOT,
                          .to = crew,
                          .cast = SEAT(crew),
                          .outcome = crew == FOX ? RIGHT_WINDOW : 0,
                          .visit = life.now.airborne};
        } else if (life.now.guest)
            understudy[life.now.guest_seat].role = guest_role(life.now.guest);
        actors = understudy;
        absent = 0;
    }
    if (playing()) beat = life.now.t;
    life.cat_x = -100;
    show = (sketch_t){.gag = p, .t = beat, .sub = beat * 2 + half, .frame = frame, .absent = absent};
    for (int i = 0; i < AI_COUNT; i++) {
        show.body[i].av = &actors[i];
        actors[i].frame = frame + 11 * i + 1;
        bool posing = p.kind < GAG_COUNT && (p.cast & SEAT(i));
        act(i, posing ? POSE_FOCUS : POSE_NORMAL, i == JELLY ? -1 : 1, beat, 0, 0);
    }
    switch (p.kind) {
    case KEYBOARD_CAT:
    case COFFEE_TRUCE:
    case SIGNAL_HOME:
        story_sketch();
        break;
    case QUIET: {
        if (playing()) {
            life_sketch();
            break;
        }
        bool sip = sipping() && !work_op(FOX);
        if (!gallery->page && !life.panel) work_poses();
        int k = (frame + 29) % 107;
        if (sip) act(FOX, k >= 6 && k < 16 ? POSE_BLISS : POSE_PEEK, 1, k, 0, 0);
        cast();
        if (sip) {
            int reach = lerp(0, 48, k, 6) - lerp(0, 48, k - 15, 6);
            hand(FOX, 87, 150, 119 - reach + 11, 159 - reach / 2, 3);
            coffee_cup(119 - reach, 159 - reach / 2, frame % 15);
        }
        if (!gallery->page && !life.panel) work_props();
        break;
    }
    case PLANE:
    case WAR:
    case LAUNCHER:
    case PLOT:
        plane_sketch();
        break;
    case BOSS:
    case RAVE:
    case COPIER:
    case QUIT:
        group_sketch();
        break;
    default:
        if (p.rider) flyby_sketch();
        else if (is_signature(p.kind)) guest_sketch();
        else desk_sketch();
        break;
    }
    if (p.payback && beat < 8) emote(p.from, PORTRAIT, beat);
    if (gallery->cue.kind) preview_scene(gallery, half);
    else if (gallery->page) guest_window(gallery->page, frame);
    if (!gallery->page && !work_previewing()) life_after();
    album_draw();
    stage_present();
}
