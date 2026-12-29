/* Where the game is on the original's disk. docs/map.md has the whole of it. */
#ifndef DISK_LAYOUT_H
#define DISK_LAYOUT_H

#include <stdint.h>

#define SECTOR_SIZE     512
#define TRACK_SECTORS   9
#define TRACK_BYTES     4864UL      /* in the file: a header of 256 bytes, and the sectors */

#define PROGRAM_SECTOR  2
#define PROGRAM_SECTORS 47
#define PROGRAM_AT      0xA200
#define PACKED_AT       0xA3DB
#define UNPACKED_AT     0x5B00

#define FILES_SECTOR    0xDF        /* seven islands, then the ending */
#define FILE_SECTORS    16
#define FILES           8

/* The place in the disk image of a sector, counted from 0. The image has no tracks 14, 16, 18. */
uint32_t sector_offset(uint16_t sector);

/* Unpacks: after three zeros comes how many more there are, plus 1. next() gives the packed
 * bytes, and put() takes the unpacked ones, from UNPACKED_AT to 0xFFFF. */
void unpack(uint8_t (*next)(void), void (*put)(uint8_t));

#endif
