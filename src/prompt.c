#include "hud.h"
#include "prompt.h"

#define GUARD_FRAMES 60 // before the prompt shows

#define TEXT "PRESS BUTTON"
#define TEXT_COLS (sizeof(TEXT) - 1)
#define TEXT_COL  14

static enum { CLOSED, GUARD, SHOWN, RELEASED, PRESSED } state;
static uint8_t prompt_row, guard;

void prompt_open(uint8_t row)
{
    prompt_close();
    prompt_row = row;
    guard = GUARD_FRAMES;
    state = GUARD;
}

void prompt_close(void)
{
    if (state > GUARD)
        hud_clear(TEXT_COL, prompt_row, TEXT_COLS);
    state = CLOSED;
}

bool prompt_answered(bool held)
{
    switch (state) {
    case CLOSED:
        break;
    case GUARD:
        if (--guard == 0) {
            hud_text(TEXT_COL, prompt_row, TEXT);
            state = SHOWN;
        }
        break;
    case SHOWN:
        if (!held)
            state = RELEASED;
        break;
    case RELEASED:
        if (held)
            state = PRESSED;
        break;
    case PRESSED:
        if (!held) {
            prompt_close();
            return true;
        }
        break;
    }
    return false;
}
