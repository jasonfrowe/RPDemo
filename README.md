# RP6502 Game Demo for the [Picocomputer 6502](https://github.com/picocomputer) using the [RP6502 SDK](https://picocomputer.github.io/sdk.html) and [llvm-mos](https://github.com/llvm-mos/llvm-mos-sdk)

<!-- rp6502
preset: llvm-mos/Release
publish: RPStarHopper.zip
frames: 144
-->
[![Star Hopper](https://jasonfrowe.github.io/RPDemo/RPStarHopper/screenshot.png)](https://jasonfrowe.github.io/RPDemo/RPStarHopper/)

[Run it in your browser](https://jasonfrowe.github.io/RPDemo/RPStarHopper/)

Star Hopper is a complete game, and a guide to programming the Picocomputer. The first part of this page is how to play it. The rest goes through how it's made, one step at a time, starting from a program that shows a single sprite.

## How to Play

Fight through 7 levels of enemy waves, with a boss at the end of each.

| Action | Keyboard | Gamepad |
|---|---|---|
| Move | W A S D, arrow keys, or keypad (7 9 1 3 move diagonally) | D-Pad or left stick |
| Fire (hold for auto-fire) | Any other key | A, B, X or Y |
| Pause / unpause | P, Pause or Enter | Start or Select |
| Start / continue | Any key | A, B, X, Y, Start or Select |

- **Enemies.** There are 7 types, worth 10, 15, 20, 25, 30, 35 and 100 points. Every second kill raises your **multiplier**, up to 5×. A hit takes it back to 1×.
- **Health.** You have 48 HP, and every hit costs 4. For a moment after a hit nothing else can hurt you. The bar turns red, and a warning beeps, at 12 HP. At 0 you lose a ship and some of your power-ups.
- **Ships.** You start with two spares, and get another at every 100,000 points. You can have three at most.
- **Asteroids.** Shoot them for power-ups, which come in a fixed order: **P** fires faster, **E** restores 8 HP, and **S** makes you faster. Some asteroids are empty.
- **Bosses.** Shoot the bright yellow part. The boss of level 4 can only be hurt while it has other enemies around it, so leave one alive. You have 4 minutes. After that the boss leaves, and you play the level again.
- **The bonus screen** pays for your kills again, times the level, and 10,000 for the boss, and repairs your ship. Hold fire to count faster.

## Contents

- [The Machine](#the-machine)
- [Getting Started](#getting-started)
- [Step 1: One Sprite](#step-1-one-sprite)
- [Step 2: A Map of XRAM](#step-2-a-map-of-xram)
- [Step 3: The Art](#step-3-the-art)
- [Step 4: The Main Loop](#step-4-the-main-loop)
- [Step 5: 73 Sprites](#step-5-73-sprites)
- [Step 6: The Stars](#step-6-the-stars)
- [Step 7: Text and Numbers](#step-7-text-and-numbers)
- [Step 8: Keyboard and Gamepad](#step-8-keyboard-and-gamepad)
- [Step 9: The Player](#step-9-the-player)
- [Step 10: Shots and Collisions](#step-10-shots-and-collisions)
- [Step 11: Enemies](#step-11-enemies)
- [Step 12: Waves and Levels](#step-12-waves-and-levels)
- [Step 13: Bosses](#step-13-bosses)
- [Step 14: From the Title to the End](#step-14-from-the-title-to-the-end)
- [Step 15: Sound on Three Devices](#step-15-sound-on-three-devices)
- [Step 16: Saving the High Score](#step-16-saving-the-high-score)
- [Step 17: Tests, Speed and Size](#step-17-tests-speed-and-size)
- [Where Things Are](#where-things-are)
- [Things to Try](#things-to-try)

## The Machine

The Picocomputer has a real 65C02 at 8 MHz, and 64 KB of RAM: 63.75 KB for your program, and the last 256 bytes for the hardware. Everything else is done by two chips beside it. The **RIA** runs the system calls, the keyboard and gamepads, and the sound. The **VGA system** makes the picture. Their datasheets are short, and worth reading: [RIA](https://picocomputer.github.io/ria.html), [VGA](https://picocomputer.github.io/vga.html), and the [API](https://picocomputer.github.io/api.html) of the system calls.

**XRAM** is a second 64 KB, between the 6502 and those two chips. The 6502 can't address it. It goes through two *portals*, registers that read or write one byte of XRAM and step on to the next. In C there are functions for this in `rp6502.h`, such as `xram0_write()`, `xram0_read()` and `xram0_poke16()`. The `0` is the portal.

The chips read XRAM all the time, by themselves. That is the most important thing to understand here. **There is no call to draw a sprite.** You write a small structure to XRAM that says where the sprite is and what it looks like, tell the VGA system once where that structure is, and the sprite is on the screen. To move it you change two numbers. The same goes for tile maps, for the sound devices, and the other way round for the keyboard, which the RIA keeps up to date in XRAM.

The picture has three **planes**, one in front of the other. Each has a fill layer, such as a tile map, with a sprite layer in front of it. Star Hopper uses all six:

| Plane | Fill layer | Sprite layer |
|---|---|---|
| 0, the back | Far stars | Shots, asteroids, pickups, explosions |
| 1 | Near stars | Enemies and bosses |
| 2, the front | The HUD: score, health, all text | The player's ship |

Planes 0 and 1 begin at line 24, below the score.

## Getting Started

Follow the [SDK's instructions](https://picocomputer.github.io/sdk.html) to install the tools. This project is for llvm-mos. Then open the folder in Visual Studio Code and press F5 for the emulator, or use a terminal:

```bash
cmake --preset llvm-mos/Release
cmake --build --preset llvm-mos/Release -j8
ctest --test-dir build/llvm-mos/release -j8
```

You get `RPStarHopper.rp6502` in `build/llvm-mos/release/RPStarHopper/`. A `.rp6502` file is a **ROM**, the program and everything it needs in one file. Copy it to a USB drive for the Picocomputer, or choose RP6502-PICO before pressing F5 to send it over the cable.

To begin a project of your own, start from the SDK's template instead, and copy from here what you need.

## Step 1: One Sprite

[tutorial/first_sprite.c](tutorial/first_sprite.c) is the smallest program here: a ship that moves with the arrow keys. Choose FirstSprite as the target to run it. All of Star Hopper grows out of these 50 lines, so take your time with them.

It begins with a map of what goes into XRAM. The structures come from the datasheets, where you can copy them from code blocks named `xram.h`. This project keeps those in [src/datasheet.h](src/datasheet.h).

<!-- tutorial/xram.h -->
```c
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
```

`xram_layout_t` is never used for a variable, since C can't reach XRAM. It's there for `offsetof()`, which turns each member into an address. Nobody has to work out addresses or can let two things overlap.

`CMakeLists.txt` uses the same names to say where to load the picture and its colors:

<!-- CMakeLists.txt -->
```cmake
add_executable(FirstSprite)
rp6502_align(FirstSprite "XRAM_.*")
rp6502_asset(FirstSprite XRAM(XRAM_IMAGES) images/Player_4bpp.bin)
rp6502_asset(FirstSprite XRAM(XRAM_PALETTE) images/Player_4bpp_palette.bin)
rp6502_executable(FirstSprite DATA default RESET default)
target_sources(FirstSprite PRIVATE tutorial/first_sprite.c)
```

The program fills in a structure for the sprite, writes it to XRAM, and tells the chips about it:

<!-- tutorial/first_sprite.c -->
```c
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
```

`xreg_vga_mode5()` turns on mode 5, sprites with a palette. It says that they have 16 colors (4 bits per pixel) and 16 by 16 pixels, where their structures are, how many there are (1), the plane (2), and the first and last line of the screen to show them on (0 and 0, for all of it).

Then it goes round a loop, once for each picture:

<!-- tutorial/first_sprite.c -->
```c
        // Wait for the next frame.
        while (ria_vsync() == vsync)
            ;
        vsync = ria_vsync();
```

`ria_vsync()` counts the pictures, 60 a second. When it changes, the last line of a picture has just been sent to the monitor, and there's a short time in which nothing is being drawn. **That is the moment to change what's on the screen.** So the position is written first, and only then does the program read the keys and work out the next position. If it were the other way round, the ship could move while it's being drawn, and you'd see it cut in two.

## Step 2: A Map of XRAM

The game's own map, [src/xram.h](src/xram.h), works in the same way and has more in it:

<!-- src/xram.h -->
```c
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
```

Some of these need care, and the types from the datasheets help:

- The OPL2's registers have to start at a multiple of 256, so they come first.
- Everything that the VGA system or the RIA reads as 16-bit words needs an even address. `rp6502_align()` in `CMakeLists.txt` checks all the names, and stops the build if one is odd.
- `_Static_assert()` stops the build if it all grows past 64 KB.

As the addresses follow from the layout, you can change the number of enemies or the size of a map in [src/layout.h](src/layout.h), and everything moves over.

## Step 3: The Art

All of the art is drawn in [Aseprite](https://www.aseprite.org/), and the sources are in [Sprites](Sprites). The game loads these files from `images`:

| File | What it is | Bytes |
|---|---|---:|
| `Player_4bpp.bin` | 6 images of 16×16: ahead, right, left, and 3 of an explosion | 768 |
| `Projectiles_4bpp.bin` | 13 images of 8×8: shots, pickups, asteroids, a blast | 416 |
| `Enemies_4bpp.bin` | 176 images of 16×16: 7 enemies, the letters of GAME OVER, 7 bosses | 22,528 |
| `StarFields_tiles_4bpp.bin` | 256 tiles of 8×8 for stars, text and the logo | 8,192 |
| `StarFields_BG_map.bin`, `StarFields_FG_map.bin` | Maps of 40×60 tiles, the far and the near stars | 2,400 each |
| `StarFields_HUD_map.bin` | A map of 40×30 tiles, the title screen | 1,200 |
| `*_palette.bin` | 16 colors each | 32 each |

**Why 16 colors?** At 4 bits per pixel a 16×16 image takes 128 bytes. With 256 colors it's 256 bytes, and all of this art would need 71 KB: more than there is. Each sprite can have its own palette, so there can be far more than 16 colors on the screen.

**A palette entry** is 16 bits: 5 each for blue, green and red, and one bit that makes it opaque. An entry of 0 is transparent. `COLOR_FROM_RGBA()` makes one from the usual 0 to 255.

### From Aseprite to the Picocomputer

1. Draw in **Indexed Color** mode, with 16 colors at most.
2. Put the images of a sprite sheet side by side in one row, with nothing between them.
3. Export a PNG, and convert it with [tools/convert_sprite.py](tools/convert_sprite.py), which needs `python3 -m pip install pillow`:

```bash
python3 tools/convert_sprite.py --bpp 4 --mode tile --extract-palette Sprites/Player.png
```

This writes `images/Player_4bpp.bin` and `images/Player_4bpp_palette.bin`. If the PNG isn't indexed or has too many colors, the script picks new ones, so it's better to get that right in Aseprite.

For a tile map, paint on a **tilemap layer**. Export the tiles as a PNG like the others. Then select the layer and run [tools/export_map.lua](tools/export_map.lua) in Aseprite. It writes a byte for each tile, row by row, as mode 2 wants it. Aseprite crops a map to what's painted, so put a tile that isn't empty in the top left and bottom right corners.

### Into the ROM

<!-- CMakeLists.txt -->
```cmake
# Art, loaded into XRAM with the ROM. src/xram.h says where.
rp6502_asset(RPStarHopper XRAM(XRAM_PLAYER_IMAGES) images/Player_4bpp.bin)
rp6502_asset(RPStarHopper XRAM(XRAM_PLAYER_PALETTE) images/Player_4bpp_palette.bin)
```

`rp6502_asset()` puts a file into the ROM. With `XRAM()`, it's in XRAM before `main()` starts. The program doesn't have to load anything.

## Step 4: The Main Loop

[src/main.c](src/main.c) is short. After setting everything up, it does this 60 times a second:

<!-- src/main.c -->
```c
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
```

It's the loop of step 1, with a rule that all of the game follows:

1. **Sync.** Wait for the picture to end.
2. **Commit.** Send everything that changed to XRAM, quickly.
3. **Input and update.** Take the rest of the time, almost 16 ms, to work out the next picture. This only changes copies in RAM.

No other part of the game writes to the screen, so nothing can ever be shown half finished. The game is one picture behind the player's thumbs, and nobody can tell.

At 8 MHz there are about 133,000 cycles from one picture to the next. If a pass takes longer than that, `frames` is 2 rather than 1. Then the music plays two frames' worth to keep its tempo, and `late_frames` counts it for the tests of [step 17](#step-17-tests-speed-and-size).

## Step 5: 73 Sprites

There's one sprite for the player, 40 for small things and 32 for enemies. Each kind is an array of structures in XRAM. [src/sprites.c](src/sprites.c) has a copy of them all in RAM. The rest of the game changes that by functions like this one:

<!-- src/sprites.c -->
```c
void sprites_enemy(uint8_t slot, int16_t x, int16_t y, uint8_t frame)
{
    mode5_sprite_t *sprite = &sprites.enemy[slot];
    sprite->x_pos_px = x;
    sprite->y_pos_px = y;
    sprite->xram_sprite_ptr = XRAM_ENEMY_IMAGES + frame * sizeof(image_16x16_t);
}
```

An animation is nothing more than pointing to another image. All of them are the same size, one after the other, so image `n` starts at `n` times that size.

A sprite that isn't used is parked at −32, −32, off the screen. When the frame is over, one call sends all 73 at once, 584 bytes:

<!-- src/sprites.c -->
```c
    xram0_write(XRAM_SPRITES, &sprites, sizeof(sprites));
```

A **boss** is 6 of the enemies' sprites side by side, 3 across and 2 down, that always move together.

### Animation with Colors

Some effects don't need any more images. The flame of the ship's engine is drawn in color 12, and nothing else is. Changing that one entry of the palette makes it flicker, and making it transparent turns the engine off:

<!-- src/sprites.c -->
```c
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
```

The flash when the ship is hit, the health bar turning red, the boss's weak spot and the rainbow of PRESS BUTTON are all done like this.

## Step 6: The Stars

Mode 2 fills a plane with 8×8 tiles from a map. [src/starfield.c](src/starfield.c) sets up two of them:

<!-- src/starfield.c -->
```c
    static const mode2_config_t far_config = {
        .x_wrap = true,
        .y_wrap = true,
        .width_tiles = STARS_COLS,
        .height_tiles = STARS_ROWS,
        .xram_data_ptr = XRAM_STARS_FAR_MAP,
        .xram_palette_ptr = XRAM_STARS_PALETTE,
        .xram_tile_ptr = XRAM_TILES,
    };
```

The map is 60 rows high, twice the screen, and `y_wrap` joins its end to its start. So scrolling a whole sky is a matter of one number:

<!-- src/starfield.c -->
```c
// Scrolling a whole screen of stars is one 16-bit write.
void starfield_commit(void)
{
    xram0_poke16(XRAM_STARS_FAR + offsetof(mode2_config_t, y_pos_px), far_y / 2);
    xram0_poke16(XRAM_STARS_NEAR + offsetof(mode2_config_t, y_pos_px), near_y / 2);
```

The near stars move faster than the far ones, and that alone gives the picture its depth.

Between levels the ship goes to warp speed. The stars speed up a little at a time, and some turn into streaks. Nothing in the maps changes for that. `xram_move()` copies five tiles over others, and every star that was made from them is a streak.

## Step 7: Text and Numbers

The HUD is a third tile map, in front of everything. The tiles have the letters and digits in them, so writing is putting the right numbers into the map:

<!-- src/hud.c -->
```c
void hud_text(uint8_t col, uint8_t row, const char *text)
{
    uint8_t *to = change_row(row) + col;
    while (*text)
        *to++ = tile_for(*text++);
}
```

[src/hud.c](src/hud.c) has the map in RAM. It remembers the first and the last row that changed, and `hud_commit()` sends only those. Drawing the score takes six divisions by 10, which are slow on a 6502, so it happens only when the score has changed:

<!-- src/hud.c -->
```c
void hud_score(uint32_t score)
{
    if (score != shown_score) {
        shown_score = score;
        hud_number(SCORE_COL, SCORE_ROW, score, SCORE_DIGITS);
    }
}
```

That's why the rest of the game can just call these functions in every frame, without keeping track of what's on the screen.

## Step 8: Keyboard and Gamepad

The RIA keeps a bit for every key in XRAM, and all about four gamepads. [src/input.c](src/input.c) turns both into the few things that a player can do:

<!-- src/input.h -->
```c
typedef enum {
    ACTION_UP = 0x01,
    ACTION_DOWN = 0x02,
    ACTION_LEFT = 0x04,
    ACTION_RIGHT = 0x08,
    ACTION_FIRE = 0x10,
    ACTION_PAUSE = 0x20,
    ACTION_ANY = 0x40,
} action_t;
```

The keys are a table, so changing them is easy:

<!-- src/input.c -->
```c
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
```

Any key that isn't in the table fires. For the gamepad, the RIA has the D-pad and the left stick as bits in the same order as `ACTION_UP` to `ACTION_RIGHT`, so those need no work at all.

`input_held()` is for what goes on as long as you hold it, such as moving. `input_pressed()` is only true in the first frame, for what should happen once, such as pausing.

**If your gamepad's buttons are wrong,** run the second program of this project, GamepadMapper. It asks for each button, and writes `JOYSTICK_SH.DAT`. With that file beside it, Star Hopper knows those buttons too. Most gamepads don't need this.

## Step 9: The Player

[src/player.c](src/player.c) is the ship: moving, firing, being hit, exploding and coming back.

A ship that moves by whole pixels can only have the speeds 1, 2, 3... This one starts at 1¼ pixels per frame and gains ¼ with every power-up. The 6502 has no floating point, so positions are **fixed point**, in sixteenths of a pixel ([src/motion.h](src/motion.h)):

<!-- src/motion.h -->
```c
typedef int16_t fix_t;
#define FIX(px) ((fix_t)((px) * 16))
#define PX(fix) ((int16_t)((fix) >> 4))
```

`FIX(1) / 4` is a quarter of a pixel. Adding and comparing work as always, and `PX()` gives the pixel to draw at. In every frame, `fly()` does this:

<!-- src/player.c -->
```c
    bool left = input_held(ACTION_LEFT);
    bool right = input_held(ACTION_RIGHT);
    if (left)
        x -= step;
    if (right)
        x += step;
    if (input_held(ACTION_UP))
        y -= step;
    if (input_held(ACTION_DOWN))
        y += step;
    x = clamp(x, 0, FIX(MAX_X));
    y = clamp(y, FIX(MIN_Y), FIX(MAX_Y));
```

What the ship is doing is a **state**: `FLYING`, `RISING` after a new ship, `EXPLODING` or `GONE`. `player_update()` calls a function for each. You'll see this again and again in the game: one variable that says what's going on, rather than many that could contradict each other.

## Step 10: Shots and Collisions

Shots, asteroids, pickups and blasts are all small, and all share one array of 40 in [src/projectile.c](src/projectile.c). The first 8 are for the player's shots, so the enemies can never use them up.

<!-- src/projectile.c -->
```c
typedef enum {
    NOTHING, // a free slot
    PLAYER_SHOT,
    ENEMY_SHOT,
    ASTEROID,
    PICKUP,
    BLAST,
} kind_t;

typedef struct
{
    uint8_t kind; // a kind_t
    uint8_t image, tick;
    fix_t x, y, vx, vy;
} projectile_t;
```

There's no `malloc()`. To fire, look for one whose kind is `NOTHING`; to remove it, set it back. The slot in this array is also the number of the sprite.

Two things touch if their boxes overlap in both directions:

<!-- src/motion.c -->
```c
bool boxes_touch(const box_t *a, const box_t *b)
{
    return a->x < b->x + b->w && b->x < a->x + a->w &&
           a->y < b->y + b->h && b->y < a->y + a->h;
}
```

The boxes are smaller than the pictures. The ship is 16 pixels wide, and only the 13 in the middle count. A shot is 2 by 4. When something that looked like a hit misses, nobody complains, but everybody does about the opposite.

Each player's shot is compared with each enemy. That's up to 8 × 32 tests in every frame, so the loop skips empty slots before it does anything else.

## Step 11: Enemies

There are seven types, in [src/enemy.c](src/enemy.c). Each has a function that starts one, and one that moves it by a frame:

| Type | What it does |
|---|---|
| Snake | Five in a row swing down the screen. One right above you dives. |
| Ambusher | Rises from below, stops, fires 6 shots, and goes on up |
| Runner | Goes around the edge of the screen, firing |
| Sprayer | Takes a place at the top and fans shots across you for 8 seconds |
| Diver | Comes down slowly, then dives at where you are |
| Invader | Marches in formation, and a step down at each side |
| Mine | Chases you, and bursts into two rings of shots |

The simplest is the diver:

<!-- src/enemy.c -->
```c
static void diver_update(enemy_t *e)
{
    e->x += e->vx;
    e->y += e->vy;
    if (e->phase == DESCENDING && --e->timer == 0) {
        aim(player_x() - PX(e->x), player_y() - PX(e->y), DIVE, &e->vx, &e->vy);
        e->phase = DIVING;
    }
}
```

`aim()` gives the speed in x and y to go straight at something. Real trigonometry would need a square root. This scales the distances so that the longer one is the speed. It's a little too fast diagonally, and quick to work out:

<!-- src/motion.c -->
```c
void aim(int16_t dx, int16_t dy, fix_t speed, fix_t *vx, fix_t *vy)
{
    int16_t distance = longer_side(dx, dy);
    if (distance == 0) {
        *vx = 0;
        *vy = speed;
        return;
    }
    // The product needs 32 bits. The result doesn't.
    *vx = (fix_t)((int32_t)dx * speed / distance);
    *vy = (fix_t)((int32_t)dy * speed / distance);
}
```

Enemies don't aim at you but at where you're about to be. `watch_player()` follows your speed, and `fire()` adds what you'd do in half the time that the shot needs. That is also how to dodge them: change direction.

The invaders move as one. Each only remembers its place in the formation, and `march()` moves the formation:

<!-- src/enemy.c -->
```c
static void march(formation_t *f)
{
    f->x += f->vx;
    int16_t left = PX(f->x);
    if (left <= FORMATION_MARGIN) {
        f->vx = SLOW;
        f->down += FORMATION_STEP;
    } else if (left + f->width >= SCREEN_WIDTH - FORMATION_MARGIN) {
        f->vx = -SLOW;
        f->down += FORMATION_STEP;
    }
    if (f->down > 0) {
        f->y += SLOW;
        f->down -= SLOW;
    }
}
```

**Random numbers** come from [src/rng.c](src/rng.c), and start the same in every game. So the enemies are the same every time, if you do the same. Players learn a game like that, and tests can rely on it.

## Step 12: Waves and Levels

A level has 13 waves, and [src/waves.c](src/waves.c) is mostly tables. The leader of each wave is the same in all levels:

<!-- src/waves.c -->
```c
static const uint8_t leaders[WAVES] = {
    SNAKE, AMBUSHER, RUNNER, SPRAYER, DIVER, INVADER, MINE,
    INVADER, DIVER, SPRAYER, RUNNER, AMBUSHER, SNAKE};
```

From level 2, others join in, and this is how many:

<!-- src/waves.c -->
```c
// How many of each, by level.
static const struct { uint8_t others, more_others; } mix[LEVELS] = {
    {0, 0}, {1, 0}, {3, 0}, {5, 0}, {5, 5}, {5, 5}, {5, 5}};
```

The next wave comes when this one is gone, or after 4 seconds, whichever is first. Who lets them pile up has more to deal with.

## Step 13: Bosses

Seven bosses could be seven programs. Most of it is the same, though, so [src/boss.c](src/boss.c) has one, and a table with what's different:

<!-- src/boss.c -->
```c
// The seven bosses. They share everything but this.
static const struct
{
    uint8_t weak_x, weak_w;  // the part that can be hit
    uint8_t stunt;
    bool needs_escort;       // can only be hurt while there are enemies
    bool streams;            // fires all the time, too
    uint8_t cycle_frames;    // from one burst to the next
    uint8_t shot_frames;     // between the shots of a burst
    uint16_t wave_frames;    // from one wave to the next
    uint8_t spawn_frames;    // between the enemies of a wave
} bosses[LEVELS] = {
    {20, 9, STAYS, false, false, 180, 8, 420, 12},
    {11, 26, LEAPS, false, false, 180, 8, 420, 12},
    {20, 9, SLIDES, false, false, 180, 8, 420, 12},
    {20, 9, STAYS, true, false, 180, 8, 420, 12},
    {20, 9, DROPS, false, false, 180, 8, 420, 12},
    {20, 9, STAYS, false, true, 120, 3, 420, 12},
    {20, 9, STAYS, false, false, 180, 8, 0, 24},
};
```

| Boss | What's special |
|---|---|
| 1 | Nothing: a good first one |
| 2 | Leaps off the top, and comes back from below you |
| 3 | Slides down, across to you, and up again |
| 4 | Can only be hurt while there are enemies around |
| 5 | Drops onto you, twice |
| 6 | Fires all the time |
| 7 | Its waves never stop |

Otherwise they patrol between eight points, fire when you're in front of them, and send waves of the enemy with their own number. What they're doing at the moment is a state again: `PATROLLING`, `LEAPING`, `SINKING`...

## Step 14: From the Title to the End

[src/game.c](src/game.c) puts it all together, and it's a state machine too:

<!-- src/game.c -->
```c
// The game is always in one of these, in about this order.
static enum {
    TITLE,
    ARRIVING, // the ship flies to its start
    WAVES,
    BOSS,
    LEAVING,  // the ship flies to its place beside the bonus table
    BONUS,
    FAILED,   // the boss got away
    ENDING,
} game_state;
```

Each state has a function that begins it, such as `begin_boss()`, and a case in `game_update()` that runs a frame of it. All of the rules about what follows what are in this file: when you lose a ship, when there's an extra one, what the music is.

Pausing is easy in a game like this. `game_update()` returns early, nothing moves, and the picture stays, as it's in XRAM.

Three helpers have files of their own:

- [src/prompt.c](src/prompt.c) is PRESS BUTTON. It ignores presses for the first second, so that somebody still firing doesn't skip the screen, and then waits for a button to be pressed *and let go*.
- [src/bonus.c](src/bonus.c) counts the kills. Holding fire calls the same step 8 times per frame.
- [src/ending.c](src/ending.c) has the flying letters of GAME OVER, and the fireworks and parade for those who win.

## Step 15: Sound on Three Devices

The RIA has three sound devices, and they all play at the same time:

| Device | What it is | What it's for here |
|---|---|---|
| **OPL2** | FM synthesizer with 9 channels, the sound card of the early 1990s | Music |
| **PSG** | 8 channels with simple waves and noise | Shots, hits, pickups, jingles |
| **PCM** | Plays recorded samples | Explosions |

Each has its own job, so an effect never takes a note away from the music.

### Music: the OPL2

You play the OPL2 by writing to its 256 registers, which are in XRAM like everything else:

<!-- src/music.c -->
```c
// The OPL2 watches its 256 bytes of XRAM: writing one sets a register.
static void opl_write(uint8_t reg, uint8_t value)
{
    xram1_poke8(XRAM_OPL + reg, value);
}
```

A song is a long list of such writes. They're composed in [Furnace](https://github.com/tildearrow/furnace), whose sources are in [music/fur_levels](music/fur_levels):

1. Start a song for the **Yamaha YM3812 (OPL2)**, and no other chip.
2. For instruments, load a bank such as `Apogee-IMF-90.wopl`.
3. Set a loop, so the song never ends.
4. Export a **.vgm** into `music`. `python3 tools/export_vgm.py` does that for all of them.

These songs were composed by a program, [tools/generate_music.py](tools/generate_music.py), which can make you others.

A VGM file is meant for many chips, and times its writes in samples of 1/44100 second. Sorting that out would keep the 6502 busy, so the build does it, with [tools/pack_opl.py](tools/pack_opl.py):

<!-- src/music.c -->
```c
//   4 bytes   where the song goes on after its end, from the file's start
//   then      1-127    this many pairs follow: a register and its value
//             128+n    wait for n frames
//             0        the end
```

Then playing a frame is only this:

<!-- src/music.c -->
```c
static void play_frame(void)
{
    if (--wait)
        return;
    while (wait == 0) {
        uint8_t code = next_byte();
        if (code == SONG_END) {
            start_at(loop_start);
        } else if (code >= SONG_WAIT) {
            wait = code - SONG_WAIT;
        } else {
            while (code--) {
                uint8_t reg = next_byte();
                opl_write(reg, next_byte());
            }
            fill();
        }
    }
}
```

The songs are too long to have in memory. They stay in the ROM as files, `ROM:Level_01.opl` and so on, and stream through a buffer of 1 KB. `read_xram()` reads from a file right into XRAM, so not even those bytes go through the 6502:

<!-- src/music.c -->
```c
static void fill(void)
{
    while (filled <= HALF) {
        // From the ROM to XRAM, without a byte going through the 6502.
        int got = read_xram(XRAM_SONG + fill_at, HALF, file);
        if (got <= 0)
            return;
        filled += got;
        fill_at = (fill_at + got) & (SONG_BUFFER - 1);
    }
}
```

### Effects: the PSG

A PSG channel is a structure of 8 bytes: frequency, wave, and an envelope that makes it fade by itself. Set its *gate*, and it plays. A laser is a note whose pitch falls quickly, so an effect in [src/sfx.c](src/sfx.c) is a list of steps, each with a pitch that slides:

<!-- src/sfx.c -->
```c
typedef struct
{
    uint8_t frames; // 0 is the end. With NEW_NOTE, the envelope restarts
    int16_t slide;  // added to the frequency each frame
    uint16_t freq;  // from here on it's a psg_channel_t, up to its gate
    uint8_t duty, attack, decay, release_wave, pan_gate;
} step_t;
```

The channels are used in four pairs, called *lanes*: the player, enemies, pickups, and jingles. A new effect only cuts off one of its own lane, and only if that isn't more important. So you always hear your own shots.

`sfx_play()` doesn't play anything yet. It writes down what's wanted, and `sfx_update()` starts the most important one per lane at the end of the frame. A mine that fires 24 shots at once makes one sound.

The effects are made by [tools/generate_sfx.py](tools/generate_sfx.py). This is the player's laser, from 1150 to 380 Hz in 7 frames:

<!-- tools/generate_sfx.py -->
```python
def player_fire():
    return Voice(SQUARE, 7, decay=5, duty=96).slide(1150, 380, 7),
```

Change something there, run it, and build again.

### Samples: the PCM Device

You can't make a good explosion from simple waves, so [src/samples.c](src/samples.c) plays recordings. The PCM device is a file: open it with the rate, the bits and the channels, and write samples.

<!-- src/samples.c -->
```c
    pcm = open("PCM:22050,8,1", O_WRONLY);
```

It takes as much as it has room for, up to 4 KB, and returns at once. A frame plays 368 bytes, so there's plenty in advance even if a frame is late:

<!-- src/samples.c -->
```c
    int taken = write_xram(at, waiting, pcm);
    if (taken > 0) {
        at += taken;
        waiting -= taken;
    }
```

The samples are WAV files in [music/sfx](music/sfx): 22,050 Hz, mono, 16-bit. Replace one with a recording of your own, and the build packs it.

## Step 16: Saving the High Score

`SAVE:` is a drive that belongs to the ROM. It's on the USB drive of a Picocomputer, in a file beside the ROM in the emulator, and in the browser's storage on the web. [src/score.c](src/score.c) uses it like any other:

<!-- src/score.c -->
```c
bool score_save(void)
{
    if (high_score == saved_score)
        return true;
    int fd = open(SAVE_NEW, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0)
        return false;
    bool written = write(fd, &high_score, sizeof(high_score)) == sizeof(high_score) && syncfs(fd) >= 0;
    if (close(fd) < 0 || !written || rename(SAVE_NEW, SAVE_FILE) < 0)
        return false;
    saved_score = high_score;
    return true;
}
```

It writes a new file, and gives it the old one's name when it's complete. Somebody who switches off at the wrong moment still has the old score. Every step can fail, for example without a USB drive, and then the game says SCORE NOT SAVED rather than nothing.

## Step 17: Tests, Speed and Size

The emulator can be driven by a script. It presses keys, reads and writes the program's variables by name, looks at the screen, and records the sound. [tests](tests) has a few such scripts, and `ctest` runs them all in about 15 seconds:

| Test | What it checks |
|---|---|
| `play` | A game from the title to GAME OVER and back, with a pause |
| `boss_1` to `boss_7` | Each boss, the bonus screen, and what follows |
| `contact` | An enemy that flies into you hurts, in a boss fight too |
| `speed_1` to `speed_7` | 60 pictures a second in the busiest parts of each level |
| `sound` | Every effect can be heard, on top of the music |
| `save` | The high score is there after switching off and on |
| `pads` | The gamepad, and the file of GamepadMapper |
| `first_sprite` | The program of step 1 |
| `readme` | The code on this page is the code in the source |

A test in Python looks like this:

<!-- tests/play.py -->
```python
    # Nothing moves during a pause.
    g.tap("p")
    g.cmd("mark")
    g.run(30)
    g.cmd("expect-same")
```

**Speed.** `-Os` makes the compiler look for small code that is still fast. `-O2` inlines so much that the program doesn't fit into RAM, and `-Oz`, the smallest, was too slow for level 5. Try such things early, and measure.

What helps most on a 6502:

- Use `uint8_t` wherever it fits. The 6502 works on 8 bits, and 32 take it many times as long.
- Avoid multiplying and dividing in loops. By a power of two is fine.
- Don't write to XRAM what hasn't changed.
- Test what's most often false first.

**Size.** The program and its variables take 47 of the 63.75 KB, and about 16 KB are free for more. In XRAM it's about 22 KB.

## Where Things Are

| Files in `src` | |
|---|---|
| `main.c` | Setting up, and the main loop |
| `game.c` | The game's states, lives, pausing, the status line |
| `player.c`, `projectile.c`, `enemy.c`, `waves.c`, `boss.c` | What moves |
| `bonus.c`, `ending.c`, `prompt.c` | The screens in between |
| `sprites.c`, `starfield.c`, `hud.c` | The picture. Only these three write to it |
| `music.c`, `sfx.c`, `samples.c` | The three sound devices |
| `input.c`, `score.c` | Controls, and the score and its file |
| `motion.c`, `rng.c` | Fixed point, boxes, aiming; random numbers |
| `xram.h`, `layout.h`, `datasheet.h` | The map of XRAM, sizes, and the datasheets' structures |
| `gamepad_mapper.c` | A program of its own |

The dependencies go one way. The files for what moves use the picture and the sound, which know nothing about the game.

## Things to Try

- **Change the difficulty.** `HIT_DAMAGE` and `LIVES_START` in `game.c`, `SPEED_START` in `player.c`, `mix` in `waves.c`.
- **Draw another ship** in `Sprites/Player.aseprite`, and convert it.
- **Make an effect sound different** in `tools/generate_sfx.py`.
- **Invent a boss.** Give one another `stunt`, and add its states to `move()`.
- **Add an eighth enemy.** It needs six images in the sheet, a type in `enemy.h`, two functions in `enemy.c`, points in `score.c`, and a place in `waves.c`.
- **Two players?** There are four gamepads, and room in RAM.

When you publish a game on GitHub, the SDK can put it on a web page to play in the browser, as this one is. [Its documentation](https://picocomputer.github.io/sdk.html) shows how.
