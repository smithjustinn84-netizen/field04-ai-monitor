#pragma once
#include "ui.h"
#include <string.h>
LV_FONT_DECLARE(font_16) LV_FONT_DECLARE(font_20) LV_FONT_DECLARE(font_28) LV_FONT_DECLARE(font_44)

#define C_BG 0x0B111C
#define C_LINE 0x2C394C
#define C_TRACK 0x303E51
#define C_BTN 0x202E40
#define C_TEXT 0xF2F6FF
#define C_DIM 0xACBBD0
#define C_WARN 0xF5B942
#define C_BAD 0xF2664F
#define C_MAC 0x66CAFF
#define C_CARD 0x162131
#define C_WAIT 0xFFD166
static const uint32_t ACC[AI_COUNT] = {0xFF9870, 0x5FE0B0, 0xA5ADFF};
static const char *NAME[AI_COUNT] = {"Claude", "Codex", "Gemini"};

static inline lv_color_t H(uint32_t c) { return lv_color_hex(c); }
static inline uint32_t level(int pct, uint32_t normal) { return pct >= 90 ? C_BAD : pct >= 75 ? C_WARN : normal; }

static inline lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h) {
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y); lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
static inline lv_obj_t *fill(lv_obj_t *p, int x, int y, int w, int h, uint32_t c, int r) {
    lv_obj_t *o = box(p, x, y, w, h);
    lv_obj_set_style_bg_color(o, H(c), 0); lv_obj_set_style_bg_opa(o, 255, 0); lv_obj_set_style_radius(o, r, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    return o;
}
static inline lv_obj_t *text(lv_obj_t *p, int x, int y, int w, const lv_font_t *f, uint32_t c, lv_text_align_t al, const char *s) {
    lv_obj_t *l = lv_label_create(p);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_pos(l, x, y); lv_obj_set_size(l, w, lv_font_get_line_height(f));
    lv_obj_set_style_text_font(l, f, 0); lv_obj_set_style_text_color(l, H(c), 0); lv_obj_set_style_text_align(l, al, 0);
    lv_label_set_text(l, s);
    return l;
}
static inline void set(lv_obj_t *l, const char *s) { if (strcmp(lv_label_get_text(l), s)) lv_label_set_text(l, s); }
static inline void tint(lv_obj_t *l, uint32_t c) { lv_obj_set_style_text_color(l, H(c), 0); }

static inline lv_obj_t *button(lv_obj_t *p, int x, int y, int w, int h, const char *s, const lv_font_t *f, lv_event_cb_t cb, void *u) {
    lv_obj_t *b = fill(p, x, y, w, h, C_BTN, 10);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(b, H(0x40566C), LV_STATE_PRESSED);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, f, 0); lv_obj_set_style_text_color(l, H(C_TEXT), 0);
    lv_label_set_text(l, s); lv_obj_center(l);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, u);
    return b;
}

static inline void show(lv_obj_t *o, bool on) { if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN); }
