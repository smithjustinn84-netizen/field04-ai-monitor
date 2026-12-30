#pragma once
// Layer paws, ears and a curling tail on a single 32 x 24 indexed tile.
#include "decor.h"
#include <string.h>
#include <stdint.h>

static const uint32_t fur[] = {0x14132c, 0x332d50, 0x5c557c, 0xfff7dc, 0xff80cf, 0xffc44f, 0x9de8df, 0xadabc4};
static unsigned char coat[24][32];
static void rows(int x, int y, const char *r) {
    int base = x;
    for (; *r; r++) {
        if (*r == '\n') {
            y++;
            x = base;
            continue;
        }
        if ((unsigned)x < 32 && (unsigned)y < 24 && *r >= '0' && *r <= '7') coat[y][x] = *r - '0' + 1;
        x++;
    }
}
static void kitten(int frame, int doze, int blink, int tail) {
    memset(coat, 0, sizeof coat);
    // The tip bends before the base.
    int y = 13 - (tail > 0);
    int turn = tail < 0 ? -1 : tail > 0 ? 1 : 0;
    rows(22 + turn, y - 1,
         ".00000.\n"
         "0333320\n"
         "0731110\n"
         "..00110\n"
         "...0110\n"
         "...0110\n"
         "..02110\n"
         ".02110.\n"
         "01110..\n"
         "0000...");
    rows(10, 14,
         "....0000000......\n"
         "..00222222200....\n"
         ".0211111111120...\n"
         "021111111111120..\n"
         "021111111111110..\n"
         "011111111111110..\n"
         "011711111111110..\n"
         ".0337771110000...\n"
         ".0333337773330...\n"
         "..00000000000....");
    rows(4, 20,
         "..011111110.\n"
         ".07331073310\n"
         "033330333310\n"
         ".0000.00000.");
    int f = doze ? 2 : frame;
    int h = 7 + f;
    rows(1, h,
         "...00........00...\n"
         "...020......020...\n"
         "...042000000240...\n"
         "...044221122440...\n"
         "..02111111111120..\n"
         ".0211111131111120.\n"
         ".0111111333111110.\n"
         ".0111111333111110.\n"
         "701111133333111107\n"
         ".0111133343331110.\n"
         "7.07733330333370.7\n"
         "...003330303300...\n"
         ".....00000000.....");
    if (blink) {
        rows(4, h + 7, "0000....0000\n.77......77.");
    } else {
        rows(4, h + 6, ".33......33.\n6055....6055\n.55......55.");
    }
    if (doze) rows(4, 21, ".0777.0777.\n03333033330\n.0000.0000.");
    if (!doze) {
        rows(7, h + 12, "333333\n.7337.\n..77..");
        rows(15, h + 10, ".44\n44.");
    }
}

// Keep the paws planted at the same point in every story as the resident grows.
// With an older bridge the resident keeps the original 2x tile and no collar.
static inline void resident_tile(pixel_box box, int x, int feet, int age, bool flip, bool walk, int bounce, int clip) {
    int width = age < 0 ? 64 : 46 + age * 6, height = width * 3 / 4;
    for (int j = 0; j < 24; j++) {
        int y = feet - height + height * j / 24 - (j < 20 ? bounce : 0);
        if (y > clip) continue;
        int h = height * (j + 1) / 24 - height * j / 24;
        for (int i = 0; i < 32; i++) {
            if (!coat[j][i] || (walk && j == 23 && (i == 4 || i == 16))) continue;
            int u = flip ? 31 - i : i, left = width * u / 32;
            box(x - width / 2 + left, y, width * (u + 1) / 32 - left, h, fur[coat[j][i] - 1]);
        }
    }
    int top = feet - height / 5 - bounce;
    if (age > 0 && top <= clip) {
        int u = x + (flip ? 1 : -1) * width / 6;
        box(u - 6, top, 13, 3, age == 1 ? 0xff6e6b : age == 2 ? 0x75dfff : 0xffcb54);
        if (top + 3 <= clip) box(u, top + 2, 3, 3, 0xfff6db);
    }
}
