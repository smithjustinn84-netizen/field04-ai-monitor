// Renders the real UI on the Mac to raw RGB565 files, for checking the design.
#include "../src/ui.h"
#include "../src/office.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static uint16_t fb[800 * 480];
static uint32_t ms;
static uint32_t tick(void) { return ms; }
static uint64_t updated_pixels;
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *p) { updated_pixels += (a->x2-a->x1+1)*(a->y2-a->y1+1); (void)p; lv_display_flush_ready(d); }
static char command[128];
static void tx(const char *s) { snprintf(command, sizeof command, "%s", s); }
static lv_indev_data_t touch;
static void read_touch(lv_indev_t *in, lv_indev_data_t *data) {
    (void)in;
    data->point = touch.point;
    data->state = touch.state;
}
static void run(int n) { for (int i = 0; i < n; i++) { ms += 28; lv_timer_handler(); } }
static const char *touch_command(int x, int y) {
    command[0] = 0;
    touch.point = (lv_point_t){x, y};
    touch.state = LV_INDEV_STATE_PRESSED; run(4);
    touch.state = LV_INDEV_STATE_RELEASED; run(4);
    return command;
}
static void tap(int x, int y, const char *expected) {
    touch_command(x, y);
    if (strcmp(command, expected)) fprintf(stderr, "Tap %d,%d expected %s, got %s\n", x, y, expected, command);
    assert(!strcmp(command, expected));
}
static void save(const char *f) { run(6); FILE *o = fopen(f, "wb"); fwrite(fb, 1, sizeof fb, o); fclose(o); }
// Set FIELD04_MOTION=1 to capture the actual dashboard at the animation cadence.
// Encode motion.rgb565 as 800x480 rgb565le at 1000/112 frames per second.
static void motion(state_t s) {
    FILE *out = fopen("motion.rgb565", "wb");
    assert(out);
    const char *status[] = {"Asleep", "Idle 3m", "Your turn", "Working"};
    const int moods[][3] = {
        {MOOD_WORKING, MOOD_WAITING, MOOD_ASLEEP},
        {MOOD_IDLE, MOOD_WORKING, MOOD_WAITING},
        {MOOD_WAITING, MOOD_ASLEEP, MOOD_WORKING},
        {MOOD_ASLEEP, MOOD_IDLE, MOOD_IDLE},
    };
    s.ai[0].ctx_k = 189; s.ai[0].h5 = 4;
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < AI_COUNT; i++) {
            s.ai[i].mood = moods[k][i];
            strcpy(s.ai[i].status, status[moods[k][i]]);
        }
        ui_update(&s);
        for (int j = 0; j < 24; j++) {
            run(4);
            if (fwrite(fb, sizeof fb, 1, out) != 1) abort();
        }
    }
    fclose(out);
}

#include "sketches.h"
#include "check_pranks.h"
#include "check_threads.h"
#include "check_meters.h"
#include "check_guests.h"
#include "check_duets.h"
#include "check_flybys.h"
#include "check_work.h"
#include "check_life.h"
#include "check_guest_bonds.h"
#include "check_bulletin.h"

static bool has_plane(void) {
    lv_color_t blue = lv_color_hex(0x92d6ff);
    int count = 0;
    for (int i=0;i<800*350;i++) if (fb[i]==lv_color_to_u16(blue)) count++;
    return count>60;
}
static void office_demo(state_t s) {
    lv_indev_t *in=lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, read_touch);
    if (getenv("FIELD04_BULLETIN")) { check_bulletin(s); lv_indev_delete(in); return; }
    s.ai[0].h5=25;
    for (int i=0;i<3;i++) {
        s.ai[i].mood = i==1 ? MOOD_WORKING : MOOD_IDLE;
        strcpy(s.ai[i].status,i==1 ? "Working" : "Idle 4m");
    }
    ui_update(&s);
    tap(503,20,"");
    assert(office_visible());
    if (getenv("FIELD04_LIFE")) {record_life();return;}
    if (getenv("FIELD04_GUEST_BONDS")) {
        if (!strcmp(getenv("FIELD04_GUEST_BONDS"), "test")) check_guest_bonds();
        else record_guest_bonds();
        return;
    }
    if (getenv("FIELD04_SOAK")) {soak_life();return;}
    save("office-day.raw");
    strcpy(s.time,"18:20"); ui_update(&s); save("office-dusk.raw");
    strcpy(s.time,"21:12"); ui_update(&s); save("office-night.raw");
    if (getenv("FIELD04_REEL")) { record_sketches(lv_display_get_default()); return; }
    if (getenv("FIELD04_OFFICE")) {
        FILE *out=fopen("office.rgb565","wb"); assert(out);
        updated_pixels = 0;
        for(int k=0;k<3;k++) {
            tap(705,461,""); assert(office_visible());
            for(int i=0;i<116;i++) {
                run(2);
                if (fwrite(fb,sizeof fb,1,out)!=1) abort();
            }
        }
        fclose(out);
        printf("Office pixels refreshed over three exchanges: %llu\n", (unsigned long long)updated_pixels);
        return;
    }
    // The blue underside of the paper plane is unique to its moving layer.
    // Assert plane presence using rendered pixels, not animation internals.
    s.ai[2].off=1;
    ui_update(&s);
    tap(705,461,""); run(4*16);
    assert(office_visible() && has_plane());
    save("office-pair.raw");
    s.ai[1].mood=MOOD_WAITING;
    strcpy(s.ai[1].status,"Your turn");
    ui_update(&s); save("office-question.raw");
    assert(!has_plane());
    s.ai[1].mood=MOOD_WORKING;
    strcpy(s.ai[1].status,"Working");
    ui_update(&s); run(4);
    tap(705,461,""); run(4*13);
    assert(has_plane());
    s.al_id=17; s.al_ai=1; s.al_ask=0;
    strcpy(s.al_title,"Process the new artwork");
    ui_update(&s); save("office-alert.raw");
    assert(!has_plane());
    s.al_id=0; ui_update(&s); run(4);
    tap(705,461,""); run(4*13);
    assert(has_plane());
    s.ai[0].off=1; ui_update(&s); save("office-solo.raw");
    assert(!has_plane());
    ui_link(false); run(6); assert(!office_visible());
    s.ai[0].off=s.ai[2].off=0; ui_update(&s); run(4);
    ms+=179000; run(4); assert(!office_visible());
    ms+=1100; run(4); assert(office_visible());
    ms+=44000; run(4); assert(!office_current().kind);
    ms+=77000; run(4); assert(office_current().kind);
    if (office_current().kind==BOSS) run(4*27);
    tap(40,160,""); assert(!office_visible());
    tap(503,20,""); assert(office_visible());
    s.ai[0].mood=MOOD_ASLEEP; strcpy(s.ai[0].status,"Asleep");
    s.ai[1].mood=MOOD_ASLEEP; strcpy(s.ai[1].status,"Asleep");
    s.ai[2].mood=MOOD_ASLEEP; strcpy(s.ai[2].status,"Asleep");
    ui_update(&s); save("office-sleep.raw"); run(4*160); assert(!has_plane());
    for(int i=0;i<3;i++) {
        s.ai[i].mood=MOOD_FINISHED; strcpy(s.ai[i].status,"Finished");
    }
    ui_update(&s); save("office-finished.raw");
    tap(200,240,""); assert(!office_visible());
    for (int i=0;i<3;i++) {
        s.ai[i].mood=MOOD_IDLE;
        strcpy(s.ai[i].status,"Idle");
    }
    ui_update(&s);
    tap(503,20,"");
    check_plays(s);
    // All directed pairings, including both long flights across the middle desk.
    for (int a=0;a<3;a++) for (int b=0;b<3;b++) if(a!=b) {
        office_direct((prank_t)PAIR(PLANE,a,b)); run(4*16);
        assert(has_plane() && office_throw_step()>=10);
        run(4*30); assert(!has_plane() && office_throw_step()==-1);
    }
    tap(40,160,""); assert(!office_visible());
    check_threads(s);
    check_meters(s);
    check_sky(s);
    check_guest_desks();
    check_gallery();
    check_stories();
    check_duets();
    check_auditions();
    check_visit_interruptions();
    check_duet_controls();
    check_duet_reels();
    check_work(s);
    check_duet_matrix();
    check_flight_reel();
    check_flight_matrix();
    check_flight_controls();
    check_scrapbook();
    check_life_schedule();
    check_life_work();
    check_life_touches();
    check_life_frames();
    check_guest_bonds();
    check_bulletin(s);
    lv_indev_delete(in);
}
static void check_room_coverage(void) {
    // External RAM is not zeroed. No gap in the skyline should reveal it.
    static uint16_t first[ROOM_W * ROOM_H], second[ROOM_W * ROOM_H];
    for (int light = 0; light < 3; light++) for (int off = 0; off < 8; off++) {
        memset(first, 0, sizeof first);
        memset(second, 0xa5, sizeof second);
        room_paint(first, light, off, 0, NULL);
        room_paint(second, light, off, 0, NULL);
        assert(!memcmp(first, second, sizeof first));
    }
}
int main(void) {
    check_director();
    check_visit_director();
    check_flight_director();
    check_room_coverage();
    lv_init(); lv_tick_set_cb(tick);
    lv_display_t *d = lv_display_create(800, 480);
    lv_display_set_flush_cb(d, flush);
    lv_display_set_buffers(d, fb, NULL, sizeof fb, LV_DISPLAY_RENDER_MODE_DIRECT);
    ui_init(tx); save("0-start.raw");
    state_t s = {.time = "15:49", .date = "Wednesday 30 September",
      .ai = {{MOOD_WAITING, 189, 400, 35, 61, "Your turn", "Opus 5.6", "1h 35m", "3d 17h", ""},
             {MOOD_WORKING, 29, 258, -1, 70, "Working", "GPT Codex", "", "4d 2h", ""},
             {MOOD_ASLEEP, -1, -1, 22, 10, "Asleep", "", "3h 22m", "4d 3h", "Gemini doesn't\nreport context"}},
      .ses = {{AI_CLAUDE, MOOD_WAITING, 47, 189, "Add a settings page", "Opus 5.6 - my-app", "now"},
              {AI_CODEX, MOOD_WORKING, 11, 29, "Review the build script", "Codex - website", "4m"},
              {AI_CLAUDE, MOOD_IDLE, 78, 312, "A much longer session title that will not fit in the space", "Opus 5.6 - Projects", "2h"},
              {AI_CLAUDE, MOOD_IDLE, -1, 224, "Fix the search box", "Fable 5.2 - notes-app", "14h"},
              {AI_GEMINI, MOOD_IDLE, -1, -1, "Compare color themes", "134 steps", "2h"}}, .n_ses = 5,
      .cpu = 12, .ram = 66, .dsk = 69, .bat = 100, .ac = 1, .up = 14, .dn = 2310, .ramtxt = "31.5 of 48 GB",
      .top = {{"Google Chrome", 31}, {"Claude", 18}, {"WindowServer", 9}, {"Warp", 4}}, .n_top = 4,
      .vol = 69, .mic = 64, .bri = 63, .caf = 1, .mp = 1, .mt = "Example song title", .ma = "Example Artist"};
    for (int i = 0; i < 120; i++) { ms += 1000; s.cpu = 8 + (i * 7 % 23) + (i > 60 && i < 80 ? 45 : 0); ui_update(&s); }
    s.cpu = 12; ui_update(&s); run(12); save("1-ai.raw");
    office_demo(s);
    if (getenv("FIELD04_OFFICE") || getenv("FIELD04_REEL") || getenv("FIELD04_LIFE") || getenv("FIELD04_SOAK") ||
        getenv("FIELD04_BULLETIN") || getenv("FIELD04_GUEST_BONDS")) return 0;
    ui_update(&s);
    if (getenv("FIELD04_MOTION")) { motion(s); return 0; }
    ui_show(1); save("2-sessions.raw"); ui_show(2); save("3-mac.raw"); ui_show(3); save("4-controls.raw");
    s.ai[0] = (ai_t){MOOD_WAITING, 372, 400, 96, 88, "Your turn", "Opus 5.6", "12m", "9h", ""}; s.ai[1].mood = MOOD_WORKING; strcpy(s.ai[1].status, "Working");
    s.ai[2].mood = MOOD_IDLE; strcpy(s.ai[2].status, "Idle 2h"); ui_update(&s); ui_show(0); run(20); ui_toast("Clipboard is plain text", true); save("5-alert.raw");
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
    // Exercise the real LVGL hit targets without sending anything to the host.
    lv_indev_t *in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, read_touch);
    tap(100, 444, "");
    tap(65, 115, "{\"cmd\":\"app\",\"name\":\"Claude\"}");
    tap(440, 219, "{\"cmd\":\"app\",\"name\":\"ChatGPT\"}");
    tap(300, 444, "");
    tap(480, 73, "{\"cmd\":\"open\",\"i\":0}");
    tap(720, 124, "{\"cmd\":\"open\",\"i\":1}");
    ui_show(0);
    s.ai[0] = (ai_t){MOOD_ASLEEP, -1, -1, -2, -2, "No recent chats", "", "", "", "no recent\nchats"};
    s.ai[1] = (ai_t){MOOD_IDLE, 224, -1, 59, 75, "Idle 21m", "GPT Codex", "4h 59m", "6d 23h", ""};
    ui_update(&s); save("16-partial.raw");
    s.ai[0].off = s.ai[2].off = 1;
    s.ai[1] = (ai_t){MOOD_WAITING, 1000, 1000, 0, -2, "Your turn", "GPT Codex", "4h 59m", "", ""};
    ui_update(&s); save("15-solo.raw");
    tap(143, 140, "{\"cmd\":\"app\",\"name\":\"ChatGPT\"}");
    tap(650, 298, "{\"cmd\":\"app\",\"name\":\"ChatGPT\"}");
    lv_indev_delete(in);
    // contact sheet of avatar moods, for review
    lv_obj_clean(lv_screen_active());
    for (int w = 0; w < 3; w++) for (int m = 0; m < 5; m++) {
        static avatar_t a[15]; avatar_t *v = &a[w * 5 + m];
        avatar_create(v, lv_screen_active(), w, 5, 0x0B111C);
        v->mood = m; v->low = m == 3; v->frame = 9; avatar_draw(v); lv_obj_set_pos(v->canvas, m * 160 + 10, 15 + w * 160);
    }
    lv_timer_t *t; while ((t = lv_timer_get_next(NULL)) && 0) {}
    lv_refr_now(d); FILE *o = fopen("7-avatars.raw", "wb"); fwrite(fb, 1, sizeof fb, o); fclose(o);
    ui_updating(); lv_refr_now(d); o = fopen("9-updating.raw", "wb"); fwrite(fb, 1, sizeof fb, o); fclose(o);
    return 0;
}
