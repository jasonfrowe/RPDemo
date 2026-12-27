#include "enemy.h"
#include "layout.h"
#include "player.h"
#include "projectile.h"
#include "rng.h"
#include "score.h"
#include "sfx.h"
#include "sprites.h"

#define SLOW   FIX(1)
#define MEDIUM FIX(2)
#define FAST   FIX(3)
#define DIVE   FIX(4)

#define ALIVE_IMAGES     3
#define ALIVE_FRAMES     8  // each image
#define EXPLOSION_FRAMES 10

#define GROUP_SIZE 5 // enemies of a type come in fives

#define MIN_X 24 // for one that appears at random
#define MAX_X (SCREEN_WIDTH - ENEMY_SIZE - 24)

typedef struct
{
    uint8_t type;            // an enemy_type_t
    uint8_t wave;
    uint8_t index;           // in its wave
    uint8_t image, tick;     // from ALIVE_IMAGES on it's exploding
    uint8_t phase;           // what it's doing, in the order of its type
    uint8_t step;            // a counter: waypoints, or shots
    uint8_t col_px, row_px;  // an invader's place in the formation
    uint8_t fire_timer;
    uint16_t timer;
    fix_t x, y, vx, vy;
    int16_t goal_x, goal_y;
} enemy_t;

static enemy_t enemies[MAX_ENEMIES];
static uint16_t rng;

// The newest wave.
static uint8_t newest_wave;
static bool mirrored;
static int16_t snake_x;
static uint8_t snake_shots;

// The player, as the enemies see it.
static int16_t seen_x, seen_y, seen_vx, seen_vy;
static bool seen;

uint16_t enemy_random(void)
{
    return rng_next(&rng);
}

static void show(uint8_t slot)
{
    const enemy_t *e = &enemies[slot];
    sprites_enemy(slot, PX(e->x), PX(e->y), ENEMY_FIRST_IMAGE(e->type) + e->image);
}

static void discard(uint8_t slot)
{
    enemies[slot].type = NO_ENEMY;
    sprites_enemy(slot, OFFSCREEN, OFFSCREEN, 0);
}

static void blow_up(enemy_t *e)
{
    e->image = ALIVE_IMAGES;
    e->tick = 0;
}

static bool is_alive(const enemy_t *e)
{
    return e->type != NO_ENEMY && e->image < ALIVE_IMAGES;
}

static box_t box_of(const enemy_t *e)
{
    box_t box = {PX(e->x), PX(e->y), ENEMY_SIZE, ENEMY_SIZE};
    return box;
}

static uint8_t count(enemy_type_t type)
{
    uint8_t n = 0;
    for (const enemy_t *e = enemies; e < enemies + MAX_ENEMIES; e++)
        n += e->type == type;
    return n;
}

// ---- Aiming ----

#define LEAD_SPEED_MAX  6
#define LEAD_FRAMES_MIN 3
#define LEAD_FRAMES_MAX 10

// Watch where the player is going, smoothed over a few frames.
static void watch_player(void)
{
    int16_t x = player_x() + PLAYER_SIZE / 2;
    int16_t y = player_y() + PLAYER_SIZE / 2;
    if (seen) {
        seen_vx = (seen_vx * 3 + (x - seen_x)) / 4;
        seen_vy = (seen_vy * 3 + (y - seen_y)) / 4;
    } else {
        seen_vx = seen_vy = 0;
        seen = true;
    }
    seen_x = x;
    seen_y = y;
}

static int16_t distance(int16_t a, int16_t b)
{
    return a > b ? a - b : b - a;
}

// Fire at where the player is about to be, plus y_offset. False if there are
// too many shots already.
static bool fire(const enemy_t *e, fix_t speed, int16_t y_offset)
{
    int16_t x = PX(e->x) + (ENEMY_SIZE - PROJECTILE_SIZE) / 2;
    int16_t y = PX(e->y) + (ENEMY_SIZE - PROJECTILE_SIZE) / 2;
    int16_t far_x = distance(seen_x, x), far_y = distance(seen_y, y);

    // Half the time that the shot needs to get there.
    int16_t frames = clamp((far_x > far_y ? far_x : far_y) / PX(speed) / 2, LEAD_FRAMES_MIN, LEAD_FRAMES_MAX);
    int16_t goal_x = seen_x + clamp(seen_vx, -LEAD_SPEED_MAX, LEAD_SPEED_MAX) * frames;
    int16_t goal_y = seen_y + clamp(seen_vy, -LEAD_SPEED_MAX, LEAD_SPEED_MAX) * frames;
    goal_x = clamp(goal_x, 0, SCREEN_WIDTH - 1);
    goal_y = clamp(goal_y, HUD_HEIGHT, SCREEN_HEIGHT - 1) + y_offset;

    fix_t vx, vy;
    aim(goal_x - x, goal_y - y, speed, &vx, &vy);
    return projectile_fire(x, y, vx, vy, IMAGE_ENEMY_SHOT);
}

// Counts the timer down, and says when it's time to fire.
static bool ready_to_fire(enemy_t *e)
{
    if (e->fire_timer)
        e->fire_timer--;
    return e->fire_timer == 0;
}

// ---- Snake ----

enum { WINDING, FALLING };

#define SNAKE_WIDTH 56 // to each side

static void snake_start(enemy_t *e)
{
    e->x = FIX(snake_x);
    e->y = FIX(-ENEMY_SIZE);
}

// A triangle wave: x swings from side to side as y grows.
static int16_t snake_x_at(int16_t y)
{
    int16_t middle = clamp(snake_x, 16 + SNAKE_WIDTH, SCREEN_WIDTH - ENEMY_SIZE - 16 - SNAKE_WIDTH);
    int16_t t = (y + ENEMY_SIZE) * 2 % (SNAKE_WIDTH * 4);
    if (t >= SNAKE_WIDTH * 3)
        t -= SNAKE_WIDTH * 4;
    else if (t >= SNAKE_WIDTH)
        t = SNAKE_WIDTH * 2 - t;
    return middle + t;
}

static void snake_update(enemy_t *e)
{
    if (e->phase == FALLING) {
        e->y += DIVE;
        return;
    }

    e->y += MEDIUM;
    int16_t y = PX(e->y);
    int16_t x = snake_x_at(y);
    e->x = FIX(x);

    // The whole snake has only a shot or two.
    if (snake_shots > 0 && y >= HUD_HEIGHT + 20 && y < SCREEN_HEIGHT - 48 &&
        (enemy_random() & 0x3F) == 0 && fire(e, MEDIUM, 0))
        snake_shots--;

    if (y >= HUD_HEIGHT + 24 && distance(x + ENEMY_SIZE / 2, seen_x) <= 8)
        e->phase = FALLING;
}

// ---- Ambusher ----

enum { RISING, SHOOTING, ESCAPING };

#define AMBUSHER_SHOTS 6

static void ambusher_start(enemy_t *e)
{
    static const uint8_t start_x[GROUP_SIZE] = {56, 248, 152, 96, 208};
    static const uint8_t stop_y[GROUP_SIZE] = {96, 96, 120, 144, 144};
    uint8_t place = e->index % GROUP_SIZE;
    uint8_t rank = e->index / GROUP_SIZE;

    e->x = FIX(start_x[place] + rank * 8 - 4);
    e->y = FIX(SCREEN_HEIGHT + ENEMY_SIZE);
    e->goal_y = stop_y[place] + rank * 12;
    e->fire_timer = 4 + place * 2 + rank;
    e->timer = 84;
}

static void ambusher_update(enemy_t *e)
{
    static const int8_t y_offsets[AMBUSHER_SHOTS] = {0, -8, 0, 8, 0, -4};

    switch (e->phase) {
    case RISING:
        e->y -= SLOW;
        if (PX(e->y) <= e->goal_y)
            e->phase = SHOOTING;
        break;
    case SHOOTING:
        if (ready_to_fire(e) && e->step < AMBUSHER_SHOTS) {
            if (fire(e, MEDIUM, y_offsets[e->step]))
                e->step++;
            e->fire_timer = 10;
        }
        if (--e->timer == 0)
            e->phase = ESCAPING;
        break;
    case ESCAPING:
        e->y -= SLOW;
        break;
    }
}

// ---- Runner ----

#define RUNNER_POINTS 6

static void runner_goal(enemy_t *e)
{
    static const struct { int16_t x, y; } path[RUNNER_POINTS] = {
        {-ENEMY_SIZE, -ENEMY_SIZE},
        {8, HUD_HEIGHT},
        {SCREEN_WIDTH - ENEMY_SIZE - 8, HUD_HEIGHT},
        {SCREEN_WIDTH - ENEMY_SIZE - 8, SCREEN_HEIGHT - ENEMY_SIZE},
        {8, SCREEN_HEIGHT - ENEMY_SIZE},
        {-ENEMY_SIZE, -ENEMY_SIZE},
    };
    int16_t x = path[e->step].x;
    e->goal_x = e->phase ? SCREEN_WIDTH - ENEMY_SIZE - x : x;
    e->goal_y = path[e->step].y;
}

static void runner_start(enemy_t *e)
{
    e->phase = mirrored; // which way around
    runner_goal(e);
    e->x = FIX(e->goal_x);
    e->y = FIX(e->goal_y);
    e->step = 1;
    runner_goal(e);
    e->fire_timer = 20 + e->index * 8;
}

// False once it has left.
static bool runner_update(enemy_t *e)
{
    if (ready_to_fire(e) && PX(e->y) >= HUD_HEIGHT) {
        fire(e, SLOW, 0);
        e->fire_timer = 42;
    }
    if (move_toward(&e->x, &e->y, FIX(e->goal_x), FIX(e->goal_y), MEDIUM)) {
        if (++e->step == RUNNER_POINTS)
            return false;
        runner_goal(e);
    }
    return true;
}

// ---- Sprayer ----

enum { ARRIVING, SPRAYING, SINKING };

static void sprayer_start(enemy_t *e)
{
    static const int16_t places_x[2][GROUP_SIZE] = {{44, 104, 152, 208, 264}, {60, 116, 168, 220, 276}};
    static const uint8_t places_y[2][GROUP_SIZE] = {{64, 84, 72, 88, 68}, {88, 70, 92, 74, 86}};
    uint8_t place = e->index % GROUP_SIZE;
    uint8_t rank = e->index / GROUP_SIZE;
    uint8_t groups = count(SPRAYER) / GROUP_SIZE; // of earlier waves, still here

    e->x = FIX(rng_range(&rng, MIN_X, MAX_X));
    e->y = FIX(-ENEMY_SIZE);
    e->goal_x = places_x[mirrored][place] + rank * 8;
    if (groups & 1)
        e->goal_x += mirrored ? -10 : 10;
    e->goal_y = places_y[mirrored][place] + rank * 12 + groups * 18;
    e->timer = 480;
    e->fire_timer = 6 + e->index * 2;
    e->step = e->index * 2;
}

static void sprayer_update(enemy_t *e)
{
    static const int8_t fan[] = {-72, -48, -24, 0, 24, 48, 72};

    switch (e->phase) {
    case ARRIVING:
        if (move_toward(&e->x, &e->y, FIX(e->goal_x), FIX(e->goal_y), MEDIUM))
            e->phase = SPRAYING;
        break;
    case SPRAYING:
        if (ready_to_fire(e)) {
            uint8_t i = e->step % sizeof(fan);
            e->fire_timer = fire(e, SLOW, fan[i]) ? 8 : 2;
            e->step = i + 1;
        }
        if (--e->timer == 0)
            e->phase = SINKING;
        break;
    case SINKING:
        e->y += SLOW;
        break;
    }
}

// ---- Diver ----

enum { DESCENDING, DIVING };

static void diver_start(enemy_t *e)
{
    e->x = FIX(rng_range(&rng, MIN_X, MAX_X));
    e->y = FIX(-ENEMY_SIZE);
    e->vy = SLOW;
    e->timer = 36 + e->index * 12;
}

static void diver_update(enemy_t *e)
{
    e->x += e->vx;
    e->y += e->vy;
    if (e->phase == DESCENDING && --e->timer == 0) {
        aim(player_x() - PX(e->x), player_y() - PX(e->y), DIVE, &e->vx, &e->vy);
        e->phase = DIVING;
    }
}

// ---- Invader ----

enum { FORMING, FORMED };

#define FORMATION_COLS   5
#define FORMATION_COL_PX 28
#define FORMATION_ROW_PX 18
#define FORMATION_STEP   FIX(12) // down, at each side
#define FORMATION_MARGIN 8

// A formation marches as one: its invaders only know their place in it.
typedef struct
{
    uint8_t wave; // 0 if there is none
    uint8_t size, spawned;
    uint8_t width;
    bool marching;
    fix_t x, y, vx;
    fix_t down; // still to go
} formation_t;

#define FORMATIONS 16 // a power of two, and more than can be alive
static formation_t formations[FORMATIONS];

static formation_t *formation_of(uint8_t wave_number)
{
    return &formations[wave_number & (FORMATIONS - 1)];
}

static void new_formation(uint8_t size)
{
    formation_t *f = formation_of(newest_wave);
    uint8_t cols = size < FORMATION_COLS ? size : FORMATION_COLS;
    uint8_t groups = count(INVADER) / GROUP_SIZE;

    f->wave = newest_wave;
    f->size = size;
    f->spawned = 0;
    f->width = ENEMY_SIZE + (cols - 1) * FORMATION_COL_PX;
    f->marching = false;
    f->x = FIX((SCREEN_WIDTH - f->width) / 2);
    f->y = FIX(HUD_HEIGHT + 24 + groups * FORMATION_ROW_PX * 3);
    f->vx = mirrored ? -SLOW : SLOW;
    f->down = 0;
}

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

static void formations_update(void)
{
    for (formation_t *f = formations; f < formations + FORMATIONS; f++) {
        if (f->wave == 0)
            continue;
        bool any = false, formed = true;
        for (const enemy_t *e = enemies; e < enemies + MAX_ENEMIES; e++) {
            if (e->type == INVADER && e->wave == f->wave) {
                any = true;
                if (e->phase != FORMED)
                    formed = false;
            }
        }
        if (!any && f->spawned == f->size) {
            f->wave = 0;
            continue;
        }
        if (formed)
            f->marching = true;
        if (f->marching)
            march(f);
    }
}

static void invader_start(enemy_t *e)
{
    formation_t *f = formation_of(newest_wave);
    uint8_t row = f->spawned / FORMATION_COLS;

    e->col_px = f->spawned % FORMATION_COLS * FORMATION_COL_PX;
    e->row_px = row * FORMATION_ROW_PX;
    f->spawned++;
    e->goal_x = PX(f->x) + e->col_px;
    e->goal_y = PX(f->y) + e->row_px;
    e->x = FIX(e->goal_x);
    e->y = FIX(-ENEMY_SIZE - row * 12);
    e->fire_timer = 30 + e->index * 10;
}

// False once it has left.
static bool invader_update(enemy_t *e)
{
    const formation_t *f = formation_of(e->wave);

    if (e->phase == FORMING) {
        if (move_toward(&e->x, &e->y, FIX(e->goal_x), FIX(e->goal_y), MEDIUM))
            e->phase = FORMED;
    } else if (f->marching) {
        e->x = f->x + FIX(e->col_px);
        e->y = f->y + FIX(e->row_px);
    }
    if (PX(e->y) >= SCREEN_HEIGHT)
        return false;

    if (ready_to_fire(e) && f->marching && PX(e->y) >= HUD_HEIGHT) {
        fire(e, MEDIUM, 0);
        e->fire_timer = 52 + e->index * 6;
    }
    return true;
}

// ---- Mine ----

#define MINE_DISTANCE 40

static void mine_start(enemy_t *e)
{
    e->x = FIX(rng_range(&rng, MIN_X, MAX_X));
    e->y = FIX(-ENEMY_SIZE);
}

// A ring of 16 shots, and a faster one of 8.
static void mine_explode(const enemy_t *e)
{
    // Directions, in eighths of the speed.
    static const int8_t ring[16][2] = {
        {8, 0}, {7, 3}, {6, 6}, {3, 7}, {0, 8}, {-3, 7}, {-6, 6}, {-7, 3},
        {-8, 0}, {-7, -3}, {-6, -6}, {-3, -7}, {0, -8}, {3, -7}, {6, -6}, {7, -3},
    };
    int16_t x = PX(e->x) + (ENEMY_SIZE - PROJECTILE_SIZE) / 2;
    int16_t y = PX(e->y) + (ENEMY_SIZE - PROJECTILE_SIZE) / 2;

    for (uint8_t i = 0; i < 16; i++)
        if (!projectile_fire(x, y, ring[i][0] * (MEDIUM / 8), ring[i][1] * (MEDIUM / 8), IMAGE_ENEMY_SHOT))
            return;
    for (uint8_t i = 0; i < 16; i += 2)
        if (!projectile_fire(x, y, ring[i][0] * (FAST / 8), ring[i][1] * (FAST / 8), IMAGE_ENEMY_SHOT))
            return;
}

// False once it has blown up.
static bool mine_update(enemy_t *e)
{
    aim(seen_x - PX(e->x), seen_y - PX(e->y), FAST, &e->vx, &e->vy);
    e->x += e->vx;
    e->y += e->vy;

    int16_t y = PX(e->y);
    if (y >= player_y() ||
        (distance(PX(e->x), seen_x) <= MINE_DISTANCE && distance(y, seen_y) <= MINE_DISTANCE)) {
        mine_explode(e);
        return false;
    }
    return true;
}

// ---- All of them ----

void enemies_reset(void)
{
    rng = 0x4A3B;
    mirrored = false;
    snake_x = SCREEN_WIDTH / 2;
    snake_shots = 0;
    seen = false;
    enemies_clear();
}

void enemies_clear(void)
{
    newest_wave = 0;
    for (uint8_t i = 0; i < FORMATIONS; i++)
        formations[i].wave = 0;
    for (uint8_t slot = 0; slot < MAX_ENEMIES; slot++)
        discard(slot);
}

bool enemies_any(void)
{
    return count(NO_ENEMY) < MAX_ENEMIES;
}

uint8_t enemies_alive(void)
{
    uint8_t n = 0;
    for (const enemy_t *e = enemies; e < enemies + MAX_ENEMIES; e++)
        n += is_alive(e);
    return n;
}

bool enemies_in_wave(uint8_t wave_number)
{
    for (const enemy_t *e = enemies; e < enemies + MAX_ENEMIES; e++)
        if (e->type != NO_ENEMY && e->wave == wave_number)
            return true;
    return false;
}

bool enemies_hit_player(const box_t *player)
{
    for (enemy_t *e = enemies; e < enemies + MAX_ENEMIES; e++) {
        if (!is_alive(e))
            continue;
        box_t box = box_of(e);
        if (boxes_touch(&box, player)) {
            blow_up(e);
            return true;
        }
    }
    return false;
}

uint8_t enemy_new_wave(enemy_type_t leader, uint8_t invaders)
{
    if (++newest_wave == 0)
        newest_wave = 1;
    mirrored = enemy_random() & 1;
    if (invaders)
        new_formation(invaders);
    if (leader == SNAKE) {
        snake_x = rng_range(&rng, 48, SCREEN_WIDTH - ENEMY_SIZE - 48);
        snake_shots = 1 + (enemy_random() & 1);
    }
    return newest_wave;
}

bool enemy_spawn(enemy_type_t type, uint8_t index, uint8_t end)
{
    static const enemy_t nothing;
    uint8_t slot = 0;
    while (enemies[slot].type != NO_ENEMY)
        if (++slot == end)
            return false;

    enemy_t *e = &enemies[slot];
    *e = nothing;
    e->type = type;
    e->wave = newest_wave;
    e->index = index;
    switch (type) {
    case SNAKE:
        snake_start(e);
        break;
    case AMBUSHER:
        ambusher_start(e);
        break;
    case RUNNER:
        runner_start(e);
        break;
    case SPRAYER:
        sprayer_start(e);
        break;
    case DIVER:
        diver_start(e);
        break;
    case INVADER:
        invader_start(e);
        break;
    default:
        mine_start(e);
        break;
    }
    show(slot);
    return true;
}

// One frame of what its type does. False once it's gone.
static bool act(enemy_t *e)
{
    switch (e->type) {
    case SNAKE:
        snake_update(e);
        break;
    case AMBUSHER:
        ambusher_update(e);
        break;
    case RUNNER:
        return runner_update(e);
    case SPRAYER:
        sprayer_update(e);
        break;
    case DIVER:
        diver_update(e);
        break;
    case INVADER:
        return invader_update(e);
    default:
        return mine_update(e);
    }
    return true;
}

static bool is_far_outside(const enemy_t *e)
{
    int16_t x = PX(e->x), y = PX(e->y);
    return x < -64 || x > SCREEN_WIDTH + 64 || y < -64 || y > SCREEN_HEIGHT + 64;
}

// The explosion's images. False after the last.
static bool explode(enemy_t *e)
{
    if (++e->tick < EXPLOSION_FRAMES)
        return true;
    e->tick = 0;
    return ++e->image < ENEMY_FRAMES_PER_TYPE;
}

static bool update(enemy_t *e)
{
    if (!is_alive(e))
        return explode(e);
    if (!act(e))
        return false;

    if (++e->tick == ALIVE_FRAMES) {
        e->tick = 0;
        if (++e->image == ALIVE_IMAGES)
            e->image = 0;
    }

    box_t box = box_of(e);
    if (box.y >= HUD_HEIGHT && projectile_hits_enemy(&box)) {
        score_kill(e->type);
        blow_up(e);
        sfx_play(SFX_ENEMY_DIE);
        return true;
    }
    return !is_far_outside(e);
}

void enemies_update(void)
{
    watch_player();
    formations_update();
    for (uint8_t slot = 0; slot < MAX_ENEMIES; slot++) {
        if (enemies[slot].type == NO_ENEMY)
            continue;
        if (update(&enemies[slot]))
            show(slot);
        else
            discard(slot);
    }
}
