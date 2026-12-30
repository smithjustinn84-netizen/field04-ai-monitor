// The four FIELD-04 office views share a navigation strip. Only the attention
// list asks the bridge for extra thread data. Every exit ends that request.
#include "bulletin.h"
#include "decor.h"
#include "office.h"
#include "rewards.h"
#include "widgets.h"
#include <stdio.h>
#include <string.h>

static const state_t *s;
static void (*send_line)(const char *);
static void (*leave)(bool);
static lv_obj_t *pane, *tabs[4], *pages[4];
static int current, frame, issue;
static bool auto_paper;
static struct {
    lv_obj_t *panel, *canvas, *label[AI_COUNT];
    int group;
    uint32_t tick;
} demo;
static int pressed_key, pressed_kind;
static struct {
    lv_obj_t *summary, *empty, *next, *previous, *number;
    struct {
        lv_obj_t *card, *project, *task, *label, *age, *stripe;
        int reason, key;
    } row[THREAD_ROWS];
    int token, page, pages;
    uint32_t sent, received;
    bool ready;
} due;

typedef struct {
    lv_obj_t *obj;
    uint16_t *buf;
    int width, height, scale;
} sprite_t;
static sprite_t *drawing;
static struct {
    lv_obj_t *repo, *branch, *flow, *state, *job, *progress, *bar, *open, *detail, *light;
    sprite_t server;
} ci;
static struct {
    lv_obj_t *style[3], *next[3], *wins[3], *age, *stage;
    sprite_t item[3], cat;
} styles;
static struct {
    lv_obj_t *sheet, *date, *headline, *subject[2], *count[2], *activity[3], *bars[3];
    lv_obj_t *award[3], *mischief, *other, *edition;
    sprite_t print;
} daily;

static void make_sprite(sprite_t *art, lv_obj_t *p, int x, int y, int w, int h, int scale) {
    art->width = w * scale;
    art->height = h * scale;
    art->scale = scale;
    art->buf = lv_malloc(art->width * art->height * sizeof(uint16_t));
    art->obj = lv_canvas_create(p);
    lv_canvas_set_buffer(art->obj, art->buf, art->width, art->height, LV_COLOR_FORMAT_RGB565);
    lv_obj_set_pos(art->obj, x, y);
    lv_obj_remove_flag(art->obj, LV_OBJ_FLAG_CLICKABLE);
}
static void block(int x, int y, int w, int h, unsigned color) {
    int k = drawing->scale;
    int last = LV_MIN((x + w) * k, drawing->width), bottom = LV_MIN((y + h) * k, drawing->height);
    uint16_t value = ((color >> 8) & 0xf800) | ((color >> 5) & 0x7e0) | ((color >> 3) & 31);
    for (int j = LV_MAX(0, y * k); j < bottom; j++) {
        uint16_t *line = drawing->buf + j * drawing->width;
        for (int i = LV_MAX(0, x * k); i < last; i++) line[i] = value;
    }
}
static void canvas(sprite_t *art, unsigned bg) {
    drawing = art;
    block(0, 0, art->width, art->height, bg);
    lv_obj_invalidate(art->obj);
}

static void ask(void) {
    char msg[72];
    snprintf(msg, sizeof msg, "{\"cmd\":\"attention\",\"p\":%d,\"id\":%d}", due.page, due.token);
    send_line(msg);
    due.sent = lv_tick_get();
}
static void load_list(int page) {
    due.token = due.token % 65535 + 1;
    due.ready = false;
    due.page = page;
    for (int i = 0; i < THREAD_ROWS; i++) show(due.row[i].card, false);
    show(due.previous, false);
    show(due.next, false);
    show(due.number, false);
    set(due.empty, "Checking with the bridge…");
    show(due.empty, true);
    ask();
}
static void change_page(lv_event_t *e) {
    int delta = (intptr_t)lv_event_get_user_data(e);
    int n = due.page + delta;
    if (due.ready && n >= 0 && n < due.pages) load_list(n);
}
static void inspect(lv_event_t *e) {
    int i = (intptr_t)lv_event_get_user_data(e);
    if (!due.ready || current != ATTENTION_PAGE) return;
    int kind = due.row[i].reason, key = due.row[i].key;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
        pressed_key = key;
        pressed_kind = kind;
        return;
    }
    if (!kind || pressed_key != key || pressed_kind != kind) return;
    if (kind == DUE_LIMIT)
        leave(true);
    else if (kind == DUE_BUILD)
        ui_open_build(key);
    else
        ui_open_task(key);
}
static void build_list(lv_obj_t *p) {
    text(p, 22, 6, 425, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "Needs attention");
    due.summary = text(p, 442, 12, 332, &font_16, C_DIM, LV_TEXT_ALIGN_RIGHT, "");
    for (int i = 0; i < THREAD_ROWS; i++) {
        lv_obj_t *r = due.row[i].card = fill(p, 16, 48 + i * 76, 768, 70, C_CARD, 8);
        lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(r, H(C_BTN), LV_STATE_PRESSED);
        lv_obj_add_event_cb(r, inspect, LV_EVENT_PRESSED, (void *)(intptr_t)i);
        lv_obj_add_event_cb(r, inspect, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        due.row[i].stripe = fill(r, 0, 9, 5, 52, C_MAC, 2);
        due.row[i].project = text(r, 20, 9, 533, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
        due.row[i].task = text(r, 20, 33, 552, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        due.row[i].label = text(r, 570, 9, 158, &font_20, C_WAIT, LV_TEXT_ALIGN_RIGHT, "");
        due.row[i].age = text(r, 570, 38, 158, &font_16, C_DIM, LV_TEXT_ALIGN_RIGHT, "");
        text(r, 740, 22, 20, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, ">");
    }
    due.empty = text(p, 22, 153, 756, &font_20, 0x73eac2, LV_TEXT_ALIGN_CENTER, "");
    lv_label_set_long_mode(due.empty, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_height(due.empty, 82);
    due.previous = button(p, 18, 358, 174, 46, "< Previous", &font_20, change_page, (void *)(intptr_t)-1);
    due.next = button(p, 608, 358, 174, 46, "Next >", &font_20, change_page, (void *)1);
    due.number = text(p, 201, 370, 398, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
}
static void draw_list(void) {
    char b[128];
    const thread_page_t *v = &s->view;
    snprintf(b, sizeof b, "%d item%s", s->due, s->due == 1 ? "" : "s");
    set(due.summary, b);
    if (v->agent != REVIEW_LIST || v->token != due.token) return;
    due.received = lv_tick_get();
    due.ready = true;
    due.page = v->page;
    due.pages = LV_MAX(1, (v->active + THREAD_ROWS - 1) / THREAD_ROWS);
    show(due.empty, !v->count);
    set(due.empty, "All caught up\nQuestions, failures, quiet tasks and limit warnings appear here.");
    static const char *const labels[] = {"", "Your turn", "Failed", "Build failed", "Quiet", "Limit"};
    static const unsigned colors[] = {C_DIM, C_WAIT, 0xff917b, 0xff917b, C_MAC, 0xffc575};
    for (int i = 0; i < THREAD_ROWS; i++) {
        show(due.row[i].card, i < v->count);
        due.row[i].reason = DUE_NONE;
        if (i >= v->count) continue;
        const thread_row_t *item = &v->rows[i];
        int kind = LV_CLAMP(0, item->reason, DUE_LIMIT);
        due.row[i].reason = kind;
        due.row[i].key = item->key;
        snprintf(b, sizeof b, "%s%s%s", item->project, strcmp(item->project, item->source) ? "  ·  " : "",
                 strcmp(item->project, item->source) ? item->source : "");
        set(due.row[i].project, b);
        set(due.row[i].task, item->title);
        set(due.row[i].label, labels[kind]);
        tint(due.row[i].label, colors[kind]);
        lv_obj_set_style_bg_color(due.row[i].stripe, H(colors[kind]), 0);
        if (kind == DUE_QUIET)
            snprintf(b, sizeof b, "%s since activity", item->age);
        else if (kind == DUE_LIMIT)
            strcpy(b, "Forecast");
        else if (kind == DUE_BUILD)
            strcpy(b, "Open run");
        else
            snprintf(b, sizeof b, "%s  ·  %s", item->age, item->exact ? "Thread" : "App");
        set(due.row[i].age, b);
    }
    show(due.previous, due.page > 0);
    show(due.next, due.page + 1 < due.pages);
    show(due.number, true);
    if (due.pages > 1)
        snprintf(b, sizeof b, "%d of %d", due.page + 1, due.pages);
    else
        strcpy(b, v->count ? "Tap an item to investigate" : "");
    set(due.number, b);
}

static void open_run(lv_event_t *e) {
    if (lv_event_get_code(e) == LV_EVENT_PRESSED)
        pressed_key = s->build.key;
    else if (pressed_key == s->build.key)
        ui_open_build(pressed_key);
}
static void build_ci(lv_obj_t *p) {
    text(p, 22, 7, 415, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "GitHub Actions");
    ci.detail = text(p, 420, 15, 355, &font_16, C_DIM, LV_TEXT_ALIGN_RIGHT, "");
    lv_obj_t *badge = fill(p, 16, 58, 232, 336, C_CARD, 12);
    make_sprite(&ci.server, badge, 46, 43, 28, 30, 5);
    ci.state = text(badge, 8, 211, 216, &font_28, C_TEXT, LV_TEXT_ALIGN_CENTER, "");
    ci.branch = text(badge, 12, 264, 208, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
    ci.light = fill(badge, 50, 304, 132, 4, C_MAC, 2);
    lv_obj_t *panel = fill(p, 258, 58, 526, 336, C_CARD, 12);
    ci.repo = text(panel, 22, 22, 482, &font_20, C_MAC, LV_TEXT_ALIGN_LEFT, "");
    ci.flow = text(panel, 22, 59, 482, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    lv_obj_set_height(ci.flow, 72);
    lv_label_set_long_mode(ci.flow, LV_LABEL_LONG_MODE_WRAP);
    ci.job = text(panel, 22, 143, 482, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    fill(panel, 22, 188, 482, 12, C_TRACK, 4);
    ci.bar = fill(panel, 22, 188, 0, 12, C_MAC, 4);
    ci.progress = text(panel, 22, 214, 482, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    ci.open = button(panel, 22, 254, 482, 60, "Open run", &font_20, open_run, NULL);
    lv_obj_add_event_cb(ci.open, open_run, LV_EVENT_PRESSED, NULL);
}
static void draw_ci(void) {
    const build_t *r = &s->build;
    static const char *const states[] = {"Off",    "Checking", "Running", "Passed",
                                         "Failed", "Stopped",  "Offline", "No runs"};
    int st = LV_CLAMP(0, r->status, GH_EMPTY);
    unsigned color = st == GH_PASS ? ACC[1] : st == GH_FAIL ? 0xff897d : st == GH_RUNNING ? C_WAIT : C_DIM;
    char b[104] = "";
    if (r->number) snprintf(b, sizeof b, "Run #%d  ·  %s", r->number, r->sha);
    set(ci.detail, b);
    set(ci.state, states[st]);
    tint(ci.state, color);
    lv_obj_set_style_bg_color(ci.light, H(color), 0);
    set(ci.branch, r->branch);
    set(ci.repo, r->repo[0] ? r->repo : "Build monitor");
    set(ci.flow, r->flow[0]         ? r->flow
                 : st == GH_OFF     ? "Choose a repository on your computer"
                 : st == GH_EMPTY   ? "No runs on this branch"
                 : st == GH_OFFLINE ? "GitHub is unavailable"
                                    : "Checking the latest run…");
    set(ci.job, r->job[0]          ? r->job
                : st == GH_PASS    ? "Workflow completed"
                : st == GH_RUNNING ? "Waiting for the next job"
                : st == GH_OFF     ? "Set github in config.json"
                : st == GH_OFFLINE ? "Check gh sign-in and repository access"
                                   : "");
    int fill_width = r->total > 0 ? (int)(482LL * r->done / r->total) : st == GH_PASS ? 482 : 0;
    lv_obj_set_width(ci.bar, LV_CLAMP(0, fill_width, 482));
    lv_obj_set_style_bg_color(ci.bar, H(color), 0);
    if (r->total > 0)
        snprintf(b, sizeof b, "%d of %d jobs finished", r->done, r->total);
    else
        strcpy(b, st == GH_OFF       ? "Uses the GitHub CLI on your computer"
                  : st == GH_OFFLINE ? "Retrying automatically"
                                     : "");
    set(ci.progress, b);
    show(ci.open, r->key > 0);
    set(lv_obj_get_child(ci.open, 0), st == GH_FAIL && r->job[0] ? "Open failed job  >" : "Open run  >");
    canvas(&ci.server, C_CARD);
    draw_server(block, 0, 0, st, frame);
}

static void choose_style(lv_event_t *e) {
    int a = (intptr_t)lv_event_get_user_data(e);
    int choices = reward_level(s->wins[a]) + 2;
    char b[64];
    snprintf(b, sizeof b, "{\"cmd\":\"style\",\"a\":%d,\"style\":%d}", a, (s->styles[a] + 1) % choices);
    send_line(b);
}
static void try_motions(lv_event_t *e) {
    int action = (intptr_t)lv_event_get_user_data(e);
    if (!action) {
        show(demo.panel, false);
        return;
    }
    bulletin_motion_preview(action == 1 ? 0 : 1 - demo.group);
}
void bulletin_motion_preview(int group) {
    if (current != STYLE_PAGE || (unsigned)group > 1 || s->al_id) return;
    demo.group = group;
    demo.tick = 0;
    uint16_t *pixels = office_preview_frame(s, demo.group, demo.tick);
    if (!pixels) {
        ui_toast("The preview is unavailable", false);
        return;
    }
    lv_canvas_set_buffer(demo.canvas, pixels, 800, 270, LV_COLOR_FORMAT_RGB565);
    static const char *const names[2][3] = {{"Reading", "Writing", "Testing"},
                                            {"Searching", "Failed turn", "Your turn"}};
    for (int i = 0; i < AI_COUNT; i++) set(demo.label[i], names[demo.group][i]);
    show(demo.panel, true);
    lv_obj_invalidate(demo.canvas);
}
static void build_styles(lv_obj_t *p) {
    text(p, 22, 7, 380, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "Desk workshop");
    text(p, 375, 15, 402, &font_16, C_DIM, LV_TEXT_ALIGN_RIGHT, "Auto displays the newest unlock");
    for (int i = 0; i < 3; i++) {
        lv_obj_t *r = fill(p, 16, 54 + i * 89, 768, 82, C_CARD, 10);
        make_sprite(&styles.item[i], r, 14, 12, 28, 28, 2);
        text(r, 90, 12, 152, &font_20, ACC[i], LV_TEXT_ALIGN_LEFT, NAME[i]);
        styles.wins[i] = text(r, 90, 43, 152, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
        styles.style[i] = text(r, 254, 12, 310, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        styles.next[i] = text(r, 254, 43, 316, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
        button(r, 586, 12, 166, 58, "Change  >", &font_20, choose_style, (void *)(intptr_t)i);
    }
    make_sprite(&styles.cat, p, 23, 333, 44, 34, 2);
    styles.age = text(p, 119, 335, 257, &font_20, C_WAIT, LV_TEXT_ALIGN_LEFT, "");
    styles.stage = text(p, 120, 365, 432, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    button(p, 570, 335, 213, 58, "Try motions  >", &font_20, try_motions, (void *)1);
    demo.panel = fill(p, 0, 0, 800, 416, C_BG, 0);
    lv_obj_add_flag(demo.panel, LV_OBJ_FLAG_CLICKABLE);
    text(demo.panel, 15, 9, 770, &font_28, C_WAIT, LV_TEXT_ALIGN_CENTER, "Motion preview");
    demo.canvas = lv_canvas_create(demo.panel);
    lv_obj_set_pos(demo.canvas, 0, 51);
    lv_obj_remove_flag(demo.canvas, LV_OBJ_FLAG_CLICKABLE);
    for (int i = 0; i < AI_COUNT; i++)
        demo.label[i] = text(demo.panel, 10 + 264 * i, 326, 252, &font_20, ACC[i], LV_TEXT_ALIGN_CENTER, "");
    button(demo.panel, 14, 359, 178, 48, "<  Desks", &font_20, try_motions, NULL);
    button(demo.panel, 608, 359, 178, 48, "Next  >", &font_20, try_motions, (void *)2);
    text(demo.panel, 192, 373, 416, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "Sample actions only");
    show(demo.panel, false);
}
static int lifetime(void) {
    return s->wins[0] + s->wins[1] + s->wins[2];
}
static void draw_styles(void) {
    char b[96];
    for (int i = 0; i < 3; i++) {
        int level = reward_level(s->wins[i]);
        int chosen = LV_CLAMP(0, s->styles[i], 1 + level);
        int style = chosen ? chosen : 1 + level;
        snprintf(b, sizeof b, "%d turns", s->wins[i]);
        set(styles.wins[i], b);
        snprintf(b, sizeof b, "%s%s", chosen ? "" : "Auto  ·  ", furnishings[style]);
        set(styles.style[i], b);
        if (level < REWARD_COUNT)
            snprintf(b, sizeof b, "%s at %d turns", furnishings[level + 2], milestones[level]);
        else
            strcpy(b, "All styles unlocked");
        set(styles.next[i], b);
        canvas(&styles.item[i], C_CARD);
        draw_furniture(block, 0, 0, style, i, frame);
    }
    static const int next[] = {5, 25, 100};
    int age = cat_level(lifetime());
    canvas(&styles.cat, C_BG);
    draw_cat(block, 22, 31, age, frame, false, false);
    set(styles.age, growth[age]);
    if (age < 3)
        snprintf(b, sizeof b, "%d crew turns  ·  Grows again at %d", lifetime(), next[age]);
    else
        snprintf(b, sizeof b, "%d crew turns  ·  Fully grown", lifetime());
    set(styles.stage, b);
}

enum { PAPER = 0xffefc9, INK = 0x272037, RULE = 0xb79770, PRINT_RED = 0x9d372a, PRINT_BLUE = 0x255568 };
static void change_issue(lv_event_t *e) {
    (void)e;
    issue = 1 - issue;
    frame = 0;
    auto_paper = false;
    bulletin_update();
}
static void build_daily(lv_obj_t *p) {
    lv_obj_t *r = daily.sheet = fill(p, 14, 3, 772, 345, PAPER, 4);
    fill(r, 14, 10, 744, 3, INK, 0);
    make_sprite(&daily.print, r, 20, 17, 28, 28, 2);
    text(r, 94, 18, 584, &font_44, INK, LV_TEXT_ALIGN_CENTER, "The Office Daily");
    daily.date = text(r, 568, 34, 184, &font_16, PRINT_RED, LV_TEXT_ALIGN_RIGHT, "");
    fill(r, 14, 75, 744, 2, INK, 0);
    fill(r, 14, 80, 744, 1, RULE, 0);
    daily.headline = text(r, 15, 89, 742, &font_28, PRINT_BLUE, LV_TEXT_ALIGN_CENTER, "");
    fill(r, 14, 130, 744, 1, RULE, 0);
    text(r, 25, 143, 354, &font_16, PRINT_RED, LV_TEXT_ALIGN_LEFT, "BUSIEST PROJECTS");
    text(r, 415, 143, 330, &font_16, PRINT_RED, LV_TEXT_ALIGN_LEFT, "CREW  /  TURNS  /  AWARDS");
    fill(r, 393, 143, 1, 162, RULE, 0);
    for (int i = 0; i < 2; i++) {
        daily.subject[i] = text(r, 25, 178 + i * 42, 301, &font_20, INK, LV_TEXT_ALIGN_LEFT, "");
        daily.count[i] = text(r, 324, 178 + i * 42, 48, &font_20, INK, LV_TEXT_ALIGN_RIGHT, "");
    }
    fill(r, 24, 263, 347, 1, RULE, 0);
    daily.mischief = text(r, 25, 279, 358, &font_20, PRINT_RED, LV_TEXT_ALIGN_LEFT, "");
    for (int i = 0; i < 3; i++) {
        int y = 172 + i * 47;
        daily.activity[i] = text(r, 415, y, 152, &font_20, INK, LV_TEXT_ALIGN_LEFT, "");
        daily.award[i] = text(r, 566, y + 3, 183, &font_16, PRINT_BLUE, LV_TEXT_ALIGN_RIGHT, "");
        fill(r, 415, y + 31, 334, 4, 0xdec9a6, 0);
        daily.bars[i] = fill(r, 415, y + 31, 0, 4, i == 1 ? PRINT_BLUE : PRINT_RED, 0);
    }
    fill(r, 14, 321, 744, 1, RULE, 0);
    fill(r, 14, 326, 744, 3, INK, 0);
    daily.edition = text(p, 23, 371, 485, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    daily.other = button(p, 546, 358, 239, 46, "Yesterday", &font_20, change_issue, NULL);
}
static void print_edition(void) {
    const paper_t *p = &s->paper[issue];
    int count = p->wins[0] + p->wins[1] + p->wins[2];
    int highest = LV_MAX(1, LV_MAX(p->wins[0], LV_MAX(p->wins[1], p->wins[2])));
    char b[100];
    set(daily.date, p->date);
    if (!*p->date)
        strcpy(b, "Waiting for the press…");
    else if (!count)
        strcpy(b, issue ? "A quiet day at the office" : "The first story is still in the works");
    else
        snprintf(b, sizeof b, "%d turn%s completed by the crew", count, count == 1 ? "" : "s");
    set(daily.headline, b);
    for (int i = 0; i < 2; i++) {
        set(daily.subject[i], p->project[i][0] ? p->project[i]
                              : i              ? ""
                              : count          ? "Project names unavailable"
                                               : "No finishes recorded");
        if (p->turns[i])
            snprintf(b, sizeof b, "%d", p->turns[i]);
        else
            b[0] = 0;
        set(daily.count[i], b);
    }
    snprintf(b, sizeof b, "%d office prank%s", p->pranks, p->pranks == 1 ? "" : "s");
    set(daily.mischief, b);
    for (int i = 0; i < 3; i++) {
        snprintf(b, sizeof b, "%s   %d", NAME[i], p->wins[i]);
        set(daily.activity[i], b);
        int best = -1, n = 0;
        for (int j = 0; j < REWARD_COUNT; j++)
            if (p->awards[i] & (1 << j)) {
                best = j;
                n++;
            }
        if (n > 1)
            snprintf(b, sizeof b, "%s + %d more", prizes[best], n - 1);
        else
            snprintf(b, sizeof b, "%s", best < 0 ? "—" : prizes[best]);
        set(daily.award[i], b);
        lv_obj_set_width(daily.bars[i], (int)(334LL * p->wins[i] * LV_MIN(frame, 8) / (highest * 8LL)));
    }
    set(daily.edition, issue                            ? "Yesterday  ·  Final edition"
                       : strncmp(s->time, "18", 2) >= 0 ? "Today  ·  Evening edition"
                                                        : "Today  ·  Live edition");
    set(lv_obj_get_child(daily.other, 0), issue ? "Today  >" : "<  Yesterday");
    canvas(&daily.print, PAPER);
    draw_paper(block, 0, 0, frame);
    lv_obj_set_y(daily.sheet, 3 + LV_MAX(0, 5 - frame) * LV_MAX(0, 5 - frame) * 3);
}

static char printed[11];
bool bulletin_evening_due(void) {
    const paper_t *p = &s->paper[0];
    return p->date[0] && strcmp(printed, p->date) && strncmp(s->time, "18", 2) >= 0 && strncmp(s->time, "22", 2) < 0 &&
           (p->wins[0] || p->wins[1] || p->wins[2] || p->pranks);
}
bool bulletin_visible(void) {
    return current != 0;
}
static void refresh_tab(void) {
    char b[24] = "Review";
    if (s->due) snprintf(b, sizeof b, "Review  %d", LV_MIN(s->due, 999));
    set(lv_obj_get_child(tabs[0], 0), b);
    if (current != ATTENTION_PAGE) tint(lv_obj_get_child(tabs[0], 0), s->due ? C_WAIT : C_TEXT);
    if (current != BUILD_PAGE) tint(lv_obj_get_child(tabs[1], 0), s->build.status == GH_FAIL ? 0xff907d : C_TEXT);
}
void bulletin_update(void) {
    if (!current) return;
    refresh_tab();
    switch (current) {
    case ATTENTION_PAGE:
        draw_list();
        break;
    case BUILD_PAGE:
        draw_ci();
        break;
    case STYLE_PAGE:
        if (s->al_id) show(demo.panel, false);
        draw_styles();
        break;
    case DAILY_PAGE:
        print_edition();
        break;
    }
}
void bulletin_tick(void) {
    if (!current) return;
    unsigned idle = lv_display_get_inactive_time(lv_display_get_default());
    if (auto_paper && idle < 200 && frame > 3) auto_paper = false;
    if (idle >= (auto_paper ? 20000u : 90000u)) {
        leave(false);
        return;
    }
    frame = (frame + 1) % 1000000;
    if (current == ATTENTION_PAGE) {
        bool lost = !due.ready || lv_tick_elaps(due.received) > 3200;
        if (lv_tick_elaps(due.sent) > (lost ? 3200u : 6000u)) ask();
    } else if (current == BUILD_PAGE) {
        canvas(&ci.server, C_CARD);
        draw_server(block, 0, 0, s->build.status, frame);
    } else if (current == STYLE_PAGE && !lv_obj_has_flag(demo.panel, LV_OBJ_FLAG_HIDDEN)) {
        if (idle >= 20000)
            show(demo.panel, false);
        else {
            office_preview_frame(s, demo.group, ++demo.tick);
            lv_obj_invalidate(demo.canvas);
        }
    } else if (current == STYLE_PAGE && !(frame % 2))
        draw_styles();
    else if (current == DAILY_PAGE && (frame <= 9 || !(frame % 3)))
        print_edition();
}
void bulletin_close(bool notify) {
    if (!current) return;
    if (notify && current == ATTENTION_PAGE) send_line("{\"cmd\":\"threads\",\"a\":-1}");
    current = 0;
    show(demo.panel, false);
    show(pane, false);
}
void bulletin_open(int page, bool automatic) {
    if (page < ATTENTION_PAGE || page > DAILY_PAGE) return;
    bulletin_close(true);
    current = page;
    issue = frame = pressed_key = pressed_kind = 0;
    auto_paper = automatic;
    if (page == DAILY_PAGE && bulletin_evening_due()) memcpy(printed, s->paper[0].date, sizeof printed);
    show(pane, true);
    for (int i = 0; i < 4; i++) {
        bool on = page == ATTENTION_PAGE + i;
        show(pages[i], on);
        lv_obj_set_style_bg_color(tabs[i], H(on ? C_WAIT : C_BTN), 0);
        tint(lv_obj_get_child(tabs[i], 0), on ? C_BG : C_TEXT);
    }
    if (page == ATTENTION_PAGE) load_list(0);
    bulletin_update();
    lv_display_trigger_activity(lv_display_get_default());
}
static void switch_tab(lv_event_t *e) {
    int n = (intptr_t)lv_event_get_user_data(e);
    if (!n)
        leave(false);
    else if (n != current)
        bulletin_open(n, false);
}
void bulletin_init(lv_obj_t *screen, const state_t *data, void (*send)(const char *), void (*exit_view)(bool)) {
    s = data;
    send_line = send;
    leave = exit_view;
    pane = fill(screen, 0, 0, 800, 480, C_BG, 0);
    lv_obj_add_flag(pane, LV_OBJ_FLAG_CLICKABLE);
    show(pane, false);
    button(pane, 14, 8, 130, 48, "<  Back", &font_20, switch_tab, NULL);
    static const char *const labels[] = {"Review", "Build", "Desks", "Daily"};
    for (int i = 0; i < 4; i++) {
        tabs[i] = button(pane, 154 + 160 * i, 8, 152, 48, labels[i], &font_20, switch_tab,
                         (void *)(intptr_t)(ATTENTION_PAGE + i));
        pages[i] = box(pane, 0, 64, 800, 416);
    }
    build_list(pages[0]);
    build_ci(pages[1]);
    build_styles(pages[2]);
    build_daily(pages[3]);
}
