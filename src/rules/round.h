/* The round as a whole: its phases, the view, the score, and what special items give. */
#ifndef ROUND_H
#define ROUND_H

#include "objects.h"

/* What the round does next. */
enum { PLAY, HURRY, WATER_NEAR, WATER_RISES, CLEARS, CHESTS, LEAVES, BOSS_DIES };

#define ROUND_DIED      0x01
#define ROUND_DONE      0x02
#define ROUND_STILL     0x04        /* the view does not move */
#define ROUND_SAFE      0x20        /* he is dead already, or cannot die any more */

#define WATER_OUT       0xA0        /* the water is below the view */
#define LOWEST_VIEW     0xEC

extern uint8_t round_number;        /* 0 to 27 */
extern uint8_t phase, phase_time;
extern uint8_t goal_row;            /* he is done when he stands here */
extern uint8_t view_limit;          /* the view does not go over this row */
extern int8_t view_wish;            /* rows that it still has to go */
extern uint8_t water;               /* the row of pixels in view where the water starts */
extern uint8_t clock_passes;
extern uint8_t lives;
extern uint8_t digits[8], best_digits[8], lives_given;
extern uint8_t gear_kept;           /* the gear that he keeps when he dies */
extern uint8_t crystals, crystal_next, big_crystals;
extern uint8_t item_fixed_next, continues_deeper;
extern uint8_t *counters;           /* 17 of 3 bytes: count, when it is full, its item */

extern uint8_t died_row;            /* where he died, less 6 rows. 0xFF: not in this round */
extern uint8_t tried;               /* he has had a life in this round */

void game_start(uint16_t seed);
void island_start(void);            /* after island_open() */
void round_start(void);             /* after map_open() */
void life_start(void);
void life_end(void);

void clock_step(void);
void goal_step(void);
void phase_step(void);
void view_step(void);
void wings_shown(void);
void life(void);

/* What the rules ask of the screen and the sound. */
enum { SAY_GOAL, SAY_HURRY, SAY_COMPLETED, SAY_LIFE };
void say(uint8_t what);
void tune(uint8_t n);
void crystals_shown(void);
void all_crystals(void);            /* the game stops for a moment and celebrates */

#endif
