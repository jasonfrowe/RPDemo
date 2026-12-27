#include <string.h>
#include "boss.h"
#include "hud.h"
#include "xram.h"

// Tiles of images/StarFields_tiles.aseprite.
#define TILE_BLANK      0
#define TILE_DIGIT_0    19
#define TILE_HEALTH     47  // an empty piece of the bar; the 8 before it fill up
#define TILE_BOSS       219 // the same for the boss's bar
#define TILE_TIMES      225
#define TILE_EQUALS     226
#define TILE_LETTER_A   227
#define TILE_LIFE       253
#define TILE_SPEED      254
#define TILE_POWER      255

// Colors of the HUD's palette that change.
#define TEXT_COLOR   2
#define HEALTH_COLOR 10
#define BOSS_COLOR   12

#define YELLOW COLOR_FROM_RGBA(255, 255, 80, 255)

// Where things are, in tiles.
#define SCORE_COL      17
#define SCORE_ROW      1
#define SCORE_DIGITS   6
#define HEALTH_COL     17
#define HEALTH_ROW     2
#define SPEED_COL      4
#define POWER_COL      9
#define LIVES_COL      26
#define STATUS_ROW     1
#define MULTIPLIER_ROW 28
#define BOSS_LABEL_ROW 24
#define BOSS_BAR_ROW   25
#define BANNER_ROW     14
#define BANNER_MAX     14

#define BAR_TILES       6
#define HEALTH_PER_TILE 8
#define PICKUPS_SHOWN   4
#define LIVES_SHOWN     3

#define RAINBOW_FRAMES      6
#define HURT_FRAMES         3
#define LIFE_FLASH_FRAMES   30
#define LIFE_BLINK_FRAMES   4

// What goes to XRAM at the next commit, and which rows of it have changed.
static uint8_t map[HUD_ROWS][HUD_COLS];
static uint8_t first_changed, last_changed;
static palette_t colors;
static bool colors_changed;

static uint16_t health_color, boss_color; // as the palette was drawn
static uint8_t rainbow_tick, rainbow_index;
static uint8_t hurt_tick;
static uint8_t life_col, life_flash;
static bool life_won;
static const char *banner;

// The status as drawn. UNKNOWN is none of the values, so it's drawn again.
#define UNKNOWN 0xFF
static uint32_t shown_score;
static uint8_t shown_multiplier, shown_health, shown_lives, shown_speed, shown_power;

static const uint16_t rainbow[] = {
    COLOR_FROM_RGBA(255, 0, 0, 255),
    COLOR_FROM_RGBA(255, 128, 0, 255),
    COLOR_FROM_RGBA(255, 255, 0, 255),
    COLOR_FROM_RGBA(0, 255, 0, 255),
    COLOR_FROM_RGBA(0, 255, 255, 255),
    COLOR_FROM_RGBA(0, 0, 255, 255),
    COLOR_FROM_RGBA(255, 0, 255, 255),
};

static void set_color(uint8_t index, uint16_t color)
{
    if (colors[index] != color) {
        colors[index] = color;
        colors_changed = true;
    }
}

// Where a row of the map is in RAM, for writing.
static uint8_t *change_row(uint8_t row)
{
    if (row < first_changed)
        first_changed = row;
    if (row > last_changed)
        last_changed = row;
    return map[row];
}

static void put_tile(uint8_t col, uint8_t row, uint8_t tile)
{
    change_row(row)[col] = tile;
}

void hud_init(void)
{
    static const mode2_config_t config = {
        .width_tiles = HUD_COLS,
        .height_tiles = HUD_ROWS,
        .xram_data_ptr = XRAM_HUD_MAP,
        .xram_palette_ptr = XRAM_HUD_PALETTE,
        .xram_tile_ptr = XRAM_TILES,
    };

    xram0_read(colors, XRAM_HUD_PALETTE, sizeof(colors));
    health_color = colors[HEALTH_COLOR];
    boss_color = colors[BOSS_COLOR];
    hud_title();
    hud_commit();

    xram0_write(XRAM_HUD, &config, sizeof(config));
    xreg_vga_mode2(MODE2_4BPP | MODE2_8X8, XRAM_HUD, 2, 0, 0);
}

void hud_commit(void)
{
    if (colors_changed) {
        colors_changed = false;
        xram0_write(XRAM_HUD_PALETTE, colors, sizeof(colors));
    }
    if (first_changed <= last_changed) {
        xram0_write(XRAM_HUD_MAP + first_changed * HUD_COLS, map[first_changed],
                    (last_changed - first_changed + 1) * HUD_COLS);
        first_changed = HUD_ROWS;
        last_changed = 0;
    }
}

void hud_title(void)
{
    xram0_read(map, XRAM_HUD_TITLE_MAP, sizeof(map));
    first_changed = 0;
    last_changed = HUD_ROWS - 1;
    set_color(TEXT_COLOR, rainbow[rainbow_index]);
    hud_banner(NULL);
    life_flash = 0;
    shown_score = 0xFFFFFFFF;
    shown_multiplier = shown_health = shown_lives = shown_speed = shown_power = UNKNOWN;
}

void hud_clear_title(void)
{
    for (uint8_t row = 4; row <= 17; row++)
        hud_clear(8, row, 25);
}

// ---- Text ----

static uint8_t tile_for(char c)
{
    if (c >= 'A' && c <= 'Z')
        return (uint8_t)(TILE_LETTER_A + (c - 'A'));
    if (c >= '0' && c <= '9')
        return (uint8_t)(TILE_DIGIT_0 + (c - '0'));
    if (c == 'x')
        return TILE_TIMES;
    if (c == '=')
        return TILE_EQUALS;
    return TILE_BLANK;
}

void hud_text(uint8_t col, uint8_t row, const char *text)
{
    uint8_t *to = change_row(row) + col;
    while (*text)
        *to++ = tile_for(*text++);
}

void hud_number(uint8_t col, uint8_t row, uint32_t value, uint8_t digits)
{
    uint8_t *to = change_row(row) + col;
    for (uint8_t i = digits; i-- > 0;) {
        to[i] = (uint8_t)(TILE_DIGIT_0 + value % 10);
        value /= 10;
    }
    if (value) // too wide: show all nines
        memset(to, TILE_DIGIT_0 + 9, digits);
}

void hud_clear(uint8_t col, uint8_t row, uint8_t cols)
{
    memset(change_row(row) + col, TILE_BLANK, cols);
}

void hud_text_yellow(void)
{
    set_color(TEXT_COLOR, YELLOW);
}

void hud_text_rainbow(void)
{
    if (++rainbow_tick < RAINBOW_FRAMES)
        return;
    rainbow_tick = 0;
    if (++rainbow_index == sizeof(rainbow) / sizeof(rainbow[0]))
        rainbow_index = 0;
    set_color(TEXT_COLOR, rainbow[rainbow_index]);
}

static void draw_banner(const char *text)
{
    hud_clear((HUD_COLS - BANNER_MAX) / 2, BANNER_ROW, BANNER_MAX);
    if (text) {
        hud_text_yellow();
        hud_text((uint8_t)((HUD_COLS - strlen(text)) / 2), BANNER_ROW, text);
    }
}

void hud_banner(const char *text)
{
    banner = text;
    draw_banner(text);
}

void hud_paused(bool paused)
{
    draw_banner(paused ? "PAUSED" : banner);
}

// ---- Status ----

// A bar of 8 steps to a tile.
static void draw_bar(uint8_t col, uint8_t row, uint8_t health, uint8_t empty_tile)
{
    for (uint8_t i = 0; i < BAR_TILES; i++) {
        uint8_t fill = health < HEALTH_PER_TILE ? health : HEALTH_PER_TILE;
        put_tile(col + i, row, empty_tile - fill);
        health -= fill;
    }
}

static void draw_row_of(uint8_t col, uint8_t tile, uint8_t count, uint8_t max)
{
    for (uint8_t i = 0; i < max; i++)
        put_tile(col + i, STATUS_ROW, i < count ? tile : TILE_BLANK);
}

void hud_score(uint32_t score)
{
    if (score != shown_score) {
        shown_score = score;
        hud_number(SCORE_COL, SCORE_ROW, score, SCORE_DIGITS);
    }
}

void hud_multiplier(uint8_t multiplier)
{
    if (multiplier != shown_multiplier) {
        shown_multiplier = multiplier;
        hud_number(0, MULTIPLIER_ROW, multiplier, 1);
        hud_text(1, MULTIPLIER_ROW, "x");
    }
}

void hud_health(uint8_t health)
{
    if (health != shown_health) {
        shown_health = health;
        draw_bar(HEALTH_COL, HEALTH_ROW, health, TILE_HEALTH);
    }
}

void hud_health_color(bool hurt, bool low)
{
    uint16_t color = low ? COLOR_FROM_RGBA(255, 24, 24, 255) : health_color;
    if (hurt) {
        if (++hurt_tick == HURT_FRAMES * 2)
            hurt_tick = 0;
        if (hurt_tick < HURT_FRAMES)
            color = COLOR_FROM_RGBA(255, 255, 255, 255);
    } else {
        hurt_tick = 0;
    }
    set_color(HEALTH_COLOR, color);
}

void hud_speed(uint8_t pickups)
{
    if (pickups != shown_speed) {
        shown_speed = pickups;
        draw_row_of(SPEED_COL, TILE_SPEED, pickups, PICKUPS_SHOWN);
    }
}

void hud_power(uint8_t pickups)
{
    if (pickups != shown_power) {
        shown_power = pickups;
        draw_row_of(POWER_COL, TILE_POWER, pickups, PICKUPS_SHOWN);
    }
}

void hud_lives(uint8_t lives)
{
    if (lives == shown_lives)
        return;
    shown_lives = lives;
    for (uint8_t i = 0; i < LIVES_SHOWN; i++)
        put_tile(LIVES_COL + i * 2, STATUS_ROW, i < lives ? TILE_LIFE : TILE_BLANK);
}

void hud_flash_life(uint8_t before, uint8_t after)
{
    life_won = after > before;
    life_col = (uint8_t)(LIVES_COL + (life_won ? before : after) * 2);
    life_flash = LIFE_FLASH_FRAMES;
}

void hud_animate(void)
{
    if (life_flash == 0)
        return;
    // Every other time it looks as it did before. It ends as it is now.
    life_flash--;
    bool now = ((LIFE_FLASH_FRAMES - life_flash) / LIFE_BLINK_FRAMES) & 1;
    put_tile(life_col, STATUS_ROW, (life_flash == 0 || now) == life_won ? TILE_LIFE : TILE_BLANK);
}

void hud_boss(bool visible)
{
    if (visible) {
        hud_text_yellow();
        hud_text(0, BOSS_LABEL_ROW, "BOSS");
    } else {
        hud_clear(0, BOSS_LABEL_ROW, 4);
        hud_clear(0, BOSS_BAR_ROW, BAR_TILES);
        set_color(BOSS_COLOR, boss_color);
    }
}

void hud_boss_health(uint8_t health)
{
    set_color(BOSS_COLOR, health <= BOSS_HEALTH / 3 ? COLOR_FROM_RGBA(255, 32, 32, 255)
                                                    : COLOR_FROM_RGBA(32, 255, 32, 255));
    draw_bar(0, BOSS_BAR_ROW, health, TILE_BOSS);
}
