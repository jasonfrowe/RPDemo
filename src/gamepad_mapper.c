// Asks for each button of a gamepad, and writes them down for Star Hopper.
// It's only for gamepads that the RIA gets wrong: see JOYSTICK_SH.DAT in
// input.h. This is a program of its own, in the console.

#include <stdio.h>
#include <string.h>
#include "input.h"

#define DPAD_BITS 0x0F

static const struct
{
    uint8_t control;
    const char *name;
} questions[] = {
    {CONTROL_UP, "UP"},
    {CONTROL_DOWN, "DOWN"},
    {CONTROL_LEFT, "LEFT"},
    {CONTROL_RIGHT, "RIGHT"},
    {CONTROL_A, "BUTTON A"},
    {CONTROL_B, "BUTTON B"},
    {CONTROL_X, "BUTTON X"},
    {CONTROL_Y, "BUTTON Y"},
    {CONTROL_SELECT, "SELECT"},
    {CONTROL_START, "START"},
};
#define QUESTIONS (sizeof(questions) / sizeof(questions[0]))

static mapping_t mappings[QUESTIONS];

static void read_pad(uint8_t pad[PAD_FIELDS])
{
    uint8_t vsync = ria_vsync();
    while (ria_vsync() == vsync)
        ;
    xram0_read(pad, XRAM_GAMEPAD, PAD_FIELDS);
    pad[0] &= DPAD_BITS; // the rest says what kind of gamepad it is
}

static void wait_for_release(void)
{
    uint8_t pad[PAD_FIELDS];
    do
        read_pad(pad);
    while (pad[0] | pad[1] | pad[2] | pad[3]);
}

static void wait_for_button(mapping_t *mapping)
{
    uint8_t pad[PAD_FIELDS];
    while (true) {
        read_pad(pad);
        for (uint8_t field = 0; field < PAD_FIELDS; field++) {
            if (pad[field]) {
                mapping->field = field;
                mapping->mask = pad[field];
                wait_for_release();
                return;
            }
        }
    }
}

static bool save(void)
{
    FILE *file = fopen(MAPPING_FILE, "wb");
    if (!file)
        return false;
    bool written = fputc(QUESTIONS, file) != EOF && fwrite(mappings, sizeof(mappings), 1, file) == 1;
    return fclose(file) == 0 && written;
}

int main(void)
{
    xreg_ria_gamepad(XRAM_GAMEPAD);
    printf("\fStar Hopper Gamepad Mapper\n\n");
    for (uint8_t i = 0; i < QUESTIONS; i++) {
        printf("Press %s\n", questions[i].name);
        mappings[i].control = questions[i].control;
        wait_for_button(&mappings[i]);
    }
    if (!save()) {
        printf("\nCould not write %s\n", MAPPING_FILE);
        return 1;
    }
    printf("\nSaved %s. Keep it beside the game.\n", MAPPING_FILE);
    return 0;
}
