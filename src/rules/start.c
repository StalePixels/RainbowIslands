/* The start of a game, an island, a round and a life. */
#include "level.h"

#define EVENT_LIFE      5
#define EVENT_ROUND     4
#define EVENT_ROUND_TOO 16
#define FIRST_SPECIAL   0x43
#define PLACES          4
#define VIEW_OVER_HIM   10
#define BORN_ROWS       28
#define SHIELD_AGAIN    0x44

uint8_t died_row, tried;

static uint16_t word_at(const uint8_t *p)
{
    return p[0] | (uint16_t)p[1] << 8;
}

/* What he does not keep from one life to the next. */
static void forget(void)
{
    item_order = 0;
    item_next_plain = 0;
    special_waits = FIRST_SPECIAL;
}

void game_start(uint16_t seed)
{
    uint8_t i;

    round_number = lives_given = 0;
    gear_kept = hero.gear = hero.bonus = 0;
    item_order = special_waits = 0;
    crystals = crystal_next = big_crystals = 0;
    continues_deeper = item_fixed_next = 0;
    lives = 2;
    random_at = seed;
    for (i = 0; i < 8; ++i)
        digits[i] = 0;
}

void island_start(void)
{
    crystals = crystal_next = 0;
    hero.gear &= ~GEAR_ORDER;
}

/* Clears a flag in the x of each entry of a list, from its start: 0xFF is before it, 0 after. */
static void list_clear(uint8_t *p, uint8_t flag)
{
    while (*p != 0xFF)
        p -= 3;
    for (p += 3; *p; p += 3)
        p[1] &= ~flag;
}

void round_start(void)
{
    view_limit = -(uint8_t)map_rows;
    died_row = 0xFF;
    hidden_at = round_list + word_at(round_list);
    born_at = round_list + word_at(round_list + 2);
    list_clear(hidden_at, BIRTH_GONE);
    list_clear(born_at, BIRTH_GONE);
    event(EVENT_ROUND);
    event(EVENT_ROUND_TOO);
    tried = 0;
}

static void lists_empty(void)
{
    uint8_t i;

    bow_first = bow_last = bow_count = 0;
    bow_free = 1;
    for (i = 0; i < RAINBOWS; ++i)
        rainbow[i].next = i + 1 < RAINBOWS ? i + 2 : 0;
    item_first = item_last = item_count = 0;
    item_free = 1;
    for (i = 0; i < ITEMS; ++i)
        item[i].next = i + 1 < ITEMS ? i + 2 : 0;
    object_first = object_last = object_count = 0;
    object_free = 1;
    for (i = 0; i < OBJECTS; ++i)
        object[i].next = i + 1 < OBJECTS ? i + 2 : 0;
}

static uint8_t number(const object_t *o)
{
    return (uint8_t)(o - object) + 1;
}

void life_start(void)
{
    const uint8_t *place = round_list + word_at(round_list + 4) + 6;
    uint8_t i, x, y, *cell = (uint8_t *)layer;
    uint16_t n;

    phase = round_flags = items_all_go = hero.state = shield = 0;
    water = WATER_OUT;
    hero.arc = 0;
    hero.arc_height = 0;
    item_fixed = item_fixed_next ? item_fixed_next : round_list[6];
    if (!special_waits)
        special_waits = FIRST_SPECIAL;
    for (n = 0; n < 32 * 32; ++n)
        *cell++ = 0;
    i = 0;
    do
        under[i] = above[i] = piece[i] = 0;
    while (++i);
    lists_empty();

    /* the place under where he died: the last is the lowest */
    goal_row = place[1];
    for (i = PLACES - 1; i && (uint8_t)(died_row - 1) >= place[1]; --i)
        place -= 2;
    x = place[0];
    y = place[1];
    phase_time = round_list[7];
    if (tried) {
        shield = SHIELD_AGAIN;
        phase_time = (uint16_t)phase_time * *orig(0x65A9 + i) >> 8;
    }
    tried = 0xFF;

    hero_object = number(object_make(0, x, y, 0));
    opener_object = number(object_make(4, x, y, 0));
    wing_object[0] = number(object_make(0x89, x, y, 0));
    wing_object[1] = number(object_make(0x0A, x, y, 0));
    star_object = number(object_make(0x0B, x, y, 0));
    list_clear(hidden_at, BIRTH_ALIVE);
    list_clear(born_at, BIRTH_ALIVE);

    /* all that is in view at the start */
    view_wish = 0;
    view_turn = -1;
    view_top = y - VIEW_OVER_HIM;
    if (view_top > LOWEST_VIEW)
        view_top = LOWEST_VIEW;
    if (view_top <= view_limit)
        view_top = view_limit + 1;
    view_top += BORN_ROWS - 4;
    for (i = 0; i < BORN_ROWS; ++i, --view_top)
        births_step();
    view_top += 4;
    marks_clear();
    objects_step();
    hero.bonus = 0;
    hero.gear = (hero.gear & ~(GEAR_WINGS | GEAR_RED)) | (gear_kept & (GEAR_WINGS | GEAR_RED));
    if (hero.gear & GEAR_WINGS)
        wings_shown();
    if (hero.gear & GEAR_RED)
        object_make(0x0F, x, y, 0);
}

void life_end(void)
{
    died_row = (object[hero_object - 1].y >> 8) - 6;
    forget();
    hero.gear = (gear_kept & 0x0F) | (hero.gear & GEAR_ORDER);
    if (round_flags & ROUND_BOSS)
        hero.gear &= ~GEAR_ORDER;
    event(EVENT_LIFE);
    --lives;
}
