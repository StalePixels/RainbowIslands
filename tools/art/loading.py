#!/usr/bin/env python3
"""Paints the loading screen, art/loading/screen.png, from the original's pixels and colours.

usage: tools/art/loading.py [SHEET.png]     SHEET: the original beside the result

Each pixel gets a material. PLACES says which, by the cell of 8 by 8 pixels and the colour that it
has in the original: so two things that share a cell, and there a colour, are two materials again.
A material has a ramp from dark to light. The step comes from the side that faces the light, at the
top left, and from the pattern of dots that the original shades with: the dots go.
"""
import math
import os
import sys

sys.dont_write_bytecode = True
TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools'))
import config  # noqa: E402
import originals  # noqa: E402
import pictures  # noqa: E402
from PIL import Image  # noqa: E402

W, H, CLEAR = 256, 192, 227
ALL = [(x, y) for y in range(H) for x in range(W)]
SIDES = ((1, 0), (-1, 0), (0, 1), (0, -1))
CORNERS = ((1, 1), (-1, -1), (1, -1), (-1, 1))
LIGHT = (-.6, -.8)
HUES = 'kbrmgcyw'               # the Spectrum's colours, 0 to 7

# Dark to light, three levels of 0 to 7 for each colour.
RAMPS = {
    'line': '001', 'sky': '102 103 203 303 403 413 523 633 743 753 764 765',
    'sea': '013 024 035 036 046 047 157 267 377', 'glint': '567 677 777',
    'wing': '224 335 446 557 667 677 777', 'white': '335 446 557 667 777 777',
    'logo': '446 557 667 777 777', 'sign': '510 620 730 740 750 761 773 776',
    'red': '200 300 400 500 610 721 743', 'cap': '200 300 400 500 600 711 733 766',
    'gold': '310 420 530 640 750 761 773 776', 'sun': '620 730 740 750 761 773',
    'skin': '410 521 631 642 753 764 775', 'lip': '300 500 611 733',
    'pink': '302 413 524 635 746 757 777', 'plume': '202 313 424 535',
    'shirt': '013 024 035 046 157 267 477', 'trousers': '202 303 414 515 626 747',
    'leaf': '010 020 030 131 241 352 463', 'palm': '020 030 141 251 362',
    'beak': '510 620 730 741 763', 'bug': '420 530 640 750 761 773',
    'arc_red': '500 600 710 721', 'arc_yellow': '640 750 760 772', 'arc_green': '030 140 150 262',
    'arc_blue': '013 014 025 036', 'inset': '014 025 036 147 257 367 477 577',
    'fur': '001 002 102 103 113 214 325', 'hair': '100 200 210 310 320 431', 'crow': '001 002 012 013 124 235',
    'taito': '025 036 047 157 267 377 577', 'graftgold': '530 640 750 761 773 776',
    'ocean': '025 036 147 257 467 577 777', 'text': '557 667 777',
}
RAMPS = {k: [tuple(map(int, c)) for c in v.split()] for k, v in RAMPS.items()}

# '#' in PLACES is the pattern of dots of red and white.
# The material of each colour, where PLACES does not say another.
PLAIN = {'k': 'line', 'b': 'arc_blue', 'r': 'red', 'm': 'pink', 'g': 'leaf', 'c': 'sea', 'y': 'gold', 'w': 'white'}

# cells x0 y0 x1 y1 (a part of a cell is a part of 8 pixels), colours, material, and steps to add (0 to 1). A later line goes before an earlier.
PLACES = [
    # the sky at both sides, and the horizon
    (4, 0, 7, 4, 'm', 'sky', 0), (4, 2, 7, 4, 'c', 'sky', 0), (4, 4, 4, 4, 'y', 'sky', 0),
    (2, 4, 3, 4, 'c', 'sky', 0), (28, 2, 30, 2, 'my', 'sky', 0), (31, 3, 31, 5, 'cy', 'sky', 0),
    # wings and small bees
    (0, 0, 3, 4, 'w', 'wing', 0), (24, 0, 29, 3, 'w', 'wing', 0), (28, 6, 31, 8, 'w', 'wing', 0),
    # the arc of the rainbow
    (5, 2, 8, 6, 'r', 'arc_red', 0), (5, 3, 8, 6, 'y', 'arc_yellow', 0), (6, 4, 8, 6, 'g', 'arc_green', 0),
    (7, 6, 8, 6, 'c', 'sea', 0), (9, 0, 23, 3, 'r', 'arc_red', 0), (24, 6, 26, 7, 'g', 'arc_green', 0),
    (24, 6, 25, 6, 'r', 'arc_green', 0), (26, 5, 27, 7, 'y', 'arc_yellow', 0), (26, 5, 27, 7, 'r', 'arc_red', 0),
    # the two words, and the picture between them
    (8, 0, 22, 4, 'w', 'logo', 0), (10, 3, 13, 4, 'b', 'inset', 0), (16, 3, 21, 4, 'c', 'inset', 0),
    (10, 4, 13, 4, 'w', 'wing', 0), (14, 2, 16, 4, 'g', 'palm', 0), (16, 3, 19, 5, 'y', 'sun', 0),
    (9, 6, 22, 7, 'y', 'sign', 0), (9, 5, 22, 5, 'w', 'logo', 0), (13, 6, 13, 6, 'c', 'sea', 0),
    (17, 0, 22, 2, '#', 'arc_red', .2),
    # the light of the sun on the sea
    (17, 8, 26, 14, 'w', 'glint', 0),
    # the large bee
    (1, 5, 6, 8, 'y', 'gold', 0), (1, 6, 2, 7, 'w', 'gold', 0), (5, 5, 5, 5, 'y', 'arc_yellow', 0), (0, 8, 4, 13, 'm', 'plume', 0),
    (5, 8, 9, 12, 'm', 'pink', 0), (6, 11, 9, 11, 'w', 'pink', .2), (9, 10, 9, 10, 'w', 'pink', .2),
    (4, 8, 4, 9, 'w', 'fur', .7), (4, 10, 5, 13, 'w', 'fur', .7), (6, 13, 7, 13, 'w', 'fur', .7),
    # the boy
    (9, 8, 15, 11, 'r', 'cap', 0), (11, 9, 11, 10, 'w', 'cap', .3), (11, 9, 19, 14, 'y', 'skin', 0),
    (13, 14, 16, 15, 'r', 'skin', -.2), (16, 14, 16, 14, 'r', 'lip', 0), (18, 12, 18, 12, 'r', 'skin', -.1),
    (19, 11, 21, 14, 'y', 'skin', .1), (19, 11, 21, 14, 'r', 'skin', -.25),
    (9, 15, 18, 18, 'c', 'shirt', 0), (11, 15, 12, 15, 'w', 'shirt', .4), (12, 16, 19, 19, 'm', 'trousers', 0),
    (19, 15, 20, 16, 'y', 'gold', 0), (15, 17, 16, 18, 'y', 'gold', 0),
    (8, 17, 10, 19, 'y', 'skin', .1), (8, 17, 10, 19, 'r', 'skin', -.25),
    (8, 19.5, 8, 19, 'y', 'gold', 0), (10.25, 19.5, 10, 19, 'y', 'gold', 0),
    (9.75, 22, 9.5, 22, 'w', 'gold', 0),
    # the worm, the crow in its egg, and what grows
    (27, 11, 31, 15, 'y', 'bug', 0), (25, 17, 26, 18, 'y', 'beak', 0), (24, 18, 30, 21, 'y', 'gold', 0),
    (22, 20, 25, 21, 'r', 'gold', -.4), (22, 20, 23, 21, 'y', 'gold', -.1), (29, 18, 30, 19, 'r', 'gold', -.4),
    (27, 17, 30, 17, 'w', 'crow', .8), (4, 17, 4, 17, 'y', 'red', .3), (11, 21, 11, 21, 'r', 'leaf', -.2),
    (20, 20, 20, 20, 'r', 'leaf', -.2),
    # the names
    (0, 20, 5, 21, 'cw', 'taito', 0), (12, 20, 19, 21, 'w', 'graftgold', 0), (26, 20, 31, 21, 'wc', 'ocean', 0),
    (0, 22, 8.75, 23, 'w', 'text', 0), (10.5, 22, 31, 23, 'w', 'text', 0), (9, 23, 10, 23, 'w', 'text', 0),
]

# Cells where the dots are thin: more of them count, and one alone is what is around it.
THIN = [(20, 17, 23, 19), (6, 17, 12, 22), (12, 15, 19, 19), (11, 9, 14, 11), (9, 15, 11, 18)]

# Black that is not a line: corners of an area in pixels, and what it is.
AREAS = [
    ('sky', [(0, 0), (144, 0), (142, 3), (92, 6), (64, 12), (64, 44), (32, 44), (32, 26), (18, 22), (0, 26)]),
    ('sky', [(140, 0), (256, 0), (256, 24), (222, 24), (216, 22), (190, 20), (186, 12), (170, 6), (150, 2)]),
    ('sky', [(60, 0), (100, 0), (98, 5), (80, 8), (70, 14), (66, 24), (64, 36), (60, 36)]),
    ('inset', [(112, 16), (128, 22), (128, 34), (112, 34)]),
    ('fur', [(10, 40), (62, 46), (78, 62), (78, 84), (66, 106), (44, 110), (12, 106), (0, 100), (0, 62)]),
    ('fur', [(180, 22), (206, 20), (222, 28), (232, 36), (244, 34), (244, 46), (216, 46), (196, 42)]),
    ('hair', [(84, 82), (100, 72), (120, 68), (138, 72), (150, 86), (142, 78), (126, 76), (124, 90), (104, 104), (92, 98), (84, 116)]),
    ('crow', [(196, 134), (216, 130), (236, 134), (248, 140), (246, 150), (228, 152), (206, 158), (198, 156), (196, 142)]),
]

# From the top to the bottom, not by the light: material, first and last row.
FALLS = {'sky': (0, 42), 'inset': (18, 40), 'taito': (178, 158), 'graftgold': (178, 158), 'ocean': (176, 158),
         'sign': (66, 46), 'text': (192, 172)}


def original():
    """The colour of each pixel, and if its bit is set. Dicts by (x, y)."""
    cfg = config.load(pictures.CONFIG)
    tables = pictures.Tables(pictures.TABLES)
    tables.configure(cfg)
    files = originals.Originals(os.path.join(TOP, 'original'), cfg)
    screen = next(p for p in tables.pictures if p.id == pictures.LOADING_ID)
    data = b''.join(files[f][o:o + n] for f, o, n in screen.pieces)
    hue, shown = {}, {}
    for x, y in ALL:
        bit = data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
        cell = data[6144 + (y >> 3) * 32 + (x >> 3)]
        n = cell & 7 if bit else cell >> 3 & 7
        hue[x, y] = HUES[n]
        v = 255 if cell & 64 else 205
        shown[x, y] = v * (n >> 1 & 1), v * (n >> 2 & 1), v * (n & 1)
    return hue, shown


def inside(x, y, corners):
    odd = False
    for (ax, ay), (bx, by) in zip(corners, corners[1:] + corners[:1]):
        if (ay > y + .5) != (by > y + .5) and x + .5 < (bx - ax) * (y + .5 - ay) / (by - ay) + ax:
            odd = not odd
    return odd


def dots(dark, corner):
    """The pixels that are part of a pattern of dots: the sides differ, and the corners do not.
    dark: True or False for each pixel. corner: how many corners may differ."""
    seed = set()
    for x, y in dark:
        sides = [dark[q] != dark[x, y] for q in ((x + a, y + b) for a, b in SIDES) if q in dark]
        corners = [dark[q] == dark[x, y] for q in ((x + a, y + b) for a, b in CORNERS) if q in dark]
        if sum(sides) >= len(sides) - 1 and sum(corners) >= len(corners) - corner:
            seed.add((x, y))
    return {(x, y) for x, y in seed if any((x + a, y + b) in seed for a, b in SIDES + CORNERS)}


def shape(points, reach):
    """For each pixel the distance to the outside, and how much that side faces the light, -1 to 1."""
    near = sorted((math.hypot(a, b), a, b) for a in range(-reach, reach + 1) for b in range(-reach, reach + 1) if a or b)
    out = {}
    for x, y in points:
        first, sx, sy = None, 0, 0
        for d, a, b in near:
            if first is not None and d > first + .8:
                break
            q = x + a, y + b
            if q not in points and 0 <= q[0] < W and 0 <= q[1] < H:
                first = first or d
                sx, sy = sx + a / d, sy + b / d
        size = math.hypot(sx, sy) or 1
        out[x, y] = first or reach + 1, (sx * LIGHT[0] + sy * LIGHT[1]) / size
    return out


def paint(hue):
    what, add = {}, {}
    dark = {p: hue[p] == 'k' for p in ALL}
    thin = {(x, y) for x0, y0, x1, y1 in THIN for y in range(8 * y0, 8 * y1 + 8) for x in range(8 * x0, 8 * x1 + 8)}
    pattern = dots(dark, 1) | dots(dark, 2) & thin
    checks = dots({p: hue[p] == 'r' for p in ALL if hue[p] in 'rw'}, 1)
    for p in ALL:
        what[p], add[p] = PLAIN[hue[p]], 0
    for x0, y0, x1, y1, colours, material, more in PLACES:
        for y in range(int(8 * y0), 8 * y1 + 8):
            for x in range(int(8 * x0), int(8 * x1) + 8):
                if hue[x, y] in colours or colours == '#' and (x, y) in checks:
                    what[x, y], add[x, y] = material, more
    # a black dot of a pattern is a darker step of what is around it
    black = {p for p in ALL if hue[p] == 'k'}
    for x, y in black & pattern:
        near = [what[q] for q in ((x + a, y + b) for a, b in SIDES) if q in what and q not in black]
        if near:
            what[x, y] = max(sorted(set(near)), key=near.count)
            add[x, y] = 0
    for x, y in pattern:
        around = [(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1) if (x + a, y + b) in hue]
        if what[x, y] != 'line':
            many = sum(q in black for q in around) / len(around)
            add[x, y] -= .3 * many + .6 * max(0, many - .5) + .08
    # black that is a thing: a line stays round what is on it
    for material, corners in AREAS:
        for x, y in black - pattern:
            if what[x, y] == 'line' and inside(x, y, corners):
                edge = [what.get((x + a, y + b)) for a, b in SIDES]
                if material != 'sky' or all(e in (None, 'line', 'sky') for e in edge):
                    what[x, y] = material
    for x, y in sorted(thin):
        near = [what[x + a, y + b] for a, b in SIDES]
        if what[x, y] not in near:
            what[x, y], add[x, y] = max(sorted(set(near)), key=near.count), 0
    colour = {}
    for material in sorted(set(what.values())):
        ramp = RAMPS[material]
        points = {p for p in ALL if what[p] == material}
        reach = 9 if material in ('fur', 'hair', 'crow') else 7
        form = shape(points, reach) if len(ramp) > 1 else {}
        for x, y in points:
            if material in FALLS:
                first, last = FALLS[material]
                t = (y + .5 - first) / (last - first)
            elif material == 'sea':
                t = .95 - .55 * (y - 44) / 80
            elif form:
                d, face = form[x, y]
                t = .62 + face * max(0, 1 - (d - 1) / reach) * .42
                if material in ('fur', 'hair', 'crow'):
                    t = .34 + face * max(0, 1 - (d - 1) / reach) * .4
            else:
                t = 0
            colour[x, y] = max(0, min(len(ramp) - 1, int((t + (0 if material == 'sky' else add[x, y])) * len(ramp))))
    return what, tidy(what, colour)


def tidy(what, step):
    """A single pixel gets the step of most pixels of its material around it."""
    for _ in range(3):
        new = dict(step)
        for x, y in ALL:
            near = [step[q] for q in ((x + a, y + b) for a, b in SIDES + CORNERS + ((0, 0),)) if what.get(q) == what[x, y]]
            most = max(sorted(set(near)), key=near.count)
            if near.count(most) > near.count(step[x, y]) + 1:
                new[x, y] = most
        step = new
    return step


def main():
    hue, shown = original()
    what, step = paint(hue)
    colour = {p: RAMPS[what[p]][step[p]] for p in ALL}
    used = sorted(set(colour.values()))
    index = {c: n if n < CLEAR else n + 1 for n, c in enumerate(used)}
    palette = [0] * 768
    for c, n in index.items():
        palette[3 * n:3 * n + 3] = [(v * 255 + 3) // 7 for v in c]
    palette[3 * CLEAR:3 * CLEAR + 3] = 255, 0, 255
    image = Image.new('P', (W, H))
    image.putpalette(palette)
    image.putdata([index[colour[p]] for p in ALL])
    path = os.path.join(TOP, 'art', 'loading', 'screen.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.save(path)
    if sys.argv[1:]:
        old = Image.new('RGB', (W, H))
        old.putdata([shown[p] for p in ALL])
        both = Image.new('RGB', (W * 8 + 8, H * 4), (90, 90, 90))
        both.paste(old.resize((W * 4, H * 4), 0), (0, 0))
        both.paste(image.convert('RGB').resize((W * 4, H * 4), 0), (W * 4 + 8, 0))
        both.save(sys.argv[1])
    print(f'{len(used)} colours')


if __name__ == '__main__':
    main()
