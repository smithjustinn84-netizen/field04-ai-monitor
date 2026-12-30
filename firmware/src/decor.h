#pragma once
#include "ui.h"

// Shared pixel artwork, rendered at two scales in the room and the detail views.
typedef void (*pixel_box)(int x, int y, int w, int h, unsigned color);
extern const char *const furnishings[7];
extern const char *const growth[4];
int cat_level(int turns);
void draw_server(pixel_box b, int x, int y, int status, unsigned tick);
void draw_furniture(pixel_box b, int x, int y, int style, int owner, unsigned tick);
void draw_cat(pixel_box b, int x, int floor, int age, unsigned tick, bool flip, bool walking);
void draw_paper(pixel_box b, int x, int y, unsigned tick);
