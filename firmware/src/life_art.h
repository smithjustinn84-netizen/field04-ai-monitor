#pragma once
#include "life.h"
#include "sketch.h"
#include <stdlib.h>

enum {
    RUBY = 0xef4761,
    SALMON = 0xff8867,
    INDIGO = 0x453551,
    GRAPE = 0x8452c9,
    SKYBLUE = 0x75cbee,
    STEEL = 0x476883,
    AMBER = 0xcc683c
};
static inline int sign_to(int a, int b) { return a < b ? 1 : -1; }
static inline int side(int who) { return who == JELLY ? -1 : 1; }
static inline bool involved(int i) { return (life.now.mask & SEAT(i)) != 0; }
static inline int step_at(int t, int at, int n, int from, int to) { return lerp(from, to, t - at, n); }
static inline int hold_at(int t, int begin, int end, int n, int amount) {
    return lerp(0, amount, t - begin, n) - lerp(0, amount, t - end, n);
}
static inline int actor_x(int i) { return show.body[i].x; }
static inline int actor_y(int i) { return show.body[i].y; }
static inline unsigned trim(int i) {
    if (show.body[i].av && show.body[i].av->role) return role_accent(show.body[i].av->role);
    return i == FOX ? SALMON : i == BOT ? MINT : 0xe0a3ff;
}
void reach(int i, int x, int y, int bow);
void chip(int x, int y, int w, int h, unsigned fill, unsigned shine);
void love_pixel(int x, int y, int s, unsigned color);
void biscuit(int x, int y, int bites);
void parcel(int x, int y, int t);
void little(int i, int x, int y, int pose, int t, int scale);
void paw(int x, int y, unsigned c);
void sparkle_pal(int x, int y, int t);
void paper_pile(int x, int y, int count);
void number(int x, int y, int n, int size, unsigned c);
void cup_prize(int x, int y, int tilt);
void bot_pal(int x, int y, int t, bool legs);
void sparkles(int x, int y, int t, unsigned c);
void life_social(void);
void sky_greeting(int recipient, int d, bool rivals);
void life_habit(void);
void life_resident(void);
void life_rare(void);
void life_day(void);
void life_work(void);
void life_play(void);
void life_ambient(void);
