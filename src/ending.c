#include "enemy.h"
#include "ending.h"
#include "hud.h"
#include "layout.h"
#include "motion.h"
#include "music.h"
#include "player.h"
#include "projectile.h"
#include "prompt.h"
#include "rng.h"
#include "score.h"
#include "sfx.h"
#include "sprites.h"
#include "starfield.h"

#define TIMEOUT_FRAMES 6528 // 108.8 seconds

static enum { EXPLODING, SPELLING, LOST, WON } state;
static uint16_t timer;
static uint8_t delay;   // before something starts
static uint8_t reading; // frames that GAME OVER has been complete
static bool saved;

// The logo and the score, in front of the stars at warp speed.
static void show_title(void)
{
    starfield_warp();
    hud_title();
    if (!saved)
        hud_text(12, 27, "SCORE NOT SAVED");
    prompt_open(PROMPT_ROW_MIDDLE);
}

bool ending_shows_title(void)
{
    return state >= LOST;
}

// ---- GAME OVER: eight letters fly in from all sides ----

#define LETTERS        8
#define LETTER_DELAY   8
#define READING_FRAMES 121

static fix_t letter_x[LETTERS], letter_y[LETTERS];

static void show_letter(uint8_t i)
{
    sprites_enemy(i, PX(letter_x[i]), PX(letter_y[i]), LETTER_FIRST_FRAME + i);
}

static void letters_begin(void)
{
    static const struct { int16_t x, y; } start[LETTERS] = {
        {-16, 40}, {342, 46}, {88, -26}, {214, 271},
        {-40, 112}, {366, 110}, {200, -46}, {126, 291},
    };
    for (uint8_t i = 0; i < LETTERS; i++) {
        letter_x[i] = FIX(start[i].x);
        letter_y[i] = FIX(start[i].y);
        show_letter(i);
    }
    delay = LETTER_DELAY;
    reading = 0;
}

// True once they're all in place.
static bool letters_update(void)
{
    bool done = true;
    if (delay) {
        delay--;
        return false;
    }
    for (uint8_t i = 0; i < LETTERS; i++) {
        fix_t goal_x = FIX((SCREEN_WIDTH - LETTERS * ENEMY_SIZE) / 2 + i * ENEMY_SIZE);
        fix_t goal_y = FIX((SCREEN_HEIGHT - ENEMY_SIZE) / 2 + 24);
        if (!move_toward(&letter_x[i], &letter_y[i], goal_x, goal_y, FIX(1)))
            done = false;
        show_letter(i);
    }
    return done;
}

// ---- YOU WIN: a parade of the bosses, each circled by its enemies ----

#define PARADE_DELAY  60
#define PARADE_X      ((SCREEN_WIDTH - BOSS_WIDTH) / 2)
#define PARADE_Y      152 // below the logo
#define DANCERS       4
#define CIRCLE_POINTS 16
#define CIRCLE_FRAMES 3 // from one point to the next
#define CIRCLES       5

#define FIREWORK_FRAMES 18

static enum { ARRIVING, CIRCLING, DEPARTING } parade;
static uint8_t parade_boss;
static int16_t parade_y;
static uint8_t circle_tick, circle_point, circles;
static uint8_t firework_timer;
static uint16_t rng;

static void parade_next(uint8_t boss)
{
    parade_boss = boss;
    parade_y = -BOSS_HEIGHT;
    parade = ARRIVING;
}

static void circle(void)
{
    // An oval, as the 6502 has no sine.
    static const int8_t oval[CIRCLE_POINTS][2] = {
        {26, 0}, {24, 6}, {18, 11}, {10, 14}, {0, 16}, {-10, 14}, {-18, 11}, {-24, 6},
        {-26, 0}, {-24, -6}, {-18, -11}, {-10, -14}, {0, -16}, {10, -14}, {18, -11}, {24, -6},
    };

    if (++circle_tick == CIRCLE_FRAMES) {
        circle_tick = 0;
        if (++circle_point == CIRCLE_POINTS) {
            circle_point = 0;
            circles++;
        }
    }
    for (uint8_t i = 0; i < DANCERS; i++) {
        const int8_t *at = oval[(circle_point + i * (CIRCLE_POINTS / DANCERS)) % CIRCLE_POINTS];
        sprites_enemy(i, PARADE_X + (BOSS_WIDTH - ENEMY_SIZE) / 2 + at[0],
                      parade_y + (BOSS_HEIGHT - ENEMY_SIZE) / 2 + at[1],
                      ENEMY_FIRST_IMAGE(parade_boss));
    }
}

static void parade_update(void)
{
    if (delay) {
        delay--;
        return;
    }
    switch (parade) {
    case ARRIVING:
        parade_y += 2;
        if (parade_y >= PARADE_Y) {
            circle_tick = circle_point = circles = 0;
            parade = CIRCLING;
        }
        break;
    case CIRCLING:
        circle();
        if (circles == CIRCLES)
            parade = DEPARTING;
        break;
    case DEPARTING:
        circle();
        parade_y += 3;
        if (parade_y > SCREEN_HEIGHT) {
            enemies_clear();
            parade_next(parade_boss == LEVELS - 1 ? 0 : parade_boss + 1);
            return;
        }
        break;
    }
    sprites_boss(PARADE_X, parade_y, BOSS_FRAMES(parade_boss));
}

static void fireworks_update(void)
{
    projectiles_update();
    if (firework_timer) {
        firework_timer--;
    } else {
        firework_timer = FIREWORK_FRAMES;
        int16_t x = rng_range(&rng, 24, SCREEN_WIDTH - 24);
        projectile_explosion(x, rng_range(&rng, HUD_HEIGHT + 8, SCREEN_HEIGHT - 40));
    }
}

// ---- Both ----

void ending_begin(bool victory)
{
    timer = TIMEOUT_FRAMES;
    enemies_clear();
    projectiles_clear();
    saved = score_save();
    if (victory) {
        state = WON;
        show_title();
        hud_banner("YOU WIN");
        music_play(SONG_VICTORY);
        sfx_play(SFX_VICTORY);
        rng = 0x9E17;
        firework_timer = 0;
        delay = PARADE_DELAY;
        parade_next(0);
    } else {
        state = EXPLODING;
        music_stop();
    }
}

bool ending_update(void)
{
    switch (state) {
    case EXPLODING:
        player_update();
        if (player_is_gone()) {
            music_play(SONG_GAME_OVER);
            letters_begin();
            state = SPELLING;
        }
        break;
    case SPELLING:
        if (letters_update()) {
            sprites_player(OFFSCREEN, OFFSCREEN);
            if (++reading == READING_FRAMES) {
                state = LOST;
                show_title();
            }
        }
        break;
    case LOST:
        break;
    case WON:
        player_idle();
        parade_update();
        fireworks_update();
        hud_text_rainbow();
        break;
    }
    return --timer == 0;
}
