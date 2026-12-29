# The map of the original

Where each thing is in `Rainbow Islands.dsk`, how to decode it, and how the game behaves. `tools/map/map.json` has the exact pieces of the file for each item, and `tools/map/check.py` decodes them all. Addresses are those of the running game.

## The disk

The disk has no directory. A track has 9 sectors of 512 bytes, and the loader counts sectors from 0: track * 9 + sector. In the file, a track has a header of 256 bytes in front of its data. The image has no tracks 14, 16 and 18.

| Sectors | What |
|---|---|
| 0 | the loader, which moves itself to 0x6000 |
| 1 | the program's name, length, address and sector |
| 2 to 48 | the program, loaded to 0xA200 |
| 0x55 | the loading screen, 6912 bytes |
| 0x63 to 0x6A | for each island's file: number, length, checksum |
| 0xDF, then every 16 | the files of islands 1 to 7, then the file of the ending and the sound |

The loader also reads track 39 and stops if that works. This is the copy protection.

The eight files stay in RAM on a 128K, 8K each: island 1 in the high half of bank 1, islands 2 and 3 in bank 3, 4 and 5 in bank 4, 6 and 7 in bank 6, and the last file in the low half of bank 1.

### The program is packed

From 0xA3DB there is a stream that fills 0x5B00 to 0xFFFF. Bytes are copied. After three zeros in a row comes a count: count - 1 more zeros, where 0 is 256. The program starts at 0x7400.

## An island's file

The game copies 0x1F00 bytes to 0x97C0, then takes it apart.

| Place | What |
|---|---|
| +0x00 | 6 lengths, low byte first: tiles, scripts, and the lists of rounds 1 to 4 |
| +0x10 | 128 attributes, one for each tile |
| +0x90 | the first tile that is solid from above. All tiles from it on are |
| +0x91 | the six parts, which go to 0x8000 one after the other |
| then | the map header, 40 bytes, high byte first |
| then | 4 map streams, the dictionary, the sprite list, the sprites |

A tile has 8 bytes and one attribute. Bit 7 of a cell in the map is a flag for the drawing, and the tile is the low 7 bits.

### The maps

A map is 32 cells wide. Row 0 is the top. The header has the offset of the end of the dictionary's numbering at +4 (7 words, then one more), the 4 streams at +20, the dictionary at +28, the sprite list less 1 at +30, and the rows of the 4 maps in the odd bytes from +0x21.

The stream has bits, high bit first:

| Bits | Meaning |
|---|---|
| 0, then 8 | step over that many cells. They keep the background, tile 1 |
| 1 0, then 8 | one tile |
| 1 1, then 3 and 8 | a code of the dictionary |

A code with 3 bits of 0 is the tile in the 8 bits. Other codes are entry (high - 1) * 256 + low. An entry is two codes. The first goes in the cell, the second in the first empty cell to the right of it, or below it. The table at +4 divides the entries into groups, and the bits of the byte at +3 say which groups go below.

The last row of every map is row 255, so a map with 114 rows starts at row 142.

A round's list starts with 8 bytes: the offsets of its hidden items, its births and its start places, low byte first, then the item that every hidden item is, or 0, and the time until the hurry. The four places are x and y each. The first is the goal, and the others are where he starts: the lowest at first, and after a death the one below where he died.

### Sprites

The list has 5 bytes for each sprite: width in bytes, height, address, and a byte with the shifts by 1 to 7 pixels that the original makes copies for. 0xFF ends it. A row is an AND byte and a picture byte for each 8 pixels. A clear AND bit with a clear picture bit is black.

The common sprites are at the table 0xD5FA, in the program. Their odd rows are mirrored whole. Numbers of sprites from 22 on are those of the island.

## Overlay tiles

Rainbows and items are tiles over the map. Numbers count from 1. The rainbow's tiles at 0xF600 have an AND and an OR byte for each row. From 0xF700, 8 bytes each, are the rainbow without its mask, and then the items: 4 tiles each, item picture p at 0x13 + 4p. The attribute's ink is drawn on the paper of the map.

An item's picture and colour are the two bytes at 0x6906 + 2 * item.

## Time

The interrupt does one whole pass of the game. It takes three frames in most scenes, so there are 16.7 passes in a second. The sound player runs twice in each pass, so a tune has 33.3 steps in a second in play. On the title and in other waits it has its own loops.

The order in a pass: the clock, the controls, the colours that flash, the goal test, the state of the round, the scroll, births, sound, the marks of what hurts, items, rainbows, objects, the picture, sound.

`0xFFFE` counts passes to 17, and then sets `0xFFFD` for one pass.

## Units

A place is 16 bits with the cell in the high byte: x from 0 to 31, y from the top of the map. One cell is 256, one pixel is 32. y is the bottom of a thing.

`0xBD40` is the first row in view. The view has 20 rows. A round starts at the bottom of its map.

## Controls

| Action | Keys | Sinclair stick |
|---|---|---|
| left, right | K, L | 6, 7 |
| jump | A | 9 |
| down | Z | 8 |
| rainbow | SPACE, SYMBOL SHIFT, M, N, B | 0 |
| hold | P. Any action goes on | |
| end the game, while it is held | Q | |
| sound off and on | S | |
| start, on the title | ENTER or fire | |

A Kempston stick works after its fire button was pressed on the title. The table of the keys is at 0xB7C3: for each action a port and the bits to ignore.

Fire counts once for each press. The jump key also only counts when it is new, except when standing or walking.

## The hero

The state is 0xBA32:

| State | What | Ends when |
|---|---|---|
| 0 | stands | left or right: 1. Jump: 2. No ground: 4 |
| 1 | walks | as 0 |
| 2 | goes up | 3 rows are done and the key is up, or 8 rows are done: 3 |
| 3 | falls, slow | below the start: 4 |
| 4 | falls | ground or a rainbow |
| 5 | walks on a rainbow | its end |
| 6 | stands on a rainbow | left or right: 5 |

Steps in a pass, from the table 0xBCF3: walking is 0x80 or, with the shoes, 0xC0. In the air it is 0x80 in the direction that the jump began with, and 0x20 in state 3 when it began with none. Up is -0xB4, down 0xB4 in state 3 and 0x74 in state 4. In states 2 and 3, a key against the direction of the jump turns the hero and does not move him.

Ground stops a fall when a solid cell is under his feet and the cell above it is not solid. He goes up through ground. A wall is a solid cell at his side, one row above his feet.

A rainbow is walked on along the arc at 0xBCD5: 15 heights, for steps of half a cell. A rainbow that he falls on breaks. With the jump key down he jumps from it in place of that.

## Rainbows

A record has 6 bytes in the list at 0x684D: the one made before it, the one made after it, state, x, y, time. At most 11.

Fire makes 1, 2 or 3, side by side, 5 cells apart, in front of him. The next one can come after 6, 10 or 14 passes, or 3, 5, 7 with the faster kind (0xC1CD). When there are more than 10, 8 or 6 (0xC1C9), the oldest fade. He makes none when the list would be full.

States: 0 waits, 1 opens in 4 steps, 2 whole, 3 flashes, 4 breaks up, 5 breaks, 6 falls. A whole rainbow lasts 94 passes and flashes for 24. A break breaks each other rainbow within 5 cells across and 4 rows, and so on. No more than 2 break in one pass.

A falling rainbow is sparks: 0xC1FA, 6 by 4 cells, 8 bytes each, one after the other in a row.

An opening rainbow hits what is under it. A falling one kills what is below it, 6 cells wide.

## Objects

12 records of 32 bytes from 0x6D5A, in one list. The oldest runs first.

| Byte | What |
|---|---|
| 0, 1 | the record made before it, and the one made after it |
| 2, 3 | width in bytes + 1, height in pixels |
| 4, 5 | its place in the list of births, or 0 |
| 6 to 9 | x, y |
| 10 | flags: 0 faces left, 1 has an animation, 2 is seen, 3 dies at a hit, 4 was hit, 5 rare, 6 held still, 7 the last test was true |
| 11 to 16 | first sprite, animation, what mirrors it, time, step, sprite |
| 17 | direction and speed: 5 bits and 3 bits |
| 19 to 22 | step in x and in y for each pass |
| 23, 24 | where its script is |
| 25, 26 | counters |
| 27, 28 | what it does when touched, and the size for that |
| 29 | the script that a hit starts |
| 30, 31 | passes until the script goes on by itself |

A script is bytes: an opcode from 0 to 72, and its operands. Bit 7 of the opcode ends the pass. Without it, the next one runs at once. A jump counts from its operand. Bit 6 of a script's number takes the island's table, and no bit 6 the common one at 0x6B5D. Bit 7 makes the object face left.

Opcodes, by group:

| Opcodes | What they do |
|---|---|
| 00 to 05 | set size and picture, time, animation, sprite, what touches it. 05 nothing touches it |
| 07 to 0A | set and clear bits in its flags and in those of the round |
| 0B | the tests of each pass: out of view, at the edge, held, end of the round |
| 0C, 48 | wait, make a sound |
| 0D to 18, 1A | move, set direction, aim at the hero, turn, set and change speed |
| 12, 13, 14 | is the hero to one side, near above, near below |
| 19 | turn the step in y |
| 1B, 1C, 1D, 1E | move in x: free, turn at the edges, turn at the end of ground, walk on rainbows |
| 1F to 21 | move in x and turn at walls, at rainbows, or both |
| 22 to 2A | move in y: free, land on ground, on rainbows, break rainbows |
| 2B, 2C, 3E, 3F | stay in view, circle the hero, hurt an area, look for ground above |
| 2D | go to a whole cell |
| 2E to 34 | jump, jump if true, jump if not, set the counters, count and jump |
| 35 to 37 | leave: may come again, does not, is gone |
| 38, 39, 47 | make objects: a fan, one, one of the round |
| 3A to 3C | leave an item: the next in the row, a random one, the star circle |
| 3D | the hero's own step |
| 40, 41 | random time, random x |
| 42 to 46 | the last boss: flash, picture, follow, hits, bar |

The random numbers are bytes of the Spectrum's ROM from 0x0300 to 0x07FF, one after the other. The start is random: 0x0303 to 0x0A0A by the refresh register.

A new object needs a free record. The births list has 3 bytes: row, x with flags, script. When the scroll brings row + 24 or row - 4 into view, the object is born. An x with bits 5 or 6 set is alive or gone and is not born. A script number with bit 7 is an object. Without it, it is a row of items: how many less 1 in bits 4 to 6, and their kind in the table 0xEF15.

## Items

14 places of 10 bytes from 0xC540, in one list. Hidden items come from a list like the births: each has a count and a gap, and the hero's rainbow over the place makes them seen.

An item lands, waits, flashes and goes. Crystals (picture numbers below 0x2F less 7) fill the seven lights of the panel. All seven in the order of the colours open the way to the true ending, bit 7 of 0xBA34. All seven in any order give a life and set the island's bit in 0x69AC.

Special items are 0x2F and up. The table at 0x6A67 has a flag to set in 0xBA34 or 0xBA35 and a counter to clear for each: shoes, a second and a third rainbow, faster rainbows, wings, stars by rainbow or by jump, points for steps, for landing and for breaking rainbows, time, all crystals, and the bigger gifts.

Which special item comes next is a matter of counters: 0xF127 adds 1 to a counter for an event. When it is full, its item is next, if its rank in 0xF157 is higher than that of the item that waits.

## Score

8 digits at 0x5E6A. An amount is a byte of 0xB91A: the digit in the low 4 bits, its place in the high 3. A life comes at 100,000 and at 1,000,000. 9 lives at most.

## A round

Lives start at 2. The goal is the row of the first place in the round's list. When the hero stands at it, the round is over, all things leave, and the gifts fall. In round 4 of an island the boss comes when he is there: the panel closes, and the boss has a bar of hits.

After some time a warning flashes, and then the water rises (0xE5E2 is its line). It kills the hero.

With no lives left there is a wait for a new credit, except in the last island.

After round 28 comes the ending. There are two: with all seven big crystals in 0x69AC, and without.

## Sound

Tunes: 6, with a speed at 0xD8FD and an address at 0xD903. A tune is rows of three pattern numbers, one for each channel, and 0xFF. A pattern:

| Byte | What |
|---|---|
| 0x00 | the end |
| below 0xC0 | a note: the high 4 bits in the octave, the low 3 bits the octave |
| 0xC0 to 0xCE | the length of the notes that follow, from 0xD887 |
| 0xCF | a rest |
| 0xD0 to 0xDF | an effect in place of a note |
| 0xE0 to 0xEF | the instrument |
| 0xF0 to 0xFF | slide to the next note, by this many halves |

The periods of the notes at 0xD86D are 16 times those of the AY.

An effect or instrument has 12 bytes at 0xDE8F + 12 * number: period, step, steps, times, how it repeats, passes for a step, the effect that follows, envelope. An envelope has 8 bytes at 0xDE37: attack time and step, decay time and step, release, noise and tone.

Effects use the first voice. An effect takes it from a note, or from an effect with the same or a lower number. Numbers from 13 on are the instruments.

## The best five

The text at 0xD0F6 of the last file is the table itself. Row n starts at 0xD11E + 25 * n: 8 digits, 2 bytes of code, the round in 3 characters, 2 bytes of code, 3 letters. The 7 bytes that follow are the place and the label of the next row, or the end of the text: they do not move with a row. The round is `ALL` for the ending with all the big crystals. A continue has the name `CNT`. The last name that somebody gave is at 0xD195.

## The ending's picture

At the start of the last file, with zeros packed as in the program. It has 128 by 192 pixels, column by column, each column from the top to the bottom. The right half is its mirror. The text goes in a window over it.

A pattern needs no end when another channel of its row has one: the first channel that comes to 0x00 takes all three to the next row.

## What is in no item

`tools/map/check.py` lists these ranges.

| Range | What it is |
|---|---|
| 942:82 and 1041:878 in the file, and the 507 bytes after each file header | what was in the memory of the machine that wrote the disk. Nothing reads it |
| 53504 to 107263, but for the file headers | empty tracks |
| 0x6005 | the characters of the small and the large print, as pairs of tiles |
| 0x60A5, 0x6F9D, 0x7543, 0x74D4, 0x75DD, 0xE647, 0xE8AF, 0xEB75 | code that other code enters through a changed address: print, sprites in memory, start-up, copy to the screen |
| 0xBF87 | the table of the states of a round |
| 0xCE9D | the order in which items come |
| 0xDE26, 0xF301 | tables that the game fills or changes while it runs |
| 0xF115 | which way each tile of a rainbow can be walked |
| 26877:2563 | the rest of the program's last track |
