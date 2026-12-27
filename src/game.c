#include "bonus.h"
#include "boss.h"
#include "ending.h"
#include "enemy.h"
#include "game.h"
#include "hud.h"
#include "input.h"
#include "layout.h"
#include "music.h"
#include "player.h"
#include "projectile.h"
#include "prompt.h"
#include "score.h"
#include "sfx.h"
#include "starfield.h"
#include "waves.h"

#define HIT_DAMAGE 4

#define LIVES_START      2 // besides the ship that's flying
#define LIVES_MAX        3
#define EXTRA_LIFE_SCORE 100000

#define BONUS_X      240 // where the ship waits beside the table
#define BONUS_Y      120
#define BONUS_DELAY  61

#define WARNING_FRAMES 41 // from one beep to the next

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

static bool paused;
static uint8_t level;
static uint8_t lives;
static uint32_t next_life;
static uint8_t delay;
static uint8_t warning_timer;
static bool banner_shown;

// ---- From one state to another ----

static void begin_title(void)
{
    game_state = TITLE;
    boss_reset();
    enemies_reset();
    projectiles_clear();
    projectiles_restart_pickups();
    player_reset();
    starfield_warp();
    hud_title();
    hud_text(13, 17, "HISCORE=");
    hud_number(21, 17, score_high(), 6);
    prompt_open(PROMPT_ROW_MIDDLE);
    music_play(SONG_TITLE);
}

static void begin_level(void)
{
    static char text[] = "LEVEL 00";
    text[7] = '0' + level;

    enemies_clear();
    waves_begin(level);
    score_reset_kills();
    starfield_cruise();
    hud_clear_title();
    bonus_clear();
    hud_banner(text);
    banner_shown = true;
    music_play(SONG_LEVEL_1 + level - 1);
}

static void begin_game(void)
{
    level = 1;
    lives = LIVES_START;
    next_life = EXTRA_LIFE_SCORE;
    score_reset();
    game_state = WAVES;
    begin_level();
}

static void begin_boss(void)
{
    game_state = BOSS;
    player_calm();
    projectiles_clear();
    enemies_clear();
    boss_begin(level);
    music_play(level == LEVELS ? SONG_LAST_BOSS : SONG_BOSS);
}

static void begin_bonus(void)
{
    game_state = BONUS;
    hud_banner(NULL);
    starfield_warp();
    bonus_begin(level);
    music_play(SONG_BONUS);
}

static void begin_ending(bool victory)
{
    game_state = ENDING;
    boss_reset();
    ending_begin(victory);
}

// A button was pressed on a screen that waited for it.
static void go_on(void)
{
    switch (game_state) {
    case TITLE:
        begin_game();
        break;
    case BONUS:
        if (level == LEVELS) {
            begin_ending(true);
        } else {
            level++;
            game_state = ARRIVING;
            begin_level();
        }
        break;
    case FAILED:
        game_state = WAVES;
        begin_level();
        break;
    default:
        begin_title();
        break;
    }
}

// ---- Playing ----

static void check_hits(void)
{
    box_t box = player_box();
    if (player_is_safe())
        return;
    if (projectile_hits_player(&box) || enemies_hit_player(&box) ||
        (game_state == BOSS && boss_touches(&box))) {
        player_hurt(HIT_DAMAGE);
        score_reset_multiplier();
    }
}

static void warn_of_low_health(void)
{
    if (!player_is_low()) {
        warning_timer = 0;
    } else if (warning_timer) {
        warning_timer--;
    } else {
        warning_timer = WARNING_FRAMES - 1;
        sfx_play(SFX_LOW_HEALTH);
    }
}

// What the waves and the boss have in common. False without a ship.
static bool play(void)
{
    player_update();
    projectiles_update();
    enemies_update();
    if (game_state == WAVES)
        waves_update();
    if (banner_shown && enemies_any()) {
        banner_shown = false;
        hud_banner(NULL);
    }
    check_hits();
    warn_of_low_health();

    if (!player_is_destroyed())
        return true;
    if (lives == 0) {
        begin_ending(false);
    } else if (player_is_gone()) {
        hud_flash_life(lives, lives - 1);
        lives--;
        player_respawn();
    }
    return false;
}

static void update_boss(void)
{
    if (boss_state() == BOSS_FIGHTS && !play())
        return;

    switch (boss_update()) {
    case BOSS_BEATEN:
        game_state = LEAVING;
        delay = BONUS_DELAY;
        hud_banner("LEVEL COMPLETE");
        break;
    case BOSS_ESCAPED:
        game_state = FAILED;
        hud_banner("LEVEL FAILED");
        prompt_open(PROMPT_ROW_LOW);
        break;
    default:
        break;
    }
}

static void update_bonus(void)
{
    static bool counted;

    player_idle();
    if (!bonus_update()) {
        counted = false;
    } else {
        if (!counted) {
            counted = true;
            prompt_open(PROMPT_ROW_LOW);
        }
        hud_text_rainbow();
    }
}

static void award_lives(void)
{
    while (score_get() >= next_life) {
        next_life += EXTRA_LIFE_SCORE;
        if (lives < LIVES_MAX) {
            hud_flash_life(lives, lives + 1);
            lives++;
            sfx_play(SFX_EXTRA_LIFE);
        }
    }
}

static void draw_status(void)
{
    hud_score(score_get());
    hud_multiplier(score_multiplier());
    if (game_state == TITLE || (game_state == ENDING && ending_shows_title())) {
        hud_health(game_state == TITLE ? PLAYER_HEALTH : 0);
        hud_health_color(false, false);
        hud_lives(0);
        hud_speed(0);
        hud_power(0);
    } else {
        hud_health(player_health());
        hud_health_color(player_is_flashing(), player_is_low());
        hud_lives(lives);
        hud_speed(player_speed_pickups());
        hud_power(player_power_pickups());
    }
    hud_animate();
}

void game_init(void)
{
    score_reset();
    next_life = EXTRA_LIFE_SCORE;
    begin_title();
}

void game_update(void)
{
    if (prompt_answered(input_held(ACTION_ANY)))
        go_on();

    if (game_state >= ARRIVING && game_state <= LEAVING && input_pressed(ACTION_PAUSE)) {
        paused = !paused;
        hud_paused(paused);
        music_pause(paused);
    }
    if (paused)
        return;

    starfield_update();
    switch (game_state) {
    case TITLE:
        player_idle();
        hud_text_rainbow();
        break;
    case ARRIVING:
        if (player_fly_to(PLAYER_START_X, PLAYER_START_Y))
            game_state = WAVES;
        break;
    case WAVES:
        if (play() && waves_done())
            begin_boss();
        break;
    case BOSS:
        update_boss();
        break;
    case LEAVING:
        if (!player_fly_to(BONUS_X, BONUS_Y))
            break;
        if (delay)
            delay--;
        else
            begin_bonus();
        break;
    case BONUS:
        update_bonus();
        break;
    case FAILED:
        player_idle();
        break;
    case ENDING:
        if (ending_update())
            begin_title();
        break;
    }
    award_lives();
    draw_status();
}
