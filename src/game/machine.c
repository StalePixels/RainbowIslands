/* The pages of the rules, the keys, and the original's small tables. */
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "rules/level.h"
#include "game/pages.h"
#include "game/machine.h"
#include "game/scene.h"

uint8_t things, scene_top, scene_top_was, view_step3, panel_old, row_old, rows_old, view_flash, crystals_party;
uint8_t pictures_used, boss_picture, boss_wide;
uint16_t message;
volatile uint8_t frames;

/* The tables of the original above its 0xB000 that the rules read: address and length. */
static const uint16_t kept[][2] = {
    { 0xB91A, 23 }, { 0xBA2A, 8 }, { 0xBCC9, 72 }, { 0xC088, 10 }, { 0xC1C9, 12 }, { 0xCA29, 146 }, { 0xCE9B, 24 },
    { 0xD5D8, 34 }, { 0xE4BA, 21 }, { 0xEF15, 16 }, { 0xF114, 20 }, { 0xF128, 76 }
};
#define KEPT            12
#define KEPT_BYTES      462
#define COUNTERS        0xF172
#define BEST_SCORE      0x5E72
#define ROM_FIRST       0x300       /* the original takes its random numbers from the ROM */
#define ROM_BYTES       0x500
/* Free places in the original's page at 0x6000: its tables of cells at 0x7100, and from 0x7800 on its
 * map. Ours are in other pages. 0x7400 to 0x76C5 stays: texts and tables are there. */
#define LOW_COPY        0x7100      /* the words and signs of its texts, from 0x5F00 */
#define GEMS_COPY       0x7200      /* the tiles of a crystal */
#define GEMS            0xFA50
#define GEMS_BYTES      32
#define ROM_COPY        0x7800
#define FONT_FIRST      0x3D00      /* the ROM's characters, from 32 on. The original prints with them */
#define FONT_BYTES      0x300
#define FONT_COPY       0x7D00

static uint8_t tables[KEPT_BYTES], counter_ram[51];

uint8_t orig_byte(uint16_t a)
{
    return sp_peek(a & 0x1FFF, PAGE_ORIG + (uint8_t)(a >> 13));
}

const uint8_t *orig(uint16_t a)
{
    const uint8_t *p = tables;
    uint8_t i;

    if (a < 0x8000)
        return (const uint8_t *)a;
    if (a < 0xA000)
        return (const uint8_t *)(a - 0x8000 + AT_PARTS);
    for (i = 0; i < KEPT; ++i) {
        if (a >= kept[i][0] && a < kept[i][0] + kept[i][1])
            return p + (a - kept[i][0]);
        p += kept[i][1];
    }
    return tables;
}

uint8_t rom_byte(uint16_t a)
{
    return *(const uint8_t *)(a - ROM_FIRST + ROM_COPY);
}

void rules_window(void)
{
    ZXN_WRITE_MMU0(PAGE_MAP);
    ZXN_WRITE_MMU1(PAGE_ORIG + 4);
    ZXN_WRITE_MMU2(PAGE_WORK);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}

void tables_copy(void)
{
    uint8_t i, *to = tables;
    uint16_t n;

    for (i = 0; i < KEPT; ++i)
        for (n = 0; n < kept[i][1]; ++n)
            *to++ = orig_byte(kept[i][0] + n);
    for (i = 0; i < sizeof counter_ram; ++i)
        counter_ram[i] = orig_byte(COUNTERS + i);
    ZXN_WRITE_MMU0(255);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
    for (n = 0; n < 0x100; ++n)
        *(uint8_t *)(LOW_COPY + n) = orig_byte(0x5F00 + n);
    for (n = 0; n < GEMS_BYTES; ++n)
        *(uint8_t *)(GEMS_COPY + n) = orig_byte(GEMS + n);
    for (n = 0; n < ROM_BYTES; ++n)
        *(uint8_t *)(ROM_COPY + n) = *(const uint8_t *)(ROM_FIRST + n);
    for (n = 0; n < FONT_BYTES; ++n)
        *(uint8_t *)(FONT_COPY + n) = *(const uint8_t *)(FONT_FIRST + n);
    rules_window();
    for (n = 0; n < 0x2000; ++n)
        *(uint8_t *)(AT_WORK + n) = 0;
    for (i = 0; i < 8; ++i)
        best_digits[i] = orig_byte(BEST_SCORE + i);
    births = (uint8_t *)AT_PARTS;
    counters = counter_ram;
    arc_table = orig(0xBCD5);
    side_table = orig(0xF114);
    bow_parts = orig(0x6896);
    bow_tiles = orig(0x68CE);
    item_looks = orig(0x6906);
}

/* The original's keys: K L left right, A jump, Z down, SPACE to B rainbow. The cursor keys of
 * the first Sinclair stick, and a Kempston stick. */
void keys_read(void)
{
    static uint8_t fire_was;
    uint8_t stick = z80_inp(0x001F), sinclair = ~z80_inp(0xEFFE), row = ~z80_inp(0xBFFE);
    uint8_t fire = (~z80_inp(0x7FFE) & 0x1F) || (sinclair & 0x01) || (stick & 0x10);
    int8_t was = keys.height;

    if (stick & 0xE0)               /* nothing is connected */
        stick = 0;
    keys.side = ((row & 0x02) || (sinclair & 0x08) || (stick & 0x01)) - ((row & 0x04) || (sinclair & 0x10) || (stick & 0x02));
    keys.height = ((~z80_inp(0xFEFE) & 0x02) || (sinclair & 0x04) || (stick & 0x04))
        - ((~z80_inp(0xFDFE) & 0x01) || (sinclair & 0x02) || (stick & 0x08));
    keys.height_new = keys.height != was ? keys.height : 0;
    keys.fire_new = fire && !fire_was;
    keys.fire = fire;
    fire_was = fire;
}

void frames_wait(uint8_t n)
{
    while (frames < n)
        ;
    frames = 0;
}
