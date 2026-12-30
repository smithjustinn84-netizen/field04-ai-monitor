// Pairs are plausible split offices with entirely fictional session data.
typedef struct {
    prank_t prank;
    int owner, borrower;
    const char *lead, *visitor;
    int still;
} duet_sample_t;
static const duet_sample_t duets[] = {
    {PAIR(INKOGNITO, 2, 1), 0, 2, "Opus", "Sonnet", 29},   {PAIR(STATIC_CLING, 1, 0), 2, 1, "Carbon", "Neon", 30},
    {PAIR(FROG_PRINCE, 0, 2), 0, 1, "Fable", "Opus", 34},  {PAIR(MAESTRO, 0, 1), 0, 2, "Opus", "Sonnet", 52},
    {PAIR(POPCORN, 2, 1), 2, 0, "Carbon", "Neon", 37},     {PAIR(ZERO_G, 2, 0), 2, 1, "Astra", "Sol", 35},
    {PAIR(FLOWER_POWER, 0, 1), 2, 0, "Astra", "Sol", 40},  {PAIR(COPYCAT, 1, 2), 0, 1, "Fable", "Luna", 36},
    {PAIR(ROCKET_FUEL, 0, 2), 2, 1, "Neon", "Carbon", 33}, {PAIR(AUTO_PAT, 1, 2), 0, 2, "Opus", "Sonnet", 36},
    {PAIR(DUCK_DROP, 2, 0), 0, 1, "Opus", "Sonnet", 35},
};
static state_t duet_sample(int i) {
    const duet_sample_t *d = &duets[i];
    state_t s = guest_sample();
    sample_split(&s, d->owner, d->borrower, d->lead, d->visitor);
    strcpy(s.time, (const char *[]){"18:21", "21:13", "11:45"}[i % 3]);
    return s;
}
static FILE *duet_film(int index) {
    if (!getenv("FIELD04_DUETS")) return NULL;
    char file[48];
    snprintf(file, sizeof file, "duet-%02d.rgb565", index);
    FILE *out = fopen(file, "wb");
    if (!out) abort();
    return out;
}
static void duet_frame(FILE *film) {
    if (film) sky_write(film);
    office_in_between();
    lv_refr_now(NULL);
    if (film) sky_write(film);
    office_tick();
}
static void check_duets(void) {
    office_seed(214);
    ui_show(OFFICE_PAGE);
    for (size_t n = 0; n < sizeof duets / sizeof *duets; n++) {
        FILE *film = duet_film(n);
        const duet_sample_t *part = &duets[n];
        prank_t p = part->prank;
        state_t s = duet_sample(n);
        readings_frame(&s);
        office_sky_time(86 + 34 * n);
        uint32_t plaques = patch_hash(0, 360, 800, 32);
        office_direct(p);
        assert(office_current().kind == p.kind);
        for (int t = 0; t < prank_duration(p); t++) {
            lv_refr_now(NULL);
            if (t == part->still) {
                char file[48];
                snprintf(file, sizeof file, "duet-%02d.raw", (int)n);
                sky_frame(file);
            }
            if (t % 6 == 0) check_pixels();
            assert(plaques == patch_hash(0, 360, 800, 32));
            duet_frame(film);
        }
        assert(!office_current().kind);
        check_pixels();
        record_beats(film, 4);
        if (film && fclose(film)) abort();
    }
    ui_show(0);
}

static void hold_at(int x, int y) {
    command[0] = 0;
    touch.point = (lv_point_t){x, y};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(28);
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(!command[0]);
}
static void check_auditions(void) {
    state_t s = guest_sample();
    readings_frame(&s);
    ui_show(OFFICE_PAGE);
    office_seed(789);
    check_pixels();
    const mischief_t residents = *office_history(), visitors = *office_visit_history();
    uint32_t plaques = patch_hash(0, 360, 800, 32);
    hold_at(398, 54);
    assert(office_gallery()->page == 1);
    for (int i = 0; i < 8; i++) {
        int page = i / 4 + 1;
        if (i == 4) tap(50, 20, "");
        assert(office_gallery()->page == page && !office_gallery()->cue.kind);
        tap(100 + 200 * (i % 4), 86, "");
        const gallery_t *g = office_gallery();
        assert(g->role == preview_role(page, i % 4));
        assert(g->cue.kind == signature_of(g->role, g->cue.from));
        assert(!office_current().kind && g->beat < 6);
        record_beats(NULL, 30);
        check_pixels();
        assert(plaques == patch_hash(0, 360, 800, 32));
        char file[48];
        snprintf(file, sizeof file, "matinee-%d.raw", i);
        sky_frame(file);
        tap(74, 138, "");
        assert(g->cue.from != g->partner && g->beat < 6);
        int start = g->partner;
        for (int option = 1; option <= 3; option++) {
            tap(728, 80, "");
            assert(g->partner == (start + option) % AI_COUNT && g->cue.to == g->partner);
            assert(g->cue.kind == signature_of(g->role, g->cue.from));
            record_beats(NULL, prank_impact(g->cue));
            check_pixels();
        }
        tap(701, 133, "");
        assert(g->cue.from == g->partner && g->cue.kind == signature_of(REGULAR, g->partner) && g->beat < 6);
        record_beats(NULL, 25);
        check_pixels();
        if (i == 0) sky_frame("matinee-reply.raw");
        if (i % 2 == 0)
            tap(54, 18, "");
        else
            record_beats(NULL, prank_duration(g->cue) - g->beat);
        assert(g->page == page && !g->cue.kind && !office_current().kind);
    }
    assert(!memcmp(residents.owes, office_history()->owes, sizeof residents.owes));
    assert(!memcmp(&visitors, office_visit_history(), sizeof visitors));
    tap(100, 99, "");
    tap(722, 16, "");
    assert(!office_gallery()->page && office_visible());
    hold_at(400, 49);
    tap(100, 92, "");
    record_beats(NULL, 12);
    s.ai[0].mood = MOOD_WAITING;
    readings_frame(&s);
    assert(!office_action()[0] && !office_gallery()->page);
    s = guest_sample();
    readings_frame(&s);
    check_pixels();
    ui_show(0);
    puts("Guest theatre: 24 pairings, three replies, replay, cast, timeout, alerts, live names and scores OK.");
}

// Exercise actual scheduling with every desk identity, both lighting
// rules and all subsets of eligible actors, including two fallback bots.
static void check_visit_director(void) {
    unsigned count = 0, replies = 0, mixed = 0, scenes = 0, positions = 0;
    int leads[GAG_COUNT] = {0};
    for (int who = 0; who < AI_COUNT; who++)
        for (int r = SONNET; r < ROLE_COUNT; r++)
            for (int light = 0; light < 2; light++)
                for (int seats = 0; seats < 8; seats++) {
                    avatar_t cast[AI_COUNT] = {0};
                    cast[who].role = (role_t)r;
                    int other = (who + 1) % AI_COUNT;
                    if (light || seats == 7) cast[other].role = r == VISITOR ? VISITOR : 1 + r % VISITOR;
                    mischief_t m = {.random = 105 + 13 * who + 17 * r + light + seats};
                    for (int cycle = 0; cycle < 512; cycle++) {
                        count++;
                        bool plane = cycle % 33 == 32;
                        prank_t p = visiting_prank(&m, seats, light, plane, cast, -1);
                        if (__builtin_popcount((unsigned)seats) < 2) {
                            assert(!p.kind);
                            continue;
                        }
                        assert(can_play(p, seats, light));
                        assert(!plane || p.kind == PLANE);
                        assert(plane || p.kind != m.last[0]);
                        assert(p.from != p.to && (p.cast & SEAT(p.from)) && (p.cast & SEAT(p.to)));
                        if (is_signature(p.kind)) {
                            assert(fits_pair(p, cast));
                            assert(p.kind != m.last[1] && !plane);
                            leads[p.kind]++;
                            positions |= 1u << (3 * p.from + p.to);
                            if (!cast[p.from].role || !cast[p.to].role) mixed++;
                            scenes++;
                        } else
                            assert(p.kind == PLANE || p.kind == BOSS || p.kind == PLOT || p.kind == WAR ||
                                   p.kind == RAVE);
                        if (p.payback) {
                            grudge_t g = m.owes[p.from][p.to];
                            assert(is_signature(p.kind) && g.cause && g.age >= g.delay && g.age <= 12);
                            replies++;
                        }
                        grudge_t inverse = m.owes[p.to][p.from];
                        remember_prank(&m, p);
                        if (p.payback) {
                            assert(!m.owes[p.from][p.to].cause);
                            if (!inverse.cause) assert(!m.owes[p.to][p.from].cause);
                        }
                    }
                    for (int j = 0; j < AI_COUNT; j++) {
                        prank_t p = visiting_prank(&m, seats, light, false, cast, j);
                        bool can =
                            (seats & SEAT(j)) && (seats & ~SEAT(j)) &&
                            (cast[j].role || (seats & SEAT(who)) || (cast[other].role && (seats & SEAT(other))));
                        if (!can)
                            assert(!p.kind);
                        else
                            assert(p.from == j && fits_pair(p, cast) && can_play(p, seats, light));
                    }
                }
    assert(positions == 0xee && replies > 500 && mixed > 10000);
    for (int k = INKOGNITO; k < GAG_COUNT; k++) assert(leads[k] > 50);
    mischief_t m = {.random = 151};
    prank_t ink = PAIR(INKOGNITO, 2, 1);
    remember_prank(&m, ink);
    assert(m.owes[1][2].cause == INKOGNITO);
    for (int i = 0; i < 13; i++) remember_prank(&m, (prank_t)TRIO(BOSS, 0, 1));
    assert(!m.owes[1][2].cause);
    printf("Guest director: %u schedules, %u signature scenes, %u mixed pairs, %u earned replies.\n", count, scenes,
           mixed, replies);
}

static void check_visit_interruptions(void) {
    ui_show(OFFICE_PAGE);
    for (size_t i = 0; i < sizeof duets / sizeof *duets; i++) {
        state_t s = duet_sample(i);
        const duet_sample_t *d = &duets[i];
        prank_t p = d->prank;
        int regular = p.from == d->owner || p.from == d->borrower ? p.to : p.from;
        for (int stop = 0; stop < 7; stop++) {
            readings_frame(&s);
            office_seed(313);
            office_direct(p);
            assert(office_current().kind == p.kind);
            int impact = prank_impact(p);
            record_beats(NULL, stop % 2 ? impact + 4 : impact - 1);
            assert(!!office_visit_history()->owes[p.to][p.from].cause == (stop % 2));
            state_t changed = s;
            if (stop == 0) changed.ai[regular].off = 1;
            if (stop == 1) changed.ai[regular].mood = MOOD_ASLEEP;
            if (stop == 2) changed.ai[regular].mood = MOOD_FINISHED;
            if (stop == 3) changed.seats[d->borrower].mood = MOOD_WAITING;
            if (stop == 4) changed.al_id = 291;
            if (stop == 5) changed = guest_sample();
            if (stop == 6) changed.ai[d->owner].mood = MOOD_WAITING;
            readings_frame(&changed);
            assert(!office_current().kind && !office_action()[0]);
            if (stop == 3 || stop == 4 || stop == 6) {
                office_play(false);
                office_guests();
                assert(!office_action()[0]);
            }
            if (stop == 5) assert(!office_visit_history()->owes[p.to][p.from].cause);
            office_in_between();
            check_pixels();
        }
    }
    state_t s = duet_sample(7);
    readings_frame(&s);
    office_direct(duets[7].prank);
    record_beats(NULL, 32);
    assert(office_visit_history()->owes[2][1].cause == COPYCAT);
    strcpy(s.seats[1].name, "Kite");
    readings_frame(&s);
    assert(!office_current().kind && !office_visit_history()->owes[2][1].cause);
    strcpy(s.seats[1].name, "Very long visitor name");
    readings_frame(&s);
    office_direct(duets[7].prank);
    for (int tick = 0; tick < 12; tick++) {
        record_beats(NULL, 2);
        readings_frame(&s);
        assert(office_current().kind == COPYCAT);
    }
    check_pixels();
    ui_show(0);
    puts("Guest interruptions: every signature, eligibility, owner return, visitor identity and alerts OK.");
}

// The real long-press gesture should throw a joke, not send the paired
// thread command on release. Only the landed gag can earn a delayed reply.
static void check_duet_controls(void) {
    state_t s = duet_sample(0);
    readings_frame(&s);
    ui_show(OFFICE_PAGE);
    office_seed(1234);
    hold_at(662, 250);
    assert(office_current().kind == INKOGNITO && office_current().from == 2);
    tap(90, 463, "");
    assert(office_current().kind == BOSS);
    assert(!office_visit_history()->owes[1][2].cause && !office_visit_history()->owes[0][2].cause);
    ui_show(0);
    ui_show(OFFICE_PAGE);
    hold_at(396, 378);
    assert(office_current().kind == AUTO_PAT && office_current().from == 1);
    record_beats(NULL, 22);
    assert(office_beat() >= 23);
    int target = office_current().to;
    check_route(touch_command(2 * DESK_X(target), 255), 0, 0, s.seats[target].route);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(office_visible());
    office_seed(428);
    const mischief_t *v = office_visit_history();
    prank_t ink = duets[0].prank;
    office_direct(ink);
    record_beats(NULL, prank_impact(ink) - 1);
    assert(!v->owes[1][2].cause);
    office_tick();
    assert(v->owes[1][2].cause == INKOGNITO && !v->owes[1][2].age);
    ui_show(0);
    ui_show(OFFICE_PAGE);
    int n = v->owes[1][2].delay;
    assert(n >= 1 && n <= 3);
    for (int i = 0; i < n; i++) {
        assert(v->owes[1][2].age == i);
        prank_t pause = TRIO(BOSS, 0, 1);
        office_direct(pause);
        record_beats(NULL, prank_duration(pause));
    }
    // A temporarily unavailable victim cannot be volunteered.
    s.ai[1].mood = MOOD_ASLEEP;
    readings_frame(&s);
    for (int j = 0; j < 32; j++) {
        office_play(false);
        assert(office_current().kind && !(office_current().cast & SEAT(1)));
        ui_show(0);
        ui_show(OFFICE_PAGE);
    }
    s.ai[1].mood = MOOD_IDLE;
    strcpy(s.ai[1].status, "Idle");
    readings_frame(&s);
    hold_at(403, 232);
    prank_t reply = office_current();
    assert(reply.payback && reply.kind == AUTO_PAT && reply.from == 1 && reply.to == 2);
    check_pixels();
    sky_frame("guest-payback.raw");
    // A withdrawn reply stays owed.
    tap(85, 457, "");
    assert(v->owes[1][2].cause == INKOGNITO);
    ui_show(0);
    ui_show(OFFICE_PAGE);
    hold_at(395, 378);
    assert(office_current().payback && office_current().to == 2);
    record_beats(NULL, prank_duration(reply) - office_beat());
    assert(!v->owes[1][2].cause && !v->owes[2][1].cause);
    check_pixels();

    // A new visitor taking the very same touch position invalidates the
    // hold as well as the release. Neither character may be summoned.
    command[0] = 0;
    touch.point = (lv_point_t){662, 242};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(5);
    strcpy(s.seats[2].name, "Fable");
    readings_frame(&s);
    run(24);
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(!command[0] && office_visible() && !office_current().kind);
    hold_at(662, 242);
    assert(office_current().kind == FROG_PRINCE);
    ui_show(0);
    ui_show(OFFICE_PAGE);
    hold_at(400, 43);
    tap(496, 111, "");
    // The upper stage never swallows a thread tap on the actual worker.
    check_route(touch_command(662, 254), 0, 0, s.seats[2].route);
    tap(94, 434, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(office_visible() && !office_gallery()->page);
    ui_show(0);
    puts("Duet controls: manual leads, filtered threads, boss, delayed payback, interrupted debt and stale holds OK.");
}

// Reproducible full-speed highlights. Rehearsal uses the clock and taps.
// The second reel waits out a genuine grudge instead of forcing the flag.
static void play_to_end(FILE *film) {
    for (int limit = 0; office_current().kind || office_gallery()->cue.kind; limit++) {
        assert(limit < 100);
        lv_refr_now(NULL);
        duet_frame(film);
    }
    record_beats(film, 6);
}
static void check_duet_reels(void) {
    FILE *film = duet_film(11);
    state_t s = guest_sample();
    readings_frame(&s);
    ui_show(OFFICE_PAGE);
    hold_at(400, 36);
    record_beats(film, 10);
    tap(502, 107, "");
    assert(office_gallery()->cue.kind == FROG_PRINCE);
    for (int i = 0; i < 56; i++) {
        lv_refr_now(NULL);
        duet_frame(film);
    }
    tap(710, 138, "");
    assert(office_gallery()->cue.kind == DUCK_DROP);
    play_to_end(film);
    tap(722, 23, "");
    if (film && fclose(film)) abort();

    film = duet_film(12);
    s = duet_sample(0);
    readings_frame(&s);
    office_seed(1);
    const mischief_t *debts = office_visit_history();
    office_direct(duets[0].prank);
    play_to_end(film);
    assert(debts->owes[1][2].cause == INKOGNITO && debts->owes[1][2].delay == 1);
    office_direct((prank_t)PAIR(MAESTRO, 0, 2));
    play_to_end(film);
    assert(debts->owes[1][2].age == 1);
    hold_at(400, 364);
    prank_t p = office_current();
    assert(p.payback && p.kind == AUTO_PAT && p.from == 1 && p.to == 2);
    play_to_end(film);
    assert(!debts->owes[1][2].cause && !debts->owes[2][1].cause);
    if (film && fclose(film)) abort();
    ui_show(0);
}

// Sweep seats in both directions through the full-sized renderer. This
// includes flights across a third desk and landings at both outer edges.
static void check_duet_matrix(void) {
    unsigned scenes = 0;
    unsigned frames = 0;
    uint64_t dirty = 0;
    ui_show(OFFICE_PAGE);
    for (int r = SONNET; r < ROLE_COUNT; r++) {
        for (int a = 0; a < AI_COUNT; a++)
            for (int b = 0; b < AI_COUNT; b++) {
                if (a == b) continue;
                state_t s = guest_sample();
                int owner = 3 - a - b;
                // Mixed unresolved threads at the provider keep its regular portrait.
                sample_split(&s, owner, a, "", role_name((role_t)r));
                readings_frame(&s);
                uint32_t labels = patch_hash(0, 360, 800, 32);
                for (int reverse = 0; reverse < 2; reverse++) {
                    prank_t p =
                        PAIR(signature_of(reverse ? REGULAR : (role_t)r, b), (reverse ? b : a), (reverse ? a : b));
                    office_direct(p);
                    assert(office_current().kind == p.kind);
                    scenes++;
                    for (int k = 0; k < prank_duration(p); k++) {
                        uint64_t start = updated_pixels;
                        lv_refr_now(NULL);
                        dirty += updated_pixels - start;
                        if (k == prank_impact(p) || k == prank_impact(p) + 13) check_pixels();
                        start = updated_pixels;
                        office_in_between();
                        lv_refr_now(NULL);
                        dirty += updated_pixels - start;
                        frames++;
                        office_tick();
                    }
                    assert(!office_current().kind);
                    check_pixels();
                    assert(labels == patch_hash(0, 360, 800, 32));
                }
            }
    }
    assert(scenes == 96);
    printf("Duets: %u full scenes, %u beats, %llu panel pixels redrawn per beat on average.\n", scenes, frames,
           (unsigned long long)(dirty / frames));
    ui_show(0);
}
