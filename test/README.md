# Tests

`Match Day.tzx` must be in `original/`, and `art/` must have the pictures, from `tools/art/`. A test stops and names a variable that is missing.

| Variable | |
|---|---|
| `MD_ROM` | the 16K ROM of the 48K Spectrum, as a file |
| `MD_HARNESS` | the folder of pinesy-harness |
| `MD_BUILD` | `release` or `debug`: the NEX for the tests on the Next. `release` is the default |

- `rules/rules.py [SEED ...]` compiles `src/rules` and `rules/lockstep.c` for this computer. `z80.h` is a small 48K Spectrum that runs the original's code. Both play the same half with the same keys, ticks and random numbers, and must have the same state after every pass. Run it after each change in `src/rules/`.
- `menu/menus.py [NAME ...]` gives the same keys to `src/menu` and to the original's menus, and compares the screens byte for byte. `menu/fake/` has the part of the Next that the menus need. The pages of the controls and of the cup have a layout of their own and are not in it.
- `next/next.py [NAME ...]` runs the NEX in the emulator. Its log has the state after each pass, and the rules on this computer replay it. It also says how many frames each picture stayed.
- `next/work.lua` is a probe that measures the work in each frame, in video lines: `MD_PROBE=work.lua next/look.sh NAME SECONDS`. `next/probe.lua` has the other variables, for keys, pictures and 60 Hz.
- `sound/tune.py` records a run and compares the tones of the tune with the notes in the player's file. It needs numpy.
- `boot/boot.py` starts the NEX beside the tape and compares Layer 2 with the loading screen. `boot/boot.py download` starts it without, at real speed. The program must download the tape. That needs the internet.
