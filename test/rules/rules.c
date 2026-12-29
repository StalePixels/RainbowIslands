/* Compares the rules with the original, one pass at a time.
 * usage: rules PART MEMORY ROM PAIRS [LIST]
 *   PART    h: the hero's step, m: he makes a rainbow, r: the step of all rainbows, i: the step of all items,
 *           o: all objects, e: births, k: marks of what hits,
 *           p: a whole pass, from the clock's end to the picture,
 *           s: the start of a round, t: the start of a life, d: the end of one
 *   MEMORY  the original's 64K at its start
 *   ROM     the 16K of the Spectrum's BASIC: its random numbers are there
 *   PAIRS   RAM before and after: the ranges of part_of below
 *   LIST    how many differences to print */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "level.h"

#define SIZE 0x3735

static uint8_t mem[65536];
static const unsigned part_of[16][2] = { { 0x5B00, 0x7FFF }, { 0xBA00, 0xBDFF }, { 0xB700, 0xB7FF },
    { 0xBF00, 0xBFFF }, { 0xC100, 0xC10F }, { 0xFFFC, 0xFFFF }, { 0xC500, 0xC5FF }, { 0xCE99, 0xCE9A },
    { 0xEF25, 0xEF25 }, { 0x8000, 0x89FF }, { 0xDE92, 0xDE93 }, { 0xE3C8, 0xE3C8 }, { 0xE404, 0xE46A },
    { 0xF380, 0xF3FF }, { 0xF172, 0xF1A4 }, { 0xE5E2, 0xE5E2 } };

static uint8_t *at(uint8_t *r, unsigned a)
{
    int i;

    for (i = 0; i < 16; r += part_of[i][1] - part_of[i][0] + 1, ++i)
        if (a >= part_of[i][0] && a <= part_of[i][1])
            return r + a - part_of[i][0];
    printf("not recorded: %04X\n", a);
    exit(2);
}

/* What the rules ask of the rest of the game is not compared here. */
void sound(uint8_t n) { (void)n; }
void say(uint8_t n) { (void)n; }
void tune(uint8_t n) { (void)n; }
void crystals_shown(void) { }
void all_crystals(void) { }
void flash_view(void) { }
void big_boss(object_t *o) { (void)o; }
void map_change(uint8_t x, uint8_t y, uint8_t tile) { *map_at(x, y) = tile; }

static uint8_t rom[16384];
uint8_t rom_byte(uint16_t a) { return rom[a]; }
/* The island's part of its memory is as recorded. */
const uint8_t *orig(uint16_t a) { return a >= 0x8000 && a < 0x8A00 ? births + a - 0x8000 : mem + a; }

static uint8_t births_ram[0xA00], counter_ram[51];

static unsigned word(uint8_t *r, unsigned a) { return *at(r, a) | *at(r, a + 1) << 8; }

static void load(uint8_t *r)
{
    unsigned h = word(r, 0x6EDA), arc = word(r, 0xBB34), n;

    if (!h)                     /* no life yet */
        h = 0x6D5A;
    hero.x = word(r, h + 6);
    hero.y = word(r, h + 8);
    hero.flags = *at(r, h + 10) & 3;
    hero.sprite = *at(r, h + 16);
    hero.dx = (int16_t)word(r, h + 19);
    hero.state = *at(r, 0xBA32);
    hero.gear = *at(r, 0xBA34);
    hero.jump_side = (int8_t)*at(r, 0xBADA);
    hero.jump_y = word(r, 0xBA36);
    hero.arc = arc ? (arc - 0x6853) / 6 + 1 : 0;
    hero.arc_height = (int16_t)word(r, 0xBB36);
    keys.side = (int8_t)*at(r, 0xB7C0);
    keys.height = (int8_t)*at(r, 0xB7C1);
    keys.height_new = (int8_t)*at(r, 0xB7C2);
    hero.bonus = *at(r, 0xBA35);
    hero.stars = *at(r, 0x69AE);
    keys.fire_new = *at(r, 0x5BDA);
    view_top = *at(r, 0xBD40);
    bow_wait = *at(r, 0xC10D);
    bow_broken = *at(r, 0x6848);
    bow_count = *at(r, 0x684B);
    bow_free = *at(r, 0x684C);
    bow_first = *at(r, 0x684D);
    bow_last = *at(r, 0x684E);
    item_count = *at(r, 0xC534);
    item_free = *at(r, 0xC535);
    item_first = *at(r, 0xC536);
    item_last = *at(r, 0xC537);
    for (n = 0; n < ITEMS; ++n) {
        uint8_t *p = at(r, 0xC540 + 10 * n);

        item[n] = (item_t){ p[0], p[1], p[2], p[3], p[4], p[5], p[6] | p[7] << 8, p[8], p[9] };
    }
    items_all_go = *at(r, 0xBF76) & 1;
    item_next_plain = *at(r, 0xEF25);
    item_fixed = *at(r, 0xBA39);
    slow_tick = *at(r, 0xFFFD);
    round_flags = *at(r, 0xBF75);
    object_count = *at(r, 0x6D38);
    object_free = *at(r, 0x6D39);
    object_first = *at(r, 0x6D3A);
    object_last = *at(r, 0x6D3B);
    for (n = 0; n < OBJECTS; ++n) {
        uint8_t *p = at(r, 0x6D5A + 32 * n);
        #define W(i) (p[i] | p[i + 1] << 8)
        object[n] = (object_t){ p[0], p[1], p[2], p[3], W(4), W(6), W(8), p[10], p[11], p[12], p[13], p[14], p[15], p[16],
            p[17], p[18], (int16_t)W(19), (int16_t)W(21), W(23), p[25], p[26], p[27], p[28], p[29], p[30], p[31] };
    }
    hero_object = (h - 0x6D3A) / 32;
    opener_object = (word(r, 0x6EDC) - 0x6D3A) / 32;
    star_object = (word(r, 0x6EE2) - 0x6D3A) / 32;
    boss_object = (word(r, 0x6EE4) - 0x6D3A) / 32;
    wing_object[0] = (word(r, 0x6EDE) - 0x6D3A) / 32;
    wing_object[1] = (word(r, 0x6EE0) - 0x6D3A) / 32;
    round_number = *at(r, 0x636F);
    phase = *at(r, 0xBF78);
    phase_time = *at(r, 0xBF77);
    goal_row = *at(r, 0x6373);
    died_row = *at(r, 0xBA38);
    tried = *at(r, 0x6372);
    view_limit = *at(r, 0xBD4F);
    view_wish = (int8_t)*at(r, 0xBD41);
    water = *at(r, 0xE5E2);
    clock_passes = *at(r, 0xFFFE);
    lives = *at(r, 0x6370);
    memcpy(digits, at(r, 0x5E6A), 8);
    memcpy(best_digits, at(r, 0x5E72), 8);
    lives_given = *at(r, 0x6371);
    gear_kept = *at(r, 0xBA33);
    crystals = *at(r, 0x69AB);
    crystal_next = *at(r, 0x69AA);
    big_crystals = *at(r, 0x69AC);
    item_fixed_next = *at(r, 0xBA3A);
    continues_deeper = *at(r, 0xBA3B);
    memcpy(counter_ram, at(r, 0xF172), sizeof counter_ram);
    counters = counter_ram;
    random_at = word(r, 0x5BBA);
    all_held = *at(r, 0xBF6C);
    shield = *at(r, 0x6374);
    boss_hits = *at(r, 0x6B5B);
    boss_bar = *at(r, 0x6B5C);
    boss_was_hit = *at(r, 0xE3C8);
    item_order = *at(r, 0xCE9A);
    plain_order = *at(r, 0xCE99);
    special_waits = *at(r, 0x69AD);
    island_scripts = word(r, 0x6364);
    view_turn = (int8_t)*at(r, 0xBD51);
    born_at = births_ram + (uint16_t)(word(r, 0x65BF) - 0x8000) % 0xA00;
    memcpy(mark_hero, at(r, 0xF380), 64);
    memcpy(mark_bow, at(r, 0xF3C0), 64);
    bit_hero = *at(r, 0xDE92);
    bit_bow = *at(r, 0xDE93);
    for (n = 0; n < STARS; ++n) {
        uint8_t *p = at(r, 0xE404 + 8 * n);
        star[n] = (star_t){ W(6), W(2), (int16_t)W(4), (int16_t)W(0) };
    }
    memcpy(births_ram, at(r, 0x8000), sizeof births_ram);
    births = births_ram;
    hidden_at = births_ram + (uint16_t)(word(r, 0x65BD) - 0x8000) % 0xA00;
    solid = *at(r, 0x6357);
    memcpy(map, at(r, 0x7800), sizeof map);
    memcpy(layer, at(r, 0x7400), sizeof layer);
    memcpy(under, at(r, 0x7200), sizeof under);
    memcpy(above, at(r, 0x7100), sizeof above);
    memcpy(piece, at(r, 0x7300), sizeof piece);
    for (n = 0; n < RAINBOWS; ++n)
        memcpy(&rainbow[n], at(r, 0x6853 + 6 * n), 6);
}

#define FIELDS 72
static const char *name[FIELDS] = { "state", "x", "y", "dx", "left", "moves", "sprite", "jump side", "jump y", "arc",
    "arc height", "wait", "broken", "count", "free", "first", "last", "rainbows", "layer", "under", "above and piece",
    "item count", "item free", "item first", "item last", "all go", "next plain", "hidden at", "items", "births",
    "objects", "object count", "object free", "object first", "object last", "random", "shield", "boss hits", "boss bar",
    "boss was hit", "item order", "plain order", "special", "born at", "round", "marks", "stars", "map", "phase", "phase time",
    "view limit", "view wish", "water", "lives", "lives given", "gear", "gear kept", "bonus", "star count", "crystals",
    "crystal next", "big crystals", "fixed next", "fixed", "view top", "held", "score", "counters", "goal", "died row", "tried", "lists" };

/* All that is compared, one after the other. */
typedef struct { unsigned v[17]; rainbow_t bow[RAINBOWS]; uint8_t layer[1024], under[256], above[256], piece[256];
    unsigned w[7]; item_t item[ITEMS]; uint8_t births[0xA00];
    object_t object[OBJECTS]; unsigned x[14]; uint8_t marks[130]; star_t star[STARS]; uint8_t map[2048];
    unsigned y[18]; uint8_t score[16], counter[51]; unsigned z[4]; } all_t;

static void keep(all_t *a)
{
    int k;

    /* the original ends its lists of free places with the number after the last one */
    for (k = 0; k < RAINBOWS; ++k)
        if (rainbow[k].next > RAINBOWS)
            rainbow[k].next = 0;
    for (k = 0; k < ITEMS; ++k)
        if (item[k].next > ITEMS)
            item[k].next = 0;
    for (k = 0; k < OBJECTS; ++k)
        if (object[k].next > OBJECTS)
            object[k].next = 0;
    if (object_free > OBJECTS)
        object_free = 0;
    if (bow_free > RAINBOWS)
        bow_free = 0;
    if (item_free > ITEMS)
        item_free = 0;
    {
    unsigned v[17] = { hero.state, hero.x, hero.y, (uint16_t)hero.dx, hero.flags & 1, hero.flags & 2, hero.sprite,
        (uint8_t)hero.jump_side, hero.jump_y, hero.arc, (uint16_t)hero.arc_height, bow_wait, bow_broken, bow_count,
        bow_free, bow_first, bow_last };
    unsigned w[7] = { item_count, item_free, item_first, item_last, items_all_go, item_next_plain,
        (unsigned)(hidden_at - births_ram) };
    int i;

    unsigned x[14] = { object_count, object_free, object_first, object_last, random_at, shield, boss_hits, boss_bar,
        boss_was_hit, item_order, plain_order, special_waits, (unsigned)(born_at - births_ram), round_flags };

    unsigned y[18] = { phase, phase_time, view_limit, (uint8_t)view_wish, water, lives, lives_given, hero.gear, gear_kept,
        hero.bonus, hero.stars, crystals, crystal_next, big_crystals, item_fixed_next, item_fixed, view_top, all_held };

    a->z[0] = goal_row, a->z[1] = died_row, a->z[2] = tried, a->z[3] = 0;
    memcpy(a->y, y, sizeof y);
    memcpy(a->score, digits, 8);
    memcpy(a->score + 8, best_digits, 8);
    memcpy(a->counter, counter_ram, 51);
    memcpy(a->x, x, sizeof x);
    memcpy(a->object, object, sizeof object);
    for (i = object_free; i && i <= OBJECTS; i = object[i - 1].next)   /* what is free has only its place in the list */
        memset(&a->object[i - 1].w, 0, sizeof(object_t) - 2), a->object[i - 1].prev = 0;
    memcpy(a->marks, mark_hero, 64);
    memcpy(a->marks + 64, mark_bow, 64);
    a->marks[128] = bit_hero;
    a->marks[129] = bit_bow;
    memcpy(a->star, star, sizeof star);
    memcpy(a->map, map, sizeof map);
    memcpy(a->v, v, sizeof v);
    memcpy(a->w, w, sizeof w);
    memcpy(a->item, item, sizeof item);
    memcpy(a->births, births_ram, sizeof births_ram);
    memcpy(a->bow, rainbow, sizeof rainbow);
    memcpy(a->layer, layer, sizeof layer);
    memcpy(a->under, under, 256);
    memcpy(a->above, above, 256);
    memcpy(a->piece, piece, 256);
    a->above[0] = 0;                /* what is over nothing has no meaning */
    for (i = 1; i < 256; ++i)       /* nor have the neighbours of a cell that is not there */
        if (!piece[i])
            a->above[i] = a->under[i] = 0;
    }
}

/* When he is dead his own step does not run, and his record goes on without it. */
static void show_hero(void)
{
    object_t *h = &object[hero_object - 1];

    hero.x = h->x;
    hero.y = h->y;
    hero.dx = h->dx;
    hero.sprite = h->sprite;
    hero.flags = h->flags & 3;
}

/* The keys were read before the pass, so both records have them. */
static void pass_step(void)
{

    if (all_held)
        --all_held;
    goal_step();
    phase_step();
    view_step();
    births_step();
    marks_step();
    items_step();
    rainbows_step();
    objects_step();
}

/* The island's file comes from the original's banks: ISLANDS has the seven, 0x1F00 each. */
static uint8_t islands[7][0x1F00], whole_map[8192];

static void start(char what, uint8_t *before)
{
    uint8_t row, r = round_number & 3;

    island_file = islands[round_number >> 2];
    if (what == 's')
        memset(births_ram, 0, sizeof births_ram);
    if (what == 'd') {
        life_end();
        return;
    }
    if (what == 's') {
        /* the flags in the lists stay from the round before */
        island_open();
        memcpy(births_ram, at(before, 0x8000), sizeof births_ram);
        map_open(r);
        round_start();
        return;
    }
    {
        uint8_t keep[0xA00];
        uint8_t *h = hidden_at, *b = born_at;

        memcpy(keep, births_ram, sizeof keep);
        island_open();
        memcpy(births_ram, keep, sizeof keep);
        map_open(r);
        hidden_at = h, born_at = b;
    }
    map_unpack(whole_map);
    memcpy(map, whole_map + 0xC0 * 32, sizeof map);
    life_start();
    show_hero();
    for (row = view_top - 4; row != (uint8_t)(view_top + 24) && row; ++row)
        memcpy(map[row & 63], whole_map + row * 32, 32);
}

static void objects_differ(all_t *was, all_t *got, all_t *want)
{
    static const char *part[32] = { "next", "prev", "w", "h", "birth", "", "x", "", "y", "", "flags", "base", "anim", "flip",
        "time", "step", "sprite", "heading", "", "", "dx", "", "dy", "", "script", "", "a", "b", "touch", "size", "hit", "timer" };
    unsigned n, i;

    for (n = 0; n < OBJECTS; ++n)
        for (i = 0; i < 32; ++i)
            if (((uint8_t *)&got->object[n])[i] != ((uint8_t *)&want->object[n])[i])
                printf(" [%u at %04X: %s+%u %02X, not %02X]", n + 1, was->object[n].script, part[i], i & 1,
                    ((uint8_t *)&got->object[n])[i], ((uint8_t *)&want->object[n])[i]);
}

static void items_differ(all_t *got, all_t *want)
{
    unsigned n;

    for (n = 0; n < ITEMS; ++n) {
        item_t *g = &got->item[n], *w = &want->item[n];

        if (memcmp(g, w, sizeof *g))
            printf(" [%u: %u %u s%u %02X,%02X t%u %04X k%02X, not %u %u s%u %02X,%02X t%u %04X k%02X]", n + 1, g->next, g->prev,
                g->state, g->x, g->y, g->time, g->birth, g->kind, w->next, w->prev, w->state, w->x, w->y, w->time, w->birth, w->kind);
    }
}

int main(int argc, char **argv)
{
    static uint8_t before[SIZE], after[SIZE];
    static all_t was, got, want;
    unsigned pass = 0, wrong = 0, by[FIELDS] = { 0 }, states[7] = { 0 }, list = argc > 5 ? atoi(argv[5]) : 10, i, bad;
    FILE *f;

    if (argc < 5 || !(f = fopen(getenv("ISLANDS") ? getenv("ISLANDS") : "islands.bin", "rb"))
        || fread(islands, 1, sizeof islands, f) != sizeof islands || !(f = fopen(argv[2], "rb")) || fread(mem, 1, 65536, f) != 65536 || !(f = fopen(argv[3], "rb"))
        || fread(rom, 1, 16384, f) != 16384 || !(f = fopen(argv[4], "rb")))
        return puts("cannot read the files"), 2;
    arc_table = mem + 0xBCD5;
    side_table = mem + 0xF114;
    bow_parts = mem + 0x6896;
    bow_tiles = mem + 0x68CE;
    item_looks = mem + 0x6906;
    steps_make();
    for (; fread(before, 1, SIZE, f) == SIZE && fread(after, 1, SIZE, f) == SIZE; ++pass) {
        load(before);
        keep(&was);
        if (*argv[1] == 'h')
            hero_think(), hero_move();
        else if (*argv[1] == 'm')
            rainbows_make();
        else if (*argv[1] == 'r')
            rainbows_step();
        else if (*argv[1] == 'i')
            items_step();
        else if (*argv[1] == 'o')
            objects_step(), show_hero();
        else if (*argv[1] == 'e')
            births_step();
        else if (strchr("std", *argv[1]))
            start(*argv[1], before);
        else if (*argv[1] == 'p')
            pass_step(), show_hero();
        else
            marks_step();
        keep(&got);
        load(after);
        keep(&want);
        if (*argv[1] == 't')        /* the original has unpacked only what is near the view */
            for (i = view_top < 256 - 24 ? 24 : 256 - view_top; i < 64 - 4; ++i)
                memcpy(got.map + ((view_top + i) & 63) * 32, want.map + ((view_top + i) & 63) * 32, 32);
        if (*argv[1] == 'h')
            ++states[was.v[0]];
        else if (*argv[1] == 'i')
            for (i = was.w[2]; i; i = was.item[i - 1].next)
                ++states[was.item[i - 1].state];
        else
            for (i = was.v[15]; i; i = was.bow[i - 1].next)
                ++states[was.bow[i - 1].state & BOW_STATE];
        for (bad = i = 0; i < FIELDS; ++i) {
            int differ = i < 17 ? got.v[i] != want.v[i] : i == 17 ? memcmp(got.bow, want.bow, sizeof got.bow)
                : i == 18 ? memcmp(got.layer, want.layer, 1024) : i == 19 ? memcmp(got.under, want.under, 256)
                : i == 20 ? memcmp(got.above, want.above, 512) : i < 28 ? got.w[i - 21] != want.w[i - 21]
                : i == 28 ? memcmp(got.item, want.item, sizeof got.item) : i == 29 ? memcmp(got.births, want.births, 0xA00)
                : i == 30 ? memcmp(got.object, want.object, sizeof got.object) : i < 45 ? got.x[i - 31] != want.x[i - 31]
                : i == 45 ? memcmp(got.marks, want.marks, 130) : i == 46 ? memcmp(got.star, want.star, sizeof got.star)
                : i == 47 ? memcmp(got.map, want.map, 2048) : i < 66 ? got.y[i - 48] != want.y[i - 48]
                : i == 66 ? memcmp(got.score, want.score, 16) : i == 67 ? memcmp(got.counter, want.counter, 51) : got.z[i - 68] != want.z[i - 68];

            /* his step alone does not write to the records */
            if (!differ || (*argv[1] == 'h' && i == 30))
                continue;
            ++by[i];
            if (wrong < list) {
                if (!bad)
                    printf("pass %u state %u x %04X y %04X keys %d %d %d:", pass, was.v[0], was.v[1], was.v[2], keys.side, keys.height, keys.fire_new);
                printf(" %s", name[i]);
                if (i < 17)
                    printf(" %X, not %X;", got.v[i], want.v[i]);
                else if (i > 20 && i < 28)
                    printf(" %X, not %X;", got.w[i - 21], want.w[i - 21]);
                else if (i > 30 && i < 45)
                    printf(" %X, not %X;", got.x[i - 31], want.x[i - 31]);
                else if (i > 47 && i < 66)
                    printf(" %X, not %X;", got.y[i - 48], want.y[i - 48]);
                else if (i > 67)
                    printf(" %X, not %X;", got.z[i - 68], want.z[i - 68]);
                else if (i == 28)
                    items_differ(&got, &want);
                else if (i == 17)
                    for (unsigned k = 0; k < sizeof got.bow; ++k) {
                        if (((uint8_t *)got.bow)[k] != ((uint8_t *)want.bow)[k])
                            printf(" [%u+%u: %02X, not %02X]", k / 6 + 1, k % 6, ((uint8_t *)got.bow)[k], ((uint8_t *)want.bow)[k]);
                    }
                else if (i == 30)
                    objects_differ(&was, &got, &want);
                else if (i == 47)
                    for (unsigned k = 0, c = 0; k < 2048 && c < 6; ++k)
                        if (got.map[k] != want.map[k])
                            ++c, printf(" (%u,%02X) %02X, not %02X", k & 31, k >> 5, got.map[k], want.map[k]);
            }
            bad = 1;
        }
        if (bad && wrong++ < list)
            puts("");
    }
    printf("%s %s: %u passes, %u differ; states", argv[4], argv[1], pass, wrong);
    for (i = 0; i < 7; ++i)
        printf(" %u", states[i]);
    for (i = 0; i < FIELDS; ++i)
        if (by[i])
            printf("; %s %u", name[i], by[i]);
    puts("");
    return pass == 0 || wrong != 0;
}
