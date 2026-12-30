#pragma once
#include <stdint.h>
#include <string.h>

// Front desk inspector. Anchor the planted flipper at row 27 on every
// step. Keep the brows, clipboard and pen separate for the final verdict.
static const uint32_t inspector_colors[] = {0,        0x14132c, 0x332d50, 0x5c557c, 0xfff7dc, 0xffc44f, 0xff823e,
                                            0xb2dede, 0xf65761, 0x8defe2, 0x995456, 0xd98856, 0xfffffe};
static void inlay(uint8_t tile[28][28], int x, int y, const char *map) {
    const char *key = ".#ABWYOSRGCDU";
    int x0 = x;
    while (*map) {
        char c = *map++;
        if (c == '\n') {
            x = x0;
            y++;
            continue;
        }
        if (c != '.' && (unsigned)y < 28 && (unsigned)x < 28) tile[y][x] = (uint8_t)(strchr(key, c) - key);
        x++;
    }
}
static void inspector_tile(uint8_t tile[28][28], int stride, int look, int review) {
    memset(tile, 0, 28 * 28);
    int k = stride % 6, dx = k < 3 ? -1 : 0, dy = k % 3 == 1;
    inlay(tile, 4 + dx, 12,
          "....############....\n"
          "...#AAAWWWWWWAAA#...\n"
          "..#AAWWWWWWWWWWAA#..\n"
          "..#AWWWSSWWSSWWWA#..\n"
          ".#AAWWWWW##WWWWAA#..\n"
          ".#AAWWWW#RR#WWWAA#..\n"
          ".#AWWWWWWRRWWWWWA#..\n"
          "#AAWWWWW#RR#WWWWAA#.\n"
          "#AAWWWWW#RR#WWWSAA#.\n"
          "#AAWWWWW#RR#WWWSSA#.\n"
          ".#AAWWWWW##WWWSSA#..\n"
          ".#AAAWWWWWWWWSSAA#..\n"
          "..#AAASSSSSSSAAA#...\n"
          "...#############....");
    inlay(tile, 4 + dx, dy,
          ".........###........\n"
          "......#####A###.....\n"
          "....##BBBBBAAAA#....\n"
          "...#BBBAAAAAAAAA#...\n"
          "..#BBAAAAAAAAAAAA#..\n"
          "..#AAWWWWAAWWWWAA#..\n"
          ".#AAWWWWWWWWWWWWAA#.\n"
          ".#AAWWWWWWWWWWWWAA#.\n"
          ".#AWWWWWWWWWWWWWWA#.\n"
          ".#AWWWWWWWWWWWWWWA#.\n"
          ".#AWWWWWWWWWWWWWWA#.\n"
          ".#AWWWWWW####WWWWA#.\n"
          ".#AAWWWW#YYYY#WWAA#.\n"
          "..#AAWWWW#OO#WWAA#..\n"
          "...#AASWWW##WWWAA#..\n"
          "....#AASSSSSSSAA#...\n"
          ".....##########.....");
    inlay(tile, 8 + dx, 6 + dy,
          look ? "........####\n"
                 "##......####\n"
                 ".###...#....\n"
                 "...##......."
               : "##........##\n"
                 "####....####\n"
                 "..##....##..");
    inlay(tile, 9 + look + dx, 9 + dy, review == 1 ? "###....###" : "##.....##\n##.....##");
    inlay(tile, 4 + (k == 0 ? -1 : 0), 24 - (k == 1),
          "..#####..\n"
          ".#YYYYY#.\n"
          "#OOOOOOO#\n"
          ".#######.");
    inlay(tile, 14 + (k == 3), 24 - (k == 4),
          "..#####..\n"
          ".#YYYYY#.\n"
          "#OOOOOOO#\n"
          ".#######.");
    // Left wing holds a sharpened pencil, right wing hugs the board.
    inlay(tile, 1 + dx, 14 + dy, "...###.\n..#BA#.\n.#BAA#.\n.#AA#..\n.#AA#..\n..##...");
    if (review != 1) {
        inlay(tile, 1, 11, "##...\n#Y#..\n#O#..\n.#Y#.\n.#Y#.\n..#W#\n...#.");
        inlay(tile, 4 + dx, 17 + dy, ".#BA#\n#AAA#\n.###.");
    }
    int b = dy - (k == 4 ? 2 : 0);
    inlay(tile, 16, 13 + b,
          "....###....\n"
          ".####B####.\n"
          "#DD#SSS#DD#\n"
          "#DWWWWWWWC#\n"
          "#DWWWWWWWC#\n"
          "#DWBBBBBWC#\n"
          "#DWWWWWWWC#\n"
          "#DWBBBWWWC#\n"
          "#DWWWWWWWC#\n"
          "#DWWWWWWWC#\n"
          "#CCCCCCCCC#\n"
          ".#########.");
    inlay(tile, 24, 17 + b, "..#.\n.#A#\n#AA#\n#AA#\n.##.");
    if (review == 1) {
        inlay(tile, 4, 16, "##..........\n#ABB#####...\n#AAAAAAAB##.\n.##AAAAAAA#\n...#######.");
        inlay(tile, 12, 17, ".#######..\n#YYYYYYW##\n.#######..");
        inlay(tile, 10, 17, ".###.\n#BAA#\n.###.");
    }
    if (review == 2) inlay(tile, 18, 17 + b, "RWWWRW\nWRWRWW\nWWRWWW\nWRWRWW\nRWWWRW");
}
