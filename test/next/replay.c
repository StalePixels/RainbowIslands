/* Plays the keys of a run on the Next through the same rules on this computer, and compares.
 * usage: replay MEMORY ROM ISLANDS RECORDS [LIST]    the first three as in test/rules
 * Build it with -fpack-struct=1 -DMAP_ROWS=256: the structures are then as on the Next. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "level.h"

static uint8_t mem[65536], rom[16384], islands[7][0x1F00], parts[0x2000], counter_ram[51], marks[128];

uint8_t rom_byte(uint16_t a) { return rom[a]; }
const uint8_t *orig(uint16_t a) { return a >= 0x8000 && a < 0xA000 ? parts + a - 0x8000 : mem + a; }
void sound(uint8_t n) { (void)n; }
void tune(uint8_t n) { (void)n; }
void say(uint8_t n) { (void)n; }
void crystals_shown(void) { }
void all_crystals(void) { }
void flash_view(void) { }
void big_boss(object_t *o) { (void)o; }
void map_change(uint8_t x, uint8_t y, uint8_t tile) { *map_at(x, y) = tile; }

#define WHAT 25
#define GIVEN 4                     /* the first of them are not compared: the player, or replay.lua */
#pragma pack(push, 8)               /* this table is not the Next's */
static struct { const char *name; void *at; unsigned size; } what[WHAT] = {
    { "keys", &keys, 5 }, { "goal", &goal_row, 1 }, { "shield", &shield, 1 }, { "boss hits", &boss_hits, 1 },
    { "random", &random_at, 2 }, { "round", &round_number, 1 }, { "view", &view_top, 1 },
    { "flags", &round_flags, 1 }, { "lives", &lives, 1 }, { "phase", &phase, 1 }, { "phase time", &phase_time, 1 },
    { "water", &water, 1 }, { "score", digits, 8 }, { "hero", &hero, sizeof hero }, { "rainbows", rainbow, 66 },
    { "first rainbow", &bow_first, 1 }, { "first object", &object_last, 1 }, { "objects", object, 384 }, { "stars", star, 96 },
    { "items", item, 140 }, { "first item", &item_first, 1 }, { "layer", layer, 1024 },
    { "marks", marks, 128 }, { "hero bit", &bit_hero, 1 }, { "rainbow bit", &bit_bow, 1 } };
#pragma pack(pop)

/* mark_hero and mark_bow, one after the other as on the Next */
static void marks_copy(void)
{
    memcpy(marks, mark_hero, 64);
    memcpy(marks + 64, mark_bow, 64);
}

int main(int argc, char **argv)
{
    static uint8_t got[4096], done;
    unsigned size = 0, n = 0, bad = 0, list = argc > 5 ? atoi(argv[5]) : 8, i, k, passes = 0, lives_seen = 0;
    unsigned boss_seen = 0, boss_won = 0, chests = 0, round_done = 0;
    int letter, island = -1;
    FILE *f;

    #define READ(name, to) if (argc < 5 || !(f = fopen(name, "rb")) || fread(to, 1, sizeof to, f) != sizeof to) return puts("cannot read the files"), 2
    READ(argv[1], mem);
    READ(argv[2], rom);
    READ(argv[3], islands);
    if (!(f = fopen(argv[4], "rb")))
        return puts("cannot read the records"), 2;
    for (i = 0; i < WHAT; ++i)
        size += what[i].size;
    arc_table = mem + 0xBCD5;
    side_table = mem + 0xF114;
    bow_parts = mem + 0x6896;
    bow_tiles = mem + 0x68CE;
    item_looks = mem + 0x6906;
    births = parts;
    memcpy(counter_ram, mem + 0xF172, sizeof counter_ram);
    counters = counter_ram;
    steps_make();
    for (; (letter = fgetc(f)) != EOF && fread(got, 1, size, f) == size; ++n) {
        /* before the game, NextZXOS can have code at the same addresses: the last R counts */
        if (letter == 'R' && !lives_seen)
            game_start(got[8] | got[9] << 8);
        /* what the Next has before this step: nothing to compare before the first life */
        marks_copy();
        if (letter == 'P' && done)
            for (i = k = 0; i < WHAT; k += what[i++].size) {
                if (i >= GIVEN && memcmp(got + k, what[i].at, what[i].size)) {
                    if (bad++ < list) {
                        unsigned j;

                        for (j = 0; got[k + j] == ((uint8_t *)what[i].at)[j]; ++j)
                            ;
                        printf("record %u, pass %u of life %u: %s +%u is %02X on the Next, %02X here\n", n, passes, lives_seen,
                            what[i].name, j, got[k + j], ((uint8_t *)what[i].at)[j]);
                    }
                    memcpy(what[i].at, got + k, what[i].size);
                }
            }
        memcpy(&keys, got, 5);
        if (letter == 'P')
            goal_row = got[5], shield = got[6], boss_hits = got[7];
        switch (letter) {
        case 'R':
            if (lives_seen && !got[10])       /* another game */
                game_start(got[8] | got[9] << 8);
            round_number = got[10];
            if (!lives_seen || island != round_number >> 2) {
                island = round_number >> 2;
                island_file = islands[island];
                island_open();
                island_start();
            }
            map_open(round_number & 3);
            map_unpack(map[0]);
            round_start();
            break;
        case 'L':
            life_start();
            ++lives_seen;
            done = 1;
            break;
        case 'E':
            life_end();
            if (lives & 0x80) {         /* main.c, go_on: a continue */
                memset(digits, 0, 8);
                lives = 2;
                lives_given = 0;
            }
            break;
        case 'P':
            clock_step();
            goal_step();
            phase_step();
            view_step();
            births_step();
            marks_step();
            items_step();
            rainbows_step();
            objects_step();
            ++passes;
            boss_seen |= round_flags & ROUND_BOSS && boss_object && boss_hits;
            boss_won |= phase == BOSS_DIES;
            chests |= phase == CHESTS;
            round_done |= round_flags & ROUND_DONE;
            break;
        }
    }
    printf("%s: %u passes in %u lives, %u differences%s%s%s%s\n", argv[4], passes, lives_seen, bad, boss_seen ? "; boss" : "",
        boss_won ? ", beaten" : "", chests ? "; chests" : "", round_done ? "; round done" : "");
    return !passes || bad;
}
