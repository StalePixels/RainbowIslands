/* The things that move: enemies, bosses, gifts, stars, the hero. Each runs a script of the
 * original. docs/map.md has the opcodes. */
#ifndef OBJECTS_H
#define OBJECTS_H

#include "rules.h"

#define OBJECTS         12

/* object.flags. */
#define OBJ_LEFT        0x01
#define OBJ_ANIMATED    0x02
#define OBJ_SEEN        0x04
#define OBJ_MORTAL      0x08
#define OBJ_HIT         0x10
#define OBJ_RED         0x20
#define OBJ_HELD        0x40
#define OBJ_TRUE        0x80

/* object.touch. */
#define TOUCH_ON        0x80
#define TOUCH_TAKES     0x40        /* it is hit by others. Without it, it hits them */

typedef struct {
    uint8_t next, prev;             /* the older and the newer one, from 1 */
    uint8_t w, h;                   /* bytes + 1, pixels */
    uint16_t birth;
    uint16_t x, y;
    uint8_t flags, sprite_base, anim, flip_base, anim_time, anim_step, sprite;
    uint8_t heading;                /* 5 bits direction, 3 bits speed */
    uint8_t spare;
    int16_t dx, dy;
    uint16_t script;                /* an address of the original */
    uint8_t count_a, count_b;
    uint8_t touch, touch_size, hit_script;
    uint8_t timer, timer_script;
} object_t;

/* In the page of the layer, on the Next: see rules.h. */
#ifdef __SDCC
#define object      ((object_t *)0x4C80)
#define star        ((star_t *)0x4E00)
#define mark_hero   ((uint8_t *)0x4E60)     /* 32 columns, then 32 rows: a bit for each that hits */
#define mark_bow    ((uint8_t *)0x4EA0)
#else
extern object_t object[OBJECTS];
extern uint8_t mark_hero[64], mark_bow[64];
#endif
extern uint8_t object_first, object_last, object_free, object_count;
extern uint8_t hero_object, opener_object, boss_object, star_object;    /* from 1 */
extern uint8_t wing_object[2];
extern int8_t view_turn;            /* the way that the view moves in this pass, or 0 */
extern uint16_t random_at;
extern uint8_t all_held;            /* passes that the enemies still stand still */
extern uint8_t shield;              /* 0: he can be killed, 0xFF: for good, else passes */
extern uint8_t boss_hits, boss_bar, boss_was_hit;
extern uint8_t item_order, plain_order;     /* which item enemies leave next */
extern uint8_t special_waits;       /* a special item that he has earned, or 0 */
extern uint16_t island_scripts;     /* the address of the island's table */
extern uint8_t *born_at;
extern uint8_t bit_hero, bit_bow;

/* What stars fly: he throws them. */
#define STARS           12
typedef struct { uint16_t x, y; int16_t dx, dy; } star_t;
#ifndef __SDCC
extern star_t star[STARS];
#endif

/* The original's data, where it is in its memory. */
uint8_t rom_byte(uint16_t address);

object_t *object_make(uint8_t script, uint8_t x, uint8_t y, uint16_t birth);
void steps_make(void);
void objects_step(void);
void stars_start(uint8_t x, uint8_t y, uint8_t which);
void marks_clear(void);
void marks_step(void);
void births_step(void);

/* What the scripts ask of the rest of the game. */
void event(uint8_t n);              /* counts towards a special item */
void boss_beaten(void);
void flash_view(void);
void big_boss(object_t *o);         /* makes the picture of a boss twice as large */
void map_change(uint8_t x, uint8_t y, uint8_t tile);

#endif
