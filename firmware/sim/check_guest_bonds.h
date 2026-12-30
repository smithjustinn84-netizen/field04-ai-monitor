// Synthetic dates and characters only. Use the same impact, save and UI
// paths as the device without writing anything to a real office.
static prank_t delivery(role_t g, int who, visit_t visit) {
    return (prank_t){.kind = signature_of(g, 0),
                     .from = PILOT,
                     .to = who,
                     .cast = SEAT(who),
                     .visit = visit,
                     .outcome = who == FOX ? RIGHT_WINDOW : 0,
                     .rider = g};
}
static void social_sample(void) {
    const char *days[] = {"Sunday 27 December", "Monday 28 December", "Tuesday 29 December", "Wednesday 30 December"};
    for (int i = 0; i < 4; i++) {
        life_calendar(days[i]);
        for (int j = 0; j < 3; j++) {
            life_landed(delivery(SONNET, FOX, BRING_GIFT), true);
            life_landed(delivery(SONNET, BOT, 0), true);
            life_landed(delivery(NEON, BOT, 0), true);
        }
        life_landed(delivery(ASTRA, JELLY, BRING_GIFT), true);
        life_landed(delivery(FABLE, FOX, BRING_GIFT), true);
        if (i > 1) life_landed(delivery(SOL, BOT, BRING_GIFT), true);
        if (i == 3) {
            life_landed(delivery(OPUS, FOX, BRING_GIFT), true);
            life_landed(delivery(CARBON, JELLY, 0), true);
            life_landed(delivery(SONNET, JELLY, BRING_GIFT), true);
        }
    }
    assert(!strcmp(life_rank(guest_bond(SONNET, FOX)), "Best friends"));
    assert(!strcmp(life_rank(guest_bond(SONNET, BOT)), "Archrivals"));
}
static void open_guest(int g) {
    tap(165, 461, "");
    assert(life.panel == BONDS);
    tap(676, 318, "");
    assert(life.panel == GUESTS);
    if (g >= ROLE_COUNT) tap(677, 316, "");
    int k = g >= ROLE_COUNT ? g - ROLE_COUNT : g - 1;
    tap(167 + 400 * (k % 2), 84 + 60 * (k / 2), "");
    assert(life.panel == GUEST_BONDS && life.selected_guest == g);
}
static void record_encounter(const char *file, int length) {
    FILE *movie = fopen(file, "wb");
    assert(movie);
    for (int i = 0; i < length; i++) {
        lv_refr_now(NULL);
        if (i % 9 == 4) check_pixels();
        duet_frame(movie);
    }
    if (fclose(movie)) abort();
}
static void wait_for_pair(int guest, scene_id_t id) {
    // Skip only the timer between selections. The scheduler still picks
    // both participants and the director still controls all task bubbles.
    for (int i = 0; i < 4000; i++) {
        life_cancel();
        life.due = ms;
        office_tick();
        if (life.now.guest == guest && life.now.id == id) return;
    }
    assert(0 && "guest scene unreachable");
}
static void record_guest_bonds(void) {
    state_t s;
    life_fixture(&s);
    life.memory.date = 0;
    social_sample();
    tap(165, 461, "");
    save("guest-album.raw");
    tap(678, 318, "");
    assert(life.panel == GUESTS);
    save("guest-roster.raw");
    tap(155, 80, "");
    assert(life.panel == GUEST_BONDS && life.selected_guest == SONNET);
    save("guest-bonds.raw");
    tap(702, 86, "");
    assert(rehearsing() && life.now.id == HANDSHAKE);
    assert(life.now.airborne == SKY_FIVE);
    record_encounter("guest-handshake.rgb565", ARRIVE + greetings[SKY_FIVE].duration + LEAVE - life.now.t);
    tap(169, 461, "");
    tap(678, 318, "");
    assert(life.selected_guest == NEON);
    tap(699, 162, "");
    assert(life.now.id == RACE);
    record_encounter("guest-rivals.rgb565", moments[RACE].duration - life.now.t);
    tap(602, 461, "");
    assert(life.now.airborne == CUP_TUSSLE);
    record_encounter("guest-trophy.rgb565", ARRIVE + greetings[CUP_TUSSLE].duration + LEAVE - life.now.t);
    tap(733, 461, "");
    for (int g = SONNET; g < ROLE_COUNT; g++) {
        int target = (int[]){0, BOT, BOT, FOX, JELLY, BOT, FOX, JELLY, BOT}[g];
        visit_t flags = g == NEON ? OLIVE_BRANCH : BRING_GIFT;
        prank_t p = delivery(g, target, flags);
        office_automatic(p);
        assert(office_current().rider == g && social_visit(office_current()));
        char file[64];
        snprintf(file, sizeof file, "guest-flight-%d.rgb565", g);
        record_encounter(file, prank_duration(p));
    }
    sample_split(&s, 0, 2, "Opus", "Sonnet");
    readings_frame(&s);
    // Give the director a free choice of body and gesture. Capture a
    // gift and a peace offering in the actual split-office arrangement.
    for (int i = 0; i < 2; i++) {
        wait_for_pair(SONNET, i ? PEACE : SHARE);
        record_encounter(i ? "guest-peace.rgb565" : "guest-seated.rgb565", moments[life.now.id].duration);
    }
}

static void check_guest_memory(void) {
    life_test_storage(false);
    life_init(1);
    life_meet(FOX, BOT, SABOTAGE, -3, true);
    life_commit((moment_t){.id = CAT_NAP, .natural = true, .mask = 2, .a = BOT});
    scrapbook_t old = life.memory;
    life_test_legacy(&old);
    life_init(2);
    assert(life.saved && !life.dirty && !memcmp(&old, &life.memory, sizeof old));
    assert(!guest_bond(SONNET, FOX)->meetings);
    life.signals.regulars = 7;
    social_sample();
    assert(!guest_bond(VISITOR, BOT)->meetings);
    assert(guest_bond(SONNET, BOT)->offender == PILOT + 1);
    assert(guest_bond(SONNET, FOX)->meetings == 4 && guest_bond(SONNET, JELLY)->meetings == 1);
    assert(guest_bond(SONNET, BOT)->trouble == 12 && guest_bond(NEON, BOT)->trouble == 12);
    assert(!guest_bond(NEON, FOX)->meetings);
    assert(favorite() == (-1) && life.memory.pair[0].trouble == old.pair[0].trouble);
    life_checkpoint(ms + 1799999u);
    assert(!life_writes());
    life_checkpoint(ms + 1800000u);
    guestbook_t before = life.visitors;
    scrapbook_t crew = life.memory;
    assert(life_writes() == 1);
    life_init(3);
    assert(!memcmp(&life.visitors, &before, sizeof before) && !memcmp(&crew, &life.memory, sizeof crew));
    life.signals.regulars = 7;
    life_calendar("Saturday 2 January"); // a short absence
    assert(guest_bond(SONNET, FOX)->bond == before.pair[SONNET - 1][FOX].bond);
    life_landed(delivery(SONNET, BOT, OLIVE_BRANCH), true);
    assert(!guest_bond(SONNET, BOT)->offender && guest_bond(SONNET, BOT)->kind == 1);
    assert(guest_bond(SONNET, BOT)->bond > before.pair[SONNET - 1][BOT].bond);
    assert(guest_bond(NEON, BOT)->offender);
    life_calendar("Wednesday 6 January");
    assert(!guest_bond(NEON, BOT)->offender);
    assert(guest_bond(SONNET, FOX)->bond == before.pair[SONNET - 1][FOX].bond - 1);
    life_calendar("Tuesday 9 March");
    assert(!guest_bond(SONNET, FOX)->bond && !guest_bond(NEON, BOT)->bond);
    assert(guest_bond(SONNET, FOX)->kind == 12);
    life_test_storage(true);
    life_init(4);
    assert(!life.saved && !guest_bond(SONNET, FOX)->kind);
    life_test_legacy(&old);
    life_test_storage(true);
    life_init(5);
    assert(!life.saved && !bond(FOX, BOT)->trouble);
    life_test_storage(false);
}

static void check_guest_credit(void) {
    life_init(303);
    state_t s = life_sample();
    sample_split(&s, FOX, JELLY, "Opus", "Sonnet");
    guest_seats(&s, 7);
    life.signals.regulars = SEAT(BOT);
    prank_t p = (prank_t)PAIR(INKOGNITO, JELLY, BOT);
    life_landed(p, false);
    life_landed((prank_t)PAIR(INKOGNITO, JELLY, FOX), true); // two model desks
    life_landed(delivery(FABLE, FOX, BRING_GIFT), true);     // no regular here
    assert(!life.dirty);
    life_landed(p, true);
    assert(guest_bond(SONNET, BOT)->offender == PILOT + 1);
    assert(!guest_bond(OPUS, BOT)->meetings && !bond(BOT, JELLY)->meetings);
    prank_t hit = (prank_t)PAIR(PLANE, JELLY, BOT);
    life_landed(hit, true);
    life_landed(hit, true);
    assert(guest_bond(SONNET, BOT)->hits == 2);
    int signals = 0;
    for (int i = 0; i < 2000; i++) {
        moment_t m = life_choose();
        if (!m.guest) continue;
        assert(partner_of(m) == BOT && m.guest == life.seated[m.guest_seat] && m.natural);
        if (m.id == SHIELD) {
            assert(m.guest == SONNET && m.a == BOT);
            signals |= 1;
        }
        if (m.id == PEACE) {
            assert(m.guest == SONNET && m.a == JELLY);
            signals |= 2;
        }
    }
    assert(signals == 3);
    // Neither role nor offender follows the furniture.
    sample_split(&s, FOX, JELLY, "Sonnet", "Opus");
    guest_seats(&s, 7);
    prank_t reverse = (prank_t)PAIR(AUTO_PAT, BOT, FOX);
    life_landed(reverse, true);
    assert(guest_bond(SONNET, BOT)->offender == BOT + 1);
    for (int i = 0; i < 2000; i++) {
        moment_t m = life_choose();
        if (m.id == PEACE && m.guest == SONNET) {
            assert(m.a == BOT && m.b == FOX);
            life_commit(m);
            signals |= 4;
            break;
        }
    }
    assert(signals == 7 && !guest_bond(SONNET, BOT)->offender && !guest_bond(SONNET, BOT)->hits);
    // The center ducks. Credit only the actual victim and thrower.
    s.seats[BOT] = (office_seat_t){.route = 900, .name = "Neon"};
    s.seats[JELLY] = (office_seat_t){0};
    guest_seats(&s, 7);
    life.signals.regulars = SEAT(JELLY);
    prank_t duck = (prank_t)TRIO(PLANE, FOX, BOT);
    duck.outcome = DUCK;
    life_landed(duck, true);
    assert(guest_bond(SONNET, JELLY)->trouble == 1 && !guest_bond(NEON, JELLY)->meetings);
    hit.outcome = CATCH;
    life_landed(hit, true);
    assert(guest_bond(NEON, JELLY)->kind == 1 && !guest_bond(NEON, JELLY)->trouble);
    assert(!bond(0, 1)->meetings && !bond(1, 2)->meetings && !bond(0, 2)->meetings);
    life.blocked = true;
    life_landed(duck, true);
    assert(guest_bond(SONNET, JELLY)->trouble == 1 && !life_choose().id);
}
static void check_other_models(void) {
    life_test_storage(false);
    life_init(44);
    state_t s = life_sample();
    life.signals.regulars = SEAT(BOT);
    sample_split(&s, FOX, JELLY, "Luna", "Orbit");
    guest_seats(&s, 7);
    int a = life.seated[FOX], b = life.seated[JELLY];
    assert(a != b && a >= ROLE_COUNT && b >= ROLE_COUNT);
    assert(!life.dirty && !strcmp(guest_name(a), "Luna"));
    life_landed((prank_t)PAIR(COPYCAT, FOX, BOT), true);
    life_landed((prank_t)PAIR(PLANE, JELLY, BOT), true);
    life_checkpoint(ms);
    assert(life_writes() == 1);
    life_init(54);
    life.signals.regulars = SEAT(BOT);
    assert(!strcmp(guest_name(a), "Luna") && !strcmp(guest_name(b), "Visitor 2") && guest_bond(b, BOT)->hits == 1);
    sample_split(&s, FOX, JELLY, "Orbit", "LUNA");
    guest_seats(&s, 7);
    assert(life.seated[FOX] == b && life.seated[JELLY] == a && guest_bond(a, BOT)->hits == 0);
    // A different provider and first letter must not cancel each other out.
    sample_split(&s, FOX, JELLY, "Nuna", "LUNA");
    s.seats[FOX].provider = JELLY;
    guest_seats(&s, 7);
    assert(life.seated[FOX] != a && !guest_bond(life.seated[FOX], BOT)->meetings);
    assert(life.seated[JELLY] == a && guest_bond(a, BOT)->trouble == 1);
    sample_split(&s, FOX, JELLY, "Orbit", "LUNA");
    for (int i = 0; i < 8; i++) {
        s.seats[FOX].provider = JELLY;
        if (i) snprintf(s.seats[FOX].name, sizeof s.seats[FOX].name, "Visitor-%d", i);
        guestbook_t before = life.visitors;
        guest_seats(&s, 7);
        int fresh = life.seated[FOX];
        assert(fresh != a && (i || fresh != b) && life.seated[JELLY] == a && !guest_bond(fresh, BOT)->meetings);
        assert(!memcmp(&before, &life.visitors, sizeof before)); // no eviction on assignment
        life_landed((prank_t)PAIR(COPYCAT, FOX, BOT), true);
        assert(guest_bond(fresh, BOT)->trouble == 1 && guest_bond(a, BOT)->trouble == 1);
        life_calendar((const char *[]){"Tue 2 May", "Wed 3 May", "Thu 4 May", "Fri 5 May", "Sat 6 May", "Sun 7 May",
                                       "Mon 8 May", "Tue 9 May"}[i]);
    }
    guest_seats(&s, SEAT(BOT));
    assert(!life.seated[0] && !life.seated[2]);
    assert(!guest_bond(VISITOR, BOT)->meetings);
    life_test_storage(false);
}

// Run a normal full office over several simulated weeks with every nightly
// checkpoint reloaded before the next day's shuffled arrivals.
static void check_guest_weeks(void) {
    life_test_storage(false);
    mischief_t rng = {.random = 901};
    avatar_t actors[AI_COUNT] = {0};
    int gifts = 0, pranks = 0, mail = 0, apologies = 0, hugs = 0, duels = 0;
    int friends = 0, rivals = 0;
    for (int day = 1; day <= 28; day++) {
        life_init(75 + day);
        life.signals.regulars = 7;
        char date[24];
        snprintf(date, sizeof date, "Day %d May", day);
        life_calendar(date);
        dropins_t visits = {0};
        for (int i = 0; i < 88; i++) {
            prank_t old = choose_dropin(&rng, &visits, 7, actors);
            prank_t p = guest_flight(old, &visits, 7);
            assert(can_play(p, 7, false) && fits_pair(p, actors) && p.rider == old.rider);
            if (old.outcome & RETURN_MAIL) assert(p.to == old.to && p.outcome == old.outcome);
            if (social_visit(p)) {
                assert(!visits.score[p.rider][p.to]);
                if (p.visit == SKY_FIVE) {
                    assert(guest_bond(p.rider, p.to)->bond >= 4);
                    hugs++;
                } else if (p.visit == CUP_TUSSLE) {
                    assert(guest_bond(p.rider, p.to)->bond <= -4);
                    duels++;
                } else
                    gifts++;
                if (p.visit == OLIVE_BRANCH) {
                    assert(guest_bond(p.rider, p.to)->offender == PILOT + 1);
                    apologies++;
                }
            } else
                pranks++;
            record_dropin(&visits, p, 0);
            record_dropin(&visits, p, prank_impact(p));
            life_landed(p, true);
            if (social_visit(p)) assert(!visits.score[p.rider][p.to]);
            if (p.outcome & RETURN_MAIL) {
                mail++;
                assert(guest_bond(p.rider, p.to)->offender == PILOT + 1);
                guest_landed(p, true);
                record_dropin(&visits, p, flight_end(p) + MAIL_HIT);
                assert(!visits.score[p.rider][p.to] && !guest_bond(p.rider, p.to)->offender);
            }
        }
        for (int g = SONNET; g < ROLE_COUNT; g++)
            for (int i = 0; i < AI_COUNT; i++) {
                const friendship_t *f = guest_bond(g, i);
                if (f->bond >= 4) friends++;
                if (f->bond <= -4) rivals++;
                assert(f->meetings <= day && abs(f->bond) <= 12);
                if (day == 28) assert(f->trouble && f->kind);
            }
        life_checkpoint(ms + 1800001u);
        assert(life_writes() == day);
    }
    printf(
        "Guest history: %d gifts, %d apologies, %d pranks, %d replies. Over 28 days, %d friend and %d rival pair-days.\n",
        gifts, apologies, pranks, mail, friends, rivals);
    printf("Friend high fives %d, rivalry duels %d.\n", hugs, duels);
    assert(gifts && pranks && mail && apologies && friends && rivals && hugs && duels);
    life_test_storage(false);
}
static void check_guest_panels(void) {
    state_t s;
    life_fixture(&s);
    uint32_t meters = plate_readings();
    guestbook_t clean = life.visitors;
    scrapbook_t crew = life.memory;
    mischief_t journal = *office_history(), visits = *office_visit_history();
    int scenes = 0;
    tap(165, 461, "");
    tap(676, 318, "");
    move_to(375, 85, 4);
    move_to(410, 85, 2);
    lift_finger();
    assert(life.panel == GUESTS);
    tap(702, 23, "");
    for (int g = SONNET; g < ROLE_COUNT; g++) {
        open_guest(g);
        check_pixels();
        for (int i = 0; i < AI_COUNT; i++) {
            tap(689, 92 + i * 77, "");
            assert(life.now.id == SHARE && rehearsing());
            for (int n = 0; n < (i == BOT ? 8 : 7); n++) {
                assert(rehearsing() && life.now.guest == g && partner_of(life.now) == i);
                assert(life.now.id != SHIELD || (i == BOT && life.now.a == BOT));
                assert(life.now.airborne == (life.now.id == HANDSHAKE  ? SKY_FIVE
                                             : life.now.id == CUP_DUEL ? CUP_TUSSLE
                                                                       : 0));
                scene_id_t id = life.now.id;
                int end =
                    life.now.airborne ? ARRIVE + greetings[life.now.airborne].duration + LEAVE : moments[id].duration;
                while (life.now.t < end) {
                    if (life.now.t == 14 || life.now.t == moments[id].impact) check_pixels();
                    lv_refr_now(NULL);
                    assert(plate_readings() == meters);
                    duet_frame(NULL);
                }
                scenes++;
                tap(605, 460, "");
                assert(life.now.id == guest_next(id, i));
            }
            assert(life.now.id == SHARE);
            record_beats(NULL, 16);
            tap(43, 460, "");
            assert(life.now.t < 4 && life.now.id == SHARE && partner_of(life.now) == i);
            tap(178, 460, "");
            assert(life.panel == GUEST_BONDS && life.selected_guest == g);
        }
        tap(670, 319, "");
        assert(life.panel == GUEST_BONDS && life.selected_guest == (g == VISITOR ? SONNET : g + 1));
        tap(110, 24, "");
        assert(life.panel == GUESTS);
        tap(110, 24, "");
        assert(life.panel == BONDS);
        tap(712, 24, "");
        assert(!life.panel && !rehearsing());
    }
    assert(!memcmp(&clean, &life.visitors, sizeof clean) && !memcmp(&crew, &life.memory, sizeof crew));
    assert(!memcmp(&journal, office_history(), sizeof journal) &&
           !memcmp(&visits, office_visit_history(), sizeof visits));
    assert(!life_writes() && !life.dirty);
    // Preview even with a guest in a different chair. The real routing,
    // status and meters continue to refer to the live split.
    sample_split(&s, FOX, JELLY, "Luna", "Argon");
    readings_frame(&s);
    open_guest(ROLE_COUNT);
    tap(678, 316, "");
    assert(life.selected_guest == ROLE_COUNT + 1 && !strcmp(guest_name(life.selected_guest), "Argon"));
    tap(684, 238, "");
    assert(rehearsing() && partner_of(life.now) == JELLY);
    record_beats(NULL, 54);
    assert(!memcmp(&clean, &life.visitors, sizeof clean));
    s.seats[JELLY].ctx_k = 91;
    readings_frame(&s);
    int token = check_route(touch_command(670, 375), 0, 0, 502);
    assert(token > 0 && !playing());
    life_fixture(&s);
    open_guest(SONNET);
    tap(687, 86, "");
    tap(610, 461, "");
    assert(life.now.airborne == SKY_FIVE);
    s.ai[1].mood = MOOD_WAITING;
    readings_frame(&s);
    assert(life.blocked && !playing() && !life.panel && !life.dirty);
    s.ai[1].mood = MOOD_WORKING;
    readings_frame(&s);
    open_guest(FABLE);
    run(3300);
    assert(!life.panel);
    printf(
        "Guest album: 24 pairings, %d previews, full return paths, replay, fallback names, desk links, alerts and timeout OK.\n",
        scenes);
}
static void check_guest_interruptions(void) {
    state_t s;
    life_fixture(&s);
    guestbook_t clean = life.visitors;
    s.plus = true;
    readings_frame(&s);
    command[0] = 0;
    for (int v = BRING_GIFT; v < VISIT_COUNT; v++) {
        prank_t p = delivery(FABLE, FOX, v);
        office_automatic(p);
        record_beats(NULL, prank_impact(p) - 1);
        assert(office_current().rider == FABLE && office_beat() == prank_impact(p) - 1);
        s.ai[FOX].mood = MOOD_ASLEEP;
        readings_frame(&s);
        assert(!office_current().kind);
        s.ai[FOX].mood = MOOD_WORKING;
        readings_frame(&s);
        assert(!memcmp(&clean, &life.visitors, sizeof clean));
    }
    prank_t gift = delivery(SONNET, BOT, BRING_GIFT);
    office_direct(gift);
    record_beats(NULL, prank_duration(gift));
    assert(!life.dirty && !command[0]);
    office_automatic(gift);
    record_beats(NULL, prank_impact(gift) - 1);
    assert(!guest_bond(SONNET, BOT)->meetings && !command[0]);
    office_tick();
    assert(guest_bond(SONNET, BOT)->kind == 1 && !command[0]);
    tap(79, 461, "");
    assert(!office_current().kind && !command[0]);
    // A real hit and a separate reply have separate impact times. An
    // interrupted reply never clears the offender or the outstanding debt.
    prank_t bad = delivery(NEON, FOX, SIGNATURE_VISIT);
    office_automatic(bad);
    record_beats(NULL, prank_duration(bad));
    assert(strstr(command, "\"evt\":\"prank\"") && guest_bond(NEON, FOX)->trouble == 1);
    bad.outcome |= RETURN_MAIL;
    office_automatic(bad);
    record_beats(NULL, flight_end(bad) + MAIL_HIT - 1);
    assert(guest_bond(NEON, FOX)->trouble == 2 && guest_bond(NEON, FOX)->offender == PILOT + 1);
    office_sync(&s, true);
    assert(!office_current().kind && guest_bond(NEON, FOX)->offender);
    office_sync(&s, false);
    office_automatic(bad);
    record_beats(NULL, flight_end(bad) + MAIL_HIT);
    assert(guest_bond(NEON, FOX)->trouble == 4 && !guest_bond(NEON, FOX)->offender);
    record_beats(NULL, prank_duration(bad) - office_beat());
    command[0] = 0;
    sample_split(&s, FOX, JELLY, "Opus", "Sonnet");
    readings_frame(&s);
    wait_for_pair(SONNET, SHARE);
    assert(life_valid() && partner_of(life.now) == BOT);
    record_beats(NULL, moments[SHARE].impact - 1);
    state_t other = s;
    strcpy(other.seats[JELLY].name, "Fable");
    readings_frame(&other);
    assert(!playing() && guest_bond(SONNET, BOT)->kind == 1 && !guest_bond(FABLE, BOT)->kind);
    readings_frame(&s);
    wait_for_pair(SONNET, SHARE);
    record_beats(NULL, moments[SHARE].duration);
    assert(!command[0] && guest_bond(SONNET, BOT)->kind == 2 && !bond(BOT, JELLY)->kind);
    ui_show(0);
    ui_show(OFFICE_PAGE);
    assert(guest_bond(SONNET, BOT)->kind == 2);
    ui_show(0);
    puts(
        "Guest impacts: pre-contact cancellation, handoffs, manual actions, alert preemption, revenge timing and Daily counts OK.");
}
static void check_guest_bonds(void) {
    check_guest_memory();
    check_guest_credit();
    check_other_models();
    check_guest_weeks();
    check_guest_panels();
    check_guest_interruptions();
    life_test_storage(false);
    life_init(341);
}
