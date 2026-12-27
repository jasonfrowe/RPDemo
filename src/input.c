#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "hidkeys.h"
#include "input.h"

#define DPAD_BITS (GAMEPAD_DPAD_UP | GAMEPAD_DPAD_DOWN | GAMEPAD_DPAD_LEFT | GAMEPAD_DPAD_RIGHT)

// Keys that don't fire, and what they do instead.
static const struct
{
    uint8_t key;
    uint8_t actions;
} keys[] = {
    {HID_KEY_W, ACTION_UP},
    {HID_KEY_S, ACTION_DOWN},
    {HID_KEY_A, ACTION_LEFT},
    {HID_KEY_D, ACTION_RIGHT},
    {HID_KEY_ARROW_UP, ACTION_UP},
    {HID_KEY_ARROW_DOWN, ACTION_DOWN},
    {HID_KEY_ARROW_LEFT, ACTION_LEFT},
    {HID_KEY_ARROW_RIGHT, ACTION_RIGHT},
    {HID_KEY_KEYPAD_8, ACTION_UP},
    {HID_KEY_KEYPAD_2, ACTION_DOWN},
    {HID_KEY_KEYPAD_4, ACTION_LEFT},
    {HID_KEY_KEYPAD_6, ACTION_RIGHT},
    {HID_KEY_KEYPAD_7, ACTION_UP | ACTION_LEFT},
    {HID_KEY_KEYPAD_9, ACTION_UP | ACTION_RIGHT},
    {HID_KEY_KEYPAD_1, ACTION_DOWN | ACTION_LEFT},
    {HID_KEY_KEYPAD_3, ACTION_DOWN | ACTION_RIGHT},
    {HID_KEY_P, ACTION_PAUSE},
    {HID_KEY_PAUSE, ACTION_PAUSE},
    {HID_KEY_ENTER, ACTION_PAUSE},
};
#define KEYS (sizeof(keys) / sizeof(keys[0]))

static keyboard_t fire_keys; // a bit for every key that fires
static mapping_t mappings[CONTROLS];
static uint8_t mapping_count;

static uint8_t held, held_before;

static void load_mappings(void)
{
    uint8_t count;
    int fd = open(MAPPING_FILE, O_RDONLY);
    if (fd < 0)
        return;
    if (read(fd, &count, 1) == 1 && count <= CONTROLS) {
        int size = count * sizeof(mapping_t);
        if (read(fd, mappings, size) == size)
            mapping_count = count;
    }
    close(fd);
}

void input_init(void)
{
    xreg_ria_keyboard(XRAM_KEYBOARD);
    xreg_ria_gamepad(XRAM_GAMEPAD);

    memset(&fire_keys, 0xFF, sizeof(fire_keys));
    // The first 4 bits aren't keys: no key at all, and the three locks.
    fire_keys.keys[0] = 0xF0;
    for (uint8_t i = 0; i < KEYS; i++)
        fire_keys.keys[keys[i].key >> 3] &= (uint8_t)~(1 << (keys[i].key & 7));

    load_mappings();
}

static uint8_t read_keyboard(void)
{
    keyboard_t keyboard;
    uint8_t actions = 0;

    xram0_read(&keyboard, XRAM_KEYBOARD, sizeof(keyboard));
    if (KEYBOARD_PRESSED(keyboard.keys, KEYBOARD_NO_KEY))
        return 0;
    for (uint8_t i = 0; i < KEYS; i++)
        if (KEYBOARD_PRESSED(keyboard.keys, keys[i].key))
            actions |= keys[i].actions;
    for (uint8_t i = 0; i < sizeof(keyboard.keys); i++)
        if (keyboard.keys[i] & fire_keys.keys[i])
            actions |= ACTION_FIRE;
    return actions;
}

bool input_read_pad(uint8_t pad[PAD_FIELDS])
{
    xram0_read(pad, XRAM_GAMEPAD, PAD_FIELDS);
    if (!(pad[0] & GAMEPAD_FEAT_CONNECTED))
        return false;
    pad[0] &= DPAD_BITS; // the rest says what kind of gamepad it is
    return true;
}

static uint8_t read_gamepad(void)
{
    static const uint8_t control_actions[CONTROLS] = {
        [CONTROL_UP] = ACTION_UP,
        [CONTROL_DOWN] = ACTION_DOWN,
        [CONTROL_LEFT] = ACTION_LEFT,
        [CONTROL_RIGHT] = ACTION_RIGHT,
        [CONTROL_A] = ACTION_FIRE,
        [CONTROL_B] = ACTION_FIRE,
        [CONTROL_X] = ACTION_FIRE,
        [CONTROL_Y] = ACTION_FIRE,
        [CONTROL_SELECT] = ACTION_PAUSE,
        [CONTROL_START] = ACTION_PAUSE,
    };
    uint8_t pad[PAD_FIELDS];
    uint8_t actions = 0;

    if (!input_read_pad(pad))
        return 0;

    // The D-pad and the left stick have the same bits as ACTION_UP to
    // ACTION_RIGHT, so nothing has to be translated.
    actions = (pad[offsetof(gamepad_player_t, dpad)] | pad[offsetof(gamepad_player_t, sticks)]) & DPAD_BITS;
    if (pad[offsetof(gamepad_player_t, btn0)] &
        (GAMEPAD_BTN0_A | GAMEPAD_BTN0_B | GAMEPAD_BTN0_X | GAMEPAD_BTN0_Y))
        actions |= ACTION_FIRE;
    if (pad[offsetof(gamepad_player_t, btn1)] & (GAMEPAD_BTN1_START | GAMEPAD_BTN1_SELECT))
        actions |= ACTION_PAUSE;

    for (uint8_t i = 0; i < mapping_count; i++) {
        const mapping_t *m = &mappings[i];
        if (m->control < CONTROLS && m->field < PAD_FIELDS && (pad[m->field] & m->mask))
            actions |= control_actions[m->control];
    }
    return actions;
}
_Static_assert(ACTION_UP == GAMEPAD_DPAD_UP && ACTION_DOWN == GAMEPAD_DPAD_DOWN &&
                   ACTION_LEFT == GAMEPAD_DPAD_LEFT && ACTION_RIGHT == GAMEPAD_DPAD_RIGHT &&
                   ACTION_UP == GAMEPAD_LSTICK_UP && ACTION_DOWN == GAMEPAD_LSTICK_DOWN &&
                   ACTION_LEFT == GAMEPAD_LSTICK_LEFT && ACTION_RIGHT == GAMEPAD_LSTICK_RIGHT,
               "read_gamepad() takes these to be the same.");

void input_update(void)
{
    held_before = held;
    held = read_keyboard() | read_gamepad();
    if (held)
        held |= ACTION_ANY;
}

bool input_held(uint8_t actions)
{
    return (held & actions) != 0;
}

bool input_pressed(uint8_t actions)
{
    return (held & (uint8_t)~held_before & actions) != 0;
}
