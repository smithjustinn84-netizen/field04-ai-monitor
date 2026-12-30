// The office lives under the real alert banner. Only the LVGL thread changes it.
#include "sketch.h"
#include "rewards.h"
#include "life.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "esp_random.h"
#endif

LV_FONT_DECLARE(font_16)
LV_FONT_DECLARE(font_20)
LV_FONT_DECLARE(font_44)

static const char *names[] = {"Claude", "Codex", "Gemini"};
static const unsigned accent[] = {0xffab75, 0x69f3c0, 0xc1b6ff};
static lv_obj_t *scene, *clock_label, *status[3], *arrow[3], *toss, *play, *caption;
static lv_obj_t *nameplate[AI_COUNT], *shared_unit[AI_COUNT], *shared_name[AI_COUNT];
static lv_obj_t *awards, *inbox, *back;
static lv_obj_t *album, *replay, *next_scene, *done, *preview_name, *preview_badge;
static bool natural, window_press, petting;
static lv_point_t start_point;
static panel_t pressed_panel;
static scene_id_t pressed_preview;
static uint32_t album_at;
static int shown_light = -1;
static lv_obj_t *server, *paper;
static int build_key, build_status, pending, clicked_build, clicked_page;
static bool plus;
static int levels[AI_COUNT], pressed_task;
static bool work;
static struct {
    lv_obj_t *box, *project, *title, *elapsed, *tip[3];
    int key;
} task[AI_COUNT];
static int guests, provider[AI_COUNT], routes[AI_COUNT], pressed_route, regulars;
// A long LVGL label can elide its text. Compare the unabridged wire name.
static char model_names[AI_COUNT][sizeof(((office_seat_t *)0)->name)];
static int pressed_page;
static gag_t pressed_cue;
static struct {
    lv_obj_t *unit, *value;
    int pct, phase;
} gauges[AI_COUNT][METER_COUNT];
static avatar_t actors[AI_COUNT];
static int lighting = -1, absent = -1, eligible, beat = -1, exit_in, pressed_desk = -1;
static bool active, dimmed, repaint;
static uint32_t frame, last, delay_ms;
static uint32_t ambient;
static bool paused;
static lv_obj_t *dashboard_body;
static uint16_t *room_pixels;
static mischief_t book, visit;
static dropins_t flights;
static prank_t prank;
static lv_timer_t *glide;
static gag_t previous_story, manual_story, pressed_play;
static bool story_played, clock_pressed, hold_handled;
static gallery_t gallery;
static uint32_t preview_start;
static lv_obj_t *cast_list, *cast_title, *cast_next, *cast_done, *cast_names[PREVIEW_COLS], *cast_move;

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

static void tint(lv_obj_t *label, unsigned rgb) {
    if (!lv_color_eq(lv_obj_get_style_text_color(label, 0), lv_color_hex(rgb)))
        lv_obj_set_style_text_color(label, lv_color_hex(rgb), 0);
}
static bool readings(int who, const ai_t *agent) {
    int values[METER_COUNT] = {context_percent(agent), agent->h5, agent->wk};
    bool changed = false;
    bool shared = provider[who] != who;
    visible(shared_unit[who], shared);
    visible(shared_name[who], shared);
    if (shared) {
        static const char *owners[] = {"Shared · Claude", "Shared · Codex", "Shared · Gemini"};
        update_label(shared_name[who], owners[provider[who]]);
        tint(shared_name[who], role_accent(actors[who].role));
    }
    for (int k = 0; k < METER_COUNT; k++) {
        lv_obj_t *value = gauges[who][k].value;
        bool shown = !agent->off && (!shared || k == CONTEXT_SLOT);
        visible(gauges[who][k].unit, shown);
        visible(value, shown);
        if (!shown) continue;
        int pct = values[k];
        if (pct != gauges[who][k].pct) {
            gauges[who][k].pct = pct;
            gauges[who][k].phase = -1;
            changed = true;
        }
        char text[20];
        if (pct >= 0) snprintf(text, sizeof text, "%d%%", pct);
        else if (k == CONTEXT_SLOT && agent->ctx_k >= 0) {
            if (agent->ctx_k < 1000) snprintf(text, sizeof text, "%dk", agent->ctx_k);
            else snprintf(text, sizeof text, "%.1fM", agent->ctx_k / 1000.0);
        } else strcpy(text, k != CONTEXT_SLOT && pct == -1 ? "None" : "--");
        update_label(value, text);
        tint(value, pct >= 90 ? 0xff826e : pct >= 75 ? 0xffd06f : pct < 0 ? 0xaca6bd : 0xfff1dd);
    }
    return changed;
}
static void draw_meters(bool reset) {
    for (int i = 0; i < AI_COUNT; i++) {
        if (absent & SEAT(i)) continue;
        for (int k = 0; k < METER_COUNT; k++) {
            if ((guests & SEAT(i)) && k != CONTEXT_SLOT) break;
            int pct = gauges[i][k].pct;
            // Stagger the small highlights. Only real usage changes the fill.
            unsigned t = (ambient + 17 * i + 31 * k) % 97;
            int phase = pct > 0 && t < 6 ? 1 + t / 2 : 0;
            if (reset || gauges[i][k].phase != phase) {
                stage_meter(i, provider[i], k, pct, phase);
                gauges[i][k].phase = phase;
            }
        }
    }
}

static bool ready(void) {
    return __builtin_popcount((unsigned)eligible) >= 2;
}
static void controls(void) {
    bool caught = prank.kind == BOSS && beat >= cues[BOSS].impact;
    bool story = prank.kind >= KEYBOARD_CAT || social_visit(prank);
    bool demo = rehearsing();
    bool free = !gallery.page && !prank.kind && !demo && !life.panel;
    visible(album, !paused && !prank.kind && !gallery.page);
    update_label(lv_obj_get_child(album, 0), demo         ? (life.now.guest ? "< Bonds" : "< Scenes")
                                             : life.panel ? "Close"
                                                          : "Life");
    visible(preview_name, demo);
    visible(preview_badge, demo);
    visible(replay, demo);
    visible(next_scene, demo);
    visible(done, demo);
    visible(back, !demo);
    visible(clock_label, !gallery.page && !life.panel && !demo);
    if (demo) update_label(preview_name, life.now.guest ? guest_caption(life.now) : moments[life.now.id].caption);
    // Small single-desk routines leave neighbouring job links in place.
    // Flights, group action and window gestures need the full skyline.
    bool small = (life.now.id >= ORIGAMI && life.now.id <= GRAVITY) || life.now.id == MANY_HANDS ||
                 life.now.id == BIG_JOB || life.now.id == RESERVES;
    for (int i = 0; i < AI_COUNT; i++) {
        bool covered = playing() && (!small || (life.now.mask & SEAT(i)));
        visible(task[i].box, work && task[i].key && free && !covered);
    }
    visible(inbox, work && free);
    visible(awards, work && free);
    update_label(back, work && free ? "Back" : "Tap to return");
    visible(toss, free && ready());
    visible(play, !gallery.page && !life.panel && !demo && (story || ((ready() || regulars) && !caught)));
    visible(server, plus && build_status != GH_OFF && free && !playing());
    visible(paper, plus && free && !playing());
    visible(caption, prank.kind != QUIET);
    update_label(lv_obj_get_child(play, 0), story ? "Done" : prank.kind ? "Boss!" : ready() ? "Prank" : "Visit");
    bool recall = prank.payback && (!is_signature(prank.kind) || beat < 9);
    bool chased = prank.rider && (prank.outcome & RETURN_MAIL) && beat >= flight_end(prank);
    if (prank.rider && beat < ARRIVE) update_label(caption, "Dropping in!");
    else if (social_visit(prank))
        update_label(caption, greetings[prank.visit].caption);
    else if (chased) update_label(caption, "Return mail!");
    else if (prank.kind) update_label(caption, caught ? "Hard at work" : recall ? "Payback!" : cues[prank.kind].caption);
}
static bool in_motion(void) {
    if (playing()) return life_smooth();
    return gallery.cue.kind ? sketch_smooth(gallery.cue, gallery.beat) : sketch_smooth(prank, beat);
}
static void halfway(lv_timer_t *timer) {
    lv_timer_pause(timer);
    if (active && in_motion()) draw_sketch(prank, beat, 1, frame, actors, absent, &gallery);
}
static void render(void) {
    bool party = prank.kind == RAVE && beat >= 6 && beat < cues[RAVE].duration - 6;
    party |= life_dim();
    int light = life_light(lighting);
    bool reset = repaint || dimmed != party || shown_light != light;
    if (reset) {
        dimmed = party;
        repaint = false;
        shown_light = light;
        stage_reset(light, absent, guests, party, levels);
    }
    stage_ambient(ambient);
    work_time(ambient);
    draw_meters(reset);
    // Time the next half-beat from the start of this drawing. Complex
    // poses otherwise push the plane into the following character frame.
    if (in_motion()) {
        lv_timer_reset(glide);
        lv_timer_resume(glide);
    } else
        lv_timer_pause(glide);
    draw_sketch(prank, beat, 0, frame, actors, absent, &gallery);
}
static void cast_page(int page) {
    gallery = (gallery_t){.page = page};
    visible(cast_list, page != 0);
    visible(clock_label, !page);
    if (!page) return;
    preview_start = lv_tick_get();
    update_label(cast_title, page == 1 ? "Tap a guest to play   ·   1 of 2" : "Tap a guest to play   ·   2 of 2");
    update_label(cast_next, "Next >");
    visible(cast_move, false);
    lv_obj_set_pos(cast_title, 195, 6);
    lv_obj_set_pos(cast_next, 11, 6);
    lv_obj_set_pos(cast_done, 687, 6);
    lv_obj_set_width(cast_title, 410);
    lv_obj_set_style_text_font(cast_title, &font_20, 0);
    for (int i = 0; i < PREVIEW_COLS; i++) {
        role_t role = preview_role(page, i);
        lv_obj_set_pos(cast_names[i], 6 + i * 200, 147);
        update_label(cast_names[i], role == VISITOR ? "Other models" : role_name(role));
        tint(cast_names[i], role_accent(role));
    }
}
static void audition(role_t role, int partner, bool reply) {
    int guest = (partner + 1) % AI_COUNT;
    gallery.partner = partner;
    gallery.role = role;
    gallery.beat = 0;
    gallery.cue = (prank_t){.kind = signature_of(reply ? REGULAR : role, partner),
                            .from = reply ? partner : guest, .to = reply ? guest : partner,
                            .cast = SEAT(partner) | SEAT(guest)};
    preview_start = lv_tick_get();
    update_label(cast_next, "< Cast");
    lv_obj_set_pos(cast_next, 28, 10);
    lv_obj_set_pos(cast_done, 670, 10);
    update_label(cast_title, "Preview");
    lv_obj_set_style_text_font(cast_title, &font_16, 0);
    lv_obj_set_width(cast_title, 150);
    lv_obj_set_pos(cast_title, 4, 43);
    update_label(cast_move, cues[gallery.cue.kind].caption);
    visible(cast_move, true);
    char choose[16];
    snprintf(choose, sizeof choose, "%s >", names[partner]);
    const char *labels[] = {role_name(role), "Replay", choose, reply ? "Swap" : "Reply"};
    for (int i = 0; i < PREVIEW_COLS; i++) {
        lv_obj_set_pos(cast_names[i], (i < 2 ? 79 : 721) - 94, i % 2 ? 128 : 68);
        update_label(cast_names[i], labels[i]);
        tint(cast_names[i], i % 2 ? 0xffefd4 : i ? accent[partner] : role_accent(role));
    }
}
static void rest(void) {
    if (life.panel) album_open(HIDDEN);
    life_cancel();
    window_press = petting = false;
    if (gallery.page) cast_page(0);
    prank = (prank_t){0};
    beat = -1;
    last = lv_tick_get();
    delay_ms = next_delay(&book);
    story_played = false;
    lv_timer_pause(glide);
    controls();
}
static void begin_event(prank_t p, bool automatic) {
    int allowed = p.kind >= KEYBOARD_CAT || p.rider ? regulars : eligible;
    if (!active || gallery.page || !can_play(p, allowed, lighting == 2)) return;
    if (is_signature(p.kind) && ((!guests && !p.rider) || !fits_pair(p, actors))) return;
    life_cancel();
    window_press = false;
    natural = automatic;
    if (p.kind >= KEYBOARD_CAT) {
        previous_story = p.kind;
        story_played = true;
    }
    prank = p;
    beat = 0;
    if (p.rider) record_dropin(&flights, p, beat);
    controls();
    render();
}
static void begin(prank_t p) { begin_event(p, false); }
void office_invite(void) {
    if (!active || paused || gallery.page || prank.kind || exit_in || !regulars || life.panel || rehearsing()) return;
    begin(choose_dropin(&book, &flights, regulars, actors));
}
static void play_prank(bool plane_only, bool automatic) {
    if (!active || paused || gallery.page || prank.kind || exit_in) return;
    if (!plane_only && regulars && (!ready() || visit_due(&book, &flights))) {
        prank_t flight = choose_dropin(&book, &flights, regulars, actors);
        if (automatic) flight = guest_flight(flight, &flights, regulars);
        begin_event(flight, automatic);
        return;
    }
    if (!ready()) return;
    begin_event(guests ? visiting_prank(&visit, eligible, lighting == 2, plane_only, actors, -1)
                       : choose_prank(&book, eligible, lighting == 2, plane_only),
                automatic);
}
void office_play(bool plane_only) {
    if (!life.panel && !rehearsing()) play_prank(plane_only, false);
}
void office_guests(void) {
    if (!active || paused || exit_in) return;
    int next = (gallery.page + 1) % 3;
    rest();
    cast_page(next);
    controls();
    render();
}
void office_story(void) {
    if (!active || paused || gallery.page || exit_in) return;
    // A clock tap may call the pilot in daylight too. It still needs Gemini.
    prank_t p = next_story(regulars, true, manual_story);
    if (!p.kind) { office_guests(); return; }
    manual_story = p.kind;
    rest();
    begin(p);
}
static void caught(void) {
    if ((!ready() && !prank.rider) || !prank.kind || (prank.kind == BOSS && beat >= cues[BOSS].impact)) return;
    // A visitor interrupts only the bit of play they actually witnessed.
    // Never charge an interrupted prank that hasn't landed yet.
    bool flyby = prank.rider != REGULAR;
    prank = (prank_t){.kind = BOSS, .cast = eligible};
    beat = cues[BOSS].impact;
    if (!guests && !flyby) remember_prank(&book, prank);
    controls();
    render();
}
static void tap_plane(lv_event_t *e) {
    (void)e;
    office_play(true);
}
static void tap_play(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    if (event == LV_EVENT_PRESSED) {
        pressed_play = prank.kind;
        return;
    }
    // A timer or a live update can change the action under a held finger.
    if (pressed_play != prank.kind) return;
    if (event == LV_EVENT_LONG_PRESSED && !prank.kind && regulars) {
        office_invite();
        return;
    }
    if (prank.kind >= KEYBOARD_CAT || social_visit(prank)) {
        rest();
        render();
    } else if (prank.kind)
        caught();
    else
        office_play(false);
}
static void demo_or_album(int id, int a, int b, panel_t page) {
    if (!active || paused || exit_in || (unsigned)id >= LIFE_COUNT) return;
    if (prank.kind || gallery.page) rest();
    life_cancel();
    album_at = lv_tick_get();
    window_press = false;
    if (id) album_next(id);
    if (id && life_demo(id, a, b))
        album_open(HIDDEN);
    else
        album_open(page);
    controls();
    render();
}
void office_life(int id) { demo_or_album(id, -1, -1, BONDS); }
static void preview_guest(scene_id_t id, int crew) {
    if (!active || paused || exit_in || !guest_demo(life.selected_guest, crew, id)) return;
    album_at = lv_tick_get();
    window_press = false;
    album_open(HIDDEN);
    controls();
    render();
}
static void album_control(lv_event_t *e) {
    lv_obj_t *button = lv_event_get_current_target(e);
    if (button == album)
        demo_or_album(0, -1, -1, rehearsing() ? (life.now.guest ? GUEST_BONDS : TITLES) : life.panel ? HIDDEN : BONDS);
    else if (rehearsing()) {
        if (life.now.guest && (button == replay || button == next_scene)) {
            int crew = partner_of(life.now);
            preview_guest(button == replay ? life.now.id : guest_next(life.now.id, crew), crew);
        } else if (button == next_scene)
            office_life(album_next(life.now.id));
        else if (button == replay)
            demo_or_album(life.now.id, life.now.a, life.now.b, HIDDEN);
        else if (button == done)
            demo_or_album(0, -1, -1, HIDDEN);
    }
}
static int closest(int x, int mask) {
    int best = -1, dist = 1000;
    for (int i = 0; i < 3; i++) {
        int d = abs(x - 2 * DESK_X(i));
        if ((mask & SEAT(i)) && d < dist) {
            best = i;
            dist = d;
        }
    }
    return best;
}
static void drag_room(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_PRESSING) {
        life.holding = false;
        if (lv_event_get_code(e) == LV_EVENT_PRESS_LOST) window_press = false;
        return;
    }
    if (!life.holding || !lv_indev_active()) return;
    lv_point_t pt;
    lv_indev_get_point(lv_indev_active(), &pt);
    life.laser_x = LV_CLAMP(4, pt.x / 2, 395);
    life.laser_y = LV_CLAMP(12, pt.y / 2, 172);
}
static void window_release(lv_point_t pt) {
    window_press = false;
    if (paused || prank.kind || !regulars || life.panel || rehearsing() || gallery.page) return;
    int dx = pt.x - start_point.x, dy = pt.y - start_point.y;
    int b = closest(pt.x, regulars), a = closest(start_point.x, regulars);
    if (abs(dx) > 135 && abs(dx) > abs(dy)) {
        if (a == b) return;
        begin((prank_t){.kind = PLANE, .from = a, .to = b, .cast = duo(a, b)});
        return;
    }
    if (dy > 86) {
        life.food_x = pt.x / 2;
        life_start(TREAT, b, -1, false, false);
    } else if (abs(dx) < 50 && abs(dy) < 50) {
        life.knocks = lv_tick_elaps(life.knock_at) > 3500 ? 1 : LV_MIN(4, life.knocks + 1);
        life.knock_at = lv_tick_get();
        life_start(KNOCK, a, -1, false, false);
    }
    controls();
    render();
}
static void press_room(lv_event_t *e) {
    (void)e;
    pressed_desk = -1;
    pressed_page = gallery.page;
    pressed_panel = life.panel;
    pressed_preview = rehearsing() ? life.now.id : STILL;
    window_press = petting = false;
    pressed_cue = gallery.cue.kind;
    clock_pressed = hold_handled = false;
    if (!lv_indev_active()) return;
    lv_point_t pt;
    lv_indev_get_point(lv_indev_active(), &pt);
    start_point = pt;
    if (pt.y < 360 && (life.panel || rehearsing())) return;
    clock_pressed = !gallery.page && pt.y < 87 && abs((int)pt.x - 400) < 80;
    if (gallery.page && pt.y < 178) return;
    if (!gallery.page && life_pet(pt.x / 2, pt.y / 2)) {
        petting = true;
        render();
        return;
    }
    window_press = !paused && !prank.kind && !clock_pressed && regulars && pt.y < 90;
    if (window_press || clock_pressed) return;
    // The actors can jump or walk between press and release. Hit-test the
    // actual pose at press time, in reverse paint order. Plaques never move.
    for (int i = AI_COUNT - 1; i >= 0; --i) {
        if (absent & SEAT(i)) continue;
        if (pt.y >= 360 && pt.y < 440 && abs((int)pt.x - DESK_X(i) * 2) <= 124) {
            pressed_desk = i;
            pressed_route = routes[i];
            return;
        }
        if (pt.y < 340 && abs((int)pt.x - show.body[i].x * 2) <= AV_W * 3 + 8 &&
            abs((int)pt.y - show.body[i].y * 2) <= AV_H * 3 + 8) {
            pressed_desk = i;
            pressed_route = routes[i];
            return;
        }
    }
}
static void hold_room(lv_event_t *e) {
    (void)e;
    if (hold_handled || pressed_page != gallery.page || pressed_cue != gallery.cue.kind) return;
    if (window_press) {
        hold_handled = true;
        window_press = false;
        if (!paused && !prank.kind && (regulars & SEAT(FOX)) && life_start(DOT, FOX, -1, false, false)) {
            life.holding = true;
            life.laser_x = start_point.x / 2;
            life.laser_y = start_point.y / 2;
            controls();
            render();
        }
    } else if (clock_pressed) {
        hold_handled = true;
        office_guests();
    } else if (pressed_desk >= 0 && guests && !gallery.page && !life.panel && !rehearsing() && !prank.kind &&
               !exit_in && ready() && routes[pressed_desk] == pressed_route && (eligible & SEAT(pressed_desk))) {
        prank_t p = visiting_prank(&visit, eligible, lighting == 2, false, actors, pressed_desk);
        if (p.kind) {
            hold_handled = true;
            begin(p);
        }
    }
}
static void tap_room(lv_event_t *e) {
    (void)e;
    if (hold_handled || pressed_page != gallery.page || pressed_cue != gallery.cue.kind) return;
    lv_point_t pt = {0, 460};
    if (lv_indev_active()) lv_indev_get_point(lv_indev_active(), &pt);
    if (petting || life.panel != pressed_panel || pressed_preview != (rehearsing() ? life.now.id : STILL)) return;
    if (life.panel && start_point.y < 360) {
        if (pt.y >= 360 || abs(pt.y - start_point.y) > 32 || abs(pt.x - start_point.x) > 76) return;
        bool visitor = life.panel == GUEST_BONDS;
        int i = (visitor || life.panel == BONDS) && pt.y >= 54 ? (pt.y - 54) / 77 : -1;
        // A short swipe across two neighbouring cards is not a selection.
        if (life.panel == GUESTS || visitor) {
            if ((pt.y < 54) != (start_point.y < 54)) return;
            if (pt.y >= 54) {
                int stride = visitor ? 77 : 60;
                if ((pt.y - 54) / stride != (start_point.y - 54) / stride) return;
                if (!visitor && pt.y < 294 && (pt.x < 400) != (start_point.x < 400)) return;
            }
        }
        int id = album_tap(pt.x, pt.y);
        album_at = lv_tick_get();
        if (id && visitor)
            preview_guest(id, i);
        else if (id)
            demo_or_album(id, i, i < 0 ? -1 : (i + 1) % 3, HIDDEN);
        else {
            controls();
            render();
        }
        return;
    }
    if (rehearsing() && start_point.y < 360) return;
    if (window_press) {
        window_release(pt);
        return;
    }
    if (clock_pressed) {
        if (pt.y < 87 && abs((int)pt.x - 400) < 80) office_story();
        return;
    }
    if (gallery.page && pt.y < 178) {
        if (pt.x >= 642 && pt.y < 50) rest();
        else if (gallery.cue.kind) {
            if (pt.x < 158 && pt.y < 50) cast_page(gallery.page);
            else {
                bool reply = gallery.cue.from == gallery.partner;
                int partner = gallery.partner;
                if (pt.x >= 642 && pt.y < 112) partner = (partner + 1) % AI_COUNT;
                else if (pt.x >= 642) reply = !reply;
                audition(gallery.role, partner, reply);
            }
        } else if (pt.y < 40) cast_page(3 - gallery.page);
        else {
            role_t role = preview_role(gallery.page, LV_CLAMP(0, pt.x / 200, PREVIEW_COLS - 1));
            static const int partners[ROLE_COUNT] = {
                [SONNET] = AI_CODEX, [NEON] = AI_CLAUDE, [FABLE] = AI_GEMINI, [OPUS] = AI_CODEX,
                [CARBON] = AI_GEMINI, [ASTRA] = AI_CLAUDE, [SOL] = AI_CODEX, [VISITOR] = AI_GEMINI};
            audition(role, partners[role], false);
        }
        controls();
        render();
        return;
    }
    if (pressed_desk >= 0 && (routes[pressed_desk] != pressed_route || ui_inspect(pressed_desk))) return;
    // Let the double take read on a short tap during the beach-ball bit.
    // The footer, second tap and normal navigation always leave immediately.
    if (pt.y < 440 && prank.kind == BOSS && beat < cues[BOSS].impact) {
        caught();
        exit_in = 6;
    } else
        office_close();
}
void office_tick(void) {
    if (!active) return;
    frame++;
    if (!paused && !prank.kind && !gallery.page && !life.panel) ambient++;
    if (exit_in && !--exit_in) {
        office_close();
        return;
    }
    if (life.panel || rehearsing()) {
        if (lv_tick_elaps(album_at) >= 90000)
            demo_or_album(0, -1, -1, HIDDEN);
        else if (rehearsing())
            life_tick(false);
    } else if (gallery.page) {
        if (lv_tick_elaps(preview_start) >= 20000) rest();
        else if (gallery.cue.kind && ++gallery.beat >= prank_duration(gallery.cue))
            cast_page(gallery.page);
    } else if (prank.kind) {
        beat++;
        if (life.purr > 0) life.purr--;
        record_dropin(&flights, prank, beat);
        if (prank.rider && (beat == ARRIVE || beat == flight_end(prank))) controls();
        if (prank.payback && is_signature(prank.kind) && beat == 9) controls();
        if (beat == prank_impact(prank) && !social_visit(prank)) {
            if (prank.kind > QUIET && prank.kind < GAG_COUNT) ui_prank_landed();
            remember_prank(guests ? &visit : &book, prank);
            controls();
        }
        if (beat == life_impact(prank)) life_landed(prank, natural);
        if (natural && prank.rider && (prank.outcome & RETURN_MAIL) && beat == flight_end(prank) + MAIL_HIT)
            guest_landed(prank, true);
        if (beat >= prank_duration(prank)) {
            if (prank.kind < GAG_COUNT) rest();
            else {
                // Leave the original 45–120 second prank timer intact.
                prank = (prank_t){0};
                beat = -1;
                controls();
            }
        }
    } else if (!paused && eligible) {
        uint32_t elapsed = lv_tick_elaps(last);
        uint32_t when = 18000 + delay_ms % 13000;
        if (elapsed >= delay_ms && !life.holding && !window_press) {
            if (ready() || regulars) {
                play_prank(false, true);
                return;
            }
            rest();
        } else if (!story_played && !playing() && !window_press && elapsed >= when && elapsed < when + 4000) {
            // One brief interlude between antics. Don't start a stale one
            // after a sleeping computer or an alert has delayed the room.
            story_played = true;
            prank_t p = next_story(regulars, lighting == 2, previous_story);
            if (p.kind) {
                begin_event(p, true);
                return;
            }
        }
        bool gap = (story_played || elapsed + 7800 < when || elapsed >= when + 4000) && elapsed + 7800 < delay_ms;
        if (life_tick(gap && !window_press)) controls();
    }
    render();
}
bool office_visible(void) {
    return active;
}
// The workshop borrows the hidden room's buffer. None of the live players,
// assignments, timers or prank journals take part in an audition.
uint16_t *office_preview_frame(const state_t *s, int group, uint32_t tick) {
    if (active || !room_pixels || (unsigned)group > 1) return NULL;
    static avatar_t sample[AI_COUNT];
    if (!tick) {
        int unlocked[AI_COUNT];
        for (int i = 0; i < AI_COUNT; i++) {
            int mood = group && i == 1 ? MOOD_IDLE : group && i == 2 ? MOOD_WAITING : MOOD_WORKING;
            sample[i] = (avatar_t){.who = i, .mood = mood, .scale = 6, .bg = UINT32_MAX};
            unlocked[i] = reward_level(s->wins[i]);
        }
        work_sync(s);
        work_examples(group);
        stage_reset(1, 0, 0, false, unlocked);
        repaint = true; // restore the entire live office on the next visit
    }
    stage_ambient(tick);
    work_time(tick);
    draw_sketch((prank_t){0}, -1, 0, tick, sample, 0, &(gallery_t){0});
    return room_pixels + 88 * 800; // only the stage, never the live clock or meters
}
uint32_t office_frame(void) {
    return frame;
}
int office_throw_step(void) {
    return active && prank.kind == PLANE ? beat : -1;
}
const char *office_action(void) {
    if (life.panel) return "Office life";
    if (playing()) return life.now.guest ? guest_caption(life.now) : moments[life.now.id].caption;
    if (social_visit(prank)) return greetings[prank.visit].caption;
    if (gallery.cue.kind) return "Guest preview";
    if (gallery.page) return gallery.page == 1 ? "Guest preview 1" : "Guest preview 2";
    return prank.kind ? cues[prank.kind].caption : "";
}

#ifndef ESP_PLATFORM
// Host-only cues for reproducible recordings and interrupt tests.
void office_seed(uint32_t seed) {
    book = (mischief_t){.random = seed};
    visit = (mischief_t){.random = seed};
    flights = (dropins_t){0};
}
void office_sky_time(uint32_t tick) {
    ambient = tick;
    render();
}
void office_direct(prank_t p) {
    begin(p);
}
void office_automatic(prank_t p) { begin_event(p, true); }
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
const mischief_t *office_visit_history(void) {
    return &visit;
}
const gallery_t *office_gallery(void) {
    return &gallery;
}
int office_beat(void) {
    return beat;
}
#endif

void office_close(void) {
    if (!active) return;
    if (prank.kind && prank.kind < WAR && !prank.rider && (regulars & SEAT(prank.from))) life.culprit = prank.from;
    life_depart();
    active = false;
    exit_in = 0;
    rest();
    visible(scene, false);
    visible(dashboard_body, true);
    lv_display_trigger_activity(lv_display_get_default());
}
void office_sync(const state_t *s, bool alert) {
    if (!active) return;
    int hour = atoi(s->time), light = hour < 6 || hour >= 20 ? 2 : hour >= 17 || hour < 8 ? 1 : 0;
    int off = 0, seats = 0, borrowed = 0, models = 0, finished = 0, cups = 0;
    bool changed = lv_obj_has_flag(scene, LV_OBJ_FLAG_HIDDEN);
    bool blocked = alert, handoff = false;
    update_label(clock_label, s->time);
    work = s->work;
    changed |= plus != s->plus || build_status != s->build.status || pending != s->due;
    plus = s->plus;
    work_sync(s);
    build_status = LV_CLAMP(0, s->build.status, GH_EMPTY);
    build_key = s->build.key;
    pending = s->due;
    if (plus) {
        static const char *const status_text[] = {"Off",    "Checking", "Running", "Passed",
                                                  "Failed", "Stopped",  "Offline", "No runs"};
        char summary[16];
        if (build_status == GH_RUNNING && s->build.total > 0)
            snprintf(summary, sizeof summary, "%d/%d jobs", LV_MIN(s->build.done, 999), LV_MIN(s->build.total, 999));
        else
            snprintf(summary, sizeof summary, "%s", status_text[build_status]);
        update_label(lv_obj_get_child(server, 1), summary);
        tint(lv_obj_get_child(server, 1), build_status == GH_FAIL   ? 0xff9585
                                          : build_status == GH_PASS ? MINT
                                                                    : 0xffd778);
        if (pending)
            snprintf(summary, sizeof summary, "%d item%s", LV_MIN(pending, 999), pending == 1 ? "" : "s");
        else
            strcpy(summary, "Edition");
        update_label(lv_obj_get_child(paper, 0), pending ? "Review" : "Daily");
        update_label(lv_obj_get_child(paper, 1), summary);
    }
    char mail[24] = "Inbox";
    if (s->unread) snprintf(mail, sizeof mail, "Inbox  %d", s->unread);
    update_label(lv_obj_get_child(inbox, 0), mail);
    tint(lv_obj_get_child(inbox, 0), s->unread ? 0xffd166 : 0xfff1db);
    for (int i = 0; i < AI_COUNT; i++) {
        const office_seat_t *seat = &s->seats[i];
        int owner = seat->route ? seat->provider : i;
        const char *name = seat->route && seat->name[0] ? seat->name : names[i];
        if (routes[i] != seat->route ||
            (seat->route && (provider[i] != owner || strcmp(model_names[i], seat->name)))) {
            // Routes are stable for a visit. Even two silver fallback bots
            // must never swap a pending tap, a prop or a grudge.
            handoff = true;
            memcpy(model_names[i], seat->name, sizeof model_names[i]);
            if (pressed_desk == i) pressed_route = -1;
            for (int j = 0; j < AI_COUNT; j++)
                visit.owes[i][j] = visit.owes[j][i] = (grudge_t){0};
        }
        provider[i] = owner;
        ai_t reading = s->ai[provider[i]];
        if (seat->route) {
            reading.mood = seat->mood;
            reading.ctx_k = seat->ctx_k;
            reading.win_k = seat->win_k;
            memcpy(reading.status, seat->status, sizeof reading.status);
        }
        if (provider[i] != i) borrowed |= SEAT(i);
        routes[i] = seat->route;
        if (!s->ai[i].off && s->ai[i].mood == MOOD_WAITING) blocked = true;
        const ai_t *data = &reading;
        avatar_t *a = &actors[i];
        a->role = seat->route ? avatar_role(seat->name) : REGULAR;
        if (a->role) models |= SEAT(i);
        unsigned ink = a->role ? role_accent(a->role) : accent[i];
        int level = work && owner == i && !data->off ? reward_level(s->wins[i]) : 0;
        if (level > REWARD_BRONZE) cups |= SEAT(i);
        if (!data->off && !a->role && owner == i && data->mood == MOOD_FINISHED) finished |= SEAT(i);
        if (level != levels[i]) {
            levels[i] = level;
            repaint = changed = true;
        }
        const task_t *t = &s->tasks[i];
        int op = work_op(i);
        task[i].key = !data->off && t->key > 0 && (data->mood >= MOOD_WAITING || op == OP_FAILED) ? t->key : 0;
        if (task[i].key) {
            unsigned accent_color = data->mood == MOOD_WAITING ? 0xffd166 : op == OP_FAILED ? 0xff8875 : ink;
            update_label(task[i].project, t->project);
            update_label(task[i].title, t->title);
            update_label(task[i].elapsed, t->elapsed);
            tint(task[i].project, accent_color);
            if (!lv_color_eq(lv_obj_get_style_border_color(task[i].box, 0), lv_color_hex(accent_color))) {
                lv_obj_set_style_border_color(task[i].box, lv_color_hex(accent_color), 0);
                for (int j = 0; j < 3; j++)
                    lv_obj_set_style_bg_color(task[i].tip[j], lv_color_hex(accent_color), 0);
            }
        }
        update_label(nameplate[i], name);
        tint(nameplate[i], ink);
        tint(arrow[i], ink);
        const lv_font_t *face = strlen(name) > 7 ? &font_16 : &font_20;
        if (lv_obj_get_style_text_font(nameplate[i], 0) != face) {
            lv_obj_set_style_text_font(nameplate[i], face, 0);
            lv_obj_set_y(nameplate[i], face == &font_20 ? 363 : 365);
        }
        bool low = data->h5 >= 85 || data->wk >= 85;
        if (data->off)
            off |= SEAT(i);
        else if (data->mood == MOOD_WAITING || op == OP_FAILED)
            blocked = true;
        else if (data->mood == MOOD_IDLE || data->mood == MOOD_WORKING)
            seats |= SEAT(i);
        changed |= a->mood != data->mood || a->low != low;
        a->mood = data->mood;
        a->low = low;
        visible(arrow[i], s->browse && !data->off);
        changed |= readings(i, data);
        const char *state = data->off ? "Away" : !strcmp(data->status, "No recent chats") ? "Inactive" : data->status;
        static const char *const jobs[] = {"", "Reading", "Writing", "Testing", "Searching", "Your turn", "Failed"};
        if (!data->off && op && !strstr(data->status, " working")) state = jobs[op];
        const lv_font_t *font = strlen(state) > 10 ? &font_16 : &font_20;
        if (lv_obj_get_style_text_font(status[i], 0) != font) {
            lv_obj_set_style_text_font(status[i], font, 0);
            lv_obj_set_y(status[i], font == &font_20 ? 363 : 365);
        }
        update_label(status[i], state);
        unsigned color = data->off                  ? 0x978b9b
                         : a->mood == MOOD_WAITING  ? 0xffce57
                         : a->mood == MOOD_FINISHED ? 0x7affa5
                                                    : 0xfff1db;
        tint(status[i], op == OP_FAILED ? 0xff927b : color);
    }
    paused = blocked;
    bool was_ready = ready(), had_regular = regulars != 0;
    bool roster_changed = eligible != seats;
    eligible = blocked ? 0 : seats;
    regulars = eligible & ~models & ~borrowed;
    guest_seats(s, eligible);
    life_signals(s, regulars, finished, cups, blocked);
    if (!blocked && !handoff && roster_changed &&
        (life.panel == GUESTS || (life.panel == GUEST_BONDS && life.other_page))) {
        // Don't let a disappearing temporary label redirect a pending tap.
        pressed_panel = HIDDEN;
        album_open(GUESTS);
    }
    if ((life.panel && (blocked || handoff)) || (playing() && (handoff || !life_valid()))) {
        album_open(HIDDEN);
        life_cancel();
        changed = true;
    }
    if (blocked || handoff) {
        if (window_press || petting || clock_pressed) hold_handled = true;
        window_press = petting = false;
    }
    if (handoff) {
        memset(visit.last, 0, sizeof visit.last);
        visit.last_plane = -1;
    }
    if (off != absent || light != lighting || handoff || borrowed != guests) {
        guests = borrowed;
        absent = off;
        lighting = light;
        changed = repaint = true;
    }
    int allowed = prank.kind >= KEYBOARD_CAT || prank.rider ? regulars : eligible;
    if (handoff || (gallery.page && blocked) || (prank.kind && !can_play(prank, allowed, lighting == 2)) ||
        (!prank.kind && !gallery.page && !life.panel && !playing() && !was_ready &&
         (ready() || (!had_regular && regulars)))) {
        rest();
        changed = true;
    }
    controls();
    if (changed) render();
}
void office_open(const state_t *s) {
    if (!scene || active) return;
    active = true;
    // Let the user read the live bubbles before starting an overdue routine.
    if ((int32_t)(life.due - lv_tick_get()) < 6500) life.due = lv_tick_get() + 6500;
    // Let covered controls keep receiving readings without triggering
    // frame copies under the office on every message from the bridge.
    visible(dashboard_body, false);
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
    // Short-click and long-press are exclusive. Releasing a summoned
    // visitor must not also trigger the Boss button in the same spot.
    if (tap == tap_play) {
        lv_obj_add_event_cb(obj, tap, LV_EVENT_PRESSED, NULL);
        lv_obj_add_event_cb(obj, tap, LV_EVENT_SHORT_CLICKED, NULL);
        lv_obj_add_event_cb(obj, tap, LV_EVENT_LONG_PRESSED, NULL);
    } else lv_obj_add_event_cb(obj, tap, LV_EVENT_CLICKED, NULL);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x392b43), 0);
    lv_obj_set_style_bg_opa(obj, 255, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x574866), LV_STATE_PRESSED);
    label(obj, 80, 8, 154, &font_20, color, name);
    return obj;
}
static lv_obj_t *key(int x, int w, const char *name, unsigned color, lv_event_cb_t tap) {
    lv_obj_t *b = action(x, name, color, tap);
    lv_obj_set_width(b, w);
    lv_obj_t *title = lv_obj_get_child(b, 0);
    lv_obj_set_width(title, w - 4);
    lv_obj_set_x(title, 2);
    return b;
}
static void tap_awards(lv_event_t *e) { (void)e; ui_awards(); }
static void tap_inbox(lv_event_t *e) { (void)e; ui_inbox(); }
static void tap_notice(lv_event_t *e) {
    bool git = lv_event_get_target(e) == server;
    int destination = git ? BUILD_PAGE : pending ? ATTENTION_PAGE : DAILY_PAGE;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        clicked_build = build_key;
        clicked_page = destination;
    } else if (active && plus && !prank.kind && !gallery.page && !playing() && !life.panel &&
               clicked_page == destination) {
        if (git && clicked_build != build_key) return;
        if (git && build_status == GH_FAIL && build_key > 0)
            ui_open_build(build_key);
        else
            ui_show(destination);
    }
}
static lv_obj_t *notice(int x, const char *name) {
    lv_obj_t *obj = lv_obj_create(scene);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, 14);
    lv_obj_set_size(obj, 158, 68);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(obj, tap_notice, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(obj, tap_notice, LV_EVENT_CLICKED, NULL);
    label(obj, 104, 10, 96, &font_20, 0xfff1db, name);
    label(obj, 104, 37, 96, &font_16, 0xffd778, "");
    visible(obj, false);
    return obj;
}
static void tap_task(lv_event_t *e) {
    int i = (intptr_t)lv_event_get_user_data(e);
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        pressed_task = task[i].key;
        pressed_route = routes[i];
    } else if (active && !prank.kind && !gallery.page && !lv_obj_has_flag(task[i].box, LV_OBJ_FLAG_HIDDEN) &&
               pressed_task == task[i].key && pressed_route == routes[i])
        ui_open_task(pressed_task);
}
static void build_task(int i, int cx) {
    lv_obj_t *b = task[i].box = lv_obj_create(scene);
    lv_obj_remove_style_all(b);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(b, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
    lv_obj_set_ext_draw_size(b, 14);
    lv_obj_set_pos(b, cx - 118, 96);
    lv_obj_set_size(b, 236, 62);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x211a34), 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x493c59), LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(b, 255, 0);
    lv_obj_set_style_border_width(b, 2, 0);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_add_event_cb(b, tap_task, LV_EVENT_PRESSED, (void *)(intptr_t)i);
    lv_obj_add_event_cb(b, tap_task, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    task[i].project = label(b, 88, 3, 156, &font_20, accent[i], "");
    task[i].title = label(b, 107, 31, 194, &font_16, 0xfff1db, "");
    task[i].elapsed = label(b, 195, 5, 54, &font_16, 0xfff1db, "");
    lv_obj_set_style_text_align(task[i].project, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_text_align(task[i].title, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_text_align(task[i].elapsed, LV_TEXT_ALIGN_RIGHT, 0);
    label(b, 216, 28, 16, &font_20, 0xfff1db, ">");
    for (int j = 0; j < 3; j++) {
        lv_obj_t *line = task[i].tip[j] = lv_obj_create(b);
        lv_obj_remove_style_all(line);
        lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_pos(line, 105 + j * 4, 60 + j * 4);
        lv_obj_set_size(line, 22 - j * 8, 4);
        lv_obj_set_style_bg_opa(line, 255, 0);
    }
    visible(b, false);
}
bool office_init(lv_obj_t *screen, lv_obj_t *dashboard) {
    size_t size = ROOM_W * ROOM_H * 5 * sizeof(uint16_t) + stage_bytes();
#ifdef ESP_PLATFORM
    uint16_t *base = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    book.random = esp_random();
#else
    uint16_t *base = malloc(size);
    book.random = 0x4f464643;
#endif
    if (!base) return false;
    life_init(book.random ^ 0x4c494645u);
    visit.random = book.random ^ 0xc01dcafeu;
    uint16_t *pixels = base + ROOM_W * ROOM_H;
    room_pixels = pixels;
    dashboard_body = dashboard;
    scene = lv_obj_create(screen);
    lv_obj_remove_style_all(scene);
    lv_obj_set_size(scene, 800, 480);
    lv_obj_remove_flag(scene, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(scene, press_room, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(scene, hold_room, LV_EVENT_LONG_PRESSED, NULL);
    lv_obj_add_event_cb(scene, tap_room, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(scene, drag_room, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(scene, drag_room, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(scene, drag_room, LV_EVENT_PRESS_LOST, NULL);
    visible(scene, false);
    lv_obj_t *canvas = lv_canvas_create(scene);
    lv_canvas_set_buffer(canvas, pixels, 800, 480, LV_COLOR_FORMAT_RGB565);
    lv_obj_remove_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
    stage_init(canvas, base, pixels + 800 * 480, pixels);
    glide = lv_timer_create(halfway, 55, NULL);
    lv_timer_pause(glide);
    clock_label = label(scene, 400, 23, 134, &font_44, 0xffe7aa, "");
    server = notice(10, "GitHub");
    paper = notice(632, "Daily");
    cast_list = lv_obj_create(scene);
    lv_obj_remove_style_all(cast_list);
    lv_obj_remove_flag(cast_list, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(cast_list, 800, 178);
    cast_title = label(cast_list, 400, 6, 410, &font_20, 0xffe7aa, "");
    cast_next = label(cast_list, 62, 6, 102, &font_20, 0xffefd4, "Next >");
    cast_done = label(cast_list, 738, 6, 102, &font_20, 0xffefd4, "Done");
    cast_move = label(cast_list, 721, 43, 154, &font_16, 0xffe7aa, "");
    for (int i = 0; i < PREVIEW_COLS; i++)
        cast_names[i] = label(cast_list, 100 + i * 200, 147, 188, &font_20, 0xffffff, "");
    visible(cast_list, false);
    static const char *units[] = {"CTX", "5 HR", "WEEK"};
    for (int i = 0; i < AI_COUNT; i++) {
        actors[i] = (avatar_t){.who = i, .scale = 6, .bg = UINT32_MAX};
        int cx = DESK_X(i) * 2;
        build_task(i, cx);
        nameplate[i] = label(scene, cx - 54, 363, 94, &font_20, accent[i], names[i]);
        lv_obj_set_style_text_align(nameplate[i], LV_TEXT_ALIGN_LEFT, 0);
        status[i] = label(scene, cx + 42, 363, 112, &font_20, 0xfff1db, "");
        lv_obj_set_style_text_align(status[i], LV_TEXT_ALIGN_RIGHT, 0);
        arrow[i] = label(scene, cx + 110, 363, 18, &font_20, accent[i], ">");
        shared_unit[i] = label(scene, cx + 40, 391, 152, &font_16, 0xbeb5cd, "5 HR  +  WEEK");
        shared_name[i] = label(scene, cx + 40, 408, 152, &font_20, accent[i], "");
        for (int k = 0; k < METER_COUNT; k++) {
            int x = METER_X(i, k) * 2 + 14;
            gauges[i][k].unit = label(scene, x, 391, 48, &font_16, 0xbeb5cd, units[k]);
            gauges[i][k].value = label(scene, x, 408, 48, &font_20, 0xfff1dd, "");
        }
    }
    back = label(scene, 400, 449, 300, &font_20, 0xc6bad6, "Tap to return");
    awards = key(237, 111, "Awards", 0xfff1db, tap_awards);
    inbox = key(452, 151, "Inbox", 0xfff1db, tap_inbox);
    play = key(8, 105, "Prank", 0xffcc81, tap_play);
    toss = key(609, 183, "Toss plane", 0xffcc81, tap_plane);
    caption = label(scene, 708, 449, 180, &font_20, 0xffcc81, "");
    album = key(119, 112, "Life", 0x8bf5d5, album_control);
    replay = key(8, 105, "Replay", CREAM, album_control);
    next_scene = key(563, 120, "Next >", GOLD, album_control);
    done = key(689, 103, "Done", CREAM, album_control);
    preview_name = label(scene, 397, 449, 316, &font_20, 0xffd78b, "");
    preview_badge = label(scene, 400, 36, 144, &font_20, GOLD, "PREVIEW");
    album_init(scene);
    return true;
}
