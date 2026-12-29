#!/usr/bin/env python3
"""Draws data/pitch.png: the pitch, the goals and the boards, 1024x168, from line 24 of the
screen on. The original has no picture of them. It draws lines, and these are at the same places.
"""
import os

from common import ROOT, rgb
from PIL import Image
from play import COLOURS, NAMES

W, H, TOP = 1024, 168, 24
MIRROR = 1021                   # the right half is the left one, mirrored: x becomes 1021 - x
GRASS, LINE, NET = NAMES['GRASS'], NAMES['LINE'], NAMES['NET']

LETTERS = {
    'A': '01110 10001 10001 11111 10001 10001 10001', 'E': '11111 10000 10000 11110 10000 10000 11111',
    'F': '11111 10000 10000 11110 10000 10000 10000', 'G': '01111 10000 10000 10011 10001 10001 01111',
    'I': '11111 00100 00100 00100 00100 00100 11111', 'L': '10000 10000 10000 10000 10000 10000 11111',
    'M': '10001 11011 10101 10101 10001 10001 10001', 'N': '10001 11001 11001 10101 10011 10011 10001',
    'O': '01110 10001 10001 10001 10001 10001 01110', 'P': '11110 10001 10001 11110 10000 10000 10000',
    'R': '11110 10001 10001 11110 10100 10010 10001', 'S': '01111 10000 10000 01110 00001 00001 11110',
    'T': '11111 00100 00100 00100 00100 00100 00100', 'U': '10001 10001 10001 10001 10001 10001 01110',
    'X': '10001 10001 01010 00100 01010 10001 10001', 'Y': '10001 10001 01010 00100 00100 00100 00100',
    'C': '01111 10000 10000 10000 10000 10000 01111', ' ': '00000 ' * 7,
}
# text, ground, letters: names of ramps, 128 pixels each
BOARDS = [('SPECTRUM NEXT', 'RED', 'BLACK'), ('STALE PIXELS', 'BLUE', 'YELLOW'), ('FAIR PLAY', 'YELLOW', 'RED'), ('SPOOGE', 'GREEN', 'BLACK')]


def main():
    p = [[0] * W for _ in range(H)]

    def put(x, y, c, both=True):
        y -= TOP
        for at in (x, MIRROR - x) if both else (x,):
            if 0 <= at < W and 0 <= y < H:
                p[y][at] = c

    # grass: twelve bands to each half, between the goal line and the line in the middle
    for y in range(40, 192):
        near = 199.5 - y            # the goal line here
        for x in range(W):
            side = min(x, MIRROR - x)
            band = int((side - near) / (510.5 - near) * 12 + 100) & 1
            c = GRASS + (3 if band else 5)
            # blades: a few single pixels, in rows that look farther away at the top
            n = (x * 73 + y * 151 + (x * y) % 61 * 7) % 97
            if n < 5:
                c -= 1
            elif n == 9:
                c += 1
            p[y - TOP][x] = c
    for x in range(W):
        for y, c in ((40, GRASS), (41, GRASS + 1), (42, GRASS + 7)):
            p[y - TOP][x] = c

    # boards
    for x in range(W):
        text, ground, ink = BOARDS[x // 128 % 4]
        g, i = NAMES[ground], NAMES[ink]
        k = x % 128
        for y in range(24, 40):
            c = g + (3 if y == 26 else 1 if y > 37 else 2)
            if y < 26:
                c = NAMES['BLACK'] + (6 if y == 24 else 4)
            if k in (0, 127):
                c = NAMES['BLACK'] + 1
            p[y - TOP][x] = c
        start = (128 - len(text) * 8) // 2 + 1
        n, r = divmod(k - start, 8)
        if 0 <= n < len(text) and r < 5:
            for row, bits in enumerate(LETTERS[text[n]].split()):
                if bits[r] == '1':
                    p[28 + row - TOP][x] = 7 if ink == 'BLACK' else i + 2

    def span(y, a, b, c=LINE):
        for x in range(a, b + 1):
            put(x, y, c)

    def line(x0, y0, x1, y1, thick, c=LINE):
        for y in range(y0, y1 + 1):
            x = x0 + (x1 - x0) * (y - y0) / (y1 - y0)
            for t in range(thick):
                put(int(x + .5) + t, y, c)

    span(55, 144, 510)
    span(184, 15, 510)
    line(144, 55, 15, 184, 2)
    span(71, 128, 213)
    span(160, 39, 168)
    line(212, 71, 167, 160, 2)
    span(79, 120, 153)
    span(144, 55, 104)
    line(152, 79, 103, 144, 2)
    for x in (164, 165, 166):
        put(x, 111, LINE)
        put(x, 112, LINE)
    for y in range(55, 185):
        put(511, y, LINE, False)
        put(512, y, LINE, False)
    for x in range(509, 515):
        put(x, 111, LINE, False)
        put(x, 112, LINE, False)

    def ellipse(cx, cy, a, b, want):
        for step in range(4000):
            import math
            t = step * math.pi / 2000
            x, y = cx + a * math.cos(t), cy + b * math.sin(t)
            if want(x, y):
                yield int(math.floor(x + .5)), int(math.floor(y + .5))

    for x, y in ellipse(511.5, 111.5, 62.5, 22.3, lambda x, y: x < 511):
        put(x, y, LINE)
        put(x + 1 if 500 > x > 0 and abs(y - 111.5) < 19 else x, y, LINE)
    for x, y in ellipse(165.5, 112, 50.5, 22.5, lambda x, y: x > 213 - (y - 71) / 2 and y > 93):
        put(x, y, LINE)
        if abs(y - 112) < 16:
            put(x + 1, y, LINE)

    # a goal: the net first, then the frame
    def quad(a, b, c, d):
        """A net between four corners: a to b at the top, d to c below."""
        for i in range(0, 161):
            for j in range(0, 161):
                u, v = i / 160, j / 160
                x = (a[0] * (1 - u) + b[0] * u) * (1 - v) + (d[0] * (1 - u) + c[0] * u) * v
                y = (a[1] * (1 - u) + b[1] * u) * (1 - v) + (d[1] * (1 - u) + c[1] * u) * v
                x, y = int(x + .5), int(y + .5)
                if (x + y) % 4 == 0 or (x - y) % 4 == 0:
                    put(x, y, NET + 1)
    quad((67, 85), (100, 61), (95, 92), (60, 124))         # the back
    quad((67, 85), (75, 85), (75, 124), (60, 124))         # this side
    quad((100, 61), (107, 61), (107, 92), (95, 92))        # the far side
    quad((67, 85), (100, 61), (107, 61), (75, 85))         # the roof
    line(100, 61, 67, 85, 1, NET)
    line(95, 92, 60, 124, 1, NET)
    line(67, 85, 60, 124, 1, NET)
    line(100, 61, 95, 92, 1, NET)
    span(124, 60, 76, LINE)
    span(92, 95, 108, LINE)
    span(85, 67, 76, LINE)
    span(61, 100, 107, LINE)
    line(106, 61, 74, 85, 2)
    line(74, 85, 74, 124, 2)
    line(106, 61, 106, 92, 2)
    for y in range(86, 125):
        put(76, y, LINE + 2)
    for y in range(63, 93):
        put(108, y, LINE + 2)

    im = Image.new('P', (W, H))
    im.putdata([v for r in p for v in r])
    im.putpalette([v for c in COLOURS for v in rgb(c)])
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    im.save(os.path.join(ROOT, 'data', 'pitch.png'))


if __name__ == '__main__':
    main()
