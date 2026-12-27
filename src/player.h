#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include <stdint.h>
#include "layout.h"
#include "motion.h"

#define PLAYER_HEALTH 48

// Where the ship starts each level.
#define PLAYER_START_X ((SCREEN_WIDTH - PLAYER_SIZE) / 2)
#define PLAYER_START_Y ((SCREEN_HEIGHT - PLAYER_SIZE) * 2 / 3)

void player_reset(void);  // a new ship, for a new game
void player_update(void); // one frame of being played
void player_show(void);

// One frame of flying itself, straight ahead. True once it's there.
bool player_fly_to(int16_t x, int16_t y);
void player_idle(void); // staying where it is

int16_t player_x(void);
int16_t player_y(void);
box_t player_box(void); // the part that can be hit

bool player_is_safe(void); // it can't be hurt right now
void player_hurt(uint8_t damage);
void player_heal(uint8_t health);
void player_calm(void); // forget about the last hit
uint8_t player_health(void);
bool player_is_low(void);     // on health
bool player_is_flashing(void); // from a hit

bool player_is_destroyed(void);
bool player_is_gone(void); // destroyed, and the explosion is over
void player_respawn(void);

void player_speed_up(void);
void player_power_up(void);
uint8_t player_speed_pickups(void);
uint8_t player_power_pickups(void);

#endif // PLAYER_H
