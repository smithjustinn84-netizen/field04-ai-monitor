#pragma once
#include "ui.h"
lv_obj_t *report_init(lv_obj_t *screen, lv_event_cb_t action);
void report_draw(const state_t *s, bool awards, bool from_office);
void forecast_time(char *out, size_t length, int prediction);
