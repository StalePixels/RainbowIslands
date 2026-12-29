/* Items: hidden ones that a rainbow uncovers, those that enemies leave, and how he takes them. */
#include "rules.h"

#define SPARKLE         0xB3        /* pieces from here on are not an item yet, or not any more */
#define FIRST_PIECE     0x13
#define AT_ONCE         4           /* how many go in one pass */
#define POINTS_LATE     0x28        /* what a plain item counts as when the round is over */
#define CELLS(n)        (FIRST_ITEM_CELL + 4 * (n))
#define NONE            0xFF

item_t item[ITEMS];
uint8_t item_first, item_last, item_free, item_count, items_all_go, item_next_plain, item_fixed;
uint8_t taken_x, taken_y, *hidden_at;

/* 2 by 2 cells: piece and cell number. */
static uint8_t tiles[8] = { 0, 0, 0, 1, 0, 2, 0, 3 };

item_t *item_make(uint8_t kind, uint8_t time, uint8_t x, uint8_t y, uint16_t birth)
{
    uint8_t n = item_free;
    item_t *i;

    if (item_count == ITEMS)
        return 0;
    i = &item[n - 1];
    item_free = i->next;
    i->next = item_first;
    i->prev = 0;
    if (item_first)
        item[item_first - 1].prev = n;
    else
        item_last = n;
    item_first = n;
    ++item_count;
    i->state = ITEM_NEW;
    i->x = x > 30 ? 30 : x;
    i->y = y;
    i->time = time;
    i->birth = birth;
    i->kind = kind;
    i->colour = item_looks[2 * kind + 1];
    return i;
}

/* mark: what stays with its place in the list of births. */
static void item_drop(uint8_t n, uint8_t mark)
{
    item_t *i = &item[n - 1];
    uint8_t *place;

    if (i->birth) {
        place = &births[i->birth - BIRTHS_AT];
        *place = mark ? *place | mark : *place & ~BIRTH_ALIVE;
    }
    layer_take((int8_t)i->x, i->y, 2, 2, tiles, CELLS(n - 1));
    if (i->next)
        item[i->next - 1].prev = i->prev;
    else
        item_last = i->prev;
    if (i->prev)
        item[i->prev - 1].next = i->next;
    else
        item_first = i->next;
    i->next = item_free;
    item_free = n;
    --item_count;
}

static uint8_t look(const item_t *i)
{
    return FIRST_PIECE + 4 * item_looks[2 * i->kind];
}

static void show(uint8_t n, uint8_t first)
{
    uint8_t c;

    for (c = 0; c < 4; ++c)
        piece[(uint8_t)(CELLS(n) + c)] = first + c;
}

static void put(uint8_t n, uint8_t first)
{
    uint8_t c;

    for (c = 0; c < 4; ++c)
        tiles[2 * c] = first + c;
    layer_put((int8_t)item[n].x, item[n].y, 2, 2, tiles, CELLS(n));
    ++item[n].state;
}

/* Makes everything of an item in the area fall to him. */
void items_free(int8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t cell;
    int8_t c, end = x + w;

    for (; h; --h, ++y) {
        for (c = x < 0 ? 0 : x; c < end && c < 32; ++c) {
            for (cell = layer[y & 31][c]; cell; cell = under[cell]) {
                if (cell >= FIRST_ITEM_CELL && piece[cell] < SPARKLE)
                    item[(uint8_t)(cell - FIRST_ITEM_CELL) >> 2].state = ITEM_TAKEN;
            }
        }
    }
}

void items_step(void)
{
    uint8_t n, next, t, busy = 0;
    item_t *i;

    for (n = item_first; n; n = next) {
        i = &item[n - 1];
        next = i->next;
        if (!in_view(i->y, 2)) {
            item_drop(n, 0);
            continue;
        }
        switch (i->state) {
        case ITEM_NEW:
            put(n - 1, look(i));
            break;
        case ITEM_LIES:
            if (!items_all_go) {
                if (i->time && (!slow_tick || --i->time))
                    break;
                if (busy >= AT_ONCE)
                    break;
                ++busy;
            }
            i->state = ITEM_GOES;
            i->time = 0;
            break;
        case ITEM_GOES:
            t = i->time++;
            if (t == 12)
                item_drop(n, BIRTH_GONE);
            else if (!(t & 3))
                show(n - 1, SPARKLE + t);
            break;
        case ITEM_TAKEN:
            t = i->kind;
            taken_x = i->x;
            taken_y = i->y;
            if (t < FIRST_CRYSTAL)
                score((round_flags & ROUND_GOAL ? POINTS_LATE : t) >> 1);
            else
                special(t);
            item_drop(n, BIRTH_GONE);
            break;
        case ITEM_HIDDEN:
            if (i->time) {
                --i->time;
            } else if (!busy) {
                ++busy;
                put(n - 1, SPARKLE);
            }
            break;
        case ITEM_APPEARS:
            t = i->time++;
            if (t == 6) {
                i->state = ITEM_LIES;
                i->time = 20;
                show(n - 1, look(i));
            } else if (!(t & 1)) {
                show(n - 1, SPARKLE + 2 * t);
            }
            break;
        }
    }
    items_all_go = 0;
}

/* Finds the first entry for a row in a list with the lowest row first, from *at on.
 * Leaves *at near it. Returns 0 when the row has none. */
uint8_t births_find(uint8_t **at, uint8_t row)
{
    uint8_t *p = *at;

    if (row == 0 || row == NONE)
        return 0;
    if (row >= *p) {
        while (*p != NONE && *p < row)
            p -= 3;
        if (*p != row) {
            *at = p;
            return 0;
        }
        while (*p == row)
            p -= 3;
        *at = p + 3;
        return 1;
    }
    while (*p && *p > row)
        p += 3;
    *at = p;
    return *p == row;
}

/* A row of hidden items, in the columns from first to end - 1. */
static void uncover(uint8_t *entry, uint8_t first, uint8_t end)
{
    uint8_t x = entry[1], count = entry[2] & 0x0F, gap = entry[2] >> 4, kind;
    item_t *i;

    if (x & BIRTH_GONE)
        return;
    do {
        if (x >= first && x < end) {
            kind = item_fixed;
            if (!kind) {
                kind = item_next_plain;
                item_next_plain = kind == FIRST_CRYSTAL - 1 ? 0 : kind + 1;
            }
            i = item_make(kind, 4, x, entry[0], (uint16_t)(entry + 1 - births) + BIRTHS_AT);
            if (i) {
                i->state = ITEM_HIDDEN;
                entry[1] |= BIRTH_GONE;
            }
        }
        x += gap;
        count = (count - 1) & 0x0F;
    } while (count);
}

void hidden_items(void)
{
    uint8_t row = (uint8_t)(hero.y >> 8) + 1, first = (uint8_t)(hero.x >> 8) + 3, reach, t;
    int8_t end;

    if (round_flags & ROUND_ENDS)
        return;
    reach = 5 * ((hero.gear & GEAR_MORE) + 1);
    if (hero.flags & FLAG_LEFT) {
        first -= 3;
        end = first - reach;
    } else {
        end = first + reach;
    }
    if (end < 0)
        end = 0;
    if (end >= 32)
        end = 31;
    t = end;
    if (t < first) {
        t = first;
        first = end;
    }
    if (births_find(&hidden_at, row)) {
        uint8_t *p = hidden_at;

        for (; *p == row; p += 3)
            uncover(p, first, t);
        hidden_at = p;
    }
}
