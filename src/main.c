/* The start-up, then the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "spooge.h"
#include "rules/level.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/scene.h"
#include "load/load.h"
#include "tune/tune_page.h"
#include "view/front.h"
#include "view/send.h"

#define BANK_LOAD       18
#define RULES(f)        sp_far16(f, SP_BANK16(BANK_RULES))
#define VIEW(f)         sp_far16(f, SP_BANK16(BANK_VIEW))
#define LOAD(f)         ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(BANK_LOAD)))
#define PASS_FRAMES     3
#define ROUNDS          28
#define TUNE_PLAY       0x81        /* it starts again at its end */

orig_read_t request;
static uint8_t vectors[63];         /* room for 32 bytes from a multiple of 32 on */

volatile uint8_t sound_wish, tune_ask, music_off;
static volatile uint8_t sound_held;
static uint8_t sixty;

/* Runs a function of the page of the sound, with the original's data. */
static void sound_do(void *(*f)(void))
{
    uint8_t old = sp_mmu_slot_get(7);

    sp_mmu_slot_map(7, PAGE_LAST);
    sp_far8(f, PAGE_TUNE);
    sp_mmu_slot_map(7, old);
}

/* The original plays 2 steps of its sound in a pass, and a pass is 3 frames. */
static void on_frame(void)
{
    static uint8_t third, sixth;

    /* at 60 frames a second, one in six does not count */
    if (sixty && ++sixth == 6) {
        sixth = 0;
        return;
    }
    ++frames;
    send_step();
    if (++third == PASS_FRAMES)
        third = 0;
    else if (!sound_held)
        sound_do(sound_step);
}

/* What the rules ask for. */
void sound(uint8_t n) { sound_wish = n; }
void tune(uint8_t n) { tune_ask = n; }
void crystals_shown(void) { panel_old = 1; }
void big_boss(object_t *o)
{
    boss_picture = o->sprite_base;
    boss_wide = o->w * 8;
}

/* The original turns all colours of the view round, and draws them again in the next pass. */
void flash_view(void) { view_flash = 1; }

/* The game stops while the seven crystals shine. */
void all_crystals(void)
{
    crystals_party = 1;
}

void say(uint8_t what)
{
    static const uint16_t says[] = { 0x61F4, 0x6205, 0x6216, 0x629D };

    message = says[what];
    panel_old = 1;
}

void map_change(uint8_t x, uint8_t y, uint8_t tile)
{
    *map_at(x, y) = tile;
    row_old = y;
    rows_old = 1;
}

/* S turns the music off and on. The effects stay. Returns 1 once for each press. */
static uint8_t music_key(void)
{
    static uint8_t was;
    uint8_t now = !(z80_inp(0xFDFE) & 2), fresh = now && !was;

    was = now;
    return fresh;
}

static void music_turn(void)
{
    music_off ^= 1;
    if (music_off)
        sound_do(sound_stop);
    else
        tune(TUNE_PLAY);
}

/* P holds the game. Then any control goes on, and Q ends it. Returns 1 at the end. */
static uint8_t hold_key(void)
{
    return !(z80_inp(0xDFFE) & 1);
}

static uint8_t held(void)
{
    uint8_t quit = 0;

    sound_do(sound_stop);
    sound_held = 1;
    while (hold_key())
        ;
    do {
        keys_read();
        quit = !(z80_inp(0xFBFE) & 1);
    } while (!quit && !hold_key() && !keys.side && !keys.height && !keys.fire);
    while (hold_key())
        ;
    sound_held = 0;
    if (!quit)
        tune(TUNE_PLAY);
    frames = 0;
    return quit;
}

/* A continue: the same round, with no score. */
static void go_on(void)
{
    uint8_t i;

    for (i = 0; i < 8; ++i)
        digits[i] = 0;
    lives = 2;
    lives_given = 0;
}

void end_points(void)
{
    rules_window();
    RULES(do_end_points);
}

static void game_run(void)
{
    uint8_t island = 0xFF;

    rules_window();
    RULES(do_game_start);
    do {
        if (island != round_number >> 2) {
            island = round_number >> 2;
            LOAD(load_island);
            RULES(do_island_start);
            VIEW(story_island);
        }
        LOAD(load_round);
        rules_window();
        RULES(do_round_start);
        do {
            rules_window();
            RULES(do_life_start);
            VIEW(front_round);
            panel_old = 1;
            view_flash = 0;
            VIEW(view_round);
            tune(TUNE_PLAY);
            frames = 0;
            do {
                keys_read();
                rules_window();
                view_flash = 0;
                RULES(do_pass);
                for (view_step3 = 0; view_step3 < PASS_FRAMES; ++view_step3)
                    VIEW(view_show);        /* waits for its turn */
                if (music_key())
                    music_turn();
                if (crystals_party)
                    VIEW(view_party);
                if (hold_key() && held())
                    return;
            } while (!(round_flags & (ROUND_DIED | ROUND_DONE)));
            if (round_flags & ROUND_DIED) {
                rules_window();
                RULES(do_life_end);
                if (lives & 0x80) {
                    sound_do(sound_stop);
                    if (!VIEW(front_over))
                        return;
                    go_on();
                }
            }
        } while (!(round_flags & ROUND_DONE));
    } while (++round_number < ROUNDS);
    sound_do(sound_stop);
    VIEW(story_end);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    while (LOAD(load_all))
        ;
    tables_copy();
    RULES(do_tables);
    VIEW(view_open);
    sound_do(sound_open);
    sixty = ZXN_READ_REG(0x05) & 0x04;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), on_frame);
    for (;;) {
        VIEW(front_title);
        game_run();
        sound_do(sound_stop);
        VIEW(front_best);
    }
}
