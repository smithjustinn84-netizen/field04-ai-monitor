#pragma once
#include "stage.h"

// One prop grid unit is a pair of display pixels. A face pixel occupies
// three units. Anchor props to these positions even when a body is moving.
enum { FOX = AI_CLAUDE, BOT = AI_CODEX, JELLY = AI_GEMINI };
enum { INK = 0x14132c, CREAM = 0xfff7dc, GOLD = 0xffc44f, CYAN = 0x74efff, PINK = 0xff80cf, MINT = 0x65ffbf };
enum { QUESTION, BANG, LOVE, ANGER, DOTS, IDEA, PORTRAIT };
typedef struct {
    avatar_t *av;
    int x, y;
    bool mirror;
    uint8_t turn, squash; // quarter turns, then rows compressed up from the feet
} player_t;
typedef struct {
    prank_t gag;
    int t, sub, absent;
    bool mini; // the clock's preview stage, drawn above the real desks
    int pilot_x, pilot_y; // The masked saucer and its foreground hearts share a position.
    uint32_t frame;
    int pad_x, pad_y; // moving home of a drop-in guest, separate from the desks
    player_t body[AI_COUNT + 1];
} sketch_t;
extern sketch_t show;
static inline int actor_home(int who) {
    if (who == PILOT) return show.pad_x;
    return show.mini ? (show.body[who].av->role ? 94 : 306) : DESK_X(who);
}

int lerp(int a, int b, int t, int span);
int arc(int height, int t, int span);
int wave(int t);
void act(int who, int pose, int dir, int t, int dx, int dy);
void cast(void);
void atmosphere(void);
void work_sync(const state_t *s);
void work_time(uint32_t tick);
int office_weather(void);
int office_cat_age(void);
bool work_previewing(void);
int work_op(int who);
void work_poses(void);
void work_examples(int group);
void work_props(void);
void disco_lights(void);
void star(int x, int y, int r, unsigned c);
void stroke(int x, int y, int u, int v, int size, unsigned color);
void disc(int x, int y, int r, unsigned c);
void burst(int x, int y, int t, unsigned c);
void emote(int who, int what, int t);
void hand(int who, int x, int y, int end_x, int end_y, int bend);
void coffee_cup(int x, int y, int phase);
void plane(int x, int y, int dir, int pitch, int size, bool trail);
void page(int x, int y, int tilt, bool copy);
void bubble(int x, int y, int r);
void bubbles(int x, int y, int t);
void paper_spray(int x, int y, int t, int dir);
void shadow(int x, int y, int w);

void desk_sketch(void);
void group_sketch(void);
void plane_sketch(void);

void story_sketch(void);
void guest_sketch(void);
void flyby_sketch(void);
void draw_pilot(void);
bool guest_smooth(gag_t kind, int beat);
