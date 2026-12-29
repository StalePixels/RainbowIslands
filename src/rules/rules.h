/* The state of the game's rules. docs/map.md explains every number here.
 * A place is 16 bits: the cell in the high byte, 32 to a pixel. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* Hero states. */
enum { STAND, WALK, RISE, DROP, FALL, ARC_WALK, ARC_STAND };

/* hero.gear: what the special items gave him. */
#define GEAR_SHOES      0x04
#define GEAR_MORE       0x03        /* rainbows in a row, less 1 */
#define GEAR_FAST       0x08        /* rainbows open fast */
#define GEAR_WINGS      0x10
#define GEAR_RED        0x20
#define GEAR_ORDER      0x80        /* he took the crystals in their order */

/* hero.bonus. */
#define BONUS_STEPS     0x01        /* points for each step, for each landing, for each break */
#define BONUS_LANDINGS  0x02
#define BONUS_BREAKS    0x04
#define BONUS_BREAK_STARS 0x08      /* stars when he breaks a rainbow, or jumps */
#define BONUS_JUMP_STARS 0x10

/* hero.flags. */
#define FLAG_LEFT       0x01
#define FLAG_MOVES      0x02        /* his animation runs */

typedef struct {
    uint16_t x, y;                  /* y is the row of his head */
    int16_t dx;
    uint8_t state, flags, sprite, gear;
    uint8_t bonus;                  /* points for more things: BONUS_ */
    uint8_t stars;                  /* how often he can still throw some */
    int8_t jump_side;               /* the side that the jump began with */
    uint16_t jump_y;                /* where it began */
    uint8_t arc;                    /* the rainbow under him, from 1, or 0 */
    int16_t arc_height;
} hero_t;

typedef struct {
    uint8_t next, prev;                 /* from 1, 0 = none */
    uint8_t state, x, y, time;          /* x, y in cells */
} rainbow_t;

/* rainbow.state: the low bits are a state, and two flags stay with it. */
enum { BOW_WAITS, BOW_OPENS, BOW_WHOLE, BOW_FLASHES, BOW_FADES, BOW_BREAKS, BOW_FALLS };
#define BOW_STATE       0x3F
#define BOW_LEFT        0x40
#define BOW_LAST        0x80        /* the last of a full row */

typedef struct {
    uint8_t next, prev;                 /* from 1, 0 = none */
    uint8_t state, x, y, time;
    uint16_t birth;                     /* its place in the list of births, or 0 */
    uint8_t kind, colour;
} item_t;

enum { ITEM_NEW, ITEM_LIES, ITEM_GOES, ITEM_TAKEN, ITEM_HIDDEN, ITEM_APPEARS };

#define ITEMS           14
#define FIRST_CRYSTAL   0x28

/* The lists of births: 3 bytes each, row, x with these flags, kind. */
#define BIRTHS_AT       0x8000          /* where the original has the island's parts */
#define BIRTH_ALIVE     0x20
#define BIRTH_GONE      0x40

#define RAINBOWS        11
#define PER_RAINBOW     18          /* cells of the layer that one rainbow has */
#define FIRST_ITEM_CELL 0xC7        /* cells from here on belong to items */

/* The side and the height that the player asks for: -1 left or up, 1 right or down. */
typedef struct { int8_t side, height, height_new; uint8_t fire_new, fire; } keys_t;

extern hero_t hero;
extern keys_t keys;
extern rainbow_t rainbow[RAINBOWS];
extern uint8_t bow_first, bow_last, bow_free, bow_count;
extern uint8_t bow_wait;            /* passes until he can make the next one */
extern uint8_t bow_broken;          /* how many broke in this pass */
extern uint8_t view_top;            /* the first row in view. There are 20 */
extern item_t item[ITEMS];
extern uint8_t item_first, item_last, item_free, item_count;
extern uint8_t items_all_go;        /* every item goes at once */
extern uint8_t taken_x, taken_y;    /* where the item was that he takes now */
extern uint8_t item_next_plain;     /* the kind of the next hidden item */
extern uint8_t item_fixed;          /* or this one, when it is not 0 */
extern uint8_t *births, *hidden_at; /* the island's parts, and the place in the hidden list */
extern const uint8_t *item_looks;
extern uint8_t slow_tick;           /* true once in 17 passes */
extern uint8_t round_flags;

/* round_flags. */
#define ROUND_KILLS     0x08        /* all enemies die */
#define ROUND_ENDS      0x10        /* nothing can be made any more */
#define ROUND_GOAL      0x40        /* he is at the goal */
#define ROUND_BOSS      0x80        /* a boss is here */

/* The map. On the Next it is 256 whole rows, mapped at 0x0000 while the rules run. The test on
 * a computer has a ring of 64 rows, as the original, or all 256. */
#ifdef __SDCC
#define map_at(x, y)    ((uint8_t *)((uint16_t)(uint8_t)(y) * 32 + (int8_t)(x)))
#else
#ifndef MAP_ROWS
#define MAP_ROWS 64
#endif
extern uint8_t map[MAP_ROWS][32];
uint8_t *map_at(uint8_t x, uint8_t y);
#endif
/* What lies over the map: cell numbers, 0 = none. For each cell its number below, its number above
 * (0 = it is on top), and the piece of a rainbow or an item in it. On the Next they have a page of
 * their own, at 0x4000 while the rules run. */
#ifdef __SDCC
#define layer   ((uint8_t (*)[32])0x4000)
#define under   ((uint8_t *)0x4400)
#define above   ((uint8_t *)0x4500)
#define piece   ((uint8_t *)0x4600)
#else
extern uint8_t layer[32][32], under[256], above[256], piece[256];
#endif
extern uint8_t solid;               /* the first solid tile */
extern const uint8_t *arc_table;    /* the original's heights along a rainbow */
extern const uint8_t *bow_parts;    /* the original's tiles of a rainbow that opens */
extern const uint8_t *bow_tiles;    /* and of a whole one */
extern const uint8_t *side_table;   /* from which side each piece can be walked on */

uint8_t solid_across(uint8_t x, uint8_t y, uint8_t n);
uint8_t solid_down(uint8_t x, uint8_t y, uint8_t n);
void rainbow_break(uint8_t n);

void layer_put(int8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *cells, uint8_t base);
void layer_take(int8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *cells, uint8_t base);
uint8_t in_view(uint8_t y, uint8_t h);
uint8_t *layer_at(uint8_t x, uint8_t y);

item_t *item_make(uint8_t kind, uint8_t time, uint8_t x, uint8_t y, uint16_t birth);
void items_step(void);
void items_free(int8_t x, uint8_t y, uint8_t w, uint8_t h);
void hidden_items(void);
uint8_t births_find(uint8_t **at, uint8_t row);

void rainbows_make(void);
void rainbows_step(void);

/* What the rules ask of the rest of the game. */
void sound(uint8_t n);
void score(uint8_t amount);
void bow_edge(uint8_t x, uint8_t y, uint8_t how);           /* the edge that opens hits things */
void special(uint8_t kind);                                 /* he has a special item */
void bow_edge_off(void);
const uint8_t *orig(uint16_t address);  /* a byte of the original, where it is in its memory */
void stars_start(uint8_t x, uint8_t y, uint8_t which);
void hurt(int8_t x, uint8_t y, uint8_t w, uint8_t h);       /* a falling rainbow kills there */

void hero_think(void);
void hero_move(void);

#endif
