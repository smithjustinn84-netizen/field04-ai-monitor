// The office lives under the real alert banner. Only the LVGL thread changes it.
#include "sketch.h"
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "esp_random.h"
#endif

LV_FONT_DECLARE(font_20)
LV_FONT_DECLARE(font_28)
LV_FONT_DECLARE(font_44)

static const char *names[] = {"Claude", "Codex", "Gemini"};
static const unsigned accent[] = {0xffab75, 0x69f3c0, 0xc1b6ff};
static lv_obj_t *scene, *clock_label, *status[3], *arrow[3], *toss, *play, *caption;
static avatar_t actors[AI_COUNT];
static int lighting = -1, absent = -1, eligible, beat = -1, exit_in, pressed_desk = -1;
static bool active, dimmed, repaint;
static uint32_t frame, last, delay_ms;
static mischief_t book;
static prank_t prank;
static lv_timer_t *glide;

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

static bool ready(void) {
    return __builtin_popcount((unsigned)eligible) >= 2;
}
static void controls(void) {
    bool caught = prank.kind == BOSS && beat >= cues[BOSS].impact;
    visible(toss, ready() && !prank.kind);
    visible(play, ready() && !caught);
    visible(caption, prank.kind != QUIET);
    update_label(lv_obj_get_child(play, 0), prank.kind ? "Boss!" : "Prank");
    if (prank.kind)
        update_label(caption, caught ? "Hard at work" : prank.payback ? "Payback!" : cues[prank.kind].caption);
}
static void halfway(lv_timer_t *timer) {
    lv_timer_pause(timer);
    if (active && sketch_smooth(prank, beat)) draw_sketch(prank, beat, 1, frame, actors, absent);
}
static void render(void) {
    bool party = prank.kind == RAVE && beat >= 6 && beat < cues[RAVE].duration - 6;
    if (repaint || dimmed != party) {
        dimmed = party;
        repaint = false;
        stage_reset(lighting, absent, party);
    }
    // Time the next half-beat from the start of this drawing. Complex
    // poses otherwise push the plane into the following character frame.
    if (sketch_smooth(prank, beat)) {
        lv_timer_reset(glide);
        lv_timer_resume(glide);
    } else
        lv_timer_pause(glide);
    draw_sketch(prank, beat, 0, frame, actors, absent);
}
static void rest(void) {
    prank = (prank_t){0};
    beat = -1;
    last = lv_tick_get();
    delay_ms = next_delay(&book);
    lv_timer_pause(glide);
    controls();
}
static void begin(prank_t p) {
    if (!active || !can_play(p, eligible, lighting == 2)) return;
    prank = p;
    beat = 0;
    controls();
    render();
}
void office_play(bool plane_only) {
    if (!active || prank.kind || !ready()) return;
    begin(choose_prank(&book, eligible, lighting == 2, plane_only));
}
static void caught(void) {
    if (!ready() || !prank.kind || (prank.kind == BOSS && beat >= cues[BOSS].impact)) return;
    // A visitor interrupts only the bit of play they actually witnessed.
    // Never charge an interrupted prank that hasn't landed yet.
    prank = (prank_t){.kind = BOSS, .cast = eligible};
    beat = cues[BOSS].impact;
    remember_prank(&book, prank);
    controls();
    render();
}
static void tap_plane(lv_event_t *e) {
    (void)e;
    office_play(true);
}
static void tap_play(lv_event_t *e) {
    (void)e;
    if (prank.kind)
        caught();
    else
        office_play(false);
}
static void press_room(lv_event_t *e) {
    (void)e;
    pressed_desk = -1;
    if (!lv_indev_active()) return;
    lv_point_t pt;
    lv_indev_get_point(lv_indev_active(), &pt);
    // The actors can jump or walk between press and release. Hit-test the
    // actual pose at press time, in reverse paint order. Plaques never move.
    for (int i = AI_COUNT - 1; i >= 0; --i) {
        if (absent & SEAT(i)) continue;
        if (pt.y >= 364 && pt.y < 437 && abs((int)pt.x - DESK_X(i) * 2) <= 124) {
            pressed_desk = i;
            return;
        }
        if (pt.y < 340 && abs((int)pt.x - show.body[i].x * 2) <= AV_W * 3 + 8 &&
            abs((int)pt.y - show.body[i].y * 2) <= AV_H * 3 + 8) {
            pressed_desk = i;
            return;
        }
    }
}
static void tap_room(lv_event_t *e) {
    (void)e;
    if (pressed_desk >= 0 && ui_inspect(pressed_desk)) return;
    // Let the double take read on a short tap during the beach-ball bit.
    // The footer, second tap and normal navigation always leave immediately.
    lv_point_t pt = {0, 460};
    if (lv_indev_active()) lv_indev_get_point(lv_indev_active(), &pt);
    if (pt.y < 440 && prank.kind == BOSS && beat < cues[BOSS].impact) {
        caught();
        exit_in = 6;
    } else
        office_close();
}
void office_tick(void) {
    if (!active) return;
    frame++;
    if (exit_in && !--exit_in) {
        office_close();
        return;
    }
    if (prank.kind) {
        beat++;
        if (beat == prank_impact(prank)) {
            remember_prank(&book, prank);
            controls();
        }
        if (beat >= prank_duration(prank)) rest();
    } else if (ready() && lv_tick_elaps(last) >= delay_ms) {
        office_play(false);
        return;
    }
    render();
}
bool office_visible(void) {
    return active;
}
uint32_t office_frame(void) {
    return frame;
}
int office_throw_step(void) {
    return active && prank.kind == PLANE ? beat : -1;
}
const char *office_action(void) {
    return prank.kind ? cues[prank.kind].caption : "";
}

#ifndef ESP_PLATFORM
// Host-only cues for reproducible recordings and interrupt tests.
void office_seed(uint32_t seed) {
    book = (mischief_t){.random = seed};
}
void office_direct(prank_t p) {
    begin(p);
}
void office_in_between(void) {
    halfway(glide);
}
void office_repaint(void) {
    repaint = true;
    render();
}
prank_t office_current(void) {
    return prank;
}
const mischief_t *office_history(void) {
    return &book;
}
int office_beat(void) {
    return beat;
}
#endif

void office_close(void) {
    if (!active) return;
    active = false;
    exit_in = 0;
    rest();
    visible(scene, false);
    lv_display_trigger_activity(lv_display_get_default());
}
void office_sync(const state_t *s, bool alert) {
    if (!active) return;
    int hour = atoi(s->time), light = hour < 6 || hour >= 20 ? 2 : hour >= 17 || hour < 8 ? 1 : 0;
    int off = 0, seats = 0;
    bool changed = lv_obj_has_flag(scene, LV_OBJ_FLAG_HIDDEN);
    bool blocked = alert;
    update_label(clock_label, s->time);
    for (int i = 0; i < AI_COUNT; i++) {
        const ai_t *data = &s->ai[i];
        avatar_t *a = &actors[i];
        bool low = data->h5 >= 85 || data->wk >= 85;
        if (data->off)
            off |= SEAT(i);
        else if (data->mood == MOOD_WAITING)
            blocked = true;
        else if (data->mood == MOOD_IDLE || data->mood == MOOD_WORKING)
            seats |= SEAT(i);
        changed |= a->mood != data->mood || a->low != low;
        a->mood = data->mood;
        a->low = low;
        visible(arrow[i], s->browse && !data->off);
        update_label(status[i], data->off ? "Away" : data->status);
        unsigned color = data->off                  ? 0x978b9b
                         : a->mood == MOOD_WAITING  ? 0xffce57
                         : a->mood == MOOD_FINISHED ? 0x7affa5
                                                    : 0xfff1db;
        if (!lv_color_eq(lv_obj_get_style_text_color(status[i], 0), lv_color_hex(color)))
            lv_obj_set_style_text_color(status[i], lv_color_hex(color), 0);
    }
    bool was_ready = ready();
    eligible = blocked ? 0 : seats;
    if (off != absent || light != lighting) {
        absent = off;
        lighting = light;
        changed = repaint = true;
    }
    if ((prank.kind && !can_play(prank, eligible, lighting == 2)) || (!was_ready && ready())) {
        rest();
        changed = true;
    }
    controls();
    if (changed) render();
}
void office_open(const state_t *s) {
    if (!scene || active) return;
    active = true;
    rest(); // Keep the little black book across visits.
    office_sync(s, false);
    visible(scene, true);
}
static lv_obj_t *action(int x, const char *name, unsigned color, lv_event_cb_t tap) {
    lv_obj_t *obj = lv_obj_create(scene);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, 441);
    lv_obj_set_size(obj, 160, 39);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(obj, tap, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x392b43), 0);
    lv_obj_set_style_bg_opa(obj, 255, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x574866), LV_STATE_PRESSED);
    label(obj, 80, 8, 154, &font_20, color, name);
    return obj;
}
bool office_init(lv_obj_t *screen) {
    size_t size = ROOM_W * ROOM_H * 5 * sizeof(uint16_t) + stage_bytes();
#ifdef ESP_PLATFORM
    uint16_t *base = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    book.random = esp_random();
#else
    uint16_t *base = malloc(size);
    book.random = 0x4f464643;
#endif
    if (!base) return false;
    uint16_t *pixels = base + ROOM_W * ROOM_H;
    scene = lv_obj_create(screen);
    lv_obj_remove_style_all(scene);
    lv_obj_set_size(scene, 800, 480);
    lv_obj_remove_flag(scene, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(scene, press_room, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(scene, tap_room, LV_EVENT_CLICKED, NULL);
    visible(scene, false);
    lv_obj_t *canvas = lv_canvas_create(scene);
    lv_canvas_set_buffer(canvas, pixels, 800, 480, LV_COLOR_FORMAT_RGB565);
    lv_obj_remove_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
    stage_init(canvas, base, pixels + 800 * 480, pixels);
    glide = lv_timer_create(halfway, 55, NULL);
    lv_timer_pause(glide);
    clock_label = label(scene, 400, 23, 134, &font_44, 0xffe7aa, "");
    for (int i = 0; i < AI_COUNT; i++) {
        actors[i] = (avatar_t){.who = i, .scale = 6, .bg = UINT32_MAX};
        label(scene, DESK_X(i) * 2, 369, 202, &font_28, accent[i], names[i]);
        status[i] = label(scene, DESK_X(i) * 2, 404, 202, &font_20, 0xfff1db, "");
        arrow[i] = label(scene, DESK_X(i) * 2 + 104, 382, 26, &font_28, accent[i], ">");
        lv_obj_set_style_bg_color(arrow[i], lv_color_hex(0x201c35), 0);
        lv_obj_set_style_bg_opa(arrow[i], LV_OPA_COVER, 0);
    }
    label(scene, 400, 449, 300, &font_20, 0xc6bad6, "Tap to return");
    play = action(12, "Prank", 0xffcc81, tap_play);
    toss = action(628, "Toss plane", 0xffcc81, tap_plane);
    caption = label(scene, 708, 449, 180, &font_20, 0xffcc81, "");
    return true;
}
