// Record the same poses and prop in-betweens the board draws, with a
// deterministic cast. The simulator never forces a gag on the device.
#include "../src/stage.h"

#define PAIR(k, a, b) {.kind = k, .from = a, .to = b, .cast = SEAT(a) | SEAT(b)}
#define TRIO(k, a, b) {.kind = k, .from = a, .to = b, .cast = 7}
static const prank_t reel[] = {
    PAIR(COFFEE, 1, 0),
    PAIR(FISHING, 2, 1),
    PAIR(LASER, 1, 0),
    PAIR(BUBBLE, 2, 1),
    PAIR(NOTE, 0, 1),
    PAIR(SNACK, 0, 2),
    PAIR(UNPLUG, 0, 1),
    PAIR(TICKLE, 2, 0),
    TRIO(WAR, 0, 1),
    TRIO(BOSS, 0, 2),
    TRIO(RAVE, 2, 1),
    TRIO(COPIER, 0, 1),
    TRIO(PLOT, 0, 1),
    PAIR(QUIT, 0, 0),
    {PLANE, 2, 0, 5, CATCH, false},
    {PLANE, 0, 1, 7, DUCK, false},
    PAIR(PLANE, 0, 1),
    PAIR(BUBBLE, 2, 0),
    {LAUNCHER, 1, 0, 7, BONK, true},
};
static void record_sketches(lv_display_t *display) {
    for (unsigned i = 0; i < sizeof reel / sizeof *reel; i++) {
        prank_t p = reel[i];
        char file[64];
        snprintf(file, sizeof file, "scene-%02u.rgb565", i + 1);
        FILE *out = fopen(file, "wb");
        assert(out);
        updated_pixels = 0;
        // One genuine score, an intervening gag, then a normal random draw.
        if (i == 16) office_seed(1);
        if (p.kind == LAUNCHER) {
            assert(office_history()->owes[1][0].cause == PLANE);
            office_play(false);
            prank_t drawn = office_current();
            assert(drawn.kind == LAUNCHER && drawn.to == 0 && drawn.from == 1 && drawn.payback);
        } else
            office_direct(p);
        for (int k = 0; k < prank_duration(p) + 4; k++) {
            lv_refr_now(display);
            if (fwrite(fb, sizeof fb, 1, out) != 1) abort();
            office_in_between();
            lv_refr_now(display);
            if (fwrite(fb, sizeof fb, 1, out) != 1) abort();
            office_tick();
        }
        fclose(out);
        printf("%s  %s  %llu pixels\n", file, cues[p.kind].caption, (unsigned long long)updated_pixels);
        assert(office_visible() && office_current().kind == QUIET);
    }
}
