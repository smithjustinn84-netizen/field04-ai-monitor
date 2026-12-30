// Office visitors share the main 28 x 26 sprite tile and palette helpers.
// Each sprite has its own loop. No decoded image buffers or frame arrays.
#pragma once

static void sonnet(uint32_t f) {
    static const uint32_t s[] = {0x392138, 0x99374c, 0xd67771, 0xfbaa82, 0xffd89d,
                          0xfff2d7, 0xf45979, 0x8f3057, 0x21506b, 0x63e4cd};
    int rise = (f % 24 >= 12 && f % 24 < 17);
    // Cream fennec, fountain pen and a soft cherry beret.
    int wave = (int[]){0, 0, 0, 1, 2, 3, 3, 3, 2, 1, 0, 0}[(f / 2) % 12];
    stamp(0, 10 + wave, s,
          ".55....\n555....\n5544...\n54433..\n.43332.\n.433332\n..23333\n...23333\n....122222\n.....11111");
    stamp(8, 16, s,
          "..777777777..\n.76666666667.\n.76665556667.\n.76655555667.\n"
          ".17655555671.\n..176666671..\n..110111011..\n..1001.1001..\n..1111.1111..");
    int y = rise;
    for (int h = 0; h < 2; h++) {
        int a = h ? 20 : 5;
        int b = y + (h ? 1 : 0) + ((f + 11 * h) % 28 < 2);
        for (int j = 0; j < 9; j++) {
            int w = 1 + j / 2;
            int x = a + (h ? -(w - 1) : 0);
            R(x, b + j, w + 2, 1, j < 1 ? s[1] : s[4]);
            if (j >= 2) R(x + 1, b + j, w, 1, j < 5 ? s[6] : s[2]);
        }
    }
    stamp(4, y + 6, s,
          ".....4444444444......\n...44555555555544....\n..4555544444555554...\n"
          ".455544444444445554..\n.455444444444444554..\n45544444444444444554.\n"
          "45544444444444444554.\n45544444455544444554.\n.5555444555554455554.\n"
          "..45555555555555554..\n...245555555555544...\n.....222333333222....");
    stamp(
        8, y, s,
        ".....00........\n....67.........\n..666666677....\n.666666666677..\n76666666666677.\n667777777777777\n.7711111111111.");
    R(10, y + 3, 4, 1, 0xffa59c);
    R(18, y + 4, 3, 2, gold);
    P(20, y + 4, white);
    for (int a = 0; a < 2; a++) {
        int x = 7 + a * 9;
        int ey = y + 10;
        R(x + 1, ey - 1, 4, 1, s[2]);
        R(x, ey, 6, 5, s[0]);
        R(x + 1, ey + 1, 4, 3, 0x8cd7d9);
        P(x, ey, s[4]);
        P(x + 5, ey, s[4]);
        P(x, ey + 4, s[4]);
        P(x + 5, ey + 4, s[4]);
        if (f % 27 == 0 || f % 27 == 1)
            R(x + 2, ey + 2, 2, 1, s[0]);
        else {
            R(x + 2, ey + 1, 2, 3, s[0]);
            P(x + 1, ey + 1, white);
        }
        R(x + (a ? 4 : 0), ey + 5, 3, 1, 0xf89a90);
    }
    R(13, 12 + y, 3, 1, s[0]);
    R(13, 14 + y, 3, 1, s[1]);
    P(14, 15 + y, s[1]);
    R(9, 18, 12, 2, s[7]);
    R(10, 18, 6, 1, s[6]);
    R(14, 18, 2, 2, gold);
    // The nib trails a line of ink across a folded page.
    int pen = 12 + f % 16 / 2;
    R(7, 21, 15, 5, s[1]);
    R(8, 20, 13, 5, s[5]);
    R(8, 24, 13, 1, s[4]);
    R(14, 21, 1, 4, s[3]);
    R(9, 22, pen - 9, 1, s[2]);
    R(9, 23, 3, 1, s[2]);
    R(6, 20, 3, 3, s[4]);
    R(6, 20, 3, 1, s[5]);
    for (int k = 0; k < 7; k++) {
        int u = pen + k / 2, v = 22 - k;
        R(u, v, k < 1 ? 1 : 2, 1, k < 2 ? gold : s[8]);
        P(u + 1, v, s[9]);
    }
    R(pen + 3, 15, 1, 3, s[8]);
    R(pen + 4, 15, 1, 2, s[9]);
    P(pen + 5, 14, white);
    R(pen + 1, 19, 3, 3, s[4]);
    R(pen + 1, 19, 3, 1, s[5]);
}
static void neon(uint32_t f) {
    static const uint32_t aqua[] = {0x161937, 0x163855, 0x128982, 0x18cab6, 0x5cf8cf,
                             0xd9ffdf, 0xf8ffff, 0xf27dbd, 0xb8479d, 0x775ae5};
    int d = (int[]){0, 0, 1, 1, 1, 0, 0, -1, -1, -1, 0, 0}[(f / 2) % 12];
    int h = 6 + d;
    for (int s = 0; s < 2; s++) {
        int a = s ? -1 : 1;
        int x = s ? 26 : 1;
        int m = (f / 4 + s) % 3;
        for (int i = 0; i < 3; i++) {
            int yy = h + 2 + i * 4;
            int rise = (i - 1) * 2 + (m == i ? 1 : 0);
            for (int j = 0; j < 6; j++) {
                int u = x + j * a, v = yy + (5 - j) * rise / 4;
                R(u, v - 2, 1, 5, aqua[8]);
                R(u, v - 1, 1, 3, aqua[7]);
                P(u, v - 1, aqua[5]);
            }
            P(x - a, yy + rise, aqua[7]);
        }
        int top = s ? 1 : 0;
        for (int i = 0; i < 6; i++) R(13 + (s ? 1 : -1) * (3 + i / 2), h - i, 1, 2, aqua[3]);
        R(13 + (s ? 1 : -1) * 5 - 1, h - 5, 3, 3, aqua[4]);
        P(13 + (s ? 1 : -1) * 5, h - 5 + top, white);
    }
    stamp(4, h, aqua,
          "......45555554......\n....455544444444....\n..4555444444444443..\n"
          ".455444444444444443.\n.454444444444444443.\n45444444444444444443\n"
          "44444444444444444443\n34444444444444444443\n34444444444444444432\n"
          ".344444444444444433.\n..3344444444444433..\n...23334444443332...\n"
          ".....2223333222.....");
    for (int i = 0; i < 2; i++) {
        int x = 7 + 10 * i;
        if (f % 31 >= 29) {
            R(x, h + 7, 4, 1, aqua[0]);
        } else {
            R(x, h + 5, 4, 4, aqua[0]);
            R(x + 1, h + 4, 2, 6, aqua[0]);
            R(x, h + 5, 2, 2, aqua[6]);
            P(x + 2, h + 8, aqua[9]);
        }
        R(x - 1 + 3 * i, h + 9, 3, 1, aqua[7]);
    }
    R(13, h + 9, 2, 1, aqua[0]);
    P(12, h + 8, aqua[0]);
    P(15, h + 8, aqua[0]);
    stamp(7, h + 12, aqua,
          "..2221221222..\n.233111111332.\n.341999999143.\n.341111111143.\n"
          ".331222222133.\n.42........24.\n221........122");
    for (int s = 0; s < 2; s++) {
        int x = s ? 20 : 4, b = h + 12 + (f / 4 + s) % 2;
        R(x, b, 4, 3, aqua[2]);
        R(x, b, 4, 2, aqua[4]);
        R(x + 1, b, 2, 1, aqua[5]);
    }
    int y = h + 13 + (f / 4) % 2;
    R(11, y, 6, 4, aqua[9]);
    R(12, y - 1, 4, 6, aqua[7]);
    R(13, y, 2, 3, aqua[6]);
    R(12, y + 1, 4, 1, aqua[6]);
}

static int bob(int f) { return (int[]){0, 0, 0, -1, -1, -1, -2, -2, -2, -1, -1, -1}[f % 12]; }
static void block_eye(int x, int y, int closed, unsigned iris) {
    if (closed) {
        R(x, y + 2, 4, 1, iris);
        return;
    }
    R(x, y, 4, 4, iris);
    R(x + 1, y - 1, 2, 6, iris);
    R(x, y, 2, 2, white);
}
static void fable(int f) {
    static const uint32_t a[] = {0x291e3b, 0x483155, 0x8d4b4a, 0xca7449, 0xffaf51,
                          0xffe0a2, 0xfff3d6, 0x1f696a, 0x39bd99, 0xfcee77};
    int y = 3 + (f % 18 > 13);
    // Tufted owl, double mask, paper wings. A page rises over the spine.
    stamp(2, y - 1, a,
          ".11.................11.\n"
          ".131.....11111.....131.\n"
          ".143311122222211133431.\n"
          "..1344333333333344331..\n"
          "..1344433322233344431..\n"
          ".134555553323355555431.\n"
          ".145666655333556666541.\n"
          "13466666654545666666431\n"
          "13456666655455666666531\n"
          "13456666655455666666531\n"
          "12456666655555666666521\n"
          ".125566655545556665521.\n"
          "..1245555543455555421..\n"
          "...11244443334444211...\n"
          "....122223333322221....\n"
          "....123354535453321....\n"
          "...12335454545453321...\n"
          "...12455354545355421...\n"
          "...12455453545455421...\n"
          "....123455535554321....\n"
          ".....1122233322211.....");
    for (int i = 0; i < 2; i++) {
        int x = 7 + 10 * i;
        block_eye(x, y + 6, f % 20 > 17, a[0]);
        if (f % 20 < 15) R(x + 2, y + 8, 2, 1, a[3]);
        R(8 + i * 8, 23, 4, 2, a[4]);
    }
    R(12, y + 9, 3, 2, a[3]);
    P(13, y + 11, a[1]);
    P(12, y + 9, a[4]);
    R(6, y + 10, 3, 1, 0xf89a90);
    R(18, y + 10, 3, 1, 0xf89a90);
    for (int k = 0; k < 18; k++) {
        int h = 18 + (8 - abs(k - 8)) / 4;
        R(5 + k, h, 1, 25 - h, a[7]);
        R(5 + k, h, 1, 2, a[6]);
        R(5 + k, h + 2, 1, 1, a[8]);
    }
    R(13, 19, 2, 6, a[4]);
    int q = f % 18;
    if (q < 9) {
        int dx = 4 - q;
        for (int i = 0; i < 6; i++) {
            int x = 14 + dx * i / 3;
            R(x, 20 - i, 2, 2, a[6]);
            P(x + 1, 20 - i, a[5]);
        }
    }
    for (int i = 0; i < 2; i++) {
        R(4 + 16 * i, 19, 3, 4, a[2]);
        R(4 + 16 * i, 19, 3, 2, a[4]);
    }
    if (q > 7 && q < 13) shine(21, 13 - (q - 8), gold);
}
static void opus(int f) {
    fox(MOOD_IDLE, f);
    int y = 8 + (f % 16 >= 10);
    R(7, y, 3, 1, gold);
    R(8, y - 2, 2, 4, gold);
    R(9, 18, 12, 6, 0x492660);
    R(13, 18, 4, 6, white);
    for (int i = 0; i < 2; i++) {
        R(11 + i * 5, 18, 3, 3, 0xae2748);
        R(11 + i * 5, 18, 2, 1, 0xff7a52);
    }
    R(14, 18, 2, 2, gold);
    P(15, 21, 0x271837);
    P(15, 23, 0x271837);
    int t = f % 16, top = (int[]){3, 4, 6, 9, 12, 13, 13, 12, 10, 6, 3, 2, 1, 1, 2, 2}[t];
    int h = 16 + top / 3;
    for (int j = 0; j < 8; j++) {
        int y = h - j;
        R(21 + (j * (top - 5)) / 12, y, 2, 1, 0x492660);
        R(21 + (j * (top - 5)) / 12, y, 1, 1, white);
    }
    R(19, h, 4, 3, 0xffc87d);
    R(19, h, 4, 2, white);
    R(7, 19 + (t > 7), 4, 3, 0xffc87d);
    R(7, 19 + (t > 7), 4, 2, white);
    int u = t % 12;
    if (u < 10) {
        int x = 2 + (9 - u) / 3, y = 11 - u;
        R(x, y, 1, 4, 0x482552);
        R(x, y, 3, 1, 0x482552);
        R(x - 2, y + 3, 3, 2, 0x482552);
        R(x, y, 1, 3, 0xffef91);
        R(x, y, 3, 1, 0xffef91);
        R(x - 2, y + 3, 2, 1, 0xffef91);
    }
}
static void carbon(int f) {
    static const uint32_t c[] = {0x17152f, 0x2c2941, 0x544969, 0x82718c, 0xffb660,
                          0xff6f49, 0x9c3240, 0xcac5ce, 0xffdd96, 0xfff2d7};
    int y = 3 + (f % 18 > 12);
    // Ember under the scales, horns and folded bat wings.
    for (int i = 0; i < 2; i++) {
        int x = i ? 19 : 1;
        for (int j = 0; j < 6; j++) {
            int u = i ? 22 : 3;
            R(u + (i ? -j : j) / 3, j, 3, 1, c[j < 2 ? 8 : j < 4 ? 4 : 6]);
        }
        stamp(x, 13 + bob(f), c, "..122...\n.12661..\n1266661.\n12656561\n12552561\n.121.121\n.11...11");
    }
    stamp(4, y, c,
          "12...25..52....21...\n"
          "122.12522521..221...\n"
          ".122233333322221....\n"
          ".122222222222221....\n"
          "12222222222222221...\n"
          "122111111111111221..\n"
          "121111111111111121..\n"
          "111111111111111111..\n"
          "111111112211111111..\n"
          "111111122221111111..\n"
          ".1111222222221111...\n"
          "..111231221321111...\n"
          "...1122222222111....\n"
          "....11000000111.....\n"
          "....10191119101.....\n"
          ".....111111111......\n"
          ".....122555221......\n"
          "....12115551121.....\n"
          "....12111411121.....\n"
          ".....111111111......");
    for (int i = 0; i < 2; i++) {
        int x = 6 + 10 * i;
        R(x, y + 7, 4, 3, c[4]);
        R(x + 2 - i, y + 7, 1, 3, c[0]);
        P(x, y + 7, c[9]);
        R(x + (i ? 0 : 2), y + 6, 3, 2, c[1]);
        R(x + 2, y + 16, 3, 4, c[2]);
        R(x + 2, 23, 4, 2, c[1]);
        R(x + 2, 23, 3, 1, c[3]);
    }
    for (int i = 0; i < 2; i++) {
        int x = i ? 19 : 6;
        R(x, y + 7, 2, 2, 0xffb660);
        P(x, y + 7, white);
        R(x + (i ? 0 : 2), y + 6, 2, 1, c[2]);
        R(i ? 19 : 8, y + 14, 1, 2, c[7]);
        P(i ? 19 : 8, y + 14, c[9]);
        for (int j = 0; j < 6; j++) {
            int xx = i ? 22 - j / 2 : 4 + j / 2;
            R(xx, j, 2 + (j >= 2), 1, c[j < 2 ? 8 : j < 4 ? 4 : 5]);
            P(xx, j, c[j == 0 ? 9 : 4]);
        }
    }
    int z = f % 14;
    R(11, 19, 5, 4, c[5]);
    R(12, 18, 3, 6, c[6]);
    R(12, 19, 3, 3, c[z > 6 ? 4 : 8]);
    P(13, 20, white);
    for (int k = 0; k < 3; k++) {
        int age = (z + 4 * k) % 14;
        if (age > 8) continue;
        int x = 21 + k * 2 + age / 4;
        int h = 15 - age;
        R(x, h, 1 + (age < 4), 2, c[age < 4 ? 4 : 5]);
        P(x, h, c[8]);
    }
}

static void suit(int f, const uint32_t *p) {
    stamp(6, 15, p,
          "...33333333...\n"
          "..4334444334..\n"
          ".543322223345.\n"
          ".431105501134.\n"
          ".331177771133.\n"
          ".231166661132.\n"
          "..2111111112..\n"
          "..3332..2333..\n"
          ".43332..23334.\n"
          ".11111..11111.");
    R(10, 17, 8, 1, p[6]);
    R(12, 18, 4, 2, p[7]);
    R(6, 18, 3, 3, p[2]);
    R(18, 18, 4, 3, p[2]);
    R(5, 19, 3, 3, p[4]);
    R(20, 19, 3, 3, p[4]);
    R(5, 19, 2, 1, p[5]);
    R(20, 19, 2, 1, p[5]);
}
static void astra(int f) {
    static const uint32_t p[] = {0x101331, 0x304263, 0x4c64a0, 0x90afe1, 0xe0e9ff,
                          0xffffff, 0xa198ff, 0x62f2ff, 0x184784, 0x283773};
    suit(f, p);
    int y = 3 + (f % 19 > 13);
    stamp(2, y, p,
          ".......55555555........\n"
          ".....555444444455......\n"
          "...5544443333444455....\n"
          "..544322222222223445...\n"
          ".54321000000000012345..\n"
          ".43210088880000001234..\n"
          "2431008800000000001342.\n"
          "6431098000000000001346.\n"
          "7431000000000000001347.\n"
          "6431000000000000001346.\n"
          "2432100000000000012342.\n"
          ".24331100000000113342..\n"
          "..233442222222244332...\n"
          "...2233444444443322....\n"
          ".....111111111111......");
    int g = f / 7 % 2;
    for (int i = 0; i < 2; i++) {
        int x = 8 + i * 7 + g;
        R(x, y + 7, 3, 3, p[7]);
        R(x, y + 7, 2, 1, white);
        if (f % 20 > 17) R(x, y + 7, 3, 2, p[0]);
    }
    int a = f % 24;
    int x = a < 12 ? 3 + (21 * a) / 12 : 24 - 21 * (a - 12) / 12;
    int h = 2 + abs(x - 14) / 6;
    R(x - 3, h, 7, 1, p[6]);
    R(x - 3, h - 1, 2, 2, p[2]);
    R(x + 2, h - 1, 2, 2, p[2]);
    R(x - 1, h - 1, 3, 3, gold);
    P(x, h, white);
    P(x + 2, h, p[7]);
    P(8, y + 5, white);
    P(14, y + 6, p[6]);
    P(19, y + 8, p[7]);
    if (a > 6 && a < 11) shine(18, y + 5, p[6]);
    if (a % 7 < 4) shine(3, 17 - a % 7, p[7]);
    R(11, 19, 6, 3, p[0]);
    R(12, 20, 1 + f % 5, 1, p[7]);
}
static void sol(int f) {
    static const uint32_t p[] = {0x351730, 0x873643, 0xc24c3b, 0xff8935, 0xffcc58, 0xfffee3, 0xf35d36, 0xffee86, 0xa34d3a};
    suit(f, p);
    int dy = (f % 20 > 13);
    for (int i = 0; i < 12; i++) {
        int x = (int[]){12, 17, 21, 23, 21, 18, 13, 8, 4, 1, 3, 7}[i];
        int y = (int[]){1, 2, 4, 8, 13, 16, 17, 16, 13, 9, 4, 2}[i] + dy;
        int b = (i + f / 3) % 5 == 1;
        R(x - 1, y, 5, 3, p[6]);
        R(x, y - 1, 3, 5, p[b ? 7 : 3]);
        R(x, y, 3, 2, p[b ? 5 : 4]);
    }
    stamp(4, 3 + dy, p,
          "......777777......\n"
          "....7755555577....\n"
          "..75554444445557..\n"
          ".7544444444444457.\n"
          ".7444111111114447.\n"
          "744111000000111447\n"
          "741000000000000147\n"
          "741000000000000147\n"
          "741000000000000147\n"
          "741000000000000147\n"
          ".7410000000000147.\n"
          "..74411111111147..\n"
          "...744444444447...\n"
          ".....33333333.....");
    for (int i = 0; i < 2; i++) {
        int x = 8 + i * 7, y = 10 + dy;
        R(x, y, 3, 1, p[4]);
        P(x - 1, y + 1, p[4]);
        P(x + 3, y + 1, p[4]);
        P(x, y, p[5]);
        if (f % 12 < 5) {
            R(x, y + 1, 3, 2, p[4]);
            R(x, y, 2, 1, p[5]);
        }
    }
    R(10, 21, 8, 3, p[1]);
    R(11, 22, 6, 2, p[6]);
    R(10, 20, 8, 2, p[5]);
    R(13, 16, 1, 4, 0x236952);
    R(10, 17, 3, 2, 0x268f71);
    R(10, 17, 2, 1, 0x6cff9c);
    int q = f % 24;
    if (q >= 6) {
        R(14, 16, 4, 2, 0x188673);
        R(16, 16, 2, 1, 0x76f2a9);
    }
    if (q > 12) {
        R(11, 15, 5, 2, 0xa92757);
        R(12, 14, 3, 4, 0xe4426b);
        P(13, 15, white);
        P(13, 16, gold);
        if (q < 18) shine(19, 18, white);
    }
}
static void visitor_bot(int f) {
    static const uint32_t p[] = {0x172235, 0x344661, 0x4d6c83, 0x8fa9b6, 0xdce8ed, 0xfff6d8, 0x8f82df, 0xdcc6ff};
    suit(f, p);
    int y = 6 + (f % 16 > 11);
    R(13, y - 5, 2, 6, p[2]);
    R(12, y - 6, 4, 3, p[6]);
    R(12, y - 6, 2, 2, p[7]);
    stamp(3, y, p,
          "..444444444444444444..\n"
          ".45555555555555555554.\n"
          "4433333333333333333344\n"
          "4311111111111111111134\n"
          "4310000000000000000134\n"
          "6310000000000000000136\n"
          "7310000000000000000137\n"
          "6310000000000000000136\n"
          "4311111111111111111134\n"
          ".43333333333333333334.\n"
          "..333333333333333333..");
    for (int i = 0; i < 2; i++) {
        int x = 8 + i * 8 + f / 9 % 2;
        R(x, y + 4, 3, f % 22 > 19 ? 1 : 3, p[7]);
        P(x, y + 4, p[5]);
    }
    R(11, 18, 6, 5, p[6]);
    R(12, 19, 4, 2, white);
    R(11, 22, 6, 1, p[7]);
}

static const struct {
    const char *name;
    unsigned color;
} models[ROLE_COUNT] = {
    [REGULAR] = {"", 0},           [SONNET] = {"Sonnet", 0xffa4bc}, [NEON] = {"Neon", 0x67ffdd},
    [FABLE] = {"Fable", 0xffce7e}, [OPUS] = {"Opus", 0xffbe6b},     [CARBON] = {"Carbon", 0xff987d},
    [ASTRA] = {"Astra", 0xa1d4ff}, [SOL] = {"Sol", 0xffd566},       [VISITOR] = {"Visitor", 0xd7c2ff}};
role_t avatar_role(const char *name) {
    if (!*name) return REGULAR;
    for (int i = SONNET; i < VISITOR; i++)
        if (!strcmp(models[i].name, name)) return (role_t)i;
    return VISITOR;
}
const char *role_name(role_t role) { return models[role].name; }
unsigned role_accent(role_t role) { return models[role].color; }

// Keep the glasses, snout and visor. During a take the eyes sit still
// inside each character's native face, while the director moves the body.
static void guest_expression(const avatar_t *a) {
    static const struct {
        int x, y, gap;
        uint32_t base, eye;
    } face[ROLE_COUNT] = {[SONNET] = {10, 12, 9, 0xa6e3dc, 0x392138}, [NEON] = {9, 12, 10, 0x5cf8cf, 0x161937},
                          [FABLE] = {9, 10, 10, 0xffecbd, 0x291e3b},  [OPUS] = {10, 13, 9, 0xf37237, 0x3c192a},
                          [CARBON] = {8, 11, 10, 0x2c2941, 0xffb660}, [ASTRA] = {10, 11, 7, 0x101331, 0x62f2ff},
                          [SOL] = {9, 11, 7, 0x351730, 0xffcc58},     [VISITOR] = {10, 11, 8, 0x172235, 0xdcc6ff}};
    int p = a->pose, t = a->beat, d = a->direction;
    role_t r = a->role;
    int x = face[r].x, y = face[r].y, gap = face[r].gap;
    unsigned iris = face[r].eye, bg = face[r].base;
    for (int i = 0; i < 2; i++) {
        int u = x + i * gap;
        bool wide = r == NEON || r == FABLE || r == OPUS;
        if (r == SONNET)
            R(u - 2, y - 1, 4, 3, bg);
        else
            R(u - 3, y - (wide ? 2 : 1), 6, wide ? 6 : 4, bg);
        if (p == POSE_DANCE) {
            R(u - 3, y - 2, 7, 4, 0x131126);
            R(u - 2, y + 2, 5, 1, 0x131126);
            R(x + 3, y - 1, gap - 5, 1, 0x131126);
            R(u - 2, y - 1, 2, 1, 0x70f9ff);
            P(u + 1, y - 1, 0xff7ccc);
        } else if (p == POSE_GLARE || p == POSE_THROW) {
            R(u - 2, y + 1, 4, 1, iris);
            for (int j = 0; j < 3; j++) R(u + (i ? -j : j - 2), y - 1 + j, 2, 1, iris);
        } else if (p == POSE_HIT || p == POSE_SQUINT) {
            R(u - 2 + i, y - 1, 3, 1, iris);
            R(u - 1 - i, y, 3, 1, iris);
            R(u - 2 + i, y + 1, 3, 1, iris);
        } else if (p == POSE_LAUGH || p == POSE_BLISS || p == POSE_NOM || p == POSE_SHY) {
            R(u - 1, y + (p == POSE_SHY), 2, 1, iris);
            P(u - 2, y + 1, iris);
            P(u + 1, y + 1, iris);
            R(u + (i ? 0 : -3), y + 3, 3, 1, 0xff8197);
        } else {
            bool startled = p == POSE_PANIC;
            int offset = startled ? t % 3 == 0 : (d > 0 ? 1 : -1);
            R(u - 2, y - 1, 4, 3, white);
            R(u - 1 + offset, y - 1, 2, 3, 0x211430);
            if (startled) {
                R(u - 2, y - 3, 4, 1, iris);
                R(u - 2, y + 2, 4, 1, white);
            } else if (i == (d > 0) && r != SONNET)
                R(u - 2, y - 2, 4, 1, iris);
        }
    }
    if (p == POSE_NOM || p == POSE_PANIC) {
        int u = x + gap / 2;
        R(u - 2, y + 3, 4, 2 + (p == POSE_PANIC || t % 4 < 2), 0x251938);
        R(u - 1, y + 4, 2, 1, 0xff8bb6);
    }
}

static void visit(const avatar_t *a, uint32_t frame) {
    // Pause the pen, book, baton etc. when the worker needs an answer.
    // Keep the callout moving without pretending work is continuing.
    int f = a->mood == MOOD_WAITING ? 4 : (int)(frame & 0x3fffffff);
    bool posing = a->mood != MOOD_WAITING && a->pose != POSE_NORMAL && a->pose != POSE_TYPE &&
                  a->pose != POSE_FOCUS;
    if (posing) f = 1 + a->beat % 3;
    switch (a->role) {
    case SONNET:
        sonnet(f);
        break;
    case NEON:
        neon(f);
        break;
    case FABLE:
        fable(f);
        break;
    case OPUS:
        opus(f);
        break;
    case CARBON:
        carbon(f);
        break;
    case ASTRA:
        astra(f);
        break;
    case SOL:
        sol(f);
        break;
    default:
        visitor_bot(f);
    }
    if (posing) guest_expression(a);
    if (a->mood == MOOD_WAITING) {
        int b = (frame / 5) % 2;
        R(23, b, 5, 10, 0x372337);
        R(24, b + 1, 3, 5, gold);
        R(24, b + 7, 3, 2, gold);
    } else if (a->pose == POSE_HIT && a->beat < 8) {
        shine(4, 5 - a->beat / 2, gold);
        shine(23, 3 + a->beat % 3, white);
    } else if (a->pose == POSE_LAUGH || a->pose == POSE_BLISS) {
        heart(21, 3 - (a->beat / 4) % 5, 0xff86a2);
    } else if (a->pose == POSE_PANIC) {
        R(24, 1, 2, 4, gold);
        R(24, 6, 2, 2, gold);
    }
}
