// Drop-ins occupy the foreground only. Verify the real timer, the full
// shuffle, matching a past victim and the on-screen life of each visit.
#include "../src/sketch.h"

static void check_flight_director(void) {
    avatar_t actors[AI_COUNT] = {0};
    mischief_t rng = {.random = 493};
    dropins_t v = {0};
    int hits[ROLE_COUNT][AI_COUNT] = {0}, spacing[4] = {0};
    int pranks = 0, visits = 0, replies = 0;
    unsigned bag = 0;
    for (int i = 0; i < 32768; i++) {
        if (!visit_due(&rng, &v)) {
            prank_t p = choose_prank(&rng, 7, false, false);
            assert(p.kind && !p.rider);
            record_dropin(&v, p, prank_impact(p));
            pranks++;
            assert(pranks <= 3);
            continue;
        }
        if (visits) {
            assert(pranks >= 1 && pranks <= 3);
            spacing[pranks]++;
        } else
            assert(pranks <= 1);
        pranks = 0;
        prank_t p = choose_dropin(&rng, &v, 7, actors);
        assert(p.rider && p.rider != v.last && fits_pair(p, actors) && can_play(p, 7, false));
        assert(p.to == AI_CODEX || !!(p.outcome & RIGHT_WINDOW) == (p.to == AI_CLAUDE));
        assert(!(bag & (1u << p.rider)));
        bag |= 1u << p.rider;
        hits[p.rider][p.to]++;
        visits++;
        if (visits % (ROLE_COUNT - 1) == 0) {
            assert(bag == (1u << ROLE_COUNT) - 2);
            bag = 0;
        }
        bool debt = v.score[p.rider][p.to] != 0;
        assert(!!(p.outcome & RETURN_MAIL) == debt);
        assert(!can_play(p, 7 ^ p.cast, false));
        record_dropin(&v, p, 0);
        record_dropin(&v, p, prank_impact(p) - 1);
        assert(!!v.score[p.rider][p.to] == debt);
        record_dropin(&v, p, prank_impact(p));
        assert(v.score[p.rider][p.to] == 12);
        if (debt) {
            int impact = ARRIVE + cues[p.kind].duration + MAIL_HIT;
            record_dropin(&v, p, impact - 1);
            assert(v.score[p.rider][p.to]);
            record_dropin(&v, p, impact);
            assert(!v.score[p.rider][p.to]);
            replies++;
        }
        mischief_t old = rng;
        remember_prank(&rng, p);
        assert(!memcmp(&rng, &old, sizeof rng));
    }
    assert(replies > 0 && replies < visits / 2);
    for (int j = 1; j <= 3; j++) assert(spacing[j] > 0);
    for (int role = SONNET; role < ROLE_COUNT; role++)
        for (int i = 0; i < AI_COUNT; i++) assert(hits[role][i]);
    assert(!choose_dropin(&rng, &v, 0, actors).kind);
    // A different coworker cannot settle the debt. Make this specific
    // guest the last one left in the shuffle, then let the memory fade.
    dropins_t past = {0};
    prank_t first = choose_dropin(&rng, &past, SEAT(AI_CLAUDE), actors);
    record_dropin(&past, first, prank_impact(first));
    past.seen = ((1u << ROLE_COUNT) - 2) & ~(1u << first.rider);
    prank_t wrong = choose_dropin(&rng, &past, SEAT(AI_CODEX), actors);
    assert(wrong.rider == first.rider && !(wrong.outcome & RETURN_MAIL));
    for (int i = 0; i < 12; i++) {
        assert(choose_dropin(&rng, &past, SEAT(AI_CLAUDE), actors).outcome & RETURN_MAIL);
        record_dropin(&past, wrong, prank_impact(wrong));
    }
    assert(!(choose_dropin(&rng, &past, SEAT(AI_CLAUDE), actors).outcome & RETURN_MAIL));
    // A sitting guest, including the unnamed fallback, cannot fly in too.
    actors[0].role = VISITOR;
    actors[2].role = OPUS;
    for (int j = 0; j < 128; j++) {
        prank_t p = choose_dropin(&rng, &v, 7, actors);
        assert(p.to == 1 && p.rider != OPUS && p.rider != VISITOR && fits_pair(p, actors));
        record_dropin(&v, p, 0);
        actors[2].role = p.rider;
        assert(!fits_pair(p, actors));
        actors[2].role = OPUS;
    }
    assert(!choose_dropin(&rng, &v, 5, actors).kind);
    printf("Drop-ins: %d visits, %d earned replies in 32768 opportunities. All guests, desks and intervals OK.\n",
           visits, replies);
}

static void check_flight_reel(void) {
    state_t s = guest_sample();
    readings_frame(&s);
    ui_show(OFFICE_PAGE);
    office_seed(3981);
    unsigned seen = 0;
    for (int i = 0; i < ROLE_COUNT; i++) {
        strcpy(s.time, (const char *[]){"18:21", "11:45", "21:13"}[i % 3]);
        readings_frame(&s);
        office_sky_time(42 + 23 * i);
        office_invite();
        prank_t p = office_current();
        assert(p.rider);
        bool again = i == ROLE_COUNT - 1;
        assert(!!(p.outcome & RETURN_MAIL) == again);
        if (!again) {
            assert(!(seen & (1u << p.rider)));
            seen |= 1u << p.rider;
        }
        int index = again ? ROLE_COUNT - 1 : p.rider - 1;
        char path[48];
        FILE *film = NULL;
        if (getenv("FIELD04_FLYBYS")) {
            snprintf(path, sizeof path, "flyby-%02d.rgb565", index);
            if (!(film = fopen(path, "wb"))) abort();
        }
        int still = again ? ARRIVE + cues[p.kind].duration + MAIL_HIT + 1 : ARRIVE + duets[index].still;
        for (int t = 0; t < prank_duration(p); t++) {
            lv_refr_now(NULL);
            if (t == still) {
                snprintf(path, sizeof path, "flyby-%02d.raw", index);
                sky_frame(path);
            }
            duet_frame(film);
        }
        assert(!office_current().kind);
        check_pixels();
        record_beats(film, 5);
        if (film && fclose(film)) abort();
    }
    ui_show(0);
}
static void check_flight_matrix(void) {
    state_t s = guest_sample();
    readings_frame(&s);
    ui_show(OFFICE_PAGE);
    office_seed(235);
    check_pixels();
    uint32_t clock_face = patch_hash(324, 16, 152, 70), names = patch_hash(0, 360, 800, 32);
    unsigned scenes = 0, frames = 0;
    uint64_t pixels = 0;
    for (int r = SONNET; r < ROLE_COUNT; r++)
        for (int bay = 0; bay < 4; bay++) {
            int b = bay == 0 ? AI_CLAUDE : bay == 3 ? AI_GEMINI : AI_CODEX;
            for (int visit = 0; visit <= VISIT_COUNT; visit++) {
                prank_t p = {.kind = signature_of((role_t)r, 0),
                             .from = PILOT,
                             .to = b,
                             .cast = SEAT(b),
                             .rider = (role_t)r,
                             .visit = visit == VISIT_COUNT ? SIGNATURE_VISIT : (visit_t)visit,
                             .outcome = (bay <= 1 ? RIGHT_WINDOW : 0) | (visit == VISIT_COUNT ? RETURN_MAIL : 0)};
                office_direct(p);
                assert(office_current().rider == p.rider);
                uint32_t sign = 0;
                int radius = 3 * (int)strlen(role_name(p.rider));
                for (int t = 0; t < prank_duration(p); t++) {
                    if (t == prank_impact(p) || t == ARRIVE || t == prank_duration(p) - 3) check_pixels();
                    for (int half = 0; half < 2; half++) {
                        uint64_t start = updated_pixels;
                        if (half) office_in_between();
                        lv_refr_now(NULL);
                        pixels += updated_pixels - start;
                        // Track the actual sign as the craft moves. Flashes,
                        // planes and returning props must never hide its text.
                        if (show.pad_x > radius && show.pad_x < ROOM_W - radius) {
                            uint32_t letters =
                                patch_hash(2 * (show.pad_x - radius), 2 * (show.pad_y + 23), 4 * radius + 2, 14);
                            if (!sign) sign = letters;
                            assert(sign == letters);
                        }
                        if (clock_face != patch_hash(324, 16, 152, 70)) {
                            fprintf(stderr, "Clock overlap, role %d, bay %d, visit %d, beat %d.%d\n", r, bay, visit, t,
                                    half);
                            sky_frame("blocked.raw");
                            abort();
                        }
                    }
                    frames++;
                    office_tick();
                }
                assert(!office_current().kind);
                check_pixels();
                assert(names == patch_hash(0, 360, 800, 32));
                scenes++;
            }
        }
    assert(scenes == 32 * (VISIT_COUNT + 1));
    printf("Full office: %u flights, %u beats, %llu panel pixels per beat on average. Clock and nameplates OK.\n",
           scenes, frames, pixels / frames);
    ui_show(0);
}

static void check_flight_controls(void) {
    state_t s = guest_sample();
    readings_frame(&s);
    ui_show(OFFICE_PAGE);
    office_seed(93);
    // A normal, occupied office must meet visitors on the existing
    // timer, without ever pressing Prank or entering the cast preview.
    int visits = 0;
    for (int i = 0; i < 12; i++) {
        ms += 44999;
        office_tick();
        assert(!office_current().kind);
        ms += 75002;
        office_tick();
        prank_t p = office_current();
        assert(p.kind && !office_gallery()->page);
        if (p.rider) visits++;
        if (i == 1) assert(visits == 1);
        record_beats(NULL, prank_duration(p));
        assert(!office_current().kind);
    }
    assert(visits >= 3 && visits <= 6);
    tap(720, 460, "");
    assert(office_current().kind == PLANE);
    record_beats(NULL, prank_duration(office_current()) - office_beat());

    // A short tap still opens each live worker, including the victim.
    for (int i = 0; i < AI_COUNT; i++) {
        hold_at(84, 461);
        prank_t p = office_current();
        assert(p.rider && !office_gallery()->page);
        record_beats(NULL, ARRIVE + 3);
        uint32_t before = number_hash(i, CONTEXT_SLOT);
        s.ai[i].ctx_k += 10;
        readings_frame(&s);
        assert(before != number_hash(i, CONTEXT_SLOT) && office_current().rider == p.rider);
        check_pixels();
        check_route(touch_command(2 * DESK_X(i), i == 1 ? 411 : 258), i, 0, 0);
        tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
        assert(office_visible() && !office_current().kind);
    }

    // A scene starting during the press must not be mistaken for a
    // request to press Boss. A new, intentional tap should still work.
    command[0] = 0;
    touch.point = (lv_point_t){80, 459};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(3);
    office_invite();
    run(23);
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(!command[0] && office_current().rider);
    tap(84, 462, "");
    assert(office_current().kind == BOSS && !office_current().rider);
    record_beats(NULL, prank_duration(office_current()) - office_beat());
    check_pixels();
    office_seed(71);
    for (int stop = 0; stop < 7; stop++) {
        office_invite();
        prank_t p = office_current();
        assert(p.rider);
        record_beats(NULL, stop % 2 ? prank_impact(p) + 3 : ARRIVE - 1);
        state_t change = s;
        if (stop == 0) change.ai[p.to].off = 1;
        if (stop == 1) change.ai[p.to].mood = MOOD_ASLEEP;
        if (stop == 2) change.ai[p.to].mood = MOOD_FINISHED;
        if (stop == 3) change.ai[(p.to + 1) % AI_COUNT].mood = MOOD_WAITING;
        if (stop == 4) change.ai[p.to].mood = MOOD_WAITING;
        if (stop == 5) sample_split(&change, (p.to + 1) % AI_COUNT, p.to, "", "Opus");
        office_sync(&change, stop == 6);
        assert(!office_current().kind);
        check_pixels();
        if (stop == 3 || stop == 4 || stop == 6) {
            office_invite();
            office_play(false);
            assert(!office_current().kind);
        }
        office_sync(&s, false);
    }
    // Mixed assignments still permit visits. A returning owner cancels
    // cleanly. A model's plaque continues to route to its own threads.
    state_t mixed = guest_sample();
    sample_split(&mixed, 0, 2, "Opus", "Sonnet");
    readings_frame(&mixed);
    office_invite();
    prank_t p = office_current();
    assert(p.rider && p.rider != OPUS && p.rider != SONNET && p.to == 1);
    record_beats(NULL, 26);
    check_route(touch_command(662, 370), 0, 0, 502);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    office_invite();
    assert(office_current().rider);
    readings_frame(&s);
    assert(!office_current().kind);
    check_pixels();
    // Just one available regular can take a visitor. No fake opponent
    // is added to ordinary pranks, even if Toss plane is requested.
    s.ai[0].mood = MOOD_IDLE;
    strcpy(s.ai[0].status, "Idle");
    s.ai[1].mood = MOOD_ASLEEP;
    s.ai[2].off = 1;
    readings_frame(&s);
    office_play(true);
    assert(!office_current().kind);
    tap(89, 459, "");
    assert(office_current().rider && office_current().to == 0);
    tap(88, 458, "");
    assert(office_current().kind == BOSS && office_current().cast == SEAT(0));
    s.ai[0].mood = MOOD_FINISHED;
    readings_frame(&s);
    ms += 120001;
    office_tick();
    office_invite();
    assert(!office_current().kind);
    s.ai[0].mood = MOOD_IDLE;
    readings_frame(&s);
    office_tick();
    assert(!office_current().kind);
    ms += 120001;
    office_tick();
    assert(office_current().rider && office_current().to == 0);
    check_pixels();
    hold_at(400, 54);
    assert(office_gallery()->page == 1 && !office_current().kind);
    office_invite();
    assert(!office_current().kind);
    tap(729, 22, "");
    check_pixels();
    // Each of the first eight visitors got Claude before we left the
    // room. Whichever one returns first, Claude remembers and replies.
    office_seed(63);
    for (int i = 0; i < ROLE_COUNT; i++) {
        office_invite();
        prank_t next = office_current();
        assert(next.rider && next.to == AI_CLAUDE);
        assert(!!(next.outcome & RETURN_MAIL) == (i == ROLE_COUNT - 1));
        record_beats(NULL, prank_impact(next) + 1);
        office_close();
        office_open(&s);
    }
    check_pixels();
    ui_show(0);
    puts("Flight controls: timer, solo Visit, long press, Boss, alerts, live meters, thread taps and handoffs OK.");
}
