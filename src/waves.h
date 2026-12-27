#ifndef WAVES_H
#define WAVES_H

#include <stdbool.h>
#include <stdint.h>

#define WAVE_SIZE 5

// The waves of enemies that make up a level.
void waves_begin(uint8_t level);
void waves_update(void);
bool waves_done(void);

// One of the waves that a boss sends: call it once for each index.
void waves_boss_spawn(uint8_t type, uint8_t index);

#endif // WAVES_H
