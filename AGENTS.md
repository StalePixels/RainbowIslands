# RainbowIslands

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/RainbowIslands.nex`. `make release` builds `build/release/RainbowIslands.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## How the game works

`docs/map.md` describes the original: its disk, its data, and every rule. The program is built from it. Read it before you change a rule.

**The rules** are in `src/rules/`. They change the state, and never the screen.

| File | What |
|---|---|
| `hero.c` | the hero: what he does next, and where that takes him |
| `ground.c` | the map around a thing, the layer of rainbows and items, and the state that all banks read |
| `rainbow.c`, `items.c` | rainbows, and items: hidden, left by enemies, taken |
| `objects.c` | runs the original's scripts for all that moves, finds what touches what, and births |
| `round.c` | the phases of a round, the view, the score, special items |
| `level.c` | takes an island's file apart and unpacks its maps |
| `start.c` | the start of a game, an island, a round and a life |
| `bank.c` | what main memory calls, and the scene for the view |

The scripts, tables, maps and lists stay in RAM as the original has them. `orig(address)` in `src/game/machine.c` gives a pointer to a byte of them. The rules also compile on a computer: `test/README.md`.

**A pass** is one step of the rules. It takes 3 frames, as in the original, and `do_pass` has its order. At 60 Hz one frame in six does not count. After a pass the rules write the scene to `PAGE_WORK` (`src/game/scene.h`): each thing with its place and how far it came. The view makes a picture for each of the 3 frames, a third of the way further (`view_step3`).

**The view** is in `src/view/`. The map is on Layer 2, 256x192, as a ring of 24 rows that the hardware scrolls: only a row that comes into view is drawn. All things are hardware sprites with 4-bit patterns. Pattern RAM is a cache (`slot` in `view.c`). A picture is a list of sprites, the scroll and the light, in `PAGE_SENDS`. It is made one frame ahead, and the interrupt shows it (`send.c`): the rules and the first picture of a pass may take longer than a frame. The ULA has all text, over the map, and its black is clear. The copper changes the colour of the sky every 8 lines, and that of the bright inks every 2, so each letter goes from light to dark (`copper_start`). While it runs, nothing else may write a palette. `text.c` runs the original's messages, `front.c` has the title, the best scores and the continue, and `story.c` the map of the islands and the endings.

**The pictures** are made when an island loads, in `src/load/load.c`, from the player's file. The loading screen is the only one with a mask.

- `tiles_shade` gives each pixel of a map tile one of five shades of its colour, by its edges: light above and at the left, dark below and at the right. `src/view/ramps.h` has the shades and the skies.
- `figure_paint` does the same for the figures. `tools/art/paint.py` says which part of each figure has which colour, and writes `src/load/paint.h`. `python3 tools/art/paint.py PREVIEW.png` draws them all.
- `screen_paint` in `view.c` puts the screen of the ULA on Layer 2 in the same shades, for the map of the islands and the picture of the endings. The text then goes over it, on the ULA.
- `tools/art/loading.py` paints the loading screen as `art/loading/screen.png`. After it: `tools/masks.py palette loading art/loading/screen.png`, then `tools/masks.py make loading`.

**The sound** is in the page `tune`. `player.c` plays the original's tunes and effects from its own tables. The interrupt runs a step in 2 of 3 frames.

**Memory.** `src/game/pages.h` has the page plan. While the rules run, MMU0 has the map of the round, MMU1 the parts of the island, MMU2 `PAGE_WORK` and MMU3 the original's 0x6000 at its own address. For text and for the card, MMU2 has page 10. The layer, the objects and the scene are at fixed addresses in `PAGE_WORK`, on the Next only: the `__SDCC` parts of the headers.

Rules for a change:

- `hero.c`, `rainbow.c` and `start.c` are in main memory for room, and run only when the bank of the rules is mapped. No other code in main memory, and no other bank, may use a variable of the bank `rules`. What others read is in `ground.c`. `sp.py audit` lists what these three files use of the bank: that is meant.
- Run the tests of the part that you changed. The rules must stay the same as the original's.
- An array in a 16K bank makes z80asm warn "integer range". The sites with `WORKAROUND(z88dk #3217)` say what to do.
- `paint.py` writes `src/load/paint.h`: do not edit that file.
- zsdcc can move a pointer at each turn of a loop that reads `p[0]` and `p[1]`, or `a->w` and `a->h`. Read them into variables before the loop.

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.
