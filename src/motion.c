#include "motion.h"

bool boxes_touch(const box_t *a, const box_t *b)
{
    return a->x < b->x + b->w && b->x < a->x + a->w &&
           a->y < b->y + b->h && b->y < a->y + a->h;
}

int16_t clamp(int16_t value, int16_t min, int16_t max)
{
    if (value < min)
        return min;
    return value > max ? max : value;
}

int16_t approach(int16_t value, int16_t goal, int16_t step)
{
    if (value < goal)
        return goal - value > step ? value + step : goal;
    return value - goal > step ? value - step : goal;
}

static int16_t longer_side(int16_t dx, int16_t dy)
{
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    return dx > dy ? dx : dy;
}

void aim(int16_t dx, int16_t dy, fix_t speed, fix_t *vx, fix_t *vy)
{
    int16_t distance = longer_side(dx, dy);
    if (distance == 0) {
        *vx = 0;
        *vy = speed;
        return;
    }
    // The product needs 32 bits. The result doesn't.
    *vx = (fix_t)((int32_t)dx * speed / distance);
    *vy = (fix_t)((int32_t)dy * speed / distance);
}

bool move_toward(fix_t *x, fix_t *y, fix_t goal_x, fix_t goal_y, fix_t speed)
{
    int16_t dx = goal_x - *x;
    int16_t dy = goal_y - *y;
    if (longer_side(dx, dy) <= speed) {
        *x = goal_x;
        *y = goal_y;
        return true;
    }
    fix_t vx, vy;
    aim(dx, dy, speed, &vx, &vy);
    *x += vx;
    *y += vy;
    return false;
}
