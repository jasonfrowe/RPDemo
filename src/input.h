#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>
#include <stdbool.h>
#include "xram.h"

// ============================================================================
// GAME ACTIONS
// ============================================================================
//
// Keyboard:
//   Move   W A S D, arrow keys, or keypad 8/4/6/2 (7/9/1/3 move diagonally)
//   Fire   any other key except P, Pause, Enter, Esc and Backspace
//   Pause  P, Pause, Enter or Esc
//   Menus  Enter or a fire key chooses; Esc or Backspace goes back
//   Start  any key ("PRESS BUTTON")
//
// Gamepad:
//   Move   D-Pad or left stick
//   Fire   A or X
//   Pause  Start
//   Menus  A chooses; B goes back; Start starts, or goes on
//   Start  A, B, X, Y or Start ("PRESS BUTTON")

typedef enum {
    ACTION_MOVE_UP,
    ACTION_MOVE_DOWN,
    ACTION_MOVE_LEFT,
    ACTION_MOVE_RIGHT,
    ACTION_FIRE,
    ACTION_PAUSE,
    ACTION_START,
    ACTION_OK,    // Chooses in a menu
    ACTION_BACK,  // Goes back in a menu
    ACTION_GO,    // Starts or goes on, whatever line of a menu is chosen
    ACTION_COUNT  // Total number of actions
} GameAction;

extern void init_input_system(void);
extern void handle_input(void);
extern bool is_action_pressed(GameAction action);
// Pressed this frame, and not in the one before
extern bool is_action_new(GameAction action);

#endif // INPUT_H
