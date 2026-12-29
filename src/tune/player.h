/* Plays the original's tunes and effects from its own tables. docs/map.md has their form. */
#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>

#define VOICES          3
#define VOICE_BYTES     35
#define EFFECTS         19
#define EFFECT_BYTES    12

/* The voices come right after the effects, as in the original: one of its tunes has an
 * instrument after the last effect, and so plays what voice 0 has. */
typedef struct {
    uint8_t effects[EFFECTS * EFFECT_BYTES];        /* a copy: a note goes in its instrument */
    uint8_t voices[VOICES * VOICE_BYTES];
} sound_ram_t;
extern sound_ram_t sound_ram;
extern uint8_t effect_wish, tune_wish, tune_again, sound_off;
extern uint8_t mixer;

void player_open(void);
void player_step(void);             /* one step. In play the original does 2 in 3 frames */
void player_silence(void);

#ifndef __SDCC
void player_state(const uint8_t *at, const uint8_t *mode, const uint8_t *s, const uint8_t *left);
#endif

/* The original's bank 1, from 0xC000. */
const uint8_t *sound_data(uint16_t address);
void ay_write(uint8_t reg, uint8_t value);

#endif
