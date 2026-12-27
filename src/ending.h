#ifndef ENDING_H
#define ENDING_H

#include <stdbool.h>

// What follows the last level, or the last ship.
void ending_begin(bool victory);

// One frame of it. True once it has been on the screen for long enough.
bool ending_update(void);

// Whether the logo is back on the screen, and the status isn't.
bool ending_shows_title(void);

#endif // ENDING_H
