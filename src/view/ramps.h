/* The colours of the game. Our own: five shades for each colour of the Spectrum, from its shadow
 * to its shine, and the skies. A colour is 9 bits: RGB(r, g, b), each 0 to 7. */
#ifndef RAMPS_H
#define RAMPS_H

#include <stdint.h>

#define RGB(r, g, b)    ((uint16_t)((r) << 6 | (g) << 3 | (b)))
#define SHADES          5
#define FIRST_SHADE     16          /* palette index of colour 0, shade 0 */
#define SHADE(c, s)     (FIRST_SHADE + (c) * SHADES + (s))
#define SKY             1           /* the copper changes it down the screen */
#define SKY_STEPS       20
#define LIGHT           128         /* the same colours again, light */

static const uint16_t ramps[8 * SHADES] = {
    RGB(0,0,0), RGB(0,0,0), RGB(1,0,1), RGB(1,1,2), RGB(2,2,3),
    RGB(0,0,2), RGB(0,1,3), RGB(1,2,5), RGB(2,3,6), RGB(4,5,7),
    RGB(2,0,0), RGB(3,0,0), RGB(5,1,1), RGB(6,2,1), RGB(7,5,3),
    RGB(2,0,2), RGB(4,0,3), RGB(6,1,5), RGB(7,3,6), RGB(7,6,7),
    RGB(0,2,1), RGB(0,3,1), RGB(1,5,1), RGB(3,6,1), RGB(6,7,3),
    RGB(0,2,3), RGB(0,3,4), RGB(1,5,6), RGB(3,6,7), RGB(6,7,7),
    RGB(3,1,0), RGB(4,2,0), RGB(6,4,1), RGB(7,5,2), RGB(7,7,4),
    RGB(3,3,4), RGB(4,4,6), RGB(6,6,7), RGB(7,7,7), RGB(7,7,7)
};

/* From the top to the bottom: an island with day, one with night, and the sea of the map. */
static const uint16_t skies[3][SKY_STEPS] = {
    { RGB(0,2,6), RGB(0,2,6), RGB(0,2,7), RGB(0,3,7), RGB(1,3,7), RGB(1,3,7), RGB(1,4,7), RGB(1,4,7), RGB(2,4,7), RGB(2,5,7),
      RGB(2,5,7), RGB(3,5,7), RGB(3,5,7), RGB(3,6,7), RGB(4,6,7), RGB(4,6,7), RGB(4,6,7), RGB(5,6,7), RGB(5,7,7), RGB(6,7,7) },
    { RGB(0,0,1), RGB(0,0,1), RGB(0,0,1), RGB(0,0,2), RGB(0,0,2), RGB(0,0,2), RGB(0,0,2), RGB(0,0,3), RGB(0,0,3), RGB(1,0,3),
      RGB(1,0,3), RGB(1,0,3), RGB(1,0,3), RGB(1,0,4), RGB(1,0,4), RGB(1,1,4), RGB(1,1,4), RGB(2,1,4), RGB(2,1,4), RGB(2,1,5) },
    { RGB(0,1,3), RGB(0,1,3), RGB(0,1,4), RGB(0,1,4), RGB(0,2,4), RGB(0,2,4), RGB(0,2,5), RGB(0,2,5), RGB(0,3,5), RGB(0,3,5),
      RGB(0,3,6), RGB(0,3,6), RGB(0,4,6), RGB(0,4,6), RGB(1,4,6), RGB(1,4,6), RGB(1,5,6), RGB(1,5,6), RGB(1,5,7), RGB(1,5,7) }
};

/* A letter from its top to its foot, 2 lines for each step, in the bright inks 1 to 7. 8 bits: RRRGGGBB. */
#define RGB8(r, g, b)   ((uint8_t)((r) << 5 | (g) << 2 | (b) >> 1))
#define INK_STEPS       4

static const uint8_t inks[INK_STEPS * 7] = {
    RGB8(3,5,7), RGB8(7,4,3), RGB8(7,5,7), RGB8(5,7,4), RGB8(6,7,7), RGB8(7,7,5), RGB8(7,7,7),
    RGB8(2,4,7), RGB8(7,2,1), RGB8(7,3,7), RGB8(3,7,1), RGB8(3,7,7), RGB8(7,7,1), RGB8(7,7,7),
    RGB8(1,3,7), RGB8(6,0,0), RGB8(6,1,6), RGB8(1,6,0), RGB8(1,6,7), RGB8(7,5,0), RGB8(6,6,7),
    RGB8(0,2,6), RGB8(4,0,0), RGB8(4,0,5), RGB8(0,4,0), RGB8(0,4,6), RGB8(6,3,0), RGB8(4,5,7)
};

/* The dark inks 1 to 7, one colour each, and the yellow paper of the ending. */
static const uint8_t dark_inks[7] = {
    RGB8(0,1,5), RGB8(5,0,0), RGB8(4,0,5), RGB8(0,4,0), RGB8(0,4,5), RGB8(6,4,0), RGB8(5,5,6)
};
#define PARCHMENT       RGB8(7,6,3)

#endif
