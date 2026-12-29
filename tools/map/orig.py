"""The original tape: its bytes in the memory of the running game, and the place of each."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = os.path.join(ROOT, 'original', 'Match Day.tzx')
OUT = os.path.join(ROOT, 'build', 'map')
KEY = 0x78                      # every byte of the game is XORed with it

GAME, REST = (8984, 36000), (45122, 4985)       # the two long blocks, without their checksums
# (address, offset in the file, length). The start of the game moves the second piece down by 0x600.
PIECES = [
    (0x5B00, GAME[0] + 0x340, 0x62AE),
    (0xC3AE, GAME[0] + 0x65EE, 0xEA60 - 0xC3AE),
    (0xEA60, GAME[0], 0x226),
    (0xEC86, REST[0], REST[1]),
]
START = 0x71F6                  # after the load

MEM = bytearray(65536)          # memory as the running game has it
SRC = [-1] * 65536              # the place in the file of each byte of it


def use():
    os.makedirs(OUT, exist_ok=True)
    with open(TAPE, 'rb') as f:
        data = f.read()
    for at, place, n in PIECES:
        MEM[at:at + n] = bytes(v ^ KEY for v in data[place:place + n])
        SRC[at:at + n] = range(place, place + n)
    return data
