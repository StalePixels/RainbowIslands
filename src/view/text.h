/* Text on the ULA screen, over the map. Black is clear there. */
#ifndef TEXT_H
#define TEXT_H

#include <stdint.h>

/* The original's messages, by their address. */
#define MSG_GAME_OVER   0x6229
#define MSG_ROUND       0x61E0
#define MSG_GOAL        0x61F4
#define MSG_HURRY       0x6205
#define MSG_COMPLETED   0x6216
#define MSG_LIVES       0x627E
#define MSG_LIFE        0x629D
#define MSG_CRYSTALS    0x62AC
#define MSG_PANEL       0x7620

void text_open(void);               /* clears the screen */
void text_message(uint16_t a);      /* runs a message of the original. Its page must be at 0x6000 */
void text_run(const uint8_t *p);    /* the same, from any place */
void text_clear(uint8_t y, uint8_t h);      /* rows of the screen */
void text_lives(uint8_t n);         /* a sign for each, 9 at most */
void text_place(uint8_t x, uint8_t y);
void text_ink(uint8_t colour);
void text_word(uint8_t n);          /* a word of the original's list */
void text_fade(void);
extern uint8_t text_over;       /* there is a picture on Layer 2: letters clear their cells */
void text_small(void);              /* the next characters are small ones of the ROM */
void text_large(uint8_t x, uint8_t y, uint8_t colour, uint8_t c);
void text_at(uint8_t x, uint8_t y, uint8_t colour);
void text_char(uint8_t c);          /* one character, and on to the next cell */
void text_digits(uint8_t x, uint8_t y, const uint8_t *d);   /* a score: 8 digits */
void text_colour(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);

#endif
