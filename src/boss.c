#include "boss.h"
#include "enemy.h"
#include "hud.h"
#include "layout.h"
#include "player.h"
#include "projectile.h"
#include "rng.h"
#include "score.h"
#include "sfx.h"
#include "sprites.h"
#include "waves.h"

// What a boss does as it sends a wave.
enum {
    STAYS,
    LEAPS,  // up and away, and back from below the player
    SLIDES, // down, across to the player, and up again
    DROPS,  // onto the player, twice
};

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

#define WEAK_Y 27 // the bottom of the boss, on all of them
#define WEAK_H 4

#define FIGHT_FRAMES      (4 * 60 * 60) // 4 minutes, and it leaves
#define FIRST_WAVE_FRAMES 180

#define HIT_DAMAGE      4
#define HIT_SCORE       100
#define HIT_FLASH       12

#define BURST_FRAMES    54 // at the start of a cycle
#define BURST_SHOTS     3
#define STREAM_FRAMES   12
#define SHOT_SPEED      FIX(3)
#define AIM_TOLERANCE   18
#define FLAP_FRAMES     24 // each image of flying

#define EXPLODING_FRAMES 180
#define BLAST_FRAMES     3
#define BLASTS           3

// The images of a boss, from its first.
#define IMAGE_FLYING_1 0
#define IMAGE_FLYING_2 BOSS_SPRITES
#define IMAGE_FIRING   (BOSS_SPRITES * 2)

// Where a boss may be, and the points that it patrols.
#define LEFT   8
#define CENTER ((SCREEN_WIDTH - BOSS_WIDTH) / 2)
#define RIGHT  (SCREEN_WIDTH - BOSS_WIDTH - 8)
#define TOP    HUD_HEIGHT
#define MIDDLE (TOP + 12)
#define BOTTOM (TOP + 24)

static const struct { int16_t x, y; } patrol[] = {
    {LEFT, TOP}, {CENTER, TOP}, {RIGHT, MIDDLE}, {RIGHT, BOTTOM},
    {CENTER, BOTTOM}, {LEFT, MIDDLE}, {LEFT, BOTTOM}, {CENTER, TOP},
};
#define PATROL_POINTS (sizeof(patrol) / sizeof(patrol[0]))

static enum {
    ENTERING,
    PATROLLING,
    LEAPING, RETURNING,
    SINKING, SLIDING, CLIMBING,
    LINING_UP, DROPPING, DROPPING_AGAIN,
} moving;

static boss_state_t state;
static uint8_t boss; // in bosses[]
static uint8_t image;
static int16_t x, y;
static uint8_t patrol_point;
static int16_t slide_x;
static uint8_t boss_health;
static uint16_t fight_timer; // counts up
static uint8_t hit_flash;
static uint8_t cycle_timer, shot_timer, shots, stream_timer, flap_timer;
static uint16_t wave_timer;
static uint8_t wave_count, wave_spawned, spawn_timer;
static bool wave_coming;
static uint8_t explode_timer, blast_timer;
static uint16_t rng;
static bool beaten;

static void show(void)
{
    sprites_boss(x, y, BOSS_FRAMES(boss) + image);
}

void boss_begin(uint8_t level)
{
    boss = level - 1;
    state = BOSS_FIGHTS;
    beaten = false;
    moving = ENTERING;
    x = CENTER;
    y = -BOSS_HEIGHT;
    image = IMAGE_FLYING_1;
    boss_health = BOSS_HEALTH;
    fight_timer = 0;
    hit_flash = 0;
    cycle_timer = shot_timer = shots = stream_timer = flap_timer = 0;
    wave_timer = FIRST_WAVE_FRAMES;
    wave_count = 0;
    wave_coming = false;
    hud_boss(true);
    hud_boss_health(boss_health);
    show();
}

void boss_reset(void)
{
    sprites_weak_spot(WEAK_SPOT_DARK);
    sprites_boss_hide();
    hud_boss(false);
}

boss_state_t boss_state(void)
{
    return state;
}

bool boss_touches(const box_t *player)
{
    box_t body = {x + bosses[boss].weak_x, y, bosses[boss].weak_w, BOSS_HEIGHT};
    return boxes_touch(&body, player);
}

// ---- Moving ----

// Where the boss is right above or below the player.
static int16_t x_at_player(void)
{
    return clamp(player_x() + PLAYER_SIZE / 2 - BOSS_WIDTH / 2, LEFT, RIGHT);
}

static void begin_patrol(void)
{
    y = TOP;
    patrol_point = 0;
    moving = PATROLLING;
}

static void begin_stunt(void)
{
    switch (bosses[boss].stunt) {
    case LEAPS:
        moving = LEAPING;
        break;
    case SLIDES:
        moving = SINKING;
        break;
    case DROPS:
        moving = LINING_UP;
        break;
    }
}

static void move(void)
{
    switch (moving) {
    case ENTERING:
        y += 2;
        if (y >= TOP)
            begin_patrol();
        break;

    case PATROLLING:
        x = approach(x, patrol[patrol_point].x, 3);
        y = approach(y, patrol[patrol_point].y, 2);
        if (x == patrol[patrol_point].x && y == patrol[patrol_point].y &&
            ++patrol_point == PATROL_POINTS)
            patrol_point = 0;
        break;

    case LEAPING:
        y -= 3;
        if (y <= -BOSS_HEIGHT) {
            x = x_at_player();
            y = SCREEN_HEIGHT + 2;
            moving = RETURNING;
        }
        break;
    case RETURNING:
        y -= 3;
        if (y <= TOP)
            begin_patrol();
        break;

    case SINKING:
        y += 3;
        if (y >= SCREEN_HEIGHT - BOSS_HEIGHT) {
            y = SCREEN_HEIGHT - BOSS_HEIGHT;
            slide_x = x_at_player();
            moving = SLIDING;
        }
        break;
    case SLIDING:
        x = approach(x, slide_x, 3);
        if (x == slide_x)
            moving = CLIMBING;
        break;
    case CLIMBING:
        y -= 3;
        if (y <= TOP)
            begin_patrol();
        break;

    case LINING_UP:
        slide_x = x_at_player();
        x = approach(x, slide_x, 3);
        if (x >= slide_x - AIM_TOLERANCE && x <= slide_x + AIM_TOLERANCE)
            moving = DROPPING;
        break;
    case DROPPING:
        y += 6;
        if (y >= SCREEN_HEIGHT + BOSS_HEIGHT) {
            x = x_at_player();
            y = -BOSS_HEIGHT - 2;
            moving = DROPPING_AGAIN;
        }
        break;
    case DROPPING_AGAIN:
        y += 6;
        if (y >= SCREEN_HEIGHT + 2) {
            y = -BOSS_HEIGHT;
            moving = ENTERING;
        }
        break;
    }
}

// ---- Firing ----

static void attack(void)
{
    int16_t muzzle_x = x + BOSS_WIDTH / 2;
    int16_t muzzle_y = y + BOSS_HEIGHT;

    if (moving != PATROLLING) {
        cycle_timer = shot_timer = stream_timer = 0;
        image = IMAGE_FLYING_1;
        return;
    }

    if (bosses[boss].streams) {
        if (stream_timer) {
            stream_timer--;
        } else {
            projectile_fire(muzzle_x, muzzle_y, 0, SHOT_SPEED, IMAGE_ENEMY_SHOT);
            stream_timer = STREAM_FRAMES;
        }
    }

    if (++cycle_timer == bosses[boss].cycle_frames) {
        cycle_timer = 0;
        shots = 0;
    }
    if (cycle_timer < BURST_FRAMES) {
        image = IMAGE_FIRING;
        if (shot_timer)
            shot_timer--;
        // The first shot waits for the player to be in front of the guns.
        int16_t off = player_x() + PLAYER_SIZE / 2 - muzzle_x;
        if (shot_timer == 0 && shots < BURST_SHOTS &&
            (shots > 0 || (off >= -AIM_TOLERANCE && off <= AIM_TOLERANCE))) {
            projectile_fire(muzzle_x - 16, muzzle_y, 0, SHOT_SPEED, IMAGE_BOSS_SHOT_LEFT);
            projectile_fire(muzzle_x + 16, muzzle_y, 0, SHOT_SPEED, IMAGE_BOSS_SHOT_RIGHT);
            shot_timer = bosses[boss].shot_frames;
            shots++;
        }
    } else {
        shot_timer = 0;
        if (++flap_timer == FLAP_FRAMES) {
            flap_timer = 0;
            image = image == IMAGE_FLYING_1 ? IMAGE_FLYING_2 : IMAGE_FLYING_1;
        }
    }
}

// ---- Being hit ----

static void take_hits(void)
{
    if (bosses[boss].needs_escort && enemies_alive() == 0) {
        hit_flash = 0;
        sprites_weak_spot(WEAK_SPOT_DARK);
        return;
    }

    box_t weak_spot = {x + bosses[boss].weak_x, y + WEAK_Y, bosses[boss].weak_w, WEAK_H};
    if (boss_health > 0 && projectile_hits_enemy(&weak_spot)) {
        boss_health = boss_health > HIT_DAMAGE ? boss_health - HIT_DAMAGE : 0;
        score_add(HIT_SCORE * score_multiplier());
        hit_flash = HIT_FLASH;
        hud_boss_health(boss_health);
        sfx_play(SFX_BOSS_HIT);
    }
    if (hit_flash) {
        hit_flash--;
        sprites_weak_spot(WEAK_SPOT_HIT);
    } else {
        sprites_weak_spot(WEAK_SPOT_OPEN);
    }
}

// ---- Its waves ----

static void send_waves(void)
{
    if (moving == ENTERING)
        return;

    if (!wave_coming) {
        if (wave_timer) {
            wave_timer--;
            return;
        }
        wave_coming = true;
        wave_spawned = 0;
        spawn_timer = 0;
        wave_count++;
        if (wave_count == 3 || wave_count == 6)
            projectile_asteroids(2);
        begin_stunt();
        return;
    }

    if (spawn_timer) {
        spawn_timer--;
        return;
    }
    // Each boss leads the type of enemy with its own number.
    waves_boss_spawn(boss, wave_spawned);
    spawn_timer = bosses[boss].spawn_frames;
    if (++wave_spawned == WAVE_SIZE) {
        wave_coming = false;
        wave_timer = bosses[boss].wave_frames;
    }
}

// ---- The end ----

static void stop_fighting(boss_state_t next)
{
    state = next;
    enemies_clear();
    projectiles_clear();
    player_calm();
    show(); // as enemies_clear() has hidden it
}

static void explode(void)
{
    player_fly_to(PLAYER_START_X, PLAYER_START_Y);

    if (blast_timer) {
        blast_timer--;
    } else {
        blast_timer = BLAST_FRAMES;
        int16_t left = clamp(x - 4, 0, SCREEN_WIDTH);
        int16_t right = clamp(x + BOSS_WIDTH - 4, 0, SCREEN_WIDTH - PROJECTILE_SIZE);
        int16_t top = clamp(y - 4, HUD_HEIGHT, SCREEN_HEIGHT);
        int16_t bottom = clamp(y + BOSS_HEIGHT - 4, HUD_HEIGHT, SCREEN_HEIGHT - PROJECTILE_SIZE);
        for (uint8_t i = 0; i < BLASTS; i++) {
            int16_t blast_x = rng_range(&rng, left, right);
            projectile_explosion(blast_x, rng_range(&rng, top, bottom));
        }
    }
    projectiles_update();

    if (--explode_timer == 0) {
        projectiles_clear();
        state = BOSS_LEAVES;
    }
}

static void leave(void)
{
    y -= 2;
    show();
    if (y <= -BOSS_HEIGHT) {
        boss_reset();
        state = beaten ? BOSS_BEATEN : BOSS_ESCAPED;
    }
}

static void fight(void)
{
    move();
    attack();
    take_hits();

    if (boss_health == 0) {
        beaten = true;
        explode_timer = EXPLODING_FRAMES;
        blast_timer = 0;
        rng = 0xC35F ^ (uint16_t)x ^ (uint16_t)y << 1;
        image = IMAGE_FLYING_1;
        sprites_weak_spot(WEAK_SPOT_OPEN);
        stop_fighting(BOSS_EXPLODES);
        sfx_play(SFX_BOSS_DIE);
        sfx_play(SFX_LEVEL_CLEAR);
    } else if (++fight_timer == FIGHT_FRAMES) {
        sprites_weak_spot(WEAK_SPOT_OPEN);
        stop_fighting(BOSS_LEAVES);
    } else {
        send_waves();
        show();
    }
}

boss_state_t boss_update(void)
{
    switch (state) {
    case BOSS_FIGHTS:
        fight();
        break;
    case BOSS_EXPLODES:
        explode();
        break;
    case BOSS_LEAVES:
        leave();
        break;
    default:
        break;
    }
    return state;
}
