#!/usr/bin/env python3
"""The tune on the Next beside the notes in the player's file.

usage: tune.py

Records a run in the pinesy harness, without a sound card. Every note must start in time, and
its pattern of 24 bits must come again after the time that the original's table gives.
"""
import os
import subprocess
import sys
import wave

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from common import OUT, ROOT, memory, need  # noqa: E402

TUNE, NOTES, COUNT = 0xB1E3, 0xB47B, 262
REST = 38
TICK = 1092 * 64 / 3.5e6        # seconds
COMPARED = 90                   # notes


def main():
    need('MD_HARNESS', 'the folder of pinesy-harness')
    mem = open(memory(), 'rb').read()
    sound = os.path.join(OUT, 'tune.wav')
    sys.path.insert(0, os.path.join(ROOT, 'test', 'next'))
    env = dict(os.environ, MD_WAV=sound, MD_KEYS='10 16 7 0;660 666 6 0;780 786 6 0', MD_LOG=os.path.join(OUT, 'tune.log'))
    subprocess.run([os.path.join(ROOT, 'test', 'next', 'look.sh'), 'tune', '50'], env=env, stdout=subprocess.DEVNULL)
    with wave.open(sound) as w:
        rate = w.getframerate()
        d = np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, w.getnchannels())[:, 0].astype(float)
    notes = [((v & 31) + 7, (v >> 4 & 14) + 2) for v in mem[TUNE:TUNE + COUNT]]
    part = rate * TICK / 8      # an eighth of a tick
    loud = np.array([np.ptp(d[int(i * part):int((i + 1) * part)]) > 5000 for i in range(int(len(d) / part) - 1)])
    want = np.concatenate([np.full(8 * k, n != REST) for n, k in notes[:COMPARED]])
    first = max(range(len(loud) - len(want)), key=lambda o: (loud[o:o + len(want)] == want).mean())
    rhythm = (loud[first:first + len(want)] == want).mean()
    wrong, checked, at = [], 0, first
    for i, (n, k) in enumerate(notes[:COMPARED]):
        if n != REST:
            step = (mem[NOTES + 3 * n] << 8 | mem[NOTES + 3 * n + 1]) + 142
            period = 24 * step / 3.5e6 * rate
            best = (0, 0)
            # one frame has one of the two patterns: look at pieces that are shorter
            for start in np.arange(at + 8, at + 8 * k - 10, 2):
                a = int(start * part)
                x = d[a:a + int(8 * part)]
                for lag in np.arange(period * .9, period * 1.1, .5):
                    whole = int(lag)
                    y = d[a + whole:a + whole + len(x)] * (1 - lag + whole) + d[a + whole + 1:a + whole + 1 + len(x)] * (lag - whole)
                    m = int(len(x) - lag)
                    if m < period * .8:
                        continue
                    p, q = x[:m] - x[:m].mean(), y[:m] - y[:m].mean()
                    c = np.dot(p, q) / (np.sqrt(np.dot(p, p) * np.dot(q, q)) + 1)
                    if c > best[0]:
                        best = (c, lag)
            if best[0] > .8:
                checked += 1
                if abs(best[1] / period - 1) > .02:
                    wrong.append('note %d (%d): %.1f%%' % (i, n, 100 * (best[1] / period - 1)))
        at += 8 * k
    ok = rhythm > .95 and checked > 20 and len(wrong) <= checked // 20
    print('the tune: %s. Rhythm %.1f%%, %d periods measured, wrong: %s' % ('equal' if ok else 'DIFFERENT', 100 * rhythm, checked, ', '.join(wrong) or 'none'))
    sys.exit(not ok)


if __name__ == '__main__':
    main()
