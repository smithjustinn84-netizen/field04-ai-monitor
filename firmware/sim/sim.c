// Renders the real UI on the Mac to raw RGB565 files, for checking the design.
#include "../src/ui.h"
#include <stdio.h>
#include <string.h>
static uint16_t fb[800 * 480];
static uint32_t ms;
static uint32_t tick(void) { return ms; }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *p) { (void)a; (void)p; lv_display_flush_ready(d); }
static void tx(const char *s) { printf("tx %s\n", s); }
static void run(int n) { for (int i = 0; i < n; i++) { ms += 28; lv_timer_handler(); } }
static void save(const char *f) { run(6); FILE *o = fopen(f, "wb"); fwrite(fb, 1, sizeof fb, o); fclose(o); }
int main(void) {
    lv_init(); lv_tick_set_cb(tick);
    lv_display_t *d = lv_display_create(800, 480);
    lv_display_set_flush_cb(d, flush);
    lv_display_set_buffers(d, fb, NULL, sizeof fb, LV_DISPLAY_RENDER_MODE_DIRECT);
    ui_init(tx); save("0-start.raw");
    state_t s = {.time = "15:49", .date = "Wednesday 30 September",
      .ai = {{MOOD_WORKING, 400, 400, 100, 61, "2 working", "Opus 5.6", "1h 35m", "3d 17h", ""},
             {MOOD_WAITING, 29, 258, -1, 70, "Your turn", "GPT Codex", "", "4d 2h", ""},
             {MOOD_ASLEEP, -1, -1, 22, 10, "Idle 2h", "", "3h 22m", "4d 3h", "Gemini doesn't\nreport context"}},
      .ses = {{AI_CLAUDE, MOOD_WORKING, 47, 189, "Add a settings page", "Opus 5.6 - my-app", "now"},
              {AI_CODEX, MOOD_WAITING, 11, 29, "Review the build script", "Codex - website", "4m"},
              {AI_CLAUDE, MOOD_IDLE, 78, 312, "A much longer session title that will not fit in the space", "Opus 5.6 - Projects", "2h"},
              {AI_CLAUDE, MOOD_IDLE, -1, 224, "Fix the search box", "Fable 5.2 - notes-app", "14h"},
              {AI_GEMINI, MOOD_IDLE, -1, -1, "Compare color themes", "134 steps", "2h"}}, .n_ses = 5,
      .cpu = 12, .ram = 66, .dsk = 69, .bat = 100, .ac = 1, .up = 14, .dn = 2310, .ramtxt = "31.5 of 48 GB",
      .top = {{"Google Chrome", 31}, {"Claude", 18}, {"WindowServer", 9}, {"Warp", 4}}, .n_top = 4,
      .vol = 69, .mic = 64, .bri = 63, .caf = 1, .mp = 1, .mt = "Example song title", .ma = "Example Artist"};
    for (int i = 0; i < 120; i++) { ms += 1000; s.cpu = 8 + (i * 7 % 23) + (i > 60 && i < 80 ? 45 : 0); ui_update(&s); }
    s.cpu = 12; ui_update(&s); run(12); save("1-ai.raw");
    ui_show(1); save("2-sessions.raw"); ui_show(2); save("3-mac.raw"); ui_show(3); save("4-controls.raw");
    s.ai[0] = (ai_t){MOOD_WAITING, 372, 400, 96, 88, "Your turn", "Opus 5.6", "12m", "9h", ""}; s.ai[1].mood = MOOD_WORKING; strcpy(s.ai[1].status, "Working");
    s.ai[2].mood = MOOD_IDLE; ui_update(&s); ui_show(0); run(20); ui_toast("Clipboard is plain text", true); save("5-alert.raw");
    ui_link(false); save("6-offline.raw");
    // every mix of agents missing from the Mac, then all of them back
    run(100);  // lets the message go away
    for (int off = 1; off <= 8; off++) {
        char f[32]; snprintf(f, sizeof f, "8-missing-%d%d%d.raw", off & 1, off >> 1 & 1, off >> 2 & 1);
        for (int i = 0; i < 3; i++) s.ai[i].off = off >> i & 1;
        ui_update(&s); save(f);
    }
    for (int i = 0; i < 3; i++) s.ai[i].off = 0;
    s.al_id = 1; s.al_ai = 0; s.al_ask = 1; strcpy(s.al_title, "Add a settings page"); ui_update(&s); run(6); save("10-alert-ask.raw");
    s.al_id = 2; s.al_ai = 1; s.al_ask = 0; strcpy(s.al_title, "Fix the search box on the settings page, then tidy the menus"); ui_update(&s); ui_show(1); run(6); save("11-alert-done.raw");
    ui_show(0); ui_dim(40); save("13-night.raw"); ui_dim(100);
    s.al_id = 0; ui_update(&s); save("12-alert-over.raw");
    s.pc = 1; ui_update(&s); ui_show(3); save("14-pc.raw"); s.pc = 0; ui_update(&s);
    // contact sheet of avatar moods, for review
    lv_obj_clean(lv_screen_active());
    for (int w = 0; w < 3; w++) for (int m = 0; m < 4; m++) for (int k = 0; k < 2; k++) {
        static avatar_t a[24]; avatar_t *v = &a[w * 8 + m * 2 + k];
        avatar_create(v, lv_screen_active(), w, 4 - k, 0x121417);
        v->mood = m; v->low = k && m == 3; v->frame = 9 + k * 5; avatar_draw(v); lv_obj_set_pos(v->canvas, m * 200 + k * 114, 20 + w * 150);
    }
    lv_timer_t *t; while ((t = lv_timer_get_next(NULL)) && 0) {}
    lv_refr_now(d); FILE *o = fopen("7-avatars.raw", "wb"); fwrite(fb, 1, sizeof fb, o); fclose(o);
    ui_updating(); lv_refr_now(d); o = fopen("9-updating.raw", "wb"); fwrite(fb, 1, sizeof fb, o); fclose(o);
    return 0;
}
