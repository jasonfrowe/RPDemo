#include "bonus.h"
#include "enemy.h"
#include "hud.h"
#include "input.h"
#include "layout.h"
#include "motion.h"
#include "player.h"
#include "score.h"
#include "sfx.h"
#include "sprites.h"

#define BOSS_POINTS     10000
#define KILLS_PER_HEAL  3
#define HEAL_MAX        24
#define BOSS_HEAL       6

#define COUNT_FRAMES    6 // each kill
#define HOLD_FRAMES     36 // each row
#define PAY_FRAMES      3
#define HEAL_FRAMES     6
#define FAST_FORWARD    8 // times as fast, while fire is held

// The table, in tiles.
#define COL       10
#define ROW       5
#define COLS      26
#define ROWS      19
#define BOSS_ROW  TYPE_ROW(ENEMY_TYPES)
#define TOTAL_ROW (ROW + 18)
#define TYPE_ROW(type) (ROW + 2 + (type) * 2)

#define ICON_START_X (-20)
#define ICON_SPEED   4

static enum { ICON, COUNT, HOLD, PAY, HEAL, DONE } state;
static uint8_t bonus_level, type, timer, heal;
static int16_t icon_x;
static uint16_t kills, points;
static uint32_t total;

// "12x150=01800"
static void draw_type(void)
{
    uint8_t row = TYPE_ROW(type);
    hud_number(COL + 3, row, kills, 2);
    hud_text(COL + 5, row, "x");
    hud_number(COL + 6, row, points, 3);
    hud_text(COL + 9, row, "=");
    hud_number(COL + 10, row, (uint32_t)kills * points, 5);
}

static void draw_total(void)
{
    hud_number(COL + 10, TOTAL_ROW, total, 5);
}

static void begin_type(void)
{
    icon_x = ICON_START_X;
    kills = 0;
    points = score_for_enemy(type) * bonus_level;
    timer = 0;
    state = ICON;
}

void bonus_clear(void)
{
    for (uint8_t row = ROW; row < ROW + ROWS; row++)
        hud_clear(COL, row, COLS);
}

void bonus_begin(uint8_t level)
{
    uint16_t all_kills = 0;

    bonus_level = level;
    total = 0;
    bonus_clear();
    hud_text_yellow();
    hud_number(COL + 2, ROW, bonus_level, 2);
    hud_number(COL + 7, ROW, bonus_level, 2);
    kills = points = 0;
    for (type = 0; type < ENEMY_TYPES; type++) {
        draw_type();
        all_kills += score_kills(type);
    }
    hud_text(COL, BOSS_ROW, "BOSS");
    hud_number(COL + 10, BOSS_ROW, 0, 5);
    draw_total();

    all_kills /= KILLS_PER_HEAL;
    heal = (all_kills < HEAL_MAX ? all_kills : HEAL_MAX) + BOSS_HEAL;
    type = 0;
    begin_type();
}

// Counts the frames of a step. True when it's time for the next.
static bool every(uint8_t frames)
{
    if (++timer < frames)
        return false;
    timer = 0;
    return true;
}

static void step(void)
{
    switch (state) {
    case ICON:
        icon_x = approach(icon_x, COL * 8, ICON_SPEED);
        sprites_enemy(type, icon_x, TYPE_ROW(type) * 8, ENEMY_FIRST_IMAGE(type));
        if (icon_x == COL * 8) {
            draw_type();
            state = COUNT;
        }
        break;

    case COUNT:
        if (every(COUNT_FRAMES) && kills < score_kills(type)) {
            kills++;
            draw_type();
            sfx_play(SFX_TALLY);
        }
        if (kills == score_kills(type)) {
            total += (uint32_t)kills * points;
            draw_total();
            timer = 0;
            state = HOLD;
        }
        break;

    case HOLD:
        if (!every(HOLD_FRAMES + 1))
            break;
        type++;
        if (type < ENEMY_TYPES) {
            begin_type();
        } else if (type == ENEMY_TYPES) {
            hud_number(COL + 10, BOSS_ROW, BOSS_POINTS, 5);
            total += BOSS_POINTS;
            draw_total();
        } else {
            state = PAY;
        }
        break;

    case PAY:
        if (total == 0) {
            timer = 0;
            state = HEAL;
        } else if (every(PAY_FRAMES)) {
            uint8_t pay = total < 100 ? total : 100;
            total -= pay;
            score_add(pay);
            draw_total();
            sfx_play(SFX_TALLY);
        }
        break;

    case HEAL:
        if (heal == 0 || player_health() == PLAYER_HEALTH) {
            state = DONE;
        } else if (every(HEAL_FRAMES)) {
            heal--;
            player_heal(1);
            sfx_play(SFX_TALLY);
        }
        break;

    case DONE:
        break;
    }
}

bool bonus_update(void)
{
    uint8_t steps = input_held(ACTION_FIRE) ? FAST_FORWARD : 1;
    while (steps--)
        step();
    return state == DONE;
}
