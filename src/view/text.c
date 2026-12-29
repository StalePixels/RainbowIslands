/* Runs the original's messages: characters, words of its list, and codes for the rest.
 * docs/map.md has the codes. */
#include "game/machine.h"
#include "text.h"
#include "front.h"

#define SCREEN          0x4000
#define COLOURS         0x5800
/* The places are those of the copies: see machine.c. */
#define WORDS           0x7184      /* the last character of each has bit 7 set */
#define LETTERS         0x7C00      /* the ROM's characters, where 0 would be */
#define SYMBOLS         0x7118      /* the lives */
#define GEMS            (0x7200 - 0x6A * 8)     /* the crystals' tiles, from 0x6A on */

enum { SMALL, LARGE, PLAIN };

static uint8_t at_x, at_y, colour, size;
uint8_t text_over;
static uint16_t font;               /* where character 0 would be */

static uint8_t *line(uint8_t x, uint8_t y)
{
    return (uint8_t *)(SCREEN | (uint16_t)(y & 0x18) << 8 | (uint8_t)(y << 5) | x);
}

void text_open(void)
{
    uint8_t *p = (uint8_t *)SCREEN;

    while (p < (uint8_t *)COLOURS)
        *p++ = 0;
    while (p < (uint8_t *)COLOURS + 768)
        *p++ = 7;
    size = SMALL;
    font = LETTERS;
}

void text_at(uint8_t x, uint8_t y, uint8_t c)
{
    at_x = x;
    at_y = y;
    colour = c;
}

void text_colour(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t c)
{
    uint8_t *p = (uint8_t *)COLOURS + y * 32 + x, i;

    for (; h; --h, p += 32)
        for (i = 0; i < w; ++i)
            p[i] = c;
}

/* 4 bits, each twice. */
static uint8_t twice(uint8_t b)
{
    uint8_t v = 0, i;

    for (i = 0; i < 4; ++i, b <<= 1)
        v = v << 2 | (b & 0x80 ? 3 : 0);
    return v;
}

void text_char(uint8_t c)
{
    const uint8_t *from = (const uint8_t *)(font + c * 8);
    uint8_t *p = line(at_x, at_y), i, b;

    if (text_over)
        cell_clear(at_x, at_y);
    if (size == LARGE) {
        if (text_over) {
            cell_clear(at_x + 1, at_y);
            cell_clear(at_x, at_y + 1);
            cell_clear(at_x + 1, at_y + 1);
        }
        for (i = 0; i < 8; ++i) {
            if (i == 4)
                p = line(at_x, at_y + 1);
            b = *from++;
            b |= b >> 1;
            p[0] = p[256] = twice(b);
            p[1] = p[257] = twice(b << 4);
            p += 512;
        }
        text_colour(at_x, at_y, 2, 2, colour);
        at_x += 2;
        return;
    }
    for (i = 0; i < 8; ++i, p += 256) {
        b = *from++;
        *p = size == SMALL ? (b | b >> 1) & 0x7F : b;
    }
    text_colour(at_x, at_y, 1, 1, colour);
    ++at_x;
}

void text_word(uint8_t n)
{
    const uint8_t *p = (const uint8_t *)WORDS;

    while (n)
        if (*p++ & 0x80)
            --n;
    for (;;) {
        n = *p++;
        text_char(n & 0x7F);
        if (n & 0x80)
            break;
    }
    text_char(' ');
}

/* Codes from 0xC0 on: end, place, colour, spaces, kind of print, font, and a step in x or y. */
void text_run(const uint8_t *p)
{
    uint8_t c, i;

    size = SMALL;
    font = LETTERS;
    for (;;) {
        c = *p++;
        if (c == 0xC0)
            return;
        if (c < 0x80)
            text_char(c);
        else if (c < 0xC0)
            text_word(c & 0x3F);
        else switch (c & 0x3F) {
        case 1:
            at_x = *p++;
            at_y = *p++;
            break;
        case 2:
            colour = *p++;
            break;
        case 3:
            for (i = *p++; i; --i)
                text_char(' ');
            break;
        case 4:                     /* the address of the original's own print routine */
            size = p[0] == 0xA9 || p[0] == 0xA5 ? LARGE : p[0] == 0x75 ? PLAIN : SMALL;
            p += 2;
            break;
        case 5:
            font = p[0] | (uint16_t)p[1] << 8;
            if (font == 0x3C00)
                font = LETTERS;
            else if (font >= 0xC000 && font < 0xE000)
                font -= 0xC000 - 0x2000;        /* the last file is at 0x2000 then */
            else if (font == 0x5F18)
                font = SYMBOLS;
            else if (font == 0xF700)
                font = GEMS;
            p += 2;
            break;
        case 6:
            at_x += *p++;
            break;
        case 7:
            at_y += *p++;
            break;
        }
    }
}

void text_digits(uint8_t x, uint8_t y, const uint8_t *d)
{
    uint8_t i, c = ' ';

    size = SMALL;
    font = LETTERS;
    text_at(x, y, 0x47);
    for (i = 0; i < 8; ++i, ++d) {
        if (*d || i >= 6)
            c = '0';
        text_char(c == ' ' ? c : '0' + *d);
    }
}

void text_message(uint16_t a)
{
    text_run((const uint8_t *)a);
}

void text_small(void)
{
    size = SMALL;
    font = LETTERS;
}

void text_large(uint8_t x, uint8_t y, uint8_t c, uint8_t ch)
{
    text_at(x, y, c);
    font = LETTERS;
    size = LARGE;
    text_char(ch);
}

void text_clear(uint8_t y, uint8_t h)
{
    uint8_t *p, i, x;

    for (; h; --h, ++y) {
        text_colour(0, y, 32, 1, 0);
        for (i = 0, p = line(0, y); i < 8; ++i, p += 256)
            for (x = 0; x < 32; ++x)
                p[x] = 0;
    }
}

void text_lives(uint8_t n)
{
    uint8_t i;

    size = PLAIN;
    for (i = 0; i < 9; ++i) {
        font = i < n ? SYMBOLS : LETTERS + 32 * 8;      /* the sign, or a space */
        text_char(0);
    }
}

void text_place(uint8_t x, uint8_t y)
{
    at_x = x;
    at_y = y;
}

void text_ink(uint8_t c)
{
    colour = c;
}

/* All colours in rows 2 to 21 go down to black. */
void text_fade(void)
{
    uint8_t i, c;
    uint8_t *p;
    uint16_t n;

    for (i = 0; i < 8; ++i) {
        frames = 0;
        frames_wait(1);
        p = (uint8_t *)COLOURS + 64;
        for (n = 0; n < 640; ++n, ++p) {
            c = *p;
            *p = 0x40 | ((c & 0x38) ? (c & 0x38) - 8 : 0) | ((c & 7) ? (c & 7) - 1 : 0);
        }
    }
    text_clear(2, 20);
}
