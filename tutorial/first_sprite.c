// A ship on the screen, and the arrow keys move it. This is where README.md
// starts, and Star Hopper is the same program, grown up.

#include "../src/hidkeys.h"
#include "xram.h"

int main(void)
{
    // The sprite: where it is, and where its image and its colors are.
    mode5_sprite_t ship = {
        .x_pos_px = 152,
        .y_pos_px = 149,
        .xram_sprite_ptr = XRAM_IMAGES,
        .palette_ptr = XRAM_PALETTE,
    };
    xram0_write(XRAM_SHIP, &ship, sizeof(ship));

    // Tell the VGA system what to show, and the RIA where to put the keys.
    xreg_vga_canvas(CANVAS_320X240);
    xreg_vga_mode5(MODE5_4BPP | MODE5_16X16, XRAM_SHIP, 1, 2, 0, 0);
    xreg_ria_keyboard(XRAM_KEYBOARD);

    uint8_t vsync = ria_vsync();
    while (true) {
        // Wait for the next frame.
        while (ria_vsync() == vsync)
            ;
        vsync = ria_vsync();

        // Show the ship where the last pass has put it.
        xram0_poke16(XRAM_SHIP + offsetof(mode5_sprite_t, x_pos_px), ship.x_pos_px);
        xram0_poke16(XRAM_SHIP + offsetof(mode5_sprite_t, y_pos_px), ship.y_pos_px);

        // Move it for the next one.
        keyboard_t keyboard;
        xram0_read(&keyboard, XRAM_KEYBOARD, sizeof(keyboard));
        if (KEYBOARD_PRESSED(keyboard.keys, HID_KEY_ARROW_LEFT))
            ship.x_pos_px--;
        if (KEYBOARD_PRESSED(keyboard.keys, HID_KEY_ARROW_RIGHT))
            ship.x_pos_px++;
        if (KEYBOARD_PRESSED(keyboard.keys, HID_KEY_ARROW_UP))
            ship.y_pos_px--;
        if (KEYBOARD_PRESSED(keyboard.keys, HID_KEY_ARROW_DOWN))
            ship.y_pos_px++;
    }
}
