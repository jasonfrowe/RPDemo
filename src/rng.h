#ifndef RNG_H
#define RNG_H

#include <stdint.h>

// Random numbers from a state that the caller keeps. The enemies, the pickups
// and the explosions each have their own, always seeded the same: a level
// plays the same way each time, and can be learned.
uint16_t rng_next(uint16_t *state);

// From min to max, both included.
int16_t rng_range(uint16_t *state, int16_t min, int16_t max);

#endif // RNG_H
