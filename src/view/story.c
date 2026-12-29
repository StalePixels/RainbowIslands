/* The map of the islands before the first round of each, and the two endings. Their code was in
 * the original's last file, with the pictures and texts that this reads. */
#include <arch/zxn.h>

#include "rules/level.h"
#include "game/pages.h"
#include "game/machine.h"
#include "game/scene.h"
#include "text.h"
#include "front.h"

/* The last file, at AT_PARTS. The original has it at 0xC000, and at 0x97C0 for the ending. */
#define AT_BANK(a)      ((uint8_t *)((a) - 0xC000 + AT_PARTS))
#define AT_END(a)       ((uint8_t *)((a) - 0x97C0 + AT_PARTS))

#define ISLANDS         7
#define ALL_ISLANDS     0x7F
#define ISLAND_COLOURS  0xD45A
#define ISLAND_PLACES   0xD461      /* for each: x, y of its picture, x, y of its mark */
#define MSG_ISLANDS     0xD47D
#define MSG_MARK        0xD4A2
#define MSG_ISLAND      0xD4B1
#define WORD_ISLAND     5
#define WORD_FIRST_NAME 8
#define BLINKS          96

#define PICTURE         0x97C0      /* packed, the left half, column by column */
#define PICTURE_BYTES   0xC00
#define PICTURE_COLOURS 0x9C00
#define SIGN            0x9F00      /* 20 by 28 rows of pixels, over the picture */
#define SIGN_WIDE       20
#define SIGN_LINES      28
#define SIGN_LINE       160         /* its first line on the screen, and its column */
#define SIGN_X          6
#define TICK            24          /* frames in the original's unit of its waits */

static void last_file(void)
{
    ZXN_WRITE_MMU0(PAGE_MAP);       /* room to unpack: no round is loaded now */
    ZXN_WRITE_MMU1(PAGE_LAST);
    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}

static void wait(uint16_t n)
{
    for (; n; --n) {
        frames = 0;
        frames_wait(1);
    }
}

/* The islands, those with all their crystals marked, and the next one blinks. */
void *story_island(void)
{
    const uint8_t *p;
    uint8_t n, x, y, island = round_number >> 2;

    page_hide();
    last_file();
    text_clear(0, 24);
    text_run(AT_BANK(MSG_ISLANDS));
    for (n = ISLANDS; n; --n) {
        p = AT_BANK(ISLAND_PLACES) + 4 * (n - 1);
        text_at(p[0], p[1], 0);
        text_run(AT_BANK(MSG_ISLAND));
        if (big_crystals & (1 << (n - 1))) {
            text_at(p[2], p[3], AT_BANK(ISLAND_COLOURS)[n - 1]);
            text_run(AT_BANK(MSG_MARK));
        }
    }
    screen_paint(1);
    for (n = ISLANDS, p = AT_BANK(ISLAND_PLACES); n; --n, p += 4)
        island_colour(p[0], p[1]);
    text_clear(0, 24);
    page_show(1);
    text_small();
    text_at(9, 20, 0x47);
    text_word(WORD_FIRST_NAME + island);
    text_word(WORD_ISLAND);
    p = AT_BANK(ISLAND_PLACES) + 4 * island;
    x = *p++;                   /* not in the loop: zsdcc then moves the pointer at each turn */
    y = *p;
    for (n = BLINKS; n; --n) {
        island_blink(x, y);
        wait(2);
    }
    view_hide();
    return 0;
}

/* The address of a line of pixels. */
static uint8_t *line_at(uint8_t y)
{
    return (uint8_t *)(0x4000 | (uint16_t)(y & 0xC0) << 5 | (uint16_t)(y & 7) << 8 | (uint8_t)((y & 0x38) << 2));
}

static uint8_t turned(uint8_t b)
{
    uint8_t i, v = 0;

    for (i = 0; i < 8; ++i, b >>= 1)
        v = v << 1 | (b & 1);
    return v;
}

/* Room for text in the lower part. */
static void room(void)
{
    text_colour(6, 20, 20, 3, 0);
    text_colour(0, 23, 32, 1, 0);
}

/* with_room: room for text, and not the figures. */
static void picture_show(uint8_t with_room)
{
    const uint8_t *p = AT_END(PICTURE);
    uint8_t *to = (uint8_t *)AT_MAP, b, n, x, y;
    uint16_t left;

    for (left = PICTURE_BYTES; left;) {
        b = *p++;
        *to++ = b;
        --left;
        if (b || !left)
            continue;
        for (n = *p++ - 1; n && left; --n, --left)
            *to++ = 0;
    }
    page_hide();
    to = (uint8_t *)AT_MAP;
    for (x = 0; x < 16; ++x) {
        for (y = 0; y < 192; ++y) {
            b = *to++;
            line_at(y)[x] = b;
            line_at(y)[31 - x] = turned(b);
        }
    }
    p = AT_END(SIGN);
    for (y = 0; y < SIGN_LINES; ++y)
        for (x = 0; x < SIGN_WIDE; ++x)
            line_at(SIGN_LINE + y)[SIGN_X + x] = *p++;
    p = AT_END(PICTURE_COLOURS);
    to = (uint8_t *)0x5800;
    for (left = 768; left; --left)
        *to++ = *p++;
    if (with_room)
        room();
    screen_paint(0);
    text_clear(0, 24);
    text_over = 1;
    page_show(0);
}

static void scores(void)
{
    text_run(AT_END(0xA5E4));
    text_digits(0, 1, digits);
    text_digits(24, 1, best_digits);
}

/* One letter after the other. */
static void typed(uint16_t a)
{
    const uint8_t *p = AT_END(a);
    uint8_t c;

    text_small();
    for (;;) {
        c = *p++;
        if (c < 0x80) {
            text_char(c);
            wait(2);
        } else if (c == 0xC0) {
            return;
        } else if (c == 0xC1) {
            text_place(p[0], p[1]);
            p += 2;
        } else {
            text_ink(*p++);
        }
    }
}

static void ends(uint8_t ticks)
{
    wait((uint16_t)ticks * TICK);
    text_fade();
    text_clear(0, 24);
    text_over = 0;
    view_hide();
}

/* Without all the big crystals. */
static void plain_end(void)
{
    picture_show(1);
    scores();
    typed(0xA244);
    ends(12);
    picture_show(1);
    scores();
    typed(0xA2DD);
    ends(12);
    scores();
    text_colour(0, 0, 32, 24, 0x30);
    text_run(AT_END(0xA37E));
    ends(20);
    scores();
}

static void true_end(void)
{
    uint8_t *p, n;

    scores();
    typed(0xA451);
    ends(12);
    picture_show(0);
    scores();
    /* his lives, and how many times he gets the points */
    *AT_END(0xA526) = '0' + lives;
    p = AT_END(0xA544);
    p[0] = lives == 9 ? '1' : ' ';
    p[1] = lives == 9 ? '0' : '1' + lives;
    text_run(AT_END(0xA500));
    wait(3 * TICK);
    lives_given = 3;
    for (n = 10 * (lives + 1); n; --n) {
        end_points();
        last_file();
        text_digits(0, 1, digits);
        text_digits(24, 1, best_digits);
        wait(6);
    }
    ends(12);
    picture_show(0);
    scores();
    text_run(AT_END(0xA556));
    wait(12 * TICK);
    do
        keys_read();
    while (!keys.fire && !keys.side && !keys.height);
    text_over = 0;
    view_hide();
    text_clear(0, 24);
    scores();
}

void *story_end(void)
{
    view_hide();
    last_file();
    text_clear(0, 24);
    if (big_crystals == ALL_ISLANDS)
        true_end();
    else
        plain_end();
    text_clear(2, 22);
    return 0;
}
