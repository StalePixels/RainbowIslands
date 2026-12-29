/* The view: the map on Layer 2, which the hardware scrolls, and all things as sprites. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>

#include "sprite/sprite.h"
#include "spooge.h"
#include "rules/level.h"
#include "game/pages.h"
#include "game/machine.h"
#include "game/scene.h"
#include "text.h"
#include "front.h"
#include "ramps.h"
#include "send.h"

#define TOP             16          /* the first line of the view on the screen */
#define VIEW_LINES      160
#define RING            24          /* rows of the map that Layer 2 has at a time */
#define SPRITES         128
#define SLOTS           128         /* patterns in the hardware */
#define FREE            0xFFFF
#define L2_AT           0x6000

/* Colours from entry `first` on. select is NextReg 0x43: which palette, and which one shows. */
static void palette_set(uint8_t select, uint8_t first, const uint8_t *c, uint8_t n)
{
    ZXN_NEXTREGA(0x43, select);
    ZXN_NEXTREGA(0x40, first);
    for (; n; --n)
        ZXN_NEXTREGA(0x41, *c++);
}

/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a 16K
 * bank, so each has a pointer to it. The plain form is the array alone. */
static uint16_t tile_body[SLOTS];
static uint8_t used_body[SLOTS], slot_body[TILES], row_body[RING];
static uint16_t *tile_in = tile_body;
static uint8_t *used = used_body, *slot_of = slot_body;
static uint8_t *row_in = row_body;  /* the row of the map in each row of Layer 2 */
static uint8_t stamp, next_slot, sprites_shown;

#define SHADED_AT       0x2000

/* A tile of 8 by 8 bytes to a place on Layer 2, whose lines are 256 bytes. */
static void tile_copy(const uint8_t *from, uint8_t *to) __naked __z88dk_callee __preserves_regs(iyl, iyh)
{
    (void)from, (void)to;
    /* the same in C:
     *     for (y = 0; y < 8; ++y, to += 248)
     *         for (x = 0; x < 8; ++x)
     *             *to++ = *from++;
     */
    __asm
    pop bc                      ; return address
    pop hl                      ; from
    pop de                      ; to
    push bc
    ld a, 8
tile_copy_line:
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    add de, 248
    dec a
    jr nz, tile_copy_line
    ret
    __endasm;
}

/* Copies the tiles of a row. PAGE_SHADED is at SHADED_AT, and the map at 0. */
static void row_draw(uint8_t row)
{
    const uint8_t *cell = map_at(0, row), *t;
    uint8_t place = row % RING, x, *p;

    row_in[place] = row;
    ZXN_WRITE_MMU3(SPO_PAGE_L2 + (place >> 2));
    for (x = 0; x < 32; ++x) {
        t = (const uint8_t *)SHADED_AT + (uint16_t)(*cell++ & 0x7F) * 64;
        p = (uint8_t *)L2_AT + ((uint16_t)(place & 3) << 11) + x * 8;
        tile_copy(t, p);
    }
}

/* Draws the rows in view that Layer 2 does not have, and one more on each side. */
static void rows_fresh(void)
{
    uint8_t i, row = scene_top - 1;

    ZXN_WRITE_MMU0(PAGE_MAP);
    ZXN_WRITE_MMU1(PAGE_SHADED);
    if (rows_old) {
        rows_old = 0;
        row_in[(row_old - 1) % RING] = row_in[row_old % RING] = 0;
    }
    if (scene_top_was < scene_top)      /* the row that goes out of view still shows */
        --row;
    /* under row 255 there is nothing: 0 would take the place of a row in view */
    for (i = 0; i < 23 && (row || !scene_top); ++i, ++row)
        if (row_in[row % RING] != row)
            row_draw(row);
}

/* The slot of a pattern. Loads it when it is not there. */
static uint8_t slot(uint16_t t)
{
    uint8_t s = slot_of[t], n;

    if (s < SLOTS && tile_in[s] == t) {
        used[s] = stamp;
        return s;
    }
    for (n = SLOTS; n; --n) {
        s = next_slot;
        next_slot = (next_slot + 1) & (SLOTS - 1);
        /* not one that shows, nor one of a picture that waits */
        if ((uint8_t)(stamp - used[s]) > SENDS)
            break;
    }
    tile_in[s] = t;
    slot_of[t] = s;
    used[s] = stamp;
    ZXN_WRITE_MMU3(PAGE_TILES + (uint8_t)(t >> 6));
    intrinsic_di();             /* the interrupt uses the same port to choose a sprite */
    sp_spr_4bpp_pattern_upload(s, 1, (const uint8_t *)L2_AT + (t & 63) * 128);
    intrinsic_ei();
    return s;
}

#define SENDS_AT        0x2000

static uint8_t *send_at;            /* where the next sprite goes */

static void sprite_put(int16_t x, int16_t y, uint8_t pattern, uint8_t left, uint8_t colour, uint8_t twice)
{
    uint8_t *p = send_at;

    *p++ = (uint8_t)x;
    *p++ = (uint8_t)y;
    *p++ = colour << 4 | (left ? 0x08 : 0) | ((x >> 8) & 1);
    *p++ = 0xC0 | pattern >> 1;
    *p++ = 0x80 | (pattern & 1) << 6 | (twice ? 0x0A : 0);
    send_at = p;
}

/* A hidden sprite keeps bit 6 of its fourth byte: it has five. */
static void sprite_hide(void)
{
    uint8_t *p = send_at;

    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0x40;
    *p++ = 0;
    send_at = p;
}

#define CRYSTALS        7
#define PARTY_STEPS     85
#define MESSAGE_PASSES  50
#define MESSAGE_X       8           /* the messages are in rows 0 and 1, between the scores */
#define MESSAGE_WIDE    16
#define LIVES_Y         23

static uint8_t message_left;

static void panel_show(void)
{
    uint8_t i;

    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
    if (panel_old) {
        panel_old = 0;
        text_message(MSG_CRYSTALS);
        for (i = 0; i < CRYSTALS; ++i)
            if (crystals & (1 << i))
                text_colour(9 + 2 * i, 22, 2, 2, orig(0xBA2A)[i]);
        text_at(0, LIVES_Y, 0x46);
        text_lives(lives);
    }
    if (message) {
        for (i = 0; i < MESSAGE_WIDE; ++i)
            text_colour(MESSAGE_X + i, 0, 1, 2, 0);
        text_message(message);
        message = 0;
        message_left = MESSAGE_PASSES;
    } else if (message_left && !--message_left) {
        text_at(MESSAGE_X, 0, 0);
        for (i = 0; i < MESSAGE_WIDE; ++i)
            text_char(' ');
        text_at(MESSAGE_X, 1, 0);
        for (i = 0; i < MESSAGE_WIDE; ++i)
            text_char(' ');
    }
    text_digits(0, 1, digits);
    text_digits(24, 1, best_digits);
}

/* step: 0 to 2, which third of the pass. A thing comes to its place in the last. */
static int16_t third(int8_t d)
{
    return view_step3 == 2 ? 0 : view_step3 ? d / 3 : d - d / 3;
}

/* The colours run round the seven crystals. The game waits. */
void *view_party(void)
{
    const uint8_t *c = orig(0xBA2A);
    uint8_t n, i;

    crystals_party = 0;
    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    for (n = PARTY_STEPS; n; --n) {
        for (i = 0; i < CRYSTALS; ++i)
            text_colour(9 + 2 * i, 22, 2, 2, c[(uint8_t)(i + n) % CRYSTALS]);
        frames = 0;
        frames_wait(n & 1 ? 2 : 1);
    }
    panel_old = 1;
    return 0;
}

void *view_show(void)
{
    const thing_t *t = thing;
    const picture_t *q;
    send_t *s;
    uint8_t n = 0, i, cx, cy, size, colour;
    int16_t x, y, first, step, top;
    uint16_t tile;

    while (sends_ready >= SENDS - 1)            /* until the interrupt takes one */
        ;
    ZXN_WRITE_MMU2(PAGE_WORK);
    if (!view_step3)
        rows_fresh();
    top = (int16_t)scene_top * 8 - third((int8_t)((scene_top - scene_top_was) * 8));
    ZXN_WRITE_MMU1(PAGE_SENDS);
    s = (send_t *)(SENDS_AT + (uint16_t)send_make * SEND_BYTES);
    s->scroll = (uint8_t)((uint16_t)(top + 192 * 2 - TOP) % 192);
    s->light = view_flash ? LIGHT >> 4 : 0;
    send_at = s->sprite;
    ++stamp;
    top -= TOP + 32;
    for (i = things; i; --i, ++t) {
        q = &picture[t->pic];
        tile = q->tile;
        size = t->twice ? 32 : 16;
        colour = q->palette == BY_THING ? t->colour & 7 : q->palette;
        first = t->x - third(t->dx) + 32;
        step = size;
        if (t->left) {                          /* from its right end */
            first += (t->twice ? t->twice : q->shown) - size;
            step = -step;
        }
        y = t->y - third(t->dy) - top;
        for (cy = q->high; cy; --cy, y += size) {
            if (y <= 32 + TOP - size || y >= 32 + TOP + VIEW_LINES) {
                tile += q->wide;
                continue;
            }
            x = first;
            for (cx = q->wide; cx; --cx, ++tile, x += step) {
                if (n == SPRITES || x <= 32 - size || x >= 288)
                    continue;
                ++n;
                sprite_put(x, y, slot(tile), t->left, colour, t->twice);
            }
        }
    }
    s->count = n > sprites_shown ? n : sprites_shown;
    for (i = n; i < sprites_shown; ++i)
        sprite_hide();
    sprites_shown = n;
    if (++send_make == SENDS)
        send_make = 0;
    intrinsic_di();
    ++sends_ready;
    intrinsic_ei();
    if (view_step3 == 2)
        panel_show();
    return 0;
}

/* 9 bits: the high 8, then the last of blue. */
static void colour_set(uint16_t c)
{
    ZXN_NEXTREGA(0x44, (uint8_t)(c >> 1));
    ZXN_NEXTREGA(0x44, (uint8_t)c & 1);
}

/* The copper gives the sky another colour every 8 lines, and the letters one every 2. While it runs,
 * nothing else writes a palette. */
static void copper_word(uint8_t high, uint8_t low)
{
    ZXN_NEXTREGA(0x60, high);
    ZXN_NEXTREGA(0x60, low);
}

/* What the copper colours, apart from a sky: the letters of the panel, of a page, or of the title. */
enum { PANEL, PAGE, TITLE };

/* Which rows have things of two rows, with one shade over both: 1 the upper, 2 the lower, 0 none. */
static uint8_t half(uint8_t row, uint8_t what)
{
    if (what == PANEL)
        return row >= 22 ? row - 21 : 0;
    if (what == TITLE && (row == 6 || row == 7))
        return row - 5;
    if (what == TITLE && (row == 15 || row == 16))
        return row - 14;
    return 0;
}

static void copper_wait(uint8_t line)
{
    copper_word(0x80 | 40 << 1, line);      /* the border at the end of the line */
}

/* Down the screen: each letter from light to dark, and the sky, or 0 for none. What a line needs comes in
 * the border before it, so line 0 is the last. The list has room for 1024 words. */
static void copper_start(uint8_t what, const uint16_t *sky)
{
    uint8_t y, line, row, h, i, waits, ula = 0, step, was = 0xFF;
    const uint8_t *c;
    const uint16_t *s;

    ZXN_NEXTREG(0x62, 0);                   /* stop, and write from the start */
    ZXN_NEXTREG(0x61, 0);
    for (y = 2; y <= 192; y += 2) {
        line = y == 192 ? 0 : y;
        row = line >> 3;
        waits = 1;
        if (what != PANEL || row < 2 || row >= 22) {
            h = half(row, what);
            step = h ? (uint8_t)((h - 1) * 8 + (line & 7)) >> 2 : (line & 7) >> 1;
            if (!h || !(line & 3)) {
                copper_wait(y - 1);
                waits = 0;
                if (!ula)
                    copper_word(0x43, 0x00);
                ula = 1;
                copper_word(0x40, 9);
                c = inks;
                c += step * 7;
                for (i = 7; i; --i)
                    copper_word(0x41, *c++);
            }
        }
        if (!sky || line & 7)
            continue;
        if (what == PANEL) {
            step = row - TOP / 8;           /* none for the rows of the panel */
            if (step >= SKY_STEPS)
                continue;
        } else {
            step = (uint8_t)(row * 5) / 6;  /* 20 colours for 24 rows */
        }
        if (step == was)
            continue;
        was = step;
        if (waits)
            copper_wait(y - 1);
        s = sky + step;
        copper_word(0x43, 0x10);
        ula = 0;
        copper_word(0x40, SKY);
        copper_word(0x44, (uint8_t)(*s >> 1));
        copper_word(0x44, (uint8_t)*s & 1);
    }
    copper_word(0xFF, 0xFF);
    ZXN_NEXTREG(0x62, 0xC0);                /* from the start at each frame */
}

/* The colours of Layer 2, and the same half way up, all light: a boss that flashes shows those through
 * NextReg 0x70, and the island that blinks. */
static void shades_set(void)
{
    const uint16_t *p = ramps;              /* WORKAROUND(z88dk #3217): ramps[i] warns in a bank */
    uint8_t i;

    ZXN_NEXTREG(0x62, 0);
    ZXN_NEXTREG(0x43, 0x10);
    ZXN_NEXTREGA(0x40, FIRST_SHADE);
    for (i = 0; i < 8 * SHADES; ++i)
        colour_set(*p++);
    p = ramps;
    ZXN_NEXTREGA(0x40, (uint8_t)(LIGHT + SKY));
    colour_set(RGB(7, 7, 7));
    ZXN_NEXTREGA(0x40, (uint8_t)(LIGHT + FIRST_SHADE));
    for (i = 0; i < 8 * SHADES; ++i)
        colour_set((*p++ >> 1 & RGB(3, 3, 3)) | RGB(4, 4, 4));
}

static void sky_start(void)
{
    const uint16_t *p;
    uint8_t i = 0;

    shades_set();
    ZXN_NEXTREG(0x43, 0x20);                    /* the sprites' */
    ZXN_NEXTREG(0x40, 0);
    ZXN_WRITE_MMU2(PAGE_WORK);
    p = (const uint16_t *)PALETTES_AT;
    do
        colour_set(*p++);
    while (++i);
    p = skies[0];
    if (!(tile_colour[1] & 0x38))               /* the island's background is black: night */
        p += SKY_STEPS;
    copper_start(PANEL, p);
}

/* The lines of the screen where Layer 2 shows, and sprites. */
static void lines_set(uint8_t first, uint8_t last)
{
    ZXN_NEXTREG(0x1C, 0x03);
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 255);
    ZXN_NEXTREGA(0x18, first);
    ZXN_NEXTREGA(0x18, last);
    ZXN_NEXTREG(0x19, 0);
    ZXN_NEXTREG(0x19, 255);
    ZXN_NEXTREGA(0x19, first);
    ZXN_NEXTREGA(0x19, last);
}

/* --- pictures of the ULA screen on Layer 2 --- */

/* A line of 256 pixels, and one more at each end. */
#define LINE_BYTES      258
static uint8_t lines_body[3 * LINE_BYTES];       /* WORKAROUND(z88dk #3217): through a pointer */
static uint8_t *lines = lines_body;

#define BEHIND          8           /* no colour: the sky shows */

static void line_read(uint8_t *to, uint8_t y, uint8_t sea)
{
    const uint8_t *from = (const uint8_t *)(0x4000 | (uint16_t)(y & 0xC0) << 5 | (uint16_t)(y & 7) << 8 | (uint8_t)((y & 0x38) << 2));
    const uint8_t *cell = (const uint8_t *)(0x5800 + (uint16_t)(y >> 3) * 32);
    uint8_t n, i, bits, ink, paper;

    *to++ = BEHIND;
    for (n = 32; n; --n) {
        bits = *from++;
        ink = *cell & 7;
        paper = *cell++ >> 3 & 7;
        if (!paper || (sea && paper == 1)) {
            paper = BEHIND;
            if (!bits) {
                for (i = 8; i; --i)
                    *to++ = BEHIND;
                continue;
            }
        }
        if (!ink && (!sea || paper == BEHIND))
            ink = BEHIND;
        for (i = 8; i; --i, bits <<= 1)
            *to++ = bits & 0x80 ? ink : paper;
    }
    *to = BEHIND;
}

/* A line in shades. at: its first pixel. The lines above and below it are at each side. */
static void line_shade(const uint8_t *at, uint8_t *to)
{
    uint8_t x = 0, c, shade;

    do {
        c = *at;
        if (c == BEHIND) {
            *to++ = SKY;
        } else {
            shade = SHADE(0, 2) + c * SHADES;
            if (at[-LINE_BYTES] != c)
                ++shade;
            if (at[-1] != c)
                ++shade;
            if (at[LINE_BYTES] != c)
                --shade;
            if (at[1] != c)
                --shade;
            *to++ = shade;
        }
        ++at;
    } while (++x);
}

void screen_paint(uint8_t sea)
{
    uint8_t y = 0, *line = lines, *next = line + 2 * LINE_BYTES;

    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    line_read(line + LINE_BYTES, 0, sea);
    line_read(next, 0, sea);
    do {
        memcpy(line, line + LINE_BYTES, 2 * LINE_BYTES);
        if (y != 191)                           /* under the last line is the same again */
            line_read(next, y + 1, sea);
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + (y >> 5));
        line_shade(line + LINE_BYTES + 1, (uint8_t *)(L2_AT + ((uint16_t)(y & 31) << 8)));
    } while (++y != 192);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}

void page_hide(void)
{
    view_hide();
    ZXN_NEXTREG(0x68, 0x80);                    /* no ULA */
}

void page_show(uint8_t sea)
{
    const uint16_t *sky = skies[1];

    if (sea)
        sky += SKY_STEPS;
    shades_set();
    lines_set(0, 191);
    ZXN_NEXTREG(0x17, 0);
    ZXN_NEXTREG(0x70, 0);
    copper_start(PAGE, sky);
    z80_outp(0x123B, 2);
    ZXN_NEXTREG(0x68, 0);
}

/* The sky in place of a cell of the picture: a letter goes there. */
void cell_clear(uint8_t cell_x, uint8_t cell_y)
{
    uint8_t *p, n, x;

    ZXN_WRITE_MMU3(SPO_PAGE_L2 + (cell_y >> 2));
    p = (uint8_t *)(L2_AT + ((uint16_t)(cell_y & 3) << 11) + cell_x * 8);
    for (n = 8; n; --n, p += 248)
        for (x = 8; x; --x)
            *p++ = SKY;
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}

/* The light of an island on the map goes on or off. */
void island_blink(uint8_t cell_x, uint8_t cell_y)
{
    uint8_t y = cell_y * 8, n, x, *p;

    for (n = 32; n; --n, ++y) {
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + (y >> 5));
        p = (uint8_t *)(L2_AT + ((uint16_t)(y & 31) << 8) + cell_x * 8);
        for (x = 48; x; --x, ++p)
            if (*p != SKY)
                *p ^= LIGHT;
    }
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}

/* What the original draws in one colour: trees on top, sand, and the foam round it. */
void island_colour(uint8_t cell_x, uint8_t cell_y)
{
    uint8_t y = cell_y * 8, n, x, *p;

    for (n = 0; n < 32; ++n, ++y) {
        if (n >= 10 && n < 25)
            continue;
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + (y >> 5));
        p = (uint8_t *)(L2_AT + ((uint16_t)(y & 31) << 8) + cell_x * 8);
        for (x = 48; x; --x, ++p)
            if (*p >= SHADE(6, 0) && *p < SHADE(7, 0))
                *p = n < 10 ? *p - 2 * SHADES : *p + SHADES;
    }
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}

static void sky_stop(void)
{
    ZXN_NEXTREG(0x62, 0);
}

/* No sprite shows, and none waits. */
static void sprites_off(void)
{
    uint8_t i = SPRITES;

    while (sends_ready)
        ;
    intrinsic_di();
    IO_SPRITE_SLOT = 0;
    do {
        IO_SPRITE_ATTRIBUTE = 0;
        IO_SPRITE_ATTRIBUTE = 0;
        IO_SPRITE_ATTRIBUTE = 0;
        IO_SPRITE_ATTRIBUTE = 0x40;
        IO_SPRITE_ATTRIBUTE = 0;
    } while (--i);
    intrinsic_ei();
    sends_clear();
    sprites_shown = 0;
}

void view_hide(void)
{
    sky_stop();
    sprites_off();
    z80_outp(0x123B, 0);                        /* Layer 2 is off */
    copper_start(PAGE, 0);
}

void title_letters(uint8_t title)
{
    copper_start(title ? TITLE : PAGE, 0);
}

void *view_round(void)
{
    uint8_t i;

    for (i = 0; i < RING; ++i)
        row_in[i] = scene_top + 64;
    for (i = 0; i < SLOTS; ++i) {
        tile_in[i] = FREE;
        used[i] = stamp - SENDS - 1;
    }
    lines_set(TOP, (uint8_t)(TOP + VIEW_LINES - 1));
    view_step3 = 2;
    rows_fresh();
    view_show();
    while (sends_ready)
        ;
    sky_start();
    z80_outp(0x123B, 2);
    return 0;
}

void *view_open(void)
{
    uint8_t i, n;

    ZXN_NEXTREG(0x15, 0x09);                    /* sprites, then the ULA, then Layer 2 */
    ZXN_NEXTREG(0x68, 0);                       /* the ULA is on */
    for (i = 0; i < 32; i += 8) {               /* and its black is clear */
        n = 0xE3;
        palette_set(0x00, i, &n, 1);
    }
    palette_set(0x00, 1, dark_inks, 7);
    n = PARCHMENT;
    palette_set(0x00, 16 + 6, &n, 1);
    ZXN_NEXTREG(0x4B, 0x00);                    /* pixel 0 of a sprite is clear */
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x4A, 0x00);
    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
    text_open();
    text_message(MSG_PANEL);
    return 0;
}
