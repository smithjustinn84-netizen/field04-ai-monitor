// Two views of the same accounts. A guest shares its provider's limits and awards.
#include "report.h"
#include "rewards.h"
#include "widgets.h"
#include <stdio.h>

enum { TRACK = 240, SIDE = ICON_SIZE * 2 };
typedef struct {
    lv_obj_t *value, *estimate, *reset, *used, *projected;
} gauge_t;
typedef struct {
    lv_obj_t *card, *account, *status, *pace, *shelf;
    lv_obj_t *prize[REWARD_COUNT], *caption[REWARD_COUNT];
    avatar_t av;
    gauge_t limits[2];
    int wins;
} account_t;
static account_t rows[AI_COUNT];
static lv_obj_t *title, *back, *other, *note, *empty;

static void build_gauge(lv_obj_t *p, gauge_t *g, int x, int slot, unsigned color) {
    text(p, x, 8, 120, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, slot ? "Weekly" : "5-hour");
    g->value = text(p, x + 120, 8, 120, &font_20, C_TEXT, LV_TEXT_ALIGN_RIGHT, "");
    fill(p, x, 39, TRACK, 8, C_TRACK, 4);
    g->projected = fill(p, x, 39, TRACK, 8, color, 4);
    lv_obj_set_style_bg_opa(g->projected, 85, 0);
    g->used = fill(p, x, 39, TRACK, 8, color, 4);
    g->estimate = text(p, x, 53, TRACK, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    g->reset = text(p, x, 81, TRACK, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
}
void forecast_time(char *out, size_t length, int prediction) {
    int m = -LV_CLAMP(-10080, prediction, -1);
    if (m >= 1440) snprintf(out, length, "~%dd %dh", m / 1440, m / 60 % 24);
    else if (m >= 60) snprintf(out, length, "~%dh %dm", m / 60, m % 60);
    else snprintf(out, length, "~%dm", m);
}
static void draw_gauge(gauge_t *g, int pct, int prediction, const char *reset, unsigned accent) {
    char value[28] = "", estimate[44] = "", timing[48] = "";
    unsigned color = C_DIM;
    if (pct < 0) {
        strcpy(estimate, pct == -1 ? "No cap" : "No reading");
    } else {
        snprintf(value, sizeof value, "%d%% used", pct);
        if (*reset) snprintf(timing, sizeof timing, "Resets in %s", reset);
        if (pct >= 100) { strcpy(estimate, "Limit reached"); color = C_BAD; }
        else if (!pct) strcpy(estimate, "No use yet");
        else if (prediction < 0 && prediction >= -10080) {
            char t[16];
            forecast_time(t, sizeof t, prediction);
            snprintf(estimate, sizeof estimate, "Full in %s", t);
            color = C_WAIT;
        } else if (prediction > 0 && prediction <= 100) {
            snprintf(estimate, sizeof estimate, "~%d%% at reset", prediction);
            color = prediction >= 95 ? C_WAIT : accent;
        } else strcpy(estimate, "No estimate yet");
    }
    set(g->value, value);
    set(g->estimate, estimate);
    tint(g->estimate, color);
    set(g->reset, timing);
    show(g->used, pct > 0);
    show(g->projected, pct > 0 && prediction != 0);
    lv_obj_set_width(g->used, TRACK * LV_CLAMP(0, pct, 100) / 100);
    lv_obj_set_width(g->projected, TRACK * (prediction < 0 ? 100 : LV_MIN(100, prediction)) / 100);
    lv_obj_set_style_bg_color(g->projected, H(color), 0);
}
static void build_shelf(account_t *row, int agent) {
    for (int k = 0; k < REWARD_COUNT; k++) {
        int x = 211 + 109 * k;
        lv_obj_t *icon = row->prize[k] = lv_canvas_create(row->shelf);
        uint16_t *buf = lv_malloc(SIDE * SIDE * sizeof *buf);
        lv_obj_add_event_cb(icon, lv_event_free_user_data_cb, LV_EVENT_DELETE, buf);
        lv_canvas_set_buffer(icon, buf, SIDE, SIDE, LV_COLOR_FORMAT_RGB565);
        lv_obj_set_pos(icon, x + 34, 10);
        for (int y = 0; y < SIDE; y++) for (int u = 0; u < SIDE; u++) {
            unsigned c = reward_pixel(agent, k, u / 2, y / 2);
            buf[y * SIDE + u] = lv_color_to_u16(H(c ? c : C_CARD));
        }
        text(row->shelf, x, 54, 108, &font_16, C_TEXT, LV_TEXT_ALIGN_CENTER, prizes[k]);
        row->caption[k] = text(row->shelf, x, 78, 108, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
    }
}
lv_obj_t *report_init(lv_obj_t *screen, lv_event_cb_t action) {
    lv_obj_t *p = fill(screen, 0, 0, 800, 480, C_BG, 0);
    lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);
    back = button(p, 14, 10, 158, 50, "<  Back", &font_20, action, NULL);
    title = text(p, 182, 15, 436, &font_28, C_TEXT, LV_TEXT_ALIGN_CENTER, "");
    other = button(p, 628, 10, 158, 50, "", &font_20, action, (void *)1);
    note = text(p, 14, 445, 772, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
    empty = text(p, 14, 214, 772, &font_28, C_DIM, LV_TEXT_ALIGN_CENTER, "No AI agents found");
    for (int i = 0; i < AI_COUNT; i++) {
        account_t *row = &rows[i];
        row->wins = -1;
        lv_obj_t *r = row->card = fill(p, 14, 72 + 122 * i, 772, 112, C_CARD, 12);
        avatar_create(&row->av, r, i, 3, C_CARD);
        lv_obj_set_pos(row->av.canvas, 7, 16);
        row->account = text(r, 92, 26, 115, &font_20, ACC[i], LV_TEXT_ALIGN_CENTER, NAME[i]);
        row->status = text(r, 86, 57, 126, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
        fill(r, 212, 16, 1, 80, C_TRACK, 0);
        row->pace = box(r, 0, 0, 772, 112);
        row->shelf = box(r, 0, 0, 772, 112);
        build_gauge(row->pace, &row->limits[0], 232, 0, ACC[i]);
        build_gauge(row->pace, &row->limits[1], 510, 1, ACC[i]);
        build_shelf(row, i);
    }
    show(p, false);
    return p;
}
void report_draw(const state_t *s, bool awards, bool from_office) {
    set(lv_obj_get_child(back, 0), from_office ? "<  Office" : "<  Back");
    set(lv_obj_get_child(other, 0), awards ? "Forecast  >" : "Awards  >");
    tint(lv_obj_get_child(other, 0), awards ? C_MAC : C_WAIT);
    set(title, awards ? "Office awards" : "Usage forecast");
    set(note, awards ? "Each finished turn counts once. Guests earn awards for their home desk."
                     : "Estimates use your average pace since each window began. Actual use may change.");
    int n = 0, index = 0;
    for (int i = 0; i < AI_COUNT; i++) n += !s->ai[i].off || (awards && s->wins[i]);
    show(empty, !n);
    for (int i = 0; i < AI_COUNT; i++) {
        account_t *row = &rows[i];
        const ai_t *a = &s->ai[i];
        bool visible = !a->off || (awards && s->wins[i]);
        show(row->card, visible);
        if (!visible) continue;
        lv_obj_set_y(row->card, 72 + (3 - n) * 61 + 122 * index++);
        show(row->shelf, awards);
        show(row->pace, !awards);
        int mood = awards && s->wins[i] ? MOOD_FINISHED : a->mood;
        if (row->av.mood != mood) {
            row->av.mood = mood;
            row->av.frame = 7;
            avatar_draw(&row->av);
        }
        if (!awards) {
            set(row->status, a->status);
            draw_gauge(&row->limits[0], a->h5, a->h5f, a->h5r, ACC[i]);
            draw_gauge(&row->limits[1], a->wk, a->wkf, a->wkr, ACC[i]);
            continue;
        }
        char b[32];
        snprintf(b, sizeof b, "%d turn%s", s->wins[i], s->wins[i] == 1 ? "" : "s");
        set(row->status, b);
        if (row->wins == s->wins[i]) continue;
        row->wins = s->wins[i];
        for (int k = 0; k < REWARD_COUNT; k++) {
            bool earned = row->wins >= milestones[k];
            lv_obj_set_style_opa(row->prize[k], earned ? 255 : 70, 0);
            if (earned) strcpy(b, "Earned");
            else snprintf(b, sizeof b, "%d to go", milestones[k] - row->wins);
            set(row->caption[k], b);
            tint(row->caption[k], earned ? ACC[i] : C_DIM);
        }
    }
}
