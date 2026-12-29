/* Where the sectors are, and the packing of the program. */
#include "disk_layout.h"

uint32_t sector_offset(uint16_t sector)
{
    uint8_t track = sector / TRACK_SECTORS, n = sector % TRACK_SECTORS;
    uint8_t place = track - (track > 14) - (track > 16) - (track > 18);

    return 512 + place * TRACK_BYTES + (uint16_t)n * SECTOR_SIZE;
}

void unpack(uint8_t (*next)(void), void (*put)(uint8_t))
{
    uint16_t left = 0u - UNPACKED_AT;
    uint8_t zeros = 0, b, n;

    while (left) {
        b = next();
        put(b);
        --left;
        zeros = b ? 0 : zeros + 1;
        if (zeros < 3 || !left)
            continue;
        zeros = 0;
        for (n = next() - 1; n && left; --n, --left)
            put(0);
    }
}
