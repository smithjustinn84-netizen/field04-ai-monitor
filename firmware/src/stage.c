// Moving hands, props and actors can cross any desk. Assemble those layers
// on the small logical grid, then expand changed pixels only. Each bit is
// a 16-pixel span. Two masks cover both the old and new silhouettes.
#include "sketch.h"
#include "rewards.h"
#include "life.h"
#include <string.h>

static uint16_t *background, *scratch, *pixels;
static uint32_t before[STAGE_H], touched[STAGE_H];
static uint32_t *marks = touched;
typedef struct {
    avatar_tile_t tile;
    int x, y;
    bool mirror, valid, moved;
} cached_t;
static cached_t *cache;
static sky_mask_t *sky;
static uint32_t ambient_tick;
static int light_level;
static bool party;
static int rewards[AI_COUNT];
size_t stage_bytes(void) {
    return STAGE_PIXELS * sizeof(uint16_t) + AI_COUNT * sizeof(cached_t) + sizeof(sky_mask_t);
}
static lv_obj_t *canvas;
enum { SPAN = 16, COLS = 5, ROWS = 4 };

void stage_init(lv_obj_t *obj, uint16_t *base, uint16_t *work, uint16_t *out) {
    background = base;
    scratch = work;
    cache = (cached_t *)(work + STAGE_PIXELS);
    sky = (sky_mask_t *)(cache + AI_COUNT);
    pixels = out;
    canvas = obj;
}
void stage_reset(int light, int off, int guests, bool dim, const int levels[AI_COUNT]) {
    light_level = light;
    party = dim;
    room_paint(background, light, off, guests, sky);
    room_rewards(background, levels, sky);
    memcpy(rewards, levels, sizeof rewards);
    if (dim) {
        // Shade the view on the way into the party, never the clock, status
        // plates or touch targets. No alternating full-screen flashes.
        for (int y = 0; y < STAGE_H; y++)
            for (int x = 0; x < ROOM_W; x++) {
                if (y < 44 && x >= 162 && x < 238) continue;
                uint16_t *c = &background[y * ROOM_W + x];
                *c = life.now.id == BLACKOUT ? ((*c & 0xe79c) >> 2) + 0x0002 : ((*c & 0xf7de) >> 1) + 0x0003;
            }
    }
    memcpy(scratch, background, STAGE_PIXELS * sizeof *scratch);
    memset(touched, 0, sizeof touched);
    for (int i = 0; i < AI_COUNT; i++)
        cache[i].valid = false;
    for (int y = 0; y < ROOM_H; y++) {
        uint16_t *line = pixels + y * 1600;
        for (int x = 0; x < ROOM_W; x++)
            line[2 * x] = line[2 * x + 1] = background[y * ROOM_W + x];
        memcpy(line + 800, line, 1600);
    }
    lv_obj_invalidate(canvas);
}

void stage_ambient(uint32_t tick) { ambient_tick = tick; }

// Each icon occupies just 26 x 36 panel pixels in the existing canvas.
// Never repaint the room or allocate a separate canvas when a value changes.
void stage_meter(int seat, int provider, int slot, int pct, int phase) {
    int x = METER_X(seat, slot) - 18, y = 196;
    room_meter(background, x, y, provider, pct, phase);
    for (int j = y; j < y + 18; j++) {
        uint16_t *line = pixels + j * 1600;
        for (int i = x; i < x + 13; i++) {
            uint16_t *p = line + i * 2;
            p[0] = p[1] = p[800] = p[801] = background[j * ROOM_W + i];
        }
    }
    lv_area_t region = {2 * x, 2 * y, 2 * x + 25, 2 * y + 35};
    lv_obj_invalidate_area(canvas, &region);
}

static void stage_begin(void) {
    for (int y = 0; y < STAGE_H; y++) {
        uint32_t mask = before[y] = touched[y];
        touched[y] = 0;
        while (mask) {
            int start = __builtin_ctz(mask);
            int count = __builtin_ctz(~(mask >> start)); // 25 spans in a row, never 32.
            int at = y * ROOM_W + start * SPAN;
            memcpy(scratch + at, background + at, count * SPAN * sizeof *scratch);
            mask &= ~((1u << (start + count)) - 1u);
        }
    }
}

void paint(int x, int y, int w, int h, unsigned color) {
    if (show.mini) {
        // Fit the same choreography above the live avatars. Each 3x3
        // character pixel becomes an exact 2x2 block. Keep fine ink.
        if (w <= 0 || h <= 0) return;
        int left = 67 + 2 * x / 3, top = 2 * (y - 43) / 3;
        int end = LV_MAX(left + 1, 67 + 2 * (x + w) / 3);
        int bottom = LV_MAX(top + 1, 2 * (y + h - 43) / 3);
        x = LV_MAX(79, left);
        y = top;
        w = LV_MIN(321, end) - x;
        h = LV_MIN(86, bottom) - y;
    }
    int right = LV_MIN(ROOM_W, x + w), bottom = LV_MIN(STAGE_H, y + h);
    x = LV_MAX(x, 0);
    y = LV_MAX(y, 0);
    if (x >= right || y >= bottom) return;
    const uint16_t rgb = ((color >> 8) & 0xf800) | ((color >> 5) & 0x7e0) | ((color >> 3) & 31);
    const uint32_t mask = (1u << ((right + SPAN - 1) / SPAN)) - (1u << (x / SPAN));
    for (; y < bottom; y++) {
        marks[y] |= mask;
        uint16_t *line = scratch + y * ROOM_W;
        for (int i = x; i < right; i++)
            line[i] = rgb;
    }
}

// Long flights and blinks should not reread every actor from external RAM.
// Keep unchanged rows on the logical canvas. Clear changed rows *before*
// drawing the scenery in front of the window but behind the characters.
static void erase(int x, int y, int w, int h) {
    int r = LV_MIN(ROOM_W, x + w), b = LV_MIN(169, y + h);
    x = LV_MAX(x, 0);
    y = LV_MAX(y, 0);
    if (r <= x || b <= y) return;
    uint32_t mask = (1u << ((r + SPAN - 1) / SPAN)) - (1u << (x / SPAN));
    for (; y < b; y++) {
        before[y] |= mask;
        memcpy(scratch + y * ROOM_W + x, background + y * ROOM_W + x, (r - x) * sizeof *scratch);
    }
}

// Rotate around the centre of the sprite. A quarter turn tucks one
// column under each edge of the tile. Keep the planted feet for a squash.
static const uint32_t *actor_row(const avatar_tile_t *tile, player_t a, int y, uint32_t row[AV_W]) {
    if (!a.turn && !a.squash) return tile->data[y];
    int v = (y - a.squash) * (AV_H - 1) / (AV_H - 1 - a.squash);
    for (int x = 0; x < AV_W; x++) {
        int u = x, j = v;
        if (a.turn == 1) {
            u = v + 1;
            j = AV_H - x;
        } else if (a.turn == 2) {
            u = AV_W - 1 - x;
            j = AV_H - 1 - v;
        } else if (a.turn == 3) {
            u = AV_W - 2 - v;
            j = x - 1;
        }
        row[x] = v < 0 || (unsigned)j >= AV_H ? UINT32_MAX : tile->data[j][u];
    }
    return row;
}
static void prepare_actor(int i) {
    cached_t *old = &cache[i];
    player_t a = show.body[i];
    int x = a.x - 42, y = a.y - 39;
    bool moved = !old->valid || x != old->x || y != old->y || old->mirror != a.mirror;
    if (old->valid && moved) erase(old->x, old->y, 3 * AV_W, 3 * AV_H);
    const avatar_tile_t *tile = avatar_tile(a.av);
    for (int j = 0; j < AV_H; j++) {
        uint32_t row[AV_W];
        const uint32_t *src = actor_row(tile, a, j, row);
        if (life.now.id == BLACKOUT && life_dim()) {
            // Leave the jellyfish luminous. The other two silhouettes
            // pick up just the candle or the visor's mint reflection.
            for (int k = 0; k < AV_W; k++) {
                unsigned c = src[k];
                if (c == UINT32_MAX || i == JELLY)
                    row[k] = c;
                else if (i == BOT && j >= 8 && j <= 15 && ((c >> 8) & 255) > 174 && k > 6 && k < 22)
                    row[k] = MINT;
                else if (i == FOX && life.now.t >= 20 && k >= 14)
                    row[k] = ((c & 0xfefefe) >> 1) + 0x371104;
                else
                    row[k] = ((c & 0xfcfcfc) >> 2) + 0x040520;
            }
            src = row;
        }
        size_t len = sizeof row;
        if (!moved && !memcmp(src, old->tile.data[j], len)) continue;
        if (!moved) {
            int first = 0, last = AV_W - 1;
            while (src[first] == old->tile.data[j][first])
                first++;
            while (src[last] == old->tile.data[j][last])
                last--;
            int left = a.mirror ? AV_W - 1 - last : first;
            erase(x + 3 * left, y + 3 * j, 3 * (last - first + 1), 3);
        }
        memcpy(old->tile.data[j], src, len);
    }
    old->x = x;
    old->y = y;
    old->mirror = a.mirror;
    old->valid = true;
    old->moved = moved;
}
static void stamp_actor(int i) {
    const cached_t *a = &cache[i];
    int left = LV_MAX(0, a->x), right = LV_MIN(ROOM_W, a->x + 3 * AV_W);
    if (right <= left) return;
    uint32_t mask = (1u << ((right + SPAN - 1) / SPAN)) - (1u << (left / SPAN));
    for (int y = 0; y < AV_H; y++) {
        int top = a->y + 3 * y;
        if (top >= 169) break;
        uint32_t dirty = a->moved ? mask : 0;
        for (int j = LV_MAX(0, top); !a->moved && j < top + 3; j++)
            dirty |= (touched[j] | before[j]) & mask;
        if (!dirty) continue;
        int start_px = SPAN * __builtin_ctz(dirty), end_px = SPAN * (32 - __builtin_clz(dirty));
        for (int x = 0; x < AV_W;) {
            unsigned c = a->tile.data[y][x];
            int end = x + 1;
            while (end < AV_W && a->tile.data[y][end] == c)
                end++;
            int start = a->mirror ? AV_W - end : x;
            if (c != UINT32_MAX) {
                int l = a->x + start * 3, r = LV_MIN(end_px, l + 3 * (end - x));
                l = LV_MAX(start_px, l);
                if (r > l) paint(l, top, r - l, LV_MIN(3, 169 - top), c);
            }
            x = end;
        }
    }
}
// Keep desk objects in front of the crew's feet, behind the moving props.
static void desk_item(int i, int k, int x, int y) {
    for (int v = 0; v < ICON_SIZE; v++) for (int u = 0; u < ICON_SIZE; u++) {
        unsigned color = reward_pixel(i, k, u, v);
        if (color) paint(x + u, y + v, 1, 1, color);
    }
}
void cast(void) {
    if (show.mini) {
        for (int i = 0; i < AI_COUNT; i++) {
            if (!(show.gag.cast & SEAT(i))) continue;
            player_t a = show.body[i];
            const avatar_tile_t *tile = avatar_tile(a.av);
            for (int j = 0; j < AV_H; j++) {
                uint32_t row[AV_W];
                const uint32_t *src = actor_row(tile, a, j, row);
                for (int k = 0; k < AV_W; k++)
                    if (src[k] != UINT32_MAX) paint(a.x - 42 + k * 3, a.y - 39 + j * 3, 3, 3, src[k]);
            }
        }
        return;
    }
    stage_begin();
    const int pots[] = {19, 147, 285}, cups[] = {91, 235, 352};
    int lifted = life.now.id == CAT_CUP && life.now.t >= 20 && life.now.t < 45 ? life.now.a : -1;
    if (lifted >= 0) erase(cups[lifted], 149, ICON_SIZE, ICON_SIZE);
    for (int i = 0; i < AI_COUNT; i++)
        if (!(show.absent & SEAT(i))) prepare_actor(i);
    if (!party) sky_draw(sky, light_level, ambient_tick);
    if (!life_dim()) atmosphere();
    life_scenery(sky, ambient_tick);
    if (show.gag.kind == RAVE) disco_lights();
    // Actor pixels are retained. Only temporary props go on the list
    // of spans that will be restored at the next frame.
    marks = before;
    for (int n = 0; n < AI_COUNT; n++) {
        int i = life.now.id == DOT ? (n + 1) % AI_COUNT : n;
        if (!(show.absent & SEAT(i))) stamp_actor(i);
    }
    if (!party) {
        for (int i = 0; i < AI_COUNT; i++) {
            if (rewards[i] > REWARD_PLANT) desk_item(i, REWARD_PLANT, pots[i], 148);
            if (i != lifted && rewards[i] > REWARD_BRONZE) desk_item(i, rewards[i] - 1, cups[i], 149);
        }
    }
    marks = touched;
    if (show.gag.rider) draw_pilot();
}
int stage_prize(int who) { return rewards[who] > REWARD_BRONZE ? rewards[who] - 1 : REWARD_BRONZE; }

void stage_present(void) {
    // Coalesce into at most 20 invalidations. LVGL copies every invalidated
    // rectangle between the two real RGB buffers, even if only a paw moved.
    lv_area_t areas[ROWS][COLS];
    for (int j = 0; j < ROWS; j++)
        for (int i = 0; i < COLS; i++)
            areas[j][i] = (lv_area_t){ROOM_W, STAGE_H, -1, -1};
    for (int y = 0; y < STAGE_H; y++) {
        uint32_t mask = touched[y] | before[y];
        while (mask) {
            int start = __builtin_ctz(mask) * SPAN;
            mask &= mask - 1;
            const uint16_t *line = scratch + y * ROOM_W;
            uint16_t *out = pixels + y * 1600;
            int left = ROOM_W, right = -1;
            for (int x = start; x < start + SPAN; x++) {
                uint16_t v = line[x];
                uint16_t *p = out + 2 * x;
                if (v == p[0]) continue;
                p[0] = p[1] = p[800] = p[801] = v;
                if (x < left) left = x;
                right = x;
            }
            if (right < 0) continue;
            lv_area_t *a = &areas[y / (STAGE_H / ROWS)][start / (ROOM_W / COLS)];
            a->x1 = LV_MIN(a->x1, left);
            a->x2 = LV_MAX(a->x2, right);
            a->y1 = LV_MIN(a->y1, y);
            a->y2 = y;
        }
    }
    for (int j = 0; j < ROWS; j++)
        for (int i = 0; i < COLS; i++) {
            lv_area_t a = areas[j][i];
            if (a.x2 < 0) continue;
            lv_area_t rect = {2 * a.x1, 2 * a.y1, 2 * a.x2 + 1, 2 * a.y2 + 1};
            lv_obj_invalidate_area(canvas, &rect);
        }
}
