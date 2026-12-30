// Native LVGL checks. Use synthetic readings and the real 800 x 480 framebuffer.
static uint32_t patch_hash(int x, int y, int width, int height) {
    uint32_t hash = 2166136261u;
    for (int j = y; j < y + height; j++)
        for (int i = x; i < x + width; i++) hash = (hash ^ fb[j * 800 + i]) * 16777619u;
    return hash;
}
static uint32_t icon_hash(int who, int slot) {
    return patch_hash(2 * (METER_X(who, slot) - 18), 392, 26, 36);
}
static uint32_t number_hash(int who, int slot) {
    return patch_hash(2 * METER_X(who, slot) - 10, 408, 48, 23);
}
static void readings_frame(state_t *s) {
    ui_update(s);
    lv_refr_now(NULL);
}
static void check_meters(state_t s) {
    s.browse = true;
    s.al_id = 0;
    strcpy(s.time, "21:12");
    for (int i = 0; i < AI_COUNT; i++) {
        ai_t *a = &s.ai[i];
        a->off = 0;
        a->mood = MOOD_WORKING;
        strcpy(a->status, "Working");
        a->ctx_k = a->h5 = a->wk = 0;
        a->win_k = 100;
    }
    s.cpu = 10;
    ui_update(&s);
    ui_show(0);
    lv_refr_now(NULL);
    uint32_t cpu_before = patch_hash(20, 380, 100, 35);
    ui_show(OFFICE_PAGE);
    assert(office_visible());
    lv_refr_now(NULL);
    // The dashboard keeps collecting the Mac's numbers behind the room.
    // An ordinary CPU or network change must not redraw the office.
    updated_pixels = 0;
    s.cpu = 98;
    s.dn = 3141;
    readings_frame(&s);
    assert(updated_pixels == 0);
    ui_show(0);
    lv_refr_now(NULL);
    uint32_t cpu_after = patch_hash(20, 380, 100, 35);
    assert(cpu_before != cpu_after);
    readings_frame(&s);
    assert(cpu_after == patch_hash(20, 380, 100, 35));
    ui_show(OFFICE_PAGE);
    lv_refr_now(NULL);
    uint32_t zero[AI_COUNT], empty[AI_COUNT];
    for (int i = 0; i < AI_COUNT; i++) {
        zero[i] = number_hash(i, FIVE_HOUR_SLOT);
        empty[i] = icon_hash(i, FIVE_HOUR_SLOT);
        s.ai[i].h5 = -1;
    }
    readings_frame(&s);
    uint32_t uncapped = number_hash(0, FIVE_HOUR_SLOT);
    assert(uncapped != zero[0]);
    s.ai[0].h5 = -2;
    readings_frame(&s);
    assert(number_hash(0, FIVE_HOUR_SLOT) != uncapped && number_hash(0, FIVE_HOUR_SLOT) != zero[0]);
    for (int i = 0; i < AI_COUNT; i++) assert(icon_hash(i, FIVE_HOUR_SLOT) == empty[i]);
    // Only the changed column may light up. The last cell belongs to 100%.
    for (int i = 0; i < AI_COUNT; i++) {
        ai_t *a = &s.ai[i];
        a->h5 = 1;
        readings_frame(&s);
        assert(icon_hash(i, FIVE_HOUR_SLOT) != empty[i]);
        assert(icon_hash(i, CONTEXT_SLOT) == empty[i] && icon_hash(i, WEEK_SLOT) == empty[i]);
        a->h5 = 99;
        readings_frame(&s);
        uint32_t near_full = icon_hash(i, FIVE_HOUR_SLOT);
        a->h5 = 100;
        readings_frame(&s);
        assert(icon_hash(i, FIVE_HOUR_SLOT) != near_full);
        check_pixels();
        a->h5 = 0;
        readings_frame(&s);
        assert(icon_hash(i, FIVE_HOUR_SLOT) == empty[i] && number_hash(i, FIVE_HOUR_SLOT) == zero[i]);
    }
    s.ai[0].ctx_k = 189; s.ai[0].win_k = 400;
    s.ai[0].h5 = 47;
    s.ai[1].ctx_k = 158; s.ai[1].win_k = -1;
    s.ai[2].ctx_k = -1;
    readings_frame(&s);
    assert(context_percent(s.ai) == 47);
    assert(number_hash(0, CONTEXT_SLOT) == number_hash(0, FIVE_HOUR_SLOT));
    assert(number_hash(1, CONTEXT_SLOT) != number_hash(2, CONTEXT_SLOT));
    assert(icon_hash(1, CONTEXT_SLOT) == empty[1]);
    uint32_t old = number_hash(1, CONTEXT_SLOT);
    s.ai[1].ctx_k = 20;
    readings_frame(&s);
    assert(number_hash(1, CONTEXT_SLOT) != old);
    s.ai[1].off = 1;
    readings_frame(&s);
    uint32_t drawer = patch_hash(282, 392, 236, 38);
    s.ai[1].h5 = 85;
    readings_frame(&s);
    assert(drawer == patch_hash(282, 392, 236, 38));
    s.ai[1].off = 0;
    readings_frame(&s);
    assert(drawer != patch_hash(282, 392, 236, 38));
    check_pixels();
    // Each of the nine readings opens the agent whose desk it belongs to.
    for (int i = 0; i < AI_COUNT; i++) {
        for (int slot = 0; slot < METER_COUNT; slot++) {
            int who, token;
            const char *request = touch_command(2 * METER_X(i, slot), 431);
            assert(sscanf(request, "{\"cmd\":\"threads\",\"a\":%d,\"tab\":0,\"p\":0,\"id\":%d}", &who, &token) == 2);
            assert(who == i && token > 0);
            assert(!office_visible());
            tap(100, 442, "{\"cmd\":\"threads\",\"a\":-1}");
            assert(office_visible());
        }
    }
    puts("Meters: none, unknown, zero, full, live values, drawers, restoration and taps OK.");
    ui_show(0);
}

// Capture at the actual 110 ms office cadence, with one half-beat per
// rendered frame as in the other simulator recordings. Optional raw export.
static void sky_write(FILE *out) {
    if (!out || fwrite(fb, sizeof fb, 1, out) != 1) abort();
}
static void sky_frame(const char *file) {
    FILE *out = fopen(file, "wb");
    sky_write(out);
    if (fclose(out)) abort();
}
static bool sky_clip(int light, int t) {
    if (light == 0) return (t >= 40 && t < 85) || (t >= 484 && t < 534);
    if (light == 1) return t >= 134 && t < 191;
    return (t >= 34 && t < 122) || (t >= 250 && t < 286);
}
static void check_sky(state_t s) {
    static const char *times[] = {"15:49", "18:20", "21:12"};
    static const char *files[] = {"meters-day.raw", "meters-dusk.raw", "meters-night.raw"};
    s.browse = true;
    s.al_id = 0;
    for (int i = 0; i < AI_COUNT; i++) {
        ai_t *a = &s.ai[i];
        a->off = 0;
        a->mood = i == 2 ? MOOD_IDLE : MOOD_WORKING;
        strcpy(a->status, i == 1 ? "2 working" : i == 2 ? "Idle 4m" : "Working");
        a->win_k = 100;
        a->ctx_k = (int[]){47, 32, 18}[i];
        a->h5 = (int[]){25, 78, 46}[i];
        a->wk = (int[]){61, 42, 91}[i];
    }
    ui_update(&s);
    ui_show(OFFICE_PAGE);
    FILE *video = NULL;
    if (getenv("FIELD04_SKY") && !(video = fopen("city.rgb565", "wb"))) abort();
    for (int light = 0; light < 3; light++) {
        strcpy(s.time, times[light]);
        ui_update(&s);
        office_sky_time(0);
        lv_refr_now(NULL);
        uint32_t clock = patch_hash(330, 22, 140, 56);
        uint32_t post = patch_hash(260, 58, 14, 104);
        uint32_t first = patch_hash(20, 52, 750, 112);
        uint32_t value = number_hash(1, FIVE_HOUR_SLOT);
        uint64_t total = 0;
        for (int t = 0; t < 1000; t++) {
            updated_pixels = 0;
            lv_refr_now(NULL);
            total += updated_pixels;
            if (t == (light == 2 ? 64 : light == 1 ? 134 : 62)) sky_frame(files[light]);
            if (light == 0 && t == 499) sky_frame("meters-balloon.raw");
            if (light == 2 && t == 268) sky_frame("meters-star.raw");
            if (video && sky_clip(light, t)) {
                sky_write(video);
                sky_write(video);
            }
            if (t == 30) assert(first != patch_hash(20, 52, 750, 112));
            if (t % 61 == 0) {
                assert(clock == patch_hash(330, 22, 140, 56));
                assert(post == patch_hash(260, 58, 14, 104));
                assert(value == number_hash(1, FIVE_HOUR_SLOT));
                check_pixels(); // A full repaint must match the incremental result.
            }
            assert(office_visible() && !office_current().kind);
            office_tick();
        }
        printf("Sky %s: %llu panel pixels per frame on average\n", times[light], (unsigned long long)(total / 1000));
        assert(total / 1000 < 800 * 480 / 2);
    }
    // Reading an alert or watching the paper fly should stop the background,
    // without changing a meter or hiding its owner.
    office_sky_time(65); // Visible saucer directly below the clock.
    s.ai[0].mood = MOOD_WAITING;
    strcpy(s.ai[0].status, "Your turn");
    readings_frame(&s);
    uint32_t still = patch_hash(335, 90, 132, 72);
    for (int i = 0; i < 20; i++) office_tick();
    lv_refr_now(NULL);
    assert(still == patch_hash(335, 90, 132, 72));
    s.ai[0].mood = MOOD_WORKING;
    strcpy(s.ai[0].status, "Working");
    s.al_id = 77;
    readings_frame(&s);
    uint32_t alert = patch_hash(335, 90, 132, 72);
    for (int i = 0; i < 20; i++) office_tick();
    lv_refr_now(NULL);
    assert(alert == patch_hash(335, 90, 132, 72));
    s.al_id = 0;
    readings_frame(&s);
    assert(still == patch_hash(335, 90, 132, 72));
    for (int i = 0; i < 20; i++) office_tick();
    lv_refr_now(NULL);
    assert(still != patch_hash(335, 90, 132, 72));
    office_sky_time(285);
    office_direct((prank_t)PAIR(PLANE, 0, 1));
    for (int i = 0; i < 46; i++) {
        if (i == 17) {
            s.ai[1].h5 = 100;
            readings_frame(&s);
            assert(office_current().kind == PLANE);
            check_pixels();
            sky_frame("meters-airmail.raw");
        }
        if (video) {
            lv_refr_now(NULL);
            sky_write(video);
            office_in_between();
            lv_refr_now(NULL);
            sky_write(video);
        }
        office_tick();
    }
    if (video && fclose(video)) abort();
    lv_refr_now(NULL);
    check_pixels();
    ui_show(0);
    puts("Sky: layers, pauses, light changes, live meter updates during flight and restoration OK.");
}
