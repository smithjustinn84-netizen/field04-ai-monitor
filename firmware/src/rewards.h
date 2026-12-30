#pragma once
#include <stdint.h>

// The cabinet and the room share the same 20 x 20 pixel objects.
enum { REWARD_PLANT, REWARD_PENNANT, REWARD_BRONZE, REWARD_SILVER, REWARD_GOLD, REWARD_COUNT, ICON_SIZE = 20 };
extern const int milestones[REWARD_COUNT];
extern const char *const prizes[REWARD_COUNT];
int reward_level(int turns);
uint32_t reward_pixel(int agent, int prize, int x, int y);
