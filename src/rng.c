#include "rng.h"

// A linear congruential generator: one 16-bit multiply and one add.
uint16_t rng_next(uint16_t *state)
{
    *state = (uint16_t)(*state * 25173u + 13849u);
    return *state;
}

int16_t rng_range(uint16_t *state, int16_t min, int16_t max)
{
    uint16_t span = (uint16_t)(max - min + 1);
    return (int16_t)(min + rng_next(state) % span);
}
