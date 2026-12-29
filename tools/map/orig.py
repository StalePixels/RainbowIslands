"""The original's memory after its disk loader, with the file offset of each byte.

RAM[bank] is a 16K bank as the loader leaves it, and SRC[bank] has the file offset of
each byte, or -1. MEM is the 64K when the game starts, with the program unpacked, and
MSRC has the file offset of each byte that is in the file as it is.

The disk has 512-byte sectors, 9 to a track, and no directory. The loader counts
sectors from 0, track * 9 + sector. Tracks 14, 16 and 18 are not in the image.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Rainbow Islands.dsk')
PROGRAM = (2, 0xA200, 0x5E00)           # sector, address, length; the unpacker is at 0xA37F
SCREEN = 0x55                           # sector of the loading screen
# The level files: sector, bank, offset in the bank. Each has 16 sectors.
FILES = [(0xDF + 16 * n, bank, at) for n, (bank, at) in enumerate(
    [(1, 0x2000), (3, 0), (3, 0x2000), (4, 0), (4, 0x2000), (6, 0), (6, 0x2000), (1, 0)])]

with open(FILE, 'rb') as f:
    DATA = f.read()

TRACKS = {}
at = 256
while at < len(DATA):
    TRACKS[DATA[at + 16]] = at
    at += 4864


def offset(sector, n=0):
    """The offset in the file of byte n from the start of a sector."""
    s, n = sector + n // 512, n % 512
    return TRACKS[s // 9] + 256 + s % 9 * 512 + n


RAM = [bytearray(16384) for _ in range(8)]
SRC = [[-1] * 16384 for _ in range(8)]
MEM = bytearray(65536)
MSRC = [-1] * 65536


def put(bank, at, sector, n):
    SRC[bank][at] = offset(sector, n)
    RAM[bank][at] = DATA[SRC[bank][at]]


for n in range(PROGRAM[2]):
    a = PROGRAM[1] + n
    if a < 0xC000:
        put(2, a - 0x8000, PROGRAM[0], n)
    else:
        put(0, a - 0xC000, PROGRAM[0], n)
for sector, bank, base in FILES:
    for n in range(8192):
        put(bank, base + n, sector, n)


# The program is stored with its runs of zeros short: after three zeros comes a
# byte that is the number of zeros still to write, plus 1. It fills
# 0x5B00 to 0xFFFF, and MEM[a] comes from file offset MSRC[a].
PACKED, FIRST, GO = 0xA3DB, 0x5B00, 0x7400
COUNTS = []                             # the file offsets of the counts of zeros


def unpack():
    at, to, zeros = PACKED, FIRST, 0

    def take():
        nonlocal at
        at += 1
        n = at - 1
        return (RAM[2][n - 0x8000], SRC[2][n - 0x8000]) if n < 0xC000 else (RAM[0][n - 0xC000], SRC[0][n - 0xC000])
    while to < 0x10000:
        MEM[to], MSRC[to] = take()
        zeros = zeros + 1 if MEM[to] == 0 else 0
        to += 1
        if zeros == 3 and to < 0x10000:
            count, at_file = take()
            COUNTS.append(at_file)
            to += (count - 1) & 255
            zeros = 0
    return at


PACKED_END = unpack()
os.makedirs(OUT, exist_ok=True)


def pieces(offsets):
    """The pieces in the file of a run of file offsets."""
    out = []
    for o in offsets:
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': o, 'length': 1})
    return out
