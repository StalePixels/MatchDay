#!/usr/bin/env python3
"""Decodes every item of map.json, and names the bytes of the tape that are in none.

Writes a sheet of the pictures of each group, and the texts, to build/map/. Stops at an item
outside the file, at two items for one byte, and at a pointer to something that is no item.
"""
import json
import os
import sys

from PIL import Image

from orig import MEM, OUT, SRC, use

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    tape = use()
    items = json.load(open(os.path.join(HERE, 'map.json')))
    owner, starts, bad = {}, {}, 0
    for i in items:
        for p in i['pieces']:
            if p['offset'] < 0 or p['offset'] + p['length'] > len(tape):
                sys.exit(i['id'] + ' is outside the file')
            for k in range(p['offset'], p['offset'] + p['length']):
                if k in owner:
                    sys.exit('%s and %s both have byte %d' % (owner[k], i['id'], k))
                owner[k] = i['id']
        if 'address' in i:
            a = int(i['address'], 16)
            starts[a] = i['id']
            data = b''.join(bytes(v ^ int(p['xor'], 16) for v in tape[p['offset']:p['offset'] + p['length']]) for p in i['pieces'])
            if data != bytes(MEM[a:a + i['length']]):
                sys.exit(i['id'] + ': the pieces are not the bytes at its address')
            i['data'] = data
    for i in items:
        if i['kind'] != 'pointers':
            continue
        for k in range(0, i['length'], 2):
            to = i['data'][k] | i['data'][k + 1] << 8
            if to < 0x4000 or i['id'] == 'text/words' and k >= 62:
                continue
            if SRC[to] not in owner:
                print('%s: %04x leads to no item' % (i['id'], to))
                bad += 1
    groups, texts = {}, []
    for i in items:
        if i['kind'] == 'bitmap':
            groups.setdefault(i['id'].split('/')[0], []).append(i)
        if i['kind'] == 'text':
            texts.append(i['id'] + ': ' + ''.join(chr(v & 127) + ('|' if v & 128 else '') if 32 <= v & 127 < 127 else '.' for v in i['data']))
    for g, group in groups.items():
        w, h = max(8 * i['width_bytes'] for i in group) + 2, min(200, max(i['height'] for i in group)) + 2
        sheet = Image.new('L', (w * 16, h * ((len(group) + 15) // 16)), 60)
        for n, i in enumerate(group):
            wb = i['width_bytes']
            for y in range(min(200, i['height'])):
                for x in range(8 * wb):
                    if i['data'][y * wb + (x >> 3)] >> (7 - (x & 7)) & 1:
                        sheet.putpixel((n % 16 * w + x, n // 16 * h + y), 255)
        sheet.resize((sheet.width * 3, sheet.height * 3), 0).save(os.path.join(OUT, 'check-%s.png' % g))
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    where = {v: a for a, v in enumerate(SRC) if v >= 0}
    gaps, run = [], None
    for k in range(len(tape) + 1):
        if k < len(tape) and k not in owner:
            run = k if run is None else run
        elif run is not None:
            gaps.append((run, k - run))
            run = None
    print('%d items, %d of %d bytes. In none:' % (len(items), len(owner), len(tape)))
    for at, n in gaps:
        if n >= 4:
            print('  %6d %5d  %s  %s' % (at, n, '%04x' % where[at] if at in where else '    ', bytes(v ^ 0x78 for v in tape[at:at + 10]).hex()))
    print('  and %d ranges of 1 to 3 bytes' % sum(n < 4 for _, n in gaps))
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
