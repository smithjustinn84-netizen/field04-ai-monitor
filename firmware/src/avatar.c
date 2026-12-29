// Three original pixel characters, drawn in code. 28x26 "pixels", scaled up.
//   Claude: a round clay fellow with a sunburst mane.   Codex: a little terminal robot.
//   Gemini: a floating four-point star with a tiny twin in orbit.
#include "ui.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static uint32_t px[AV_H][AV_W];
static void P(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < AV_W && y < AV_H) px[y][x] = c; }
static void R(int x, int y, int w, int h, uint32_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) P(x + i, y + j, c); }
static uint32_t mix(uint32_t a, uint32_t b, float t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    int r = (a >> 16 & 255) + ((int)(b >> 16 & 255) - (int)(a >> 16 & 255)) * t;
    int g = (a >> 8 & 255) + ((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * t;
    int l = (a & 255) + ((int)(b & 255) - (int)(a & 255)) * t;
    return (uint32_t)r << 16 | g << 8 | l;
}

static void eyes(int xl, int xr, int y, int mood, uint32_t f, uint32_t ink) {
    if (mood == MOOD_ASLEEP) { R(xl, y + 2, 3, 1, ink); R(xr, y + 2, 3, 1, ink); return; }
    if (f % 34 == 0) { R(xl, y + 1, 2, 1, ink); R(xr, y + 1, 2, 1, ink); return; }  // blink
    int dx = mood == MOOD_WORKING ? ((f / 5) % 4 == 1 ? -1 : (f / 5) % 4 == 3 ? 1 : 0) : 0;
    int dy = mood == MOOD_WORKING ? 1 : mood == MOOD_WAITING ? -1 : 0;
    R(xl + dx, y + dy, 2, 3, ink); R(xr + dx, y + dy, 2, 3, ink);
    P(xl + dx, y + dy, 0xFFFFFF); P(xr + dx, y + dy, 0xFFFFFF);
}

static void claude(int mood, uint32_t f, int oy) {
    const uint32_t hi = 0xF0A587, c = 0xD97757, sh = 0xB4573A, ink = 0x3A1A10;
    float cx = 12.5f, cy = 13.5f + oy;
    // Mane: eight clean rays. They ripple around the head while working and droop when asleep.
    static const int DX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, DY[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    for (int k = 0; k < 8; k++) {
        bool diag = DX[k] && DY[k];
        int len = mood == MOOD_ASLEEP ? 1 : mood == MOOD_WORKING ? (((f / 2) % 8) == (uint32_t)k || ((f / 2 + 4) % 8) == (uint32_t)k ? 4 : 2) : 3;
        uint32_t col = diag ? sh : c;
        for (int i = 0; i < len; i++) {
            if (diag) {
                int bx = DX[k] > 0 ? 18 + i : 6 - i, by = (DY[k] > 0 ? 19 + i : 7 - i) + oy;
                R(bx, by, 2, 2, col);
            } else if (DX[k]) R(DX[k] > 0 ? 20 + i : 5 - i, 12 + oy, 1, 4, col);
            else R(11, (DY[k] > 0 ? 21 + i : 6 - i) + oy, 4, 1, col);
        }
    }
    for (int y = 0; y < AV_H; y++) for (int x = 0; x < AV_W; x++) {
        float dx = x - cx, dy = y - cy, d = dx * dx + dy * dy;
        if (d < 7.4f * 7.4f) px[y][x] = d > 6.4f * 6.4f && dy > 0 ? sh : (dx + dy < -6.2f ? hi : c);
    }
    eyes(8, 15, 11 + oy, mood, f, ink);
    if (mood == MOOD_WAITING) R(11, 17 + oy, 3, 2, ink);
    else if (mood == MOOD_ASLEEP) R(12, 17 + oy, 2, 1, ink);
    else { P(10, 16 + oy, ink); R(11, 17 + oy, 4, 1, ink); P(15, 16 + oy, ink); }
    P(7, 15 + oy, hi); P(18, 15 + oy, hi);
}

static void codex(int mood, uint32_t f, int oy) {
    const uint32_t shell = 0xDDE7E2, sh = 0x9FB2AA, scr = 0x10241E, mint = 0x5FE0B0, dim = 0x2B6B56;
    bool on = mood != MOOD_ASLEEP;
    R(12, 1 + oy, 2, 4, sh); R(11, oy, 4, 2, on && (mood != MOOD_WORKING || f / 2 % 2) ? mint : dim);
    R(3, 5 + oy, 20, 13, shell); R(2, 6 + oy, 22, 11, shell); R(3, 17 + oy, 20, 1, sh); R(23, 7 + oy, 1, 10, sh);
    R(4, 7 + oy, 18, 9, scr);
    if (!on) { R(7, 11 + oy, 4, 1, dim); R(15, 11 + oy, 4, 1, dim); }
    else {
        int y = 9 + oy;  // face is a prompt:  > _
        P(7, y, mint); P(8, y + 1, mint); P(9, y + 2, mint); P(8, y + 3, mint); P(7, y + 4, mint);
        P(8, y, mint); P(9, y + 1, mint); P(10, y + 2, mint); P(9, y + 3, mint); P(8, y + 4, mint);
        if (mood == MOOD_WORKING) { int n = f / 2 % 4; for (int i = 0; i < n; i++) R(13 + i * 3, y + 3, 2, 2, mint); }
        else if (mood == MOOD_WAITING) R(14, y, 4, 5, mint);
        else if (f / 6 % 2) R(14, y + 3, 5, 2, mint);
    }
    R(8, 18 + oy, 10, 4, shell); R(8, 21 + oy, 10, 1, sh); R(12, 19 + oy, 2, 1, on ? mint : dim);
    int l = mood == MOOD_WORKING && f % 2, r = mood == MOOD_WORKING && !(f % 2);  // typing hands
    if (mood == MOOD_WAITING) { R(4, 18 + oy, 3, 2, sh); R(20, 14 + oy + (int)(f / 2 % 2), 3, 4, sh); }
    else { R(4, 19 + oy - l, 3, 2, sh); R(19, 19 + oy - r, 3, 2, sh); }
    R(9, 22 + oy, 3, 2, sh); R(14, 22 + oy, 3, 2, sh);
}

static void star(float cx, float cy, float rad, bool face) {
    for (int y = 0; y < AV_H; y++) for (int x = 0; x < AV_W; x++) {
        float dx = fabsf(x - cx) / rad, dy = fabsf(y - cy) / rad;
        if (powf(dx, 0.68f) + powf(dy, 0.68f) < 1.0f) {
            float t = (x - cx + y - cy) / (2 * rad) + 0.5f;
            uint32_t c = t < 0.5f ? mix(0x6FB4FF, 0x7C86FF, t * 2) : mix(0x7C86FF, 0xC58BFF, t * 2 - 1);
            if (face && x < cx - 1 && y < cy - 1 && powf(dx, 0.68f) + powf(dy, 0.68f) > 0.82f) c = 0xBFE0FF;
            px[y][x] = c;
        }
    }
    if (face) for (int y = 0; y < AV_H; y++) for (int x = 0; x < AV_W; x++) {  // rounder middle so the face fits
        float dx = x - cx, dy = y - cy;
        if (dx * dx + dy * dy < 34) px[y][x] = mix(0x74A4FF, 0xA088FF, (dx + dy) / 14 + 0.5f);
    }
}
static void gemini(int mood, uint32_t f, int oy) {
    const uint32_t ink = 0x1A1746;
    star(12.5f, 13.0f + oy, mood == MOOD_ASLEEP ? 11.0f : 13.0f, true);
    float a = f * (mood == MOOD_WORKING ? 0.34f : 0.07f);
    if (mood != MOOD_ASLEEP) {
        float tx = 12.5f + cosf(a) * 10.5f, ty = 13 + oy + sinf(a) * 9.0f;
        for (int d = -2; d <= 2; d++) { P(lroundf(tx) + d, lroundf(ty), 0xE4D2FF); P(lroundf(tx), lroundf(ty) + d, 0xE4D2FF); }
        P(lroundf(tx), lroundf(ty), 0xFFFFFF);
    }
    eyes(9, 14, 11 + oy, mood, f, ink);
    if (mood == MOOD_WAITING) R(12, 16 + oy, 2, 2, ink);
    else if (mood != MOOD_ASLEEP) { P(11, 15 + oy, ink); R(12, 16 + oy, 2, 1, ink); P(14, 15 + oy, ink); }
}

void avatar_draw(avatar_t *a) {
    uint32_t f = a->frame++;
    for (int y = 0; y < AV_H; y++) for (int x = 0; x < AV_W; x++) px[y][x] = a->bg;
    int oy = 0;
    if (a->scale > 1) {
        if (a->mood == MOOD_WAITING) { static const int hop[8] = {0, -1, -2, -1, 0, 0, 0, 0}; oy = hop[f % 8] + 1; }
        else if (a->mood == MOOD_WORKING) oy = (f / 2) % 2;
        else oy = (f / 8) % 2;
    }
    if (a->who == AI_CLAUDE) claude(a->mood, f, oy);
    else if (a->who == AI_CODEX) codex(a->mood, f, oy);
    else gemini(a->mood, f, oy);
    if (a->scale > 1) {
        if (a->mood == MOOD_WAITING) { R(25, 1, 3, 5, 0xFFD166); R(25, 7, 3, 2, 0xFFD166); }
        if (a->mood == MOOD_ASLEEP) {
            int s = f / 6 % 3;
            if (s > 0) { R(20, 4, 4, 1, 0x8A93A0); P(22, 5, 0x8A93A0); P(21, 6, 0x8A93A0); R(20, 7, 4, 1, 0x8A93A0); }
            if (s > 1) { R(23, 0, 3, 1, 0x5F6772); P(24, 1, 0x5F6772); R(23, 2, 3, 1, 0x5F6772); }
        }
        if (a->low && a->mood != MOOD_ASLEEP) { int d = f / 3 % 4; P(3, 3 + d, 0x7FD0FF); R(2, 4 + d, 3, 2, 0x7FD0FF); P(3, 6 + d, 0x7FD0FF); }
    }
    int s = a->scale, W = AV_W * s;
    for (int y = 0; y < AV_H; y++) {
        for (int x = 0; x < AV_W; x++) {
            uint32_t c = px[y][x];
            uint16_t v = (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F);
            for (int i = 0; i < s; i++) a->buf[y * s * W + x * s + i] = v;
        }
        for (int j = 1; j < s; j++) memcpy(&a->buf[(y * s + j) * W], &a->buf[y * s * W], W * 2);
    }
    lv_obj_invalidate(a->canvas);
}

void avatar_create(avatar_t *a, lv_obj_t *parent, int who, int scale, uint32_t bg) {
    a->who = who; a->scale = scale; a->bg = bg; a->mood = MOOD_ASLEEP; a->low = false; a->frame = who * 11 + 1;
    a->buf = malloc(AV_W * AV_H * scale * scale * 2 + 64);
    a->canvas = lv_canvas_create(parent);
    lv_canvas_set_buffer(a->canvas, a->buf, AV_W * scale, AV_H * scale, LV_COLOR_FORMAT_RGB565);
    avatar_draw(a);
}
