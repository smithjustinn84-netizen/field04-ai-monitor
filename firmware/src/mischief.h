#pragma once
#include "ui.h"

// The director only sees who can play. It can never change a session or its label.
typedef enum {
    QUIET,
    PLANE,
    COFFEE,
    FISHING,
    LASER,
    BUBBLE,
    NOTE,
    SNACK,
    UNPLUG,
    TICKLE,
    WAR,
    BOSS,
    RAVE,
    COPIER,
    PLOT,
    QUIT,
    LAUNCHER,
    INKOGNITO,
    STATIC_CLING,
    FROG_PRINCE,
    MAESTRO,
    POPCORN,
    ZERO_G,
    FLOWER_POWER,
    COPYCAT,
    ROCKET_FUEL,
    AUTO_PAT,
    DUCK_DROP,
    GAG_COUNT,
    KEYBOARD_CAT = GAG_COUNT,
    COFFEE_TRUCE,
    SIGNAL_HOME,
    SCENE_COUNT
} gag_t;
enum { BONK, CATCH, DUCK };
// A drop-in is one extra stage actor, never a fourth desk or app.
enum { PILOT = AI_COUNT, ARRIVE = 14, LEAVE = 15, MAIL_HIT = 13, CHASE = 18 };
enum { RIGHT_WINDOW = 1, RETURN_MAIL = 2 }; // flying guest flags
typedef enum { SIGNATURE_VISIT, BRING_GIFT, OLIVE_BRANCH, SKY_FIVE, CUP_TUSSLE, VISIT_COUNT } visit_t;
typedef struct {
    gag_t kind;
    int from, to, cast, outcome;
    bool payback;
    role_t rider;
    visit_t visit;
} prank_t;
static inline bool social_visit(prank_t p) { return p.rider && p.visit != SIGNATURE_VISIT; }
typedef struct {
    unsigned seen;
    role_t last;
    int last_target;
    uint8_t other_pranks;
    uint8_t score[ROLE_COUNT][AI_COUNT]; // remaining visits to remember an actual hit
} dropins_t;
typedef struct {
    uint8_t age, delay;
    gag_t cause;
} grudge_t;
typedef struct {
    uint32_t random;
    gag_t last[3];
    int last_plane;
    grudge_t owes[AI_COUNT][AI_COUNT]; // [victim][culprit]. RAM only. No flash writes.
} mischief_t;
typedef struct {
    const char *caption;
    int duration, impact; // 110ms acting beats; impact commits the joke to memory.
} cue_t;
extern const cue_t cues[SCENE_COUNT];
extern const cue_t greetings[VISIT_COUNT];
static inline int flight_end(prank_t p) {
    return ARRIVE + (social_visit(p) ? greetings[p.visit].duration : cues[p.kind].duration);
}

#define SEAT(i) (1 << (i))
static inline bool is_signature(gag_t k) { return k >= INKOGNITO && k < GAG_COUNT; }
int prank_impact(prank_t p);
int prank_duration(prank_t p);
uint32_t next_delay(mischief_t *m);
prank_t choose_prank(mischief_t *m, int eligible, bool night, bool plane_only);
gag_t signature_of(role_t role, int desk);
bool fits_pair(prank_t p, const avatar_t actors[AI_COUNT]);
bool visit_due(mischief_t *rng, const dropins_t *visits);
prank_t choose_dropin(mischief_t *rng, const dropins_t *visits, int regulars, const avatar_t actors[AI_COUNT]);
void record_dropin(dropins_t *visits, prank_t p, int beat);
prank_t visiting_prank(mischief_t *m, int eligible, bool night, bool plane_only,
                       const avatar_t actors[AI_COUNT], int requested);
prank_t next_story(int regulars, bool night, gag_t after);
void remember_prank(mischief_t *m, prank_t p);
bool can_play(prank_t p, int eligible, bool night);
