/* What main memory calls in the bank of the rules, and the scene after each pass. */
#include "level.h"
#include "game/machine.h"
#include "game/scene.h"

#define VIEW_ROWS       20
#define PIXELS(v)       ((int16_t)((v) >> 5))
#define SCREEN_X(v)     ((int16_t)(v) >> 5)
#define JUMP            24          /* pixels: what comes further in a pass did not move there */
#define WHITE           7
#define POINTS_END      0x15

void *do_tables(void) { steps_make(); return 0; }
void *do_game_start(void) { game_start(0x0303 + (frames & 7) * 0x101); return 0; }
void *do_island_start(void) { island_start(); return 0; }
void *do_round_start(void) { round_start(); return 0; }
void *do_life_end(void) { life_end(); return 0; }
void *do_end_points(void) { score(POINTS_END); return 0; }

/* Where each thing was in the pass before: objects by their record, then rainbows and stars. */
#define WAS_BOWS        OBJECTS
#define WAS_STARS       (WAS_BOWS + RAINBOWS)
#define WAS             (WAS_STARS + 6)
static int16_t x_body[WAS], y_body[WAS];
static int16_t *was_x = x_body, *was_y = y_body;    /* WORKAROUND(z88dk #3217): arrays in a bank */

/* id: its place in was_x, or WAS for what never moves. */
static void add(int16_t x, int16_t y, uint8_t pic, uint8_t left, uint8_t colour, uint8_t id)
{
    thing_t *t = &thing[things];
    int16_t dx = 0, dy = 0, top = (int16_t)view_top * 8;

    if (id < WAS) {
        dx = x - was_x[id];
        dy = y - was_y[id];
        was_x[id] = x;
        was_y[id] = y;
        if (dx < -JUMP || dx > JUMP || dy < -JUMP || dy > JUMP)
            dx = dy = 0;
    }
    if (things == THINGS || y <= top - 56 || y >= top + VIEW_ROWS * 8 + 8)
        return;
    t->dx = dx;
    t->dy = dy;
    t->x = x;
    t->y = y;
    t->pic = pic;
    t->left = left;
    t->colour = colour;
    t->twice = 0;
    ++things;
}

static void scene_make(void)
{
    uint8_t n, state, t;
    const object_t *o;
    const rainbow_t *b;
    const item_t *i;

    things = 0;
    scene_top_was = scene_top;
    scene_top = view_top;
    for (n = object_last; n; n = o->prev) {
        o = &object[n - 1];
        if (!(o->flags & OBJ_SEEN) || n == star_object)
            continue;
        if (o->sprite == pictures_used + 1)
            continue;
        if (o->sprite == pictures_used) {
            t = things;
            o = &object[boss_object - 1];
            add(SCREEN_X(o->x), PIXELS(o->y), PIC_OBJECTS + boss_picture, o->flags & OBJ_LEFT, WHITE, n - 1);
            if (things != t)
                thing[t].twice = boss_wide;
            o = &object[n - 1];
            continue;
        }
        add(SCREEN_X(o->x), PIXELS(o->y), PIC_OBJECTS + o->sprite, o->flags & OBJ_LEFT, WHITE, n - 1);
    }
    if (object[star_object - 1].flags & OBJ_SEEN)
        for (n = 0; n < 6; ++n)
            add(SCREEN_X(star[n].x), PIXELS(star[n].y), PIC_OBJECTS + 16, 0, 6, WAS_STARS + n);
    for (n = bow_first; n; n = b->next) {
        b = &rainbow[n - 1];
        state = b->state & BOW_STATE;
        if (state == BOW_WAITS)
            continue;
        t = 3;
        if (state == BOW_OPENS)
            t = (b->time - 1) & 3;
        if (state == BOW_FLASHES && clock_passes & 1)
            continue;
        if (state == BOW_FALLS) {
            add((int16_t)(int8_t)b->x * 8, (int16_t)b->y * 8, PIC_SPARKS, 0, WHITE, WAS_BOWS + n - 1);
            continue;
        }
        add((int16_t)(int8_t)b->x * 8, (int16_t)b->y * 8, PIC_BOW + t + (b->state & BOW_LEFT ? 4 : 0), 0, 6, WAS_BOWS + n - 1);
    }
    for (n = item_first; n; n = i->next) {
        i = &item[n - 1];
        t = piece[(uint8_t)(FIRST_ITEM_CELL + 4 * (n - 1))];
        if (i->state != ITEM_NEW && t >= 0x13)
            add((int16_t)i->x * 8, (int16_t)i->y * 8, PIC_ITEMS + ((uint8_t)(t - 0x13) >> 2), 0, i->colour, WAS);
    }
}

void *do_life_start(void)
{
    life_start();
    scene_top = view_top;
    scene_make();
    return 0;
}

/* One pass, in the order of the original. */
void *do_pass(void)
{
    clock_step();
    goal_step();
    phase_step();
    view_step();
    births_step();
    marks_step();
    items_step();
    rainbows_step();
    objects_step();
    scene_make();
    return 0;
}
