/* Compares the player with the original, step by step.
 * usage: sound STEPS [LIST]
 *   STEPS  before and after each step of the original: 0x5C56-0x5C5A, 0x5C06, then 0xC000-0xDFFF */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "player.h"

#define SIZE 0x2006

static uint8_t before[SIZE], after[SIZE];

const uint8_t *sound_data(uint16_t a) { return before + 6 + a - 0xC000; }
void ay_write(uint8_t r, uint8_t v) { (void)r, (void)v; }

int main(int argc, char **argv)
{
    unsigned step = 0, bad = 0, list = argc > 2 ? atoi(argv[2]) : 8, i, n, active = 0;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : 0;

    if (!f)
        return puts("cannot read the steps"), 2;
    while (fread(before, 1, SIZE, f) == SIZE && fread(after, 1, SIZE, f) == SIZE) {
        #define AT(b, a) ((b) + 6 + (a) - 0xC000)
        if (!step) {                /* from then on the player goes on by itself */
            player_open();
            player_state(AT(before, 0xDFDC), AT(before, 0xDFE1), AT(before, 0xD886), AT(before, 0xD711));
            memcpy(sound_ram.voices, AT(before, 0xDF73), sizeof sound_ram.voices);
            memcpy(sound_ram.effects, AT(before, 0xDE8F), sizeof sound_ram.effects);
            mixer = *AT(before, 0xDFDE);
        }
        effect_wish = before[0], tune_wish = before[3], tune_again = before[4], sound_off = before[5];
        if (AT(before, 0xDFE1)[0] == 0x20 && memcmp(sound_ram.voices, AT(before, 0xDF73), sizeof sound_ram.voices))
            player_silence();       /* the original stopped the sound between two steps */
        player_step();
        for (i = 0, n = 0; i < VOICES * VOICE_BYTES; ++i) {
            active += i % VOICE_BYTES == 12 && sound_ram.voices[i];
            if (sound_ram.voices[i] == AT(after, 0xDF73)[i])
                continue;
            if (!n++ && bad < list)
                printf("step %u:", step);
            if (bad < list && n < 9)
                printf(" voice %u +%u %02X, not %02X;", i / VOICE_BYTES, i % VOICE_BYTES, sound_ram.voices[i], AT(after, 0xDF73)[i]);
        }
        if (mixer != *AT(after, 0xDFDE) && ++n && bad < list)
            printf(" mixer %02X, not %02X;", mixer, *AT(after, 0xDFDE));
        if (n) {
            if (bad++ < list)
                puts("");
            memcpy(sound_ram.voices, AT(after, 0xDF73), sizeof sound_ram.voices);
        }
        ++step;
    }
    printf("%s: %u steps, %u voices at work, %u differ\n", argv[1], step, active, bad);
    return !step || bad;
}
