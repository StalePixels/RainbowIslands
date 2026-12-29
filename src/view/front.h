#ifndef FRONT_H
#define FRONT_H

/* Bank view. */
void *front_title(void);        /* until a game starts */
void *front_round(void);
void *front_over(void);         /* 1: he continues */
void *front_best(void);

void *story_island(void);       /* before the first round of an island */
void *story_end(void);          /* after the last round */

void end_points(void);          /* main.c: points for a life at the end */

/* view.c */
void view_hide(void);           /* text only, on black */
void title_letters(uint8_t title);      /* the letters of two rows on the title have one shade */
void page_hide(void);           /* nothing shows */
void screen_paint(uint8_t sea); /* the ULA's screen in shades on Layer 2. sea: blue paper is behind it */
void page_show(uint8_t sea);    /* that picture, before a night sky or the sea, and the ULA over it */
void cell_clear(uint8_t cell_x, uint8_t cell_y);
void island_colour(uint8_t cell_x, uint8_t cell_y);
void island_blink(uint8_t cell_x, uint8_t cell_y);

#endif
