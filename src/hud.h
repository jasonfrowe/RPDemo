#ifndef HUD_H
#define HUD_H

#include <stdbool.h>
#include <stdint.h>

// Everything made of letters and tiles: a Mode 2 tile map on plane 2, in
// front of the game. As with the sprites, these functions change copies in
// RAM, and hud_commit() sends what changed to XRAM right after vsync.
void hud_init(void);
void hud_commit(void);

void hud_title(void);       // the map as it was drawn, with the big logo
void hud_clear_title(void); // the logo makes way for the game

// Text and numbers anywhere. Capitals, digits, space, = and x (times).
void hud_text(uint8_t col, uint8_t row, const char *text);
void hud_number(uint8_t col, uint8_t row, uint32_t value, uint8_t digits);
void hud_clear(uint8_t col, uint8_t row, uint8_t cols);

// All text shares one color of the palette.
void hud_text_yellow(void);
void hud_text_rainbow(void); // call it every frame, for a cycling color

// Large words in the middle of the screen, or NULL for none. The text has to
// stay where it is, as PAUSED covers it for a while.
void hud_banner(const char *text);
void hud_paused(bool paused);

// The game's status. These may be called every frame: each one draws only
// when its value has changed.
void hud_score(uint32_t score);
void hud_multiplier(uint8_t multiplier);
void hud_health(uint8_t health);
void hud_health_color(bool hurt, bool low);
void hud_lives(uint8_t lives);
void hud_speed(uint8_t pickups);
void hud_power(uint8_t pickups);

// Blinks the ship that was just won or lost.
void hud_flash_life(uint8_t before, uint8_t after);
void hud_animate(void);

void hud_boss(bool visible);
void hud_boss_health(uint8_t health);

#endif // HUD_H
