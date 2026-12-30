// The office is a touch-dismissible layer under alerts. Only the skyline and
// fixed furniture are cached. Moving pieces repaint small, bounded rectangles.
#include "office.h"
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

LV_FONT_DECLARE(font_20)
LV_FONT_DECLARE(font_28)
LV_FONT_DECLARE(font_44)

static const char *names[] = {"Claude", "Codex", "Gemini"};
static const unsigned accent[] = {0xffab75, 0x69f3c0, 0xc1b6ff};
static lv_obj_t *scene, *canvas, *clock_label, *status[3], *toss;
static uint16_t *backdrop, *pixels;
static avatar_t actors[3];
typedef struct {
    avatar_tile_t tile;
    int x, y;
    bool valid;
} sprite_t;
static sprite_t *previous;
static int lighting = -1, absent = -1;
static bool alerting, active;
static uint32_t frame, last_throw, throw_delay;
static int sender, target, step = -1, route;
enum { PLANE_W = 96, PLANE_H = 68 };
static uint32_t *layer;
static lv_obj_t *plane;
static lv_timer_t *glide;
enum { RELEASE = 10, LAND = 26, RESUME = 40, SCALE = 6 };

static void visible(lv_obj_t *obj, bool yes) {
    if (yes != lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return;
    if (yes)
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}
static lv_obj_t *label(lv_obj_t *parent, int cx, int y, int w, const lv_font_t *font, unsigned color,
                       const char *s) {
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_pos(l, cx - w / 2, y);
    lv_obj_set_size(l, w, lv_font_get_line_height(font));
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(l, s);
    return l;
}
static void update_label(lv_obj_t *l, const char *s) {
    if (strcmp(s, lv_label_get_text(l))) lv_label_set_text(l, s);
}

// Coordinates are logical pixels. Clipping also protects the edge desks.
static void restore(int x, int y, int w, int h) {
    int right = LV_MIN(x + w, ROOM_W), bottom = LV_MIN(y + h, ROOM_H);
    x = LV_MAX(0, x);
    y = LV_MAX(0, y);
    if (right <= x || bottom <= y) return;
    for (int j = y; j < bottom; j++) {
        uint16_t *p = pixels + j * 1600;
        const uint16_t *row = backdrop + j * ROOM_W;
        for (int i = x; i < right; i++) p[2 * i] = p[2 * i + 1] = row[i];
        memcpy(p + 800 + 2 * x, p + 2 * x, (right - x) * 4);
    }
    lv_area_t area = {2 * x, 2 * y, 2 * right - 1, 2 * bottom - 1};
    lv_obj_invalidate_area(canvas, &area);
}
static void pixel(int x, int y, unsigned c) {
    if ((unsigned)x >= ROOM_W || (unsigned)y >= ROOM_H) return;
    uint16_t *p = pixels + 1600 * y + 2 * x;
    p[0] = p[1] = p[800] = p[801] = ((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 31);
}
static void atmosphere(void) {
    // Drifting steam, blinking rooftop beacons and a pair of terminal cursors.
    restore(117, 141, 8, 16);
    for (int j = 0; j < 2; j++) {
        int phase = (frame + 8 * j) % 16;
        int x = 118 + j * 3 + (phase < 4 ? 0 : phase < 8 ? 1 : phase < 12 ? 0 : -1);
        pixel(x, 156 - phase, 0xffd9ac);
        if (phase > 0) pixel(x, 157 - phase, 0xffd9ac);
    }
    for (int i = 0; i < 2; i++) {
        int x = i ? 250 : 96, y = i ? 56 : 47;
        restore(x - 1, y, 3, 2);
        if ((frame + i * 7) % 21 < 4)
            for (int k = -1; k <= 1; k++) pixel(x + k, y, 0xfff0a4);
        x = i ? 268 : 148;
        restore(x, 141, 2, 2);
        if (!(absent & (1 << AI_CODEX)) && actors[AI_CODEX].mood == MOOD_WORKING && frame % 8 < 4)
            for (int k = 0; k < 4; k++) pixel(x + k % 2, 141 + k / 2, 0x6dffbd);
    }
}
static bool available(int i) {
    return !(absent & (1 << i)) && (actors[i].mood == MOOD_IDLE || actors[i].mood == MOOD_WORKING);
}
static bool can_throw(void) {
    int n = 0;
    for (int i = 0; i < 3; i++) {
        if (!(absent & (1 << i)) && actors[i].mood == MOOD_WAITING) return false;
        n += available(i);
    }
    return n >= 2 && !alerting;
}
static void start_throw(void) {
    // Cycle all six directed pairs, skipping empty desks and resting agents.
    static const int pairs[][2] = {{0, 1}, {1, 2}, {2, 0}, {1, 0}, {0, 2}, {2, 1}};
    if (step >= 0 || !can_throw()) return;
    for (int k = 0; k < 6; k++) {
        sender = pairs[route][0];
        target = pairs[route][1];
        route = (route + 1) % 6;
        if (available(sender) && available(target)) {
            step = 0;
            return;
        }
    }
}
static void tap_plane(lv_event_t *e) {
    (void)e;
    start_throw();
}
static void tap_room(lv_event_t *e) {
    (void)e;
    office_close();
}

// Plane moves twice as often as the characters. An alpha canvas lets LVGL
// repaint its old/new bounds without rebuilding the skyline or the desks.
static void fleck(int x, int y, int size, unsigned c) {
    for (int j = 0; j < size; j++)
        for (int i = 0; i < size; i++)
            if ((unsigned)(x + i) < PLANE_W && (unsigned)(y + j) < PLANE_H)
                layer[(y + j) * PLANE_W + x + i] = 0xff000000 | c;
}
static void paper(int x, int y, int dir, int pitch) {
    static const char shape[11][22] = {"11111................", ".122211111...........", "..1222222211111......",
                                       "...12222222222211111.", "....13333333333333331", "...13444444444441111.",
                                       "..13444444411111.....", ".1333444111..........", "111.1341.............",
                                       ".....131.............", "......1.............."};
    const unsigned colors[] = {0, 0x191833, 0xfffae5, 0xe8aa57, 0x92d6ff};
    memset(layer, 0, PLANE_W * PLANE_H * sizeof *layer);
    int cx = PLANE_W / 2, cy = PLANE_H / 2;
    for (int j = 0; j < 11; j++)
        for (int i = 0; i < 21; i++)
            if (shape[j][i] != '.') {
                int offset = pitch * (i - 10) / 10;
                fleck(cx + dir * 3 * (i - 10), cy + 3 * (j - 5 + offset), 3, colors[shape[j][i] - '0']);
            }
    if (step >= RELEASE && step < LAND) {
        for (int k = 0; k < 5; k++) fleck(cx - dir * (36 + k * 2), cy - 3 * pitch - 5, 2, 0xfff8dc);
        for (int k = 0; k < 3; k++) fleck(cx - dir * (34 + k * 2), cy - 3 * pitch + 5, 2, 0xffcf86);
    }
    lv_obj_set_pos(plane, 2 * x - cx, 2 * y - cy);
    visible(plane, true);
    lv_obj_invalidate(plane);
}
static void flight(int half) {
    int d = sender < target ? 1 : -1;
    int x0 = DESK_X(sender), x1 = DESK_X(target);
    int t = 2 * (step - RELEASE) + half, n = 2 * (LAND - RELEASE);
    if (step < 2 || step >= LAND + 7) {
        visible(plane, false);
    } else if (t < 0) {
        // Hold beside the face, wind up and flick. Match the throwing limb.
        int hand = step < 8 ? 32 - step : step == 8 ? 26 : 31;
        paper(x0 + d * hand, 144 - step * 2 - (sender == AI_GEMINI ? step / 2 : 0), d, -2);
    } else if (t <= n) {
        int lift = sender == AI_GEMINI ? 70 : sender == AI_CODEX ? 47 : 62;
        int x = x0 + d * 37 + (x1 - x0 - d * 66) * t / n;
        int y = 124 - 4 * lift * t * (n - t) / (n * n);
        paper(x, y, d, 5 * (2 * t - n) / n);
    } else {
        int k = t - n;
        // Bonk! The plane rebounds off the recipient and falls to the desk.
        paper(x1 - d * (29 + k), 124 - 3 * k + k * k / 2, d, 5 - k * 10 / 13);
    }
}
static void halfway(lv_timer_t *timer) {
    lv_timer_pause(timer);
    if (active && step >= RELEASE && step < LAND + 7) flight(1);
}
// Cache each unscaled sprite. A blink or a typing hand
// should only cost the pixels it actually changes on the two LCD buffers.
static void composite(int i, int x, int y) {
    sprite_t *old = &previous[i];
    const avatar_tile_t *tile = avatar_tile(&actors[i]);
    bool moved = !old->valid || x != old->x || y != old->y;
    if (moved) restore(DESK_X(i) - 49, 76, 98, 92);
    int left = AV_W, top = AV_H, right = -1, bottom = -1;
    for (int v = 0; v < AV_H; v++) {
        for (int u = 0; u < AV_W; u++) {
            uint32_t color = tile->data[v][u];
            if (!moved && old->tile.data[v][u] == color) continue;
            old->tile.data[v][u] = color;
            if (moved && color == UINT32_MAX) continue;
            left = LV_MIN(left, u);
            top = LV_MIN(top, v);
            right = LV_MAX(right, u);
            bottom = LV_MAX(bottom, v);
            int xx = x + u * (SCALE / 2), yy = y + v * (SCALE / 2);
            uint16_t *dst = pixels + 1600 * yy + 2 * xx;
            if (color == UINT32_MAX) {
                for (int j = 0; j < SCALE / 2; j++)
                    for (int k = 0; k < SCALE / 2; k++) {
                        uint16_t c = backdrop[(yy + j) * ROOM_W + xx + k];
                        uint16_t *p = dst + 1600 * j + 2 * k;
                        p[0] = p[1] = p[800] = p[801] = c;
                    }
            } else {
                uint16_t c = lv_color_to_u16(lv_color_hex(color));
                for (int j = 0; j < SCALE; j++)
                    for (int k = 0; k < SCALE; k++) dst[800 * j + k] = c;
            }
        }
    }
    if (!moved && right >= 0) {
        lv_area_t area = {2 * x + SCALE * left, 2 * y + SCALE * top, 2 * x + SCALE * (right + 1) - 1,
                          2 * y + SCALE * (bottom + 1) - 1};
        lv_obj_invalidate_area(canvas, &area);
    }
    old->valid=true;
    old->x=x; old->y=y;
}
static void draw_actor(int i) {
    avatar_t *a = &actors[i];
    int x = DESK_X(i) - 42, y = 90;
    a->pose = POSE_NORMAL;
    if (step >= 0 && (i == sender || i == target)) {
        a->direction = DESK_X(i) < DESK_X(i == sender ? target : sender) ? 1 : -1;
        if (i == sender && step < RELEASE + 5) {
            a->pose = POSE_THROW;
            a->beat = step;
            x += a->direction * (step < RELEASE ? -step / 2 : 5);
            if (i == AI_GEMINI) y -= step / 2;
        } else if (i == target && step >= LAND - (i == AI_CODEX ? 4 : 8) && step < LAND) {
            a->pose = POSE_TRACK;
            y -= i == AI_GEMINI ? 4 : 0;
        } else if (i == target && step >= LAND) {
            static const int bounce[RESUME - LAND] = {1, 5, 7, 6, 4, 1, 0, 2, 1, 0, 0, 0, 0, 0};
            a->pose = POSE_HIT;
            a->beat = step - LAND;
            x -= a->direction * bounce[a->beat];
            y -= bounce[a->beat] * (i == AI_GEMINI ? 2 : 1);
        } else if (i == sender && step >= LAND + 2 && step < RESUME - 2) {
            a->pose = POSE_LAUGH;
            a->beat = step - LAND - 2;
            y -= a->beat % 3 == 1 ? 4 : 0;
        }
    }
    composite(i, x, y);
}
static void render(void) {
    atmosphere();
    for (int i = 0; i < 3; i++)
        if (!(absent & (1 << i))) draw_actor(i);
    flight(0);
    if (step >= RELEASE && step < LAND + 7) {
        lv_timer_reset(glide);
        lv_timer_resume(glide);
    }
}
void office_tick(void) {
    if (!active) return;
    frame++;
    if (step >= 0 && ++step >= RESUME) {
        step = -1;
        last_throw = lv_tick_get();
        throw_delay = 80000 + (frame * 137) % 40000;
    }
    if (step < 0 && lv_tick_elaps(last_throw) >= throw_delay) {
        start_throw();
        last_throw = lv_tick_get();
        throw_delay = 30000;
    }
    render();
}
bool office_visible(void) { return active; }

// Diagnostics for a USB screen capture, read on the LVGL thread.
uint32_t office_frame(void) { return frame; }
int office_throw_step(void) { return active ? step : -1; }
void office_close(void) {
    if (!active) return;
    active = false;
    step = -1;
    lv_timer_pause(glide);
    visible(scene, false);
    lv_display_trigger_activity(lv_display_get_default());
}
void office_sync(const state_t *s, bool alert) {
    if (!active) return;
    int hour = atoi(s->time), light = hour < 6 || hour >= 20 ? 2 : hour >= 17 || hour < 8 ? 1 : 0;
    int off = 0;
    bool changed = lv_obj_has_flag(scene, LV_OBJ_FLAG_HIDDEN);
    alerting = alert;
    update_label(clock_label, s->time);
    for (int i = 0; i < 3; i++) {
        const ai_t *data = &s->ai[i];
        avatar_t *a = &actors[i];
        if (data->off) off |= 1 << i;
        if (data->mood != a->mood) {
            changed = true;
            a->mood = data->mood;
        }
        a->low = data->h5 >= 85 || data->wk >= 85;
        update_label(status[i], data->off ? "Away" : data->status);
        unsigned color = data->off                  ? 0x978b9b
                         : a->mood == MOOD_WAITING  ? 0xffce57
                         : a->mood == MOOD_FINISHED ? 0x7affa5
                                                    : 0xfff1db;
        if (!lv_color_eq(lv_obj_get_style_text_color(status[i], 0), lv_color_hex(color)))
            lv_obj_set_style_text_color(status[i], lv_color_hex(color), 0);
    }
    if (off != absent || light != lighting) {
        absent = off;
        lighting = light;
        for(int i=0;i<AI_COUNT;i++) previous[i].valid=false;
        room_paint(backdrop, light, off);
        restore(0, 0, ROOM_W, ROOM_H);
        changed = true;
    }
    if (step >= 0 && (!can_throw() || !available(sender) || !available(target))) {
        step = -1;
        last_throw = lv_tick_get();
        throw_delay = 60000;
        changed = true;
    }
    visible(toss, can_throw());
    if (changed) render();
}
void office_open(const state_t *s) {
    if (!scene || active) return;
    active = true;
    step = -1;
    last_throw = lv_tick_get();
    throw_delay = 15000;
    office_sync(s, false);
    visible(scene, true);
}
bool office_init(lv_obj_t *screen) {
    // Keep the framebuffer and scenery outside the small internal heap.
    size_t size = ROOM_W * ROOM_H * sizeof(uint16_t);
    size_t total = size * 5 + PLANE_W * PLANE_H * sizeof(uint32_t) + AI_COUNT*sizeof(sprite_t);
#ifdef ESP_PLATFORM
    backdrop = heap_caps_malloc(total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
    backdrop = malloc(total);
#endif
    if (!backdrop) return false;
    pixels = backdrop + ROOM_W * ROOM_H;
    layer = (uint32_t *)(pixels + 800 * 480);
    previous = (sprite_t *)(layer + PLANE_W * PLANE_H);
    scene = lv_obj_create(screen);
    lv_obj_remove_style_all(scene);
    lv_obj_set_size(scene, 800, 480);
    lv_obj_remove_flag(scene, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(scene, tap_room, LV_EVENT_CLICKED, NULL);
    visible(scene, false);
    canvas = lv_canvas_create(scene);
    lv_canvas_set_buffer(canvas, pixels, 800, 480, LV_COLOR_FORMAT_RGB565);
    lv_obj_remove_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
    plane = lv_canvas_create(scene);
    lv_canvas_set_buffer(plane, layer, PLANE_W, PLANE_H, LV_COLOR_FORMAT_ARGB8888);
    lv_obj_remove_flag(plane, LV_OBJ_FLAG_CLICKABLE);
    visible(plane, false);
    glide = lv_timer_create(halfway, 55, NULL);
    lv_timer_pause(glide);
    clock_label = label(scene, 400, 23, 134, &font_44, 0xffe7aa, "");
    for (int i = 0; i < 3; i++) {
        actors[i] = (avatar_t){.who = i, .scale = SCALE, .bg = UINT32_MAX, .frame = i * 11 + 1};
        label(scene, DESK_X(i) * 2, 369, 202, &font_28, accent[i], names[i]);
        status[i] = label(scene, DESK_X(i) * 2, 404, 202, &font_20, 0xfff1db, "");
    }
    label(scene, 400, 449, 300, &font_20, 0xc6bad6, "Tap to return");
    toss = lv_obj_create(scene);
    lv_obj_remove_style_all(toss);
    lv_obj_set_pos(toss, 628, 441);
    lv_obj_set_size(toss, 160, 39);
    lv_obj_remove_flag(toss, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(toss, tap_plane, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_bg_color(toss, lv_color_hex(0x392b43), 0);
    lv_obj_set_style_bg_opa(toss, 255, 0);
    lv_obj_set_style_bg_color(toss, lv_color_hex(0x574866), LV_STATE_PRESSED);

    label(toss, 80, 8, 154, &font_20, 0xffcc81, "Toss plane");
    return true;
}
