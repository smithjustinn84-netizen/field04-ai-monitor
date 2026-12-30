#pragma once
#include "ui.h"
#ifdef __cplusplus
extern "C" {
#endif

void bulletin_init(lv_obj_t *screen, const state_t *state, void (*send)(const char *),
                   void (*exit_view)(bool forecast));
bool bulletin_visible(void);
void bulletin_open(int page, bool automatic);
void bulletin_close(bool notify);
void bulletin_update(void);
void bulletin_tick(void);
bool bulletin_evening_due(void);
void bulletin_motion_preview(int group);
#ifdef __cplusplus
}
#endif
