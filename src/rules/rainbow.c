/* The rainbows: he makes them, they open, last, and break or fade. */
#include "rules.h"

#define WIDE            6
#define HIGH            4
#define APART           5
#define WHOLE_TIME      0x5E
#define FLASH_TIME      0x18
#define FADE_TIME       6
#define BREAKS_A_PASS   2
#define POINTS_BREAK    0
#define POINTS_BREAK_MORE 0x0E
#define PART_SIZE       14          /* x, y, then 3 by 2 cells */
#define CELLS(n)        ((n) * PER_RAINBOW + 1)

rainbow_t rainbow[RAINBOWS];
uint8_t bow_first, bow_last, bow_free, bow_count, bow_wait, bow_broken;
const uint8_t *arc_table, *side_table, *bow_parts, *bow_tiles;

static uint8_t breaks;             /* those that broke by themselves in this pass */

/* The original's, for 1, 2 and 3 in a row: how many there can be, and the passes to the next shot. The fast
 * kind has its own after those. */
#define MOST            0xC1C9
#define WAIT_TIME       0xC1CD

/* Puts a new one at the front of the list. Returns 0 when there is no room. */
static rainbow_t *take(void)
{
    uint8_t n = bow_free;
    rainbow_t *b;

    if (bow_count == RAINBOWS)
        return 0;
    b = &rainbow[n - 1];
    bow_free = b->next;
    b->next = bow_first;
    b->prev = 0;
    if (bow_first)
        rainbow[bow_first - 1].prev = n;
    else
        bow_last = n;
    bow_first = n;
    ++bow_count;
    return b;
}

static void give_back(uint8_t n)
{
    rainbow_t *b = &rainbow[n - 1];

    if (b->next)
        rainbow[b->next - 1].prev = b->prev;
    else
        bow_last = b->prev;
    if (b->prev)
        rainbow[b->prev - 1].next = b->next;
    else
        bow_first = b->next;
    b->next = bow_free;
    bow_free = n;
    --bow_count;
}

/* The time of one that breaks has the state that it had. */
void rainbow_break(uint8_t n)
{
    uint8_t was = rainbow[n].state;

    rainbow[n].time = was;
    rainbow[n].state = BOW_BREAKS;
    if ((was & 0x1F) == BOW_OPENS)
        bow_edge_off();
    if (hero.bonus & BONUS_BREAK_STARS && was & BOW_LAST) {
        stars_start(rainbow[n].x + (was & BOW_LEFT ? 0 : 5), rainbow[n].y + 3, 0);
        if (!--hero.stars)
            hero.bonus &= ~BONUS_BREAK_STARS;
    }
}

void rainbows_make(void)
{
    uint8_t row = (hero.gear & GEAR_MORE) + 1, left = hero.flags & FLAG_LEFT;
    uint8_t how = (left ? BOW_LEFT : 0) | (hero.gear & GEAR_FAST ? 0x80 : 0);
    uint8_t x = (uint8_t)(hero.x >> 8) + (left ? -6 : 3), y = (uint8_t)(hero.y >> 8) - 1;
    uint8_t n, i, top;
    rainbow_t *b = 0;

    if (bow_wait) {
        --bow_wait;
        return;
    }
    if (!keys.fire_new || bow_count + row > RAINBOWS)
        return;
    hidden_items();
    for (n = row; n; --n) {
        b = take();
        if (!b)
            break;
        b->x = x;
        b->y = y;
        b->state = how & BOW_LEFT;
        b->time = how;
        how += how & 0x80 ? 2 : 4;
        x += left ? -APART : APART;
    }
    if (b)
        b->state |= BOW_LAST;
    bow_wait = *orig(WAIT_TIME - 1 + row + (hero.gear & GEAR_FAST ? 4 : 0));
    top = *orig(MOST - 1 + row);
    /* too many: the oldest fade */
    if (bow_count <= top)
        return;
    i = bow_last;
    for (n = bow_count - top; n; --n) {
        b = &rainbow[i - 1];
        if ((b->state & BOW_STATE) < BOW_BREAKS) {
            b->state = (b->state & ~BOW_STATE) | BOW_FADES;
            b->time = FADE_TIME;
        }
        i = b->prev;
    }
}

/* One of the four parts that a rainbow opens in, from the side where he is. */
static void open_part(uint8_t n, uint8_t time)
{
    uint8_t part = time & 4 ? 3 - (time & 3) : time & 3;
    const uint8_t *p = bow_parts + part * PART_SIZE;

    layer_put(rainbow[n].x + p[0], rainbow[n].y + p[1], 3, 2, p + 2, CELLS(n));
}

/* Those that are near one that breaks break too. */
static void spread(uint8_t n)
{
    uint8_t i;
    int8_t dx, dy;

    for (i = bow_first; i; i = rainbow[i - 1].next) {
        dx = rainbow[n].x - rainbow[i - 1].x;
        dy = rainbow[n].y - rainbow[i - 1].y;
        if (dx < -5 || dx > 5 || dy < -4 || dy > 3 || (rainbow[i - 1].state & 0x0F) >= BOW_BREAKS)
            continue;
        rainbow_break(i - 1);
        ++bow_broken;
    }
}

static void step(uint8_t n)
{
    rainbow_t *b = &rainbow[n];
    uint8_t t;

    if ((b->state & BOW_STATE) == BOW_WAITS) {
        if (b->time & 0x3F) {
            --b->time;
            return;
        }
        sound(2);
        bow_edge(b->x, b->y, b->time);
        b->time = b->time >> 4 | b->time << 4;
        ++b->state;
    }
    switch (b->state & BOW_STATE) {
    case BOW_OPENS:
        t = b->time;
        if (t & 8)                  /* the fast kind: two parts in a pass */
            open_part(n, t++);
        b->time = t + 1;
        if (!(b->time & 3)) {
            b->time = WHOLE_TIME;
            ++b->state;
        }
        open_part(n, t);
        break;
    case BOW_WHOLE:
        if (!--b->time) {
            ++b->state;
            b->time = FLASH_TIME;
        }
        break;
    case BOW_FLASHES:
        if (!--b->time) {
            ++b->state;
            b->time = FADE_TIME;
        }
        break;
    case BOW_FADES:
        if (!--b->time) {
            layer_take(b->x, b->y, WIDE, HIGH, bow_tiles, CELLS(n));
            give_back(n + 1);
        }
        break;
    case BOW_BREAKS:
        if (breaks == BREAKS_A_PASS)
            break;
        ++breaks;
        ++bow_broken;
        spread(n);
        ++b->state;
        layer_take(b->x, b->y, WIDE, HIGH, bow_tiles, CELLS(n));
        items_free(b->x, b->y - 2, 6, 6);
        hurt(b->x, b->y - 3, 6, 7);
        score(hero.bonus & BONUS_BREAKS ? POINTS_BREAK_MORE : POINTS_BREAK);
        break;
    case BOW_FALLS:
        b->y += 2;
        items_free(b->x, b->y + 3, 6, 1);
        if (!(round_flags & ROUND_BOSS))
            hurt(b->x, b->y, 6, 4);
        break;
    }
}

void rainbows_step(void)
{
    uint8_t n, next;

    breaks = bow_broken = 0;
    for (n = bow_first; n; n = next) {
        next = rainbow[n - 1].next;
        if (in_view(rainbow[n - 1].y, HIGH)) {
            step(n - 1);
            continue;
        }
        if ((rainbow[n - 1].state & BOW_STATE) != BOW_FALLS)
            layer_take(rainbow[n - 1].x, rainbow[n - 1].y, WIDE, HIGH, bow_tiles, CELLS(n - 1));
        give_back(n);
    }
}
