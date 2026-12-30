#pragma once
#include "office.h"
#include "mischief.h"

#define STAGE_H 180 // Pranks never paint over the meters or controls below the stage.
#define STAGE_PIXELS (ROOM_W * STAGE_H)
// One bit for each unobstructed sky pixel. The clock, vines, towers and
// mullions are painted once and stay in front of moving scenery.
#define SKY_H 96
typedef uint16_t sky_mask_t[SKY_H][ROOM_W / 16];
void room_paint(uint16_t *pixels, int lighting, int absent, int guests, sky_mask_t *sky);
void room_rewards(uint16_t *pixels, const int levels[AI_COUNT], sky_mask_t *sky);
void room_meter(uint16_t *pixels, int x, int y, int who, int pct, int phase);
void sky_draw(const sky_mask_t *sky, int light, uint32_t tick);

void stage_init(lv_obj_t *canvas, uint16_t *backdrop, uint16_t *scratch, uint16_t *pixels);
void stage_reset(int light, int off, int guests, bool dim, const int levels[AI_COUNT]);
void stage_ambient(uint32_t tick);
void stage_meter(int seat, int provider, int slot, int pct, int phase);
size_t stage_bytes(void);
void paint(int x, int y, int w, int h, unsigned color);
void stage_present(void);
int stage_prize(int who);
typedef struct {
    int page, partner, beat;
    role_t role;
    prank_t cue;
} gallery_t;
void draw_sketch(prank_t p, int beat, int half, uint32_t frame, avatar_t actors[AI_COUNT], int absent,
                 const gallery_t *gallery);
enum { PREVIEW_COLS = 4 };
role_t preview_role(int preview, int column);
bool sketch_smooth(prank_t p, int beat);

#ifndef ESP_PLATFORM
void office_seed(uint32_t seed);
void office_sky_time(uint32_t tick);
void office_direct(prank_t p);
void office_automatic(prank_t p);
void office_in_between(void);
void office_repaint(void);
prank_t office_current(void);
const mischief_t *office_history(void);
const mischief_t *office_visit_history(void);
const gallery_t *office_gallery(void);
int office_beat(void);
#endif
