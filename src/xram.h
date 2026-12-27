#ifndef XRAM_H
#define XRAM_H

// Star Hopper's map of XRAM, the 64 KB that the VGA system and the sound
// devices read by themselves. xram_layout_t is that map: XRAM has no struct
// in it that C can touch, but offsetof() turns the members into addresses,
// and two members can never overlap.
//
// CMakeLists.txt uses the same XRAM_ names to load the art, so an address is
// only ever written down here.

#include "datasheet.h"
#include "layout.h"
#include "sfx_ids.h"

// All of the art has 16 colors: 4 bits per pixel, and 16 to a palette.
typedef MODE2_TILE(4, 8) tile_t;
typedef MODE5_IMAGE(4, 8) image_8x8_t;
typedef MODE5_IMAGE(4, 16) image_16x16_t;
typedef uint16_t palette_t[16];

typedef struct
{
    mode5_sprite_t player;
    mode5_sprite_t projectile[MAX_PROJECTILES];
    mode5_sprite_t enemy[MAX_ENEMIES];
} sprites_t;

typedef struct
{
    palette_t player;
    palette_t stars;
    palette_t hud;
    palette_t projectile;
    palette_t enemy;
} palettes_t;
MODE5_PALETTE_CHECK(palettes_t);

#define STREAK_TILES    5    // the tiles that differ between warp and cruise
#define SONG_BUFFER     1024 // a power of two: see music.c
#define SAMPLE_BUFFER   1024

typedef struct
{
    // Registers of the sound devices.
    opl_t opl;
    psg_t psg;

    // What the VGA system shows, and where.
    mode2_config_t stars_far;
    mode2_config_t stars_near;
    mode2_config_t hud;
    sprites_t sprites;

    // The RIA keeps these up to date.
    keyboard_t keyboard;
    gamepad_t gamepad;

    // Art, loaded with the ROM.
    palettes_t palettes;
    tile_t tiles[TILES];
    uint8_t stars_far_map[STARS_ROWS][STARS_COLS];
    uint8_t stars_near_map[STARS_ROWS][STARS_COLS];
    uint8_t hud_title_map[HUD_ROWS][HUD_COLS]; // the title screen's HUD
    image_16x16_t player_images[PLAYER_FRAMES];
    image_8x8_t projectile_images[PROJECTILE_FRAMES];
    image_16x16_t enemy_images[ENEMY_FRAMES];

    // Work space.
    uint8_t hud_map[HUD_ROWS][HUD_COLS]; // the HUD as it is now
    tile_t streak_tiles[STREAK_TILES];
    uint8_t song[SONG_BUFFER];
    uint8_t sample[SAMPLE_BUFFER];

    // Sound effects, loaded with the ROM. Last, as their size varies.
    uint8_t sfx[SFX_DATA_SIZE];
} xram_layout_t;
_Static_assert(sizeof(xram_layout_t) <= 0x10000, "XRAM is 64 KB.");

#define XRAM_OPL offsetof(xram_layout_t, opl)
#define XRAM_PSG offsetof(xram_layout_t, psg)

#define XRAM_STARS_FAR offsetof(xram_layout_t, stars_far)
#define XRAM_STARS_NEAR offsetof(xram_layout_t, stars_near)
#define XRAM_HUD offsetof(xram_layout_t, hud)
#define XRAM_SPRITES offsetof(xram_layout_t, sprites)
#define XRAM_PLAYER_SPRITE offsetof(xram_layout_t, sprites.player)
#define XRAM_PROJECTILE_SPRITES offsetof(xram_layout_t, sprites.projectile)
#define XRAM_ENEMY_SPRITES offsetof(xram_layout_t, sprites.enemy)

#define XRAM_KEYBOARD offsetof(xram_layout_t, keyboard)
#define XRAM_GAMEPAD offsetof(xram_layout_t, gamepad)

#define XRAM_PLAYER_PALETTE offsetof(xram_layout_t, palettes.player)
#define XRAM_STARS_PALETTE offsetof(xram_layout_t, palettes.stars)
#define XRAM_HUD_PALETTE offsetof(xram_layout_t, palettes.hud)
#define XRAM_PROJECTILE_PALETTE offsetof(xram_layout_t, palettes.projectile)
#define XRAM_ENEMY_PALETTE offsetof(xram_layout_t, palettes.enemy)
#define XRAM_TILES offsetof(xram_layout_t, tiles)
#define XRAM_STARS_FAR_MAP offsetof(xram_layout_t, stars_far_map)
#define XRAM_STARS_NEAR_MAP offsetof(xram_layout_t, stars_near_map)
#define XRAM_HUD_TITLE_MAP offsetof(xram_layout_t, hud_title_map)
#define XRAM_PLAYER_IMAGES offsetof(xram_layout_t, player_images)
#define XRAM_PROJECTILE_IMAGES offsetof(xram_layout_t, projectile_images)
#define XRAM_ENEMY_IMAGES offsetof(xram_layout_t, enemy_images)

#define XRAM_HUD_MAP offsetof(xram_layout_t, hud_map)
#define XRAM_STREAK_TILES offsetof(xram_layout_t, streak_tiles)
#define XRAM_SONG offsetof(xram_layout_t, song)
#define XRAM_SAMPLE offsetof(xram_layout_t, sample)
#define XRAM_SFX offsetof(xram_layout_t, sfx)

#endif // XRAM_H
