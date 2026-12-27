#ifndef SAMPLES_H
#define SAMPLES_H

#include <stdint.h>

// Recorded sounds, on the PCM device: one at a time, streamed from the ROM.
void samples_init(void);
void samples_play(uint8_t sample, uint8_t priority); // cuts off a lower one
void samples_update(void);

#endif // SAMPLES_H
