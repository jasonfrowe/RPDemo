#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdint.h>
#include "xram.h"

// What the player wants to do, whichever way they say so.
//
//            Keyboard                                     Gamepad
//   Move     W A S D, arrows, keypad (7 9 1 3 diagonal)   D-pad or left stick
//   Fire     any other key                                A, B, X or Y
//   Pause    P, Pause or Enter                            Start or Select
//   Any      any key                                      any of these buttons
typedef enum {
    ACTION_UP = 0x01,
    ACTION_DOWN = 0x02,
    ACTION_LEFT = 0x04,
    ACTION_RIGHT = 0x08,
    ACTION_FIRE = 0x10,
    ACTION_PAUSE = 0x20,
    ACTION_ANY = 0x40,
} action_t;

void input_init(void);
void input_update(void); // once a frame

bool input_held(uint8_t actions);    // any of them
bool input_pressed(uint8_t actions); // since the last frame

// ---- JOYSTICK_SH.DAT ----
//
// GamepadMapper (gamepad_mapper.c) can bind more buttons, for a gamepad that
// the RIA gets wrong. They add to the ones above.
#define MAPPING_FILE "JOYSTICK_SH.DAT"

// The numbers are in the file, so they never change.
typedef enum {
    CONTROL_UP = 0,
    CONTROL_DOWN = 1,
    CONTROL_LEFT = 2,
    CONTROL_RIGHT = 3,
    CONTROL_A = 4,
    CONTROL_B = 5,
    CONTROL_X = 6,
    CONTROL_Y = 7,
    CONTROL_SELECT = 10,
    CONTROL_START = 11,
    CONTROLS = 12,
} control_t;

// After a byte with how many there are, the file has one of these for each.
// A field is one of the first four bytes of gamepad_player_t.
#define PAD_FIELDS 4
typedef struct
{
    uint8_t control;
    uint8_t field;
    uint8_t mask;
} mapping_t;

// The buttons of the first gamepad, or false if there isn't one.
bool input_read_pad(uint8_t pad[PAD_FIELDS]);

#endif // INPUT_H
