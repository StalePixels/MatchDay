#!/usr/bin/env python3
"""Paints the crowd, the trophy, the loading screen and the tunnel.

art/crowd/S-F.png, 32x24: frame F in the clothes of stand S. art/trophy.png and
art/loading/screen.png, 256x192. These have the original's shapes, so git ignores them.
data/tunnel.png is a drawing of its own.
"""
import os

from common import MEM, ROOT, bits, inside_of, load, plain_screen, rgb, save, tape_screen
from PIL import Image
from play import COLOURS, NAMES

FACE, COAT, STAND, GRASS = NAMES['FACE'], NAMES['COAT'], NAMES['STAND'], NAMES['GRASS']


def crowd():
    """The crowd has heads with open faces, bodies, and an aisle. The pixels that are set are
    people in the original. A face is a hole of a few pixels with people around it."""
    for frame in range(3):
        b = bits(0xE048 + 96 * frame, 4, 24)
        for stand in range(4):
            out = [[0] * 32 for _ in range(24)]
            for y in range(24):
                for x in range(32):
                    row = y // 6
                    who = (x // 5 + row * 3 + stand * 5) * 7 % 8
                    if 12 <= x <= 14 or (y < 5 and abs(abs(x - 13) - (4 - y) * 2 - 2) <= 1):    # the aisle
                        v = STAND + (3 if b[y][x] else 1)
                    elif b[y][x]:
                        inner = y % 6 < 2
                        v = FACE + 1 + (x + row + stand) % 3 if inner else COAT + 2 * who + 1
                    else:
                        v = COAT + 2 * who if y % 6 >= 3 else STAND + (y % 3 == 0)
                    out[y][x] = v
            save('crowd/%d-%d' % (stand, frame), out, COLOURS)


def trophy():
    """Set pixels are light on silver. What is not set, inside the cup, is silver in the dark."""
    b = plain_screen()
    cols = [0o000, 0o011, 0o001, 0o002, 0o112, 0o223, 0o334, 0o445, 0o556, 0o667, 0o777, 0o420, 0o530, 0o640, 0o750, 0o760, 0o771, 0o776]
    out = [[0] * 256 for _ in range(192)]
    cup = [[c if 84 <= x < 172 else 0 for x, c in enumerate(r)] for r in b]
    hole = inside_of(cup)
    for y in range(192):
        # the body of the cup: between the outer pixels, without the space in the handles
        body = [x for x in range(108, 148) if cup[y][x]]
        for x in range(256):
            ground = 0 if (x - 128) ** 2 + (y - 96) ** 2 * 2 > 15000 else 2 if (x - 128) ** 2 + (y - 96) ** 2 * 2 > 6500 else 3
            v = ground
            if b[y][x]:
                if 84 <= x < 172:
                    v = 10 - min(3, abs(x - 120) // 12)
                else:
                    v = 16 - min(4, (y - 46) % 32 // 6)
            elif body and body[0] <= x <= body[-1] and 34 <= y <= 160:
                v = 6 if abs(x - 122) < 9 else 5 if x < 140 else 4
            elif (x, y) in hole and 120 < y:
                v = 5
            elif 84 > x or x >= 172:
                if y and x and b[y - 1][x - 1]:
                    v = 0
            out[y][x] = v
    cols[1] = 0o777
    save('trophy', out, cols)


def loading():
    ink = tape_screen()
    cols = [0o000, 0o111, 0o222, 0o333, 0o444, 0o555, 0o666, 0o777,             # 0 greys
            0o030, 0o040, 0o141, 0o151, 0o252,                                 # 8 grass
            0o200, 0o300, 0o500, 0o611, 0o733,                                 # 13 red
            0o420, 0o530, 0o640, 0o750, 0o771,                                 # 18 yellow
            0o013, 0o024, 0o136, 0o247, 0o467,                                 # 23 light blue
            0o310, 0o421, 0o532, 0o643, 0o754,                                 # 28 skin
            0o001, 0o002, 0o013, 0o225, 0o446, 0o667]                          # 33 blue
    out = [[0] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            c, set_, other = ink(x, y)
            if c == 4:
                v = 10 if ((x + y // 2) // 24) & 1 else 11
                if (x * 37 + y * 91) % 53 == 0:
                    v -= 1
                if y > 184:
                    v = 9
            elif c == 0:
                v = 0
                if y < 72 and x < 135:                  # the name of the game: a light from above
                    v = 1 if y % 40 > 20 else 2
                    if y and ink(x, y - 1)[0] == 4:
                        v = 4
                elif x > 160 and y < 62:
                    v = 28 if ink(x, y - 1)[0] == 4 else 0
            elif c == 2:
                v = 16 if x < 160 and y < 70 or x < 163 else 15
                if ink(x + 2, y)[0] != 2 or ink(x, y + 2)[0] != 2:
                    v = 14
                elif ink(x, y - 1)[0] != 2:
                    v = 17
            elif c == 6:
                v = 21
                if x < 60:
                    v = 22 - (y & 7) // 3
                elif ink(x + 2, y)[0] != 6 or ink(x, y + 1)[0] != 6:
                    v = 20
                elif ink(x, y - 1)[0] != 6 or ink(x - 1, y)[0] != 6:
                    v = 22
            elif c == 5:
                v = 26
                if x < 112 and y > 150:
                    v = 27 if y < 176 else 25
                elif ink(x + 2, y)[0] != 5:
                    v = 25
            elif c == 1:
                v = 35 if y < 162 else 34 if y < 176 else 33
            elif c == 7:
                if x < 112:                             # the names of the authors: silver
                    v = (7, 7, 6, 6, 5, 5, 4, 4)[(y - 80) % 32 // 4]
                elif 166 <= x and y > 158:              # the ball
                    d = (x - 176) ** 2 + (y - 166) ** 2
                    v = 7 if d < 90 else 6 if d < 260 else 5
                else:                                   # faces, hands and legs
                    v = 31
                    if ink(x + 1, y)[0] != 7 or ink(x, y + 1)[0] != 7:
                        v = 30
                    elif ink(x - 1, y)[0] != 7:
                        v = 32
            else:
                v = 7
            out[y][x] = v
    save('loading/screen', out, cols)


def tunnel():
    G = NAMES
    out = [[0] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            band = (x + y) // 40 & 1
            v = GRASS + (3 if band else 5)
            if (x * 73 + y * 151 + (x * y) % 61 * 7) % 97 < 5:
                v -= 1
            # the stand behind: a wall that goes back
            if y < 48 and 104 <= x and x + y < 152:
                k = x + y
                v = G['BLUE'] + (2 if (x - 104) // 8 & 1 else 1)
                if k > 146:
                    v = G['BLACK'] + 6
            if x + y < 104 and y < 8 or (x >= 88 and y < 8 and x + y < 105):
                v = G['BLACK']
            if y < 8 and 96 <= x + y < 105 and x >= 88:
                v = G['YELLOW'] + 1
            if y >= 8 and x < 104 and x + y < 112:                      # the roof
                v = G['ORANGE'] + (1 if (y - 8) % 4 == 3 or (x + y + ((y - 8) // 4 & 1) * 5) % 10 == 0 else 2)
                if y < 10:
                    v = G['ORANGE'] + 3
            elif 72 <= x < 104 and y >= 8 and x + y < 120:              # its edge
                v = G['BLACK'] + (7 if x + y < 114 else 5)
            elif 72 <= x < 104 and x + y >= 120 and y < 96:             # in the tunnel
                deep = (x - 72) // 8
                v = G['STAND'] + min(3, deep) if (y + x) % 12 else G['STAND']
                if y > 92:
                    v = G['BLACK'] + 1
            if x < 72 and 40 <= y < 136:                                # the wall
                row = (y - 40) // 6
                v = G['RED'] + (0 if (y - 40) % 6 == 5 or (x + (row & 1) * 6) % 12 == 0 else 1 if (x // 12 * 5 + row * 3) % 7 else 2)
                if y < 43:
                    v = G['BLACK'] + 5
                if x >= 70:
                    v = G['BLACK'] + 6
                if y > 132:
                    v = G['BLACK'] + 3
            if x < 16 and y >= 88 and x + y < 152:                      # the stand in front
                v = G['BLUE'] + (2 if (x // 4) & 1 else 1)
                if x + y < 104:
                    v = G['YELLOW'] + 1
            if x < 16 and 88 <= y and x + y < 98:
                v = G['RED'] + 1
            out[y][x] = v
    im = Image.new('P', (256, 192))
    im.putdata([v for r in out for v in r])
    im.putpalette([v for c in COLOURS for v in rgb(c)])
    im.save(os.path.join(ROOT, 'data', 'tunnel.png'))


if __name__ == '__main__':
    crowd()
    trophy()
    loading()
    tunnel()
