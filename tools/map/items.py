#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original that has a known place.

Code comes from follow.py, which follows it from its entry points. The other items are below.
"""
import json
import os

from follow import ENTRIES, trace
from orig import MEM, PIECES, SRC, use

ITEMS = []


def add(id, kind, address, length, **more):
    ITEMS.append(dict({'id': id, 'kind': kind, 'address': '0x%04X' % address, 'length': length}, **more))


def rows(id, kind, address, count, size, **more):
    for n in range(count):
        add('%s%d' % (id, n), kind, address + n * size, size, **more)


def data():
    rows('icons/key', 'bitmap', 0x5B00, 8, 8 * 2, width_bytes=1, height=16, used_by='code 01 of the texts')
    rows('names/', 'text', 0x5B90, 8, 14, used_by='the menus. Its place is the one of PLACES in the names menu plus 0x11')
    add('font/letters', 'font', 0x5CCF, 0x5E93 - 0x5CCF, used_by='0x5EED')
    add('text/codes', 'table', 0x5E93, 9 + 9 * 4, used_by='0x5F6E')
    add('text/words', 'pointers', 0x5FDE, 64, used_by='code 05 of the texts')
    add('text/word-texts', 'text', 0x601E, 0x60FE - 0x601E, used_by='the words')
    rows('controls/number', 'bitmap', 0x65DC, 4, 8, width_bytes=1, height=8, used_by='0x7113')
    rows('controls/enter', 'bitmap', 0x65FC, 2, 8, width_bytes=1, height=8, used_by='0x6F6F')
    rows('controls/arrow', 'bitmap', 0x660C, 4, 8, width_bytes=1, height=8, used_by='0x68AC')
    rows('controls/picture', 'bitmap', 0x662C, 7, 32, width_bytes=2, height=16, used_by='0x70DA')
    add('controls/names', 'table', 0x670D, 14, used_by='0x692E')
    add('controls/ports', 'table', 0x671B, 28, used_by='0x8AA3, and the pause at 0x8AB5')
    add('controls/keyboard', 'table', 0x6E34, 40, used_by='0x6EA6')
    rows('controls/stick', 'text', 0x7021, 8, 18, used_by='0x7013')
    add('controls/places', 'table', 0x70BF, 27, used_by='0x6790')
    add('text/players', 'text', 0x718C, 20, used_by='0x67B6')
    add('text/ways', 'text', 0x71A0, 25, used_by='0x68DB')
    add('menu/main-places', 'table', 0x71E8, 11, used_by='0x72DA')
    add('menu/main', 'pointers', 0x71DE, 10, used_by='0x7329')
    add('menu/details-places', 'table', 0x75B9, 9, used_by='0x7499')
    rows('digits/small', 'bitmap', 0x7688, 10, 8, width_bytes=1, height=7, used_by='0x7F06')
    add('cup/rows', 'table', 0x76E4, 0x7777 - 0x76E4, used_by='0x8047')
    add('cup/lists', 'table', 0x7777, 0x77A9 - 0x7777, used_by='0x7FD3')
    add('cup/places', 'table', 0x77E3, 14, used_by='0x7F9D')
    add('menu/kick-places', 'table', 0x77F3, 9, used_by='0x7BE7')
    add('text/kick', 'text', 0x7813, 0x788A - 0x7813, used_by='0x7C95, 0x7B5F and the other halves')
    add('rules/keys', 'table', 0x846A, 8, used_by='0x8457')
    add('rules/steps', 'pointers', 0x88A6, 32, used_by='0x8881')
    add('rules/readers', 'pointers', 0x895F, 22, used_by='0x8952')
    add('kits/all', 'table', 0x96EE, 48, used_by='0x96D6')
    add('tunnel/blocks', 'table', 0x97C4, 65, used_by='0x972D')
    add('tunnel/cells', 'table', 0x9805, 18, used_by='0x9752')
    add('tunnel/edges', 'table', 0x9817, 32, used_by='0x976C')
    add('tunnel/men', 'table', 0x9842, 9 + 24, used_by='0x9509')
    add('crowd/order', 'table', 0x9A02, 25, used_by='0x9863')
    add('crowd/copies', 'pointers', 0x9A1C, 8, used_by='0x9899')
    add('ball/kicks', 'table', 0xA0D8, 48, used_by='0x9E03, 0x9EF6')
    rows('ball/copy', 'bitmap', 0xA108, 4, 28, width_bytes=2, height=14, used_by='0x9FCF')
    add('rules/turned', 'table', 0xA22F, 16, used_by='0xA1D0')
    rows('plans/first', 'table', 0xA244, 16, 7, used_by='0xA1D0')
    rows('plans/second', 'table', 0xA2B4, 16, 7, used_by='0xA1D0')
    rows('plans/kick-first', 'table', 0xA324, 8, 7, used_by='0xA208')
    rows('plans/kick-second', 'table', 0xA35C, 8, 7, used_by='0xA208')
    rows('keeper/dive', 'table', 0xA519, 3, 54, used_by='0xA4AE')
    rows('keeper/box', 'table', 0xA656, 21, 4, used_by='0xA643')
    add('clock/lengths', 'table', 0xA890, 6, used_by='0xA87E')
    rows('clock/digit', 'bitmap', 0xA8A1, 10, 8, width_bytes=1, height=8, used_by='0xA873')
    add('rules/kinds', 'pointers', 0xAAF6, 10, used_by='0xAAE1')
    add('rules/speeds', 'table', 0xAB00, 0xAC0E - 0xAB00, used_by='0xAAB0')
    add('rules/ways', 'table', 0xAC0E, 48, used_by='0xAAB0')
    add('think/ways', 'table', 0xAFC8, 32, used_by='0xAF37')
    add('think/zones', 'table', 0xAFE8, 12, used_by='0xAF09')
    add('think/keys', 'table', 0xAFF4, 18, used_by='0xAF29, 0xAF54')
    add('think/kicks', 'table', 0xB132, 16, used_by='0xB0E3')
    add('sound/tune-pattern', 'table', 0xB1DD, 6, used_by='0xB142')
    add('sound/tune', 'table', 0xB1E3, 0x0106, used_by='0xB142')
    add('sound/whistle-pattern', 'table', 0xB2E9, 3, used_by='0xB17C, 0xB18C')
    add('sound/start', 'table', 0xB2EC, 12, used_by='0xB17C')
    add('sound/kick', 'table', 0xB2F8, 1, used_by='0xB167')
    add('sound/kick-pattern', 'table', 0xB2F9, 3, used_by='0xB167')
    add('sound/notes', 'table', 0xB47B, 0xB4F0 - 0xB47B, used_by='0xB310')
    add('title/trophy', 'packed', 0xB54A, 0, used_by='0xB4FC')
    for n in range(114):
        add('figures/%03d' % n, 'bitmap', 0xC460 + 56 * n, 56, width_bytes=2, height=28, used_by='0x8DAA')
    for n in range(18):
        add('figures/upper-%02d' % n, 'bitmap', 0xDDC0 + 36 * n, 36, width_bytes=2, height=18, used_by='0x8DC2')
    for c in range(4):
        for n in range(3):
            add('crowd/%d-%d' % (c, n), 'bitmap', 0xE048 + 288 * c + 96 * n, 96, width_bytes=4, height=24, used_by='0x98DE')
    for n in range(10):
        add('clock/dial%d' % n, 'bitmap', 0xE4C8 + 32 * n, 32, width_bytes=2, height=16, used_by='0xA7DF')
    add('pitch/upright', 'table', 0xEC07, 20, used_by='0xEC1B')
    add('pitch/left', 'table', 0xECBA, 24 * 4, used_by='0xED7A')
    add('pitch/right', 'table', 0xED1A, 24 * 4, used_by='0xEDA9')
    add('pitch/circle', 'table', 0xEDFB, 64 * 4, used_by='0xEEFB')
    add('pitch/arcs', 'table', 0xEFBA, 16, used_by='0xEFCA to 0xEFD7')
    add('pitch/goals', 'table', 0xF0D7, 54, used_by='0xF10D, 0xF114')
    add('pitch/shapes', 'bitmap', 0xF282, 0xFEE8 - 0xF282, width_bytes=3, height=(0xFEE8 - 0xF282) // 3, used_by='0xF049, 0xF198')


# Variables, and what the code writes over itself
STATE = [(0x5C00, 0x5CCF), (0x64F9, 0x6501), (0x80E6, 0x80F0), (0x5B40, 0x5B90), (0x6572, 0x658C), (0x65C9, 0x65D0), (0x670C, 0x670D), (0x6737, 0x674B), (0x7166, 0x718C), (0x71DA, 0x71DE),
         (0x71F3, 0x71F6), (0x77A9, 0x77E3), (0x780F, 0x7813), (0x788A, 0x788E), (0x80F2, 0x8108), (0x8975, 0x89D2), (0x8B30, 0x8B45), (0x93A2, 0x9500),
         (0x96ED, 0x96EE), (0x9837, 0x9842), (0x9A00, 0x9A02), (0x9A24, 0x9A44), (0xA0B2, 0xA0D8), (0xA23F, 0xA244), (0xA447, 0xA44C), (0xA6AA, 0xA6AD),
         (0xA896, 0xA8A1), (0xAC3E, 0xAC44), (0xB12C, 0xB132), (0xB1D8, 0xB1DD), (0xB473, 0xB47B), (0xE60B, 0xE610), (0xE6CE, 0xE6D2), (0xEF42, 0xEF43)]
TABLES = [('menu/values-%d', 'table', ((0x75DF, 7), (0x7626, 7), (0x7607, 17), (0x75F4, 5))), ('controls/table-%d', 'table', ((0x6A96, 0x2B), (0x6C13, 17), (0x6E28, 12))),
          ('menu/table-%d', 'table', ((0x74F1, 8), (0x7B57, 8), (0x75AC, 13))), ('cup/boxes', 'table', ((0x77FC, 19),)), ('view/heights', 'pointers', ((0x8EE1, 14),)),
          ('tunnel/ball', 'bitmap', ((0x971E, 15),)), ('sound/fine', 'table', ((0xB46B, 8),)), ('view/shifts', 'table', ((0x99F8, 8), (0xEF43, 24))),
          ('sound/wait-%d', 'code', ((0xB3C5, 33), (0xB3E8, 33), (0xB40C, 33), (0xB430, 33)))]


def title_length():
    """The packed picture goes on until its count is used."""
    at, n = 0xB54A + 4, (MEM[0xB54C] | MEM[0xB54D] << 8) - 1
    for _ in range(n):
        v = MEM[at]
        at += 1
        if v & 0xC0 == 0:
            at += (v & 63) + 1
        elif v & 0xC0 == 0x40:
            at += 1
    return at - 0xB54A


def main():
    use()
    data()
    code = trace(ENTRIES)[0]
    for pc, (n, text) in sorted(code.items()):
        if text == 'call $5c81':                # its text follows
            a = pc + n
            end = a
            while MEM[end] < 128:
                end += 1
            add('text/at-%04x' % a, 'text', a, end + 1 - a, used_by='0x%04X' % pc)
    for name, kind, places in TABLES:
        for n, (a, k) in enumerate(places):
            more = {'width_bytes': 3, 'height': k // 3} if kind == 'bitmap' else {}
            add(name % n if '%' in name else name + ('-%d' % n if len(places) > 1 else ''), kind, a, k, **more)
    taken = set()
    for i in ITEMS:
        a = int(i['address'], 16)
        taken.update(range(a, a + i['length']))
    for a, b in STATE:
        k = a
        while k < b:
            while k < b and k in taken:
                k += 1
            start = k
            while k < b and k not in taken:
                k += 1
            if k > start:
                add('state/%04x' % start, 'state', start, k - start)
    used = [0] * 65536
    for i in ITEMS:
        a = int(i['address'], 16)
        if i['kind'] == 'packed':
            i['length'] = title_length()
        for k in range(a, a + i['length']):
            used[k] = 1
    code = {k: 1 for pc, (n, _) in code.items() for k in range(pc, pc + n)}
    run = None
    for a in range(0x5B00, 0x10001):
        on = a < 0x10000 and a in code and not used[a] and SRC[a] >= 0
        if on and run is None:
            run = a
        elif not on and run is not None:
            add('code/%04x' % run, 'code', run, a - run)
            run = None
    out = []
    for i in sorted(ITEMS, key=lambda i: (i['kind'] == 'code', int(i['address'], 16))):
        a, pieces = int(i['address'], 16), []
        for k in range(a, a + i['length']):
            if pieces and pieces[-1]['offset'] + pieces[-1]['length'] == SRC[k]:
                pieces[-1]['length'] += 1
            else:
                pieces.append({'file': 1, 'offset': SRC[k], 'length': 1, 'xor': '0x78'})
        i['pieces'] = pieces
        out.append(i)
    tape = [('tape/info', 10, 160), ('tape/header', 175, 19), ('tape/basic', 199, 1441), ('tape/loading', 1934, 6912)]
    head = [{'id': n, 'kind': 'tape', 'length': k, 'pieces': [{'file': 1, 'offset': o, 'length': k}]} for n, o, k in tape if k]
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in head + out) + '\n]\n')
    print(len(head + out), 'items')


if __name__ == '__main__':
    main()
