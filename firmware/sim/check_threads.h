// Exercise the actual LVGL event paths, including page changes and stale replies.
// Only fictitious names are used in exported previews.
static void check_threads(state_t s) {
    ui_show(0);
    s.browse = true;
    s.al_id = 0;
    for (int i = 0; i < AI_COUNT; i++) {
        s.ai[i].off = 0;
        s.ai[i].mood = MOOD_WORKING;
        strcpy(s.ai[i].status, i == AI_CODEX ? "6 working" : "Working");
    }
    ui_update(&s);
    ui_show(OFFICE_PAGE);
    save("desks.raw");
    tap(395, 233, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":0,\"id\":1}");
    assert(!office_visible());
    s.view = (thread_page_t){
        .agent = AI_CODEX, .token = 1, .active = 6, .recent = 3, .projects = 4, .count = 4,
        .rows = {{MOOD_WORKING, "Field Monitor", "Add a project view to the pixel office", "", "now"},
                 {MOOD_WORKING, "Field Monitor", "Check USB reconnects on the desk display", "CLI", "2m"},
                 {MOOD_WORKING, "Lunar Arcade", "Balance the cargo races and rewrite the post-race results screen for smaller displays", "", "3m"},
                 {MOOD_WORKING, "Star Atlas", "Compare the new telescope icons", "", "5m"}}
    };
    ui_update(&s);
    save("threads-active.raw");
    tap(270, 280, "");
    save("threads-title.raw");
    tap(82, 440, "");
    tap(737, 447, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":1,\"id\":2}");
    ui_update(&s);  // Deliberately replay page one with the previous token.
    tap(730, 444, "");
    s.view.page = 1;
    s.view.token = 2;
    s.view.count = 2;
    s.view.rows[0] = (thread_row_t){MOOD_WORKING, "Westward", "Rebuild the trail map", "", "5m"};
    s.view.rows[1] = (thread_row_t){MOOD_WORKING, "Westward", "Test the campfire animation", "", "8m"};
    ui_update(&s);
    save("threads-next.raw");
    tap(730, 444, "");  // last page
    tap(450, 440, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":0,\"id\":3}");
    tap(702, 48, "{\"cmd\":\"threads\",\"a\":1,\"tab\":1,\"p\":0,\"id\":4}");
    s.view.page = 0;
    s.view.tab = 1;
    s.view.token = 4;
    s.view.count = 3;
    s.view.projects = 2;
    s.view.rows[0] = (thread_row_t){MOOD_FINISHED, "Field Monitor", "Test the night display", "", "now"};
    s.view.rows[1] = (thread_row_t){MOOD_IDLE, "Lunar Arcade", "Make a new star chart", "CLI", "23m"};
    s.view.rows[2] = (thread_row_t){MOOD_ASLEEP, "Field Monitor", "Review status alerts", "", "8h"};
    ui_update(&s);
    save("threads-recent.raw");
    tap(87, 440, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(office_visible());
    tap(131, 394, "{\"cmd\":\"threads\",\"a\":0,\"tab\":0,\"p\":0,\"id\":5}");
    s.ai[0].mood = MOOD_WAITING;
    strcpy(s.ai[0].status, "Your turn");
    s.view = (thread_page_t){.agent = AI_CLAUDE, .token = 5, .active = 2, .recent = 4, .projects = 1, .count = 2,
                             .rows = {{MOOD_WAITING, "Lunar Arcade", "Choose a landing site", "Claude Code", "1m"},
                                      {MOOD_WORKING, "Claude Desktop", "Plan the first mission", "", "now"}}};
    ui_update(&s);
    save("threads-claude.raw");
    s.al_id = 71; s.al_ai = AI_CLAUDE; s.al_ask = 1;
    strcpy(s.al_title, "Choose a landing site");
    ui_update(&s);
    save("threads-alert.raw");
    tap(708, 48, "{\"cmd\":\"seen\",\"id\":71,\"open\":0}");
    s.al_id = 0;
    ui_update(&s);
    tap(99, 445, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(office_visible());
    tap(668, 256, "{\"cmd\":\"threads\",\"a\":2,\"tab\":0,\"p\":0,\"id\":6}");
    s.ai[2].mood = MOOD_IDLE;
    strcpy(s.ai[2].status, "Idle 8m");
    s.view = (thread_page_t){.agent = AI_GEMINI, .token = 6, .recent = 3};
    ui_update(&s);
    save("threads-empty.raw");
    s.ai[2].mood = MOOD_WORKING;
    s.view.active = s.view.count = s.view.projects = 2;
    s.view.rows[0] = (thread_row_t){MOOD_WORKING, "Orbit Lab", "Inspect satellite telemetry", "Antigravity", "now"};
    s.view.rows[1] = (thread_row_t){MOOD_WORKING, "Sky Guide", "Build the stargazing tools", "CLI", "4m"};
    ui_update(&s);
    save("threads-gemini.raw");
    tap(350, 134, "");
    s.view.active = s.view.count = 0;
    ui_update(&s);  // expanded thread finished, so one back tap must leave
    tap(85, 442, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(office_visible());
    tap(376, 450, "");
    assert(!office_visible());
    tap(69, 103, "{\"cmd\":\"threads\",\"a\":0,\"tab\":0,\"p\":0,\"id\":7}");
    tap(80, 442, "{\"cmd\":\"threads\",\"a\":-1}");
    tap(169, 237, "{\"cmd\":\"app\",\"name\":\"Claude\"}");
    tap(308, 445, "");
    s.n_ses = 1;
    s.ses[0].ai = AI_CODEX;
    ui_update(&s);
    tap(33, 72, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":0,\"id\":8}");
    tap(92, 442, "{\"cmd\":\"threads\",\"a\":-1}");
    tap(116, 72, "{\"cmd\":\"open\",\"i\":0}");
    ui_show(0);
    s.ai[0].off = s.ai[2].off = 1;
    ui_update(&s);
    run(4); // allow the lane to resize for the single-agent layout
    tap(140, 120, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":0,\"id\":9}");
    ui_link(false);
    assert(!ui_inspect(AI_CODEX));
    ui_update(&s);
    ui_show(OFFICE_PAGE);
    tap(128, 250, ""); // no invisible seat
    assert(!office_visible());
    ui_show(OFFICE_PAGE);
    tap(400, 388, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":0,\"id\":10}");
    ms += 91000; run(4);
    assert(office_visible()); // no titles left unattended
    tap(400, 461, "");
    puts("Thread views: avatars, plaques, page tokens, alerts, back, empty, link loss and timeout OK.");
}
