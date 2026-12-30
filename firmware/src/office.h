#pragma once
#include "ui.h"

// All positions in the room use a 400 x 240 grid, scaled 2x on the panel.
#define DESK_X(i) (68 + 132 * (i))
#define ROOM_W 400
#define ROOM_H 240
#define METER_X(seat, slot) (DESK_X(seat) + ((slot) - 1) * 40)
enum { CONTEXT_SLOT, FIVE_HOUR_SLOT, WEEK_SLOT, METER_COUNT };

#ifdef __cplusplus
extern "C" {
#endif
bool office_init(lv_obj_t *screen, lv_obj_t *dashboard);
bool office_visible(void);
uint16_t *office_preview_frame(const state_t *s, int group, uint32_t tick);
void office_open(const state_t *s);
void office_close(void);
void office_sync(const state_t *s, bool alert);
void office_tick(void);
uint32_t office_frame(void);
int office_throw_step(void);
void office_play(bool plane_only);
void office_invite(void);
void office_story(void);
void office_guests(void);
void office_life(int scene);
const char *office_action(void);
#ifdef __cplusplus
}
#endif
