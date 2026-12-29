/* The phases of a round, the view, the score, and what special items give. */
#include "round.h"

#define HI(v)           ((uint8_t)((v) >> 8))
#define CLOCK           17
#define EVENT_HURRY     7
#define AMOUNTS         0xB91A
#define RANKS           0xF157
#define FIRST_RANKED    0x2F
#define POWERS          0x6A67      /* for each special item: where its code was, and flags */
#define CHEST_SCRIPTS   0xC088
#define BOSS_SCRIPT     0x40
#define MOST_LIVES      9
#define POINTS_SPECIAL  0x0E
#define POINTS_TOP      0x15
#define ALL_CRYSTALS    0x7F

uint8_t phase, phase_time, goal_row, view_limit, water, clock_passes;
int8_t view_wish;
uint8_t gear_kept, crystal_next, item_fixed_next;

void clock_step(void)
{
    slow_tick = 0;
    if (++clock_passes >= CLOCK) {
        clock_passes = 0;
        slow_tick = 0xFF;
    }
    if (all_held)
        --all_held;
}

/* --- the score --- */

void life(void)
{
    if (lives == MOST_LIVES) {
        score(POINTS_TOP);
        return;
    }
    ++lives;
    say(SAY_LIFE);
    sound(7);
}

/* A life for the first digit at each of two places. */
static void life_for(uint8_t digit, uint8_t bit)
{
    if (digit && !(lives_given & bit)) {
        lives_given |= bit;
        if (lives != MOST_LIVES)
            life();
    }
}

void score(uint8_t n)
{
    uint8_t what = *orig(AMOUNTS + n), add = what & 15, i = (what >> 5) + 1, d;
    int8_t order = 0;

    while (i--) {
        d = digits[i] + add;
        add = d >= 10;
        digits[i] = add ? d - 10 : d;
    }
    if (add)
        for (i = 0; i < 8; ++i)
            digits[i] = 9;
    for (i = 0; i < 8 && !order; ++i)
        order = digits[i] - best_digits[i];
    if (order > 0)
        for (i = 0; i < 8; ++i)
            best_digits[i] = digits[i];
    life_for(digits[2], 1);
    life_for(digits[1], 2);
}

/* Counts. When a counter is full, its item comes next, unless a better one waits. */
void event(uint8_t n)
{
    uint8_t *c = counters + 3 * n;

    if (++c[0] != c[1])
        return;
    c[0] = 0;
    if (c[2] && *orig(RANKS - FIRST_RANKED + special_waits) < *orig(RANKS - FIRST_RANKED + c[2]))
        special_waits = c[2];
}

/* --- special items --- */

static void crystal(uint8_t n)
{
    if (n >= crystal_next) {
        if (n > crystal_next) {
            crystal_next = 0xFF;
        } else if (++crystal_next == 7) {
            hero.gear |= GEAR_ORDER;
            crystal_next = 0xFF;
        }
    }
    sound(3);
    if (crystals == ALL_CRYSTALS)
        return;
    crystals |= 1 << n;
    if (crystals != ALL_CRYSTALS) {
        crystals_shown();
        return;
    }
    big_crystals |= 1 << (round_number >> 2);
    say(SAY_COMPLETED);
    life();
    all_crystals();
    sound(8);
    crystals_shown();
}

/* A thing that finds its place by itself. */
static void send(uint8_t script)
{
    object_make(script, 0xBA, 0x33, 0);
}

void wings_shown(void)
{
    object[wing_object[0] - 1].flags |= OBJ_SEEN;
    object[wing_object[1] - 1].flags |= OBJ_SEEN;
}

static void one_more_rainbow(void)
{
    if ((hero.gear & GEAR_MORE) < 2)
        ++hero.gear;
    event(0);
}

void special(uint8_t kind)
{
    const uint8_t *p;
    uint8_t bits;

    score(POINTS_SPECIAL);
    if (kind < FIRST_RANKED) {
        crystal(kind - FIRST_CRYSTAL);
        return;
    }
    p = orig(POWERS + 2 * (kind - FIRST_RANKED));
    bits = 1 << (p[1] & 7);
    if (p[1] & 8)
        hero.bonus |= bits;
    else if (p[1] & 7)
        hero.gear |= bits;
    if (p[1] >> 4)
        event(p[1] >> 4);
    sound(4);
    switch (p[0]) {
    case 0x00: send(0x10); send(0x10); send(0x11); send(0x11); break;
    case 0x14: hero.stars = 16; break;
    case 0x1A: all_held = 0x88; break;
    case 0x20: shield = 0xFF; break;
    case 0x26: item_fixed = 0x3B; break;
    case 0x2C: stars_start(taken_x, taken_y, 1); break;
    case 0x35: stars_start(taken_x, taken_y, 0); break;
    case 0x3E:
        crystals = ALL_CRYSTALS;
        crystal_next = 0xFF;
        hero.gear |= GEAR_ORDER;
        crystals_shown();
        break;
    case 0x50: gear_kept |= 1; one_more_rainbow(); break;
    case 0x52: one_more_rainbow(); break;
    case 0x65: gear_kept |= GEAR_FAST; event(1); break;
    case 0x67: event(1); break;
    case 0x6C: gear_kept |= GEAR_WINGS; wings_shown(); break;
    case 0x6E: wings_shown(); break;
    case 0x71: gear_kept |= GEAR_RED; send(0x0F); break;
    case 0x78: send(0x0E); break;
    case 0x7D: send(0x13); break;
    case 0x82: gear_kept |= GEAR_SHOES; event(2); break;
    case 0x84: event(2); break;
    case 0x89: item_fixed = 0x27; break;
    case 0x8D: item_fixed = 0x26; break;
    case 0x93: send(0x12); break;
    case 0x98: continues_deeper = 0xFF; break;
    case 0x9E: item_fixed_next = 0x27; break;
    case 0xA4: lives_given = 3; score(0x16); break;
    }
}

/* --- the phases --- */

static void next_phase(uint8_t time)
{
    ++phase;
    phase_time = time;
}

void boss_beaten(void)
{
    phase = BOSS_DIES;
    phase_time = 0x33;
    score(POINTS_TOP);
    if (big_crystals == ALL_CRYSTALS) {
        say(SAY_COMPLETED);
        sound(8);
    } else {
        sound(10);
    }
    say(SAY_LIFE);
}

void goal_step(void)
{
    uint8_t row = HI(object[hero_object - 1].y);

    if (round_flags & (ROUND_SAFE | ROUND_GOAL) || goal_row < row || (goal_row == row && hero.state != STAND))
        return;
    round_flags |= ROUND_GOAL;
    items_all_go = 1;
    phase = CLEARS;
    phase_time = 0x11;
    view_wish = -12;
    hero.bonus &= BONUS_STEPS | BONUS_LANDINGS | BONUS_BREAKS;
    if ((round_number & 3) == 3) {
        round_flags |= ROUND_BOSS;
        tune(0x82);
    } else {
        say(SAY_GOAL);
        tune(4);
    }
}

static void water_sinks(void)
{
    water = water + 8 < WATER_OUT ? water + 8 : WATER_OUT;
}

static void chests_come(void)
{
    water = WATER_OUT;
    phase = CHESTS;
    phase_time = 0x51;
}

void phase_step(void)
{
    object_t *o;

    if (phase == PLAY && !slow_tick)
        return;
    if (--phase_time) {
        if (phase == CLEARS || phase == BOSS_DIES)
            water_sinks();
        else if (phase == CHESTS && !(phase_time & 7))
            object_make(*orig(CHEST_SCRIPTS - 1 + (phase_time >> 3)), 15, view_top + 0x16, 0);
        return;
    }
    switch (phase) {
    case PLAY:
        next_phase(0x55);
        say(SAY_HURRY);
        event(EVENT_HURRY);
        sound(12);
        if (!(round_flags & ROUND_BOSS))
            items_all_go = 1;
        break;
    case HURRY:
        next_phase(0x88);
        round_flags |= ROUND_ENDS;
        hero.bonus = 0;
        break;
    case WATER_NEAR:
        next_phase(6);
        break;
    case WATER_RISES:
        phase_time = 6;
        if (water != 0x10) {
            --water;
            if ((water >> 3) + 5 >= (uint8_t)(HI(object[hero_object - 1].y) - view_top + 6))
                break;
        }
        if (!(round_flags & ROUND_SAFE))
            object[hero_object - 1].flags |= OBJ_HIT;
        break;
    case CLEARS:
        if (!(round_flags & ROUND_BOSS)) {
            chests_come();
            break;
        }
        phase = PLAY;
        phase_time = 0x28;
        boss_bar = 0;
        o = object_make(BOSS_SCRIPT, 12, view_top + 4, 0);
        boss_object = o ? (uint8_t)(o - object) + 1 : 0;
        break;
    case CHESTS:
        next_phase(0x66);
        break;
    case LEAVES:
        round_flags |= ROUND_DONE;
        break;
    case BOSS_DIES:
        tune(5);
        chests_come();
        break;
    }
}

/* The view follows him, at most a row in each pass. */
void view_step(void)
{
    uint16_t y = object[hero_object - 1].y, top = (uint16_t)((uint8_t)(view_top + 7) << 8);
    uint8_t to;

    if (!(round_flags & ROUND_GOAL)) {
        if (y >= top + 0x900)
            view_wish = 8;
        else if (y < top)
            view_wish = hero.state == RISE ? HI(hero.jump_y - y) - 8 : -4;
    }
    view_turn = 0;
    if (round_flags & ROUND_STILL || !view_wish)
        return;
    if (view_wish > 0) {
        --view_wish;
        to = view_top + 1;
        if (to > LOWEST_VIEW)
            return;
        view_turn = 1;
    } else {
        ++view_wish;
        to = view_top - 1;
        if (to <= view_limit)
            return;
        view_turn = -1;
    }
    view_top = to;
}
