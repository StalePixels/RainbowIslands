/* Reads the original from the card, unpacks it, and makes sprite patterns of its pictures. */
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "rules/level.h"
#include "game/pages.h"
#include "game/disk_layout.h"
#include "game/machine.h"
#include "game/scene.h"
#include "load.h"
#include "view/ramps.h"
#include "paint.h"

#define COMMON          22
#define SPRITE_TABLE    0xD5FA
#define SPARKS          0xC1FA
#define ISLAND_SPRITES  0x97C0
#define BLACK           1
#define INK             2
#define TILE_BYTES      128
#define SHADED_AT       0x6000

/* A picture, one byte for each pixel. */
#define CANVAS_WIDE     48
#define CANVAS_BYTES    (CANVAS_WIDE * 48)
#ifdef __SDCC                       /* in the work page */
#define canvas      ((uint8_t *)0x5000)
#else
static uint8_t canvas[CANVAS_BYTES];
#endif
static uint16_t tiles_used, tiles_common;
static const uint8_t *island_boxes;

/* --- from the card --- */

static uint8_t disk_read(uint16_t sector, uint8_t count, uint8_t page)
{
    uint16_t to = 0;
    uint8_t n;

    while (count) {
        n = TRACK_SECTORS - sector % TRACK_SECTORS;     /* the rest of this track */
        if (n > count)
            n = count;
        request.file = 0;
        request.pos = sector_offset(sector);
        request.len = n * SECTOR_SIZE;
        request.page = page + (uint8_t)(to >> 13);
        request.off = to & 0x1FFF;
        if (sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK))
            return 1;
        to += n * SECTOR_SIZE;
        sector += n;
        count -= n;
    }
    return 0;
}

static uint16_t from, to;

static uint8_t packed_next(void)
{
    uint8_t b = sp_peek(from & 0x1FFF, PAGE_PACKED + (uint8_t)(from >> 13));

    ++from;
    return b;
}

static void unpacked_put(uint8_t b)
{
    sp_poke(to & 0x1FFF, b, PAGE_ORIG + (uint8_t)(to >> 13));
    ++to;
}

void *load_all(void)
{
    uint8_t n;

    if (disk_read(PROGRAM_SECTOR, PROGRAM_SECTORS, PAGE_PACKED))
        return (void *)1;
    for (n = 0; n < FILES; ++n)
        if (disk_read(FILES_SECTOR + n * FILE_SECTORS, FILE_SECTORS, PAGE_ISLANDS + n))
            return (void *)1;
    from = PACKED_AT - PROGRAM_AT;
    to = UNPACKED_AT;
    unpack(packed_next, unpacked_put);
    return 0;
}

/* --- pictures --- */

static void canvas_clear(void)
{
    uint16_t n;

    for (n = 0; n < CANVAS_BYTES; ++n)
        canvas[n] = 0;
}

static uint8_t mirrored(uint8_t b)
{
    uint8_t i, v = 0;

    for (i = 0; i < 8; ++i, b >>= 1)
        v = v << 1 | (b & 1);
    return v;
}

/* 8 pixels: where keep is clear there is something, and where ink is set it is white. */
static void eight(uint8_t x, uint8_t y, uint8_t keep, uint8_t ink)
{
    uint8_t *p = canvas + (uint16_t)y * CANVAS_WIDE + x, i;

    for (i = 0; i < 8; ++i, ++p, keep <<= 1, ink <<= 1) {
        if (ink & 0x80)
            *p = INK;
        else if (!(keep & 0x80))
            *p = BLACK;
    }
}

/* --- colours: tools/art/paint.py has the how and why --- */

#define LIGHTEST        2           /* in a ramp: shadow, body, light */
#define FIRST_RAMP      3
#define FOR_BLACK       0x80
#define OTHER(p, v)     ((uint8_t)(*(p) & 15) != (v))

/* What is painted goes in the high half of a pixel: the low half still says what it was. */
static void canvas_done(void)
{
    uint8_t *p = canvas;
    uint16_t n;

    for (n = CANVAS_BYTES; n; --n, ++p)
        *p >>= 4;
}

/* The shade at p: light when more of its edges are above and at the left than on the other sides.
 * The canvas has a free row and column on each side but the first: there is an edge there. */
static uint8_t shade_at(const uint8_t *p, uint8_t x, uint8_t y, uint8_t v)
{
    int8_t light = 0;

    if (!y || OTHER(p - CANVAS_WIDE, v))
        ++light;
    if (!x || OTHER(p - 1, v))
        ++light;
    if (y == 47 || OTHER(p + CANVAS_WIDE, v))
        --light;
    if (x == CANVAS_WIDE - 1 || OTHER(p + 1, v))
        --light;
    return light > 0 ? 2 : light < 0 ? 0 : 1;
}

static uint8_t inside(const uint8_t *p, uint8_t x, uint8_t y)
{
    return x && y && !OTHER(p - 1, BLACK) && !OTHER(p + 1, BLACK) && !OTHER(p - CANVAS_WIDE, BLACK) && !OTHER(p + CANVAS_WIDE, BLACK);
}

/* Paints picture n with its boxes. Returns its palette. */
static uint8_t figure_paint(uint8_t n)
{
    const uint8_t *look = island_boxes, *b;
    uint8_t *p = canvas, x, y, v, k, boxes, to;

    while (*look != n) {
        if (*look == 0xFF)
            return 7;
        look += 3 + 5 * look[2];
    }
    boxes = look[2];
    for (y = 0; y < 48; ++y) {
        for (x = 0; x < CANVAS_WIDE; ++x, ++p) {
            v = *p;
            if (!v)
                continue;
            to = 1;
            if (v == INK || inside(p, x, y)) {
                for (k = boxes, b = look + 3; k; --k, b += 5) {
                    if ((b[4] & FOR_BLACK) != (v == INK ? 0 : FOR_BLACK) || x < b[0] || y < b[1] || x >= b[2] || y >= b[3])
                        continue;
                    to = (b[4] & 15) + shade_at(p, x, y, v);
                    break;
                }
            }
            *p = v | to << 4;
        }
    }
    canvas_done();
    return look[1];
}

/* An item: one ramp, and a dark line around it. */
static void item_paint(void)
{
    uint8_t *p = canvas, x, y;

    for (y = 0; y < 16; ++y, p += CANVAS_WIDE - 16) {
        for (x = 0; x < 16; ++x, ++p) {
            if (*p)
                *p |= (FIRST_RAMP + shade_at(p, x, y, INK)) << 4;
            else if ((x && !OTHER(p - 1, INK)) || !OTHER(p + 1, INK) || (y && !OTHER(p - CANVAS_WIDE, INK)) || !OTHER(p + CANVAS_WIDE, INK))
                *p = 1 << 4;
        }
    }
    /* the line right of column 15 and under row 15 is not in the picture */
    canvas_done();
}

/* The sparks: all light. */
static void item_sparks(void)
{
    uint8_t *p = canvas;
    uint16_t n;

    for (n = CANVAS_BYTES; n; --n, ++p)
        if (*p)
            *p = FIRST_RAMP + LIGHTEST;
}

/* A rainbow: its stripes are rings around the middle of its foot. The canvas keeps the parts that
 * are there already, so this paints from the shape each time. */
#define RINGS           7
#define MIDDLE_X        24
#define FOOT_Y          32

static void rainbow_paint(void)
{
    /* the least square of a radius. WORKAROUND(z88dk #3217): rings[k] warns in a bank */
    static const uint16_t rings[RINGS] = { 488, 412, 339, 276, 216, 166, 0 };
    const uint16_t *ring;
    uint8_t *p = canvas, x, y, k, dx, dy;
    uint16_t square;

    for (y = 0; y < 32; ++y) {
        dy = (uint8_t)(3 * (FOOT_Y - y)) >> 2;      /* it is 32 high and 24 wide to each side */
        for (x = 0; x < CANVAS_WIDE; ++x, ++p) {
            /* the original has holes of one pixel for its pattern: they are filled */
            if (!*p && !(x && x < CANVAS_WIDE - 1 && p[-1] && p[1]))
                continue;
            dx = x < MIDDLE_X ? MIDDLE_X - x : x - MIDDLE_X + 1;
            square = (uint16_t)dx * dx + (uint16_t)dy * dy;
            ring = rings;
            for (k = 0; square < *ring; ++k)
                ++ring;
            *p = FIRST_RAMP + k;
        }
    }
}

/* Cuts the canvas into patterns. */
static void picture_keep(uint8_t n, uint8_t width, uint8_t height, uint8_t shown, uint8_t palette)
{
    picture_t *q = &picture[n];
    uint8_t tx, ty, x, y;
    uint8_t *p;
    uint16_t at;

    q->tile = tiles_used;
    q->wide = (width + 15) >> 4;
    q->high = (height + 15) >> 4;
    q->shown = shown;
    q->palette = palette;
    for (ty = 0; ty < q->high; ++ty) {
        for (tx = 0; tx < q->wide; ++tx) {
            at = (tiles_used & 63) * TILE_BYTES;
            for (y = 0; y < 16; ++y) {
                p = canvas + (uint16_t)(ty * 16 + y) * CANVAS_WIDE + tx * 16;
                for (x = 0; x < 8; ++x, p += 2)
                    sp_poke(at++, p[0] << 4 | p[1], PAGE_TILES + (uint8_t)(tiles_used >> 6));
            }
            ++tiles_used;
        }
    }
}

/* A sprite of the program: its odd rows are mirrored whole. */
static void common_sprite(uint8_t n)
{
    uint16_t a = SPRITE_TABLE + 2 * n;
    uint8_t w = 3, h = 24, x, y, k, v;

    a = orig_byte(a) | (uint16_t)orig_byte(a + 1) << 8;
    if (n >= 8 && n < 16)
        w = 2, h = 16;
    else if (n >= 18)
        h = 18;
    else if (n >= 16)
        h = 16;
    canvas_clear();
    for (y = 0; y < h; ++y) {
        for (x = 0; x < w; ++x) {
            k = orig_byte(a++);
            v = orig_byte(a++);
            if (y & 1)
                eight((w - 1 - x) * 8, y, mirrored(k), mirrored(v));
            else
                eight(x * 8, y, k, v);
        }
    }
    picture_keep(n, w * 8, h, (w - 1) * 8, figure_paint(n));
}

static void rainbow_part(const uint8_t *p)
{
    uint8_t x, y, i, c;
    int8_t cx = (int8_t)p[0], cy = (int8_t)p[1];
    uint16_t a;

    p += 2;
    for (y = 0; y < 2; ++y) {
        for (x = 0; x < 3; ++x, p += 2) {
            c = p[0];
            if (c == 0xFF)
                continue;
            a = 0xF600 + 16 * (c - 1);
            for (i = 0; i < 8; ++i, a += 2)
                eight((cx + x) * 8, (cy + y) * 8 + i, orig_byte(a), orig_byte(a + 1));
        }
    }
}

static void common_pictures(void)
{
    uint8_t n, i, left;
    static uint8_t parts[56];
    uint16_t a;

    tiles_used = 0;
    for (n = 0; n < COMMON; ++n)
        common_sprite(n);
    for (n = 0; n < sizeof parts; ++n)
        parts[n] = orig_byte(0x6896 + n);
    for (left = 0; left < 2; ++left) {
        canvas_clear();
        for (n = 0; n < 4; ++n) {
            rainbow_part(parts + 14 * (left ? 3 - n : n));
            rainbow_paint();
            picture_keep(PIC_BOW + n + 4 * left, 48, 32, 48, PAINT_BOW);
        }
    }
    /* the sparks: 6 by 4 cells, a cell after the other, and nothing black */
    canvas_clear();
    a = SPARKS;
    for (n = 0; n < 24; ++n)
        for (i = 0; i < 8; ++i)
            eight((n % 6) * 8, (n / 6) * 8 + i, 0xFF, orig_byte(a++));
    item_sparks();
    picture_keep(PIC_SPARKS, 48, 32, 48, BY_THING);
    for (n = 0; n < PICTURES - PIC_ITEMS; ++n) {
        canvas_clear();
        a = 0xF700 + 8 * (0x12 + 4 * n);
        for (i = 0; i < 32; ++i)
            eight(i & 8, (i >> 4) * 8 + (i & 7), 0xFF, orig_byte(a++));
        item_paint();
        picture_keep(PIC_ITEMS + n, 16, 16, 16, BY_THING);
    }
    tiles_common = tiles_used;
}

static uint8_t island_page;

static uint8_t file_byte(uint16_t a)
{
    return sp_peek(a - ISLAND_SPRITES, island_page);
}

/* An island's sprites: the original gives a number to each copy that it moves by some pixels. */
static void island_pictures(uint16_t list)
{
    uint8_t n = COMMON, w, h, shifts, x, y, k;
    uint16_t a;

    tiles_used = tiles_common;
    for (; (w = file_byte(list)) != 0xFF; list += 5) {
        h = file_byte(list + 1);
        a = file_byte(list + 2) | (uint16_t)file_byte(list + 3) << 8;
        shifts = file_byte(list + 4);
        canvas_clear();
        for (y = 0; y < h; ++y)
            for (x = 0; x < w; ++x, a += 2)
                eight(x * 8, y, file_byte(a), file_byte(a + 1));
        k = n;
        for (; shifts; shifts <<= 1) {
            if (!(shifts & 0x80))
                continue;
            if (n == k)
                picture_keep(n, w * 8, h, (w - 1) * 8, figure_paint(n));
            else
                picture[n] = picture[k];
            ++n;
        }
    }
    pictures_used = n;
}

/* --- the tiles in colour --- */

/* What each pixel of a tile is made of: a colour of the Spectrum.
 * WORKAROUND(z88dk #3217): the plain form is the array alone, which warns in a bank. */
static uint8_t grid_body[64];
static uint8_t *grid = grid_body;

/* 1 when the pixel at x, y is of another material. The edge of the tile does not count. */
static uint8_t edge(uint8_t x, uint8_t y, uint8_t c)
{
    return !((x | y) & 0xF8) && grid[y * 8 + x] != c;
}

/* The light comes from above and the left: an edge there shines, and one below or at the right is
 * dark. So the picture stays the original's, and only gets its depth from us. */
static void tiles_shade(void)
{
    uint8_t t, i, x, y, c, ink, paper, sky = tile_colour[1] >> 3 & 7, bits, shade, plain;
    const uint8_t *from = births;
    uint8_t *to = (uint8_t *)SHADED_AT;

    ZXN_WRITE_MMU3(PAGE_SHADED);
    for (t = 0; t < 128; ++t) {
        ink = tile_colour[t] & 7;
        paper = tile_colour[t] >> 3 & 7;
        plain = 1;
        for (i = y = 0; y < 8; ++y) {
            bits = *from++;
            if (bits && bits != 0xFF)
                plain = 0;
            for (x = 0; x < 8; ++x, ++i, bits <<= 1) {
                grid[i] = bits & 0x80 ? ink : paper;
                if (grid[i] != grid[0])
                    plain = 0;
            }
        }
        for (i = y = 0; y < 8; ++y) {
            for (x = 0; x < 8; ++x, ++i) {
                c = grid[i];
                if (c == sky) {
                    *to++ = SKY;
                    continue;
                }
                bits = edge(x, y - 1, c) + edge(x - 1, y, c);
                shade = 2 + bits;
                bits = edge(x, y + 1, c) + edge(x + 1, y, c);
                shade -= bits;
                if (shade == 2 && !plain && y < 3)
                    ++shade;
                *to++ = SHADE(c, shade);
            }
        }
    }
}

void *load_island(void)
{
    const uint8_t *const *b;
    const uint16_t *const *c;
    const uint16_t *from;
    uint16_t *to;
    uint8_t n;

    ZXN_WRITE_MMU2(PAGE_WORK);
    island_page = PAGE_ISLANDS + (round_number >> 2);
    n = round_number >> 2;
    b = paint_boxes;
    c = paint_colours;
    while (n--)
        ++b, ++c;
    island_boxes = *b;
    if (!tiles_common)
        common_pictures();
    ZXN_WRITE_MMU1(PAGE_ORIG + 4);
    ZXN_WRITE_MMU3(island_page);
    island_file = (const uint8_t *)0x6000;
    island_open();
    island_pictures(map_sprites());
    tiles_shade();
    /* the canvas is free now */
    from = *c;
    to = (uint16_t *)PALETTES_AT;
    n = 0;
    do
        *to++ = *from++;
    while (++n);
    return 0;
}

void *load_round(void)
{
    ZXN_WRITE_MMU2(PAGE_WORK);
    ZXN_WRITE_MMU0(PAGE_MAP);
    ZXN_WRITE_MMU1(PAGE_ORIG + 4);
    ZXN_WRITE_MMU3(island_page);
    map_open(round_number & 3);
    map_unpack((uint8_t *)0);
    return 0;
}
