// Host regression checks. Exercise the real scheduler, renderer, touch
// handlers and LVGL invalidation, not a parallel model of the office.
static void check_director(void) {
    int counts[GAG_COUNT] = {0}, replies = 0, directions = 0, outcomes = 0;
    uint32_t shortest = UINT32_MAX, longest = 0;
    for (int light = 0; light < 2; light++)
        for (int seats = 0; seats < 8; seats++) {
            mischief_t book = {.random = 101 + seats + 100 * light};
            int cast_size = __builtin_popcount((unsigned)seats);
            for (int i = 0; i < 10000; i++) {
                uint32_t ms = next_delay(&book);
                assert(ms >= 45000 && ms <= 120000);
                if (ms < shortest) shortest = ms;
                if (ms > longest) longest = ms;
                prank_t p = choose_prank(&book, seats, light, false);
                if (cast_size < 2) {
                    assert(!p.kind && !choose_prank(&book, seats, light, true).kind);
                    continue;
                }
                assert(can_play(p, seats, light));
                assert(p.kind != book.last[0] && p.kind != book.last[1]);
                assert(p.kind != RAVE || light);
                assert((p.cast & SEAT(p.from)) && (p.cast & SEAT(p.to)));
                assert(p.kind == QUIT || p.from != p.to);
                assert(p.kind != LAUNCHER || (p.payback && p.from == 1));
                assert(p.kind != WAR || p.cast == 7);
                assert(p.kind != PLOT || p.cast == 7);
                if (p.kind == PLANE) {
                    assert(p.outcome != DUCK || (seats == 7 && p.to == 1));
                    directions |= 1 << (3 * p.from + p.to);
                    outcomes |= 1 << p.outcome;
                }
                grudge_t old = book.owes[p.from][p.to], reverse = book.owes[p.to][p.from];
                if (p.payback) assert(old.cause && old.age >= old.delay && !p.outcome);
                remember_prank(&book, p);
                if (p.payback) {
                    assert(!book.owes[p.from][p.to].cause);
                    if (!reverse.cause) assert(!book.owes[p.to][p.from].cause);
                    replies++;
                }
                counts[p.kind]++;
            }
        }
    for (int k = 1; k <= LAUNCHER; k++)
        assert(counts[k] > 0);
    assert(replies > 500 && replies < 40000 && directions == 0xee && outcomes == 7);
    assert(shortest < 45020 && longest > 119980);
    mischief_t book = {.random = 1};
    remember_prank(&book, (prank_t){PLANE, 0, 1, 3, CATCH, false});
    assert(!book.owes[1][0].cause);
    remember_prank(&book, (prank_t){PLANE, 0, 1, 7, DUCK, false});
    assert(!book.owes[1][0].cause && book.owes[2][0].cause == PLANE);
    for (int i = 0; i < 500; i++) {
        assert(!choose_prank(&book, 7, true, false).payback); // not yet
        assert(!choose_prank(&book, 3, true, false).payback); // not present
    }
    for (int i = 0; i < 13; i++)
        remember_prank(&book, (prank_t)TRIO(RAVE, 1, 0));
    assert(!book.owes[2][0].cause);
    printf("160000 schedules: %d earned replies, %d launchers. Delays %u..%u ms.\n", replies, counts[LAUNCHER],
           shortest, longest);
}
static void check_pixels(void) {
    static uint16_t actual[800 * 480];
    lv_refr_now(lv_display_get_default());
    memcpy(actual, fb, sizeof actual);
    office_repaint();
    lv_refr_now(lv_display_get_default());
    assert(!memcmp(fb, actual, sizeof actual));
}
static void check_plays(state_t s) {
    static uint16_t labels[800 * 74];
    strcpy(s.time, "22:30");
    ui_update(&s);
    run(4);
    memcpy(labels, fb + 800 * 364, sizeof labels);
    for (unsigned i = 0; i < sizeof reel / sizeof *reel; i++) {
        prank_t p = reel[i];
        office_direct(p);
        assert(office_current().kind == p.kind);
        for (int j = 0; j < prank_duration(p); j++) {
            if (j % 7 == 0 || j == prank_impact(p)) check_pixels();
            assert(!memcmp(labels, fb + 800 * 364, sizeof labels));
            office_in_between();
            lv_refr_now(lv_display_get_default());
            office_tick();
        }
        assert(!office_current().kind);
        check_pixels();
        for (int stop = 0; stop < 5; stop++) {
            office_direct(p);
            for (int j = 0; j < prank_impact(p) - 1; j++)
                office_tick();
            state_t interrupted = s;
            if (stop == 0) interrupted.ai[p.to].off = 1;
            if (stop == 1) interrupted.ai[p.from].mood = MOOD_ASLEEP;
            if (stop == 2) interrupted.ai[p.to].mood = MOOD_FINISHED;
            if (stop == 3) interrupted.ai[2].mood = MOOD_WAITING;
            office_sync(&interrupted, stop == 4);
            assert(!office_current().kind);
            check_pixels();
            if (stop >= 3) {
                office_play(false);
                assert(!office_current().kind);
            }
            office_sync(&s, false);
        }
    }
    // Nighttime only, even if the clock changes halfway through.
    office_direct((prank_t)TRIO(RAVE, 1, 0));
    for (int k = 0; k < 15; k++)
        office_tick();
    strcpy(s.time, "08:30");
    office_sync(&s, false);
    assert(!office_current().kind);
    check_pixels();

    // A canceled throw didn't happen. A landed one must survive closing
    // the room, another scene, and a detour through an absent desk.
    office_seed(1);
    office_direct((prank_t)PAIR(PLANE, 0, 1));
    for (int k = 0; k < 25; k++)
        office_tick();
    office_close();
    office_open(&s);
    assert(!office_history()->owes[1][0].cause);
    office_direct((prank_t)PAIR(PLANE, 0, 1));
    for (int k = 0; k < 26; k++)
        office_tick();
    office_close();
    office_open(&s);
    assert(office_history()->owes[1][0].cause == PLANE);
    s.ai[0].off = 1;
    office_sync(&s, false);
    office_direct((prank_t)PAIR(FISHING, 2, 1));
    for (int k = 0; k < cues[FISHING].duration; k++)
        office_tick();
    assert(office_history()->owes[1][0].age == 1);
    s.ai[0].off = 0;
    office_sync(&s, false);

    // The left button catches the crew without leaving. A room tap during
    // the rare ball game still navigates, even if there is no second tap.
    tap(90, 460, "");
    assert(office_current().kind);
    tap(90, 460, "");
    assert(office_current().kind == BOSS && office_beat() >= 25);
    tap(400, 460, "");
    assert(!office_visible());
    ui_show(OFFICE_PAGE);
    office_direct((prank_t)TRIO(BOSS, 0, 2));
    tap(390, 240, "");
    assert(office_visible() && office_beat() >= 25);
    run(4 * 7);
    assert(!office_visible());
    ui_show(OFFICE_PAGE);
    office_direct((prank_t)TRIO(BOSS, 0, 2));
    tap(400, 461, "");
    assert(!office_visible());
    ui_show(OFFICE_PAGE);
    assert(!command[0]);
    puts("All office scenes, real taps, early exits, account changes and frame restoration OK.");
}
