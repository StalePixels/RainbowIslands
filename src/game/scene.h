/* What the rules show to the view after each pass. In main memory. */
#ifndef SCENE_H
#define SCENE_H

#include <stdint.h>

/* The pictures that are made of sprite patterns. */
#define PIC_OBJECTS     0           /* the original's numbers: 0 to 21 for all islands, then the island's */
#define PIC_BOW         64          /* a rainbow in its 4 parts, then whole; the same to the left */
#define PIC_SPARKS      72          /* a rainbow that falls */
#define PIC_ITEMS       73          /* the items' looks, then how they appear and go */
#define PICTURES        121
#define TILES           384
#define BY_THING        0xFF
#define PALETTES_AT     0x5000      /* 256 colours of 9 bits, in PAGE_WORK, when an island is loaded */

typedef struct {
    uint16_t tile;                  /* the first: the others follow, row by row */
    uint8_t wide, high;             /* in tiles of 16 by 16 */
    uint8_t shown;                  /* the width in pixels, for what is turned round */
    uint8_t palette;                /* of the sprites, or BY_THING: that of the thing's colour */
} picture_t;

typedef struct {
    int16_t x, y;                   /* in pixels, y from the top of the map */
    int8_t dx, dy;                  /* how far it came in this pass */
    uint8_t pic, left, colour;
    uint8_t twice;                  /* the width in pixels of what shows twice as large, or 0 */
} thing_t;

#define THINGS          50

/* Both are in PAGE_WORK, after what the rules have there: see src/rules/rules.h. */
#ifdef __SDCC
#define picture ((picture_t *)0x4700)
#define thing   ((thing_t *)0x4B00)
#else
extern picture_t picture[PICTURES];
extern thing_t thing[THINGS];
#endif
extern uint8_t things, scene_top, scene_top_was;
extern uint8_t view_step3;          /* which frame of the pass: 0 to 2. Things come to their place in the last */

extern uint16_t message;            /* the original's address of the message to show, or 0 */
extern uint8_t row_old, rows_old;   /* a row of the map that changed, and the one after it. rows_old: is there one */
/* The original makes a picture twice as large for a boss, in two halves with the first numbers that
 * are free. Two things show them. Here the first shows all of him, and the second nothing. */
extern uint8_t pictures_used;       /* the first free number */
extern uint8_t boss_picture, boss_wide;     /* what is made larger, and how wide it is then, in pixels */
extern uint8_t view_flash;          /* the boss flashes: the view is light */
extern uint8_t crystals_party;      /* he has all seven crystals: the game stops for a moment */
extern uint8_t panel_old;           /* the crystals or the lives are not as the panel shows them */

#endif
