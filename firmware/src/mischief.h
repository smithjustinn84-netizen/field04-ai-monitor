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
    GAG_COUNT,
    KEYBOARD_CAT = GAG_COUNT,
    COFFEE_TRUCE,
    SIGNAL_HOME,
    SCENE_COUNT
} gag_t;
enum { BONK, CATCH, DUCK };
typedef struct {
    gag_t kind;
    int from, to, cast, outcome;
    bool payback;
} prank_t;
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

#define SEAT(i) (1 << (i))
int prank_impact(prank_t p);
int prank_duration(prank_t p);
uint32_t next_delay(mischief_t *m);
prank_t choose_prank(mischief_t *m, int eligible, bool night, bool plane_only);
prank_t visiting_prank(mischief_t *m, int eligible, bool night, bool plane_only, gag_t previous);
prank_t next_story(int regulars, bool night, gag_t after);
void remember_prank(mischief_t *m, prank_t p);
bool can_play(prank_t p, int eligible, bool night);
