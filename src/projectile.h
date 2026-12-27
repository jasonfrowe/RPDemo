#ifndef PROJECTILE_H
#define PROJECTILE_H

#include <stdbool.h>
#include <stdint.h>
#include "motion.h"

// Everything small that flies: shots, asteroids, pickups and explosions
// share one pool of 8x8 sprites.

// Frames of images/Projectiles.aseprite.
#define IMAGE_PLAYER_SHOT     0
#define IMAGE_ENEMY_SHOT      1
#define IMAGE_ENERGY          2
#define IMAGE_SPEED           3
#define IMAGE_POWER           4
#define IMAGE_ASTEROID        5 // to 7
#define IMAGE_BOSS_SHOT_LEFT  8
#define IMAGE_BOSS_SHOT_RIGHT 9
#define IMAGE_BLAST           10 // to 12

void projectiles_clear(void);
void projectiles_restart_pickups(void); // their order, for a new game
void projectiles_update(void);

// These do nothing when the pool is full. projectile_fire() is false then.
void projectile_fire_player(int16_t x, int16_t y);
bool projectile_fire(int16_t x, int16_t y, fix_t vx, fix_t vy, uint8_t image);
void projectile_explosion(int16_t x, int16_t y);
void projectile_asteroids(uint8_t count);

// Whether something hits the box, and is used up by that.
bool projectile_hits_enemy(const box_t *enemy);
bool projectile_hits_player(const box_t *player);

#endif // PROJECTILE_H
