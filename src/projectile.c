#include "layout.h"
#include "player.h"
#include "projectile.h"
#include "rng.h"
#include "sfx.h"
#include "sprites.h"

#define PLAYER_SHOT_SPEED FIX(4)
#define ASTEROID_SPEED    FIX(1)
#define PICKUP_SPEED_X    FIX(2)
#define PICKUP_SPEED_Y    (FIX(1) / 4)

#define ASTEROID_FRAMES 6 // each image
#define BLAST_FRAMES    4

#define ENERGY_HEALTH 8

typedef enum {
    NOTHING, // a free slot
    PLAYER_SHOT,
    ENEMY_SHOT,
    ASTEROID,
    PICKUP,
    BLAST,
} kind_t;

typedef struct
{
    uint8_t kind; // a kind_t
    uint8_t image, tick;
    fix_t x, y, vx, vy;
} projectile_t;

static projectile_t projectiles[MAX_PROJECTILES];
static uint16_t rng;

// What the asteroids hold, in turn. A fixed order is fair: every player gets
// the same, as long as they hit them all.
#define EMPTY 0xFF
static const uint8_t pickups[] = {
    IMAGE_POWER, IMAGE_ENERGY, EMPTY, IMAGE_SPEED, IMAGE_ENERGY,
    IMAGE_ENERGY, IMAGE_POWER, IMAGE_ENERGY, EMPTY, IMAGE_ENERGY,
};
static uint8_t next_pickup;

static void set_image(uint8_t slot, uint8_t image)
{
    projectiles[slot].image = image;
    projectiles[slot].tick = 0;
    sprites_projectile_image(slot, image);
}

static void place(uint8_t slot, int16_t x, int16_t y, fix_t vx, fix_t vy)
{
    projectile_t *p = &projectiles[slot];
    p->x = FIX(x);
    p->y = FIX(y);
    p->vx = vx;
    p->vy = vy;
    sprites_projectile(slot, x, y);
}

static void discard(uint8_t slot)
{
    projectiles[slot].kind = NOTHING;
    sprites_projectile(slot, OFFSCREEN, OFFSCREEN);
}

// Use a free slot from first up to, but not including, end.
static bool spawn(uint8_t first, uint8_t end, kind_t kind, uint8_t image,
                  int16_t x, int16_t y, fix_t vx, fix_t vy)
{
    for (uint8_t slot = first; slot < end; slot++) {
        if (projectiles[slot].kind == NOTHING) {
            projectiles[slot].kind = kind;
            set_image(slot, image);
            place(slot, x, y, vx, vy);
            return true;
        }
    }
    return false;
}

void projectiles_clear(void)
{
    rng = 0xA37F;
    for (uint8_t slot = 0; slot < MAX_PROJECTILES; slot++)
        discard(slot);
}

void projectiles_restart_pickups(void)
{
    next_pickup = 0;
}

void projectile_fire_player(int16_t x, int16_t y)
{
    if (spawn(0, MAX_PLAYER_SHOTS, PLAYER_SHOT, IMAGE_PLAYER_SHOT, x, y, 0, -PLAYER_SHOT_SPEED))
        sfx_play(SFX_PLAYER_FIRE);
}

bool projectile_fire(int16_t x, int16_t y, fix_t vx, fix_t vy, uint8_t image)
{
    if (!spawn(MAX_PLAYER_SHOTS, MAX_PROJECTILES, ENEMY_SHOT, image, x, y, vx, vy))
        return false;
    sfx_play(SFX_ENEMY_FIRE);
    return true;
}

void projectile_explosion(int16_t x, int16_t y)
{
    spawn(MAX_PLAYER_SHOTS, MAX_PROJECTILES, BLAST, IMAGE_BLAST, x, y, 0, 0);
}

void projectile_asteroids(uint8_t count)
{
    int16_t y = HUD_HEIGHT - PROJECTILE_SIZE;
    while (count--) {
        spawn(MAX_PLAYER_SHOTS, MAX_PROJECTILES, ASTEROID, IMAGE_ASTEROID,
              rng_range(&rng, 8, SCREEN_WIDTH - PROJECTILE_SIZE - 8), y, 0, ASTEROID_SPEED);
        y -= 12;
    }
}

// ---- Collisions ----

// Shots are thinner than their 8x8 image. The rest fills it.
static box_t box_of(const projectile_t *p)
{
    box_t box = {PX(p->x), PX(p->y), PROJECTILE_SIZE, PROJECTILE_SIZE};
    if (p->kind == PLAYER_SHOT || p->kind == ENEMY_SHOT) {
        box.x += 3;
        box.y += 2;
        box.w = 2;
        box.h = 4;
    }
    return box;
}

static void blow_up(uint8_t slot)
{
    projectile_t *p = &projectiles[slot];
    p->kind = BLAST;
    p->vx = p->vy = 0;
    set_image(slot, IMAGE_BLAST);
}

bool projectile_hits_enemy(const box_t *enemy)
{
    for (uint8_t slot = 0; slot < MAX_PLAYER_SHOTS; slot++) {
        if (projectiles[slot].kind != PLAYER_SHOT)
            continue;
        box_t box = box_of(&projectiles[slot]);
        if (boxes_touch(&box, enemy)) {
            discard(slot);
            return true;
        }
    }
    return false;
}

bool projectile_hits_player(const box_t *player)
{
    for (uint8_t slot = MAX_PLAYER_SHOTS; slot < MAX_PROJECTILES; slot++) {
        uint8_t kind = projectiles[slot].kind;
        if (kind != ENEMY_SHOT && kind != ASTEROID)
            continue;
        box_t box = box_of(&projectiles[slot]);
        if (boxes_touch(&box, player)) {
            if (kind == ASTEROID)
                blow_up(slot);
            else
                discard(slot);
            return true;
        }
    }
    return false;
}

static void open_asteroid(uint8_t slot)
{
    uint8_t image = pickups[next_pickup];
    if (++next_pickup == sizeof(pickups))
        next_pickup = 0;
    if (image != EMPTY) {
        fix_t vx = rng_next(&rng) & 1 ? PICKUP_SPEED_X : -PICKUP_SPEED_X;
        spawn(MAX_PLAYER_SHOTS, MAX_PROJECTILES, PICKUP, image,
              PX(projectiles[slot].x), PX(projectiles[slot].y), vx, PICKUP_SPEED_Y);
    }
    blow_up(slot);
    sfx_play(SFX_ASTEROID);
}

static void take_pickup(uint8_t slot)
{
    switch (projectiles[slot].image) {
    case IMAGE_ENERGY:
        player_heal(ENERGY_HEALTH);
        break;
    case IMAGE_SPEED:
        player_speed_up();
        break;
    case IMAGE_POWER:
        player_power_up();
        break;
    }
    discard(slot);
    sfx_play(SFX_PICKUP);
}

// ---- One frame ----

static bool is_outside(const projectile_t *p)
{
    int16_t x = PX(p->x), y = PX(p->y);
    // Asteroids start above the screen, and shots end at the HUD.
    int16_t top = p->kind == ENEMY_SHOT ? HUD_HEIGHT : -PROJECTILE_SIZE;
    if (p->kind == PLAYER_SHOT)
        top = HUD_HEIGHT - PROJECTILE_SIZE;
    return x < -PROJECTILE_SIZE || x > SCREEN_WIDTH || y < top || y > SCREEN_HEIGHT;
}

static void move(uint8_t slot)
{
    projectile_t *p = &projectiles[slot];

    p->x += p->vx;
    p->y += p->vy;
    if (is_outside(p)) {
        discard(slot);
        return;
    }
    if (p->kind == PICKUP && (PX(p->x) <= 0 || PX(p->x) >= SCREEN_WIDTH - PROJECTILE_SIZE))
        p->vx = -p->vx; // zigzag down
    sprites_projectile(slot, PX(p->x), PX(p->y));
}

void projectiles_update(void)
{
    box_t player = player_box();

    for (uint8_t slot = MAX_PLAYER_SHOTS; slot < MAX_PROJECTILES; slot++) {
        const projectile_t *p = &projectiles[slot];
        if (p->kind != ASTEROID && p->kind != PICKUP)
            continue;
        box_t box = box_of(p);
        if (p->kind == ASTEROID) {
            if (projectile_hits_enemy(&box))
                open_asteroid(slot);
        } else if (boxes_touch(&box, &player)) {
            take_pickup(slot);
        }
    }

    for (uint8_t slot = 0; slot < MAX_PROJECTILES; slot++) {
        projectile_t *p = &projectiles[slot];
        switch (p->kind) {
        case NOTHING:
            break;
        case BLAST:
            if (++p->tick < BLAST_FRAMES)
                break;
            if (p->image < PROJECTILE_FRAMES - 1)
                set_image(slot, p->image + 1);
            else
                discard(slot);
            break;
        case ASTEROID:
            if (++p->tick == ASTEROID_FRAMES)
                set_image(slot, p->image == IMAGE_ASTEROID + 2 ? IMAGE_ASTEROID : p->image + 1);
            // fall through
        default:
            move(slot);
        }
    }
}
