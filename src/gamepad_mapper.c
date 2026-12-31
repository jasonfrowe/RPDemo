/*
 * Gamepad mapper: asks for each control, shows where the RIA reports it, and
 * saves the answers to JOYSTICK_SH.DAT. A utility of its own: Star
 * Hopper doesn't read the file any more.
 *
 * The file is a count, and then a mapping_t for each control.
 */

#include <rp6502.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include "xram.h"

#define CONFIG_FILE "JOYSTICK_SH.DAT"

// The values are stored in the file, so they never change. 8 and 9 were LT and RT.
enum {
    GP_CONTROL_UP,
    GP_CONTROL_DOWN,
    GP_CONTROL_LEFT,
    GP_CONTROL_RIGHT,
    GP_CONTROL_A,
    GP_CONTROL_B,
    GP_CONTROL_X,
    GP_CONTROL_Y,
    GP_CONTROL_SELECT = 10,
    GP_CONTROL_START,
    GP_CONTROL_COUNT
};

// Offsets in gamepad_player_t, stored in the file too
#define GP_FIELD_DPAD   0
#define GP_FIELD_STICKS 1
#define GP_FIELD_BTN0   2
#define GP_FIELD_BTN1   3

_Static_assert(offsetof(gamepad_player_t, dpad) == GP_FIELD_DPAD &&
               offsetof(gamepad_player_t, sticks) == GP_FIELD_STICKS &&
               offsetof(gamepad_player_t, btn0) == GP_FIELD_BTN0 &&
               offsetof(gamepad_player_t, btn1) == GP_FIELD_BTN1,
               "GP_FIELD_* values are gamepad_player_t offsets");

// The directions, without the pad's type, sticks and connected bits
#define GP_DPAD_MASK (GAMEPAD_DPAD_UP | GAMEPAD_DPAD_DOWN | GAMEPAD_DPAD_LEFT | GAMEPAD_DPAD_RIGHT)

typedef struct {
    uint8_t action_id;
    uint8_t field;
    uint8_t mask;
} mapping_t;

static const char* const field_names[] = {"dpad", "sticks", "btn0", "btn1"};

static const char* const prompt_labels[] = {
    "MOVE UP",
    "MOVE DOWN",
    "MOVE LEFT",
    "MOVE RIGHT",
    "BUTTON A",
    "BUTTON B",
    "BUTTON X",
    "BUTTON Y",
    "SELECT",
    "START",
    NULL
};

static const uint8_t action_map[] = {
    GP_CONTROL_UP,
    GP_CONTROL_DOWN,
    GP_CONTROL_LEFT,
    GP_CONTROL_RIGHT,
    GP_CONTROL_A,
    GP_CONTROL_B,
    GP_CONTROL_X,
    GP_CONTROL_Y,
    GP_CONTROL_SELECT,
    GP_CONTROL_START,
};

_Static_assert(sizeof(action_map) == sizeof(prompt_labels) / sizeof(prompt_labels[0]) - 1,
               "one GP_CONTROL_* per prompt");

static mapping_t mappings[GP_CONTROL_COUNT];
static uint8_t num_mappings = 0;

static void wait_frame(void)
{
    uint8_t vsync = ria_vsync();
    while (ria_vsync() == vsync) {
    }
}

static void read_pad(uint8_t pad[4])
{
    xram0_read(pad, XRAM_GAMEPAD, 4);
    pad[GP_FIELD_DPAD] &= GP_DPAD_MASK;
}

static void wait_for_all_released(void)
{
    uint8_t pad[4];
    do {
        wait_frame();
        read_pad(pad);
    } while (pad[GP_FIELD_DPAD] | pad[GP_FIELD_STICKS] | pad[GP_FIELD_BTN0] | pad[GP_FIELD_BTN1]);
}

static void wait_for_any_button(uint8_t* field, uint8_t* mask)
{
    uint8_t prev[4] = {0};

    while (true) {
        wait_frame();

        uint8_t pad[4];
        read_pad(pad);

        for (uint8_t f = GP_FIELD_DPAD; f <= GP_FIELD_BTN1; f++) {
            uint8_t pressed = pad[f] & (uint8_t)~prev[f];
            if (pressed != 0) {
                *field = f;
                *mask = pressed;
                return;
            }
        }

        memcpy(prev, pad, sizeof(prev));
    }
}

int main(void)
{
    printf("\f");
    printf("=== Gamepad Mapper ===\n\n");

    xram0_set(XRAM_GAMEPAD, 0, sizeof(gamepad_t));
    xreg_ria_gamepad(XRAM_GAMEPAD);

    printf("Press any button to begin...\n");
    uint8_t f, m;
    wait_for_any_button(&f, &m);
    wait_for_all_released();

    for (uint8_t i = 0; prompt_labels[i] != NULL; i++) {
        printf("PRESS: %s\n", prompt_labels[i]);

        wait_for_any_button(&f, &m);

        printf("  %s, bit 0x%02X\n", field_names[f], m);

        mappings[num_mappings].action_id = action_map[i];
        mappings[num_mappings].field = f;
        mappings[num_mappings].mask = m;
        num_mappings++;

        uint8_t pad[4];
        do {
            read_pad(pad);
        } while (pad[f] & m);
    }

    FILE* fp = fopen(CONFIG_FILE, "wb");
    if (fp) {
        fputc(num_mappings, fp);
        fwrite(mappings, sizeof(mapping_t), num_mappings, fp);
        fclose(fp);
        printf("\nSaved to %s\n", CONFIG_FILE);
    } else {
        printf("\nError: Save failed\n");
    }

    printf("\nDone.\n");
    return 0;
}
