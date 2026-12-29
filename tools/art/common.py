"""What the painters share: the original's pixels, the colours, and the PNGs in art/."""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM, use  # noqa: E402

use()
ART = os.path.join(ROOT, 'art')

# A man has 16 colours. A palette offset gives him his team, his skin and his kit.
OUTLINE, SKIN_LOW, SKIN, CLEAR, HAIR_LOW, HAIR = 0, 1, 2, 3, 4, 5
SHIRT_LOW, SHIRT, SHIRT_HIGH, SHORT_LOW, SHORT, SOCK_LOW, SOCK, BOOT, BOOT_HIGH, WHITE = 6, 7, 8, 9, 10, 11, 12, 13, 14, 15

# The eight colours of the Spectrum as cloth: dark, middle, light. RRRGGGBBB as three digits.
CLOTH = [(0o000, 0o111, 0o222), (0o003, 0o115, 0o237), (0o300, 0o611, 0o733), (0o304, 0o616, 0o737),
         (0o021, 0o142, 0o274), (0o034, 0o156, 0o277), (0o430, 0o760, 0o774), (0o445, 0o666, 0o777)]
SKINS = [(0o421, 0o653, 0o200, 0o411), (0o310, 0o431, 0o000, 0o110), (0o532, 0o764, 0o530, 0o752)]    # dark, light, hair dark, light


def rgb(c):
    return tuple((c >> s & 7) * 255 // 7 for s in (6, 3, 0))


def man_colours(shirt, low, skin):
    s, h = SKINS[skin][:2], SKINS[skin][2:]
    a, b = CLOTH[shirt], CLOTH[low]
    return [0o000, s[0], s[1], 0o707, h[0], h[1], a[0], a[1], a[2], b[0], b[1], b[0], b[2], 0o000, 0o222, 0o777]


def bits(at, width, height):
    """Rows of 0 and 1 from the original."""
    return [[MEM[at + y * width + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * width)] for y in range(height)]


def save(name, rows, colours):
    """An 8-bit PNG. colours: a list of 0oRGB."""
    path = os.path.join(ART, name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putdata([v for r in rows for v in r])
    pal = []
    for n in range(256):
        pal += rgb(colours[n]) if n < len(colours) else (0, 0, 0)
    im.putpalette(pal)
    im.save(path)


def load(name):
    im = Image.open(os.path.join(ART, name + '.png'))
    w, h = im.size
    data = list(im.getdata())
    return [data[y * w:(y + 1) * w] for y in range(h)]


def inside_of(b):
    """What the set pixels close in, as (x, y)."""
    h, w = len(b), len(b[0])
    out, todo = set(), [(x, 0) for x in range(w)] + [(x, h - 1) for x in range(w)] + [(0, y) for y in range(h)] + [(w - 1, y) for y in range(h)]
    while todo:
        x, y = todo.pop()
        if (x, y) in out or not (0 <= x < w and 0 <= y < h) or b[y][x]:
            continue
        out.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return {(x, y) for y in range(h) for x in range(w) if not b[y][x] and (x, y) not in out}


TITLE = 0xB54A                  # the packed picture of the trophy


def unpack():
    """The packed picture: 6144 bytes of pixels in the order of the screen, then colours."""
    at, out = TITLE + 4, []
    n = MEM[TITLE + 2] | MEM[TITLE + 3] << 8
    while n > 1:
        n -= 1
        v = MEM[at]
        at += 1
        count = (v & 63) + 1
        if v & 0x80:
            out += [255 if v & 0x40 else 0] * count
        elif v & 0x40:
            out += [MEM[at]] * count
            at += 1
        else:
            out += MEM[at:at + count]
            at += count
    return out


def screen_bit(s, x, y):
    return s[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1


def plain_screen():
    s = unpack()
    return [[screen_bit(s, x, y) for x in range(256)] for y in range(192)]


def tape_screen():
    """A function for the loading screen: (colour, is the pixel set, the other colour)."""
    from orig import TAPE
    with open(TAPE, 'rb') as f:
        f.seek(1934)
        s = f.read(6912)

    def ink(x, y):
        x, y = min(255, max(0, x)), min(191, max(0, y))
        a = s[6144 + (y >> 3) * 32 + (x >> 3)]
        bit = screen_bit(s, x, y)
        return (a & 7 if bit else a >> 3 & 7), bit, (a >> 3 & 7 if bit else a & 7)

    return ink
