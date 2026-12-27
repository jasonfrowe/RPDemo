#ifndef SFX_H
#define SFX_H

#include <stdint.h>
#include "sfx_ids.h"

// Sound effects. Most play on the PSG, and the explosions are samples; which
// is which, and what's more important, is in tools/generate_sfx.py.
void sfx_init(void);
void sfx_play(uint8_t effect);
void sfx_update(void); // once a frame, after everything that may play one

#endif // SFX_H
