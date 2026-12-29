# Match Day Enhancer

A mod for the ZX Spectrum Next of the 1984 Spectrum game Match Day, by Jon Ritman and Chris Clarke for Ocean. It has a pitch in 256 colours that scrolls by single pixels, and 16 players and a ball as hardware sprites that move on every frame. The rules, the computer's players, the pace, the menus and the tune are those of the original. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/goal.png" width="256" height="192" alt="A keeper dives for the ball in front of his goal"> <img src="docs/screenshots/play.png" width="256" height="192" alt="Players around the ball in the middle of the pitch"> <img src="docs/screenshots/tunnel.png" width="256" height="192" alt="The teams run out of the clubhouse, and the referee waits">

## Get the game

The game is on SPUN, the Next's package manager: [Match Day Enhancer](https://spun.nextbestnetwork.com/catalogue/oz1xrm). On a Next with SPUN:

```
.spun get oz1xrm
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/oz1xrm/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/match_day](https://www.stalepixels.com/dev/spooge/match_day/).

## Start it

Open `MatchDay.nex` in the NextZXOS Browser. The first run downloads the original tape image through the Next's WiFi and saves it as `Match Day.tzx`, beside the NEX. Later runs need no network. You can also put the file there yourself. It must be 50109 bytes with CRC32 `8B481298`. The program checks it at each start, and never writes over a file that is on the card.

The loading screen stays until you press a key.

## Menus

SYMBOL SHIFT goes to the next line, ENTER chooses it, and CAPS SHIFT goes back. SPACE goes to the next value where there are several.

- **One player** plays against the computer, **two players** against each other.
- **Match Day Special** is a cup with eight teams, for one to eight players. A draw is played again.
- **Match Details** has the length of a half (5, 15 or 45 minutes on the clock), the level of the computer, and two settings for the cup.
- **Team Names** changes the eight names.

Before each half you can change the colours of the teams and the pitch, and the controls. Without a key for a minute the computer plays a demo.

## Play

| | Left | Right | Down | Up | Kick |
|---|---|---|---|---|---|
| Player 1 | Q | W | L | P | C |
| Player 2 | O | P | A | Q | N |

Player 1 starts with a Kempston joystick in place of the keys. The menu "Change Game Controls" has the other joysticks. DK'tronics, Fuller and Trickstick all mean the second joystick port of the Next.

You move the player whose shorts have the colour of his shirt. He is the one nearest to where the ball will go. Walk into the ball to take it. A kick goes the way he looks, and up into the air when he runs. For a corner, a throw or a kick-off, hold a direction and press kick.

When your keeper has the keys, kick makes him dive: with a direction to that side, and without one straight up.

CAPS SHIFT and SPACE together stop the match. Then CAPS SHIFT leaves it, and any other key goes on.

## What is different

- The crowd, the boards and the pitch have new pictures. Another pitch colour from the menu changes the grass.
- The page for the controls has a simpler layout.
- The tune plays without the short breaks that the Spectrum's speaker needs.

## Build

You need git, GNU make, Python 3.9 or later, and Docker with `z88dk/z88dk:latest`.

```
git submodule update --init
make            build/debug/MatchDay.nex
make release    build/release/MatchDay.nex
```

The build does not need the tape. The tools that make the pictures do, in `original/`, and they need Pillow.

`game.cfg` has the settings of the start-up. [docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) this program.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
