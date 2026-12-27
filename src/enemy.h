#ifndef ENEMY_H
#define ENEMY_H

#include <stdbool.h>
#include <stdint.h>
#include "motion.h"

// The seven types, in the order of images/Enemies.aseprite. What each does is
// in the functions of the same names in enemy.c.
typedef enum {
    SNAKE,     // winds down the screen, one behind the other, and dives
    AMBUSHER,  // rises from below, stops and fires a burst
    RUNNER,    // goes around the edge of the screen
    SPRAYER,   // takes its place and fans shots across
    DIVER,     // descends, and then dives at the player
    INVADER,   // marches in formation, down a step at each side
    MINE,      // chases the player, and blows up
    NO_ENEMY = 0xFF, // a free slot
} enemy_type_t;

#define ENEMY_FIRST_IMAGE(type) ((uint8_t)((type) * ENEMY_FRAMES_PER_TYPE))

void enemies_reset(void); // for a new game
void enemies_clear(void); // off the screen, together with a boss
void enemies_update(void);

bool enemies_any(void);     // even exploding
uint8_t enemies_alive(void);
bool enemies_hit_player(const box_t *player); // the one that did blows up

// A new wave, led by this type and with this many invaders in formation.
// Returns its number.
uint8_t enemy_new_wave(enemy_type_t leader, uint8_t invaders);
bool enemies_in_wave(uint8_t wave);

// Adds one to the wave; index counts them. False if there's no free slot
// before end.
bool enemy_spawn(enemy_type_t type, uint8_t index, uint8_t end);

uint16_t enemy_random(void);

#endif // ENEMY_H
