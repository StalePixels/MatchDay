# MatchDay

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/MatchDay.nex`. `make release` builds `build/release/MatchDay.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

`docs/map.md` describes the original. The rules here come from it, with the same numbers and the same faults. The game never runs the original's code.

| Files | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start-up, the loads, then the menus, which never return |
| `src/rules/` | bank 16, and `state.c` in main memory | the rules of a match: men, keepers, ball, kicks, the computer, the clock, and which note plays |
| `src/view/` | bank 17 | the pitch on Layer 2, the sprites, the teams that come out, the kits |
| `src/menu/` | bank 18 | texts, keys, all menus, the cup, and the panel of a match |
| `src/load/` | bank 19 | puts the original's pixels under the masks, once |
| `src/game/run.c` | main memory | one half: time, keys, rules and pictures in turn |
| `src/game/machine.c`, `sound.c` | main memory | the interrupt, the original's bytes, the samples |

`src/game/game.h` has the page plan and the layout of the game's own data. The game fits a Next with 1 MB. It loads everything at the start and nothing after that.

**The rules** change `match` and never the screen. The end of `rules.h` lists what they need from outside. `tables_load` copies the original's tables once. No table of the original is in the source.

**Time.** The original has no pace of its own: a pass takes as long as its work. `pass_time` in `run.c` works that time out from what the pass did, in units of 64 T-states of a 48K Spectrum, and each frame of the display takes its length off. The clock and the notes tick 50 times a second (`ticks_frame`), at 50 Hz and at 60 Hz.

**Pictures.** After a pass, `view_pass` gives each man and the ball a new place, and they slide there until the next one. Most men move in every second pass, so they slide for two. `view_frame` runs right after the interrupt: the sprites, the scroll, and the columns that come in. `view_make` prepares the next frame.

**Sprites.** A man is two sprites of 16x16 with 4 bits for a pixel. He has room for two pictures in pattern RAM, and a new one goes to the room that does not show. Palette offsets: 6 for each team, two for each of three skins. The second of a pair has shorts in the colour of the shirt, for the man that the player moves. 12 is the referee and 13 the ball.

**Layer 2** has the pitch, 256 of its 1024 columns. The hardware scrolls it, and `column_draw` puts the next column over the one that went out. The crowd changes its picture in blocks of 32 pixels.

**The panel** is on the tilemap, over Layer 2: the names and the score, the clock, and the texts of a pause.

**The menus** print to a Spectrum screen in page 30, as the original does: XOR, 6-pixel letters, codes in the texts, a colour for each cell. `screen_show` turns the cells that are new into Layer 2 pixels, with a colour for each line of a letter and a shadow. `text_say` takes a text of the original by its address, so no text is in the source.

**Sound.** The copper writes a sample to the DACs at every second line. The interrupt makes the samples of a frame from the original's patterns of 24 bits and its table of notes. `match_tick` says which note plays, because the rules wait for some sounds.

**The interrupt** can come while any bank is mapped. What it reads or writes is in main memory, never in a bank.

## The pictures

The tape has its bytes XORed, and the men become sprites, so `gfx/pictures.json` has only the two regions. The loading screen has its mask in `gfx/masks/`. For the others:

1. `tools/art/figures.py` and `scenes.py` paint the PNGs in `art/`, from the player's file. `pitch.py` and the tunnel in `scenes.py` draw what has nothing of the original, to `data/`.
2. `tools/pack_game.py` writes the masks, the drawings and the colours to `data/game.bin`. Its first lines have the layout.
3. The `Makefile` puts `data/game.bin` after the program in the NEX. `src/load/load.c` reads it and puts the original's pixels under the masks.

`pack_game.py` and `load.c` must agree on the plain form. After a change of `scenes.py`, run `tools/masks.py palette loading art/loading/screen.png` and `tools/masks.py make loading`.

`art/` and `original/` are not in git. The painters make every PNG again.

## Rules for a change

- After a change in `src/rules/`, run `test/rules/rules.py`. After one in `src/menu/`, `test/menu/menus.py`. After one in `src/game/` or `src/view/`, `test/next/next.py`. `test/README.md` has all of them.
- A function that opens MMU2 or MMU3 puts back what was there. MMU2 hides the tilemap.
- An index into an array of a 16K bank can make z80asm warn "integer range". The sites with `WORKAROUND(z88dk #3217)` say what to do.
- `far` and `near` are keywords for zsdcc.
- `tools/map/items.py` writes `tools/map/map.json`, and `tools/map/check.py` checks it against the tape.
