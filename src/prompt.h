#ifndef PROMPT_H
#define PROMPT_H

#include <stdbool.h>
#include <stdint.h>

// PRESS BUTTON, for a screen that waits for the player.
#define PROMPT_ROW_MIDDLE 15
#define PROMPT_ROW_LOW    25

// Show it on this row, shortly. Until then a press does nothing, so one that
// was meant for the game can't skip the screen.
void prompt_open(uint8_t row);
void prompt_close(void);

// Call this once a frame with whether a button is held. True once it has been
// pressed and let go, all while the prompt showed: nothing is still held, and
// firing, when the game begins.
bool prompt_answered(bool held);

#endif // PROMPT_H
