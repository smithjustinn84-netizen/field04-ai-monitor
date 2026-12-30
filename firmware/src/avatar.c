// Original 28x26 sprites. Stamp the shaded parts, then pose the face and limbs.
// All three share one scratch tile, including the 1x session and 2x alert icons.
#include "ui.h"
#include <stdlib.h>
#include <string.h>

static avatar_tile_t tile;
static void P(int x, int y, uint32_t c) {
    if (x >= 0 && y >= 0 && x < AV_W && y < AV_H) tile.data[y][x] = c;
}
static void R(int x, int y, int w, int h, uint32_t c) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) P(x + i, y + j, c);
}

// Each row ends with a newline. Dots leave the previous layer visible.
static void stamp(int x, int y, const uint32_t *palette, const char *art) {
    int start = x;
    for (; *art; art++) {
        if (*art == '\n') {
            x = start;
            y++;
            continue;
        }
        if (*art != '.') P(x, y, palette[*art - '0']);
        x++;
    }
}
static const uint32_t white = 0xFFFCED, gold = 0xFFCB58;
static void shine(int x, int y, uint32_t c) {
    R(x - 1, y, 3, 1, c);
    R(x, y - 1, 1, 3, c);
    P(x, y, white);
}

static void fox(int mood, uint32_t f) {
    const uint32_t fur[] = {0x391E30, 0x823437, 0xC34B32, 0xF37237, 0xFFA54B,
                            0xFFD68A, 0xFFF2CC, 0xA82B42, 0xF84342, 0xFF8771};
    bool work = mood == MOOD_WORKING, ask = mood == MOOD_WAITING, sleep = mood == MOOD_ASLEEP;
    int beat = f % 16;
    int y = sleep ? 7 : ask ? (beat < 3 ? 1 : 3) : work ? 1 + (beat / 4 % 2) : 2 + (beat >= 10);
    // White-tipped brush swishes behind the scarf.
    static const int swish[] = {0, 0, 1, 2, 3, 3, 3, 2, 1, 0, 0, 0};
    int tail = sleep ? 3 : swish[(f / (work ? 1 : 3)) % 12];
    stamp(0, 9 + tail, fur,
          "..66....\n.665....\n6665....\n66554...\n56443...\n.44332..\n.433332.\n"
          ".2333332\n..2333332\n...1222221\n....11111\n");
    stamp(8, 16, fur,
          "..233333332..\n.23335555332.\n.23356666532.\n.23356666532.\n.12335665321.\n"
          "..123333321..\n..111111111..\n.10001.10001.\n.11111.11111.\n");
    // The ears flatten in sleep and flick independently.
    for (int i = 0; i < 2; i++) {
        int ear = y + (sleep ? 2 : (f + i * 7) % 37 < 2 ? 1 : 0);
        for (int j = 0; j < 7; j++) {
            int x = i ? 22 - j : 6;
            R(x, ear + j, j + 2, 1, j < 2 ? fur[1] : fur[3]);
            if (j > 1) R(x + (i ? 2 : 1), ear + j, j - 1, 1, fur[1]);
            if (j > 3) R(x + (i ? 3 : 2), ear + j, j - 3, 1, fur[9]);
        }
    }
    stamp(4, y + 4, fur,
          "........44444.........\n......444544433.......\n....44444443333333....\n"
          "...4333334433333332...\n..433355333333553332..\n..333333333333333332..\n"
          ".43333333333333333332.\n.33333333333333333332.\n6665333333553333335666\n"
          ".56666533566533566665.\n..566666666666666665..\n....55666666666655....\n"
          "......2255555522......\n");
    int eye = y + 10;
    for (int i = 0; i < 2; i++) {
        int x = 9 + i * 9;
        if (sleep || f % 31 == 0) {
            R(x, eye + 1, 3, 1, fur[0]);
            P(x - 1, eye, fur[0]);
        } else {
            if (work) x += (beat / 4) % 2;
            R(x, eye - ask, 3, 3 + ask, fur[0]);
            P(x, eye - ask, white);
            if (work) R(x + (i ? -1 : 2), eye - 1, 2, 1, fur[1]);
            R(i ? 21 : 7, eye + 3, 2, 1, fur[9]);
        }
    }
    R(14, eye + 2, 2, 1, fur[0]);
    if (ask)
        R(14, eye + 4, 2, 2, fur[0]);
    else if (!sleep) {
        R(14, eye + 4, 2, 1, fur[1]);
        P(16, eye + 3, fur[1]);
    }
    if (sleep) {
        // Curl the brush under the muzzle as a pillow.
        stamp(3, 20, fur,
              "23333444444455556666\n.23333344444455566666\n"
              "..222333333444555566\n...1222223333334445\n.....111122222222\n");
        P(20, 18 - f / 8 % 2, 0xffeed8);
        return;
    }
    int neck = y + 16;
    R(9, neck, 12, 2, fur[7]);
    R(10, neck, 9, 1, fur[8]);
    R(7, neck + 1, 5, 2, fur[8]);
    R(6, neck + 2, 3, 1, fur[7]);
    if (work) {
        R(10, 23, 14, 2, fur[5]);
        R(11, 23, 12, 1, white);
        int x = 17 + beat % 8;
        for (int i = 0; i < 6; i++) R(x + i / 2, 22 - i, 2, 1, 0x52DAD7);
        R(x + 3, 16, 2, 2, white);
        R(16, 23, x - 15, 1, fur[1]);
        R(11, 21, 4, 2, fur[4]);
        R(11, 21, 3, 1, fur[6]);
        R(17, 20, x - 16, 3, fur[2]);
        R(x - 2, 20, 4, 2, fur[3]);
        R(x - 1, 20, 2, 1, fur[5]);
    } else if (ask) {
        int hand = 14 + (beat / 2 % 2);
        R(21, hand, 3, 5, fur[2]);
        R(21, hand, 4, 3, fur[4]);
        R(22, hand, 2, 1, white);
    }
}

static void bot(int mood, uint32_t f) {
    const uint32_t metal[] = {0x0B1827, 0x29465F, 0x527A94, 0x8FB9CC, 0xC9E3E8,
                              0xF3FFFB, 0x1B867F, 0x47E7B0, 0x9CFFDA, 0x123B46};
    bool work = mood == MOOD_WORKING, ask = mood == MOOD_WAITING, sleep = mood == MOOD_ASLEEP;
    int beat = f % 24;
    int x = ask ? 1 : work ? 2 + (beat / 6 % 2) : 2;
    int y = sleep ? 9 : ask ? (beat % 12 < 3 ? 4 : 5) : 5 + (beat > 15);
    uint32_t led = sleep ? metal[2] : ask ? gold : metal[7];
    stamp(7, 17, metal,
          "..1233333321..\n.234555555432.\n.134444444431.\n.123333333321.\n"
          "..1111111111..\n..2332....2332\n.34443...34443\n.22222...22222\n");
    R(x + 10, y - 3, 2, 4, metal[4]);
    R(x + 9, y - 3, 4, 2, led);
    R(x + 10, y - 4, 2, 1, white);
    if (work && beat % 6 < 3) {
        R(x + 6, y - 3, 2, 1, led);
        R(x + 14, y - 3, 2, 1, led);
    }
    stamp(x, y, metal,
          "....45555555555554....\n..455544444444444443..\n.45433333333333333332.\n"
          ".54310000000000000142.\n2541009999999999900142\n"
          "7341009000000000000147\n8341000000000000000148\n7341000000000000000147\n"
          "6341000000000000000146\n2343100000000000001342\n.34431111111111111342.\n"
          "..344444444444444432..\n....22222222222222....\n");
    for (int i = 0; i < 2; i++) {
        int ex = x + 5 + i * 9, ey = y + 5;
        if (sleep || f % 39 == 0)
            R(ex, ey + 2, 4, 1, led);
        else if (work) {
            for (int j = 0; j < 3; j++) R(ex + (i ? 2 - j : j), ey + j, 2, 1, led);
        } else if (ask) {
            R(ex, ey - 1, 4, 5, led);
            R(ex + 1, ey, 2, 3, metal[0]);
            P(ex, ey - 1, white);
        } else {
            R(ex + (beat < 6), ey, 3, 4, led);
            R(ex + (beat < 6), ey, 2, 1, white);
        }
    }
    if (sleep) {
        // A breathing power light.
        R(x + 10, y + 9, 2, 1, f / 8 % 2 ? metal[7] : metal[6]);
    } else {
        R(x + 10, y + 8, 2, ask ? 2 : 1, led);
        if (!ask && !work) {
            P(x + 9, y + 7, led);
            P(x + 12, y + 7, led);
        }
        for (int j = 0; j < 3; j++) R(x + 13 + j * 2, y + 11, 1, 1, j <= (int)(f / 2 % 4) ? metal[6] : metal[3]);
    }
    if (work) {
        R(4, 22, 20, 4, metal[1]);
        R(5, 22, 18, 3, metal[2]);
        for (int j = 0; j < 6; j++) R(5 + j * 3, 23, 2, 1, beat % 6 == j ? metal[8] : metal[4]);
    }
    for (int i = 0; i < 2; i++) {
        int hx = i ? 19 : 5, hy = 19;
        if (work) {
            hx += (i ? -1 : 1) * (beat / 4 % 3);
            hy += ((beat / 2 + i) % 2) * 2;
            R(hx + 1, 17, 2, hy - 16, metal[2]);
        }
        if (ask && i) {
            hx = 22 + beat / 3 % 2;
            hy = 11 + beat / 3 % 2;
            R(20, hy + 3, 3, 6, metal[2]);
            R(hx, hy - 1, 1, 2, metal[5]);
            R(hx + 3, hy - 1, 1, 2, metal[5]);
        }
        if (!work && !(ask && i)) R(hx + 1, 17, 2, 3, metal[2]);
        R(hx, hy, 4, 3, metal[3]);
        R(hx, hy, 4, 2, metal[5]);
        R(hx + 1, hy + 2, 2, 1, metal[2]);
    }
}

static void jelly(int mood, uint32_t f) {
    const uint32_t sky[] = {0x241948, 0x4B308D, 0x6846BF, 0x8460EF, 0x9881FF,
                            0x97B6FF, 0x82E6FF, 0xD4FFFF, 0xE399FF, 0xFFBAE8};
    static const int drift[] = {0, 0, 1, 2, 2, 2, 1, 0, 0, -1, -2, -2, -2, -1};
    bool work = mood == MOOD_WORKING, ask = mood == MOOD_WAITING, sleep = mood == MOOD_ASLEEP;
    int y = sleep ? 9 : 5 + drift[(f / (work ? 1 : 2)) % 14];
    // Five independently curling ribbons, with luminous tips.
    for (int j = 0; j < 5; j++) {
        int x = 5 + j * 4;
        int len = sleep ? 4 : 7 + (j % 2) - (y - 5) / 2 + drift[(f + j * 3) % 14] / 2;
        for (int k = 0; k < len; k++) {
            int dx = drift[(f / (work ? 1 : 2) + j * 3 + k) % 14];
            R(x + dx, y + 12 + k, 3, 1, sky[2]);
            R(x + dx, y + 12 + k, 2, 1, k == len - 1 ? sky[9] : k == len - 2 ? sky[8] : sky[4]);
        }
    }
    stamp(2, y, sky,
          ".........56666.........\n.......567776655.......\n.....5677655555555.....\n"
          "....577655554444455....\n...57655444444444445...\n..5765544444444444488..\n"
          "..6554444444444444448..\n.655444444444444444448.\n.554444444444444444338.\n"
          "55444444444444444433338\n54444444444444444333338\n54444444444444443333338\n"
          "65443344444333444443388\n.688338884433388844388.\n..2333322333332233332..\n");
    shine(9, y + 4, sky[7]);
    P(12, y + 3, sky[7]);
    int eye = y + 8;
    for (int i = 0; i < 2; i++) {
        int x = 7 + i * 10;
        if (sleep || f % 43 == 0)
            R(x, eye + 1, 3, 1, sky[0]);
        else if (work) {
            R(x, eye, 3, 1, sky[0]);
            P(x - 1, eye + 1, sky[0]);
            P(x + 3, eye + 1, sky[0]);
        } else {
            R(x, eye - ask, 3, 3 + ask, sky[0]);
            P(x, eye - ask, white);
            if (ask) P(x + 2, eye + 2, sky[7]);
        }
        R(x + (i ? 2 : -2), eye + 3, 3, 1, sky[9]);
    }
    if (!sleep) {
        R(12, eye + 3, 3, ask || work ? 2 : 1, sky[0]);
        if (!ask) {
            P(11, eye + 2, sky[0]);
            P(15, eye + 2, sky[0]);
        }
        if (work) R(12, eye + 4, 3, 1, sky[9]);
    }
    // A little comet skims around the crown, then settles when asleep.
    int phase = (f / (work ? 1 : 3)) % 28;
    int dx = sleep ? 0 : phase < 14 ? phase - 7 : 20 - phase;
    int sx = 13 + dx, sy = y - 1 + (dx * dx) / 16;
    if (!sleep) {
        P(sx - 3, sy, sky[7]);
        P(sx - 4, sy + 1, sky[5]);
        if (work || ask) shine(2, y + 4 + drift[f % 14], sky[6]);
        if (work) shine(25, y + 4 - drift[f % 14], sky[9]);
    }
    if (sleep) {
        // A drifting dream bubble.
        int k = f % 28, bx = 4 + k / 8, by = 11 - k / 3;
        R(bx - 1, by - 2, 3, 1, 0x89b7ee);
        R(bx - 1, by + 2, 3, 1, 0x89b7ee);
        R(bx - 2, by - 1, 1, 3, 0x89b7ee);
        R(bx + 2, by - 1, 1, 3, 0x89b7ee);
        P(bx - 1, by - 1, white);
    }
    shine(sx, sy, gold);
    P(sx, sy - 2, gold);
    P(sx, sy + 2, gold);
}

// Short acting beats sit on top of the real mood. The bridge remains the
// only source for the status labels and no animation sends a host command.
static void heart(int x, int y, unsigned c) {
    R(x, y, 2, 1, c);
    R(x + 3, y, 2, 1, c);
    R(x, y + 1, 5, 1, c);
    R(x + 1, y + 2, 3, 1, c);
    P(x + 2, y + 3, c);
}
// Occasional idle loops. They stop immediately on real work or a question.
static void idle_play(int who, uint32_t f) {
    if (who == AI_CLAUDE) {
        // Two paws lift a little cup and the fox closes its eyes for a sip.
        int k = (f + 28) % 107;
        if (k >= 22) return;
        int y = k < 6 ? 22 - k : k >= 16 ? 17 + k - 16 : 17;
        if (k >= 6 && k < 15) {
            int ey = 12 + (f % 16 >= 10);
            for (int x = 9; x < 20; x += 9) {
                R(x, ey, 3, 3, 0xf37237);
                R(x, ey + 1, 3, 1, 0x421933);
            }
        }
        R(11, y, 8, 6, 0x21425b);
        R(12, y + 1, 6, 4, 0x50b9be);
        R(11, y, 8, 1, white);
        R(13, y + 1, 4, 1, 0x785044);
        R(9, y + 2, 3, 2, 0xffac5a);
        R(18, y + 2, 3, 2, 0xffac5a);
        P(16 + k / 3 % 2, y - 2, white);
        P(15 + k / 3 % 2, y - 3, 0xffddba);
    } else if (who == AI_CODEX) {
        // A miniature bouncing ball on the visor.
        int k = (f + 48) % 127;
        if (k >= 33) return;
        int y = 10 + (f % 24 > 15), x = k % 24, b = k % 6;
        R(6, y - 1, 16, 6, 0x0b1827);
        R(6, y + k / 4 % 3, 1, 3, 0x63ffc7);
        R(21, y + 2 - k / 4 % 3, 1, 3, 0x63ffc7);
        R(7 + (x > 12 ? 24 - x : x), y + (b > 3 ? 6 - b : b), 2, 2, white);
    } else {
        // Watch the comet go by, then send up a heart.
        int k = f % 96;
        if (k < 14) heart(19, 9 - k / 2, 0xff92c4);
    }
}

static void celebrate(int who, uint32_t f) {
    int k = f % 18;
    if (who == AI_CLAUDE) { // Reveal the signed-off page with both paws.
        int y = 17 + (k < 4 ? 3 - k : 0);
        R(9, y, 11, 9, 0x753a3d);
        R(10, y, 9, 8, white);
        R(8, y + 3, 3, 3, 0xff993e);
        R(18, y + 3, 3, 3, 0xff993e);
        R(12, y + 3, 2, 2, 0x118663);
        R(13, y + 4, 2, 2, 0x118663);
        for (int j = 0; j < 4; j++) R(14 + j, y + 4 - j, 1, 2, 0x118663);
    } else if (who == AI_CODEX) { // Heart eyes, then a double fist pump.
        int y = 10 + (f % 24 > 15);
        R(6, y, 16, 4, 0x0b1827);
        heart(7, y, 0xff6388);
        heart(16, y, 0xff6388);
        for (int i = 0; i < 2; i++) {
            int x = i ? 23 : 1, top = 13 + ((k / 3 + i) % 2) * 3;
            R(x + 1, top, 2, 21 - top, 0x527a94);
            R(x, top, 4, 3, white);
        }
    } else { // Pop a pair of tiny fireworks.
        for (int i = 0; i < 2; i++) {
            int t = (k + i * 8) % 18, x = i ? 23 : 4;
            if (t < 6)
                shine(x, 15 - 2 * t, gold);
            else if (t < 14) {
                int d = 1 + (t - 6) / 2;
                for (int j = -1; j <= 1; j++)
                    for (int l = -1; l <= 1; l++)
                        if (j || l) P(x + j * d, 5 + l * d + (t - 6) / 3, j * l ? 0xff80d8 : gold);
            }
        }
    }
    if (who != AI_GEMINI) shine(k < 9 ? 3 : 23, 5 + k % 3, gold);
}

// Expression anchors follow the same breathing and hovering cycles as the
// original heads. Keep the big silhouettes legible from across a desk.
static void expression(const avatar_t *a, uint32_t f) {
    static const int bob[] = {0, 0, 1, 2, 2, 2, 1, 0, 0, -1, -2, -2, -2, -1};
    bool fox = a->who == AI_CLAUDE, bot = a->who == AI_CODEX;
    int t = a->beat, d = a->direction, p = a->pose;
    int eye = fox ? 12 + (f % 16 >= 10) : bot ? 10 + (f % 24 > 15) : 13 + bob[f / 2 % 14];
    int x = fox ? 8 : bot ? 7 : 6, gap = fox || bot ? 9 : 10;
    unsigned dark = fox ? 0x3c192a : 0x211636, face = fox ? 0xf37237 : bot ? 0x0b1827 : 0x9881ff;
    unsigned iris = bot ? 0x63ffb4 : dark;
    if (p == POSE_FOCUS || p == POSE_TYPE) return;
    if (bot)
        R(6, eye - 1, 16, 6, face);
    else {
        for (int i = 0; i < 2; i++)
            R(x + i * gap, eye - 1, 5, 4, face);
        R(fox ? 13 : 11, eye + 3, fox ? 5 : 6, 2, fox ? 0xfff2cc : face);
    }
    if (p == POSE_LIGHTS_OUT || p == POSE_BOOT) {
        R(2, eye, 2, 4, 0x344460);
        R(22, eye, 2, 4, 0x344460);
        R(11, eye - 9, 4, 3, 0x527a94);
        R(15, eye + 6, 5, 1, 0x527a94);
        if (p == POSE_BOOT) {
            R(7, eye, 14, 4, 0x1b867f);
            R(8, eye + 1, 12, 2, face);
            R(8, eye + 1, LV_MIN(12, t + 1), 2, iris);
            if (t > 7) R(11, eye - 8, 4, 2, iris);
        } else if (t < 4)
            R(7 + 2 * t, eye + 2, 14 - 4 * t, 1, white);
        return;
    }
    for (int i = 0; i < 2; i++) {
        int xx = x + i * gap;
        if (p == POSE_PANIC) {
            R(xx, eye - 1, 5, 5, white);
            R(xx + 1 + (t / 2) % 2, eye, 2, 3, dark);
            R(xx + (i ? 4 : 0), eye - 3, 2, 1, iris);
        } else if (p == POSE_PEEK || p == POSE_WALK) {
            R(xx, eye, 5, 3, bot ? iris : white);
            R(xx + (d > 0 ? 3 : 0), eye, 2, 3, dark);
            if (i == (d > 0))
                R(xx, eye - 2, 4, 1, iris);
            else
                R(xx, eye - 1, 5, 1, iris);
        } else if (p == POSE_GLARE) {
            R(xx, eye + 1, 5, 1, iris);
            for (int j = 0; j < 3; j++)
                R(xx + (i ? 2 - j : j), eye - 1 + j, 3, 1, iris);
        } else if (p == POSE_SQUINT) {
            for (int j = 0; j < 3; j++)
                R(xx + (i ? (j != 1) : (j == 1)), eye + j, 3, 1, iris);
        } else if (p == POSE_SHY) {
            R(xx + 1, eye + 1, 3, 2, iris);
            R(xx + 1, eye, 3, 1, white);
            R(xx + (i ? 2 : -1), eye + 3, 4, 1, 0xff7788);
        } else if (p == POSE_DANCE) {
            R(xx - 1, eye - 1, 7, 4, 0x15142c);
            R(xx, eye + 3, 5, 1, 0x15142c);
            R(xx, eye, 2, 1, 0x97ffff);
            P(xx + 3, eye, 0xff75e8);
            R(x + 5, eye, gap - 5, 1, 0x15142c);
            int hx = i ? 24 : 0, hy = 12 + ((t / 2 + i) % 2) * 6;
            unsigned arm = fox ? 0xff9b45 : bot ? 0xc9e3e8 : 0xc59bff;
            R(i ? 23 : 3, hy, 2, 22 - hy, arm);
            R(hx, hy - 1, 4, 4, arm);
            R(hx + 1, hy - 2, 2, 2, white);
        } else {
            R(xx + 1, eye + 1, 3, 1, iris);
            P(xx, eye, iris);
            P(xx + 4, eye, iris);
            if (p == POSE_NOM && t % 4 < 2) R(xx, eye + 3, 4, 1, 0xff9775);
        }
    }
    int mx = fox ? 14 : 12, my = eye + 3;
    if (p == POSE_PANIC) {
        R(mx - 1, my, 4, 3, iris);
        R(mx, my + 1, 2, 2, bot ? face : 0xff7394);
    } else if (p == POSE_GLARE || p == POSE_SQUINT || p == POSE_SHY)
        R(mx, my + 1, 3, 1, iris);
    else if (p == POSE_NOM) {
        R(mx - 1, my, 4, 1 + (t % 4 < 2), iris);
        if (t % 4 < 2) R(mx, my + 1, 2, 1, 0xff7394);
    } else {
        R(mx, my + 1, 3, 1, iris);
        P(mx + 3, my, iris);
        if (p == POSE_DANCE || p == POSE_BLISS) P(mx - 1, my, iris);
    }
    if (p == POSE_WALK) {
        // Four contacts in an eight-frame stride. Lift the passing foot.
        R(8, 23, 14, 3, UINT32_MAX);
        int stride = t % 4;
        for (int i = 0; i < 2; i++) {
            int k = (stride + i * 2) % 4;
            int xx = 9 + 6 * i + (k == 0 ? 1 : k == 2 ? -1 : 0);
            R(xx, 22, 4, 3 - (k == 3), 0x823437);
            R(xx, 24 - (k == 3), 4, 1, 0x391e30);
        }
    }
    if (p == POSE_SHY) {
        R(10, 20, 4, 3, 0xffa54b);
        R(15, 20, 4, 3, 0xffa54b);
        R(12, 20, 2, 1, white);
        R(15, 20, 2, 1, white);
    }
}

static void acting(const avatar_t *a, uint32_t f) {
    int who = a->who, d = a->direction, t = a->beat;
    if (a->pose >= POSE_PEEK) {
        expression(a, f);
    } else if (a->pose == POSE_THROW) {
        // Winds up on the opposite side, follows through with a paw,
        // telescoping launcher or a curling tentacle.
        int hand = 14 + d * (t < 8 ? 10 - t / 2 : t == 8 ? 8 : 10);
        int top = t < 10 ? 20 - t * 2 / 3 : 12 + (t - 10);
        unsigned color = who == AI_CLAUDE ? 0xff9944 : who == AI_CODEX ? 0xbad5ed : 0xc693ff;
        for (int i = 0; i <= 7; i++) {
            int x = 14 + d * 5 + (hand - 14 - d * 5) * i / 7;
            int y = 20 + (top - 20) * i / 7;
            if (who == AI_GEMINI) y -= (i > 1 && i < 6) ? 2 : 0;
            R(x - 1, y, 3, 2, who == AI_CODEX && i % 2 ? 0x506781 : color);
        }
        R(hand - 1, top, 4, 3, color);
        R(hand, top, 2, 1, white);
        if (who == AI_CODEX && t >= 10) shine(hand + 2 * d, top - 1, gold);
        if (who == AI_GEMINI && t < 10) shine(hand - 3 * d, top - 4, 0xff99d9);
    } else if (a->pose == POSE_TRACK) {
        if (who == AI_CODEX) {
            R(6, 10, 16, 5, 0x0b1827);
            for (int x = 7; x < 20; x += 9) {
                R(x, 10, 5, 4, white);
                R(x + 2 + d, 10, 2, 3, 0x112538);
            }
        } else {
            int y = who == AI_CLAUDE ? 12 + (f % 16 >= 10) : 13;
            for (int i = 0; i < 2; i++) {
                int x = who == AI_CLAUDE ? 8 + 9 * i : 6 + 10 * i;
                R(x, y - 1, 5, 4, white);
                R(x + 2 + d, y - 1, 2, 3, 0x221834);
            }
        }
    } else if (a->pose == POSE_HIT) {
        if (t < 4) {
            int side = d > 0 ? 23 : 4;
            for (int j = -1; j <= 1; j++) {
                int x = side + d * (t - 1), y = 9 + j * (t + 2);
                R(x - 1, y, 3, 1, gold);
                R(x, y - 1, 1, 3, white);
            }
        }
        if (who == AI_CODEX) { // Blue screen with crossed-out eyes, then reboot.
            R(6, 10, 16, 5, 0x1247aa);
            if (t < 8) {
                for (int x = 7; x < 20; x += 9)
                    for (int j = 0; j < 4; j++) {
                        P(x + j, 10 + j, white);
                        P(x + 3 - j, 10 + j, white);
                    }
            } else {
                R(7, 11, 14, 3, 0x101c37);
                R(8, 12, 2 * (t - 7), 1, 0x63ffb4);
            }
        } else if (who == AI_CLAUDE) { // A stunned fox with spinning stars.
            int y = 12 + (f % 16 >= 10);
            for (int x = 8; x < 20; x += 9) {
                R(x, y, 5, 3, 0xf37237);
                for (int j = 0; j < 3; j++) R(x + (x < 10 ? (j == 1) : (j != 1)), y + j, 3, 1, 0x3c192a);
            }
            R(14, y + 4, 2, 2, 0x3c192a);
            shine(4 + (t * 2) % 19, 2, gold);
            shine(4 + (t * 2 + 9) % 19, 4, white);
        } else { // Indignant little puff of bubbles.
            R(12, 15, 3, 3, 0x291447);
            P(13, 16, 0xff9cab);
            for (int j = 0; j < 4; j++) {
                int x = j % 2 ? 23 : 3, y = 20 - (t * 2 + 5 * j) % 18;
                R(x - 1, y - 2, 3, 1, white);
                R(x - 1, y + 2, 3, 1, 0x71eefe);
                R(x - 2, y - 1, 1, 3, 0x71eefe);
                R(x + 2, y - 1, 1, 3, 0x71eefe);
            }
        }
    } else if (a->pose == POSE_LAUGH) {
        if (who == AI_CODEX) {
            R(6, 10, 16, 5, 0x0b1827);
            for (int x = 7; x < 20; x += 9) {
                R(x, 11, 4, 1, 0x68ffb2);
                P(x, 12, white);
                P(x + 3, 12, white);
            }
        } else if (who == AI_CLAUDE) {
            int y = 12 + (f % 16 >= 10);
            for (int x = 8; x < 20; x += 9) {
                R(x, y, 5, 3, 0xf37237);
                R(x + 1, y, 3, 1, 0x421933);
                P(x, y + 1, 0x421933);
                P(x + 4, y + 1, 0x421933);
            }
            R(13, y + 3, 4, 2, 0x57192e);
            R(14, y + 4, 2, 1, 0xff6584);
        } else
            shine(4, 4 + t % 4, 0xff83b4);
        if (t % 4 < 3) {
            R(1, 8, 3, 1, gold);
            R(2, 5, 2, 1, gold);
            R(3, 6, 2, 1, gold);
        }
    }
}

// The office draws directly onto its restored backdrop. Dashboard sprites
// have their own opaque canvas. The shared tile uses one transparent key.
#include "guest_art.h"

const avatar_tile_t *avatar_tile(avatar_t *a) {
    uint32_t f = a->frame++;
    for (int y = 0; y < AV_H; y++)
        for (int x = 0; x < AV_W; x++) tile.data[y][x] = a->bg;
    if (a->role) {
        visit(a, f);
        return &tile;
    }
    int mood = a->pose == POSE_NORMAL ? a->mood : a->pose == POSE_TYPE ? MOOD_WORKING : MOOD_IDLE;
    if (a->who == AI_CLAUDE)
        fox(mood, f);
    else if (a->who == AI_CODEX)
        bot(mood, f);
    else
        jelly(mood == MOOD_FINISHED || a->pose == POSE_LAUGH ? MOOD_WORKING : mood, f);
    // The office uses the actual mug on the desk instead of a second cup.
    if (mood == MOOD_IDLE && a->pose == POSE_NORMAL && a->scale > 1 && (a->canvas || a->who != AI_CLAUDE))
        idle_play(a->who, f);
    if (mood == MOOD_FINISHED) celebrate(a->who, f);
    if (a->pose != POSE_NORMAL) acting(a, f);
    if (a->scale > 1) {
        if (a->mood == MOOD_WAITING) {
            R(25, 1, 3, 5, 0xFFD166);
            R(25, 7, 3, 2, 0xFFD166);
        }
        if (a->mood == MOOD_ASLEEP) {
            int s = f / 6 % 3;
            if (s > 0) {
                R(20, 4, 4, 1, 0xD8D9FF);
                P(22, 5, 0xD8D9FF);
                P(21, 6, 0xD8D9FF);
                R(20, 7, 4, 1, 0xD8D9FF);
            }
            if (s > 1) {
                R(23, 0, 3, 1, 0xA3B4DC);
                P(24, 1, 0xA3B4DC);
                R(23, 2, 3, 1, 0xA3B4DC);
            }
        }
        if (a->low && a->mood != MOOD_ASLEEP && a->pose == POSE_NORMAL) {
            int d = f / 3 % 4;
            P(3, 3 + d, 0x7FD0FF);
            R(2, 4 + d, 3, 2, 0x7FD0FF);
            P(3, 6 + d, 0x7FD0FF);
        }
    }
    return &tile;
}

void avatar_draw(avatar_t *a) {
    avatar_tile(a);
    int s = a->scale, stride = AV_W * s;
    for (int y = 0; y < AV_H; y++) {
        uint16_t *line = a->buf + y * s * stride;
        for (int x = 0; x < AV_W; x++) {
            uint16_t color = lv_color_to_u16(lv_color_hex(tile.data[y][x]));
            for (int i = 0; i < s; i++) line[x*s+i] = color;
        }
        for (int j = 1; j < s; j++) memcpy(line+j*stride,line,stride*sizeof *line);
    }
    lv_obj_invalidate(a->canvas);
}

void avatar_create(avatar_t *a, lv_obj_t *parent, int who, int scale, uint32_t bg) {
    a->who = who;
    a->role = REGULAR;
    a->scale = scale;
    a->bg = bg;
    a->mood = MOOD_ASLEEP;
    a->low = false;
    a->frame = who * 11 + 1;
    // The panel reserves a PSRAM pool for LVGL. Keep every portrait there
    // so additional report rows don't compete with the Bluetooth task.
    a->buf = lv_malloc(AV_W * AV_H * scale * scale * 2 + 64);
    a->canvas = lv_canvas_create(parent);
    lv_obj_add_event_cb(a->canvas, lv_event_free_user_data_cb, LV_EVENT_DELETE, a->buf);
    lv_canvas_set_buffer(a->canvas, a->buf, AV_W * scale, AV_H * scale, LV_COLOR_FORMAT_RGB565);
    avatar_draw(a);
}
