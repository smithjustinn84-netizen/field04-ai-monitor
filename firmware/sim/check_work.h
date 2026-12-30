// Exercise the display's live work controls using only fictional projects.
#include "../src/rewards.h"
static int list_request(int x, int y, const char *prefix) {
    const char *msg = touch_command(x, y);
    if (strncmp(msg, prefix, strlen(prefix))) fprintf(stderr, "Wanted %s, got %s\n", prefix, msg);
    assert(!strncmp(msg, prefix, strlen(prefix)));
    return atoi(msg + strlen(prefix));
}
static void check_work(state_t s) {
    ui_show(0);
    s.browse = s.work = true;
    s.unread = 3;
    s.wins[0] = 5; s.wins[1] = 108; s.wins[2] = 21;
    s.ai[0] = (ai_t){MOOD_WORKING, 189, 400, 35, 61, "Working", "Opus 5.6", "1h 35m", "3d 17h", "", 0, 51, -2750};
    s.ai[1] = (ai_t){MOOD_WORKING, 79, 258, 78, 42, "2 working", "GPT Codex", "2h 17m", "4d 2h", "", 0, -46, 100};
    s.ai[2] = (ai_t){MOOD_IDLE, 46, 100, -1, 24, "Idle 4m", "Astra", "", "2d 9h", "", 0, 0, 36};
    s.n_ses = 5;
    s.ses[0] = (ses_t){AI_CLAUDE, MOOD_WORKING, 47, 189, "Balance the cargo races", "Opus 5.6 · Lunar Arcade", "now", 123};
    s.ses[1] = (ses_t){AI_CODEX, MOOD_WORKING, 31, 79, "Tune the salvage rewards", "GPT Codex · Moon Harbor", "now", 129};
    s.ses[2] = (ses_t){AI_CODEX, MOOD_WORKING, 11, 28, "Plot the comet's orbit", "GPT Codex · Sky Guide", "1m", 130};
    s.ses[3] = (ses_t){AI_CODEX, MOOD_IDLE, 28, 72, "Playtest the new flank route", "GPT Codex · Moon Harbor", "2m", 133};
    s.ses[4] = (ses_t){AI_GEMINI, MOOD_IDLE, 46, 46, "Compare color themes", "Astra · 134 steps", "4m", 135};
    s.tasks[0] = (task_t){123, "Lunar Arcade", "Balance the cargo races", "6m"};
    s.tasks[1] = (task_t){129, "Moon Harbor", "Tune the salvage rewards", "12m"};
    strcpy(s.time, "18:20");
    for (int i = 0; i < 120; i++) {
        ms += 1000;
        s.cpu = 8 + (i * 7 % 23) + (i > 60 && i < 80 ? 45 : 0);
        ui_update(&s);
    }
    s.cpu = 12; ui_update(&s); run(12);
    save("work-ai.raw");
    ui_show(1); save("work-sessions.raw");
    ui_show(2); save("work-mac.raw");
    ui_show(3); save("work-controls.raw");
    ui_show(0); run(4);
    uint32_t dashboard = patch_hash(0, 60, 800, 355);
    tap(388, 22, "");
    save("forecast.raw");
    uint32_t forecast = patch_hash(0, 60, 800, 355);
    assert(forecast != dashboard);
    tap(690, 31, "");
    save("awards.raw");
    tap(77, 33, "");
    tap(410, 257, "");
    save("forecast-meter.raw");
    assert(forecast == patch_hash(0, 60, 800, 355));
    tap(77, 33, "");
    tap(697, 445, ""); tap(520, 380, "");
    ui_show(0); save("work-focus.raw");
    tap(385, 20, ""); tap(520, 380, ""); // Stop focus from Controls.
    tap(300, 444, "");
    tap(117, 72, "{\"cmd\":\"go\",\"key\":123}");
    // The session under a finger changes. Never open the replacement.
    command[0] = 0;
    touch.point = (lv_point_t){139, 73};
    touch.state = LV_INDEV_STATE_PRESSED; run(4);
    s.ses[0].key = 134; ui_update(&s);
    touch.state = LV_INDEV_STATE_RELEASED; run(4);
    assert(!command[0]);
    tap(501, 25, "");
    assert(office_visible());
    save("work-office.raw");
    for (int k = 0; k < REWARD_COUNT; k++) {
        assert(reward_level(milestones[k] - 1) == k);
        assert(reward_level(milestones[k]) == k + 1);
        state_t earned = s;
        for (int i = 0; i < AI_COUNT; i++) earned.wins[i] = milestones[k];
        readings_frame(&earned);
        check_pixels();
    }
    readings_frame(&s);
    uint32_t bubble = patch_hash(300, 101, 200, 48);
    office_direct((prank_t)PAIR(PLANE, 0, 1));
    record_beats(NULL, 12); check_pixels();
    assert(bubble != patch_hash(300, 101, 200, 48));
    record_beats(NULL, 40); check_pixels();
    assert(bubble == patch_hash(300, 101, 200, 48));
    // A visit hides the bubbles but must keep receiving new work and awards.
    hold_at(84, 461);
    prank_t flight = office_current();
    assert(flight.rider && !office_gallery()->page);
    record_beats(NULL, ARRIVE + 4);
    state_t during = s;
    during.tasks[1] = (task_t){177, "Sky Guide", "Schedule a telescope test", "2m"};
    during.wins[2] = 50;
    during.unread++;
    readings_frame(&during);
    assert(office_current().rider == flight.rider);
    check_pixels();
    save("work-flyby.raw");
    record_beats(NULL, prank_duration(flight) - office_beat());
    assert(!office_current().kind);
    check_pixels();
    tap(373, 123, "{\"cmd\":\"go\",\"key\":177}");
    readings_frame(&s);
    assert(bubble == patch_hash(300, 101, 200, 48));
    state_t split = s;
    sample_split(&split, 1, 2, "Neon", "Astra");
    split.tasks[2] = (task_t){175, "Sky Guide", "Plot the comet's orbit", "4m"};
    readings_frame(&split); save("work-guest.raw"); check_pixels();
    tap(689, 126, "{\"cmd\":\"go\",\"key\":175}");
    readings_frame(&s); check_pixels();
    tap(373, 123, "{\"cmd\":\"go\",\"key\":129}");
    command[0] = 0;
    touch.point = (lv_point_t){390, 130};
    touch.state = LV_INDEV_STATE_PRESSED; run(4);
    s.tasks[1].key = 130; ui_update(&s);
    touch.state = LV_INDEV_STATE_RELEASED; run(4);
    assert(!command[0]);
    s.ai[2].mood = MOOD_WAITING;
    strcpy(s.ai[2].status, "Your turn");
    s.tasks[2] = (task_t){131, "A very long project name here", "Pick one of the three rewards for the winner", "Ask"};
    ui_update(&s);
    save("work-busy.raw");
    s.al_id = 60; s.al_ai = AI_CODEX;
    strcpy(s.al_title, "Playtest the new flank route");
    readings_frame(&s);
    command[0] = 0;
    touch.point = (lv_point_t){365, 37};
    touch.state = LV_INDEV_STATE_PRESSED; run(4);
    s.al_id = 61; readings_frame(&s);
    touch.state = LV_INDEV_STATE_RELEASED; run(4);
    assert(!command[0]);
    tap(356, 42, "{\"cmd\":\"seen\",\"id\":61,\"open\":1}");
    s.al_id = 0; readings_frame(&s);
    tap(690, 126, "{\"cmd\":\"go\",\"key\":131}");
    tap(250, 460, "");
    assert(!office_visible());
    save("office-awards.raw");
    tap(86, 39, "");
    assert(office_visible());
    int token = list_request(524, 458, "{\"cmd\":\"inbox\",\"tab\":0,\"p\":0,\"id\":");
    assert(token > 0 && !office_visible());
    s.view = (thread_page_t){
        .agent = AI_COUNT, .token = token, .active = 9, .recent = 3, .through = 44, .count = 4,
        .rows = {{MOOD_FINISHED, "Moon Harbor", "Playtest the new flank route", "Codex", "2m", 701, AI_CODEX, true, true},
                 {MOOD_FINISHED, "Lunar Arcade", "Export the cargo ship animations", "Claude", "14m", 702, AI_CLAUDE, true, true},
                 {MOOD_FINISHED, "Field Monitor", "Check idle mode on battery power", "Gemini", "38m", 703, AI_GEMINI, false, true},
                 {MOOD_FINISHED, "Moon Harbor", "Balance mission rewards", "Codex", "1h", 704, AI_CODEX, true, false}}
    };
    ui_update(&s); save("inbox.raw");
    tap(110, 120, ""); save("inbox-detail.raw");
    tap(700, 440, "{\"cmd\":\"go\",\"key\":701}");
    tap(449, 445, "{\"cmd\":\"read\",\"key\":701}");
    s.view.rows[0].unread = false; s.view.recent--; ui_update(&s);
    tap(449, 445, "");
    tap(90, 440, "");
    tap(127, 275, ""); save("inbox-fallback.raw");
    tap(658, 451, "{\"cmd\":\"go\",\"key\":703}");
    tap(90, 441, "");
    tap(297, 447, "{\"cmd\":\"read\",\"through\":44}");
    token = list_request(721, 446, "{\"cmd\":\"inbox\",\"tab\":0,\"p\":1,\"id\":");
    ui_update(&s); // stale page
    tap(279, 445, "");
    s.view.token = token; s.view.page = 1; ui_update(&s);
    token = list_request(691, 48, "{\"cmd\":\"inbox\",\"tab\":1,\"p\":0,\"id\":");
    s.view.token = token; s.view.tab = 1; s.view.page = 0; s.view.count = s.view.recent = s.unread = 0;
    ui_update(&s); save("inbox-empty.raw");
    tap(90, 443, "{\"cmd\":\"threads\",\"a\":-1}");
    assert(office_visible());
    tap(389, 462, "");
    assert(!office_visible());
    token = list_request(633, 25, "{\"cmd\":\"inbox\",\"tab\":0,\"p\":0,\"id\":");
    s.view.token = token; s.view.tab = 0; s.view.active = 0;
    ui_update(&s); save("inbox-first.raw");
    ms += 91000; run(4);
    assert(!strcmp(command, "{\"cmd\":\"threads\",\"a\":-1}"));
    ui_show(0);
    token = list_request(326, 107, "{\"cmd\":\"threads\",\"a\":1,\"tab\":0,\"p\":0,\"id\":");
    s.view = (thread_page_t){.agent = 1, .token = token, .active = 1, .projects = 1, .count = 1,
        .rows = {{MOOD_WORKING, "Moon Harbor", "Tune the salvage rewards", "Codex", "now", 130, 1, true}}};
    ui_update(&s);
    tap(146, 132, ""); save("thread-open.raw");
    tap(698, 447, "{\"cmd\":\"go\",\"key\":130}");
    ui_link(false);
    ui_update(&s); ui_show(0);
    s.ai[0].off = s.ai[2].off = 1;
    s.ai[1].h5f = s.ai[1].wkf = 0;
    ui_update(&s);
    tap(386, 25, ""); save("forecast-solo.raw");
    ui_link(false);
    ui_update(&s); ui_show(0);
    puts("Work: session, bubble and detail taps, stale presses, forecasts, awards, inbox paging, receipts and timeouts OK.");
}
