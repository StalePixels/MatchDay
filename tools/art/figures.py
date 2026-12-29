#!/usr/bin/env python3
"""Paints the men: art/figures/NNN.png, 16x28, and art/figures/upper-NN.png, 16x18.

It reads the original's pixels, finds the parts of each man, and gives each part its colours.
A set pixel of the original stays a pixel of the man, and so does what is inside his outline.
"""
from common import *

FIGURES, UPPERS = 114, 18
AT, UPPER_AT = 0xC460, 0xDDC0


def inside(b):
    """What the outline closes in."""
    h, w = len(b), len(b[0])
    out, todo = set(), [(x, y) for y in range(-1, h + 1) for x in (-1, w)] + [(x, y) for x in range(w) for y in (-1, h)]
    while todo:
        x, y = todo.pop()
        if (x, y) in out or not (-1 <= x <= w and -1 <= y <= h) or (0 <= x < w and 0 <= y < h and b[y][x]):
            continue
        out.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return {(x, y) for y in range(h) for x in range(w) if not b[y][x] and (x, y) not in out}


def filled(b, x, y):
    """Part of a full block of 2x2, so cloth and not a line."""
    h, w = len(b), len(b[0])
    for dx in (-1, 0):
        for dy in (-1, 0):
            if all(0 <= x + dx + i < w and 0 <= y + dy + j < h and b[y + dy + j][x + dx + i] for i in (0, 1) for j in (0, 1)):
                return True
    return False


RAMPS = {'shirt': (SHIRT_LOW, SHIRT, SHIRT_HIGH), 'shorts': (SHORT_LOW, SHORT, SHORT), 'socks': (SOCK_LOW, SOCK, SOCK),
         'hair': (HAIR_LOW, HAIR_LOW, HAIR), 'skin': (SKIN_LOW, SKIN, SKIN), 'boots': (BOOT, BOOT, BOOT_HIGH), 'glove': (SHORT_LOW, WHITE, WHITE)}


def paint(b, part, face=(), eyes=()):
    """part(x, y, solid) names the part of a pixel. face: pixels that are his too, although
    the outline is open there."""
    h, w = len(b), len(b[0])
    hole = inside(b) | {(x, y) for x, y in face if 0 <= x < w and 0 <= y < h and not b[y][x]}
    # a line across him, such as the belt
    hole |= {(x, y) for y in range(1, h - 1) for x in range(w) if not b[y][x] and b[y - 1][x] and b[y + 1][x]}
    out = [[CLEAR] * w for _ in range(h)]

    def there(x, y):
        return 0 <= x < w and 0 <= y < h and (b[y][x] or (x, y) in hole)

    for y in range(h):
        for x in range(w):
            if b[y][x]:
                ramp = RAMPS[part(x, y, True)]
                lit = not there(x - 1, y) or not there(x, y - 1)
                dark = not there(x + 1, y) or not there(x, y + 1)
                out[y][x] = ramp[0] if dark and not lit else ramp[2] if lit and not dark else ramp[1]
            elif (x, y) in hole:
                name = part(x, y, False)
                if (x, y) in eyes:
                    out[y][x] = HAIR_LOW
                    continue
                # a line inside cloth is a fold; inside an outline of skin it is the skin
                out[y][x] = SKIN if name == 'skin' else RAMPS[name][0]
    return out


def upright(b, up=0, low=False):
    """The parts of a man who stands, walks or runs, from the lines of the picture."""
    h = len(b)
    hole = inside(b)

    def ends(x, y):
        """The end of a leg: nothing of it is below."""
        return not any(0 <= x + i < 16 and y + j < h and b[y + j][x + i] for i in (-1, 0, 1) for j in (2, 3))

    def part(x, y, solid):
        y0 = y - up
        if y0 <= 4:
            if solid:
                return 'hair' if filled(b, x, y) or y0 <= 1 else 'skin'
            return 'skin'
        if y0 <= 11:
            if y0 >= 8:
                # an arm that a gap cuts from the body
                run = x
                while run >= 0 and b[y][run]:
                    run -= 1
                left = any(b[y][:max(run, 0)])
                run2 = x
                while run2 < 16 and b[y][run2]:
                    run2 += 1
                right = any(b[y][run2:])
                if solid and run2 - run - 1 <= 2 and left != right and (y0 >= 9 or run2 - run - 1 == 1):
                    return 'skin'
            return 'shirt'
        if y0 <= 15:
            return 'shorts'
        if y0 <= 17 and solid and filled(b, x, y):
            return 'shorts'
        if y0 >= 21 and solid and ends(x, y):
            return 'boots'
        if y0 >= 19 and solid and filled(b, x, y):
            return 'boots' if y0 >= 25 else 'socks'
        if y0 >= 25:
            return 'boots'
        return 'skin'

    return part


def along(head, feet):
    """The parts of a keeper in the air: along the line from his head to his feet."""
    dx, dy = feet[0] - head[0], feet[1] - head[1]
    size = (dx * dx + dy * dy) ** .5

    def part(x, y, solid):
        px, py = x - head[0], y - head[1]
        t = (px * dx + py * dy) / size / size
        if (px * px + py * py) ** .5 < 3.6:
            if not solid:
                return 'skin'
            return 'hair' if t < .02 else 'skin'
        if t < .06:
            return 'glove' if t < -.12 or abs(px * dy - py * dx) / size > 5.5 else 'shirt'
        return 'shirt' if t < .44 else 'shorts' if t < .58 else 'skin' if t < .68 else 'socks' if t < .88 else 'boots'

    return part


def disc(at):
    return [(at[0] + x, at[1] + y) for x in range(-2, 3) for y in range(-2, 3) if x * x + y * y < 6]


# The two halves of a dive, and where the head and the feet are in the 32x28 of both.
DIVES = [((0x4A, 0x4B), (21, 4), (24, 27)), ((0x4C, 0x4D), (8, 8), (27, 26)), ((0x4E, 0x4F), (7, 12), (30, 23)), ((0x50, 0x51), (6, 23), (31, 18)),
         ((0x52, 0x53), (6, 20), (25, 3)), ((0x58, 0x59), (12, 4), (6, 27)), ((0x5A, 0x5B), (21, 4), (10, 27)), ((0x5C, 0x5D), (26, 7), (4, 26))]


def split(rows):
    return [r[:16] for r in rows], [r[16:] for r in rows]


def main():
    colours = man_colours(7, 6, 0)
    done = {}
    for (a, c), head, feet in DIVES:
        for turn in (False, True):
            left, right = (c + 0x16, a + 0x16) if turn else (a, c)
            if turn:                    # the other team has its halves in the other order in the table
                left, right = a + 0x16, c + 0x16
                b = [p + q for p, q in zip(bits(AT + 56 * left, 2, 28), bits(AT + 56 * right, 2, 28))]
                h2, f2 = (31 - head[0], head[1]), (31 - feet[0], feet[1])
            else:
                b = [p + q for p, q in zip(bits(AT + 56 * left, 2, 28), bits(AT + 56 * right, 2, 28))]
                h2, f2 = head, feet
            done[left], done[right] = split(paint(b, along(h2, f2), disc(h2)))
    for a in (0x54, 0x6A):              # on his knees
        b = [p + q for p, q in zip(bits(AT + 56 * a, 2, 28), bits(AT + 56 * a + 56, 2, 28))]
        wide = [[0] * 16 + r + [0] * 16 for r in b]
        out = paint(b, lambda x, y, solid, f=upright_any(b, 5): f(x, y, solid))
        done[a], done[a + 1] = split(out)
    for n in range(FIGURES):
        if n in done:
            continue
        b = bits(AT + 56 * n, 2, 28)
        if n in (0x49, 0x5E):           # he waits, bent
            done[n] = paint(b, upright(b, 2))
        elif n in (0x56, 0x6C):
            done[n] = paint(b, along((7, 4), (7, 27)), disc((7, 4)))
        else:
            front = n < 72 and (n >> 3 == 2 or n == 66)
            done[n] = paint(b, upright(b), (), ((5, 2), (9, 2)) if front else ())
    for n, rows in done.items():
        save('figures/%03d' % n, rows, colours)
    for n in range(UPPERS):
        b = bits(UPPER_AT + 36 * n, 2, 18)

        def part(x, y, solid):
            if y >= 16:
                return 'shorts'
            if 4 <= y <= 8 and 4 <= x <= 12 and not (solid and (x < 5 or x > 11)):
                return 'hair' if solid and (y <= 5 or n in (4, 6, 14, 17)) else 'skin'
            return 'skin' if y <= 7 else 'shirt'

        face = [(x, y) for y in range(4, 9) for x in range(5, 12) if any(b[y][4:x]) and any(b[y][x:13])]
        save('figures/upper-%02d' % n, paint(b, part, face), colours)


def upright_any(b, up):
    f = upright([r[8:24] for r in b], up)
    return lambda x, y, solid: f(min(15, max(0, x - 8)), y, solid)


if __name__ == '__main__':
    main()
