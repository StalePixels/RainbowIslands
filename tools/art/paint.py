#!/usr/bin/env python3
"""The colours of the figures: which part of each picture has which colour.

usage: paint.py            writes src/load/paint.h
       paint.py PREVIEW    also draws all figures in PREVIEW, from the original in original/

A picture has white areas in black lines. A box (x, y, x end, y end, ramp) gives the white in it a
ramp of three shades. The first box that fits counts. A box in `mass` does it for the inside of
large black areas, such as hair. The light comes from above and the left, as on the maps.
There is nothing of the original in this file: only places and colours.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'src', 'load', 'paint.h')

# shadow, body, light: red, green, blue from 0 to 7
RAMPS = {
    'skin': [(5, 3, 2), (7, 5, 4), (7, 6, 5)], 'brown': [(2, 1, 0), (3, 1, 0), (5, 3, 1)],
    'red': [(3, 0, 0), (6, 1, 1), (7, 3, 2)], 'orange': [(4, 2, 0), (7, 4, 0), (7, 6, 2)],
    'yellow': [(5, 3, 0), (7, 6, 0), (7, 7, 4)], 'green': [(0, 3, 1), (1, 5, 1), (4, 7, 2)],
    'cyan': [(0, 3, 5), (1, 5, 7), (5, 7, 7)], 'blue': [(0, 1, 4), (1, 2, 7), (3, 5, 7)],
    'purple': [(2, 0, 4), (4, 1, 6), (6, 4, 7)], 'pink': [(5, 1, 4), (7, 3, 6), (7, 6, 7)],
    'steel': [(2, 2, 3), (4, 4, 5), (6, 6, 7)], 'white': [(4, 4, 6), (6, 6, 7), (7, 7, 7)],
    'night': [(0, 0, 1), (1, 0, 2), (2, 1, 4)],
}
INKS = ['night', 'blue', 'red', 'pink', 'green', 'cyan', 'yellow', 'white']     # of items, by the Spectrum's ink
ALL = (0, 0, 48, 48)


def al(r):
    return ALL + (r,)


HERO = dict(white=[(6, 6, 20, 14, 'skin'), (0, 0, 24, 14, 'brown'), (0, 14, 24, 20, 'blue'), al('red')], mass=[(0, 0, 24, 14, 'brown')])
PAINT = {
    # the numbers that the original gives them; a range has the same colours
    'common': {
        (0, 1, 2, 3, 4, 5): HERO, (6, 7): dict(white=[al('blue')]), (8, 9, 10, 11, 12, 13, 14, 15): dict(white=[al('cyan')]),
        (16, 17): dict(white=[al('yellow')]),
        (18,): dict(white=[(10, 11, 24, 18, 'red'), al('green')]), (19, 20, 21): dict(white=[al('green')]),
    },
    1: {
        (22, 24): dict(white=[(12, 5, 24, 18, 'yellow'), (0, 0, 24, 7, 'orange'), al('green')], mass=[(8, 2, 24, 14, 'brown')]),
        (26, 28): dict(white=[(0, 0, 11, 13, 'cyan'), (11, 5, 24, 15, 'yellow'), al('orange')], mass=[(8, 0, 24, 14, 'brown')]),
        (30,): dict(white=[(0, 0, 24, 11, 'red'), al('orange')]),
        (31, 33): dict(white=[(13, 12, 24, 20, 'skin'), al('red')]),
        (35, 37): dict(white=[(0, 8, 13, 20, 'orange'), (5, 0, 20, 12, 'yellow'), al('cyan')]),
        (39, 41): dict(white=[(6, 7, 17, 18, 'yellow'), al('purple')], mass=[(4, 2, 20, 16, 'purple')]),
        (43,): dict(white=[(10, 13, 24, 20, 'orange'), (11, 7, 23, 13, 'white'), al('purple')], mass=[(8, 1, 26, 12, 'purple')]),
    },
    2: {
        (22, 24): dict(white=[(0, 0, 24, 9, 'green'), (0, 9, 24, 12, 'orange'), al('steel')]),
        (26, 28): dict(white=[(0, 0, 24, 10, 'green'), al('steel')]),
        (30, 32): dict(white=[(0, 0, 24, 5, 'steel'), (13, 7, 18, 14, 'cyan'), (8, 5, 24, 20, 'orange'), al('red')]),
        (34, 36): dict(white=[(5, 8, 14, 14, 'cyan'), al('red')]),
        (38, 39): dict(white=[(12, 3, 18, 9, 'cyan'), (18, 0, 24, 18, 'steel'), al('orange')]),
        (40, 41): dict(white=[(0, 0, 24, 9, 'steel'), al('yellow')], mass=[(0, 9, 24, 24, 'blue')]),
        (42, 44): dict(white=[(0, 0, 24, 5, 'orange'), al('white')], mass=[(0, 4, 24, 24, 'purple')]),
        (45,): dict(white=[(10, 0, 24, 8, 'steel'), al('orange')]),
        (47,): dict(white=[(0, 0, 32, 4, 'steel'), (19, 4, 24, 11, 'cyan'), (15, 4, 32, 20, 'green'), al('orange')]),
    },
    3: {
        (22, 24): dict(white=[(6, 4, 17, 12, 'orange'), al('purple')]),
        (26, 27): dict(white=[(8, 6, 17, 11, 'white'), (0, 0, 24, 15, 'green'), (6, 15, 14, 19, 'green'), al('blue')], mass=[(0, 0, 24, 8, 'night')]),
        (28, 29): dict(white=[(5, 5, 13, 10, 'yellow'), (0, 0, 24, 15, 'white'), (0, 15, 24, 20, 'red'), al('purple')], mass=[(0, 0, 24, 14, 'purple')]),
        (30, 31): dict(white=[al('white')]), (32,): dict(white=[al('yellow')]), (34,): dict(white=[al('orange')], mass=[al('red')]),
    },
    4: {
        (22,): dict(white=[(0, 0, 24, 10, 'red'), al('steel')]), (24,): dict(white=[(0, 0, 7, 14, 'steel'), al('red')]),
        (26, 28): dict(white=[(5, 8, 19, 14, 'cyan'), (0, 0, 24, 9, 'red'), al('yellow')]),
        (27, 29): dict(white=[(8, 4, 15, 15, 'cyan'), (0, 0, 9, 18, 'yellow'), al('red')]),
        (30, 31, 32, 33): dict(white=[al('yellow')]), (34,): dict(white=[al('orange')]),
        (35,): dict(white=[(8, 6, 21, 15, 'red'), al('yellow')], mass=[(4, 3, 28, 17, 'brown')]), (37, 38): dict(white=[al('steel')]),
    },
    5: {
        (22,): dict(white=[al('cyan')], mass=[al('blue')]), (24, 25, 26, 27): dict(white=[al('green')], mass=[al('green')]),
        (28, 29): dict(white=[al('red')], mass=[al('red')]), (30, 31, 32, 33): dict(white=[al('pink')], mass=[al('purple')]),
        (34, 35, 36, 37): dict(white=[al('cyan')]), (38, 39, 40, 41): dict(white=[al('orange')], mass=[al('brown')]),
        (42,): dict(white=[(0, 0, 24, 7, 'red'), (4, 7, 20, 16, 'skin'), al('orange')]),
    },
    6: {
        (22, 23): dict(white=[(0, 0, 24, 5, 'red'), (9, 5, 19, 12, 'cyan'), (0, 5, 24, 13, 'steel'), al('blue')]),
        (24,): dict(white=[(12, 0, 24, 12, 'steel'), al('orange')]), (25,): dict(white=[(0, 0, 24, 8, 'red'), al('steel')]),
        (27, 28, 29, 30): dict(white=[al('yellow')], mass=[al('orange')]),
        (31,): dict(white=[(0, 0, 24, 5, 'red'), (10, 5, 19, 11, 'cyan'), (0, 5, 24, 14, 'steel'), al('orange')]),
        (33, 34, 35, 36): dict(white=[al('steel')]),
    },
    7: {
        (22, 23): dict(white=[(0, 0, 24, 15, 'cyan'), (0, 15, 24, 21, 'red'), al('yellow')]),
        (24, 25): dict(white=[(0, 0, 13, 5, 'red'), (0, 0, 24, 15, 'steel'), (0, 15, 24, 23, 'blue'), al('orange')]),
        (26,): dict(white=[al('white')]), (28, 29, 30, 31): dict(white=[al('yellow')], mass=[al('orange')]),
        (33,): dict(white=[al('steel')], mass=[al('steel')]),
        (34,): dict(white=[(12, 5, 21, 12, 'white'), (0, 12, 9, 25, 'red'), (22, 12, 32, 25, 'red'), (12, 16, 23, 25, 'yellow'), al('green')]),
        (36,): dict(white=[(11, 4, 18, 10, 'white'), (0, 13, 9, 22, 'red'), (18, 13, 24, 22, 'red'), (9, 14, 18, 26, 'yellow'), al('green')]),
    },
}
RAINBOW = [(7, 1, 1), (7, 4, 0), (7, 7, 0), (1, 6, 1), (1, 5, 7), (1, 2, 7), (4, 1, 6)]       # from the outside
PALETTES, PER = 16, 4                   # ramps in a palette
BOW_PALETTE = 8


def ramps_of(look):
    out = []
    for box in look['white'] + look.get('mass', []):
        if box[4] not in out:
            out.append(box[4])
    return out


def pack(island):
    """Shares the ramps out over the 16 palettes. Items need the ramp of their ink first."""
    sets = [[r] for r in INKS] + [None] + [[] for _ in range(PALETTES - 9)]
    place = {}
    # the common ones first, so that they have the same palettes and entries on every island
    looks = [x for part in ('common', island) for x in sorted(PAINT[part].items(), key=lambda x: -len(ramps_of(x[1])))]
    for keys, look in looks:
        need = ramps_of(look)
        assert len(need) <= PER, (island, keys, need)
        fits = [(len(set(need) - set(s)), -len(s), i) for i, s in enumerate(sets) if s is not None and len(set(s) | set(need)) <= PER]
        assert fits, ('no palette left', island, keys, need)
        i = min(fits)[2]
        sets[i] += [r for r in need if r not in sets[i]]
        place[keys] = i
    return sets, place


def shade(p, look, order):
    """The palette entries of a picture: 1 line, then three for each ramp from 3 on."""
    h, w = len(p), len(p[0])

    def at(x, y):
        return p[y][x] if 0 <= x < w and 0 <= y < h else 0

    def box(boxes, x, y):
        return next((b[4] for b in boxes if b[0] <= x < b[2] and b[1] <= y < b[3]), None)
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            v = p[y][x]
            boxes = look['white'] if v == 2 else look.get('mass', [])
            r = box(boxes, x, y) if v else None
            if v == 1 and any(at(x + a, y + b) != 1 for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                r = None
            if r is None:
                row.append(1 if v else 0)
                continue
            lit = (at(x, y - 1) != v) + (at(x - 1, y) != v)
            dark = (at(x, y + 1) != v) + (at(x + 1, y) != v)
            row.append(3 + 3 * order.index(r) + (2 if lit > dark else 0 if dark > lit else 1))
        out.append(row)
    return out


def colours(sets):
    out = []
    for s in sets:
        if s is None:
            c = [(0, 0, 0), (1, 0, 1), (7, 7, 7)] + RAINBOW
        else:
            c = [(0, 0, 0), (0, 0, 1), (7, 7, 7)] + [v for r in s for v in RAMPS[r]]
        out.append(c + [(0, 0, 0)] * (16 - len(c)))
    return out


def number(c):
    return c[0] << 6 | c[1] << 3 | c[2]


def header():
    text = ['/* Made by tools/art/paint.py: where each figure has which colour. Do not edit. */', '#ifndef PAINT_H', '#define PAINT_H', '',
            '#include <stdint.h>', '']
    looks, starts = [], []
    for n in range(1, 8):
        sets, place = pack(n)
        flat = [number(c) for p in colours(sets) for c in p]
        text += ['static const uint16_t paint_colours%d[256] = {' % n]
        text += ['    ' + ', '.join('0x%03X' % v for v in flat[i:i + 16]) + ',' for i in range(0, 256, 16)] + ['};', '']
        body = []
        for part in ('common', n):
            for keys, look in PAINT[part].items():
                i = place[keys]
                boxes = [(b, 0) for b in look['white']] + [(b, 128) for b in look.get('mass', [])]
                for k in keys:
                    body.append((k, [k, i, len(boxes)] + [v for b, m in boxes for v in (b[0], b[1], b[2], b[3], sets[i].index(b[4]) * 3 + 3 | m)]))
        body.sort()
        flat = [v for _, b in body for v in b] + [255]
        text += ['/* picture, palette, boxes, then for each box its corners and the first entry of its ramp, + 128 for black */',
                 'static const uint8_t paint_boxes%d[] = {' % n]
        text += ['    ' + ', '.join(str(v) for v in flat[i:i + 24]) + ',' for i in range(0, len(flat), 24)] + ['};', '']
    text += ['static const uint16_t *const paint_colours[7] = { ' + ', '.join('paint_colours%d' % n for n in range(1, 8)) + ' };',
             'static const uint8_t *const paint_boxes[7] = { ' + ', '.join('paint_boxes%d' % n for n in range(1, 8)) + ' };', '',
             '#define PAINT_BOW       %d       /* the palette of a rainbow */' % BOW_PALETTE, '', '#endif', '']
    with open(OUT, 'w') as f:
        f.write('\n'.join(text))
    print(OUT, os.path.getsize(OUT))


def preview(name):
    sys.path[:0] = [os.path.join(ROOT, 'tools', 'map')]
    from PIL import Image

    import level
    from orig import MEM
    shots = []
    for n in range(1, 8):
        sets, place = pack(n)
        table = colours(sets)
        i, k, pics = level.Island(n - 1), 22, {}
        for c in (0, 1, 3, 5, 6, 8, 12, 16, 18, 19) if n == 1 else ():
            a = level.word(MEM, 0xD5FA + 2 * c)
            pics[c] = level.pixels(MEM, a, 2 if 8 <= c < 16 else 3, 24 if c < 8 else 16 if c < 18 else 18, True)
        for w, h, a, s in i.sprites:
            pics[k] = level.pixels(i.f, a, w, h, False)
            k += bin(s).count('1')
        for c, p in pics.items():
            keys, look = next((x, v) for part in ('common', n) for x, v in PAINT[part].items() if c in x)
            shots.append((shade(p, look, sets[place[keys]]), table[place[keys]]))
    size = 5
    im = Image.new('RGB', (13 * 34 * size, (len(shots) + 12) // 13 * 30 * size), (90, 150, 230))
    for j, (p, t) in enumerate(shots):
        for y, row in enumerate(p):
            for x, v in enumerate(row):
                if v:
                    im.paste(tuple(q * 255 // 7 for q in t[v]), (j % 13 * 34 * size + x * size, j // 13 * 30 * size + y * size, j % 13 * 34 * size + x * size + size, j // 13 * 30 * size + y * size + size))
    im.save(name)


if __name__ == '__main__':
    header()
    if len(sys.argv) > 1:
        preview(sys.argv[1])
