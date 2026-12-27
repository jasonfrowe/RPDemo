#ifndef MOTION_H
#define MOTION_H

#include <stdbool.h>
#include <stdint.h>

// Positions and speeds finer than a pixel. The 6502 has no floating point,
// so a fix_t counts sixteenths of a pixel: 4 fractional bits in an int16_t.
// That is fine enough for a speed of a quarter pixel per frame, and leaves
// room for +-2047 pixels, so positions never need slow 32-bit math.
typedef int16_t fix_t;
#define FIX(px) ((fix_t)((px) * 16))
#define PX(fix) ((int16_t)((fix) >> 4))

// A rectangle in pixels, for telling what touches what.
typedef struct
{
    int16_t x, y;
    uint8_t w, h;
} box_t;

bool boxes_touch(const box_t *a, const box_t *b);

int16_t clamp(int16_t value, int16_t min, int16_t max);

// value, moved toward goal by step at the most.
int16_t approach(int16_t value, int16_t goal, int16_t step);

// The velocity that heads along (dx, dy). Its longer axis moves at speed, so
// this needs no square root; diagonals are a little fast.
void aim(int16_t dx, int16_t dy, fix_t speed, fix_t *vx, fix_t *vy);

// Move (x, y) in a straight line toward a goal. True once it's there.
bool move_toward(fix_t *x, fix_t *y, fix_t goal_x, fix_t goal_y, fix_t speed);

#endif // MOTION_H
