# The rules against the original

`rules.c` runs one part of the rules of `src/rules/`, or a whole pass, from a recorded state of the original, and compares all that the rules know with the state that the original had next.

```
clang -Wall -Wextra -fsanitize=address,undefined -Isrc/rules -o build/test/rules test/rules/rules.c $(ls src/rules/*.c | grep -v bank.c)
build/test/rules PART MEMORY ROM PAIRS [LIST]
```

- `PART` is `h` the hero, `m` he makes a rainbow, `r` all rainbows, `i` items, `k` the marks of what hits, `e` births, `o` objects, `p` a whole pass, `s` the start of a round, `t` the start of a life, `d` its end.
- `MEMORY` is the 64K of the original at its start, as `tools/map/orig.py` has it in `MEM`.
- `ROM` is the 16K of the Spectrum's BASIC. The random numbers are its bytes.
- `PAIRS` has the original's RAM before and after, for each pass: the ranges of `part_of` in `rules.c`, one after the other.
- `ISLANDS`, a variable of the shell, names a file with the seven islands' files, 0x1F00 bytes each, as `tools/map/level.py` has them from 0x97C0 on.
- `LIST` is how many differences to print.

When a boss comes, the original makes his picture in rows of the map that are out of view. The rules do not, so `map` differs in that one pass.
