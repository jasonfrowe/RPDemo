#include "sprites.h"
#include "xram.h"

// Entries that change in the player's palette...
#define ENGINE_COLOR 12
#define FLASH_COLOR  15
// ...and in the enemies'.
#define WEAK_SPOT_COLOR 6

#define ENGINE_FRAMES     4 // each color of the engine's glow
#define WEAK_SPOT_FRAMES  3 // each color of a weak spot that was hit

#define TRANSPARENT 0x0000
#define YELLOW COLOR_FROM_RGBA(255, 255, 80, 255)
#define RED    COLOR_FROM_RGBA(255, 0, 0, 255)

// What goes to XRAM at the next commit.
static sprites_t sprites;
static palette_t player_colors, enemy_colors;
static bool player_colors_changed, enemy_colors_changed;

// Colors as the palettes were drawn.
static uint16_t engine_color, flash_color, weak_spot_color;

static uint8_t engine_tick, engine_glow;
static uint8_t weak_spot_tick;

static void set_player_color(uint8_t index, uint16_t color)
{
    if (player_colors[index] != color) {
        player_colors[index] = color;
        player_colors_changed = true;
    }
}

static void set_enemy_color(uint8_t index, uint16_t color)
{
    if (enemy_colors[index] != color) {
        enemy_colors[index] = color;
        enemy_colors_changed = true;
    }
}

void sprites_init(void)
{
    static const mode5_sprite_t player = {
        OFFSCREEN, OFFSCREEN, XRAM_PLAYER_IMAGES, XRAM_PLAYER_PALETTE};
    static const mode5_sprite_t projectile = {
        OFFSCREEN, OFFSCREEN, XRAM_PROJECTILE_IMAGES, XRAM_PROJECTILE_PALETTE};
    static const mode5_sprite_t enemy = {
        OFFSCREEN, OFFSCREEN, XRAM_ENEMY_IMAGES, XRAM_ENEMY_PALETTE};

    sprites.player = player;
    for (uint8_t i = 0; i < MAX_PROJECTILES; i++)
        sprites.projectile[i] = projectile;
    for (uint8_t i = 0; i < MAX_ENEMIES; i++)
        sprites.enemy[i] = enemy;

    xram0_read(player_colors, XRAM_PLAYER_PALETTE, sizeof(player_colors));
    xram0_read(enemy_colors, XRAM_ENEMY_PALETTE, sizeof(enemy_colors));
    engine_color = player_colors[ENGINE_COLOR];
    flash_color = player_colors[FLASH_COLOR];
    weak_spot_color = enemy_colors[WEAK_SPOT_COLOR];
    set_player_color(ENGINE_COLOR, TRANSPARENT);
    sprites_commit();

    // Options, sprites, how many, plane, first and last scanline (0: to the
    // end). Planes 0 and 1 leave the HUD's rows alone.
    xreg_vga_mode5(MODE5_4BPP | MODE5_8X8, XRAM_PROJECTILE_SPRITES, MAX_PROJECTILES, 0, HUD_HEIGHT, 0);
    xreg_vga_mode5(MODE5_4BPP | MODE5_16X16, XRAM_ENEMY_SPRITES, MAX_ENEMIES, 1, HUD_HEIGHT, 0);
    xreg_vga_mode5(MODE5_4BPP | MODE5_16X16, XRAM_PLAYER_SPRITE, 1, 2, 0, 0);
}

void sprites_commit(void)
{
    if (player_colors_changed) {
        player_colors_changed = false;
        xram0_write(XRAM_PLAYER_PALETTE, player_colors, sizeof(player_colors));
    }
    if (enemy_colors_changed) {
        enemy_colors_changed = false;
        xram0_write(XRAM_ENEMY_PALETTE, enemy_colors, sizeof(enemy_colors));
    }
    xram0_write(XRAM_SPRITES, &sprites, sizeof(sprites));
}

void sprites_player(int16_t x, int16_t y)
{
    sprites.player.x_pos_px = x;
    sprites.player.y_pos_px = y;
}

void sprites_player_image(uint8_t frame)
{
    sprites.player.xram_sprite_ptr = XRAM_PLAYER_IMAGES + frame * sizeof(image_16x16_t);
}

// The part of the ship that flashes has a color of its own in the palette, so
// one write changes every pixel of it.
void sprites_player_flash(bool on)
{
    set_player_color(FLASH_COLOR, on ? engine_color : flash_color);
}

// Call this once a frame: the engine's glow is one palette entry too.
void sprites_player_engine(bool on)
{
    static const uint16_t glow[] = {
        COLOR_FROM_RGBA(255, 80, 80, 255),
        YELLOW,
        COLOR_FROM_RGBA(255, 255, 255, 255),
    };

    if (!on) {
        engine_tick = 0;
        set_player_color(ENGINE_COLOR, TRANSPARENT);
        return;
    }
    if (engine_tick == 0) {
        set_player_color(ENGINE_COLOR, glow[engine_glow]);
        if (++engine_glow == sizeof(glow) / sizeof(glow[0]))
            engine_glow = 0;
    }
    if (++engine_tick == ENGINE_FRAMES)
        engine_tick = 0;
}

void sprites_projectile(uint8_t slot, int16_t x, int16_t y)
{
    sprites.projectile[slot].x_pos_px = x;
    sprites.projectile[slot].y_pos_px = y;
}

void sprites_projectile_image(uint8_t slot, uint8_t frame)
{
    sprites.projectile[slot].xram_sprite_ptr = XRAM_PROJECTILE_IMAGES + frame * sizeof(image_8x8_t);
}

void sprites_enemy(uint8_t slot, int16_t x, int16_t y, uint8_t frame)
{
    mode5_sprite_t *sprite = &sprites.enemy[slot];
    sprite->x_pos_px = x;
    sprite->y_pos_px = y;
    sprite->xram_sprite_ptr = XRAM_ENEMY_IMAGES + frame * sizeof(image_16x16_t);
}

void sprites_boss(int16_t x, int16_t y, uint8_t first_frame)
{
    uint8_t slot = BOSS_FIRST_SLOT;
    for (uint8_t row = 0; row < BOSS_ROWS; row++)
        for (uint8_t col = 0; col < BOSS_COLS; col++)
            sprites_enemy(slot++, x + col * ENEMY_SIZE, y + row * ENEMY_SIZE, first_frame++);
}

void sprites_boss_hide(void)
{
    for (uint8_t slot = BOSS_FIRST_SLOT; slot < MAX_ENEMIES; slot++)
        sprites_enemy(slot, OFFSCREEN, OFFSCREEN, 0);
}

void sprites_weak_spot(weak_spot_t look)
{
    uint16_t color = look == WEAK_SPOT_DARK ? weak_spot_color : YELLOW;
    if (look == WEAK_SPOT_HIT) {
        if (++weak_spot_tick == WEAK_SPOT_FRAMES * 2)
            weak_spot_tick = 0;
        if (weak_spot_tick < WEAK_SPOT_FRAMES)
            color = RED;
    } else {
        weak_spot_tick = 0;
    }
    set_enemy_color(WEAK_SPOT_COLOR, color);
}
