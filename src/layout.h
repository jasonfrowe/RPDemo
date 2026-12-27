#ifndef LAYOUT_H
#define LAYOUT_H

// Sizes that more than one module needs: the screen, and the art.
// What belongs to one module only is at the top of its .c file.

#define SCREEN_WIDTH  320 // must match CANVAS_320X240 in main.c
#define SCREEN_HEIGHT 240
#define HUD_HEIGHT    24  // the top rows of the screen are the HUD's

// Where a sprite is parked when it isn't used.
#define OFFSCREEN (-32)

// The art, as tools/convert_sprite.py and Aseprite export it (images/).
#define PLAYER_SIZE       16
#define PLAYER_FRAMES     6 // ahead, right, left, and 3 of an explosion
#define PROJECTILE_SIZE   8
#define PROJECTILE_FRAMES 13
#define ENEMY_SIZE        16
#define ENEMY_FRAMES      176 // enemies, the letters of GAME OVER, and bosses

#define ENEMY_TYPES           7
#define ENEMY_FRAMES_PER_TYPE 6 // 3 alive, 3 of an explosion
#define LETTER_FIRST_FRAME    42
#define BOSS_FIRST_FRAME      50

// A boss is a grid of enemy-sized sprites.
#define BOSS_COLS         3
#define BOSS_ROWS         2
#define BOSS_WIDTH        (BOSS_COLS * ENEMY_SIZE)
#define BOSS_HEIGHT       (BOSS_ROWS * ENEMY_SIZE)
#define BOSS_SPRITES      (BOSS_COLS * BOSS_ROWS)
#define BOSS_ANIM_FRAMES  3 // two of flying, one of firing
#define BOSS_FRAMES(boss) (BOSS_FIRST_FRAME + (boss) * BOSS_SPRITES * BOSS_ANIM_FRAMES)

// How many of each can be on the screen at once.
#define MAX_PROJECTILES  40
#define MAX_PLAYER_SHOTS 8 // the first of them are only for the player
#define MAX_ENEMIES      32
#define BOSS_FIRST_SLOT  (MAX_ENEMIES - BOSS_SPRITES) // a boss borrows the last

// Tile maps, in 8x8 tiles.
#define STARS_COLS 40
#define STARS_ROWS 60 // two screens high, so that they can scroll
#define HUD_COLS   40
#define HUD_ROWS   30
#define TILES      256

#define LEVELS 7

#endif // LAYOUT_H
