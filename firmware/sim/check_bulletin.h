// The four new views and real pointer events, using only sample metadata.
#include "../src/bulletin.h"
static void record_tools(const char *name) {
    if (!getenv("FIELD04_TOOLS")) return;
    FILE *stream = fopen(name, "wb");
    assert(stream);
    record_beats(stream, 28);
    if (fclose(stream)) abort();
}
static void check_bulletin(state_t s) {
    s.browse = s.work = s.plus = true;
    s.al_id = 0;
    s.due = 5;
    s.season = 0;
    s.weather = 2;
    strcpy(s.time, "18:20");
    s.wins[0] = 5;
    s.wins[1] = 58;
    s.wins[2] = 22;
    s.ai[0] = (ai_t){MOOD_WORKING, 189, 400, 35, 61, "Working", "Opus", "1h 35m", "3d 17h", ""};
    s.ai[1] = (ai_t){MOOD_WORKING, 79, 258, 78, 42, "Working", "GPT Codex", "2h 17m", "4d 2h", ""};
    s.ai[2] = (ai_t){MOOD_WORKING, 69, 180, 42, 21, "Working", "Gemini", "2h 5m", "1d 5h", ""};
    s.tasks[0] = (task_t){101, "Lunar Arcade", "Check the cargo notes", "6m", OP_READ};
    s.tasks[1] = (task_t){102, "Moon Harbor", "Tune the salvage rewards", "12m", OP_WRITE};
    s.tasks[2] = (task_t){103, "Sky Guide", "Check the battery saver", "4m", OP_TEST};
    s.build =
        (build_t){GH_RUNNING, 422, 27, 3, 5, "moon-harbor", "main", "Build and publish the game",
                  "deploy-pages", "ac560a4"};
    s.paper[0] = (paper_t){"2026-12-30", {"Moon Harbor", "Sky Guide"}, {2, 11, 4}, {2, 8, 4}, {10, 4}, 8};
    s.paper[1] = (paper_t){"2026-12-29", {"Lunar Arcade", "Moon Harbor"}, {4, 3, 0}, {0, 4, 0}, {5, 2}, 12};
    ui_show(0);
    ui_update(&s);
    save("plus-dashboard.raw");
    tap(494, 20, "");
    assert(office_visible());
    office_sky_time(46);
    run(12);
    save("plus-office.raw");
    record_tools("work-tools.rgb565");
    check_pixels();
    assert(office_cat_age() == 2 && life.cat_x > 0 && life.weather == SNOW);
    tap(2 * life.cat_x, 2 * life.cat_y, "");
    assert(life.purr && office_visible());
    tap(234, 46, "");
    assert(life.now.id == KNOCK);
    record_beats(NULL, 30);
    tap(165, 461, "");
    assert(life.panel == BONDS && !bulletin_visible());
    tap(699, 21, "");
    assert(!life.panel);
    tap(384, 123, "{\"cmd\":\"go\",\"key\":102}");
    tap(75, 35, "");
    assert(bulletin_visible() && !office_visible());
    save("plus-build.raw");
    tap(490, 405, "{\"cmd\":\"build\",\"key\":422}");
    tap(545, 34, "");
    save("plus-workshop.raw");
    tap(715, 423, "");
    run(10);
    save("plus-preview.raw");
    uint32_t preview_hash = patch_hash(0, 117, 800, 266);
    run(16);
    assert(preview_hash != patch_hash(0, 117, 800, 266));
    tap(712, 451, "");
    run(12);
    save("plus-preview2.raw");
    tap(74, 451, "");
    assert(!office_visible());
    tap(702, 153, "{\"cmd\":\"style\",\"a\":0,\"style\":1}");
    s.styles[0] = 1;
    ui_update(&s);
    tap(702, 153, "{\"cmd\":\"style\",\"a\":0,\"style\":2}");
    tap(706, 31, "");
    run(40);
    save("plus-news.raw");
    tap(655, 450, "");
    run(36);
    save("plus-yesterday.raw");
    tap(75, 24, "");
    assert(office_visible());
    s.build.status = GH_FAIL;
    s.build.key = 423;
    s.tasks[0].op = OP_SEARCH;
    s.tasks[1].op = OP_FAILED;
    s.ai[1].mood = MOOD_IDLE;
    strcpy(s.tasks[1].elapsed, "Failed");
    s.tasks[2].op = OP_ASK;
    s.ai[2].mood = MOOD_WAITING;
    strcpy(s.tasks[2].elapsed, "Ask");
    ui_update(&s);
    run(10);
    save("plus-help.raw");
    record_tools("work-alerts.rgb565");
    check_pixels();
    tap(80, 42, "{\"cmd\":\"build\",\"key\":423}");
    int token = list_request(707, 48, "{\"cmd\":\"attention\",\"p\":0,\"id\":");
    assert(token > 0 && bulletin_visible());
    s.view = (thread_page_t){
        .agent = REVIEW_LIST,
        .token = token,
        .active = 5,
        .count = 4,
        .rows = {
            {MOOD_WAITING, "Sky Guide", "Select the next mission", "Claude", "4m", 810, 0, true, false, DUE_ASK},
            {MOOD_IDLE, "Moon Harbor", "Check the new pilot animations", "Codex", "9m", 811, 1, true, false, DUE_FAIL},
            {0, "moon-harbor", "deploy-pages", "GitHub", "Open", 423, 0, false, false, DUE_BUILD},
            {MOOD_WORKING, "Lunar Arcade", "Build the Windows package", "Codex", "11m", 812, 1, true, false,
             DUE_QUIET}}};
    ui_update(&s);
    save("plus-review.raw");
    tap(215, 142, "{\"cmd\":\"go\",\"key\":810}");
    tap(231, 223, "{\"cmd\":\"go\",\"key\":811}");
    tap(215, 293, "{\"cmd\":\"build\",\"key\":423}");
    // An update between a press and a release must never open another task.
    command[0] = 0;
    touch.point = (lv_point_t){220, 144};
    touch.state = LV_INDEV_STATE_PRESSED;
    run(4);
    s.view.rows[0].key = 820;
    ui_update(&s);
    touch.state = LV_INDEV_STATE_RELEASED;
    run(4);
    assert(!command[0]);
    int next = list_request(709, 444, "{\"cmd\":\"attention\",\"p\":1,\"id\":");
    assert(next != token);
    ui_update(&s);
    tap(215, 143, "");
    s.view.page = 1;
    s.view.token = next;
    s.view.count = 1;
    s.view.rows[0] = (thread_row_t){0, "Codex", "5-hour limit at 92%", "Usage", "View", 0, 1, false, false, DUE_LIMIT};
    ui_update(&s);
    save("plus-limits.raw");
    tap(219, 143, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(!bulletin_visible());
    tap(77, 33, "");
    assert(office_visible());
    s.ai[1].mood = s.ai[2].mood = MOOD_WORKING;
    s.tasks[1].op = OP_WRITE;
    s.tasks[2].op = OP_TEST;
    strcpy(s.tasks[1].elapsed, "12m");
    strcpy(s.tasks[2].elapsed, "4m");
    s.due = 0;
    s.build.status = GH_PASS;
    ui_update(&s);
    tap(701, 45, "");
    assert(bulletin_visible());
    ui_link(false);
    assert(!bulletin_visible() && !office_visible());
    ui_update(&s);
    int empty = list_request(261, 22, "{\"cmd\":\"attention\",\"p\":0,\"id\":");
    s.view = (thread_page_t){.agent = REVIEW_LIST, .token = empty};
    ui_update(&s);
    save("plus-clear.raw");
    tap(379, 30, "{\"cmd\":\"threads\",\"a\":-1}");
    save("plus-passed.raw");
    ui_show(OFFICE_PAGE);
    for (int w = 0; w <= 4; w++) {
        s.season = w % 4;
        s.weather = w;
        s.styles[1] = w + 1;
        s.wins[1] = 115;
        if (w == 4) s.styles[1] = 6;
        ui_update(&s);
        assert(office_cat_age() == 3);
        if (w == 1) assert(life.weather == RAIN || life.weather == THUNDER);
        else assert(life.weather == (w == 2 ? SNOW : w == 4 ? LEAVES : STILL));
        office_sky_time(45 + 135 * w);
        record_beats(NULL, 8);
        check_pixels();
        char out[40];
        snprintf(out, sizeof out, "plus-season-%d.raw", w);
        save(out);
    }
    command[0] = 0;
    office_direct((prank_t)PAIR(PLANE, 0, 1));
    assert(office_current().kind == PLANE);
    record_beats(NULL, prank_duration(office_current()) + 3);
    assert(strstr(command, "\"evt\":\"prank\""));
    check_pixels();
    ui_show(BUILD_PAGE);
    assert(bulletin_visible());
    run(3230);
    assert(!bulletin_visible());
    // Reading Daily from the tab bar suppresses a second delivery that evening.
    assert(!bulletin_evening_due());
    strcpy(s.paper[0].date, "2026-12-31");
    strcpy(s.time, "17:59");
    ui_update(&s);
    assert(!bulletin_evening_due());
    strcpy(s.time, "22:00");
    ui_update(&s);
    assert(!bulletin_evening_due());
    strcpy(s.time, "18:00");
    ui_update(&s);
    assert(bulletin_evening_due());
    ui_show(OFFICE_PAGE);
    ms += 180001;
    run(4);
    assert(office_visible()); // Active jobs.
    for (int i = 0; i < 3; i++) {
        s.ai[i].mood = MOOD_IDLE;
        s.tasks[i] = (task_t){0};
    }
    s.ai[0].mood = MOOD_WAITING;
    ui_update(&s);
    run(5);
    assert(office_visible() && bulletin_evening_due()); // Still waiting on a question.
    s.ai[0].mood = MOOD_IDLE;
    ui_update(&s);
    run(6);
    assert(bulletin_visible() && !bulletin_evening_due());
    run(670);
    assert(bulletin_visible());
    run(60);
    assert(office_visible());
    ms += 180001;
    run(5);
    assert(office_visible()); // No second printing.
    ui_show(0);
    puts("Office 1.17: work tools, builds, styles, daily editions, review paging, stale taps, weather and prank "
         "reports OK.");
}
