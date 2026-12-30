// The weather lives in the same sky stencil as the airship. Nothing
// outside the glass scrolls over the clock, window frame or award flags.
#include "life_art.h"

static void glass(const sky_mask_t *sky, int x, int y, int w, int h, unsigned c) {
    for (int j = LV_MAX(0, y); j < LV_MIN(SKY_H, y + h); j++)
        for (int i = LV_MAX(0, x); i < LV_MIN(ROOM_W, x + w); i++)
            if ((*sky)[j][i / 16] & (1u << (i % 16))) paint(i, j, 1, 1, c);
}
static void weather_layer(const sky_mask_t *sky, uint32_t tick, scene_id_t weather) {
    int t = tick % 16080;
    if (weather == RAIN || weather == THUNDER) {
        for (int i = 0; i < 39; i++) {
            int k = (i * 29 + t * (5 + i % 3)) % 101;
            int x = (i * 67 + 27 - k / 4 + 400) % 400;
            unsigned c = i % 3 ? 0x79a9da : CREAM;
            glass(sky, x, k, 1, 4, c);
            glass(sky, x - 1, k + 4, 1, 4, c);
            if (i % 3 == 0) glass(sky, x, k + 4, 1, 3, 0x70c5ff);
        }
        // No white-screen strobe. Just a fork of light in the left pane.
        if (life.now.id == THUNDER && show.t >= 12 && show.t <= 14) {
            for (int j = 0; j < 56; j++) {
                int x = j < 21 ? 92 - j / 2 : j < 24 ? 81 + (j - 21) * 4 : 93 - (j - 24) * 2 / 3;
                glass(sky, x - 2, 21 + j, 6, 1, 0xc8c2ff);
                glass(sky, x, 21 + j, 2, 1, CREAM);
                if (j >= 29 && j < 45) glass(sky, 88 + (j - 29) * 2 / 3, 21 + j, 2, 1, 0xf6dfef);
            }
        }
    } else if (weather == SNOW) {
        for (int i = 0; i < 29; i++) {
            int y = (t * (2 + i % 3) / 2 + i * 23) % 104;
            int x = (i * 83 + 37 + wave(i + t / 5)) % 400;
            glass(sky, x, y, 2, 2, CREAM);
            if (!(i % 4)) {
                glass(sky, x - 1, y, 4, 1, CREAM);
                glass(sky, x, y - 2, 1, 5, 0xeafcff);
            }
        }
        int depth = rehearsing() ? 1 + LV_MIN(5, show.t / 7) : 1 + (life.minute % 30) / 5;
        for (int i = 0; i < 3; i++) {
            int x = DESK_X(i) - 60;
            paint(x, 129 - depth, 120, depth, 0xbadcf7);
            for (int j = 0; j < 12; j++) {
                int h = 1 + (j * 5 + i) % depth;
                paint(x + 10 * j, 129 - depth - h, 10, h + 1, 0xeffbff);
            }
        }
    } else if (weather == LEAVES) {
        for (int i = 0; i < 10; i++) {
            int y = (i * 37 + t * (i % 2 + 1)) % 100;
            int x = (i * 73 + t * 2 + wave(t / 2 + i) * 3 + 400) % 400;
            unsigned c = i % 2 ? 0xffbc3d : 0xe35d38;
            glass(sky, x, y, 6, 2, c);
            glass(sky, x + wave(i + t) / 2, y - 2, 4, 4, c);
            glass(sky, x - 1, y + 2, 3, 1, 0x953745);
        }
    }
}
static void snapshot(int x, int y) {
    chip(x - 20, y - 15, 40, 30, CREAM, 0xffeca8);
    paint(x - 16, y - 11, 32, 20, 0x473563);
    for (int i = 0; i < 3; i++) {
        if (!(life.memory.photo & SEAT(i))) continue;
        int u = x - 10 + i * 10;
        if (i == FOX)
            for (int d = -1; d <= 1; d += 2) paint(u + 3 * d - 1, y - 6, 3, 5, trim(i));
        if (i == BOT) paint(u, y - 7, 1, 5, MINT);
        if (i == JELLY) star(u, y - 5, 2, GOLD);
        paint(u - 4, y - 3, 9, 9, trim(i));
        paint(u - 3, y - 4, 7, 8, trim(i));
        paint(u - 2, y, 1, 2, INK);
        paint(u + 2, y, 1, 2, INK);
        paint(u - 1, y + 3, 3, 1, INK);
    }
    paint(x - 4, y - 17, 8, 4, SALMON);
    paint(x - 2, y - 17, 4, 1, GOLD);
    paint(x - 8, y + 10, 17, 1, 0xac7b75);
}
static void memories(void) {
    const uint8_t *e = life.memory.evidence;
    if (e[CEILING] && show.gag.kind != WAR) {
        int pilot = life.memory.last_pilot;
        plane(ceiling_peg(pilot), 33, pilot == FOX ? 1 : -1, -8, 3, false);
    }
    if (e[SKETCH]) {
        chip(5, 81, 21, 26, CREAM, GOLD);
        chip(7, 87, 17, 13, SKYBLUE, STEEL);
        paint(10, 90, 11, 6, INDIGO);
        paint(12, 92, 2, 2, MINT);
        paint(17, 92, 2, 2, MINT);
        paint(12, 100, 3, 2, INK);
        paint(16, 100, 3, 2, INK);
        paint(12, 79, 6, 5, RUBY);
    }
    if (e[SNAPSHOT]) snapshot(375, 84);
    if (e[WORKBENCH]) {
        bot_pal(259, 115, 0, false);
        paint(246, 121, 26, 5, INK);
        paint(248, 122, 23, 2, 0xb77863);
        stroke(268, 106, 271, 100, 2, RUBY);
    }
    if (e[PAWS])
        for (int j = 0; j < 5; j++) paw(161 + j * 15, 174 - j % 2 * 2, 0x843942);
    if (e[MESS]) {
        for (int i = 0; i < 3; i++) {
            int x = 113 + i * 12;
            paint(x, 171 - i, 14, 3, 0xe6c7a0);
            paint(x + 2, 170 - i, 7, 1, CREAM);
        }
        disc(280, 173, 2, GOLD);
        disc(287, 171, 1, GOLD);
    }
}
static void blinds(int t) {
    int h = lerp(91, 0, t - 4, 17);
    for (int pane = 0; pane < 3; pane++) {
        int x = DESK_X(pane) - 61;
        for (int j = 0; j < h; j += 9) {
            int y = 10 + h - j;
            for (int k = 0; k < 122; k++) {
                if (y < 50 && x + k >= 162 && x + k <= 238) continue;
                paint(x + k, y, 1, 7, 0x48395a);
                paint(x + k, y, 1, 2, 0x876284);
                paint(x + k, y + 6, 1, 1, INK);
            }
        }
    }
    if (t < 27) {
        paint(119, 29, 1, 53 + arc(26, t - 4, 18), CREAM);
        disc(119, 82 + arc(26, t - 4, 18), 3, GOLD);
    }
}
static void lantern(int x, int y, int k) {
    paint(x - 2, y + 6, 4, 19, INK);
    chip(x - 10, y + 19, 20, 6, AMBER, GOLD);
    for (int j = 0; j < 11; j++) {
        int w = 7 + j / 2;
        paint(x - w, y + j, 2 * w + 1, 1, INK);
        if (j > 0) paint(x - w + 2, y + j, 2 * w - 3, 1, j < 6 ? 0xff9045 : GOLD);
    }
    paint(x - 9, y + 10, 19, 2, CREAM);
    if (k % 47 < 13) star(x - 9, y - 2, 2, GOLD);
}
void life_scenery(const sky_mask_t *sky, uint32_t tick) {
    if (life.panel || life_dim() || show.gag.kind == RAVE) return;
    scene_id_t id = life.now.id;
    scene_id_t weather = rehearsing() ? (id >= RAIN && id <= LEAVES ? id : STILL) : life.weather;
    if (weather) weather_layer(sky, tick, weather);
    else if (!rehearsing() && office_weather() == 3) {
        // Petals drift through the same masked panes as snow and leaves.
        for (int i = 0; i < 24; i++) {
            int t = (tick + 37u * i) % 2400;
            int y = (i * 53 + t / (1 + i % 2)) % 100;
            int x = (i * 83 + t / (3 + i % 3) + wave(t / 5 + i) + 400) % 400;
            glass(sky, x, y, 3, 2, PINK);
            glass(sky, x + (t / 5 % 2 ? 1 : -1), y - 1, 2, 1, 0xffedd4);
        }
    }
    int period = rehearsing() ? id : life.period;
    if (id == ARRIVAL) blinds(show.t);
    if (period == SUNSET || period == BLANKETS) {
        if (id != SUNSET || show.t >= 9) {
            lantern(19, 110, tick);
            lantern(383, 110, tick + 23);
        }
    }
    if (period == BLANKETS && !show.gag.kind) {
        for (int i = 0; i < 2; i++) {
            int x = i ? 260 : 140;
            paint(x - 12, 126, 24, 1, 0x68dcea);
            paint(x - 9, 144, 18, 1, 0x68dcea);
        }
    }
    if (!rehearsing()) memories();
}
