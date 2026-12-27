#ifndef BOSS_H
#define BOSS_H

#include <stdbool.h>
#include <stdint.h>
#include "motion.h"

#define BOSS_HEALTH 48

typedef enum {
    BOSS_FIGHTS,
    BOSS_EXPLODES,
    BOSS_LEAVES,
    BOSS_BEATEN, // and gone
    BOSS_ESCAPED, // as the time was up
} boss_state_t;

void boss_begin(uint8_t level);
boss_state_t boss_update(void); // one frame
boss_state_t boss_state(void);
void boss_reset(void); // take it off the screen

bool boss_touches(const box_t *player);

#endif // BOSS_H
