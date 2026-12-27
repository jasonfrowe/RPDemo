#include "enemy.h"
#include "layout.h"
#include "projectile.h"
#include "waves.h"

#define WAVES           13  // to a level
#define FIRST_DELAY     120 // frames until the first
#define PATIENCE_FRAMES 240 // then the next one comes, ready or not

// Types come in order, up to the mines and back down.
static const uint8_t leaders[WAVES] = {
    SNAKE, AMBUSHER, RUNNER, SPRAYER, DIVER, INVADER, MINE,
    INVADER, DIVER, SPRAYER, RUNNER, AMBUSHER, SNAKE};

// What joins them in the later levels.
static const uint8_t others[WAVES] = {
    AMBUSHER, RUNNER, SPRAYER, DIVER, INVADER, MINE, DIVER,
    SNAKE, SNAKE, SNAKE, SNAKE, SNAKE, SNAKE};
static const uint8_t more_others[WAVES] = {
    SPRAYER, DIVER, INVADER, MINE, SNAKE, AMBUSHER, RUNNER,
    SNAKE, SNAKE, SNAKE, SNAKE, SNAKE, SNAKE};

// How many of each, by level.
static const struct { uint8_t others, more_others; } mix[LEVELS] = {
    {0, 0}, {1, 0}, {3, 0}, {5, 0}, {5, 5}, {5, 5}, {5, 5}};

#define MAX_WAVE (WAVE_SIZE * 3)

static enum { WAITING, SPAWNING, FIGHTING, DONE } wave_state;
static uint8_t wave_level, wave;
static uint8_t types[MAX_WAVE], size, spawned;
static uint8_t wave_number;
static uint8_t timer;

static void add(uint8_t type, uint8_t count)
{
    while (count--)
        types[size++] = type;
}

static void prepare(void)
{
    uint8_t invaders = 0;

    size = 0;
    spawned = 0;
    add(leaders[wave], WAVE_SIZE);
    if (wave_level == 3 && wave == 5) {
        add(MINE, 2);
        add(INVADER, 1);
    } else {
        add(others[wave], mix[wave_level - 1].others);
        add(more_others[wave], mix[wave_level - 1].more_others);
    }
    for (uint8_t i = 0; i < size; i++)
        invaders += types[i] == INVADER;
    wave_number = enemy_new_wave(leaders[wave], invaders);
}

// Frames from one enemy to the next. Invaders all come at once.
static uint8_t delay_before(uint8_t type)
{
    if (type == INVADER)
        return 0;
    return type == SNAKE ? 10 : 30;
}

static void spawn(void)
{
    uint8_t type;
    do {
        type = types[spawned];
        if (!enemy_spawn(type, spawned, MAX_ENEMIES)) {
            timer = 1; // no room: try again soon
            return;
        }
        if (++spawned == size) {
            wave_state = FIGHTING;
            timer = PATIENCE_FRAMES;
            return;
        }
    } while (type == INVADER && types[spawned] == INVADER);
    timer = delay_before(types[spawned]);
}

void waves_begin(uint8_t level)
{
    wave_level = level;
    wave = 0;
    wave_state = WAITING;
    timer = FIRST_DELAY;
}

bool waves_done(void)
{
    return wave_state == DONE;
}

void waves_update(void)
{
    switch (wave_state) {
    case WAITING:
        if (timer) {
            timer--;
        } else {
            prepare();
            wave_state = SPAWNING;
        }
        break;
    case SPAWNING:
        if (timer)
            timer--;
        else
            spawn();
        break;
    case FIGHTING:
        if (--timer && enemies_in_wave(wave_number))
            break;
        timer = 0;
        if (++wave == WAVES) {
            wave_state = DONE;
        } else {
            wave_state = WAITING;
            if (wave >= 7 && wave <= 10)
                projectile_asteroids(1 + enemy_random() % 3);
        }
        break;
    case DONE:
        break;
    }
}

void waves_boss_spawn(uint8_t type, uint8_t index)
{
    if (type == INVADER && index == 0)
        enemy_new_wave(INVADER, WAVE_SIZE);
    enemy_spawn(type, index, BOSS_FIRST_SLOT);
}
