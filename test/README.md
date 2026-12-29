# Tests

The tests compare the game with the original. They need the original in `original/`, and recordings of it that you make: nothing of that goes into git.

| Folder | What |
|---|---|
| `rules/` | one part of the rules, or a whole pass, from a recorded state of the original. `rules/README.md` has the details |
| `sound/` | the player of tunes and effects, step by step |
| `load/` | the unpacking of the disk |
| `next/` | the program on the Next, in an emulator |

`tools/map/check.py` checks the map of the original.

## On the Next

`next/look.sh NAME SECONDS "KEYS" "SNAP TIMES" [debug]` starts the NEX from an SD card image and presses keys. It needs `PINESY_HARNESS`, the folder of pinesy-harness, and `PINESY_HARNESS_IMAGES`, a folder for copies of the card. It names the one that is missing. `next/look.lua` lists its other variables.

`next/replay.lua`, in `RAINBOW_LUA`, plays random keys and writes a record of each pass. `next/replay.c` then plays the same keys through the same rules on this computer, and compares all of it:

```
clang -O1 -fpack-struct=1 -DMAP_ROWS=256 -Isrc/rules -o build/test/replay test/next/replay.c $(ls src/rules/*.c | grep -v bank.c)
build/test/replay MEMORY ROM ISLANDS RECORDS
```

`next/speed.lua` counts the frames of play that had no new picture. It uses the names of `replay.lua`, so put both in one file for `RAINBOW_LUA`.

`RAINBOW_SEED` chooses the keys, `RAINBOW_ROUND` the round to start with, and `RAINBOW_LAST` the time to stop. With `RAINBOW_BOSS=1` nothing kills him, the goal comes to him, and the boss gets weak after some time. With `RAINBOW_ALL=1` he has all the big crystals, for the true ending.
