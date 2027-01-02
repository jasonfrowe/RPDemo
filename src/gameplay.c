#include <rp6502.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

#include "constants.h"
#include "enemy.h"
#include "game_state.h"
#include "input.h"
#include "level_bonus.h"
#include "music.h"
#include "sfx.h"
#include "player_controller.h"
#include "projectile.h"
#include "score.h"
#include "sprite_mode5.h"
#include "tile_mode2.h"
#include "gameplay_internal.h"
#include "gameplay_boss.h"

#define PLAYER_SCRIPT_STEP_PX 1
#define PLAYER_BONUS_TARGET_X 240
#define PLAYER_BONUS_TARGET_Y 120
#define PLAYER_START_X ((SCREEN_WIDTH - PLAYER_SPRITE_SIZE_PX) / 2)
#define PLAYER_START_Y (((SCREEN_HEIGHT - PLAYER_SPRITE_SIZE_PX) * 2) / 3)
#define BONUS_ENTRY_HOLD_FRAMES 60
#define PLAYER_START_EXTRA_LIVES 2
#define PLAYER_MAX_EXTRA_LIVES 3
#define EXTRA_LIFE_SCORE_STEP 100000u

static gameplay_runtime_t runtime_state = {
    .game_over_timer = 0,
    .hud_health_last = 0xFF,
    .hud_speed_pickups_last = 0xFF,
    .hud_power_pickups_last = 0xFF,
    .extra_lives = PLAYER_START_EXTRA_LIVES,
    .game_over_is_victory = false,
    .game_over_letters_started = false,
    .game_over_scroll_started = false,
    .game_over_scroll_delay_timer = 0,
    .current_level = 1,
    .level_banner_visible = false,
    .bonus_entry_pending = false,
    .bonus_entry_hold_timer = 0,
    .player_script = PLAYER_SCRIPT_NONE,
};

static uint32_t next_extra_life_score = EXTRA_LIFE_SCORE_STEP;

// The title's menu and the pause's have two lines each
#define TITLE_MENU_Y PRESS_BUTTON_TITLE_Y
#define PAUSE_MENU_Y 16
static uint8_t menu_line;
// QUIT is there only if a launcher started us: without one, exit() stops a MiSTer, a Pocket, RetroArch or a web page for good
static bool launched(void)
{
    return ria_attr_get(RIA_ATTR_LAUNCHER) > 0;
}
static uint8_t menu_drawn = MENU_NONE; // The line shown as chosen

static void draw_menu(uint8_t line)
{
    if (line == menu_drawn) {
        return;
    }
    menu_drawn = line;
    if (game_state_get() == GAME_STATE_TITLE) {
        tile_mode2_set_menu(TITLE_MENU_Y, "START", launched() ? "QUIT" : "", line);
    } else {
        tile_mode2_set_menu(PAUSE_MENU_Y, "RESUME", "TITLE SCREEN", line);
    }
}

// The state is about to change
static void close_menu(void)
{
    draw_menu(MENU_NONE);
    menu_line = 0;
}

static const char *track_for_level(uint8_t level)
{
    switch (level) {
        case 1:
            return "ROM:Level_01.vgm";
        case 2:
            return "ROM:Level_02.vgm";
        case 3:
            return "ROM:Level_03.vgm";
        case 4:
            return "ROM:Level_04.vgm";
        case 5:
            return "ROM:Level_05.vgm";
        case 6:
            return "ROM:Level_06.vgm";
        case 7:
        default:
            // Level_07 also covers level 8+ -- there's no higher-level
            // track, so the last one just keeps playing.
            return "ROM:Level_07.vgm";
    }
}

static void gameplay_update_extra_life_awards(gameplay_runtime_t *state)
{
    uint32_t score = score_get();

    while (score >= next_extra_life_score) {
        if (state->extra_lives < PLAYER_MAX_EXTRA_LIVES) {
            uint8_t old_lives = state->extra_lives;
            state->extra_lives++;
            tile_mode2_set_lives(state->extra_lives);
            tile_mode2_flash_life_change(old_lives, state->extra_lives);
            sfx_play_player(SFX_XTRALIFE_ADDR, SFX_PRIORITY_TOP);
        }

        next_extra_life_score += EXTRA_LIFE_SCORE_STEP;
    }
}

void gameplay_clear_bonus_entry_state(gameplay_runtime_t *state)
{
    state->player_script = PLAYER_SCRIPT_NONE;
    state->bonus_entry_pending = false;
    state->bonus_entry_hold_timer = 0;
}

void gameplay_update_player_script(gameplay_runtime_t *state)
{
    int16_t x;
    int16_t y;
    int16_t target_x;
    int16_t target_y;

    if (state->player_script == PLAYER_SCRIPT_NONE) {
        return;
    }

    sprite_mode5_set_frame(0);
    sprite_mode5_update_engine(false);

    player_controller_get_position(&x, &y);

    if (state->player_script == PLAYER_SCRIPT_TO_BONUS) {
        target_x = PLAYER_BONUS_TARGET_X;
        target_y = PLAYER_BONUS_TARGET_Y;
    } else {
        target_x = PLAYER_START_X;
        target_y = PLAYER_START_Y;
    }

    if (x < target_x) {
        x = (int16_t)(x + PLAYER_SCRIPT_STEP_PX);
        if (x > target_x) {
            x = target_x;
        }
    } else if (x > target_x) {
        x = (int16_t)(x - PLAYER_SCRIPT_STEP_PX);
        if (x < target_x) {
            x = target_x;
        }
    }

    if (y < target_y) {
        y = (int16_t)(y + PLAYER_SCRIPT_STEP_PX);
        if (y > target_y) {
            y = target_y;
        }
    } else if (y > target_y) {
        y = (int16_t)(y - PLAYER_SCRIPT_STEP_PX);
        if (y < target_y) {
            y = target_y;
        }
    }

    player_controller_set_position(x, y);

    if (x == target_x && y == target_y) {
        if (state->player_script == PLAYER_SCRIPT_TO_BONUS) {
            state->player_script = PLAYER_SCRIPT_NONE;
            state->bonus_entry_pending = true;
            state->bonus_entry_hold_timer = BONUS_ENTRY_HOLD_FRAMES;
        } else {
            state->player_script = PLAYER_SCRIPT_NONE;
        }
    }
}

void gameplay_reset_to_title_scene(gameplay_runtime_t *state)
{
    gameplay_boss_reset();
    enemy_stop_game_over_animation();
    enemy_hide_bonus_icons();
    projectile_init();
    enemy_init();
    player_controller_reset_for_new_run();
    tile_mode2_start_warp_transition();
    tile_mode2_restore_hud();
    tile_mode2_set_score(score_get());
    tile_mode2_set_multiplier(score_get_multiplier());
    tile_mode2_set_paused_banner(false);
    tile_mode2_set_level_banner(state->current_level, false);
    state->level_banner_visible = false;
    tile_mode2_set_level_complete_banner(false);
    tile_mode2_hide_press_button_prompt();
    tile_mode2_set_health(PLAYER_MAX_HEALTH);
    tile_mode2_set_lives(0);
    tile_mode2_set_speed_pickups(0);
    tile_mode2_set_power_pickups(0);
    state->hud_health_last = PLAYER_MAX_HEALTH;
    state->hud_speed_pickups_last = 0;
    state->hud_power_pickups_last = 0;
    tile_mode2_update_health_fx(false, false);
    sprite_mode5_show_player();
    music_set_track("ROM:Title.vgm");
    state->game_over_timer = 0;
    state->game_over_is_victory = false;
    state->game_over_letters_started = false;
    state->game_over_scroll_started = false;
    state->game_over_scroll_delay_timer = 0;
    level_bonus_reset();
    gameplay_clear_bonus_entry_state(state);
    projectile_reset_pickup_sequence();
}

static void start_new_run(void)
{
    gameplay_runtime_t *state = &runtime_state;

    state->current_level = 1;
    state->extra_lives = PLAYER_START_EXTRA_LIVES;
    next_extra_life_score = EXTRA_LIFE_SCORE_STEP;
    gameplay_boss_reset();
    enemy_stop_game_over_animation();
    enemy_hide_bonus_icons();
    projectile_init();
    enemy_start_level(state->current_level);
    score_init();
    score_reset_level_kills();
    player_controller_reset_for_new_run();
    tile_mode2_set_score(0);
    tile_mode2_set_multiplier(score_get_multiplier());
    tile_mode2_set_paused_banner(false);
    tile_mode2_set_level_complete_banner(false);
    tile_mode2_hide_press_button_prompt();
    tile_mode2_set_health(PLAYER_MAX_HEALTH);
    tile_mode2_set_lives(state->extra_lives);
    tile_mode2_set_speed_pickups(player_controller_get_speed_pickup_count());
    tile_mode2_set_power_pickups(player_controller_get_power_pickup_count());
    state->hud_health_last = PLAYER_MAX_HEALTH;
    state->hud_speed_pickups_last = player_controller_get_speed_pickup_count();
    state->hud_power_pickups_last = player_controller_get_power_pickup_count();
    tile_mode2_update_health_fx(false, false);
    sprite_mode5_show_player();
    tile_mode2_clear_level_bonus();
    tile_mode2_start_gameplay_transition();
    tile_mode2_set_level_banner(state->current_level, true);
    state->level_banner_visible = true;
    music_set_track(track_for_level(state->current_level));
    state->game_over_is_victory = false;
    state->game_over_letters_started = false;
    state->game_over_scroll_started = false;
    state->game_over_scroll_delay_timer = 0;
    level_bonus_reset();
    gameplay_clear_bonus_entry_state(state);
    projectile_reset_pickup_sequence();
}

static void start_next_level(void)
{
    gameplay_runtime_t *state = &runtime_state;

    if (state->current_level < 255) {
        state->current_level++;
    }

    gameplay_boss_reset();
    enemy_hide_bonus_icons();
    projectile_init();
    enemy_start_level(state->current_level);
    score_reset_level_kills();
    tile_mode2_set_score(score_get());
    tile_mode2_set_multiplier(score_get_multiplier());
    tile_mode2_set_paused_banner(false);
    tile_mode2_set_level_complete_banner(false);
    tile_mode2_hide_press_button_prompt();
    tile_mode2_set_health(player_controller_get_health());
    tile_mode2_set_lives(state->extra_lives);
    tile_mode2_set_speed_pickups(player_controller_get_speed_pickup_count());
    tile_mode2_set_power_pickups(player_controller_get_power_pickup_count());
    state->hud_health_last = player_controller_get_health();
    state->hud_speed_pickups_last = player_controller_get_speed_pickup_count();
    state->hud_power_pickups_last = player_controller_get_power_pickup_count();
    tile_mode2_update_health_fx(false, player_controller_is_low_health());
    sprite_mode5_show_player();
    tile_mode2_clear_level_bonus();
    tile_mode2_start_gameplay_transition();
    tile_mode2_set_level_banner(state->current_level, true);
    state->level_banner_visible = true;
    music_set_track(track_for_level(state->current_level));
    state->game_over_is_victory = false;
    level_bonus_reset();
    gameplay_clear_bonus_entry_state(state);
    state->player_script = PLAYER_SCRIPT_FROM_BONUS;
}

static void restart_current_level(void)
{
    gameplay_runtime_t *state = &runtime_state;

    gameplay_boss_reset();
    enemy_hide_bonus_icons();
    enemy_stop_game_over_animation();
    projectile_init();
    enemy_start_level(state->current_level);
    score_reset_level_kills();
    tile_mode2_set_score(score_get());
    tile_mode2_set_multiplier(score_get_multiplier());
    tile_mode2_set_paused_banner(false);
    tile_mode2_set_level_complete_banner(false);
    tile_mode2_set_level_failed_banner(false);
    tile_mode2_hide_press_button_prompt();
    tile_mode2_set_health(player_controller_get_health());
    tile_mode2_set_lives(state->extra_lives);
    tile_mode2_set_speed_pickups(player_controller_get_speed_pickup_count());
    tile_mode2_set_power_pickups(player_controller_get_power_pickup_count());
    state->hud_health_last = player_controller_get_health();
    state->hud_speed_pickups_last = player_controller_get_speed_pickup_count();
    state->hud_power_pickups_last = player_controller_get_power_pickup_count();
    tile_mode2_update_health_fx(false, player_controller_is_low_health());
    sprite_mode5_show_player();
    tile_mode2_clear_level_bonus();
    tile_mode2_start_gameplay_transition();
    tile_mode2_set_level_banner(state->current_level, true);
    state->level_banner_visible = true;
    music_set_track(track_for_level(state->current_level));
    state->game_over_is_victory = false;
    level_bonus_reset();
    gameplay_clear_bonus_entry_state(state);
}

static void start_victory_ending(void)
{
    gameplay_runtime_t *state = &runtime_state;

    if (game_state_enter_game_over() != GAME_TRANSITION_ENTER_GAME_OVER) {
        return;
    }

    score_commit_hiscore();
    gameplay_boss_reset();
    projectile_init();
    enemy_init();
    enemy_hide_bonus_icons();
    tile_mode2_set_level_complete_banner(false);
    tile_mode2_hide_press_button_prompt();
    state->level_banner_visible = false;
    state->game_over_timer = GAME_OVER_TIMEOUT_FRAMES;
    state->game_over_is_victory = true;
    state->game_over_letters_started = false;
    state->game_over_scroll_started = false;
    state->game_over_scroll_delay_timer = 0;
    level_bonus_reset();
    gameplay_clear_bonus_entry_state(state);
}

static void handle_start_transition(game_transition_t transition)
{
    if (transition == GAME_TRANSITION_START_GAME) {
        start_new_run();
    } else if (transition == GAME_TRANSITION_PAUSE_GAME) {
        tile_mode2_set_paused_banner(true);
        menu_line = 0;
        draw_menu(0);
    } else if (transition == GAME_TRANSITION_UNPAUSE_GAME) {
        tile_mode2_set_paused_banner(false);
    } else if (transition == GAME_TRANSITION_START_NEXT_LEVEL) {
        // Only once the tally is done: level_bonus.c holds START until then.
        if (runtime_state.current_level >= 7) {
            start_victory_ending();
        } else {
            start_next_level();
        }
    } else if (transition == GAME_TRANSITION_RETRY_LEVEL) {
        restart_current_level();
    } else if (transition == GAME_TRANSITION_RETURN_TO_TITLE) {
        game_state_init();
        gameplay_reset_to_title_scene(&runtime_state);
    }
}

void gameplay_init(void)
{
    game_state_init();
    next_extra_life_score = EXTRA_LIFE_SCORE_STEP;
    tile_mode2_set_health(player_controller_get_health());
    tile_mode2_set_lives(0);
    tile_mode2_set_speed_pickups(0);
    tile_mode2_set_power_pickups(0);
    runtime_state.hud_health_last = player_controller_get_health();
    runtime_state.hud_speed_pickups_last = 0;
    runtime_state.hud_power_pickups_last = 0;
}

// PRESS BUTTON shows exactly while a press will be acted on.
static void gameplay_update_press_button_prompt(void)
{
    game_state_t state = game_state_get();

    if (state == GAME_STATE_TITLE) {
        draw_menu(game_state_start_ready() ? menu_line : MENU_NONE);
    } else if (!game_state_start_ready()) {
        tile_mode2_hide_press_button_prompt();
    } else if (state == GAME_STATE_LEVEL_BONUS || state == GAME_STATE_LEVEL_FAILED) {
        tile_mode2_show_press_button_prompt(PRESS_BUTTON_BONUS_Y);
    } else {
        tile_mode2_show_press_button_prompt(PRESS_BUTTON_TITLE_Y);
    }
}

// What the buttons mean in the two menus. Returns true if the game was left.
static bool gameplay_update_menu(bool *start_pressed, bool *pause_pressed)
{
    bool title = game_state_get() == GAME_STATE_TITLE;
    bool chosen = is_action_new(ACTION_OK);

    if ((is_action_new(ACTION_MOVE_UP) || is_action_new(ACTION_MOVE_DOWN)) && (!title || launched())) {
        menu_line ^= 1;
    }

    if (title) {
        if (is_action_new(ACTION_BACK) && launched()) {
            menu_line = 1; // It only points there: nobody leaves by accident
        }
        if (chosen && menu_line == 1) {
            music_stop();
            sfx_init();
            exit(0);
        }
        *start_pressed = is_action_pressed(ACTION_GO) || (menu_line == 0 && is_action_pressed(ACTION_OK));
        return false;
    }

    draw_menu(menu_line);
    if (chosen && menu_line == 1) {
        close_menu();
        score_commit_hiscore();
        game_state_init();
        gameplay_reset_to_title_scene(&runtime_state);
        return true;
    }
    *pause_pressed = is_action_pressed(ACTION_GO) || is_action_pressed(ACTION_BACK) || chosen;
    return false;
}

void gameplay_frame(void)
{
    bool start_pressed = is_action_pressed(ACTION_START);
    bool pause_pressed = is_action_pressed(ACTION_PAUSE);
    game_transition_t transition;
    game_state_t state = game_state_get();

    if ((state == GAME_STATE_TITLE && game_state_start_ready()) || state == GAME_STATE_PAUSED) {
        if (gameplay_update_menu(&start_pressed, &pause_pressed)) {
            start_pressed = pause_pressed = false;
        }
    }

    transition = game_state_handle_buttons(start_pressed, pause_pressed);
    if (transition == GAME_TRANSITION_START_GAME || transition == GAME_TRANSITION_UNPAUSE_GAME) {
        // Both menus: the rows are cleared by the one that drew them
        tile_mode2_set_menu(transition == GAME_TRANSITION_START_GAME ? TITLE_MENU_Y : PAUSE_MENU_Y, "", "", MENU_NONE);
        menu_drawn = MENU_NONE;
        menu_line = 0;
    }

    handle_start_transition(transition);

    state = game_state_get();

    music_update();
    sfx_set_low_energy_muted(state == GAME_STATE_LEVEL_BONUS);
    sfx_update();

    if (state == GAME_STATE_TITLE) {
        sprite_mode5_update_engine(false);
        tile_mode2_update_title_palette();
        tile_mode2_set_hiscore(score_get_hiscore());
    }

    if (state != GAME_STATE_PAUSED) {
        tile_mode2_update_scroll();
    }

    if (state == GAME_STATE_PLAYING) {
        gameplay_update_playing_state(&runtime_state);
    } else if (state == GAME_STATE_BOSS) {
        gameplay_boss_update(&runtime_state);
    } else if (state == GAME_STATE_LEVEL_BONUS) {
        gameplay_update_bonus_state(&runtime_state);
    } else if (state == GAME_STATE_LEVEL_FAILED) {
        sprite_mode5_set_frame(0);
        sprite_mode5_update_engine(false);
    } else if (state == GAME_STATE_GAME_OVER) {
        gameplay_update_game_over_state(&runtime_state);
    }

    gameplay_update_extra_life_awards(&runtime_state);
    tile_mode2_update_lives_fx();
    gameplay_update_press_button_prompt();
}
