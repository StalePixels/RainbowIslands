/* An island and its rounds, from the player's file. */
#ifndef LEVEL_H
#define LEVEL_H

#include "round.h"

#define ISLAND_AT       0x97C0          /* where the original has an island's file */

/* The island's file, and the parts that it is taken into, from BIRTHS_AT. */
extern const uint8_t *island_file;
extern uint8_t tile_colour[128];
extern uint8_t *round_list;             /* the round's places, births and hidden items */
extern uint16_t map_rows;               /* of the round that is loaded */

void island_open(void);                 /* takes the file apart into births[] */
uint16_t map_sprites(void);             /* the address of the list of its sprites */
void map_open(uint8_t r);               /* gets ready to unpack the map of round r, 0 to 3 */
void map_unpack(uint8_t *to);           /* 8K: 256 rows of 32. The round is the last map_rows of them */

#endif
