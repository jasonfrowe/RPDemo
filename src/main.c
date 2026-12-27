// Star Hopper, a vertical shoot-em-up for the Picocomputer 6502.
// README.md goes through all of it, step by step.

#include "game.h"
#include "hud.h"
#include "input.h"
#include "music.h"
#include "score.h"
#include "sfx.h"
#include "sprites.h"
#include "starfield.h"
#include "xram.h"

// Frames that took longer than a 60th of a second. The tests look at this.
uint16_t late_frames;

int main(void)
{
    if (xreg_vga_canvas(CANVAS_320X240) < 0)
        return 1; // no VGA system

    starfield_init();
    hud_init();
    sprites_init();
    input_init();
    music_init();
    sfx_init();
    score_load();
    game_init();

    uint8_t vsync = ria_vsync();
    while (true) {
        // Wait for the beam to finish the picture. How many frames went by?
        uint8_t frames;
        while ((frames = ria_vsync() - vsync) == 0)
            ;
        vsync += frames;
        late_frames += frames - 1;

        // First of all show what the last pass has prepared: for about a
        // millisecond nothing is being drawn, and a change can't be seen
        // halfway.
        sprites_commit();
        starfield_commit();
        hud_commit();

        // Then take all the time that's left to prepare the next picture.
        input_update();
        game_update();
        music_update(frames);
        sfx_update();
    }
}
