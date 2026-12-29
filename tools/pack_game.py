#!/usr/bin/env python3
"""Writes data/game.bin, which the Makefile puts after the program in the NEX.

In this order, and with these sizes (src/game/game.h has the same numbers):

  pitch    data/pitch.png, 22 pages: 48 columns of 168 bytes, then 128 bytes that are not used
  tunnel   data/tunnel.png, 49152 bytes
  trophy   the mask of art/trophy.png, 49152 bytes
  figures  the masks of the men, 16x32 with 4 bits for a pixel: 114 frames with 4 empty lines
           at the top, then 18 upper halves at the top of their picture
  crowd    the masks of art/crowd, stand by stand, 3 frames each, 32x24. A page has ten of them
  colours  2 bytes each: a match, the trophy, the menus, 256 each. Then cloth, 8 times 3,
           and skins, 3 times 4, and the grass in eight colours, 8 times 8

A mask is the painted picture XOR the plain one. The plain one has all bits set where the
original has a pixel.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'art'))
from common import CLEAR, CLOTH, ROOT, SKINS, bits, load, plain_screen  # noqa: E402
from PIL import Image  # noqa: E402
from play import COLOURS  # noqa: E402


def nine(c):
    """0oRGB as the two bytes of a Next palette."""
    return bytes(((c >> 6 & 7) << 5 | (c >> 3 & 7) << 2 | (c & 7) >> 1, c & 1))


def raw(path):
    im = Image.open(path)
    return im.size, im.tobytes()


def png_colours(path):
    p = Image.open(path).getpalette()
    p += [0] * (768 - len(p))
    return b''.join(nine(((p[3 * n] * 7 + 127) // 255) << 6 | ((p[3 * n + 1] * 7 + 127) // 255) << 3 | (p[3 * n + 2] * 7 + 127) // 255)
                    for n in range(256))


def menu_colours():
    """0 to 7: the ground. 64 on: eight lines of a letter for each colour. 128 on: paper."""
    c = [0] * 256
    c[0:8] = [0o000, 0o010, 0o020, 0o000, 0o000, 0o000, 0o000, 0o000]
    top = [0o111, 0o247, 0o744, 0o747, 0o474, 0o577, 0o776, 0o777]
    low = [0o000, 0o025, 0o500, 0o505, 0o040, 0o045, 0o640, 0o445]
    for k in range(8):
        for y in range(8):
            v = 0
            for s in (6, 3, 0):
                a, b = top[k] >> s & 7, low[k] >> s & 7
                v |= (a * (7 - y) + b * y + 3) // 7 << s
            c[64 + 8 * k + y] = v
    c[128:136] = [0o000, 0o013, 0o400, 0o404, 0o141, 0o045, 0o640, 0o666]
    c[136:144] = [0o111, 0o012, 0o300, 0o303, 0o130, 0o023, 0o430, 0o444]
    c[227] = 0o707
    return b''.join(nine(v) for v in c)


def grounds():
    """The pitch in the colours that the menu offers. The order of a row is that of GRASS in play.py."""
    dark = [0o000, 0o001, 0o100, 0o101, 0o020, 0o011, 0o210, 0o222]
    low = [0o000, 0o012, 0o200, 0o302, 0o130, 0o022, 0o420, 0o333]
    band = [0o011, 0o013, 0o300, 0o403, 0o141, 0o033, 0o530, 0o444]
    light = [0o111, 0o024, 0o400, 0o514, 0o151, 0o044, 0o640, 0o555]
    high = [0o222, 0o135, 0o510, 0o625, 0o161, 0o155, 0o750, 0o666]
    out = []
    for k in range(8):
        out += COLOURS[8:16] if k == 4 else [dark[k], low[k], low[k], band[k], band[k], light[k], high[k], dark[k]]
    return b''.join(nine(c) for c in out)


def nibbles(rows, plain):
    out = bytearray()
    for r, p in zip(rows, plain):
        v = [a ^ (15 if b else 0) for a, b in zip(r, p)]
        out += bytes(v[i] << 4 | v[i + 1] for i in range(0, len(v), 2))
    return bytes(out)


def main():
    out = bytearray()
    (w, h), p = raw(os.path.join(ROOT, 'data', 'pitch.png'))
    assert (w, h) == (1024, 168)
    for first in range(0, 1056, 48):
        page = bytearray()
        for x in range(first, first + 48):
            page += bytes(p[y * w + x] for y in range(h)) if x < w else bytes(h)
        out += page + bytes(8192 - len(page))
    size, p = raw(os.path.join(ROOT, 'data', 'tunnel.png'))
    assert size == (256, 192)
    out += p
    art, plain = load('trophy'), plain_screen()
    for r, b in zip(art, plain):
        out += bytes(v ^ (255 if q else 0) for v, q in zip(r, b))
    empty, none = [[CLEAR] * 16], [[0] * 16]
    for n in range(114):
        out += nibbles(empty * 4 + load('figures/%03d' % n), none * 4 + bits(0xC460 + 56 * n, 2, 28))
    for n in range(18):
        out += nibbles(load('figures/upper-%02d' % n) + empty * 14, bits(0xDDC0 + 36 * n, 2, 18) + none * 14)
    for stand in range(4):
        for f in range(3):
            for r, b in zip(load('crowd/%d-%d' % (stand, f)), bits(0xE048 + 96 * f, 4, 24)):
                out += bytes(v ^ (255 if q else 0) for v, q in zip(r, b))
            if (stand, f) == (3, 0):
                out += bytes(512)
    out += b''.join(nine(c) for c in COLOURS) + png_colours(os.path.join(ROOT, 'art', 'trophy.png')) + menu_colours()
    out += b''.join(nine(c) for k in CLOTH for c in k) + b''.join(nine(c) for k in SKINS for c in k) + grounds()
    with open(os.path.join(ROOT, 'data', 'game.bin'), 'wb') as f:
        f.write(out)
    print('data/game.bin: %d bytes' % len(out))


if __name__ == '__main__':
    main()
