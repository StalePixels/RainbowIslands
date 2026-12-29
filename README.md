# Rainbow Islands Enhancer

Rainbow Islands for the ZX Spectrum, the 1989 version of Taito's arcade game by Graftgold for Ocean, as a program of its own for the ZX Spectrum Next. It is the same game: the same seven islands, enemies, items, rules, timing and music of the 128K version. The maps and figures have new colours with light and shade, the rainbows have seven stripes, and everything moves smoothly, 50 times a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

Bub has to climb to the top of every island before the water rises. He makes rainbows: to walk on, to catch enemies under, and to find what is hidden.

<img src="docs/screenshots/castle.png" width="256" height="192" alt="Bub makes rainbows between the towers of Insect Island"> <img src="docs/screenshots/night.png" width="256" height="192" alt="Two rainbows over a night island, with a crystal in the panel"> <img src="docs/screenshots/pipes.png" width="256" height="192" alt="Orange platforms in front of dark pipes, with enemies and rainbows">

## Get the game

The game is on SPUN, the Next's package manager: [Rainbow Islands Enhancer](https://spun.nextbestnetwork.com/catalogue/j3dx6j). On a Next with SPUN:

```
.spun get j3dx6j
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/j3dx6j/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/rainbow_islands](https://www.stalepixels.com/dev/spooge/rainbow_islands/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `RainbowIslands.nex`.
- The original disk file, `Rainbow Islands.dsk`, 175360 bytes. The program reads its maps, figures, texts and tunes from it. Put it in the folder of `RainbowIslands.nex`. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

| What | Keys |
|---|---|
| left, right | K, L, or 6, 7 |
| jump | A, or 9 |
| rainbow | SPACE, SYMBOL SHIFT, M, N, B, or 0 |
| a credit, on the title | ENTER, or jump |
| start, on the title | rainbow |
| hold | P. Any control goes on, and Q ends the game |
| music off and on | S |

A Kempston joystick in the first port works too: up jumps, and fire makes a rainbow.

Hold jump to jump higher. A rainbow breaks when he falls on it. With jump held he bounces off it. What a falling rainbow hits is gone, and may leave a crystal. Take the seven crystals of an island for a life. Take them in the order of the rainbow for more.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/RainbowIslands.nex
make release    build/release/RainbowIslands.nex
```

The build does not need the original. The tools for the map, the pictures and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
