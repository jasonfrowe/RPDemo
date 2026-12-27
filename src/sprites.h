#ifndef SPRITES_H
#define SPRITES_H

#include <stdbool.h>
#include <stdint.h>

// Mode 5 sprites: the player, projectiles, enemies and bosses.
// These functions only change copies in RAM. sprites_commit() sends them to
// XRAM, and belongs right after vsync, while nothing is being drawn.
void sprites_init(void);
void sprites_commit(void);

void sprites_player(int16_t x, int16_t y);
void sprites_player_image(uint8_t frame);
void sprites_player_flash(bool on);
void sprites_player_engine(bool on);

void sprites_projectile(uint8_t slot, int16_t x, int16_t y);
void sprites_projectile_image(uint8_t slot, uint8_t frame);

void sprites_enemy(uint8_t slot, int16_t x, int16_t y, uint8_t frame);

// A boss, whose images start at first_frame.
void sprites_boss(int16_t x, int16_t y, uint8_t first_frame);
void sprites_boss_hide(void);

// The color of a boss's weak spot.
typedef enum {
    WEAK_SPOT_DARK, // it can't be hurt
    WEAK_SPOT_OPEN,
    WEAK_SPOT_HIT,
} weak_spot_t;
void sprites_weak_spot(weak_spot_t look);

#endif // SPRITES_H
