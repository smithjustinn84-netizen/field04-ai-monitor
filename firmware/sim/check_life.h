#include "../src/life.h"

static state_t life_sample(void) {
    state_t s = guest_sample();
    strcpy(s.date, "Wednesday 30 December");
    strcpy(s.time, "18:20");
    s.work = true;
    s.wins[0] = 5;
    s.wins[1] = 108;
    s.wins[2] = 21;
    s.tasks[0] = (task_t){123, "Lunar Arcade", "Balance the cargo races", "6m"};
    s.tasks[1] = (task_t){129, "Moon Harbor", "Tune the salvage rewards", "12m"};
    strcpy(s.ai[1].status, "2 working");
    s.ai[2].mood = MOOD_IDLE;
    strcpy(s.ai[2].status, "Idle 4m");
    return s;
}
static void record_life(void) {
    state_t s = life_sample();
    int begin = atoi(getenv("FIELD04_LIFE"));
    int end = getenv("FIELD04_LAST") ? atoi(getenv("FIELD04_LAST")) : LIFE_COUNT - 1;
    life_init(717);
    ui_show(0);
    ui_update(&s);
    ui_show(OFFICE_PAGE);
    save("life-live.raw");
    tap(165, 461, "");
    assert(life.panel == BONDS);
    save("life-album.raw");
    tap(502, 24, "");
    save("life-guide.raw");
    tap(300, 18, "");
    save("life-scenes.raw");
    tap(598, 68, "");
    save("life-rare.raw");
    FILE *index = fopen("life.tsv", "w");
    assert(index);
    for (int id = 1; id < LIFE_COUNT; id++) {
        const cue_t cue = moments[id];
        fprintf(index, "%d\t%s\t%d\t%d\n", id, cue.caption, cue.duration, cue.impact);
        if (id < begin || id > end) continue;
        office_life(id);
        assert(life.now.id == id && rehearsing());
        char out[64];
        snprintf(out, sizeof out, "life-%02d.rgb565", id);
        FILE *clip = fopen(out, "wb");
        assert(clip);
        for (int i = 0; i < cue.duration; i++) {
            lv_refr_now(NULL);
            if (i % 9 == 0 || i == cue.impact) check_pixels();
            duet_frame(clip);
        }
        if (fclose(clip)) abort();
    }
    fclose(index);
}

static void check_scrapbook(void) {
    life_test_storage(false);
    life_init(11);
    life_calendar("Wednesday 30 December");
    life.signals.regulars = 7;
    prank_t bonk = (prank_t)PAIR(PLANE, 0, 1);
    prank_t duck = (prank_t)TRIO(PLANE, 0, 1);
    duck.outcome = DUCK;
    life_landed(bonk, false);
    assert(!life.dirty && !bond(0, 1)->meetings);
    prank_t volley = (prank_t)TRIO(WAR, 0, 2);
    assert(life_impact(volley) > prank_impact(volley) && life_impact(volley) == 65);
    for (int beat = 0; beat <= 65; beat++) {
        if (beat == life_impact(volley)) life_landed(volley, true);
        assert(life.memory.evidence[CEILING] == (beat < 65 ? 0 : 3));
    }
    assert(life.memory.last_pilot == AI_GEMINI);
    life_commit((moment_t){.id = SABOTAGE, .a = 1, .b = 2, .mask = 6, .natural = true});
    assert(bond(1, 2)->offender == 3);
    life_landed(duck, true);
    assert(bond(2, 0)->bond == -2 && !bond(0, 1)->bond && bond(0, 2)->offender == 1);
    life_landed((prank_t){.kind = PLANE, .from = 0, .to = 1, .cast = 3, .outcome = CATCH}, true);
    assert(!bond(0, 1)->hits && bond(0, 1)->kind == 1);
    life_landed(bonk, true);
    life_landed(bonk, true);
    assert(bond(1, 0)->hits == 2 && bond(1, 0)->bond == -3);
    life.signals.regulars = 6;
    life_landed(bonk, true);
    assert(bond(1, 0)->hits == 2);
    life.signals.regulars = 7;
    for (int i = 0; i < 90; i++) life_meet(1, 2, SHARE, 2, false);
    assert(bond(1, 2)->bond == 3 && bond(1, 2)->meetings == 1);
    life_calendar("Thursday 31 December");
    life_calendar("Wednesday 30 December");
    life_calendar("Thursday 31 December");
    life_calendar("not a date");
    for (int i = 0; i < 12; i++) {
        life_meet(1, 2, HANDSHAKE, 2, false);
        life_landed(bonk, true);
    }
    assert(!strcmp(life_rank(bond(2, 1)), "Friends") && !strcmp(life_rank(bond(1, 0)), "Rivals"));
    life_calendar("Friday 1 January");
    life_meet(1, 2, HANDSHAKE, 2, false);
    life_landed(bonk, true);
    assert(bond(0, 1)->meetings == 3 && bond(2, 1)->meetings == 3);
    assert(!strcmp(life_rank(bond(2, 1)), "Best friends") && !strcmp(life_rank(bond(1, 0)), "Archrivals"));
    life_commit((moment_t){.id = CAT_NAP, .a = 1, .mask = 2, .natural = true});
    life_commit((moment_t){.id = ROBOT, .a = 1, .mask = 2, .natural = true});
    assert(favorite() == 1 && life.memory.evidence[PAWS] && life.memory.evidence[WORKBENCH]);
    life_checkpoint(ms);
    assert(!life.dirty && life_writes() == 1);
    scrapbook_t snapshot = life.memory;
    for (int j = 0; j < 1000; j++) {
        life_landed(bonk, true);
        life_checkpoint(ms + j * 1000);
    }
    assert(life_writes() == 1 && life.dirty);
    life_init(12);
    assert(!memcmp(&snapshot, &life.memory, sizeof snapshot));
    life_calendar("Saturday 2 January");
    assert(life.memory.evidence[WORKBENCH] == 2 && life.memory.evidence[PAWS] == 1);
    assert(bond(0, 1)->offender == 1);
    life_commit((moment_t){.id = PEACE, .a = 0, .b = 1, .mask = 3, .natural = true});
    assert(!bond(1, 0)->hits && !bond(1, 0)->offender);
    for (int j = 0; j < 20; j++) life_meet(1, 0, SHARE, 2, false);
    assert(bond(1, 0)->bond < 0);
    for (int day = 3; day < 7; day++) {
        char date[24];
        snprintf(date, sizeof date, "Day %d January", day);
        life_calendar(date);
        for (int j = 0; j < 12; j++) life_meet(1, 0, SHARE, 2, false);
    }
    assert(!strcmp(life_rank(bond(0, 1)), "Best friends"));
    life_calendar("Thursday 21 January");
    assert(bond(1, 2)->bond == 0 && bond(1, 0)->bond == 0 && !life.memory.evidence[PAWS] && favorite() == -1);
    life_checkpoint(ms + 1800000);
    assert(life_writes() == 2);
    life_test_storage(true);
    life_init(13);
    assert(!bond(1, 0)->meetings && life.memory.date == 0 && !life.saved);
    // Wipe only the fake simulator slot.
    life_test_storage(false);
    life_init(14);
    life_calendar("Monday 1 February");
    for (int i = 0; i < 150000; i++) life_meet(1, 0, SHARE, 2, false);
    assert(bond(1, 0)->kind == 65535 && bond(0, 1)->bond == 3);
    life_checkpoint(UINT32_MAX - 500);
    life_meet(1, 0, SHARE, 2, false);
    life_checkpoint(1700000);
    assert(life_writes() == 1);
    life_checkpoint(1800000);
    assert(life_writes() == 2);
    life_test_storage(false);
    life_init(15);
    puts("Office memory: dated bonds, real targets, truce, drift, saturation, rollover, corruption and reboot OK.");
}
static void check_life_schedule(void) {
    state_t s = life_sample();
    int counts[LIFE_COUNT] = {0}, rare = 0, pairs = 0, cats = 0;
    int bad = 0;
    life_init(4234);
    for (int i = 0; i < 24; i++) {
        snprintf(s.time, sizeof s.time, "%02d:15", i);
        life_signals(&s, 7, 0, 7, false);
        assert(life.hour == i);
        assert(life.period == (i < 6    ? BLANKETS
                               : i < 9  ? ARRIVAL
                               : i < 12 ? STACKS
                               : i < 14 ? LUNCH
                               : i < 17 ? TOYS
                               : i < 20 ? SUNSET
                                        : BLANKETS));
    }
    for (int seats = 0; seats <= 7; seats++) {
        for (int i = 0; i < 3000; i++) {
            int hour = i % 24;
            snprintf(s.time, sizeof s.time, "%02d:%02d", hour, i % 60);
            life_signals(&s, seats, 0, 7, !seats);
            moment_t m = life_choose();
            if (!seats) {
                assert(!m.id);
                continue;
            }
            assert(m.id && !(m.mask & ~seats) && m.natural && !m.preview);
            assert(m.id != GHOST || hour == 3);
            assert(m.id != MOON || hour < 6 || hour >= 20);
            assert(m.id != PAPER_NAP && m.id != PADDLE && m.id != SYNC);
            assert(m.id != CAT_NAP || m.a != 2);
            assert(m.id != CAT_CUP || (life.signals.awards & SEAT(m.a)));
            if (m.id >= RAIN && m.id <= LEAVES) assert(m.id == life.weather);
        }
    }
    for (int i = 0; i < 50000; i++) {
        int hour = i % 24;
        snprintf(s.time, sizeof s.time, "%02d:%02d", hour, (i / 24) % 60);
        for (int j = 0; j < 3; j++) s.ai[j].mood = (i / 24) & SEAT(j) ? MOOD_WORKING : MOOD_IDLE;
        life_signals(&s, 7, 0, 7, false);
        friendship_t *ab = bond(0, 1), *bc = bond(1, 2);
        *ab = (friendship_t){.bond = -10, .hits = 3, .meetings = 4, .offender = 1};
        *bc = (friendship_t){.bond = 10, .meetings = 4};
        moment_t m = life_choose();
        assert(m.id && m.mask && m.id != WIN_STREAK);
        counts[m.id]++;
        if (m.id == SHIELD) assert(m.a == 1 && m.b == 0);
        if (m.id == PEACE) assert(m.a == 0 && m.b == 1);
        if (m.id == HANDSHAKE || m.id == JOIN_IN) assert(duo(m.a, m.b) == 6);
        if (m.id == PEEK) assert((life.signals.idle & SEAT(m.a)) && (life.signals.working & SEAT(m.b)));
        if (m.id == SYNC) assert(life.signals.working == 7);
        pairs += m.id <= SHIELD;
        cats += m.id >= CAT_WALK && m.id <= CAT_GIFT;
        rare += m.id >= HEIST && m.id <= BLACKOUT;
    }
    for (int id = 1; id < KNOCK; id++)
        if (!counts[id] && id != WIN_STREAK) {
            fprintf(stderr, "Not selected: %s\n", moments[id].caption);
            bad++;
        }
    assert(!bad && rare >= 800 && rare < 3800 && pairs > 8000 && cats >= 3000);
    printf("Life choices: 74000 draws, %d social, %d cat and %d rare in the 50000 full-house draws.\n", pairs, cats,
           rare);
}
static void life_fixture(state_t *s) {
    ui_show(0);
    life_test_storage(false);
    life_init(333);
    office_seed(714);
    *s = life_sample();
    ui_update(s);
    ui_show(OFFICE_PAGE);
    lv_refr_now(NULL);
    assert(office_visible() && life.signals.regulars == 7);
}
static void check_life_work(void) {
    state_t s;
    life_fixture(&s);
    assert(life.signals.jobs == 2 && life.signals.papers == 2 && life.signals.low == 4 && life.signals.winner == -1);
    strcpy(s.tasks[0].elapsed, "Live");
    strcpy(s.ai[1].status, "Working");
    s.ai[2].wk = -2;
    s.ai[2].h5 = -1;
    readings_frame(&s);
    assert(!life.signals.papers && life.signals.jobs == 1 && !life.signals.low);
    assert(!life_start(BIG_JOB, 0, 1, true, false) && !life_start(MANY_HANDS, 1, 0, true, false));
    assert(!life_start(RESERVES, 1, 2, true, false) && !life_start(SYNC, 0, 1, true, false));
    assert(!life_start(WIN_STREAK, 0, 1, true, false) && !life_start(PEEK, 0, 2, true, false));
    assert(life_start(PEEK, 2, 0, true, false));
    strcpy(s.tasks[0].elapsed, "4m");
    s.ai[0].mood = MOOD_IDLE;
    readings_frame(&s);
    assert(!playing() && !life.signals.papers);
    s.ai[0].mood = MOOD_WORKING;
    s.ai[2].mood = MOOD_WORKING;
    strcpy(s.tasks[0].elapsed, "1h");
    strcpy(s.ai[1].status, "8 working");
    readings_frame(&s);
    assert(life.signals.papers == 7 && life.signals.jobs == 8);
    assert(life_start(SYNC, 0, 1, true, false));
    s.ai[2].mood = MOOD_IDLE;
    readings_frame(&s);
    assert(!playing());
    assert(life_start(MANY_HANDS, 1, 0, true, false));
    strcpy(s.ai[1].status, "Working");
    readings_frame(&s);
    assert(!playing());
    // A fresh report may include old completions. Neither that baseline nor
    // a counter reset can score. One new receipt isn't a streak.
    s.wins[0] += 128;
    readings_frame(&s);
    assert(life.signals.winner < 0 && !life.signals.streak[0]);
    s.wins[0]++;
    readings_frame(&s);
    readings_frame(&s);
    assert(life.signals.streak[0] == 1 && life.signals.winner < 0);
    s.wins[0]++;
    s.ai[0].mood = MOOD_FINISHED;
    s.al_ai = 0;
    s.al_id = 490;
    s.al_ask = 0;
    strcpy(s.al_title, "Sample receipt");
    readings_frame(&s);
    office_tick();
    assert(life.signals.winner == 0 && !playing() && life.blocked);
    s.al_id = 0;
    readings_frame(&s);
    office_tick();
    assert(life.now.id == WIN_STREAK && life.now.detail == 2);
    record_beats(NULL, 47);
    check_pixels();
    assert(bond(0, 1)->kind == 1 && bond(0, 2)->kind == 1);
    for (int k = 0; k < 16; k++) office_tick();
    assert(life.signals.winner < 0 && !playing());
    s.wins[0] = 0;
    readings_frame(&s);
    assert(life.signals.streak[0] == 0);
    ms += 16000;
    s.wins[0]++;
    readings_frame(&s);
    assert(life.signals.streak[0] == 0);
    s = life_sample();
    sample_split(&s, 1, 2, "Sol", "Astra");
    readings_frame(&s);
    assert(life.signals.regulars == 1 && !life.signals.jobs && !life.signals.streak[1]);
    assert(!life_start(MANY_HANDS, 1, 0, true, false) && !life_start(SCHEME, 0, 2, true, false));
    ui_link(false);
    assert(!office_visible());
    puts("Work: real count, task age, idle peer, cap, receipt baselines, pending alert and guest-split checks OK.");
}

static void move_to(int x, int y, int cycles) {
    touch.point = (lv_point_t){x, y};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(cycles);
}
static void lift_finger(void) {
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(!command[0]);
}
static void check_life_touches(void) {
    state_t s;
    life_fixture(&s);
    scrapbook_t clean = life.memory;
    mischief_t history = *office_history();
    tap(165, 461, "");
    assert(life.panel == BONDS);
    tap(220, 178, "");
    assert(life.now.id == SHARE && life.now.a == 1 && life.now.b == 2 && rehearsing());
    tap(604, 462, "");
    assert(life.now.id == HANDSHAKE && rehearsing());
    record_beats(NULL, 52);
    assert(rehearsing());
    tap(48, 459, "");
    assert(life.now.t < 4);
    tap(171, 460, "");
    assert(life.panel == TITLES);
    tap(300, 29, "");
    assert(life.panel == COLLECTION);
    tap(595, 84, "");
    assert(life.panel == TITLES && life.section == 1);
    tap(92, 202, "");
    assert(life.now.id == INSPECTOR && rehearsing());
    assert(!memcmp(&history, office_history(), sizeof history));
    s.ai[1].mood = MOOD_WAITING;
    readings_frame(&s);
    assert(life.blocked && !life.panel && !playing());
    office_life(INSPECTOR);
    assert(!playing());
    s.ai[1].mood = MOOD_WORKING;
    readings_frame(&s);
    tap(166, 459, "");
    tap(505, 25, "");
    assert(life.panel == GUIDE);
    tap(699, 21, "");
    assert(!life.panel && !rehearsing());
    assert(!memcmp(&clean, &life.memory, sizeof clean));
    // Clearing a question re-arms the old prank delay, but no debts change.
    assert(!memcmp(history.owes, office_history()->owes, sizeof history.owes));
    tap(119, 56, "");
    tap(118, 52, "");
    tap(116, 50, "");
    assert(life.now.id == KNOCK && life.now.detail == 3 && office_visible());
    record_beats(NULL, 28);
    command[0] = 0;
    move_to(75, 54, 3);
    move_to(76, 110, 3);
    move_to(107, 251, 3);
    lift_finger();
    assert(life.now.id == TREAT && life.now.a == 0 && life.food_x == 53);
    record_beats(NULL, 35);
    move_to(122, 36, 23);
    assert(life.now.id == DOT && life.holding);
    move_to(248, 87, 5);
    move_to(634, 244, 17);
    assert(life.holding && life.laser_x == 317 && life.laser_y == 122);
    check_pixels();
    lift_finger();
    assert(!life.holding && office_visible());
    record_beats(NULL, 24);
    check_pixels();
    move_to(60, 47, 3);
    move_to(720, 67, 3);
    lift_finger();
    assert(office_current().kind == PLANE && office_current().from == 0 && office_current().to == 2);
    record_beats(NULL, 45);
    assert(!memcmp(&clean, &life.memory, sizeof clean));
    tap(400, 47, "");
    assert(office_current().kind == KEYBOARD_CAT);
    record_beats(NULL, 30);
    assert(life.cat_x > 0);
    tap(life.cat_x * 2, life.cat_y * 2, "");
    assert(life.purr && office_visible());
    tap(80, 462, "");
    hold_at(400, 42);
    assert(office_gallery()->page == 1);
    tap(738, 20, "");
    assert(!office_gallery()->page);
    assert(life_start(CAT_NAP, 1, 0, true, false));
    office_tick();
    record_beats(NULL, 23);
    tap(life.cat_x * 2, life.cat_y * 2, "");
    assert(life.purr && office_visible());
    assert(!memcmp(&life.memory, &clean, sizeof clean)); // No pet or clock farming.
    record_beats(NULL, 42);
    assert(favorite() == 1 && life.memory.affection[1] == 3);
    assert(life.memory.evidence[PAWS] > 0);
    // A guest taking over mid-swipe cannot be given an old target's plane.
    move_to(738, 56, 4);
    state_t split = s;
    sample_split(&split, 0, 2, "Opus", "Sonnet");
    readings_frame(&split);
    move_to(131, 52, 3);
    lift_finger();
    assert(office_visible() && !office_current().kind && !playing());
    readings_frame(&s);
    move_to(101, 37, 23);
    assert(life.holding);
    s.al_id = 49001;
    s.al_ask = 1;
    strcpy(s.al_title, "Question");
    readings_frame(&s);
    lift_finger();
    assert(!life.holding && !playing() && office_visible());
    s.al_id = 0;
    readings_frame(&s);
    tap(390, 130, "{\"cmd\":\"go\",\"key\":129}");
    command[0] = 0;
    assert(life_start(TAIL_STASH, 0, 1, true, false));
    office_close();
    office_open(&s);
    office_tick();
    assert(life.now.id == BUSTED && !life.now.natural);
    record_beats(NULL, 32);
    tap(164, 461, "");
    assert(life.panel == BONDS);
    ms += 90001;
    office_tick();
    assert(!life.panel && !rehearsing());
    check_pixels();
    ui_show(0);
    puts(
        "Terrarium: album, previews, hold, drag, swipe, escalating knocks, both kitten targets, caught and alerts OK.");
}
static uint32_t plate_readings(void) {
    // Animated glints on the vessels are allowed. Read the real values,
    // names and status strings along the bottom independent of those glints.
    uint32_t h = patch_hash(0, 364, 800, 22);
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < METER_COUNT; k++) h = h * 31 + number_hash(i, k);
    return h;
}
static void check_life_frames(void) {
    state_t s;
    life_fixture(&s);
    scrapbook_t clean = life.memory;
    int beats = 0;
    uint64_t total = 0;
    uint32_t hash = plate_readings();
    for (int id = SHARE; id < LIFE_COUNT; id++) {
        mischief_t original = *office_history();
        office_life(id);
        assert(rehearsing() && life.now.id == id && !life.now.natural);
        uint32_t poses[3];
        lv_refr_now(NULL);
        for (int i = 0; i < moments[id].duration; i++) {
            assert(life.now.t == i);
            updated_pixels = 0;
            lv_refr_now(NULL);
            total += updated_pixels;
            beats++;
            if (i % 9 == 2 || i == moments[id].impact) check_pixels();
            if (i == 3) poses[0] = patch_hash(0, 50, 800, 290);
            if (i == moments[id].impact) poses[1] = patch_hash(0, 50, 800, 290);
            if (i == moments[id].duration - 3) poses[2] = patch_hash(0, 50, 800, 290);
            assert(hash == plate_readings());
            duet_frame(NULL);
        }
        assert(poses[0] != poses[1] && poses[1] != poses[2]);
        assert(!memcmp(&life.memory, &clean, sizeof clean) && !memcmp(&original, office_history(), sizeof original));
        if (id % 2) {
            s.ai[1].mood = MOOD_WAITING;
            readings_frame(&s);
            assert(!playing() && life.blocked);
            s.ai[1].mood = MOOD_WORKING;
            readings_frame(&s);
        } else {
            office_sync(&s, true);
            assert(!playing());
            office_sync(&s, false);
        }
        assert(!life.panel && !playing());
        check_pixels();
    }
    assert(total / beats < 175000);
    // Any protected live data change preempts an actual scene before impact.
    for (int reason = 0; reason < 6; reason++) {
        state_t changed = s;
        assert(life_start(SHARE, 0, 1, true, false));
        record_beats(NULL, moments[SHARE].impact - 1);
        if (reason == 0) changed.ai[0].off = 1;
        if (reason == 1) changed.ai[1].mood = MOOD_ASLEEP;
        if (reason == 2) changed.ai[2].mood = MOOD_WAITING;
        if (reason == 3) changed.ai[0].mood = MOOD_FINISHED;
        if (reason == 4) sample_split(&changed, 1, 2, "Sol", "Astra");
        office_sync(&changed, reason == 5);
        assert(!playing());
        office_sync(&s, false);
        check_pixels();
        assert(!memcmp(&clean, &life.memory, sizeof clean));
    }
    assert(life_start(SHARE, 0, 1, true, false));
    record_beats(NULL, moments[SHARE].impact);
    assert(bond(0, 1)->kind == 1);
    office_close();
    office_open(&s);
    assert(bond(0, 1)->kind == 1 && !playing());
    check_pixels();
    ui_show(0);
    printf("Living office: %d scenes, %d beats, %llu pixels per beat. All previews isolated and redraws clean.\n",
           LIFE_COUNT - 1, beats, (unsigned long long)(total / beats));
}

// Optional long, deterministic run. Drive the actual panel scheduler and
// paint every beat. No direct scene or relationship setters in this run.
static void soak_life(void) {
    static const char *const dates[] = {"Wednesday 30 December", "Thursday 31 December", "Friday 1 January",
                                        "Saturday 2 January",    "Sunday 3 January",     "Monday 4 January",
                                        "Tuesday 5 January"};
    static const int hours[] = {6, 9, 12, 14, 17, 21, 3};
    state_t s;
    life_fixture(&s);
    int days = 7, events = 0, pets = 0, rare = 0, pranks = 0, streaks = 0, shields = 0, peace = 0;
    bool splits = getenv("FIELD04_SPLITS") != NULL;
    int seated = 0, calls = 0;
    int before = 0, observed[3] = {0};
    for (int day = 0; day < days; day++) {
        if (getenv("FIELD04_PLUS")) {
            s.plus = true;
            s.weather = day % 5;
            s.season = day % 4;
            s.build.status = day % 2 ? GH_PASS : GH_RUNNING;
            s.due = day % 3;
            for (int j = 0; j < AI_COUNT; j++) s.tasks[j].op = OP_READ + (day + j) % 4;
        }
        strcpy(s.date, dates[day]);
        if (day) {
            ui_show(0);
            ms += 22 * 3600000;
            if (day == 3 || day == 6) {
                life_init(71 + day); // power-cycle the local memory
                for (int j = 0; j < 3; j++) assert(life.memory.pair[j].meetings > 0);
                office_seed(126 + day);
            }
            ui_update(&s);
            ui_show(OFFICE_PAGE);
        }
        for (int i = 0; i < 65454; i++) {
            ms += 110;
            if (i % 30 == 0) {
                int mins = (i * 110) / 60000;
                snprintf(s.time, sizeof s.time, "%02d:%02d", (hours[day] + mins / 60) % 24, mins % 60);
                for (int j = 0; j < 3; j++) {
                    int working = ((i / 900 + 2 * j + day) % 5) < 3;
                    s.ai[j].mood = working ? MOOD_WORKING : MOOD_IDLE;
                    strcpy(s.ai[j].status, working ? (j == 1 ? "2 working" : "Working") : "Idle 4m");
                }
                if (i > 0 && i % 3000 == 0) s.wins[1]++;
                if (i % 4800 == 0 && i > 0) s.ai[2].mood = MOOD_WAITING;
                state_t shown = s;
                if (splits) {
                    // Each workday alternates a full house with model desks,
                    // keeping the guest identity while roles change chairs.
                    int period = (i / 3600) % 6;
                    if (period == 1) sample_split(&shown, 0, 2, "Opus", "Sonnet");
                    if (period == 3) sample_split(&shown, 2, 0, "Neon", "Carbon");
                    if (period == 5) sample_split(&shown, 0, 1, "Sonnet", day % 2 ? "Opus" : "Luna");
                }
                ui_update(&shown);
                if (life.blocked) assert(!playing() && !office_current().kind);
            }
            office_tick();
            if (i % 3000 == 0) check_pixels();
            if (life.now.id) {
                assert(life_valid() && !life.now.preview && !office_current().kind);
                if (!life.now.t) {
                    events++;
                    int id = life.now.id;
                    assert(id != before || id == WIN_STREAK);
                    before = id;
                    rare += id >= HEIST && id <= BLACKOUT;
                    pets += id >= CAT_WALK && id <= CAT_GIFT;
                    streaks += id == WIN_STREAK;
                    shields += id == SHIELD;
                    peace += id == PEACE;
                    if (life.now.guest) {
                        seated++;
                        const friendship_t *f = guest_bond(life.now.guest, partner_of(life.now));
                        if (id == SHIELD) assert(f->hits >= 2 && life.now.a == AI_CODEX);
                        if (id == HANDSHAKE) assert(f->bond >= 4);
                        if (id == PEACE)
                            assert(f->offender == 1 + (life.now.a == life.now.guest_seat ? PILOT : life.now.a));
                    } else {
                        if (id == SHIELD) assert(bond(life.now.a, life.now.b)->hits >= 2);
                        if (id == PEACE) assert(bond(life.now.a, life.now.b)->offender == life.now.a + 1);
                    }
                }
            }
            if (office_current().kind && !office_beat() && office_current().kind < GAG_COUNT) {
                if (social_visit(office_current())) calls++;
                else pranks++;
            }
        }
        office_life(0);
        lv_refr_now(NULL);
        char name[64];
        snprintf(name, sizeof name, "office-day-%d.raw", day + 1);
        FILE *f = fopen(name, "wb");
        assert(f);
        sky_write(f);
        fclose(f);
        tap(688, 22, "");
        assert(!life.panel);
        for (int j = 0; j < 3; j++) {
            friendship_t p = life.memory.pair[j];
            assert(p.meetings <= day + 1 && abs(p.bond) <= 12);
            observed[j] |= (p.bond <= -4 ? 1 : p.bond >= 4 ? 2 : 4);
        }
        printf("Day %d, bonds %d %d %d, favorite %d, writes %d\n", day + 1, life.memory.pair[0].bond,
               life.memory.pair[1].bond, life.memory.pair[2].bond, favorite(), life_writes());
        fflush(stdout);
    }
    printf(
        "Life soak: 14 office hours, %d events, %d pranks, %d rare, %d cat, %d streaks, %d shields, %d peace gifts, bonds %d/%d/%d.\n",
        events, pranks, rare, pets, streaks, shields, peace, observed[0], observed[1], observed[2]);
    assert(life_writes() <= 5 * days && events > 550 && rare > 5 && pets > 35 && pranks > 250 && peace > 1);
    printf("Guest encounters: %d seated scenes and %d social flights.\n", seated, calls);
    assert(calls && (splits ? seated > 50 : !seated));
}
