// FIELD-04 AI center: four pages at 800x480. Shared by the board and the Mac preview.
#include "widgets.h"
#include "report.h"
#include "office.h"
#include "life.h"
#include "bulletin.h"
#include <stdio.h>
#include <string.h>
static const char *APP[AI_COUNT] = {"Claude", "ChatGPT", "Antigravity"};
static const char *TAB[4] = {"AI", "Sessions", "Mac", "Controls"};

static void (*tx)(const char *);
static void (*sleep_cb)(void);
static state_t S;
static bool have, live, office_ready;
static int cur_page;
static lv_obj_t *b_lock, *b_office, *b_inbox, *b_forecast, *b_review;
static bool bulletin_office;
static const char *host(const char *mac, const char *pc) { return S.pc ? pc : mac; }
static lv_obj_t *page[4], *tabs[4], *ai_dot, *l_time, *l_date, *l_link, *b_sleep, *b_focus_hdr, *toast, *body;
static lv_timer_t *toast_timer;

typedef struct { lv_obj_t *label, *value, *bar; int w; } meter_t;
static struct { avatar_t av; lv_obj_t *box, *name, *status, *model, *ctx, *ctxsub, *ctxbar; meter_t h5, wk; } col[AI_COUNT];
static struct { lv_obj_t *row, *title, *sub, *bar, *pct, *st; avatar_t av; } row[MAX_SES];
static lv_obj_t *ses_empty, *ai_empty, *strip[5];
static struct { lv_obj_t *box, *what, *title; avatar_t av; int id, closed, pressed; } al;
static int ai_off;  // one bit for each agent that is hidden
static lv_obj_t *m_cpu, *chart, *m_top[MAX_TOP], *m_topv[MAX_TOP], *m_net;
static lv_chart_series_t *ser;
static meter_t m_mem, m_dsk, m_bat;
static lv_obj_t *c_vol, *c_mic, *c_volv, *c_micv, *c_briv, *c_np, *c_np2, *c_play, *b_mute, *b_mm, *b_caf, *b_focus;
static uint32_t held, ctl_held, last_chart;  // hold windows so incoming data doesn't fight touches
static int focus_left = -1;
static struct {
    int who, origin, seat, route, tab, page, pages, token, selected;
    unsigned accent;
    uint32_t sent, received;
    bool ready;
    avatar_t av;
    lv_obj_t *panel, *name, *summary, *tabs[2], *back, *prev, *next, *page_no;
    lv_obj_t *empty, *hint, *focus, *full_project, *full_title, *full_status;
    lv_obj_t *open, *read, *all_read, *mail;
    struct { lv_obj_t *box, *project, *title, *state, *age; } rows[THREAD_ROWS];
    thread_row_t expanded;
} desk = {.who = -1};
enum { INBOX = AI_COUNT };
static int pressed_key;
static void close_desk(bool notify);
static void close_report(bool restore);
static void open_report(bool awards);
static void update_report(void);
static void on_forecast(lv_event_t *e);
static lv_obj_t *report;
static bool report_office, report_awards;

static lv_obj_t *bar(lv_obj_t *p, int x, int y, int w, int h, uint32_t c) {
    lv_obj_t *b = lv_bar_create(p);
    lv_obj_remove_style_all(b);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);  // pass taps through to the card or session
    lv_obj_set_pos(b, x, y); lv_obj_set_size(b, w, h);
    lv_obj_set_style_bg_color(b, H(C_TRACK), 0); lv_obj_set_style_bg_opa(b, 255, 0); lv_obj_set_style_radius(b, h / 2, 0);
    lv_obj_set_style_bg_color(b, H(c), LV_PART_INDICATOR); lv_obj_set_style_bg_opa(b, 255, LV_PART_INDICATOR);
    lv_obj_set_style_radius(b, h / 2, LV_PART_INDICATOR);
    lv_bar_set_range(b, 0, 100);
    return b;
}
static void setbar(lv_obj_t *b, int pct, uint32_t c) {
    lv_bar_set_value(b, pct < 0 ? 0 : pct > 100 ? 100 : pct, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(b, H(level(pct, c)), LV_PART_INDICATOR);
}
static meter_t meter(lv_obj_t *p, int x, int y, int w, uint32_t c) {
    meter_t m;
    m.w = w;
    m.label = text(p, x, y, w - 58, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    m.value = text(p, x + w - 56, y - 3, 56, &font_20, C_TEXT, LV_TEXT_ALIGN_RIGHT, "");
    m.bar = bar(p, x, y + 24, w, 8, c);
    return m;
}
static void meter_place(meter_t *m, int x, int y, int w) {
    m->w = w;
    lv_obj_set_pos(m->label, x, y); lv_obj_set_width(m->label, w - 58);
    lv_obj_set_pos(m->value, x + w - 56, y - 3);
    lv_obj_set_pos(m->bar, x, y + 24); lv_obj_set_width(m->bar, w);
}
static void setlimit(meter_t *m, const char *what, int pct, const char *reset, int prediction, uint32_t c) {
    char b[48];
    bool risk = pct > 0 && pct < 100 && prediction < 0 && prediction >= -10080;
    tint(m->label, risk ? C_WAIT : C_DIM);
    if (pct < 0) {
        lv_obj_set_width(m->label, m->w);
        snprintf(b, sizeof b, pct == -1 ? "%s limit: none" : "%s: not known yet", what);
        set(m->label, b); set(m->value, "");
    } else {
        lv_obj_set_width(m->label, m->w - 58);
        if (risk) {
            char t[16];
            forecast_time(t, sizeof t, prediction);
            snprintf(b, sizeof b, "%s full in %s", what, t);
        } else if (reset[0]) snprintf(b, sizeof b, "%s, resets in %s", what, reset);
        else snprintf(b, sizeof b, "%s", what);
        set(m->label, b);
        snprintf(b, sizeof b, "%d%%", pct); set(m->value, b); tint(m->value, level(pct, C_TEXT));
    }
    // An absent limit is different from a fresh 0% allowance.
    if (pct < 0) lv_obj_add_flag(m->bar, LV_OBJ_FLAG_HIDDEN);
    else { lv_obj_remove_flag(m->bar, LV_OBJ_FLAG_HIDDEN); setbar(m->bar, pct, c); }
}

static void toggle(lv_obj_t *b, bool on, const char *s_on, const char *s_off, uint32_t c);

// ---- actions ----
static void send_sys(const char *a) { char b[64]; snprintf(b, sizeof b, "{\"cmd\":\"sys\",\"act\":\"%s\"}", a); tx(b); }
static void on_col(lv_event_t *e) {
    int agent = (intptr_t)lv_event_get_user_data(e);
    if (live && S.work && lv_indev_active()) {
        lv_point_t pt;
        lv_indev_get_point(lv_indev_active(), &pt);
        lv_area_t meter_area;
        lv_obj_get_coords(col[agent].h5.label, &meter_area);
        if (pt.y >= meter_area.y1 - 9) {
            open_report(false);
            return;
        }
    }
    char b[64]; snprintf(b, sizeof b, "{\"cmd\":\"app\",\"name\":\"%s\"}", APP[agent]); tx(b);
}
static void target_command(const char *cmd, int key) {
    if (!live || !S.work || key <= 0) return;
    char b[64];
    snprintf(b, sizeof b, "{\"cmd\":\"%s\",\"key\":%d}", cmd, key);
    tx(b);
}
void ui_open_task(int key) { target_command("go", key); }
void ui_open_build(int key) {
    target_command("build", key);
}
void ui_prank_landed(void) {
    static unsigned number;
    if (!live || !S.plus) return;
    char b[48];
    number = number % 0x7fffffff + 1;
    snprintf(b, sizeof b, "{\"evt\":\"prank\",\"n\":%u}", number);
    tx(b);
}
static void on_row(lv_event_t *e) {
    int i = (intptr_t)lv_event_get_user_data(e);
    if (!live || i >= S.n_ses) return;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { pressed_key = S.ses[i].key; return; }
    if (S.ses[i].key != pressed_key) return;
    if (S.work) ui_open_task(pressed_key);
    else { char b[64]; snprintf(b, sizeof b, "{\"cmd\":\"open\",\"i\":%d}", i); tx(b); }
}
static void on_face(lv_event_t *e) {
    int seat = (intptr_t)lv_event_get_user_data(e);
    if (seat < AI_COUNT) {
        if (!ui_inspect(seat)) on_col(e);
    } else {
        int i = seat - AI_COUNT;
        if (i < S.n_ses && !ui_inspect(S.ses[i].ai)) {
            char b[48]; snprintf(b, sizeof b, "{\"cmd\":\"open\",\"i\":%d}", i); tx(b);
        }
    }
}
static void clickable_face(avatar_t *av, int seat) {
    lv_obj_add_flag(av->canvas, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(av->canvas, on_face, LV_EVENT_CLICKED, (void *)(intptr_t)seat);
}
static void on_sys(lv_event_t *e) { send_sys(lv_event_get_user_data(e)); }
static void on_cmd(lv_event_t *e) { tx(lv_event_get_user_data(e)); }
static void on_mute(lv_event_t *e) {
    (void)e;
    S.mut = !S.mut; ctl_held = lv_tick_get() | 1;
    toggle(b_mute, S.mut, "Unmute", "Mute", 0x5A2B24);
    tx("{\"cmd\":\"mute\"}");
}
static void on_mic_mute(lv_event_t *e) {
    (void)e;
    S.mm = !S.mm; ctl_held = lv_tick_get() | 1;
    toggle(b_mm, S.mm, "Mic on", "Mic off", 0x5A2B24);
    tx("{\"cmd\":\"mic_mute\"}");
}
static void on_caf(lv_event_t *e) {
    (void)e;
    S.caf = !S.caf; ctl_held = lv_tick_get() | 1;
    toggle(b_caf, S.caf, "Awake: on", "Keep awake", 0x1F4A3C);
    send_sys("caffeinate");
}
static void on_play(lv_event_t *e) {
    (void)e;
    if (S.mt[0]) {
        S.mp = !S.mp; ctl_held = lv_tick_get() | 1;
        set(lv_obj_get_child(c_play, 0), S.mp ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    }
    tx("{\"cmd\":\"media\",\"act\":\"playpause\"}");
}
static void on_bright(lv_event_t *e) {
    int delta = (int)(intptr_t)lv_event_get_user_data(e);
    if (S.bri >= 0) {
        int next = S.bri + (delta > 0 ? 6 : -6);
        S.bri = next < 0 ? 0 : next > 100 ? 100 : next;
        char b[16]; snprintf(b, sizeof b, "%d%%", S.bri); set(c_briv, b);
    }
    tx(delta > 0 ? "{\"cmd\":\"bright\",\"delta\":1}" : "{\"cmd\":\"bright\",\"delta\":-1}");
}
static void on_sleep(lv_event_t *e) { (void)e; if (sleep_cb) sleep_cb(); }
static void on_focus_hdr(lv_event_t *e) { (void)e; ui_show(3); }
static void on_fader(lv_event_t *e) {
    lv_obj_t *s = lv_event_get_target(e);
    int v = lv_slider_get_value(s);
    char b[48];
    held = lv_tick_get() | 1;
    snprintf(b, sizeof b, "%d%%", v); set(s == c_vol ? c_volv : c_micv, b);
    if (lv_event_get_code(e) == LV_EVENT_RELEASED) { snprintf(b, sizeof b, "{\"cmd\":\"%s\",\"val\":%d}", s == c_vol ? "vol" : "mic", v); tx(b); }
}
static void update_hdr(void) {
    bool work = live && have && S.work;
    char b[24] = "Inbox";
    if (S.unread) snprintf(b, sizeof b, "Inbox  %d", S.unread);
    set(lv_obj_get_child(b_inbox, 0), b);
    tint(lv_obj_get_child(b_inbox, 0), S.unread ? C_BG : C_TEXT);
    lv_obj_set_style_bg_color(b_inbox, H(S.unread ? C_WAIT : C_BTN), 0);
    bool extra = work && S.plus;
    show(b_review, extra);
    lv_obj_set_width(l_date, extra ? 88 : work ? 216 : 300);
    if (extra) {
        char day[12];
        snprintf(day, sizeof day, "%.3s", S.date);
        set(l_date, day);
        if (S.due)
            snprintf(b, sizeof b, "Review  %d", LV_MIN(S.due, 999));
        else
            strcpy(b, "Review");
        set(lv_obj_get_child(b_review, 0), b);
        tint(lv_obj_get_child(b_review, 0), S.due ? C_WAIT : C_MAC);
    }
    const lv_font_t *date_font = work ? &font_16 : &font_20;
    if (lv_obj_get_style_text_font(l_date, 0) != date_font) {
        lv_obj_set_style_text_font(l_date, date_font, 0);
        lv_obj_set_y(l_date, work ? 14 : 13);
    }
    lv_obj_set_x(b_focus_hdr, work ? 332 : 570);
    lv_obj_set_width(b_focus_hdr, work ? 108 : 126);
    if (work) lv_obj_remove_flag(b_inbox, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(b_inbox, LV_OBJ_FLAG_HIDDEN);
    if (work && focus_left < 0) lv_obj_remove_flag(b_forecast, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(b_forecast, LV_OBJ_FLAG_HIDDEN);
    if (live && have && office_ready) lv_obj_remove_flag(b_office, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(b_office, LV_OBJ_FLAG_HIDDEN);
    if (live && have) lv_obj_remove_flag(b_sleep, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(b_sleep, LV_OBJ_FLAG_HIDDEN);
    if (live && have && focus_left >= 0) lv_obj_remove_flag(b_focus_hdr, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(b_focus_hdr, LV_OBJ_FLAG_HIDDEN);
}
static void update_ai_dot(void) {
    if (!live || !have || cur_page == 0) { lv_obj_add_flag(ai_dot, LV_OBJ_FLAG_HIDDEN); return; }
    bool wait = false, work = false;
    for (int i = 0; i < AI_COUNT; i++) {
        if (S.ai[i].mood == MOOD_WAITING) wait = true;
        else if (S.ai[i].mood == MOOD_WORKING) work = true;
    }
    if (!wait && !work) { lv_obj_add_flag(ai_dot, LV_OBJ_FLAG_HIDDEN); return; }
    lv_obj_set_style_bg_color(ai_dot, H(wait ? C_WAIT : 0x5FE0B0), 0);
    lv_obj_remove_flag(ai_dot, LV_OBJ_FLAG_HIDDEN);
}
static void focus_label(void) {
    char b[32];
    if (focus_left < 0) snprintf(b, sizeof b, "Focus 25 min"); else snprintf(b, sizeof b, "Focus %02d:%02d", focus_left / 60, focus_left % 60);
    set(lv_obj_get_child(b_focus, 0), b);
    lv_obj_set_style_bg_color(b_focus, H(focus_left < 0 ? C_BTN : 0x3A3222), 0);
    if (focus_left >= 0) set(lv_obj_get_child(b_focus_hdr, 0), b);
    update_hdr();
}
static void on_focus(lv_event_t *e) { (void)e; focus_left = focus_left < 0 ? 25 * 60 : -1; focus_label(); }
static void focus_tick(lv_timer_t *t) {
    (void)t;
    if (focus_left < 0) return;
    if (--focus_left < 0) { tx("{\"cmd\":\"notify\",\"title\":\"Focus session done\",\"msg\":\"25 minutes are up.\"}"); ui_toast("Focus session done", true); }
    focus_label();
}
void ui_set_sleep_cb(void (*cb)(void)) { sleep_cb = cb; }
static void close_bulletin(bool forecast) {
    bulletin_close(live);
    show(body, true);
    lv_display_trigger_activity(lv_display_get_default());
    if (forecast) {
        open_report(false);
        report_office = bulletin_office;
    } else if (live && have && bulletin_office) {
        office_open(&S);
        office_sync(&S, !lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN));
    }
}
static void open_bulletin(int n, bool automatic) {
    if (!live || !S.plus) return;
    if (!bulletin_visible()) bulletin_office = office_visible();
    office_close();
    show(body, false);
    bulletin_open(n, automatic);
}
void ui_show(int n) {
    close_report(false);
    if (desk.who >= 0) close_desk(live);
    if (n >= ATTENTION_PAGE && n <= DAILY_PAGE) {
        open_bulletin(n, false);
        return;
    }
    if (bulletin_visible()) {
        bulletin_close(live);
        show(body, true);
    }
    if (n == INBOX_PAGE) { ui_inbox(); return; }
    if (n == FORECAST_PAGE || n == AWARDS_PAGE) { open_report(n == AWARDS_PAGE); return; }
    if (n == OFFICE_PAGE) {
        if (live && have && lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN)) office_open(&S);
        return;
    }
    if (n < 0 || n >= 4) return;
    office_close();
    cur_page = n;
    for (int i = 0; i < 4; i++) {
        if (i == n) lv_obj_remove_flag(page[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(page[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_bg_color(tabs[i], H(i == n ? 0x193D55 : C_BG), 0);
        tint(lv_obj_get_child(tabs[i], 0), i == n ? C_MAC : C_DIM);
    }
    update_ai_dot();
}
static void on_tab(lv_event_t *e) { ui_show((intptr_t)lv_event_get_user_data(e)); }

static void toggle(lv_obj_t *b, bool on, const char *s_on, const char *s_off, uint32_t c) {
    set(lv_obj_get_child(b, 0), on ? s_on : s_off);
    lv_obj_set_style_bg_color(b, H(on ? c : C_BTN), 0);
}

// ---- alert ----
static void on_alert(lv_event_t *e) {   // tapping it opens the app, OK only closes it
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { al.pressed = al.id; return; }
    if (!live || !al.id || al.pressed != al.id) return;
    char b[64];
    snprintf(b, sizeof b, "{\"cmd\":\"seen\",\"id\":%d,\"open\":%d}", al.id, (int)(intptr_t)lv_event_get_user_data(e)); tx(b);
    al.closed = al.id; show(al.box, false);
}
static void build_alert(lv_obj_t *p) {
    al.box = button(p, 10, 6, 780, 84, "", &font_16, on_alert, (void *)1);
    lv_obj_set_style_bg_color(al.box, H(C_TRACK), 0); lv_obj_set_style_radius(al.box, 12, 0);
    lv_obj_set_style_border_width(al.box, 2, 0);
    avatar_create(&al.av, al.box, AI_CLAUDE, 2, C_TRACK);
    lv_obj_set_pos(al.av.canvas, 18, 14);
    al.what = text(al.box, 92, 10, 560, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    al.title = text(al.box, 92, 46, 560, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    lv_obj_t *ok = button(al.box, 664, 12, 100, 56, "OK", &font_20, on_alert, (void *)0);
    lv_obj_add_event_cb(ok, on_alert, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(al.box, on_alert, LV_EVENT_PRESSED, NULL);
    show(al.box, false);
}
static void update_alert(const state_t *s) {
    bool on = s->al_id && s->al_id != al.closed;
    if (on && s->al_id != al.id) {
        char b[48];
        uint32_t c = s->al_ask ? C_WAIT : ACC[s->al_ai];
        snprintf(b, sizeof b, s->al_ask ? "%s needs your answer" : "%s finished", NAME[s->al_ai]);
        set(al.what, b); tint(al.what, c); set(al.title, s->al_title);
        lv_obj_set_style_border_color(al.box, H(c), 0);
        al.av.who = s->al_ai; al.av.mood = s->al_ask ? MOOD_WAITING : MOOD_FINISHED; al.av.frame = 7; avatar_draw(&al.av);
    }
    if (s->al_id) al.id = s->al_id; else al.closed = 0;   // the numbers start again when the bridge restarts
    show(al.box, on);
}

// ---- pages ----
static lv_obj_t *status_label(lv_obj_t *parent, int x, int y, int w) {
    lv_obj_t *label = text(parent, x, y, w, &font_20, C_DIM, LV_TEXT_ALIGN_CENTER, "");
    lv_obj_set_height(label, 32);
    lv_obj_set_style_pad_top(label, 4, 0);
    lv_obj_set_style_bg_color(label, H(C_WAIT), 0);
    lv_obj_set_style_radius(label, 6, 0);
    return label;
}

// Keep waiting states legible even alongside red usage warnings.
static void activity(lv_obj_t *label, int mood, int who) {
    bool waiting = mood == MOOD_WAITING;
    lv_obj_set_style_bg_opa(label, waiting ? LV_OPA_COVER : LV_OPA_TRANSP, 0);

    tint(label, waiting ? C_BG : mood == MOOD_FINISHED ? 0x70f5ba : mood == MOOD_WORKING ? ACC[who] : C_DIM);
}

// ---- one agent's projects and threads ----
// The board holds just one page. A late reply to a previous tap can't replace
// the page being read, including when the user switches agents very quickly.
static const char *thread_state(int mood) {
    return mood == MOOD_WORKING ? "Working" : mood == MOOD_WAITING ? "Your turn" :
           mood == MOOD_FINISHED ? "Finished" : mood == MOOD_ASLEEP ? "Asleep" : "Idle";
}
static void close_desk(bool notify) {
    if (desk.who < 0) return;
    desk.who = -1;
    show(desk.panel, false);
    show(body, true);
    lv_display_trigger_activity(lv_display_get_default());
    if (notify) tx("{\"cmd\":\"threads\",\"a\":-1}");
}
static void request_threads(void) {
    char b[90], route[24] = "";
    desk.sent = lv_tick_get();
    if (desk.route) snprintf(route, sizeof route, ",\"r\":%d", desk.route);
    if (desk.who == INBOX)
        snprintf(b, sizeof b, "{\"cmd\":\"inbox\",\"tab\":%d,\"p\":%d,\"id\":%d}", desk.tab, desk.page, desk.token);
    else
        snprintf(b, sizeof b, "{\"cmd\":\"threads\",\"a\":%d,\"tab\":%d,\"p\":%d,\"id\":%d%s}",
                 desk.who, desk.tab, desk.page, desk.token, route);
    tx(b);
}
static void desk_footer(void) {
    bool expanded = desk.selected >= 0;
    const char *back = expanded ? (desk.who == INBOX ? "<  Inbox" : "<  Threads") :
                       desk.origin == OFFICE_PAGE ? "<  Office" : "<  Back";
    set(lv_obj_get_child(desk.back, 0), back);
    show(desk.focus, expanded);
    show(desk.open, expanded && S.work && desk.expanded.key > 0);
    show(desk.read, expanded && desk.who == INBOX && desk.expanded.unread);
    show(desk.all_read, !expanded && desk.who == INBOX && desk.ready && S.view.recent);
    if (expanded) set(lv_obj_get_child(desk.open, 0), desk.expanded.exact ? "Open thread" : "Open app");
    bool paging = desk.ready && !expanded && desk.pages > 1;
    show(desk.prev, paging);
    show(desk.next, paging);
    show(desk.page_no, paging);
    if (paging) {
        char b[32];
        snprintf(b, sizeof b, "%d of %d", desk.page + 1, desk.pages);
        set(desk.page_no, b);
        lv_obj_set_style_opa(desk.prev, desk.page ? 255 : 85, 0);
        lv_obj_set_style_opa(desk.next, desk.page + 1 < desk.pages ? 255 : 85, 0);
    }
}
static void choose_threads(int tab, int page_no) {
    desk.tab = tab;
    desk.page = page_no;
    desk.selected = -1;
    desk.ready = false;
    desk.token = (desk.token % 65535) + 1;
    for (int i = 0; i < 2; i++) {
        lv_obj_set_style_bg_color(desk.tabs[i], H(i == tab ? desk.accent : C_BTN), 0);
        tint(lv_obj_get_child(desk.tabs[i], 0), i == tab ? C_BG : C_TEXT);
    }
    for (int i = 0; i < THREAD_ROWS; i++) show(desk.rows[i].box, false);
    set(desk.summary, desk.who == INBOX ? "Completed turns" : "Projects and threads");
    set(desk.empty, desk.who == INBOX ? "Loading inbox…" : "Loading threads…");
    set(desk.hint, "");
    show(desk.empty, true);
    desk_footer();
    request_threads();
}
static void begin_list(bool inbox) {
    show(desk.av.canvas, !inbox);
    show(desk.mail, inbox);
    set(lv_obj_get_child(desk.tabs[0], 0), inbox ? "All" : "Active");
    set(lv_obj_get_child(desk.tabs[1], 0), inbox ? "Unread" : "Recent");
    show(body, false);
    show(desk.panel, true);
    lv_display_trigger_activity(lv_display_get_default());
    choose_threads(0, 0);
}
void ui_inbox(void) {
    if (!live || !S.work || desk.who >= 0) return;
    desk.origin = office_visible() ? OFFICE_PAGE : cur_page;
    office_close();
    desk.who = INBOX;
    desk.seat = desk.route = 0;
    desk.accent = C_WAIT;
    set(desk.name, "Inbox");
    tint(desk.name, desk.accent);
    begin_list(true);
}
static void on_inbox(lv_event_t *e) { (void)e; ui_inbox(); }
static void close_report(bool restore) {
    if (!report || lv_obj_has_flag(report, LV_OBJ_FLAG_HIDDEN)) return;
    show(report, false);
    show(body, true);
    lv_display_trigger_activity(lv_display_get_default());
    if (restore && report_office && live) {
        office_open(&S);
        office_sync(&S, !lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN));
    }
}
static void update_report(void) {
    if (lv_obj_has_flag(report, LV_OBJ_FLAG_HIDDEN)) return;
    if (!live || !S.work) close_report(false);
    else report_draw(&S, report_awards, report_office);
}
static void open_report(bool awards) {
    if (!live || !S.work || desk.who >= 0) return;
    if (lv_obj_has_flag(report, LV_OBJ_FLAG_HIDDEN)) report_office = office_visible();
    office_close();
    show(body, false);
    show(report, true);
    report_awards = awards;
    update_report();
    lv_display_trigger_activity(lv_display_get_default());
}
static void on_report(lv_event_t *e) {
    if (lv_event_get_user_data(e)) open_report(!report_awards);
    else close_report(true);
}
static void on_forecast(lv_event_t *e) { (void)e; open_report(false); }
void ui_awards(void) { open_report(true); }
bool ui_inspect(int who) {
    if (who == -1) {
        if (desk.who < 0) return false;
        close_desk(live);
        if (desk.origin == OFFICE_PAGE && live && have) {
            office_open(&S);
            office_sync(&S, !lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN));
        }
        return true;
    }
    if (!live || !have || !S.browse || who < 0 || who >= AI_COUNT) return false;
    close_report(false);
    if (desk.who < 0) desk.origin = office_visible() ? OFFICE_PAGE : cur_page;
    const office_seat_t *seat = &S.seats[who];
    bool split = desk.origin == OFFICE_PAGE && seat->route;
    int provider = split ? seat->provider : who;
    if (S.ai[provider].off) return false;
    office_close();
    desk.seat = who;
    desk.who = provider;
    desk.route = split ? seat->route : 0;
    desk.av.who = provider;
    desk.av.role = split ? avatar_role(seat->name) : REGULAR;
    desk.av.mood = split ? seat->mood : S.ai[provider].mood;
    desk.av.frame = 7;
    avatar_draw(&desk.av);
    desk.accent = desk.av.role ? role_accent(desk.av.role) : ACC[provider];
    set(desk.name, desk.av.role ? seat->name : NAME[provider]); tint(desk.name, desk.accent);
    begin_list(false);
    return true;
}
static void on_desk(lv_event_t *e) {
    int action = (intptr_t)lv_event_get_user_data(e);
    if (action == -1) {
        if (desk.selected < 0) ui_inspect(-1);
        else { desk.selected = -1; desk_footer(); }
    } else if (action == 0 || action == 1) {
        if (action != desk.tab || desk.selected >= 0) choose_threads(action, 0);
    } else if (desk.ready) {
        int page_no = desk.page + (action == 2 ? -1 : 1);
        if (page_no >= 0 && page_no < desk.pages) choose_threads(desk.tab, page_no);
    }
}
static void update_desk(void);
static void expand_thread(lv_event_t *e) {
    int index = (intptr_t)lv_event_get_user_data(e);
    if (!desk.ready || S.view.token != desk.token || index >= S.view.count) return;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { pressed_key = S.view.rows[index].key; return; }
    if (S.view.rows[index].key != pressed_key) return;
    desk.selected = index;
    desk.expanded = S.view.rows[index];
    set(desk.full_project, desk.expanded.project);
    tint(desk.full_project, desk.accent);
    set(desk.full_title, desk.expanded.title);
    update_desk();
}
static void on_thread_action(lv_event_t *e) {
    if (!desk.ready || S.view.token != desk.token || desk.who != S.view.agent) return;
    bool all = lv_event_get_target(e) == desk.all_read;
    int key = all ? S.view.through : desk.expanded.key;
    if (lv_event_get_code(e) == LV_EVENT_PRESSED) { pressed_key = key; return; }
    if (key != pressed_key || key <= 0) return;
    if (all && desk.who == INBOX) {
        char b[64];
        snprintf(b, sizeof b, "{\"cmd\":\"read\",\"through\":%d}", key);
        tx(b);
    } else if (desk.selected >= 0) {
        if (lv_event_get_target(e) == desk.open) ui_open_task(key);
        else if (desk.who == INBOX && desk.expanded.unread) target_command("read", key);
    }
}
static void thread_age(char *buf, size_t len, const thread_row_t *r) {
    if (!strcmp(r->age, "now")) snprintf(buf, len, "Just now");
    else snprintf(buf, len, "%s ago", r->age);
}
static void update_desk(void) {
    if (desk.who < 0) return;
    bool inbox = desk.who == INBOX;
    const office_seat_t *seat = &S.seats[desk.seat];
    // A desk can be reclaimed even while an expanded thread is open.
    if (!S.browse || (inbox ? !S.work : S.ai[desk.who].off ||
        (desk.origin == OFFICE_PAGE && desk.route != seat->route))) { ui_inspect(-1); return; }
    const thread_page_t *v = &S.view;
    if (!inbox) desk.av.mood = desk.route ? seat->mood : S.ai[desk.who].mood;
    if (v->agent != desk.who || v->tab != desk.tab || v->token != desk.token) return;
    desk.received = lv_tick_get();
    desk.ready = true;
    int count = desk.tab ? v->recent : v->active;
    desk.pages = (count + THREAD_ROWS - 1) / THREAD_ROWS;
    desk.page = v->page;
    char b[128], age[24];
    if (inbox) snprintf(b, sizeof b, "%d unread  ·  %d total", v->recent, v->active);
    else if (count && v->projects)
        snprintf(b, sizeof b, "%d project%s  ·  %d thread%s", v->projects, v->projects == 1 ? "" : "s",
                 count, count == 1 ? "" : "s");
    else if (count) snprintf(b, sizeof b, "%d thread%s", count, count == 1 ? "" : "s");
    else snprintf(b, sizeof b, "%s", desk.route ? seat->status : S.ai[desk.who].status);
    set(desk.summary, b);
    show(desk.empty, !count);
    if (!count && inbox) {
        set(desk.empty, desk.tab ? "You're caught up" : "No finished tasks yet");
        set(desk.hint, desk.tab ? "Tap All to revisit finished tasks." : "When a turn finishes, it stays here for up to two days.");
    } else if (!count) {
        set(desk.empty, desk.tab ? "No recent threads" : "No active threads");
        bool limited = !desk.tab && desk.who == AI_CLAUDE && !strncmp(S.ai[0].status, "Code ", 5);
        set(desk.hint, limited ? "Claude Desktop is unavailable. Only Claude Code is visible." :
            desk.tab ? "Finished and idle threads appear here for two days." :
            v->recent ? "Tap Recent to see finished and idle threads." : "New work will appear here automatically.");
    } else set(desk.hint, "");
    int selected = -1;
    for (int i = 0; i < THREAD_ROWS; i++) {
        show(desk.rows[i].box, i < v->count);
        if (i >= v->count) continue;
        const thread_row_t *r = &v->rows[i];
        snprintf(b, sizeof b, "%s%s%s", r->project, r->source[0] ? "   ·   " : "", r->source);
        set(desk.rows[i].project, b);
        set(desk.rows[i].title, r->title);
        set(desk.rows[i].state, inbox ? (r->unread ? "Unread" : "Read") : thread_state(r->mood));
        activity(desk.rows[i].state, inbox ? (r->unread ? MOOD_WAITING : MOOD_IDLE) : r->mood, inbox ? r->agent : desk.who);
        tint(desk.rows[i].project, inbox ? ACC[r->agent] : C_DIM);
        thread_age(age, sizeof age, r);
        set(desk.rows[i].age, age);
        if (desk.selected >= 0 && r->key == desk.expanded.key && !strcmp(r->title, desk.expanded.title) &&
            !strcmp(r->project, desk.expanded.project) && !strcmp(r->source, desk.expanded.source)) {
            selected = i;
            desk.expanded = *r;
            snprintf(b, sizeof b, "%s%s%s   ·   %s", r->source, r->source[0] ? "   ·   " : "", thread_state(r->mood), age);
            set(desk.full_status, b);
        }
    }
    // Never leave an old Working badge behind after the thread has moved on.
    desk.selected = selected;
    desk_footer();
}
static void build_desk(lv_obj_t *screen) {
    lv_obj_t *p = desk.panel = fill(screen, 0, 0, 800, 480, C_BG, 0);
    lv_obj_add_flag(p, LV_OBJ_FLAG_CLICKABLE);
    fill(p, 0, 0, 800, 88, C_CARD, 0);
    avatar_create(&desk.av, p, AI_CLAUDE, 3, C_CARD);
    lv_obj_set_pos(desk.av.canvas, 18, 5);
    desk.mail = fill(p, 26, 22, 64, 44, C_WAIT, 4);
    fill(desk.mail, 0, 4, 64, 4, 0xE2914A, 0);
    for (int i = 0; i < 8; i++) {
        fill(desk.mail, i * 4, 6 + i * 3, 4, 5, C_CARD, 0);
        fill(desk.mail, 60 - i * 4, 6 + i * 3, 4, 5, C_CARD, 0);
    }
    desk.name = text(p, 118, 10, 285, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    desk.summary = text(p, 118, 48, 315, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    for (int i = 0; i < 2; i++)
        desk.tabs[i] = button(p, 437 + 177 * i, 16, 166, 56, i ? "Recent" : "Active",
                              &font_20, on_desk, (void *)(intptr_t)i);
    for (int i = 0; i < THREAD_ROWS; i++) {
        lv_obj_t *r = desk.rows[i].box = box(p, 0, 90 + i * 78, 800, 78);
        lv_obj_add_event_cb(r, expand_thread, LV_EVENT_PRESSED, (void *)(intptr_t)i);
        lv_obj_add_event_cb(r, expand_thread, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        lv_obj_set_style_bg_color(r, H(C_BTN), LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(r, 255, LV_STATE_PRESSED);
        if (i) fill(r, 22, 0, 756, 1, C_LINE, 0);
        // A tiny stepped file folder, using the same pixel grid as the office.
        fill(r, 24, 26, 15, 5, 0xDEA35C, 0);
        fill(r, 24, 30, 30, 18, 0xDEA35C, 0);
        fill(r, 27, 33, 24, 10, 0xFFF3D1, 0);
        fill(r, 24, 36, 30, 14, 0xFFCF7A, 0);
        desk.rows[i].project = text(r, 75, 10, 520, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, "");
        desk.rows[i].title = text(r, 75, 37, 520, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        desk.rows[i].state = status_label(r, 608, 9, 135);
        desk.rows[i].age = text(r, 608, 43, 135, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
        text(r, 751, 25, 30, &font_20, C_DIM, LV_TEXT_ALIGN_CENTER, ">");
    }
    desk.empty = text(p, 20, 201, 760, &font_28, C_TEXT, LV_TEXT_ALIGN_CENTER, "");
    desk.hint = text(p, 20, 250, 760, &font_20, C_DIM, LV_TEXT_ALIGN_CENTER, "");
    desk.focus = fill(p, 0, 90, 800, 312, C_BG, 0);
    lv_obj_add_flag(desk.focus, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(desk.focus, on_desk, LV_EVENT_CLICKED, (void *)(intptr_t)-1);
    desk.full_project = text(desk.focus, 30, 24, 740, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    desk.full_title = text(desk.focus, 30, 70, 740, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    lv_obj_set_height(desk.full_title, 174);
    lv_label_set_long_mode(desk.full_title, LV_LABEL_LONG_MODE_WRAP);
    desk.full_status = text(desk.focus, 30, 254, 740, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    fill(p, 0, 403, 800, 1, C_LINE, 0);
    desk.back = button(p, 18, 415, 186, 54, "", &font_20, on_desk, (void *)(intptr_t)-1);
    desk.prev = button(p, 382, 415, 136, 54, "Previous", &font_20, on_desk, (void *)2);
    desk.page_no = text(p, 518, 430, 130, &font_20, C_TEXT, LV_TEXT_ALIGN_CENTER, "");
    desk.next = button(p, 648, 415, 134, 54, "Next", &font_20, on_desk, (void *)3);
    desk.all_read = button(p, 215, 415, 156, 54, "Mark all read", &font_20, on_thread_action, NULL);
    desk.open = button(p, 565, 415, 217, 54, "Open thread", &font_20, on_thread_action, NULL);
    desk.read = button(p, 369, 415, 182, 54, "Mark read", &font_20, on_thread_action, NULL);
    lv_obj_set_style_bg_color(desk.open, H(0x1F4A3C), 0);
    tint(lv_obj_get_child(desk.open, 0), ACC[AI_CODEX]);
    lv_obj_add_event_cb(desk.open, on_thread_action, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(desk.read, on_thread_action, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(desk.all_read, on_thread_action, LV_EVENT_PRESSED, NULL);
    show(p, false);
}


static void layout_ai(int off) {
    int n = 0, k = 0;
    ai_off = off;
    for (int i = 0; i < AI_COUNT; i++) n += !(off >> i & 1);
    show(ai_empty, !n);
    for (int i = 0; i < AI_COUNT; i++) {
        bool on = !(off >> i & 1);
        show(col[i].box, on);
        if (!on) continue;
        // Split a lone card horizontally so related readings stay together.
        bool solo = n == 1;
        int cell = 788 / n, width = cell - 8;
        lv_obj_set_x(col[i].box, 10 + k++ * cell);
        lv_obj_set_width(col[i].box, width);
        int center = solo ? 137 : (width + 110) / 2;
        lv_obj_set_pos(col[i].av.canvas, solo ? center - 56 : 4, solo ? 35 : 7);
        lv_obj_t *labels[] = {col[i].name, col[i].status, col[i].model};
        int y[] = {9, 46, 82};
        int span = solo ? 240 : width - 124;
        for (int j = 0; j < 3; j++) {
            int size = j == 1 && span > 112 ? 112 : span;
            lv_obj_set_pos(labels[j], center - size / 2, y[j] + (solo ? 137 : 0));
            lv_obj_set_width(labels[j], size);
        }
        int x = solo ? 280 : 14, w = width - x - 14;
        lv_obj_set_pos(col[i].ctx, x, solo ? 34 : 112);
        lv_obj_set_pos(col[i].ctxsub, x + w - 118, solo ? 40 : 118);
        lv_obj_set_pos(col[i].ctxbar, x, solo ? 94 : 166);
        lv_obj_set_width(col[i].ctxbar, w);
        meter_place(&col[i].h5, x, solo ? 144 : 196, w);
        meter_place(&col[i].wk, x, solo ? 222 : 248, w);
    }
}
static void build_ai(lv_obj_t *p) {
    for (int i = 0; i < AI_COUNT; i++) {
        lv_obj_t *c = col[i].box = fill(p, 0, 0, 254, 300, C_CARD, 12);
        lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(c, H(C_BTN), LV_STATE_PRESSED);
        lv_obj_add_event_cb(c, on_col, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        avatar_create(&col[i].av, c, i, 4, C_CARD);
        clickable_face(&col[i].av, i);
        col[i].name = text(c, 0, 0, 0, &font_28, ACC[i], LV_TEXT_ALIGN_CENTER, NAME[i]);
        col[i].status = status_label(c, 0, 0, 0);
        col[i].model = text(c, 0, 0, 0, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "");
        col[i].ctx = text(c, 0, 0, 108, &font_44, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        col[i].ctxsub = text(c, 0, 0, 118, &font_16, C_DIM, LV_TEXT_ALIGN_RIGHT, "");
        lv_obj_set_height(col[i].ctxsub, 42); lv_label_set_long_mode(col[i].ctxsub, LV_LABEL_LONG_MODE_WRAP);
        col[i].ctxbar = bar(c, 0, 0, 226, 14, ACC[i]);
        col[i].h5 = meter(c, 0, 0, 226, ACC[i]);
        col[i].wk = meter(c, 0, 0, 226, ACC[i]);
    }
    ai_empty = text(p, 20, 130, 760, &font_20, C_DIM, LV_TEXT_ALIGN_CENTER, "No AI agents found on this Mac\nInstall Claude, Codex or Antigravity and it appears here");
    lv_obj_set_height(ai_empty, 60);
    layout_ai(0);
    static const char *L[5] = {"CPU", "Memory", "Disk", "Battery", "Download"};

    for (int i = 0; i < 5; i++) {
        static const int X[5] = {20, 130, 330, 450, 580};
        text(p, X[i], 316, 200, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, L[i]);
        strip[i] = text(p, X[i], 334, i == 4 ? 204 : 190, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    }
}
static void build_sessions(lv_obj_t *p) {
    for (int i = 0; i < MAX_SES; i++) {
        lv_obj_t *r = row[i].row = box(p, 0, i * 53, 800, 53);
        lv_obj_add_event_cb(r, on_row, LV_EVENT_PRESSED, (void *)(intptr_t)i);
        lv_obj_set_style_bg_color(r, H(0x202E40), LV_STATE_PRESSED); lv_obj_set_style_bg_opa(r, 255, LV_STATE_PRESSED);
        lv_obj_add_event_cb(r, on_row, LV_EVENT_CLICKED, (void *)(intptr_t)i);
        if (i) fill(r, 20, 0, 760, 1, C_LINE, 0);
        avatar_create(&row[i].av, r, AI_CLAUDE, 1, C_BG);
        clickable_face(&row[i].av, AI_COUNT + i);
        lv_obj_set_pos(row[i].av.canvas, 20, 14);
        row[i].title = text(r, 60, 5, 372, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        row[i].sub = text(r, 60, 29, 372, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
        row[i].bar = bar(r, 446, 22, 110, 10, C_TEXT);
        row[i].pct = text(r, 566, 15, 70, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        row[i].st = status_label(r, 650, 10, 130);
    }
    ses_empty = text(p, 20, 150, 760, &font_20, C_DIM, LV_TEXT_ALIGN_CENTER, "No AI sessions in the last two days");
}
static void build_mac(lv_obj_t *p) {
    text(p, 20, 4, 200, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "CPU, last 2 minutes");
    m_cpu = text(p, 300, 0, 160, &font_44, C_TEXT, LV_TEXT_ALIGN_RIGHT, "");
    chart = lv_chart_create(p);
    lv_obj_remove_style_all(chart);
    lv_obj_set_pos(chart, 20, 60); lv_obj_set_size(chart, 440, 140);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE); lv_chart_set_point_count(chart, 120);
    lv_chart_set_axis_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
    lv_chart_set_div_line_count(chart, 3, 0);
    lv_obj_set_style_line_color(chart, H(C_LINE), 0); lv_obj_set_style_line_width(chart, 1, 0);
    lv_obj_set_style_line_width(chart, 3, LV_PART_ITEMS); lv_obj_set_style_size(chart, 0, 0, LV_PART_INDICATOR);
    ser = lv_chart_add_series(chart, H(C_MAC), LV_CHART_AXIS_PRIMARY_Y);
    text(p, 20, 222, 200, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "Busiest apps");
    for (int i = 0; i < MAX_TOP; i++) {
        m_top[i] = text(p, 20, 246 + i * 30, 340, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
        m_topv[i] = text(p, 360, 246 + i * 30, 100, &font_20, C_DIM, LV_TEXT_ALIGN_RIGHT, "");
    }
    fill(p, 490, 10, 1, 350, C_LINE, 0);
    m_mem = meter(p, 520, 10, 260, C_MAC); m_dsk = meter(p, 520, 78, 260, C_MAC); m_bat = meter(p, 520, 146, 260, C_MAC);
    text(p, 520, 222, 200, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "Network");
    m_net = text(p, 520, 246, 260, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    lv_obj_set_height(m_net, 80); lv_label_set_long_mode(m_net, LV_LABEL_LONG_MODE_WRAP);
}
static lv_obj_t *fader(lv_obj_t *p, int y, const char *name, lv_obj_t **val) {
    text(p, 20, y, 200, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, name);
    *val = text(p, 320, y, 100, &font_20, C_DIM, LV_TEXT_ALIGN_RIGHT, "");
    lv_obj_t *s = lv_slider_create(p);
    lv_obj_remove_style_all(s);
    lv_obj_set_pos(s, 34, y + 40); lv_obj_set_size(s, 372, 14); lv_obj_set_ext_click_area(s, 18);
    lv_obj_set_style_bg_color(s, H(C_TRACK), 0); lv_obj_set_style_bg_opa(s, 255, 0); lv_obj_set_style_radius(s, 7, 0);
    lv_obj_set_style_bg_color(s, H(C_MAC), LV_PART_INDICATOR); lv_obj_set_style_bg_opa(s, 255, LV_PART_INDICATOR); lv_obj_set_style_radius(s, 7, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(s, H(C_TEXT), LV_PART_KNOB); lv_obj_set_style_bg_opa(s, 255, LV_PART_KNOB);
    lv_obj_set_style_radius(s, 99, LV_PART_KNOB); lv_obj_set_style_pad_all(s, 8, LV_PART_KNOB);
    lv_obj_add_event_cb(s, on_fader, LV_EVENT_VALUE_CHANGED, NULL); lv_obj_add_event_cb(s, on_fader, LV_EVENT_RELEASED, NULL);
    return s;
}
static void build_controls(lv_obj_t *p) {
    c_vol = fader(p, 4, "Volume", &c_volv);
    c_mic = fader(p, 84, "Microphone", &c_micv);
    fill(p, 20, 164, 400, 1, C_LINE, 0);
    c_np = text(p, 20, 176, 400, &font_20, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    c_np2 = text(p, 20, 203, 400, &font_16, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    button(p, 20, 236, 126, 58, LV_SYMBOL_PREV, &lv_font_montserrat_28, on_cmd, "{\"cmd\":\"media\",\"act\":\"prev\"}");
    c_play = button(p, 157, 236, 126, 58, LV_SYMBOL_PLAY, &lv_font_montserrat_28, on_play, NULL);
    button(p, 294, 236, 126, 58, LV_SYMBOL_NEXT, &lv_font_montserrat_28, on_cmd, "{\"cmd\":\"media\",\"act\":\"next\"}");
    button(p, 20, 306, 152, 58, "Dimmer", &font_20, on_bright, (void *)(intptr_t)-1);
    text(p, 176, 312, 88, &font_16, C_DIM, LV_TEXT_ALIGN_CENTER, "Screen");
    c_briv = text(p, 176, 334, 88, &font_20, C_TEXT, LV_TEXT_ALIGN_CENTER, "--");
    button(p, 268, 306, 152, 58, "Brighter", &font_20, on_bright, (void *)(intptr_t)1);
    b_mute = button(p, 450, 4, 160, 82, "Mute", &font_20, on_mute, NULL);
    b_mm = button(p, 620, 4, 160, 82, "Mic off", &font_20, on_mic_mute, NULL);
    b_caf = button(p, 450, 97, 160, 82, "Keep awake", &font_20, on_caf, NULL);
    button(p, 620, 97, 160, 82, "Screenshot", &font_20, on_sys, "screenshot");
    button(p, 450, 190, 160, 82, "Hide others", &font_20, on_sys, "hide_others");
    button(p, 620, 190, 160, 82, "Plain paste", &font_20, on_sys, "plain_paste");
    b_focus = button(p, 450, 283, 160, 82, "Focus 25 min", &font_20, on_focus, NULL);
    b_lock = button(p, 620, 283, 160, 82, "Lock Mac", &font_20, on_sys, "lock");
}

static void animate(lv_timer_t *t) {
    (void)t;
    if (!lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN)) avatar_draw(&al.av);
    if (bulletin_visible()) {
        bulletin_tick();
        return;
    }
    if (!lv_obj_has_flag(report, LV_OBJ_FLAG_HIDDEN)) {
        if (lv_display_get_inactive_time(lv_display_get_default()) >= 90000) close_report(true);
        return;
    }
    if (desk.who >= 0) {
        if (lv_display_get_inactive_time(lv_display_get_default()) >= 90000) ui_inspect(-1);
        else {
            if (desk.who != INBOX) avatar_draw(&desk.av);
            bool missing = !desk.ready || lv_tick_elaps(desk.received) > 3200;
            if (lv_tick_elaps(desk.sent) > (missing ? 3200u : 6000u)) request_threads();
        }
        return;
    }
    if (office_visible()) {
        // One evening edition during an idle office. Never interrupt a task,
        // question, focus session or scene. The page returns on its own.
        if (S.plus && bulletin_evening_due() && focus_left < 0 && !*office_action() &&
            lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN) &&
            lv_display_get_inactive_time(lv_display_get_default()) >= 180000) {
            bool busy = false;
            for (int i = 0; i < AI_COUNT; i++) busy |= S.ai[i].mood == MOOD_WORKING || S.ai[i].mood == MOOD_WAITING;
            if (!busy) {
                open_bulletin(DAILY_PAGE, true);
                return;
            }
        }
        office_tick();
        return;
    }
    if (office_ready && live && have && focus_left < 0 && lv_display_get_inactive_time(lv_display_get_default()) >= 180000) {
        ui_show(OFFICE_PAGE);
        if (office_visible()) return;
    }
    if (!lv_obj_has_flag(page[0], LV_OBJ_FLAG_HIDDEN)) {
        for (int i = 0; i < AI_COUNT; i++) if (!(ai_off >> i & 1)) avatar_draw(&col[i].av);
    } else if (!lv_obj_has_flag(page[1], LV_OBJ_FLAG_HIDDEN)) {
        for (int i = 0; i < S.n_ses && i < MAX_SES; i++) {
            if (row[i].av.mood == MOOD_WORKING || row[i].av.mood == MOOD_WAITING || row[i].av.mood == MOOD_FINISHED) avatar_draw(&row[i].av);
        }
    }
}
static void toast_hide(lv_timer_t *t) { lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN); lv_timer_pause(t); }
void ui_toast(const char *m, bool ok) {
    lv_label_set_text(lv_obj_get_child(toast, 0), m);
    lv_obj_set_style_border_color(toast, H(ok ? 0x5FE0B0 : C_BAD), 0);
    lv_obj_remove_flag(toast, LV_OBJ_FLAG_HIDDEN);
    lv_timer_reset(toast_timer); lv_timer_resume(toast_timer);
}
void ui_dim(int b) {
    static lv_obj_t *shade; static int now = 100;
    if (b == now) return;
    now = b;
    if (!shade) shade = fill(lv_layer_sys(), 0, 0, 800, 480, 0, 0);
    lv_obj_set_style_bg_opa(shade, (100 - b) * 255 / 100, 0);
    show(shade, b < 100);
}
void ui_updating(void) {
    lv_obj_t *o = fill(lv_layer_top(), 0, 0, 800, 480, C_BG, 0);
    text(o, 20, 184, 760, &font_44, C_TEXT, LV_TEXT_ALIGN_CENTER, "Updating the display");
    text(o, 20, 250, 760, &font_20, C_DIM, LV_TEXT_ALIGN_CENTER, "It goes dark for about a minute, then starts by itself. Keep it plugged in.");
}
void ui_link(bool on) {
    if (on == live && have) return;
    live = on;
    if (!on) {
        if (bulletin_visible()) {
            bulletin_close(false);
            show(body, true);
        }
        close_report(false);
        close_desk(false);
        office_close();
        if (office_ready) life_offline();
        show(al.box, false);
    } else
        lv_display_trigger_activity(lv_display_get_default());
    set(l_link, on ? "" : have ? host("No data from the Mac", "No data from the PC") : "Waiting for the computer");
    lv_obj_set_style_opa(body, on ? 255 : have ? 90 : 0, 0);
    if (!on) for (int i = 0; i < AI_COUNT; i++) col[i].av.mood = MOOD_ASLEEP;
    update_hdr();
    update_ai_dot();
}

void ui_update(const state_t *s) {
    char b[96];
    S = *s; have = true; ui_link(true);
    if (office_ready) life_observe(s);
    set(l_time, s->time); set(l_date, s->date);
    set(lv_obj_get_child(tabs[2], 0), host("Mac", "PC")); set(lv_obj_get_child(b_lock, 0), host("Lock Mac", "Lock PC"));
    set(ai_empty, host("No AI agents found on this Mac\nInstall Claude, Codex or Antigravity and it appears here",
                       "No AI agents found on this PC\nInstall Claude, Codex or Antigravity and it appears here"));
    int off = 0;
    for (int i = 0; i < AI_COUNT; i++) off |= (s->ai[i].off ? 1 : 0) << i;
    if (off != ai_off) layout_ai(off);
    for (int i = 0; i < AI_COUNT; i++) {
        const ai_t *a = &s->ai[i];
        col[i].av.mood = a->mood; col[i].av.low = a->h5 >= 85 || a->wk >= 85;
        set(col[i].status, !strcmp(a->status, "No recent chats") ? "Inactive" : a->status);
        set(col[i].model, a->model);
        activity(col[i].status, a->mood, i);
        int pct = context_percent(a);
        if (pct >= 0) { snprintf(b, sizeof b, "%d%%", pct); set(col[i].ctx, b); snprintf(b, sizeof b, "context\n%dk of %dk", a->ctx_k, a->win_k); set(col[i].ctxsub, b); }
        else if (a->ctx_k >= 0) { snprintf(b, sizeof b, "%dk", a->ctx_k); set(col[i].ctx, b); set(col[i].ctxsub, "context tokens,\nsize unknown"); }
        else { set(col[i].ctx, "--"); set(col[i].ctxsub, a->note); }
        tint(col[i].ctx, pct < 0 ? C_DIM : level(pct, C_TEXT));
        show(col[i].ctxbar, pct >= 0);
        setbar(col[i].ctxbar, pct, ACC[i]);
        setlimit(&col[i].h5, "5-hour", a->h5, a->h5r, a->h5f, ACC[i]);
        setlimit(&col[i].wk, "Weekly", a->wk, a->wkr, a->wkf, ACC[i]);
    }
    snprintf(b, sizeof b, "%d%%", s->cpu); set(strip[0], b); set(m_cpu, b); tint(strip[0], level(s->cpu, C_TEXT));
    snprintf(b, sizeof b, "%s", s->ramtxt); set(strip[1], b); tint(strip[1], level(s->ram, C_TEXT));
    snprintf(b, sizeof b, "%d%%", s->dsk); set(strip[2], b); tint(strip[2], level(s->dsk, C_TEXT));
    snprintf(b, sizeof b, "%d%%", s->bat); set(strip[3], b); tint(strip[3], s->bat <= 10 && !s->ac ? C_BAD : s->bat <= 25 && !s->ac ? C_WARN : C_TEXT);
    char d[16], u[16];
    if (s->dn >= 1000) snprintf(d, sizeof d, "%.1f MB/s", s->dn / 1024.0); else snprintf(d, sizeof d, "%d KB/s", s->dn);
    if (s->up >= 1000) snprintf(u, sizeof u, "%.1f MB/s", s->up / 1024.0); else snprintf(u, sizeof u, "%d KB/s", s->up);
    set(strip[4], d);
    snprintf(b, sizeof b, "%s down\n%s up", d, u); set(m_net, b);
    if (!last_chart || lv_tick_elaps(last_chart) >= 950) {
        last_chart = lv_tick_get() | 1;
        lv_chart_set_next_value(chart, ser, s->cpu);
    }
    snprintf(b, sizeof b, "Memory, %s", s->ramtxt); set(m_mem.label, b);
    snprintf(b, sizeof b, "%d%%", s->ram); set(m_mem.value, b); tint(m_mem.value, level(s->ram, C_TEXT)); setbar(m_mem.bar, s->ram, C_MAC);
    set(m_dsk.label, "Disk"); snprintf(b, sizeof b, "%d%%", s->dsk); set(m_dsk.value, b); tint(m_dsk.value, level(s->dsk, C_TEXT)); setbar(m_dsk.bar, s->dsk, C_MAC);
    set(m_bat.label, s->ac ? "Battery, plugged in" : "Battery"); snprintf(b, sizeof b, "%d%%", s->bat); set(m_bat.value, b);
    uint32_t bat_c = !s->ac && s->bat <= 10 ? C_BAD : !s->ac && s->bat <= 25 ? C_WARN : 0x5FE0B0;
    tint(m_bat.value, !s->ac && s->bat <= 10 ? C_BAD : !s->ac && s->bat <= 25 ? C_WARN : C_TEXT);
    lv_bar_set_value(m_bat.bar, s->bat, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(m_bat.bar, H(bat_c), LV_PART_INDICATOR);
    for (int i = 0; i < MAX_TOP; i++) {
        set(m_top[i], i < s->n_top ? s->top[i].name : "");
        if (i < s->n_top) snprintf(b, sizeof b, "%d%%", s->top[i].cpu); else b[0] = 0;
        set(m_topv[i], b);
    }
    for (int i = 0; i < MAX_SES; i++) {
        if (i >= s->n_ses) { lv_obj_add_flag(row[i].row, LV_OBJ_FLAG_HIDDEN); continue; }
        const ses_t *r = &s->ses[i];
        lv_obj_remove_flag(row[i].row, LV_OBJ_FLAG_HIDDEN);
        if (row[i].av.who != r->ai || row[i].av.mood != r->mood) {
            row[i].av.who = r->ai; row[i].av.mood = r->mood;
            row[i].av.frame = 7 + i * 3;
            avatar_draw(&row[i].av);
        }
        set(row[i].title, r->title); set(row[i].sub, r->sub);
        if (r->pct >= 0) { snprintf(b, sizeof b, "%d%%", r->pct); lv_obj_remove_flag(row[i].bar, LV_OBJ_FLAG_HIDDEN); setbar(row[i].bar, r->pct, ACC[r->ai]); }
        else { lv_obj_add_flag(row[i].bar, LV_OBJ_FLAG_HIDDEN); if (r->ctx_k >= 0) snprintf(b, sizeof b, "%dk", r->ctx_k); else b[0] = 0; }
        set(row[i].pct, b); tint(row[i].pct, level(r->pct, C_TEXT));
        set(row[i].st, r->mood == MOOD_WORKING ? "Working" : r->mood == MOOD_WAITING ? "Your turn" : r->mood == MOOD_FINISHED ? "Finished" : r->age);
        activity(row[i].st, r->mood, r->ai);
    }
    if (s->n_ses) lv_obj_add_flag(ses_empty, LV_OBJ_FLAG_HIDDEN); else lv_obj_remove_flag(ses_empty, LV_OBJ_FLAG_HIDDEN);
    if (!held || lv_tick_elaps(held) > 2500) {
        held = 0;
        lv_slider_set_value(c_vol, s->vol, LV_ANIM_OFF); lv_slider_set_value(c_mic, s->mic, LV_ANIM_OFF);
        snprintf(b, sizeof b, "%d%%", s->vol); set(c_volv, b); snprintf(b, sizeof b, "%d%%", s->mic); set(c_micv, b);
    }
    if (s->bri >= 0) { snprintf(b, sizeof b, "%d%%", s->bri); set(c_briv, b); } else set(c_briv, "--");
    if (!ctl_held || lv_tick_elaps(ctl_held) > 900) {
        ctl_held = 0;
        toggle(b_mute, s->mut, "Unmute", "Mute", 0x5A2B24); toggle(b_mm, s->mm, "Mic on", "Mic off", 0x5A2B24);
        toggle(b_caf, s->caf, "Awake: on", "Keep awake", 0x1F4A3C);
        set(lv_obj_get_child(c_play, 0), s->mp ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    }
    update_alert(s);
    update_desk();
    update_report();
    if (bulletin_visible() && !S.plus)
        close_bulletin(false);
    else
        bulletin_update();
    office_sync(s, !lv_obj_has_flag(al.box, LV_OBJ_FLAG_HIDDEN));
    set(c_np, s->mt[0] ? s->mt : "Nothing playing"); set(c_np2, s->ma);
    update_hdr();
    update_ai_dot();
}

void ui_init(void (*send_line)(const char *)) {
    tx = send_line;
    lv_obj_t *sc = lv_screen_active();
    lv_obj_remove_style_all(sc);
    lv_obj_set_style_bg_color(sc, H(C_BG), 0); lv_obj_set_style_bg_opa(sc, 255, 0);
    lv_obj_remove_flag(sc, LV_OBJ_FLAG_SCROLLABLE);
    l_time = text(sc, 20, 6, 100, &font_28, C_TEXT, LV_TEXT_ALIGN_LEFT, "");
    l_date = text(sc, 106, 13, 300, &font_20, C_DIM, LV_TEXT_ALIGN_LEFT, "");
    l_link = text(sc, 410, 13, 370, &font_20, C_WARN, LV_TEXT_ALIGN_RIGHT, "Waiting for the computer");
    b_focus_hdr = button(sc, 570, 4, 126, 38, "Focus 25:00", &font_16, on_focus_hdr, NULL);
    lv_obj_set_style_bg_color(b_focus_hdr, H(0x3A3222), 0);
    lv_obj_set_style_radius(b_focus_hdr, 8, 0);
    tint(lv_obj_get_child(b_focus_hdr, 0), C_WAIT);
    lv_obj_add_flag(b_focus_hdr, LV_OBJ_FLAG_HIDDEN);
    b_office = button(sc, 448, 4, 112, 38, "Office", &font_20, on_tab, (void *)(intptr_t)OFFICE_PAGE);
    tint(lv_obj_get_child(b_office, 0), 0xffce87);
    lv_obj_add_flag(b_office, LV_OBJ_FLAG_HIDDEN);
    b_inbox = button(sc, 570, 4, 126, 38, "Inbox", &font_20, on_inbox, NULL);
    b_forecast = button(sc, 332, 4, 108, 38, "Forecast", &font_16, on_forecast, NULL);
    b_review = button(sc, 196, 4, 126, 38, "Review", &font_16, on_tab, (void *)(intptr_t)ATTENTION_PAGE);
    show(b_review, false);
    show(b_inbox, false);
    show(b_forecast, false);
    b_sleep = button(sc, 706, 4, 74, 38, "Sleep", &font_16, on_sleep, NULL);
    lv_obj_set_style_radius(b_sleep, 8, 0);
    tint(lv_obj_get_child(b_sleep, 0), C_DIM);
    lv_obj_add_flag(b_sleep, LV_OBJ_FLAG_HIDDEN);
    body = box(sc, 0, 46, 800, 372);
    for (int i = 0; i < 4; i++) page[i] = box(body, 0, 0, 800, 372);
    build_ai(page[0]); build_sessions(page[1]); build_mac(page[2]); build_controls(page[3]);
    for (int i = 0; i < 4; i++) { tabs[i] = button(sc, 20 + i * 192, 424, 184, 48, TAB[i], &font_20, on_tab, (void *)(intptr_t)i); }
    ai_dot = fill(tabs[0], 110, 18, 12, 12, C_WAIT, 6);
    lv_obj_add_flag(ai_dot, LV_OBJ_FLAG_HIDDEN);
    office_ready = office_init(sc, body);
    report = report_init(sc, on_report);
    build_desk(sc);
    bulletin_init(sc, &S, tx, close_bulletin);
    build_alert(sc);
    toast = fill(sc, 200, 356, 400, 52, C_TRACK, 10);
    lv_obj_set_style_border_width(toast, 2, 0);
    lv_obj_t *l = text(toast, 10, 12, 376, &font_20, C_TEXT, LV_TEXT_ALIGN_CENTER, "");
    (void)l;
    lv_obj_add_flag(toast, LV_OBJ_FLAG_HIDDEN);
    toast_timer = lv_timer_create(toast_hide, 2500, NULL); lv_timer_pause(toast_timer);
    lv_obj_set_style_opa(body, 0, 0);
    lv_timer_create(animate, 110, NULL); lv_timer_create(focus_tick, 1000, NULL);
    ui_show(0);
}
