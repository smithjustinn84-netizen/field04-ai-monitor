// Props share the room's two-pixel grid and the characters' three-unit
// pixels. Draw the cast once between background set pieces and hand props.
#include "life_art.h"
#include "rewards.h"

void reach(int i, int x, int y, int bow) {
    hand(i, actor_x(i) + sign_to(actor_x(i), x) * 21, actor_y(i) + 18, x, y, bow);
}
void chip(int x, int y, int w, int h, unsigned fill, unsigned shine) {
    if (w < 3 || h < 3) return;
    paint(x + 1, y, w - 2, h, INK);
    paint(x, y + 1, w, h - 2, INK);
    paint(x + 2, y + 2, w - 4, h - 4, fill);
    paint(x + 2, y + 2, w - 4, 2, shine);
}
void love_pixel(int x, int y, int s, unsigned color) {
    static const uint8_t heart[] = {0x66, 0xff, 0xff, 0xff, 0x7e, 0x3c, 0x18};
    for (int r = 1; r >= 0; r--)
        for (int j = 0; j < 7; j++)
            for (int i = 0; i < 8; i++) {
                if (heart[j] & (1u << i))
                    paint(x + (i - 4) * s - r, y + (j - 3) * s - r, s + 2 * r, s + 2 * r, r ? INK : color);
            }
    paint(x - 3 * s, y - s * 2, s, s, CREAM);
}
void biscuit(int x, int y, int bites) {
    if (bites >= 3) return;
    for (int j = -10; j <= 10; j++)
        for (int i = -10; i <= 10; i++) {
            int r = i * i + j * j;
            if (r > 102 || (bites > 0 && (i - 7) * (i - 7) + (j + 6) * (j + 6) < 54) ||
                (bites > 1 && (i + 3) * (i + 3) + (j + 8) * (j + 8) < 94))
                continue;
            unsigned c = r >= 79 ? INK : r > 49 && i + j > 0 ? 0xbd582e : 0xffbc61;
            if (((i + 5) * (i + 5) + (j + 3) * (j + 3) < 4) || ((i - 3) * (i - 3) + (j - 2) * (j - 2) < 6) ||
                ((i + 3) * (i + 3) + (j - 5) * (j - 5) < 4) || ((i - 2) * (i - 2) + (j + 5) * (j + 5) < 4))
                c = 0x78312e;
            paint(x + i, y + j, 1, 1, c);
        }
}
void little(int i, int x, int y, int pose, int t, int s) {
    avatar_t av = {.who = i,
                   .frame = (uint32_t)t,
                   .bg = UINT32_MAX,
                   .direction = side(i),
                   .pose = pose,
                   .beat = t,
                   .mood = MOOD_IDLE,
                   .scale = s};
    const avatar_tile_t *tile = avatar_tile(&av);
    for (int j = 0; j < AV_H; j++)
        for (int k = 0; k < AV_W; k++) {
            unsigned c = tile->data[j][k];
            if (c != UINT32_MAX) paint(x + (k - 14) * s, y + (j - 13) * s, s, s, c);
        }
}
void paw(int x, int y, unsigned c) {
    for (int j = -1; j <= 1; j++) paint(x + 4 * j - 1, y - 5 + 2 * abs(j), 3, 3, c);
    paint(x - 3, y + 1, 7, 3, c);
    paint(x - 1, y - 1, 3, 2, c);
}
void sparkle_pal(int x, int y, int t) {
    static const char *const rows[] = {"......##......", ".....#**#.....", ".....#**#.....", "....#****#....",
                                       "####******####", "#************#", ".#**********#.", "..#********#..",
                                       "...#******#...", "..#********#..", "..#***##***#..", ".#**##..##**#.",
                                       ".###......###."};
    for (int j = 0; j < 13; j++)
        for (int i = 0; i < 14; i++) {
            char c = rows[j][i];
            if (c != '.') paint(x + (i - 7) * 2, y + (j - 6) * 2, 2, 2, c == '#' ? INK : j > 8 ? 0xff933d : GOLD);
        }
    for (int d = -1; d <= 1; d += 2) {
        paint(x + 4 * d - 1, y - 2, 2, t % 22 < 2 ? 1 : 4, INK);
        paint(x + 6 * d - 1, y + 2, 3, 2, RUBY);
    }
    paint(x - 1, y + 2, 2, 2, INK);
    paint(x - 2, y - 8, 3, 4, CREAM);
}
void paper_pile(int x, int y, int n) {
    for (int i = 0; i < n; i++) {
        int left = x - 13 + (i % 2 ? 2 : -1), top = y - 5 * i - 5;
        paint(left - 1, top - 1, 29, 7, INK);
        paint(left + 1, top, 25, 4, 0xcdab97);
        paint(left + 1, top, 25, 2, CREAM);
        paint(left + 3 + i % 3 * 6, top, 5, 3, i % 2 ? CYAN : GOLD);
    }
}
void number(int x, int y, int n, int s, unsigned c) {
    static const uint16_t digits[] = {0x7b6f, 0x2c97, 0x73e7, 0x73cf, 0x5bc9, 0x79cf, 0x79ef, 0x7249, 0x7bef, 0x7bcf};
    if (n < 0 || n > 99) return;
    if (n >= 10) {
        number(x - 2 * s, y, n / 10, s, c);
        x += 2 * s;
    }
    for (int i = 0; i < 15; i++)
        if (digits[n % 10] & (1 << (14 - i))) paint(x + i % 3 * s - 3 * s / 2, y + i / 3 * s - 5 * s / 2, s, s, c);
}
void cup_prize(int x, int y, int tilt) {
    for (int i = 0; i < 20; i++)
        for (int j = 0; j < 20; j++) {
            int who = life.now.id == CAT_CUP ? life.now.a : BOT;
            unsigned c = reward_pixel(who, life.now.id == CAT_CUP ? stage_prize(who) : REWARD_GOLD, i, j);
            if (!c) continue;
            int u = i - 10, v = j - 10;
            if (tilt >= 2) {
                u = 10 - j;
                v = i - 10;
            } else if (tilt == 1) {
                u = (i - j) * 7 / 10;
                v = (i + j - 20) * 7 / 10;
            }
            paint(x + u, y + v, tilt == 1 ? 2 : 1, tilt == 1 ? 2 : 1, c);
        }
}
void bot_pal(int x, int y, int t, bool legs) {
    if (legs) {
        for (int d = -1; d <= 1; d += 2) {
            int step = (t % 6 < 3) == (d > 0);
            paint(x + d * 6 - 3, y + 5, 6, 7 - 3 * step, INK);
            paint(x + d * 6 - 2, y + 7, 4, 3 - 2 * step, SKYBLUE);
            stroke(x + d * 8, y + 2, x + d * 14, y + wave(t) * d, 4, INK);
        }
    }
    paint(x - 1, y - 13, 2, 8, INK);
    disc(x, y - 13, 3, INK);
    disc(x, y - 13, 2, legs ? MINT : AMBER);
    chip(x - 11, y - 8, 22, 16, 0x8cb6c6, CREAM);
    chip(x - 9, y - 5, 18, 10, 0x122033, STEEL);
    if (legs)
        for (int d = -1; d <= 1; d += 2) paint(x + 4 * d - 1, y - 1, 3, t % 16 < 2 ? 1 : 4, MINT);
    else {
        paint(x - 6, y, 4, 2, AMBER);
        paint(x + 1, y, 4, 2, AMBER);
    }
}
void sparkles(int x, int y, int t, unsigned c) {
    if (t < 0 || t > 17) return;
    for (int i = 0; i < 4; i++) {
        int k = t - 2 * i;
        if (k >= 0 && k < 10)
            star(x + (i % 2 ? -1 : 1) * (10 + i * 4 + k), y - 3 * k + i * 5, 1 + arc(3, k, 10), i % 2 ? c : CREAM);
    }
}
void life_sketch(void) {
    scene_id_t id = life.now.id;
    // Neutral bookends give a short settle before a cut or a preview loop.
    if (show.t >= moments[id].duration - 1) {
        cast();
        return;
    }
    if (id <= SHIELD)
        life_social();
    else if (id <= GRAVITY)
        life_habit();
    else if (id <= CAT_GIFT)
        life_resident();
    else if (id <= LEAVES)
        life_day();
    else if (id <= BLACKOUT)
        life_rare();
    else if (id <= PEEK)
        life_work();
    else
        life_play();
}
void life_after(void) {
    if (life.panel || life.blocked) return;
    if (!show.gag.kind && !playing()) life_ambient();
    if (life.purr > 0 && life.cat_x >= 0) {
        int n = 15 - life.purr;
        love_pixel(life.cat_x - 14, life.cat_y - 20 - n * 2, n < 9 ? 2 : 1, PINK);
        if (n > 3) love_pixel(life.cat_x + 15, life.cat_y - 14 - n, 1, RUBY);
        for (int d = -1; d <= 1; d += 2)
            stroke(life.cat_x + 23 * d, life.cat_y - 10, life.cat_x + 30 * d, life.cat_y - 14, 2, GOLD);
    }
}
