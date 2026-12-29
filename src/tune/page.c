/* What main memory calls in the page of the sound. The original's bank 1 is at 0xE000 then. */
#include <arch/zxn.h>
#include <z80.h>

#include "player.h"
#include "tune_page.h"

const uint8_t *sound_data(uint16_t address)
{
    return (const uint8_t *)(address + 0x2000);
}

void ay_write(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

void *sound_open(void)
{
    player_open();
    return 0;
}

void *sound_step(void)
{
    if (sound_wish) {
        effect_wish = sound_wish;
        sound_wish = 0;
    }
    if (tune_ask) {
        tune_wish = tune_ask;
        tune_ask = 0;
    }
    sound_off = music_off;
    player_step();
    return 0;
}

void *sound_stop(void)
{
    player_silence();
    return 0;
}
