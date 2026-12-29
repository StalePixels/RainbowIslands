/* What lies between the rules and the Next. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

extern volatile uint8_t frames;     /* counted by the interrupt */

void rules_window(void);            /* maps what the rules need */
void tables_copy(void);             /* once, when the original is in its pages */
void keys_read(void);
uint8_t orig_byte(uint16_t address);    /* maps and unmaps: for the loader only */
void frames_wait(uint8_t n);

/* Bank load. */
void *load_all(void);               /* the original, from the card. Returns 0, or the error */
void *load_island(void);            /* round_number: its file and its pictures */
void *load_round(void);             /* and its map */
/* Bank rules. */
void *do_tables(void);
void *do_game_start(void);
void *do_island_start(void);
void *do_round_start(void);
void *do_life_start(void);
void *do_life_end(void);
void *do_end_points(void);
void *do_pass(void);
/* Bank view. */
void *view_open(void);
void *view_round(void);             /* draws what is in view */
void *view_show(void);              /* the scene */
void *view_party(void);

#endif
