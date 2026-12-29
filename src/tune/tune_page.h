/* The sound, for main memory. */
#ifndef TUNE_PAGE_H
#define TUNE_PAGE_H

#include <stdint.h>

#define PAGE_TUNE       31

extern volatile uint8_t sound_wish, tune_ask;       /* in main memory: what plays next */
extern volatile uint8_t music_off;                  /* he wants no tunes */

/* Page tune: sp_far8(f, PAGE_TUNE), with the original's bank 1 in MMU7. */
void *sound_open(void);
void *sound_step(void);
void *sound_stop(void);

#endif
