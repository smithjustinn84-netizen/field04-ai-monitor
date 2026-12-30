#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { AI_CLAUDE, AI_CODEX, AI_GEMINI, AI_COUNT };
enum { MOOD_ASLEEP, MOOD_IDLE, MOOD_WAITING, MOOD_WORKING, MOOD_FINISHED };
#define MAX_SES 7
#define THREAD_ROWS 4
#define MAX_TOP 4
typedef struct {            // Limits use -1 for no cap and -2 for an unavailable reading.
    int mood, ctx_k, win_k, h5, wk;
    char status[28], model[24], h5r[12], wkr[12], note[40];
    int off;                // 1 = not on this Mac, so it isn't shown
    int h5f, wkf;           // projected % at reset, negative minutes to cap, 0 if unknown
} ai_t;
static inline int context_percent(const ai_t *agent) {
    if (agent->ctx_k < 0 || agent->win_k <= 0) return -1;
    return (int)(((int64_t)agent->ctx_k * 100 + agent->win_k / 2) / agent->win_k);
}
typedef struct { int ai, mood, pct, ctx_k; char title[64], sub[48], age[10]; int key; } ses_t;
enum { OP_NONE, OP_READ, OP_WRITE, OP_TEST, OP_SEARCH, OP_ASK, OP_FAILED };
enum { GH_OFF, GH_CHECK, GH_RUNNING, GH_PASS, GH_FAIL, GH_STOP, GH_OFFLINE, GH_EMPTY };
typedef struct {
    int key;
    char project[32], title[48], elapsed[10];
    int op;
} task_t;
typedef struct {
    int status, key, number, done, total;
    char repo[35], branch[23], flow[45], job[41], sha[8];
} build_t;
typedef struct {
    char date[11], project[2][29];
    int wins[AI_COUNT], awards[AI_COUNT], turns[2], pranks;
} paper_t;
enum { DUE_NONE, DUE_ASK, DUE_FAIL, DUE_BUILD, DUE_QUIET, DUE_LIMIT };
enum { REVIEW_LIST = AI_COUNT + 1 };
typedef struct {
    int mood;
    char project[65], title[129], source[32], age[10];
    int key, agent;
    bool exact, unread;
    int reason;
} thread_row_t;
typedef struct {
    int agent, tab, page, token, active, recent, projects, count;
    thread_row_t rows[THREAD_ROWS];
    int through;
} thread_page_t;
typedef struct { char name[28]; int cpu; } top_t;
// A nonzero route is an Office-only partition of a provider's threads.
// AI, Sessions, limits and alerts always use the original ai[] records.
typedef struct {
    int provider, route, mood, ctx_k, win_k;
    char name[24], status[28];
} office_seat_t;
typedef struct {
    char time[8], date[24];
    ai_t ai[AI_COUNT];
    office_seat_t seats[AI_COUNT];
    ses_t ses[MAX_SES]; int n_ses;
    int cpu, ram, dsk, bat, ac, up, dn;
    char ramtxt[16];
    top_t top[MAX_TOP]; int n_top;
    int vol, mut, mic, mm, bri, caf, mp;
    char mt[64], ma[48];
    int pc;                 // 1 = a Linux or Windows computer, not a Mac
    int al_id, al_ai, al_ask; char al_title[64];   // the alert to show; id 0 means none
    bool browse;
    thread_page_t view;
    task_t tasks[AI_COUNT];
    int wins[AI_COUNT], unread;
    bool work;
    bool plus;
    int styles[AI_COUNT], season, weather, due;
    build_t build;
    paper_t paper[2];
} state_t;
void ui_init(void (*send_line)(const char *json));
void ui_set_sleep_cb(void (*cb)(void));
void ui_update(const state_t *s);
void ui_link(bool live);              // false greys the data out
void ui_toast(const char *msg, bool ok);
void ui_show(int page);
bool ui_inspect(int agent);           // tap on this avatar, or -1 to return
void ui_open_task(int key);
void ui_open_build(int key);
void ui_prank_landed(void);
void ui_inbox(void);
void ui_awards(void);
#define OFFICE_PAGE 4
#define INBOX_PAGE 5
#define FORECAST_PAGE 6
#define AWARDS_PAGE 7
#define ATTENTION_PAGE 8
#define BUILD_PAGE 9
#define STYLE_PAGE 10
#define DAILY_PAGE 11
void ui_dim(int brightness);           // 100 = normal; the backlight can't dim, so this darkens the picture
void ui_updating(void);               // covers everything; only a restart takes it away
// avatar.c
typedef enum {
    REGULAR, SONNET, NEON, FABLE, OPUS, CARBON, ASTRA, SOL, VISITOR, ROLE_COUNT
} role_t;
role_t avatar_role(const char *name);
const char *role_name(role_t role);
unsigned role_accent(role_t role);
enum { POSE_NORMAL, POSE_THROW, POSE_TRACK, POSE_HIT, POSE_LAUGH,
       POSE_PEEK, POSE_GLARE, POSE_PANIC, POSE_BLISS, POSE_NOM, POSE_SQUINT,
       POSE_LIGHTS_OUT, POSE_BOOT, POSE_TYPE, POSE_DANCE, POSE_WALK, POSE_SHY, POSE_FOCUS };
typedef struct {
    lv_obj_t *canvas;
    uint16_t *buf;
    int who, mood, scale;
    uint32_t bg;
    bool low;
    uint32_t frame;
    int pose, direction, beat;
    role_t role;
} avatar_t;
#define AV_W 28
#define AV_H 26
void avatar_create(avatar_t *a, lv_obj_t *parent, int who, int scale, uint32_t bg);
void avatar_draw(avatar_t *a);
typedef struct { uint32_t data[AV_H][AV_W]; } avatar_tile_t;
// Shared scratch tile. Consume before drawing the next actor.
const avatar_tile_t *avatar_tile(avatar_t *a);
#ifdef __cplusplus
}
#endif
