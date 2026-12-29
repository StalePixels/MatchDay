#!/usr/bin/env python3
"""src/rules beside the original's code, after every pass of a match.

usage: rules.py [SEED ...]

Each seed plays eight half matches: for both players, one computer on each side, and two
computers, with keys that go after the ball and with keys at random. MD_ROM is the ROM.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from common import ROOT, compile, listed, memory, rom  # noqa: E402

PASSES = 14000


def main():
    here = os.path.join(ROOT, 'test', 'rules')
    program = compile('lockstep', [os.path.join(here, 'lockstep.c')] + listed('src/rules/rules.lst'), '-I' + here)
    r, m = rom(), memory()
    plays = [(s, c, chase) for s in ([int(a) for a in sys.argv[1:]] or [1, 2, 3]) for c in range(4) for chase in (0, 1)]

    def play(p):
        seed, computer, chase = p
        args = [seed, PASSES, computer, seed % 3, 150 + 90 * (seed % 5), seed & 1] + ['chase'] * chase
        out = subprocess.run([program, r, m] + [str(a) for a in args], stdout=subprocess.PIPE, universal_newlines=True).stdout
        return 'seed %d computer %d %s: %s' % (seed, computer, 'chase ' if chase else 'random', out.strip())

    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(play, plays))
    print('\n'.join(results))
    sys.exit(any(': equal' not in s for s in results))


if __name__ == '__main__':
    main()
