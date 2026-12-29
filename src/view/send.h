/* Pictures are made ahead, and the interrupt shows one in each frame. A picture is a list of sprites
 * and two registers. So all sprites change together, before the beam comes to them. */
#ifndef SEND_H
#define SEND_H

#include <stdint.h>

#define SENDS           2           /* one that waits, and one in the making */
#define SEND_BYTES      0x300       /* one after the other from the start of PAGE_SENDS */

typedef struct {
    uint8_t scroll, light;          /* NextReg 0x17 and 0x70 */
    uint8_t count;                  /* sprites from 0 on */
    uint8_t sprite[128 * 5];
} send_t;

extern volatile uint8_t sends_ready;    /* made, and not shown yet */
extern uint8_t send_make, send_show;    /* the number of the next to make, and to show */

void send_step(void);               /* the interrupt: shows the next one */
void sends_clear(void);

#endif
