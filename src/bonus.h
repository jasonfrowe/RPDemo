#ifndef BONUS_H
#define BONUS_H

#include <stdbool.h>
#include <stdint.h>

// The screen after a level: it counts the kills, and pays for them.
void bonus_begin(uint8_t level);
bool bonus_update(void); // true once everything has been counted
void bonus_clear(void);

#endif // BONUS_H
