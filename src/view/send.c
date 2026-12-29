/* The frame interrupt's part of the view. In main memory. */
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/pages.h"
#include "send.h"

volatile uint8_t sends_ready;
uint8_t send_make, send_show;

#define AT_MMU7         0xE000

/* Writes the attributes of count sprites, 5 bytes each, from sprite 0 on. count is not 0.
 * Keeps nothing but IX and IY. */
static void sprites_write(const uint8_t *from, uint8_t count) __naked __z88dk_callee __preserves_regs(iyl, iyh)
{
    (void)from, (void)count;
    /* the same in C:
     *     IO_SPRITE_SLOT = 0;
     *     do {
     *         for (i = 0; i < 5; ++i)
     *             IO_SPRITE_ATTRIBUTE = *from++;
     *     } while (--count);
     */
    __asm
    pop de                      ; return address
    pop hl                      ; from
    dec sp
    pop af                      ; A = count
    push de
    ld e, a
    ld bc, 0x303B
    xor a
    out (c), a
    ld c, 0x57
sprites_write_next:
    outi
    outi
    outi
    outi
    outi
    dec e
    jr nz, sprites_write_next
    ret
    __endasm;
}

void send_step(void)
{
    const send_t *s;
    uint8_t old;

    if (!sends_ready)
        return;
    old = sp_mmu_slot_get(7);
    sp_mmu_slot_map(7, PAGE_SENDS);
    s = (const send_t *)(AT_MMU7 + (uint16_t)send_show * SEND_BYTES);
    ZXN_NEXTREGA(0x17, s->scroll);
    ZXN_NEXTREGA(0x70, s->light);
    if (s->count)
        sprites_write(s->sprite, s->count);
    sp_mmu_slot_map(7, old);
    if (++send_show == SENDS)
        send_show = 0;
    --sends_ready;
}

void sends_clear(void)
{
    intrinsic_di();
    sends_ready = send_make = send_show = 0;
    intrinsic_ei();
}
