/* All that is not play: the title, the best scores, continues, and the text before a round.
 * The texts are the original's, in its own memory. */
#include <arch/zxn.h>
#include <z80.h>

#include "rules/level.h"
#include "game/pages.h"
#include "game/machine.h"
#include "game/scene.h"
#include "tune/tune_page.h"
#include "text.h"
#include "front.h"

#define MSG_TITLE       0x6124
#define MSG_CREDITS     0x6185
#define MSG_CONTINUE    0x6238
#define MSG_NO_MORE     0x625F
#define LAST_FILE(a)    ((uint8_t *)((a) - 0xC000 + AT_PARTS))
#define TXT_BEST        LAST_FILE(0xD0F6)   /* its rows are the scores: this text is the table */
#define TXT_ENTER       LAST_FILE(0xD0DB)
#define TXT_BEST_AGAIN  LAST_FILE(0xD101)
#define BEST_ROW(n)     LAST_FILE(0xD11E + 25 * (n))
#define LAST_NAME       LAST_FILE(0xD195)
#define ROWS            5
/* In a row: 8 digits, a code of 2 bytes, 3 of the round, a code of 2, 3 of the name. Then come the codes
 * of the next row, or the end: they stay. */
#define ROW_ROUND       10
#define ROW_NAME        15
#define ROW_BYTES       18
#define ALL_ISLANDS     0x7F

#define MOST_CREDITS    3
#define TURN_FRAMES     2           /* a turn of the original's wait */
#define TITLE_TURNS     255
#define PAGE_TURNS      208
#define COLOUR_PAIRS    15
#define TUNE_OVER       3
#define LAST_ROUND      28
#define LAST_ISLANDS    20          /* no continue from this round on, without the right item */

uint8_t credits, coins;
static uint8_t phase_of_colours, coin_was, last_mapped;

/* The original's page of texts, and the last file for those of the title. */
static void texts(uint8_t last)
{
    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
    ZXN_WRITE_MMU1(last ? PAGE_LAST : PAGE_ORIG + 4);
    last_mapped = last;
}

static uint8_t key(uint16_t port, uint8_t bit)
{
    return !(z80_inp(port) & bit);
}

static void credit_show(void)
{
    text_at(31, 23, 0x47);
    text_small();
    text_char('0' + credits);
}

/* Colours go through the name of the game. */
static void colours_turn(void)
{
    const uint8_t *c = orig(0xBA2A);
    uint8_t i, n;

    phase_of_colours = (phase_of_colours - 1) & 7;
    n = phase_of_colours;
    for (i = 0; i < COLOUR_PAIRS; ++i) {
        if (c[n] == 0xFF)
            n = 0;
        text_colour(1 + 2 * i, 6, 2, 2, c[n++]);
    }
}

/* Waits, and takes credits. Returns 1 when somebody starts. */
static uint8_t turns(uint8_t n, uint8_t title)
{
    uint8_t coin;

    for (; n; --n) {
        if (title)
            colours_turn();
        frames_wait(TURN_FRAMES);
        keys_read();
        coin = keys.height < 0 || key(0xBFFE, 1);
        if (coin && !coin_was && coins) {
            --coins;
            ++credits;
            credit_show();
        }
        coin_was = coin;
        if (keys.fire && credits) {
            --credits;
            return 1;
        }
    }
    return 0;
}

static uint8_t page(const uint8_t *text, uint8_t n, uint8_t title)
{
    title_letters(title);
    text_run(text);
    credit_show();
    if (turns(n, title))
        return 1;
    text_fade();
    return 0;
}

void *front_title(void)
{
    view_hide();
    frames = 0;
    credits = 0;
    coins = MOST_CREDITS;
    for (;;) {
        texts(0);
        if (page((const uint8_t *)MSG_TITLE, TITLE_TURNS, 1) || page((const uint8_t *)MSG_CREDITS, PAGE_TURNS, 0))
            break;
        texts(1);
        if (page(TXT_BEST, PAGE_TURNS, 0))
            break;
    }
    text_clear(2, 22);
    return 0;
}

/* The round and "ready", before each life. */
void *front_round(void)
{
    uint8_t n = round_number + 1;

    view_hide();
    texts(0);
    text_clear(0, 24);
    text_message(MSG_PANEL);
    text_message(MSG_ROUND);
    text_at(16, 10, 0x47);
    text_char(n >= 10 ? '0' + n / 10 : ' ');
    text_char('0' + n % 10);
    frames = 0;
    frames_wait(100);
    text_clear(2, 20);
    return 0;
}

/* --- the best scores --- */

static void score_text(uint8_t *to)
{
    uint8_t i, seen = 0;

    for (i = 0; i < 8; ++i) {
        seen |= digits[i];
        to[i] = seen || i >= 6 ? '0' + digits[i] : ' ';
    }
}

/* The keys change a letter, go to another, and fire takes it. */
static void name_enter(uint8_t y, uint8_t *name)
{
    uint8_t at = 0, i, blink = 0, *last = LAST_NAME;

    for (i = 0; i < 3; ++i)
        name[i] = last[i];
    for (;;) {
        text_at(26, y, 0x47);
        text_small();
        for (i = 0; i < 3; ++i)
            text_char(i == at && ++blink & 4 ? ' ' : name[i]);
        frames = 0;
        frames_wait(5);
        keys_read();
        if (keys.fire_new) {
            if (++at == 3)
                break;
        } else if (keys.height) {
            name[at] += keys.height < 0 ? 1 : -1;
            if (name[at] > 'Z')
                name[at] = 'A';
            if (name[at] < 'A')
                name[at] = 'Z';
        } else if (keys.side) {
            if (keys.side < 0 && at)
                --at;
            else if (keys.side > 0 && at < 2)
                ++at;
        }
    }
    text_at(26, y, 0x47);
    for (i = 0; i < 3; ++i) {
        last[i] = name[i];
        text_char(name[i]);
    }
}

/* Puts the score in the table. With ask, he gives his name, and the table shows. */
static void best_scores(uint8_t ask)
{
    uint8_t text[8], i, k, n = ROWS, *row, *from;

    texts(1);
    score_text(text);
    while (n) {
        row = BEST_ROW(n - 1);
        for (i = 0; i < 8 && text[i] == row[i]; ++i)
            ;
        if (i == 8 || text[i] < row[i])
            break;
        --n;
    }
    if (n < ROWS) {
        for (i = ROWS - 1; i > n; --i) {
            row = BEST_ROW(i);
            from = BEST_ROW(i - 1);
            for (k = 0; k < ROW_BYTES; ++k)
                row[k] = from[k];
        }
        row = BEST_ROW(n);
        for (i = 0; i < 8; ++i)
            row[i] = text[i];
        i = round_number + 1;
        if (i > LAST_ROUND)
            i = LAST_ROUND;                     /* he saw an ending */
        if (round_number >= LAST_ROUND && big_crystals == ALL_ISLANDS) {
            row[ROW_ROUND] = 'A';
            row[ROW_ROUND + 1] = 'L';
            row[ROW_ROUND + 2] = 'L';
        } else {
            row[ROW_ROUND + 1] = i >= 10 ? '0' + i / 10 : ' ';
            row[ROW_ROUND + 2] = '0' + i % 10;
        }
        row += ROW_NAME;
        row[0] = 'C';
        row[1] = 'N';
        row[2] = 'T';
    }
    if (!ask)
        return;
    view_hide();
    text_clear(2, 22);
    if (n < ROWS) {
        text_run(TXT_ENTER);
        text_run(TXT_BEST_AGAIN);
        tune_ask = 6;
        name_enter(12 + 2 * n, BEST_ROW(n) + ROW_NAME);
    } else {
        text_run(TXT_BEST);
    }
    frames = 0;
    frames_wait(200);
    text_fade();
}

void *front_best(void)
{
    best_scores(1);
    return 0;
}

/* The game is over. Returns 1 when he goes on. */
void *front_over(void)
{
    uint8_t n;

    view_hide();
    texts(0);
    text_clear(2, 20);
    text_message(MSG_GAME_OVER);
    tune_ask = TUNE_OVER;
    frames = 0;
    frames_wait(220);
    if (!(credits | coins))
        return 0;
    text_clear(2, 20);
    if (round_number >= LAST_ISLANDS && !continues_deeper) {
        text_message(MSG_NO_MORE);
        frames = 0;
        frames_wait(250);
        return 0;
    }
    text_message(MSG_CONTINUE);
    credit_show();
    frames = 0;
    for (n = 9; n; --n) {
        text_large(15, 12, 0x42, '0' + n);
        if (turns(24, 0)) {
            best_scores(0);
            text_clear(2, 22);
            return (void *)1;
        }
        if (keys.side)
            break;
    }
    return 0;
}
