#!/usr/bin/env python3
"""src/menu beside the original: the same keys, and then the same screen, byte for byte.

usage: menus.py [NAME ...]

The two men of the kick-off menu are sprites on the Next, so their boxes do not count. A name
that is chosen blinks, so its page counts only when both show it. MD_ROM is the ROM.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from common import OUT, ROOT, compile, listed, memory, rom  # noqa: E402

ENTER, SYMBOL, CAPS, SPACE = (6, 0), (7, 1), (0, 0), (7, 0)
E, S, C, P = ENTER, SYMBOL, CAPS, SPACE
PAGES = {
    'main': [S, S, S, S, S, S],
    'details': [S, S, S, E, P, P, S, P, S, P, P, P, S, P],
    'names': [S, S, S, S, E, S, S, S],
    'one': [E, S, S, S, S],
    'two': [S, E, S, S],
    'swap': [E, S, S, S, E],
    'back': [E, C, S],
    'cup': [S, S, E, E],
}
BOXES = {k for k in range(6144) if not k & 0x1800 and (k >> 5 & 7) < 4 and (4 <= (k & 31) < 10 or 22 <= (k & 31) < 28)}
BETWEEN, FIRST = 60, 100        # frames
NOT_COMPARED = {('cup', 3)}     # the page of the cup blinks, and ours has no empty names


def main():
    here = os.path.join(ROOT, 'test', 'menu')
    ours = compile('menus', [os.path.join(here, 'host.c')] + [f for f in listed('src/menu/menu.lst') if 'panel' not in f and 'trophy' not in f],
                   '-I' + os.path.join(here, 'fake'), '-I' + os.path.join(ROOT, 'src', 'menu'))
    theirs = compile('original', [os.path.join(ROOT, 'test', 'rules', 'original.c')])
    r, m = rom(), memory()

    def page(name):
        keys = PAGES[name]
        text = ';'.join('%d %d %d %d' % ((FIRST + BETWEEN * i, FIRST + 6 + BETWEEN * i) + k) for i, k in enumerate(keys))
        shots = []
        for program in (theirs, ours):
            folder = os.path.join(OUT, os.path.basename(program) + '-' + name)
            os.makedirs(folder, exist_ok=True)
            subprocess.run([program, r, m, str(FIRST + BETWEEN * len(keys) + 50), '5', text, folder], check=True)
            shots.append(folder)
        bad = []
        for i in range(len(keys) + 1):
            if (name, i) in NOT_COMPARED:
                continue
            best = None
            for later in range(-20, 1, 5):              # a blink: any of these times will do
                a, b = (open(os.path.join(s, '%05d.scr' % (FIRST - 5 + BETWEEN * i + t)), 'rb').read() for s, t in zip(shots, (0, later)))
                n = sum(x != y and k not in BOXES for k, (x, y) in enumerate(zip(a[:6144], b[:6144])))
                best = n if best is None else min(best, n)
            if best:
                bad.append('%d bytes after %d keys' % (best, i))
        return '%s: %s' % (name, 'DIFFERENT, ' + ', '.join(bad) if bad else 'equal, %d screens' % (len(keys) + 1))

    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(page, sys.argv[1:] or PAGES))
    print('\n'.join(results))
    sys.exit(any(': equal' not in s for s in results))


if __name__ == '__main__':
    main()
