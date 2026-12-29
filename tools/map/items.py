#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original that the map knows.

usage: items.py
An item has an id, a kind, its pieces in the file, and its address in the running game.
Items in the program are at their unpacked address. Items of an island are at their
address in the island's file, which the game copies to 0x97C0.
"""
import json
import os

import orig
from level import BASE, Island, big

ITEMS = []
# In bank 1, at 0xC000. The game copies the first 0x1F00 bytes to 0x97C0 for the ending.
BANK1 = [
    ('ending/picture', 'packed', 0xC001, 0xC970, '0xA66C, from 0x97C0'),
    ('ending/code', 'code', 0xC970, 0xCA84, '0xFF4B'),
    ('ending/texts', 'text', 0xCA84, 0xCE41, '0xA639 and 0x5F47'),
    ('ending/code2', 'code', 0xCE41, 0xCF85, 'ending/code'),
    ('title/code', 'code', 0xCF87, 0xD0BC, '0x5C6B'),
    ('title/scores', 'table', 0xD0BC, 0xD198, 'the best 5, and texts'),
    ('title/code2', 'code', 0xD198, 0xD2D8, '0x5C6B'),
    ('title/texts', 'text', 0xD2D8, 0xD3B8, 'title/code'),
    ('island/intro-code', 'code', 0xD3B8, 0xD45A, '0x5DB3'),
    ('island/intro-data', 'text', 0xD45A, 0xD4DE, '0xD3B8'),
    ('sound/code', 'code', 0xD4DE, 0xD86D, '0x5C68'),
    ('sound/notes', 'table', 0xD86D, 0xD885, '0xD7F0'),
    ('sound/lengths', 'table', 0xD887, 0xD895, '0xD7D6'),
    ('sound/pattern-table', 'table', 0xD895, 0xD8FD, '0xD74A'),
    ('sound/tune-table', 'table', 0xD8FD, 0xD90F, '0xD712'),
    ('sound/tunes', 'tune', 0xD90F, 0xD963, '0xD744'),
    ('sound/patterns', 'tune', 0xD963, 0xDE37, '0xD798'),
    ('sound/envelopes', 'table', 0xDE37, 0xDE8F, '0xD541'),
    ('sound/effects', 'table', 0xDE8F, 0xDF73, '0xD525'),
    ('sound/channels', 'state', 0xDF73, 0xDFE3, '0xD520'),
]


def add(name, kind, address, offsets, **more):
    ITEMS.append({'id': name, 'kind': kind, 'address': '0x%04X' % address,
                  'pieces': orig.pieces([o for o in offsets if o >= 0]), **more})


def program(name, kind, first, last, **more):
    """Bytes of the program from first to last - 1. Runs of zeros are not in the file."""
    add(name, kind, first, orig.MSRC[first:last], **more)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    add('loading/screen', 'screen', 0x4000, [orig.offset(orig.SCREEN, n) for n in range(6912)])
    with open(os.path.join(here, 'program.json')) as f:
        for name, kind, first, last, note in json.load(f):
            first, last, more = int(first, 16), int(last, 16), {'used_by': note} if note else {}
            if kind == 'sprite':        # 24 pixels wide, but for the smoke, which is 16
                w = 2 if last - first in (20, 44, 64) else 3
                more['shape'] = [w, (last - first) // (2 * w)]
            program(name, kind, first, last, **more)
    # the disk: the header of each track, the loader, the headers of the files
    for t, a in sorted(orig.TRACKS.items()):
        add('disk/track%02d' % t, 'track-header', 0, range(a, a + 256))
    add('disk/header', 'disk-header', 0, range(256))
    add('disk/loader', 'code', 0xFE00, [orig.offset(0, n) for n in range(0x1AE)])
    add('disk/program-header', 'table', 0x8000, [orig.offset(1, n) for n in range(17)])
    for n in range(8):
        add('disk/file-header%d' % (n + 1), 'table', 0, [orig.offset(0x63 + n, k) for k in range(5)])
    add('disk/unpacker', 'code', 0xA37F, [orig.offset(2, 0x17F + n) for n in range(0x5C)])
    add('disk/counts', 'counts', 0, orig.COUNTS)
    # bank 1: the ending and the sound
    for name, kind, first, last, note in BANK1:
        add(name, kind, first, orig.SRC[1][first - 0xC000:last - 0xC000], used_by=note)
    for n in range(7):
        i, at = Island(n), lambda a, b: i.src[a:b]
        k = 'island%d/' % (n + 1)
        add(k + 'header', 'table', BASE, at(BASE, BASE + 0x10))
        add(k + 'attributes', 'attributes', 0xF280, at(BASE + 0x10, BASE + 0x91), solid=i.solid)
        for name, (a, length, to) in zip(['tiles', 'scripts', 'round1', 'round2', 'round3', 'round4'], i.parts):
            add(k + name, {'t': 'tiles', 's': 'scripts', 'r': 'births'}[name[0]], to, at(a, a + length))
        add(k + 'map-header', 'table', i.map, at(i.map, i.map + 0x28))
        for r in range(4):
            rows, _, a, end = i.round(r)
            add(k + 'map%d' % (r + 1), 'map', a, at(a, end), rows=rows)
        add(k + 'dictionary', 'dictionary', i.dict, at(i.dict, i.dict_end), entries=len(i.node))
        add(k + 'sprite-list', 'table', i.directory, at(i.directory, i.directory_end))
        for s, (w, h, a, shifts) in enumerate(i.sprites):
            add(k + 'sprite%02d' % s, 'sprite', a, at(a, a + 2 * w * h), width_bytes=w, height=h, masked=True)
    with open(os.path.join(here, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')


if __name__ == '__main__':
    main()
