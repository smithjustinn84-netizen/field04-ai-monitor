#pragma once
#include "stage.h"

// The album uses character identities. Borrowed desks, routes, model labels,
// project names and job ids never go to NVS.
typedef enum {
    STILL,
    SHARE,
    HANDSHAKE,
    CHEER,
    CUP_DUEL,
    SABOTAGE,
    RACE,
    SCHEME,
    PEACE,
    JOIN_IN,
    SHIELD,
    ORIGAMI,
    BIRD,
    MUGS,
    DOODLE,
    PAPER_NAP,
    TAIL_STASH,
    ROBOT,
    ALIGN,
    OIL,
    KEYBOARD,
    PADDLE,
    MEASURE,
    SHINY,
    INVERT,
    MOON,
    TWIN,
    ADOPT,
    GRAVITY,
    CAT_WALK,
    CAT_NAP,
    CAT_CUP,
    CAT_STAR,
    CAT_COG,
    CAT_CHAIR,
    CAT_GIFT,
    ARRIVAL,
    STACKS,
    LUNCH,
    FRIES,
    TOYS,
    SUNSET,
    BLANKETS,
    GHOST,
    RAIN,
    THUNDER,
    SNOW,
    LEAVES,
    HEIST,
    GAMES,
    CLONE,
    UFO,
    INSPECTOR,
    LAVA,
    TOWN,
    STARE,
    KIDS,
    BLACKOUT,
    MANY_HANDS,
    BIG_JOB,
    WIN_STREAK,
    RESERVES,
    SYNC,
    PEEK,
    KNOCK,
    DOT,
    TREAT,
    BUSTED,
    LIFE_COUNT
} scene_id_t;
typedef enum { HIDDEN, BONDS, COLLECTION, GUIDE, TITLES, GUESTS, GUEST_BONDS } panel_t;
typedef enum { CEILING, SKETCH, SNAPSHOT, WORKBENCH, PAWS, MESS, EVIDENCE_COUNT } trace_t;
typedef struct {
    int8_t bond;             // -12 .. 12
    int8_t morning, balance; // yesterday and the balance of today’s exchanges
    uint8_t cheers;
    uint8_t meetings, quiet, hits; // distinct days, days since, remembered air-mail hits
    uint16_t kind, trouble;        // saturating lifetime counts
    uint8_t offender;              // most recent unappeased instigator + 1
} friendship_t;
typedef struct {
    uint16_t date;        // month and day in a leap-year calendar, from the existing clock
    friendship_t pair[3]; // Claude/Codex, Codex/Gemini, Gemini/Claude
    uint8_t affection[3], evidence[EVIDENCE_COUNT], photo, stories, last_pilot;
} scrapbook_t;
// Slots 1..8 are the established characters, including the silver pilot.
// Other named models can share its art without inheriting its history.
enum { EXTRA_GUESTS = 4, GUEST_LIMIT = ROLE_COUNT + EXTRA_GUESTS };
typedef struct {
    friendship_t pair[GUEST_LIMIT - 1][AI_COUNT];
    uint32_t model[EXTRA_GUESTS];
} guestbook_t;
typedef struct {
    scene_id_t id;
    int a, b, mask, t, detail;
    bool preview, natural;
    uint8_t guest, guest_seat;
    visit_t airborne; // preview of a social call with three full desks
} moment_t;
typedef struct {
    int working, idle, finished, regulars, low, awards;
    int papers, jobs, streak[3], winner;
    uint32_t win_at;
} work_signals_t;
typedef struct {
    scrapbook_t memory;
    guestbook_t visitors;
    int seated[AI_COUNT], selected_guest;
    uint32_t fallback[EXTRA_GUESTS];
    char aliases[EXTRA_GUESTS][sizeof(((office_seat_t *)0)->name)];
    bool other_page;
    moment_t now;
    work_signals_t signals;
    uint32_t random, due, knock_at, left_at;
    scene_id_t recent[4];
    int hour, minute, weather, period, knocks, laser_x, laser_y, food_x, culprit;
    int cat_x, cat_y, purr;
    bool holding, blocked, dirty, saved, clock_ok;
    uint32_t saved_at;
    panel_t panel;
    int section;
} life_t;
extern life_t life;
extern const cue_t moments[LIFE_COUNT];

static inline int bond_index(int a, int b) { return (4 - a - b) % 3; }
static inline friendship_t *bond(int a, int b) { return &life.memory.pair[bond_index(a, b)]; }
static inline role_t guest_role(int guest) { return guest >= ROLE_COUNT ? VISITOR : (role_t)guest; }
static inline int partner_of(moment_t m) { return m.a == m.guest_seat ? m.b : m.a; }
static inline bool playing(void) { return life.now.id != STILL; }
static inline bool rehearsing(void) { return life.now.preview; }
static inline int duo(int a, int b) { return SEAT(a) | SEAT(b); }
static inline int ceiling_peg(int pilot) { return pilot == AI_GEMINI ? 264 : 137; }
enum { PLANE_STICKS = 65 };

void life_init(uint32_t seed);
void life_observe(const state_t *s);
void life_offline(void);
void life_load(void);
void life_checkpoint(uint32_t now);
void life_calendar(const char *date);
void life_meet(int a, int b, scene_id_t id, int effect, bool plane);
void friendship_change(friendship_t *f, int a, int b, scene_id_t id, int effect, bool plane);
void guest_seats(const state_t *s, int eligible);
const char *guest_name(int guest);
const friendship_t *guest_bond(int guest, int crew);
prank_t guest_flight(prank_t p, const dropins_t *v, int regulars);
void guest_landed(prank_t p, bool reply);
void guest_commit(moment_t m);
bool guest_demo(int guest, int crew, scene_id_t id);
scene_id_t guest_next(scene_id_t id, int crew);
const char *guest_caption(moment_t m);
void guest_delivery(int guest, int giver, int recipient, bool peace);
int life_impact(prank_t p);
void life_landed(prank_t p, bool natural);
void life_commit(moment_t m);
const char *life_rank(const friendship_t *f);
int favorite(void);
void life_signals(const state_t *s, int regulars, int finished, int awards, bool blocked);
bool life_valid(void);
void life_depart(void);
void life_cancel(void);
bool life_tick(bool available);
bool life_start(scene_id_t id, int a, int b, bool natural, bool preview);
bool life_demo(scene_id_t id, int a, int b);
int life_light(int light);
bool life_dim(void);
bool life_smooth(void);
void life_sketch(void);
void life_scenery(const sky_mask_t *sky, uint32_t t);
void life_after(void);
void life_cat_hit(int x, int y);
bool life_pet(int x, int y);

void album_init(lv_obj_t *parent);
void album_open(panel_t page);
void album_draw(void);
int album_tap(int x, int y);
int album_next(scene_id_t id);
void album_update(void);
#ifndef ESP_PLATFORM
void life_test_storage(bool corrupt);
void life_test_legacy(const scrapbook_t *old);
int life_writes(void);
moment_t life_choose(void);
#endif
