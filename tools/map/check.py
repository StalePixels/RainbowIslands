#!/usr/bin/env python3
"""Decodes every item of map.json from the original and writes pictures to build/map/out.

usage: check.py
Stops at an item outside the file, at two items with the same byte, at an unknown opcode
or a jump out of its scripts, and when a part of an island does not end where the next
one starts. Then lists the ranges of the file that no item has.
"""
import json
import os
import sys

from PIL import Image

import orig
from level import BASE, Island, pixels, word
from orig import DATA, MEM

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(orig.OUT, 'out')
GREY = [(90, 140, 90), (0, 0, 0), (255, 255, 255)]
JUMPS = (0x2E, 0x2F, 0x30, 0x33, 0x34)      # opcodes with a jump as their operand


def stop(text):
    sys.exit('check: ' + text)


def owners(items):
    own = [None] * len(DATA)
    for i in items:
        for p in i['pieces']:
            if p['offset'] < 0 or p['offset'] + p['length'] > len(DATA):
                stop(i['id'] + ' is outside the file')
            for o in range(p['offset'], p['offset'] + p['length']):
                if own[o]:
                    stop('%s and %s both have byte %d' % (own[o], i['id'], o))
                own[o] = i['id']
    return own


def scripts(m, base, end, name):
    """Follows each script of the table at base. Every byte must be in one."""
    first = base + word(m, base)
    ops = [word(MEM, 0xCA29 + 2 * n) >> 13 for n in range(73)]
    done, todo = {}, [base + word(m, a) for a in range(base, first, 2)]
    while todo:
        a = todo.pop()
        while a not in done and a != end:
            if not first <= a < end:
                stop('%s: a script goes to %04X' % (name, a))
            op = m[a] & 0x7F
            if op >= len(ops):
                stop('%s: opcode %02X at %04X' % (name, op, a))
            size = 1 if op in JUMPS or op in (0x31, 0x32) else ops[op]
            done[a] = size + 1
            if op in JUMPS:
                todo.append(a + 1 + (m[a + 1] ^ 0x80) - 0x80)
                if op == 0x2E:
                    break
            a += size + 1
    if sum(done.values()) != end - first:
        stop('%s: %d bytes of %d are in a script' % (name, sum(done.values()), end - first))
    return (first - base) // 2


def picture(name, rows):
    im = Image.new('RGB', (len(rows[0]), len(rows)))
    im.putdata([GREY[p] for r in rows for p in r])
    im.resize((im.width * 4, im.height * 4), 0).save(os.path.join(OUT, name.replace('/', '-') + '.png'))


def island(n, texts):
    i, name = Island(n), 'island%d' % (n + 1)
    f = i.f
    count = scripts(place(i), i.parts[1][2], i.parts[2][2], name)
    rounds = [i.round(r) for r in range(4)]
    ends = [r[3] for r in rounds] + [i.dict_end]
    starts = [r[2] for r in rounds[1:]] + [i.dict, i.directory]
    for a, b in zip(ends, starts):
        if not 0 <= b - a <= 2:
            stop('%s: a part ends at %04X and the next starts at %04X' % (name, a, b))
    at = i.directory_end
    for s, (w, h, a, _) in enumerate(i.sprites):
        if a != at:
            stop('%s: sprite %d is at %04X, not %04X' % (name, s, a, at))
        at = a + 2 * w * h
        picture('%s/sprite%02d' % (name, s), pixels(f, a, w, h, False))
    tiles, _, _ = i.parts[0]
    for r, (rows, cells, _, _) in enumerate(rounds):
        im = Image.new('RGB', (256, rows * 8))
        for c, t in enumerate(cells):
            t = (t or 0) & 0x7F
            colour = f[BASE + 0x10 + t]
            for y in range(8):
                for x in range(8):
                    c3 = colour & 7 if f[tiles + 8 * t + y] >> (7 - x) & 1 else colour >> 3 & 7
                    v = 255 if colour & 64 else 215
                    im.putpixel((c % 32 * 8 + x, c // 32 * 8 + y),
                                (v * (c3 >> 1 & 1), v * (c3 >> 2), v * (c3 & 1)))
        im.save(os.path.join(OUT, '%s-round%d.png' % (name, r + 1)))
    texts.append('%s: %d scripts, %d sprites, rounds of %s rows' % (
        name, count, len(i.sprites), ', '.join(str(r[0]) for r in rounds)))


def place(i):
    """The parts of an island where the game puts them, from 0x8000."""
    m = bytearray(65536)
    for a, length, to in i.parts:
        m[to:to + length] = i.f[a:a + length]
    return m


def main():
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    os.makedirs(OUT, exist_ok=True)
    own, texts = owners(items), []
    texts.append('common: %d scripts' % scripts(MEM, 0x6B5D, 0x6D36, 'common'))
    for i in items:
        if i['kind'] == 'sprite' and i['id'].startswith('common/'):
            size = sum(p['length'] for p in i['pieces'])
            if i['shape'][0] * i['shape'][1] * 2 <= size + 64:
                picture(i['id'], pixels(MEM, int(i['address'], 16), *i['shape'], True))
    for n in range(7):
        island(n, texts)
    print('\n'.join(texts))
    where = {o: a for a, o in enumerate(orig.MSRC) if o >= 0}
    runs = []
    for o, who in enumerate(own):
        if who is None and (not runs or runs[-1][1] != o):
            runs.append([o, o])
        if who is None:
            runs[-1][1] = o + 1
    filler = 0
    print('no item, offset:length, first byte in memory:')
    for a, b in runs:
        if len(set(DATA[a:b])) == 1:
            filler += b - a
        elif b - a >= 16:
            print('  %d:%d%s' % (a, b - a, ' %04X' % where[a] if a in where else ''))
    print('bytes in items: %d. Runs of one value: %d' % (sum(o is not None for o in own), filler))


if __name__ == '__main__':
    main()
