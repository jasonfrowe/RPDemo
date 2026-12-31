#include <rp6502.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>
#include "hidkeys.h"
#include "input.h"

// Keycodes 0-3 of the keyboard bitmap are state, not keys: no key pressed,
// and the Num, Caps and Scroll Lock lamps.
#define KEYBOARD_STATE_BITS ((1 << KEYBOARD_NO_KEY) | (1 << KEYBOARD_NUM_LOCK) | \
                             (1 << KEYBOARD_CAPS_LOCK) | (1 << KEYBOARD_SCROLL_LOCK))

static const uint8_t up_keys[]    = {HID_KEY_W, HID_KEY_ARROW_UP,    HID_KEY_KEYPAD_8, HID_KEY_KEYPAD_7, HID_KEY_KEYPAD_9};
static const uint8_t down_keys[]  = {HID_KEY_S, HID_KEY_ARROW_DOWN,  HID_KEY_KEYPAD_2, HID_KEY_KEYPAD_1, HID_KEY_KEYPAD_3};
static const uint8_t left_keys[]  = {HID_KEY_A, HID_KEY_ARROW_LEFT,  HID_KEY_KEYPAD_4, HID_KEY_KEYPAD_7, HID_KEY_KEYPAD_1};
static const uint8_t right_keys[] = {HID_KEY_D, HID_KEY_ARROW_RIGHT, HID_KEY_KEYPAD_6, HID_KEY_KEYPAD_9, HID_KEY_KEYPAD_3};
static const uint8_t pause_keys[] = {HID_KEY_P, HID_KEY_PAUSE,       HID_KEY_ENTER,    HID_KEY_ESCAPE};
static const uint8_t back_keys[]  = {HID_KEY_ESCAPE, HID_KEY_BACKSPACE};
static const uint8_t go_keys[]    = {HID_KEY_P, HID_KEY_PAUSE};

// Keyboard state, copied from XRAM each frame
static keyboard_t keyboard;

// Every key that fires: all keys except the move, pause and back keys.
static uint8_t fire_keys[sizeof(keyboard.keys)];

// One bit per GameAction, computed once per frame by handle_input()
static uint16_t actions;
static uint16_t actions_before;

static void clear_fire_keys(const uint8_t *codes, uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        fire_keys[codes[i] >> 3] &= (uint8_t)~(1 << (codes[i] & 7));
    }
}

/**
 * Initialize input system
 */
void init_input_system(void)
{
    memset(fire_keys, 0xFF, sizeof(fire_keys));
    fire_keys[0] &= (uint8_t)~KEYBOARD_STATE_BITS;
    clear_fire_keys(up_keys, sizeof(up_keys));
    clear_fire_keys(down_keys, sizeof(down_keys));
    clear_fire_keys(left_keys, sizeof(left_keys));
    clear_fire_keys(right_keys, sizeof(right_keys));
    clear_fire_keys(pause_keys, sizeof(pause_keys));
    clear_fire_keys(back_keys, sizeof(back_keys));

    // The key that started the program isn't for the title's menu
    actions = 0xFFFF;
}

static bool any_key_pressed(const uint8_t *codes, uint8_t count)
{
    for (uint8_t i = 0; i < count; i++) {
        if (KEYBOARD_PRESSED(keyboard.keys, codes[i])) {
            return true;
        }
    }
    return false;
}

static void set_action(GameAction action, bool pressed)
{
    if (pressed) {
        actions |= (uint16_t)(1u << action);
    }
}

/**
 * Read keyboard and gamepad input
 */
void handle_input(void)
{
    actions_before = actions;
    actions = 0;

    xram0_read(&keyboard, XRAM_KEYBOARD, sizeof(keyboard));

    if (!KEYBOARD_PRESSED(keyboard.keys, KEYBOARD_NO_KEY)) {
        bool fire_key = false;
        for (uint8_t i = 0; i < sizeof(keyboard.keys); i++) {
            if (keyboard.keys[i] & fire_keys[i]) {
                fire_key = true;
            }
        }

        bool move_up = any_key_pressed(up_keys, sizeof(up_keys));
        bool move_down = any_key_pressed(down_keys, sizeof(down_keys));
        bool move_left = any_key_pressed(left_keys, sizeof(left_keys));
        bool move_right = any_key_pressed(right_keys, sizeof(right_keys));
        bool pause_key = any_key_pressed(pause_keys, sizeof(pause_keys));

        set_action(ACTION_MOVE_UP, move_up);
        set_action(ACTION_MOVE_DOWN, move_down);
        set_action(ACTION_MOVE_LEFT, move_left);
        set_action(ACTION_MOVE_RIGHT, move_right);
        set_action(ACTION_FIRE, fire_key);
        bool back_key = any_key_pressed(back_keys, sizeof(back_keys));

        set_action(ACTION_PAUSE, pause_key);
        set_action(ACTION_OK, fire_key || KEYBOARD_PRESSED(keyboard.keys, HID_KEY_ENTER));
        set_action(ACTION_BACK, back_key);
        set_action(ACTION_GO, any_key_pressed(go_keys, sizeof(go_keys)));
        // Any key that fires, moves or pauses also counts as a START press;
        // this covers every key but the state bits, without a second scan.
        set_action(ACTION_START, fire_key || move_up || move_down || move_left || move_right || pause_key || back_key);
    }

    gamepad_player_t pad;
    xram0_read(&pad, XRAM_GAMEPAD, sizeof(pad));

    if (pad.dpad & GAMEPAD_FEAT_CONNECTED) {
        bool start = pad.btn1 & GAMEPAD_BTN1_START;

        // Moves read both the left stick and the D-Pad.
        set_action(ACTION_MOVE_UP, (pad.sticks & GAMEPAD_LSTICK_UP) || (pad.dpad & GAMEPAD_DPAD_UP));
        set_action(ACTION_MOVE_DOWN, (pad.sticks & GAMEPAD_LSTICK_DOWN) || (pad.dpad & GAMEPAD_DPAD_DOWN));
        set_action(ACTION_MOVE_LEFT, (pad.sticks & GAMEPAD_LSTICK_LEFT) || (pad.dpad & GAMEPAD_DPAD_LEFT));
        set_action(ACTION_MOVE_RIGHT, (pad.sticks & GAMEPAD_LSTICK_RIGHT) || (pad.dpad & GAMEPAD_DPAD_RIGHT));
        set_action(ACTION_FIRE, pad.btn0 & (GAMEPAD_BTN0_A | GAMEPAD_BTN0_X));
        set_action(ACTION_PAUSE, start);
        set_action(ACTION_GO, start);
        set_action(ACTION_OK, pad.btn0 & GAMEPAD_BTN0_A);
        set_action(ACTION_BACK, pad.btn0 & GAMEPAD_BTN0_B);
        set_action(ACTION_START, start || (pad.btn0 & (GAMEPAD_BTN0_A | GAMEPAD_BTN0_B | GAMEPAD_BTN0_X | GAMEPAD_BTN0_Y)));
    }
}

/**
 * Check if a game action is active this frame
 */
bool is_action_pressed(GameAction action)
{
    if (action >= ACTION_COUNT) {
        return false;
    }
    return (actions & (uint16_t)(1u << action)) != 0;
}

bool is_action_new(GameAction action)
{
    return is_action_pressed(action) && !(actions_before & (uint16_t)(1u << action));
}
