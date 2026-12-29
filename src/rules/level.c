/* Takes an island's file apart and unpacks its maps. docs/map.md has the form of both. */
#include "level.h"

#define TILE_COLOURS    0x10
#define FIRST_SOLID     0x90
#define PARTS           0x91
#define EMPTY           0xFF
#define WIDE            32
#define BACKGROUND      1

const uint8_t *island_file;

static const uint8_t *head;             /* the map's header */
static uint16_t part_at[7];             /* tiles, scripts, rounds 1 to 4, and their end */

/* An entry of the dictionary is two codes, and where the second goes. */
#define ENTRIES         370
#ifdef __SDCC                           /* in the work page, after the loader's canvas */
#define first       ((uint16_t *)0x5900)
#define second      ((uint16_t *)0x5900 + ENTRIES)
#else
static uint16_t first[ENTRIES], second[ENTRIES];
#endif
#define BELOW           0x8000

/* --- bits, the highest first --- */

static const uint8_t *bits_at;
static uint8_t bits_left, bits_now;

static void bits_open(const uint8_t *p)
{
    bits_at = p;
    bits_left = 0;
}

static uint8_t bits(uint8_t n)
{
    uint8_t v = 0;

    while (n--) {
        if (!bits_left) {
            bits_now = *bits_at++;
            bits_left = 8;
        }
        v = v << 1 | bits_now >> 7;
        bits_now <<= 1;
        --bits_left;
    }
    return v;
}

static uint16_t code(void)
{
    uint8_t high = bits(3);

    return (uint16_t)high << 8 | bits(8);
}

static uint16_t big(uint8_t at)
{
    return (uint16_t)head[at] << 8 | head[at + 1];
}

static void dictionary_open(void)
{
    uint8_t groups = head[1], how = head[3], g;
    uint16_t count = big(2 * groups + 4) - 0xFF, i = 0, end;

    bits_open(head + big(28));
    for (i = 0; i < count; ++i) {
        first[i] = code();
        second[i] = code();
    }
    i = 0;
    for (g = 0; g <= groups; ++g, how >>= 1) {
        end = big(2 * g + 4) - 0xFF;
        for (; i < end && i < count; ++i)
            if (how & 1)
                second[i] |= BELOW;
    }
}

void island_open(void)
{
    const uint8_t *p = island_file + PARTS;
    uint8_t *to = births;
    uint8_t i;
    uint16_t n;

    for (i = 0; i < 128; ++i)
        tile_colour[i] = island_file[TILE_COLOURS + i];
    solid = island_file[FIRST_SOLID];
    for (i = 0; i < 6; ++i) {
        part_at[i] = (uint16_t)(to - births) + BIRTHS_AT;
        for (n = island_file[2 * i] | (uint16_t)island_file[2 * i + 1] << 8; n; --n)
            *to++ = *p++;
    }
    part_at[6] = (uint16_t)(to - births) + BIRTHS_AT;
    island_scripts = part_at[1];
    head = p;
    dictionary_open();
}

uint16_t map_sprites(void)
{
    return (uint16_t)(head - island_file) + big(30) + 1 + ISLAND_AT;
}

void map_open(uint8_t r)
{
    round_list = births + (part_at[2 + r] - BIRTHS_AT);
    map_rows = head[0x21 + 2 * r];
    bits_open(head + big(20 + 2 * r));
}

/* Puts what a code stands for in the first empty cell from p on. */
static void put(uint8_t *p, uint16_t c)
{
    uint16_t s;

    while (c >= 0x100) {
        c -= 0x100;
        s = second[c];
        put(p, first[c]);
        if (s & BELOW)
            do
                p += WIDE;
            while (*p != EMPTY);
        else
            do
                ++p;
            while (*p != EMPTY);
        c = s & ~BELOW;
    }
    *p = (uint8_t)c;
}

void map_unpack(uint8_t *to)
{
    uint8_t *p, *end = to + 256 * WIDE;

    for (p = to; p < end; ++p)
        *p = EMPTY;
    p = end - map_rows * WIDE;
    while (p < end) {
        if (!bits(1)) {
            p += bits(8);
            continue;
        }
        put(p, bits(1) ? code() : bits(8));
        ++p;
    }
    for (p = to; p < end; ++p)
        if (*p == EMPTY)
            *p = BACKGROUND;
}
