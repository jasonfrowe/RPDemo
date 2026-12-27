#ifndef SCORE_H
#define SCORE_H

#include <stdbool.h>
#include <stdint.h>

// The score, its multiplier, and the kills that the bonus screen counts.
void score_reset(void);
void score_add(uint32_t points);

uint8_t score_for_enemy(uint8_t type);
void score_kill(uint8_t type);
uint16_t score_kills(uint8_t type); // in this level
void score_reset_kills(void);

// The multiplier grows with every second kill until the player is hit.
uint8_t score_multiplier(void);
void score_reset_multiplier(void);

uint32_t score_get(void);

// The high score. score_save() is false if it could not be stored.
uint32_t score_high(void);
void score_load(void);
bool score_save(void);

#endif // SCORE_H
