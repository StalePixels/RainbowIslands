/* The map around a thing, and the layer of rainbows and items over it. */
#include "level.h"

#ifndef __SDCC
uint8_t map[MAP_ROWS][32], layer[32][32], under[256], above[256], piece[256];
#endif
uint8_t solid, view_top;
uint8_t slow_tick, round_flags;

/* The island and the round, for all banks. */
uint8_t *births, *counters;
uint8_t round_number, lives, lives_given, crystals, big_crystals, continues_deeper;
const uint8_t *item_looks;
uint8_t tile_colour[128], digits[8], best_digits[8], *round_list;
uint16_t map_rows, island_scripts;

/* A cell. x can be some cells outside: it is then at the other side, one row up or down. */
#ifndef __SDCC
uint8_t *map_at(uint8_t x, uint8_t y)
{
    return (uint8_t *)map + ((uint16_t)(y * 32 + (int8_t)x) % (MAP_ROWS * 32));
}
#endif

uint8_t *layer_at(uint8_t x, uint8_t y)
{
    return (uint8_t *)layer + ((uint16_t)(y * 32 + (int8_t)x) & 0x3FF);
}

/* Bits of the n cells to the right from x, y: 1 is solid. The first is the highest bit. */
uint8_t solid_across(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t bits = 0;

    for (; n; --n)
        bits = bits << 1 | ((*map_at(x++, y) & 0x7F) >= solid);
    return bits;
}

/* The same for the n cells downwards. */
uint8_t solid_down(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t bits = 0;

    for (; n; --n)
        bits = bits << 1 | ((*map_at(x, y++) & 0x7F) >= solid);
    return bits;
}

/* Is a thing of h rows at y in view, or near it? What is not is taken away. */
uint8_t in_view(uint8_t y, uint8_t h)
{
    uint8_t top = view_top < 6 ? 0 : view_top - 6;

    return y > top && y - top + h < 0x20;
}

/* Leaves out the columns that are outside the screen. Returns 0 when none is left. */
static uint8_t clip(int8_t *x, uint8_t *w, const uint8_t **cells)
{
    int8_t first = *x < 0 ? -*x : 0, end = *x + *w > 32 ? 32 - *x : *w;

    if (first >= end)
        return 0;
    *cells += 2 * first;
    *x += first;
    *w = end - first;
    return 1;
}

/* cells has two bytes for each cell: what it shows, and its number less base.
 * 0xFF is a hole. A new cell goes on top of those that are there. */
void layer_put(int8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *cells, uint8_t base)
{
    uint8_t row = 2 * w, i, n, *top;

    if (!clip(&x, &w, &cells))
        return;
    for (; h; --h, ++y, cells += row) {
        for (i = 0; i < w; ++i) {
            if (cells[2 * i] == 0xFF)
                continue;
            n = base + cells[2 * i + 1];
            top = &layer[y & 31][x + i];
            piece[n] = cells[2 * i];
            under[n] = *top;
            above[n] = 0;
            above[*top] = n;
            *top = n;
        }
    }
}

void layer_take(int8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *cells, uint8_t base)
{
    uint8_t row = 2 * w, i, n;

    if (!clip(&x, &w, &cells))
        return;
    for (; h; --h, ++y, cells += row) {
        for (i = 0; i < w; ++i) {
            n = base + cells[2 * i + 1];
            if (cells[2 * i] == 0xFF || !piece[n])
                continue;
            above[under[n]] = above[n];
            if (above[n])
                under[above[n]] = under[n];
            else
                layer[y & 31][x + i] = under[n];
            piece[n] = 0;
        }
    }
}
