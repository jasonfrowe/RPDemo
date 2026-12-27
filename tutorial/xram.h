#ifndef XRAM_H
#define XRAM_H

// The first program's map of XRAM: one sprite, its image and its colors,
// and the keyboard.

#include "../src/datasheet.h"

typedef struct
{
    mode5_sprite_t ship;
    keyboard_t keyboard;
    uint16_t palette[16];
    MODE5_IMAGE(4, 16) images[6];
} xram_layout_t;

#define XRAM_SHIP offsetof(xram_layout_t, ship)
#define XRAM_KEYBOARD offsetof(xram_layout_t, keyboard)
#define XRAM_PALETTE offsetof(xram_layout_t, palette)
#define XRAM_IMAGES offsetof(xram_layout_t, images)

#endif // XRAM_H
