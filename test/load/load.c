/* Unpacks the original's program with the game's own code and compares it.
 * usage: load DISK MEMORY ISLANDS    MEMORY and ISLANDS as in test/rules */
#include <stdio.h>
#include <string.h>

#include "disk_layout.h"

static uint8_t disk[200000], packed[PROGRAM_SECTORS * SECTOR_SIZE], out[65536], want[65536], islands[7][0x1F00];
static uint32_t in = PACKED_AT - PROGRAM_AT, to = UNPACKED_AT;

static uint8_t next(void) { return packed[in++]; }
static void put(uint8_t b) { if (to < 65536) out[to] = b; ++to; }

int main(int argc, char **argv)
{
    unsigned i, n, bad = 0;
    FILE *f;

    if (argc < 4 || !(f = fopen(argv[1], "rb")) || fread(disk, 1, sizeof disk, f) < 100000
        || !(f = fopen(argv[2], "rb")) || fread(want, 1, 65536, f) != 65536
        || !(f = fopen(argv[3], "rb")) || fread(islands, 1, sizeof islands, f) != sizeof islands)
        return puts("cannot read the files"), 2;
    for (i = 0; i < PROGRAM_SECTORS; ++i)
        memcpy(packed + i * SECTOR_SIZE, disk + sector_offset(PROGRAM_SECTOR + i), SECTOR_SIZE);
    unpack(next, put);
    for (i = UNPACKED_AT; i < 65536; ++i)
        bad += out[i] != want[i];
    printf("program: %u bytes differ, %s\n", bad, to == 65536 ? "ends at the top of memory" : "WRONG END");
    for (n = 0; n < 7; ++n)
        for (i = 0; i < 0x1F00; ++i)
            bad += disk[sector_offset(FILES_SECTOR + n * FILE_SECTORS + i / SECTOR_SIZE) + i % SECTOR_SIZE] != islands[n][i];
    printf("with the islands: %u bytes differ\n", bad);
    return bad || to != 65536;
}
