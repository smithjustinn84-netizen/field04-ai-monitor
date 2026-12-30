// Exercise actual LVGL touches and compare incremental drawing with a fresh
// repaint. All names, project data and numbers used for the reel are fixtures.
static state_t guest_sample(void) {
    state_t s = {.browse = true, .time = "17:34"};
    for (int i = 0; i < AI_COUNT; i++) {
        ai_t *a = &s.ai[i];
        a->mood = MOOD_WORKING;
        strcpy(a->status, "Working");
        a->win_k = 100;
        a->ctx_k = (int[]){47, 32, 18}[i];
        a->h5 = (int[]){25, 78, 46}[i];
        a->wk = (int[]){61, 42, 91}[i];
    }
    return s;
}
static void sample_split(state_t *s, int owner, int desk, const char *lead, const char *guest) {
    s->ai[desk].mood = MOOD_ASLEEP;
    strcpy(s->ai[desk].status, "Asleep");
    strcpy(s->ai[owner].status, "3 working");
    s->seats[owner] = (office_seat_t){owner, 100 + owner, MOOD_WORKING, s->ai[owner].ctx_k, 100, "", "Working"};
    s->seats[desk] = (office_seat_t){owner, 500 + desk, MOOD_WORKING, 38, 100, "", "2 working"};
    snprintf(s->seats[owner].name, sizeof s->seats[owner].name, "%s", lead);
    snprintf(s->seats[desk].name, sizeof s->seats[desk].name, "%s", guest);
}
static void record_beats(FILE *film, int n) {
    for (int j = 0; j < n; j++) {
        lv_refr_now(NULL);
        if (film) {
            sky_write(film);
            sky_write(film);
        }
        office_tick();
    }
}
static int check_route(const char *message, int agent, int tab, int route) {
    int a = -1, b = -1, token = -1, r = 0;
    assert(sscanf(message, "{\"cmd\":\"threads\",\"a\":%d,\"tab\":%d,\"p\":0,\"id\":%d,\"r\":%d", &a, &b, &token,
                  &r) == (route ? 4 : 3));
    assert(a == agent && b == tab && token > 0 && r == route);
    assert(!office_visible());
    return token;
}
static void check_guest_desks(void) {
    FILE *film = NULL;
    if (getenv("FIELD04_GUESTS") && !(film = fopen("guest-desks.rgb565", "wb"))) abort();
    state_t s = guest_sample();
    sample_split(&s, 0, 2, "Opus", "Sonnet");
    s.ai[2].off = 1;
    ui_update(&s);
    ui_show(OFFICE_PAGE);
    office_sky_time(126);
    record_beats(film, 18);
    check_pixels();
    sky_frame("guest-sonnet.raw");
    uint32_t shared = patch_hash(631, 391, 152, 41);
    uint32_t context = number_hash(2, CONTEXT_SLOT);
    uint32_t owner = number_hash(0, WEEK_SLOT);
    s.ai[0].wk = 94;
    s.seats[2].ctx_k = 65;
    readings_frame(&s);
    assert(shared == patch_hash(631, 391, 152, 41));
    assert(context != number_hash(2, CONTEXT_SLOT));
    assert(owner != number_hash(0, WEEK_SLOT));
    int token = check_route(touch_command(659, 227), 0, 0, 502);
    s.view = (thread_page_t){
        .agent = 0,
        .active = 2,
        .recent = 1,
        .projects = 2,
        .count = 2,
        .token = token,
        .rows = {{MOOD_WORKING, "Pocket Garden", "Write the garden journal", "Sonnet 5.6 · Claude Code", "2m", 1},
                 {MOOD_WORKING, "Lantern Run", "Time the firefly sequence", "Sonnet 5.6 · Claude Code", "1m", 2}}};
    readings_frame(&s);
    sky_frame("guest-threads.raw");
    for (int j = 0; j < 30 && film; j++) {
        run(2);
        sky_write(film);
    }
    check_route(touch_command(690, 46), 0, 1, 502);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    check_route(touch_command(128, 386), 0, 0, 100);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    check_route(touch_command(707, 411), 0, 0, 502); // Shared quota area.
    state_t full = guest_sample();
    strcpy(full.ai[0].status, "3 working");
    command[0] = 0;
    readings_frame(&full);
    assert(office_visible() && !strcmp(command, "{\"cmd\":\"threads\",\"a\":-1}"));
    assert(shared != patch_hash(631, 391, 152, 41));
    check_pixels();
    record_beats(film, 15);
    sky_frame("guest-return.raw");
    check_route(touch_command(661, 263), 2, 0, 0);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    check_route(touch_command(135, 264), 0, 0, 0);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    // A handoff during a press must not select a different desk's work.
    readings_frame(&s);
    command[0] = 0;
    touch.point = (lv_point_t){661, 260};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(4);
    readings_frame(&full);
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(office_visible() && !command[0]);
    // Every borrower/destination pairing and both empty and sleeping desks.
    for (int a = 0; a < AI_COUNT; a++)
        for (int d = 0; d < AI_COUNT; d++)
            if (d != a) {
                state_t pair = guest_sample();
                sample_split(&pair, a, d, "Kite 9", "Hydrogen");
                pair.ai[d].off = a > d;
                readings_frame(&pair);
                check_pixels();
                check_route(touch_command(2 * DESK_X(d), 247), a, 0, 500 + d);
                tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
                assert(office_visible());
                readings_frame(&full);
                check_pixels();
            }
    s = guest_sample();
    strcpy(s.time, "21:42");
    sample_split(&s, 2, 0, "Carbon", "Neon");
    readings_frame(&s);
    record_beats(film, 21);
    sky_frame("guest-neon.raw");
    s = guest_sample();
    strcpy(s.time, "13:20");
    sample_split(&s, 1, 2, "Astra", "Sol");
    s.seats[0] = (office_seat_t){1, 500, MOOD_WORKING, 15, 100, "Luna", "Working"};
    s.ai[0].mood = MOOD_ASLEEP;
    strcpy(s.ai[0].status, "Asleep");
    strcpy(s.ai[1].status, "4 working");
    readings_frame(&s);
    record_beats(film, 24);
    sky_frame("guest-three.raw");
    check_pixels();
    assert(avatar_role("Luna") == VISITOR && avatar_role("Kite 9") == VISITOR && avatar_role("") == REGULAR);
    const mischief_t before = *office_history();
    for (int n = 0; n < 10; n++) {
        office_play(n == 0);
        prank_t p = office_current();
        assert(p.kind == PLANE || p.kind == PLOT || p.kind == BOSS || p.kind == WAR || is_signature(p.kind));
        for (int j = 0; j < prank_duration(p); j++) {
            if (j % 11 == 0) check_pixels();
            if (!n && film) {
                lv_refr_now(NULL);
                sky_write(film);
            }
            office_in_between();
            if (!n && film) {
                lv_refr_now(NULL);
                sky_write(film);
            }
            office_tick();
        }
        assert(!office_current().kind);
    }
    assert(!memcmp(before.owes, office_history()->owes, sizeof before.owes));
    assert(!memcmp(before.last, office_history()->last, sizeof before.last));
    office_play(true);
    record_beats(NULL, 15);
    s.seats[2].mood = s.ai[1].mood = MOOD_WAITING;
    strcpy(s.seats[2].status, "Your turn");
    strcpy(s.ai[1].status, "Your turn");
    readings_frame(&s);
    assert(!office_current().kind);
    office_story();
    office_guests();
    assert(!office_action()[0]);
    sky_frame("guest-question.raw");
    check_pixels();
    readings_frame(&full);
    if (film) fclose(film);
    puts("Guest seats: shared limits, filtered taps, owner return, stale press, questions and clean handoffs OK.");
}

static void check_gallery(void) {
    FILE *film = NULL;
    if (getenv("FIELD04_GUESTS") && !(film = fopen("guest-preview.rgb565", "wb"))) abort();
    state_t s = guest_sample();
    readings_frame(&s);
    uint32_t plaques = patch_hash(0, 360, 800, 32);
    touch.point = (lv_point_t){388, 44};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(28);
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(!strcmp(office_action(), "Guest preview 1"));
    for (int page = 0; page < 2; page++) {
        check_pixels();
        uint32_t old[4];
        for (int i = 0; i < 4; i++) old[i] = patch_hash(40 + 200 * i, 41, 120, 106);
        // A single endpoint can coincide with the original pose after a
        // blink or a bounce. Look for movement over the whole interval.
        unsigned moving = 0;
        for (int tick = 0; tick < 13; tick++) {
            record_beats(film, 1);
            for (int i = 0; i < 4; i++)
                if (old[i] != patch_hash(40 + 200 * i, 41, 120, 106)) moving |= 1u << i;
        }
        sky_frame(page ? "cast-two.raw" : "cast-one.raw");
        assert(moving == 15);
        assert(plaques == patch_hash(0, 360, 800, 32));
        record_beats(film, 12);
        if (!page) tap(60, 25, "");
    }
    assert(!strcmp(office_action(), "Guest preview 2"));
    tap(740, 24, "");
    assert(!office_action()[0] && office_visible());
    check_pixels();
    office_guests();
    s.al_id = 191;
    s.al_ask = 1;
    readings_frame(&s);
    assert(!office_action()[0]);
    s.al_id = 0;
    readings_frame(&s);
    office_guests();
    ms += 20100;
    run(4);
    assert(!office_action()[0] && office_visible());
    if (film) fclose(film);
    puts("Guest preview: hold, change page, eight moving portraits, close, alert and timeout OK.");
}

static void check_stories(void) {
    state_t s = guest_sample();
    FILE *film = NULL;
    if (getenv("FIELD04_GUESTS") && !(film = fopen("office-stories.rgb565", "wb"))) abort();
    // Clock taps cycle in a predictable order, independently of automatic visits.
    const char *hours[] = {"13:20", "18:32", "22:48"};
    const char *shots[] = {"keyboard-cat.raw", "coffee-truce.raw", "signal-home.raw"};
    for (int part = 0; part < 3; part++) {
        strcpy(s.time, hours[part]);
        for (int i = 0; i < AI_COUNT; i++) {
            ai_t *a = &s.ai[i];
            a->mood = part == 2 && !i ? MOOD_ASLEEP : part + i == 1 ? MOOD_WORKING : MOOD_IDLE;
            strcpy(a->status, a->mood == MOOD_ASLEEP ? "Asleep" : a->mood == MOOD_WORKING ? "Working" : "Idle 4m");
        }
        readings_frame(&s);
        office_sky_time(part == 1 ? 110 : 18);
        uint32_t labels = patch_hash(0, 360, 800, 32);
        mischief_t before = *office_history();
        tap(400, 46, "");
        prank_t p = office_current();
        assert(p.kind == KEYBOARD_CAT + part);
        for (int k = office_beat(); k < prank_duration(p); k++) {
            assert(office_beat() == k && office_visible());
            lv_refr_now(NULL);
            if (k % 5 == 0 || k == prank_duration(p) - 1) check_pixels();
            assert(labels == patch_hash(0, 360, 800, 32));
            if (k == (int[]){44, 39, 51}[part]) sky_frame(shots[part]);
            if (!part && k == 28) sky_frame("cat-paws.raw");
            if (part == 1 && k == 22) sky_frame("coffee-rover.raw");
            if (film) {
                sky_write(film);
                sky_write(film);
            }
            office_tick();
        }
        assert(!office_action()[0]);
        check_pixels();
        assert(!memcmp(before.owes, office_history()->owes, sizeof before.owes));
        assert(!memcmp(before.last, office_history()->last, sizeof before.last));
        record_beats(film, 6);
    }
    if (film) fclose(film);
    // Exhaustive actor eligibility, including solo shows and no pilot by day.
    for (int mask = 0; mask < 8; mask++)
        for (int night = 0; night <= 1; night++) {
            int seen = 0;
            for (int after = KEYBOARD_CAT; after < SCENE_COUNT; after++) {
                prank_t p = next_story(mask, night, (gag_t)after);
                if (!p.kind) continue;
                assert(can_play(p, mask, night));
                assert(!(p.cast & ~mask));
                seen |= 1 << (p.kind - KEYBOARD_CAT);
            }
            assert(seen == ((mask & 2 ? 1 : 0) | ((mask & 3) == 3 ? 2 : 0) | (night && (mask & 4) ? 4 : 0)));
        }
    s = guest_sample();
    strcpy(s.time, "22:42");
    for (int i = KEYBOARD_CAT; i < SCENE_COUNT; i++) {
        for (int stop = 0; stop < 4; stop++) {
            readings_frame(&s);
            office_direct((prank_t){.kind = (gag_t)i, .cast = 7});
            record_beats(NULL, 39);
            assert(office_current().kind == i);
            state_t change = s;
            if (stop == 0) change.ai[1].off = 1;
            if (stop == 1) change.ai[2].mood = MOOD_WAITING;
            if (stop == 2) change.al_id = 550;
            if (stop == 3) sample_split(&change, 0, 2, "Fable", "Opus");
            readings_frame(&change);
            assert(!office_action()[0] && office_visible());
            check_pixels();
        }
    }
    // No skipped clock controls, and no replacing a sleeping supporting actor.
    readings_frame(&s);
    tap(400, 42, "");
    assert(office_current().kind == KEYBOARD_CAT);
    tap(400, 42, "");
    assert(office_current().kind == COFFEE_TRUCE);
    tap(400, 42, "");
    assert(office_current().kind == SIGNAL_HOME);
    tap(90, 456, "");
    assert(!office_current().kind);
    s.ai[0].off = s.ai[1].off = 1;
    readings_frame(&s);
    tap(400, 42, "");
    assert(office_current().kind == SIGNAL_HOME && office_current().cast == SEAT(2));
    record_beats(NULL, 52);
    check_pixels();
    tap(90, 456, "");
    s = guest_sample();
    readings_frame(&s);
    // One friendly interlude precedes the next ordinary random prank.
    ui_show(0);
    ui_show(OFFICE_PAGE);
    for (int i = 0; i < 330 && !office_current().kind; i++) {
        ms += 110;
        office_tick();
    }
    assert(office_current().kind == KEYBOARD_CAT || office_current().kind == COFFEE_TRUCE);
    while (office_current().kind) {
        ms += 110;
        office_tick();
    }
    for (int i = 0; i < 1050 && !office_current().kind; i++) {
        ms += 110;
        office_tick();
    }
    assert(office_current().kind && office_current().kind < GAG_COUNT);
    ui_show(0);
    puts("Office stories: timing, clock, alerts, optional cast, grudge separation and restoration OK.");
}
