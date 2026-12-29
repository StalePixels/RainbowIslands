"""An island's file, decoded: tiles, scripts, round lists, maps and sprites.

Addresses are those of the file at 0x97C0, where the game copies it. FSRC gives the
offset in the disk image of each address.
"""
import orig
from orig import MEM, RAM, SRC

BASE, SIZE = 0x97C0, 0x1F00
BANKS = 0x7027          # for each island: the bank, and the top of its address


def word(m, a):
    return m[a] | m[a + 1] << 8


def big(m, a):
    return m[a] << 8 | m[a + 1]


class Bits:
    def __init__(self, m, a):
        self.m, self.a, self.b = m, a, 0

    def get(self, n):
        v = 0
        for _ in range(n):
            v = v << 1 | (self.m[self.a] >> (7 - self.b) & 1)
            self.b += 1
            if self.b == 8:
                self.a, self.b = self.a + 1, 0
        return v

    def end(self):
        return self.a + (self.b > 0)


class Island:
    def __init__(self, n):
        v = MEM[BANKS + n]
        bank, at = v & 7, ((v ^ v & 7) & 0xF0) * 256 - 0xC000
        self.f, self.src = bytearray(65536), [-1] * 65536
        self.f[BASE:BASE + SIZE] = RAM[bank][at:at + SIZE]
        self.src[BASE:BASE + SIZE] = SRC[bank][at:at + SIZE]
        self.solid = self.f[BASE + 0x90]        # the first tile that things stand on
        a, to, self.parts = BASE + 0x91, 0x8000, []
        for i in range(6):                      # tiles, scripts, 4 rounds
            length = word(self.f, BASE + 2 * i)
            self.parts.append((a, length, to))
            a, to = a + length, to + length
        self.map = a
        self.nodes()
        self.sprites = []
        a = self.map + big(self.f, self.map + 30) + 1
        self.directory = a
        while self.f[a] != 0xFF:
            self.sprites.append((self.f[a], self.f[a + 1], word(self.f, a + 2), self.f[a + 4]))
            a += 5
        self.directory_end = a + 1

    def nodes(self):
        """The dictionary: pairs of codes, and whether the second goes below."""
        f, b = self.f, self.map
        count = big(f, b + 2 * f[b + 1] + 4) - 255
        self.dict = b + big(f, b + 28)
        bits = Bits(f, self.dict)
        self.node = [[(bits.get(3), bits.get(8)), (bits.get(3), bits.get(8)), 0] for _ in range(count)]
        self.dict_end = bits.end()
        flags, at, last = f[b + 3], 0, 0xFF
        for i in range(f[b + 1] + 1):
            v = big(f, b + 4 + 2 * i)
            if flags >> i & 1:
                for k in range(at, min(at + v - last, count)):
                    self.node[k][2] = 1
            at, last = at + v - last, v

    def round(self, r):
        """(rows, cells with None where the map has nothing, first and end address)"""
        f, b = self.f, self.map
        a, rows = b + big(f, b + 20 + 2 * r), f[b + 0x21 + 2 * r]
        skip = -rows & 3
        size, bits = (rows + skip) * 32, Bits(f, a)
        g = [None] * (size + 256)

        def put(c, high, low):
            if not high:
                g[c] = low
                return
            one, two, below = self.node[(high - 1) << 8 | low]
            put(c, *one)
            while g[c] is not None:
                c += 32 if below else 1
            put(c, *two)
        at = skip * 32
        while at < size:
            if not bits.get(1):
                at += bits.get(8)
                continue
            high = bits.get(3) if bits.get(1) else 0
            put(at, high, bits.get(8))
            at += 1
        return rows, g[skip * 32:size], a, bits.end()


def pixels(m, a, width, height, mirrored):
    """Rows of 0 clear, 1 black, 2 white. mirrored: odd rows are stored mirrored."""
    out = []
    for y in range(height):
        row = []
        for x in range(width):
            k, v = m[a + 2 * x], m[a + 2 * x + 1]
            for i in range(8) if mirrored and y & 1 else range(7, -1, -1):
                row.append(2 if v >> i & 1 else 0 if k >> i & 1 else 1)
        a += 2 * width
        if mirrored and y & 1:
            # each byte came out mirrored: put the bytes from the right too
            row = [p for x in range(width - 1, -1, -1) for p in row[8 * x:8 * x + 8]]
        out.append(row)
    return out
