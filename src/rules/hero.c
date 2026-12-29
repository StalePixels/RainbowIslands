/* The hero: what he does next, and where that takes him. */
#include "rules.h"

#define RISE_STEP       0xB4
#define FALL_STEP       0x74
#define WALK_STEP       0x80
#define SHOES_STEP      0xC0
#define DRIFT_STEP      0x20
#define ROW(y)          ((uint8_t)((y) >> 8))
#define WIDTH           3           /* in cells */
#define POINTS_STEP     0
#define POINTS_LANDING  0x0E
#define NO_ARC_Y        0xFFFF
#define ARC_CLIMB       0x180       /* the most that he goes up in a pass */
#define ARC_SINK        0x100

hero_t hero;
keys_t keys;

/* The rainbow that suits him best so far: the highest. */
static uint8_t best;
static uint16_t best_y;
static int16_t best_height;

/* His feet are on 2 cells, and on 3 when he is not on a whole cell. */
static uint8_t off_cell(void)
{
    return (uint8_t)hero.x >= 0x20;
}

static void still(uint8_t sprite)
{
    hero.sprite = sprite;
    hero.flags &= ~FLAG_MOVES;
}

static void go(uint8_t step)
{
    hero.dx = keys.side ? keys.side > 0 ? step : -(int16_t)step : 0;
}

static void turn(void)
{
    if (keys.side)
        hero.flags = keys.side < 0 ? hero.flags | FLAG_LEFT : hero.flags & ~FLAG_LEFT;
}

static uint8_t walk_step(void)
{
    return hero.gear & GEAR_SHOES ? SHOES_STEP : WALK_STEP;
}

static void jump(void)
{
    hero.jump_side = keys.side;
    hero.jump_y = hero.y;
    hero.arc = 0;
    hero.state = RISE;
    go(WALK_STEP);
    still(4);
    sound(1);
    if (hero.bonus & BONUS_JUMP_STARS) {
        stars_start(ROW(hero.x) + 1, ROW(hero.y) + 1, 0);
        sound(6);
        if (!--hero.stars)
            hero.bonus &= ~BONUS_JUMP_STARS;
    }
}

void hero_think(void)
{
    uint8_t up = keys.height_new < 0;
    uint8_t done;

    switch (hero.state) {
    case STAND:
    case WALK:
        if (up) {
            jump();
        } else if (keys.side) {
            hero.state = WALK;
            hero.flags |= FLAG_MOVES;
        } else {
            hero.state = STAND;
            still(0);
        }
        break;
    case RISE:
        done = ROW(hero.jump_y - hero.y);
        if (done >= 8 || (done >= 3 && keys.height >= 0))
            hero.state = DROP;
        break;
    case DROP:
        if (up && hero.gear & GEAR_WINGS) {
            jump();
        } else if (hero.jump_y < hero.y) {
            hero.state = FALL;
            still(4);
        }
        break;
    case FALL:
        if (up && hero.gear & GEAR_WINGS)
            jump();
        break;
    case ARC_WALK:
        if (up) {
            jump();
        } else if (!keys.side && hero.arc_height == -0x2C0) {
            hero.dx = 0;
            hero.state = ARC_STAND;
            still(0);
        }
        break;
    case ARC_STAND:
        if (up) {
            jump();
        } else if (keys.side) {
            hero.state = ARC_WALK;
            hero.flags |= FLAG_MOVES;
        }
        break;
    }
}

/* The place after his step across. 0 when it is outside the screen: he then stays. */
static uint8_t step_across(uint16_t *to)
{
    uint16_t x = hero.x + hero.dx;

    if (hero.dx)
        hero.flags = hero.dx < 0 ? hero.flags | FLAG_LEFT : hero.flags & ~FLAG_LEFT;
    if (ROW(x) + WIDTH <= 32) {
        *to = x;
        return 1;
    }
    *to = hero.x;
    return 0;
}

/* The cell in front of him when he is at x. */
static uint8_t front(uint16_t x)
{
    return ROW(hero.dx < 0 ? x : x + 0x1E0);
}

/* The height of a rainbow's back over its top row, at place x. */
static int16_t height_at(uint8_t n, uint16_t x)
{
    int8_t step = (int8_t)((uint16_t)(2 * (x - (rainbow[n].x << 8))) >> 8);
    const uint8_t *p = arc_table + 2 * step;

    return (int16_t)(p[0] | (uint16_t)p[1] << 8);
}

/* Goes through the rainbows in one cell and keeps the highest that he can be on.
 * side is where he goes, and 0 when he stands. */
static void find_arc(uint8_t x, uint8_t y, int8_t side)
{
    uint8_t cell = layer[y & 31][x];
    uint8_t n, over;
    int16_t height;
    uint16_t top;

    for (; cell; cell = under[cell]) {
        if (cell >= FIRST_ITEM_CELL)
            continue;
        n = (uint8_t)(cell - 1) / PER_RAINBOW;
        if (n + 1 != hero.arc) {
            if (side ? (int8_t)side_table[piece[cell]] != side : piece[cell] >= 5)
                continue;
            if (hero.arc) {
                /* from one rainbow to the next, only in the direction that he goes */
                over = rainbow[hero.arc - 1].x;
                if (over == rainbow[n].x)
                    continue;
                if (side && (side > 0) != ((int8_t)(over - rainbow[n].x) < 0))
                    continue;
            }
        }
        height = height_at(n, hero.x);
        top = (rainbow[n].y << 8) + height;
        if (top <= best_y) {
            best_y = top;
            best = n + 1;
            best_height = height;
        }
    }
}

/* A step on the ground: a wall stops it, a rainbow takes him up. */
static void walk_across(uint16_t to)
{
    uint8_t x = front(to), y = ROW(hero.y) + 2;

    if (layer[y & 31][x]) {
        find_arc(x, y, hero.dx < 0 ? -1 : 1);
        if (best) {
            hero.state = ARC_WALK;
            hero.flags |= FLAG_MOVES;
            hero.arc = best;
            hero.arc_height = 0;
            hero.x = to;
            return;
        }
    }
    if ((*map_at(x, y) & 0x7F) >= solid)
        to = (to & 0xFF00) + (hero.dx < 0 ? 0x100 : 0);
    hero.x = to;
}

/* Is there ground under him after a step from column `from`? */
static void check_ground(uint8_t from)
{
    uint8_t x = ROW(hero.x);

    if (x == from && off_cell())
        return;
    if (x < from)
        x = from;
    if (solid_across(x, ROW(hero.y) + 3, 2))
        return;
    hero.x = x << 8;
    hero.state = FALL;
    still(4);
}

/* A step in the air. The n cells from `row` on stop it when all are solid, or any. */
static void fly_across(uint8_t row, uint8_t n, uint8_t all)
{
    uint16_t to;
    uint8_t wall;

    step_across(&to);
    if (hero.dx) {
        wall = solid_down(front(to), ROW(hero.y) + row, n);
        if (all ? wall == all : wall)
            return;
    }
    hero.x = to;
}

/* The rainbow at the top of the pile in a cell, from 1, or 0. */
static uint8_t rainbow_in(uint8_t x, uint8_t y)
{
    uint8_t cell = layer[y & 31][x];

    while (cell >= FIRST_ITEM_CELL)
        cell = under[cell];
    return cell ? (uint8_t)(cell - 1) / PER_RAINBOW + 1 : 0;
}

static void land_or_fall(uint16_t to)
{
    uint8_t x = ROW(hero.x), y = ROW(to) + 2, n = WIDTH - 1 + off_cell();

    if (!solid_across(x, y, n) && solid_across(x, y + 1, n)) {
        hero.y = to & 0xFF00;
        hero.state = STAND;
        hero.arc = 0;
        still(0);
        if (hero.bonus & BONUS_LANDINGS)
            score(POINTS_LANDING);
        return;
    }
    hero.y = to;
}

/* He falls on a rainbow and jumps from it at once. */
static void bounce(void)
{
    score(hero.bonus & BONUS_LANDINGS ? POINTS_LANDING : POINTS_STEP);
    jump();
}

/* A step down: on a rainbow he breaks it or jumps from it, on the ground he stands. */
static void fall_to(uint16_t to)
{
    uint8_t x = ROW(hero.x), y = ROW(to) + 2;
    uint8_t left = rainbow_in(x, y), right;

    if (left) {
        if (keys.height < 0) {
            bounce();
            return;
        }
        rainbow_break(left - 1);
    }
    right = rainbow_in(x + 1 + off_cell(), y);
    if (right) {
        if (keys.height < 0)
            bounce();
        else
            rainbow_break(right - 1);
        return;
    }
    land_or_fall(to);
}

/* Goes up or down to `to`, as fast as he can, and finds the rainbow under him there. */
static void follow_arc(uint16_t to)
{
    uint8_t x = ROW(hero.x);
    int8_t side = 0;
    int16_t up;

    if (hero.dx) {
        side = hero.dx < 0 ? -1 : 1;
        find_arc(side < 0 ? x : x + WIDTH - 2 + off_cell(), ROW(to) + 2, side);
    } else {
        hero.arc = 0;
    }
    if (!best)
        find_arc(x, ROW(to) + 3, side);
    if (!best)
        find_arc(x + 1 + off_cell(), ROW(to) + 3, side);
    hero.arc = best;
    if (best) {
        hero.arc_height = best_height;
    } else {
        still(4);
        hero.state = FALL;
    }
    up = hero.y - to;
    if (up >= ARC_CLIMB)
        to = hero.y - ARC_CLIMB;
    else if (up < -ARC_SINK)
        to = hero.y + ARC_SINK;
    hero.y = to;
}

static void walk_on_arc(void)
{
    uint16_t to, y;

    if (keys.side)
        go(walk_step());
    if (!step_across(&to)) {
        hero.state = ARC_STAND;
        still(0);
        hero.dx = 0;
    }
    hero.x = to;
    y = (rainbow[hero.arc - 1].y << 8) + height_at(hero.arc - 1, to);
    if (hero.y >= y) {
        follow_arc(y);
    } else {
        follow_arc(y);
        land_or_fall(hero.y);
    }
}

static void step_points(void)
{
    if (hero.bonus & BONUS_STEPS)
        score(POINTS_STEP);
}

void hero_move(void)
{
    uint16_t to;
    uint8_t from, x, n;

    best = 0;
    best_y = NO_ARC_Y;
    best_height = 0;
    switch (hero.state) {
    case WALK:
        go(walk_step());
        from = ROW(hero.x);
        step_across(&to);
        walk_across(to);
        check_ground(from);
        step_points();
        break;
    case RISE:
        if (hero.jump_side) {
            if (hero.jump_side == keys.side) {
                go(WALK_STEP);
                fly_across(2, 3, 7);
            } else {
                turn();
            }
        }
        hero.y -= RISE_STEP;
        x = ROW(hero.x);
        if ((n = rainbow_in(x, ROW(hero.y))) != 0)
            rainbow_break(n - 1);
        if ((n = rainbow_in(x + 1 + off_cell(), ROW(hero.y))) != 0)
            rainbow_break(n - 1);
        break;
    case DROP:
        if (!hero.jump_side || hero.jump_side == keys.side) {
            go(hero.jump_side ? WALK_STEP : DRIFT_STEP);
            if (hero.dx)
                fly_across(1, 3, 0);
        } else {
            turn();
        }
        fall_to(hero.y + RISE_STEP);
        break;
    case FALL:
        go(WALK_STEP);
        if (hero.dx)
            fly_across(0, 4, 0);
        fall_to(hero.y + FALL_STEP);
        break;
    case ARC_WALK:
        walk_on_arc();
        step_points();
        break;
    case ARC_STAND:
        follow_arc(hero.y);
        break;
    }
}
