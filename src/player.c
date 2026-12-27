#include "input.h"
#include "player.h"
#include "projectile.h"
#include "sfx.h"
#include "sprites.h"

// Frames of images/Player.aseprite.
#define IMAGE_AHEAD     0
#define IMAGE_RIGHT     1
#define IMAGE_LEFT      2
#define IMAGE_EXPLOSION 3 // to 5

// Each speed level is a quarter of a pixel per frame.
#define SPEED_LEVEL (FIX(1) / 4)
#define SPEED_START 5
#define SPEED_MAX   9

// Frames from one shot to the next.
#define FIRE_START 20
#define FIRE_MIN   16

#define PICKUPS_LOST 2 // of each kind, with the ship

#define LOW_HEALTH          12
#define HURT_SAFE_FRAMES    108 // after a hit nothing else hurts
#define HURT_FLASH_FRAMES   96
#define LOW_FLASH_FRAMES    15
#define EXPLOSION_FRAMES    10 // each image
#define GONE_FRAMES         12 // the last one, a little longer
#define RESPAWN_SAFE_FRAMES 180
#define RESPAWN_BLINK       6
#define RESPAWN_SPEED       2

// The hitbox is smaller than the ship: a near miss should be one.
#define HITBOX_SIZE   13
#define HITBOX_OFFSET ((PLAYER_SIZE - HITBOX_SIZE) / 2)

#define MAX_X (SCREEN_WIDTH - PLAYER_SIZE)
#define MIN_Y HUD_HEIGHT
#define MAX_Y (SCREEN_HEIGHT - PLAYER_SIZE)

static enum { FLYING, RISING, EXPLODING, GONE } state;
static fix_t x, y;
static uint8_t speed, fire_delay;
static uint8_t health;
static uint8_t fire_timer, hurt_timer, flash_timer, low_tick;
static uint8_t image, image_tick;
static uint8_t safe_timer; // after a respawn

static void place(int16_t px, int16_t py)
{
    sprites_player(clamp(px, 0, MAX_X), clamp(py, MIN_Y, MAX_Y));
}

static void set_image(uint8_t frame)
{
    image = frame;
    image_tick = 0;
    sprites_player_image(frame);
}

static bool is_blinked_off(void)
{
    return safe_timer && ((RESPAWN_SAFE_FRAMES - safe_timer) / RESPAWN_BLINK & 1);
}

static void new_ship(int16_t start_y)
{
    x = FIX(PLAYER_START_X);
    y = FIX(start_y);
    health = PLAYER_HEALTH;
    fire_timer = 0;
    player_calm();
    set_image(IMAGE_AHEAD);
    player_show();
}

void player_reset(void)
{
    state = FLYING;
    speed = SPEED_START;
    fire_delay = FIRE_START;
    safe_timer = 0;
    new_ship(PLAYER_START_Y);
}

// The next ship rises from the bottom of the screen, blinking.
void player_respawn(void)
{
    state = RISING;
    safe_timer = RESPAWN_SAFE_FRAMES;
    new_ship(MAX_Y);
}

void player_show(void)
{
    place(PX(x), PX(y));
}

void player_idle(void)
{
    sprites_player_image(IMAGE_AHEAD);
    sprites_player_engine(true);
}

bool player_fly_to(int16_t goal_x, int16_t goal_y)
{
    int16_t px = approach(PX(x), goal_x, 1);
    int16_t py = approach(PX(y), goal_y, 1);
    x = FIX(px);
    y = FIX(py);
    player_idle();
    player_show();
    return px == goal_x && py == goal_y;
}

int16_t player_x(void)
{
    return PX(x);
}

int16_t player_y(void)
{
    return PX(y);
}

box_t player_box(void)
{
    box_t box = {PX(x) + HITBOX_OFFSET, PX(y) + HITBOX_OFFSET, HITBOX_SIZE, HITBOX_SIZE};
    return box;
}

// ---- Health ----

bool player_is_safe(void)
{
    return state != FLYING || safe_timer || hurt_timer;
}

void player_hurt(uint8_t damage)
{
    hurt_timer = HURT_SAFE_FRAMES;
    flash_timer = HURT_FLASH_FRAMES;
    if (damage < health) {
        health -= damage;
        sfx_play(SFX_PLAYER_HIT);
        return;
    }

    health = 0;
    speed = speed > SPEED_START + PICKUPS_LOST ? speed - PICKUPS_LOST : SPEED_START;
    fire_delay = fire_delay < FIRE_START - PICKUPS_LOST ? fire_delay + PICKUPS_LOST : FIRE_START;
    state = EXPLODING;
    sprites_player_flash(false);
    set_image(IMAGE_EXPLOSION);
    sfx_play(SFX_PLAYER_DIE);
}

void player_heal(uint8_t amount)
{
    if (health == 0)
        return;
    health += amount;
    if (health > PLAYER_HEALTH)
        health = PLAYER_HEALTH;
}

void player_calm(void)
{
    hurt_timer = 0;
    flash_timer = 0;
    sprites_player_flash(false);
}

uint8_t player_health(void)
{
    return health;
}

bool player_is_low(void)
{
    return health > 0 && health <= LOW_HEALTH;
}

bool player_is_flashing(void)
{
    return flash_timer > 0;
}

bool player_is_destroyed(void)
{
    return state >= EXPLODING;
}

bool player_is_gone(void)
{
    return state == GONE;
}

// ---- Pickups ----

void player_speed_up(void)
{
    if (speed < SPEED_MAX)
        speed++;
}

void player_power_up(void)
{
    if (fire_delay > FIRE_MIN)
        fire_delay--;
}

uint8_t player_speed_pickups(void)
{
    return speed - SPEED_START;
}

uint8_t player_power_pickups(void)
{
    return FIRE_START - fire_delay;
}

// ---- One frame ----

static void explode(void)
{
    if (state == GONE)
        return;
    image_tick++;
    if (image < PLAYER_FRAMES - 1) {
        if (image_tick == EXPLOSION_FRAMES)
            set_image(image + 1);
    } else if (image_tick == GONE_FRAMES) {
        state = GONE;
    }
}

static void rise(void)
{
    int16_t py = approach(PX(y), PLAYER_START_Y, RESPAWN_SPEED);
    y = FIX(py);
    player_idle();
    if (py == PLAYER_START_Y)
        state = FLYING;
}

static void fly(void)
{
    fix_t step = speed * SPEED_LEVEL;

    if (fire_timer)
        fire_timer--;
    if (fire_timer == 0 && input_held(ACTION_FIRE)) {
        projectile_fire_player(PX(x) + (PLAYER_SIZE - PROJECTILE_SIZE) / 2, PX(y));
        fire_timer = fire_delay;
    }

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

    sprites_player_image(left == right ? IMAGE_AHEAD : left ? IMAGE_LEFT : IMAGE_RIGHT);
    sprites_player_engine(!input_held(ACTION_DOWN));
}

void player_update(void)
{
    // A hit shakes the ship: left, right, up, down.
    static const int8_t shake_x[] = {-1, 1, 0, 0};
    static const int8_t shake_y[] = {0, 0, -1, 1};
    int8_t dx = 0, dy = 0;

    if (hurt_timer)
        hurt_timer--;
    if (flash_timer) {
        flash_timer--;
        uint8_t i = (uint8_t)(HURT_FLASH_FRAMES - flash_timer) & 3;
        dx = shake_x[i];
        dy = shake_y[i];
        sprites_player_flash(i < 2);
        low_tick = 0;
    } else if (player_is_low()) {
        if (++low_tick == LOW_FLASH_FRAMES * 2)
            low_tick = 0;
        sprites_player_flash(low_tick < LOW_FLASH_FRAMES);
    } else {
        low_tick = 0;
        sprites_player_flash(false);
    }

    if (safe_timer)
        safe_timer--;

    switch (state) {
    case FLYING:
        fly();
        break;
    case RISING:
        rise();
        break;
    default:
        explode();
        return;
    }

    if (is_blinked_off())
        sprites_player(OFFSCREEN, OFFSCREEN);
    else
        place(PX(x) + dx, PX(y) + dy);
}
