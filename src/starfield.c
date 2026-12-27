#include "motion.h"
#include "starfield.h"
#include "xram.h"

// Scroll positions and speeds count half pixels.
#define SCROLL_END (STARS_ROWS * 8 * 2) // the maps wrap around here

#define FAR_CRUISE  1
#define FAR_WARP    2
#define NEAR_CRUISE 2
#define NEAR_WARP   8
#define SPEED_STEP        2 // the near stars change speed bit by bit...
#define SPEED_STEP_FRAMES 24 // ...this often

// In warp some of the stars are streaks. Their tiles are swapped for others
// of the same tile set, and every star made from them changes at once.
#define FIRST_STREAK 6
#define FIRST_STILL  220
#define TILE(n) (XRAM_TILES + (n) * sizeof(tile_t))

static uint16_t far_y, near_y;
static uint8_t far_speed, near_speed, near_goal;
static uint8_t step_tick;
static bool streaks, streaks_shown;

void starfield_init(void)
{
    static const mode2_config_t far_config = {
        .x_wrap = true,
        .y_wrap = true,
        .width_tiles = STARS_COLS,
        .height_tiles = STARS_ROWS,
        .xram_data_ptr = XRAM_STARS_FAR_MAP,
        .xram_palette_ptr = XRAM_STARS_PALETTE,
        .xram_tile_ptr = XRAM_TILES,
    };
    static const mode2_config_t near_config = {
        .x_wrap = true,
        .y_wrap = true,
        .width_tiles = STARS_COLS,
        .height_tiles = STARS_ROWS,
        .xram_data_ptr = XRAM_STARS_NEAR_MAP,
        .xram_palette_ptr = XRAM_STARS_PALETTE,
        .xram_tile_ptr = XRAM_TILES,
    };

    xram0_write(XRAM_STARS_FAR, &far_config, sizeof(far_config));
    xram0_write(XRAM_STARS_NEAR, &near_config, sizeof(near_config));

    // Options, config, plane, first and last scanline (0: to the end).
    xreg_vga_mode2(MODE2_4BPP | MODE2_8X8, XRAM_STARS_FAR, 0, HUD_HEIGHT, 0);
    xreg_vga_mode2(MODE2_4BPP | MODE2_8X8, XRAM_STARS_NEAR, 1, HUD_HEIGHT, 0);

    // Keep the streaks, as the other tiles will be copied over them.
    xram_move(XRAM_STREAK_TILES, TILE(FIRST_STREAK), STREAK_TILES * sizeof(tile_t));
    streaks_shown = true;
    starfield_warp();
    near_speed = NEAR_WARP;
}

void starfield_warp(void)
{
    far_speed = FAR_WARP;
    near_goal = NEAR_WARP;
    step_tick = 0;
    streaks = true;
}

void starfield_cruise(void)
{
    far_speed = FAR_CRUISE;
    near_goal = NEAR_CRUISE;
    step_tick = 0;
}

void starfield_update(void)
{
    if (near_speed != near_goal && ++step_tick == SPEED_STEP_FRAMES) {
        step_tick = 0;
        near_speed = (uint8_t)approach(near_speed, near_goal, SPEED_STEP);
    }
    if (near_speed == NEAR_CRUISE && near_goal == NEAR_CRUISE)
        streaks = false;

    far_y += far_speed;
    if (far_y >= SCROLL_END)
        far_y -= SCROLL_END;
    near_y += near_speed;
    if (near_y >= SCROLL_END)
        near_y -= SCROLL_END;
}

// Scrolling a whole screen of stars is one 16-bit write.
void starfield_commit(void)
{
    xram0_poke16(XRAM_STARS_FAR + offsetof(mode2_config_t, y_pos_px), far_y / 2);
    xram0_poke16(XRAM_STARS_NEAR + offsetof(mode2_config_t, y_pos_px), near_y / 2);

    if (streaks_shown != streaks) {
        streaks_shown = streaks;
        xram_move(TILE(FIRST_STREAK), streaks ? XRAM_STREAK_TILES : TILE(FIRST_STILL),
                  STREAK_TILES * sizeof(tile_t));
    }
}
