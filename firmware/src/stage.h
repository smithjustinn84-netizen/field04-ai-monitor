#pragma once
#include "office.h"
#include "mischief.h"

#define STAGE_H 180 // Below this line the desk labels and buttons belong to LVGL.
#define STAGE_PIXELS (ROOM_W * STAGE_H)

void stage_init(lv_obj_t *canvas, uint16_t *backdrop, uint16_t *scratch, uint16_t *pixels);
void stage_reset(int light, int off, bool dim);
size_t stage_bytes(void);
void paint(int x, int y, int w, int h, unsigned color);
void stage_present(void);
void draw_sketch(prank_t p, int beat, int half, uint32_t frame, avatar_t actors[AI_COUNT], int absent);
bool sketch_smooth(prank_t p, int beat);

#ifndef ESP_PLATFORM
void office_seed(uint32_t seed);
void office_direct(prank_t p);
void office_in_between(void);
void office_repaint(void);
prank_t office_current(void);
const mischief_t *office_history(void);
int office_beat(void);
#endif
