#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#include "mem/mem.h"
#include "spooge.h"

/* The pages of the game. docs/memory.md of SPO/OGE has the pages below 48. */
#define BANK_RULES   16         /* pages 32 and 33: src/rules */
#define BANK_VIEW    17         /* pages 34 and 35: src/view */
#define BANK_MENU    18         /* pages 36 and 37: src/menu */
#define BANK_LOAD    19         /* pages 38 and 39: src/load */
#define PAGE_SCREEN  30         /* a Spectrum screen that the menus print to */
#define PAGE_LOW     48         /* 48 to 51: the original's memory from 0x5B00 on */
#define PAGE_HIGH    52         /* 52 and 53: from 0xC3AE on */
#define PAGE_FIGURES 54         /* 54 to 58 */
#define PAGE_PITCH   59         /* 59 to 80 */
#define PAGE_TUNNEL  81         /* 81 to 86 */
#define PAGE_TROPHY  87         /* 87 to 92 */
#define PAGE_CROWD   93         /* 93 and 94 */
#define PAGE_COLOURS 95

/* data/game.bin: tools/pack_game.py has its layout. */
#define PITCH_SIZE   (22 * 8192UL)
#define PITCH_LINES  168
#define PITCH_COLUMNS 48        /* in a page */
#define FIGURE_COUNT 132
#define FIGURE_UPPER 114        /* the first upper half */
#define FIGURE_SIZE  256
#define CROWD_SIZE   (8192 + 2 * 768UL)      /* ten pictures of 768 bytes, 512 that are not used, two more */
#define COLOURS_PLAY   0        /* offsets in PAGE_COLOURS */
#define COLOURS_TROPHY 512
#define COLOURS_MENU   1024
#define COLOURS_CLOTH  1536
#define COLOURS_SKIN   (COLOURS_CLOTH + 48)
#define COLOURS_GROUND (COLOURS_SKIN + 24)
#define COLOURS_SIZE   (COLOURS_GROUND + 128)
#define PLACE_TUNNEL (PITCH_SIZE)
#define PLACE_TROPHY (PLACE_TUNNEL + 49152UL)
#define PLACE_FIGURES (PLACE_TROPHY + 49152UL)
#define PLACE_CROWD  (PLACE_FIGURES + (uint32_t)FIGURE_COUNT * FIGURE_SIZE)
#define PLACE_COLOURS (PLACE_CROWD + CROWD_SIZE)
#define GAME_SIZE    (PLACE_COLOURS + COLOURS_SIZE)

/* Windows for data. Whoever uses one puts it back. MMU2 hides the NextZXOS system variables
 * and the tiles of the tilemap. */
#define WINDOW2 0x4000
#define WINDOW3 0x6000

/* ---- Main memory: src/game/machine.c ---- */

#define FIFTIETH 1092           /* a frame of a 48K Spectrum in units of 64 T-states */
extern volatile uint8_t frames; /* frames that nothing has waited for */
extern int16_t frame_time;      /* a frame of the display, in the same units */
void machine_first(void);
void frame_isr(void);
void frame_wait(void);          /* until the next frame */
void orig_copy(void *to, uint16_t from, uint16_t len);
uint8_t orig_get(uint16_t from);
uint8_t keys_row(uint8_t row);  /* 5 bits, 1 is down. Row 0 is CAPS SHIFT to V, 7 is SPACE to B */
void colours_load(uint8_t select, uint16_t from);   /* 256 of PAGE_COLOURS */
void border_set(uint8_t n);
void stop(void);

/* ---- Main memory: src/game/run.c ---- */

typedef struct {
    uint8_t score[2];           /* BCD: the first team, the second team */
    uint8_t name[2];            /* numbers of teams, 0 to 7 */
    uint8_t half;
    uint8_t control[2];         /* 0 to 7 a joystick, 8 the keys of player 1, 9 of player 2, 10 nobody */
    uint8_t demo;
} game_t;

extern game_t game;
extern uint8_t key_ports[28];
uint8_t match_run(void);        /* one half. 0: the player left it */
void ticks_frame(void);         /* a frame of the display went by */
void ticks_missed(void);        /* the frames since the last time */

/* ---- Main memory: src/game/sound.c ---- */

void sounds_first(void);
void sound_frame(void);         /* once a frame, from the interrupt */
void sound_quiet(void);
void beep(uint8_t n);           /* the menus: 0 to 2 */

/* ---- Bank view ---- */

typedef struct {
    int16_t x;                  /* on the screen: the left side of 16 pixels */
    uint8_t y;                  /* the line of the feet */
    uint8_t figure, upper;      /* upper 0: none */
    uint8_t colours;            /* a palette offset, or HIDDEN */
} shown_t;

#define HIDDEN 0xFF

void *view_first(void);         /* the palettes of the men, from match.kit */
void *view_pitch(void);         /* the pitch and the men, all new */
void *view_pass(void);          /* after a pass: everything slides to its new place */
void *view_frame(void);         /* right after a frame starts */
void *view_make(void);          /* the next frame */
void *view_tunnel(void);        /* the teams come out */
void *view_off(void);
void *view_figures(void);       /* two men in the menu, in their kits */
void *view_kits(void);          /* the pitch behind the choice of kits */
extern uint8_t kits[8];         /* legs and shirt of both teams, then the pitch, the line above it, the border */
extern uint8_t view_frames;     /* how many frames the next pass takes */

/* ---- Bank menu ---- */

void *menu_run(void);           /* never returns */
void *panel_first(void);
void *panel_score(void);
void *panel_clock(void);
void *panel_pause(void);        /* 1: the player leaves */

/* ---- Bank load ---- */

void *load_all(void);           /* not 0: the card failed */

#define FAR_RULES(fn) sp_far16(fn, SP_BANK16(BANK_RULES))
#define FAR_VIEW(fn)  sp_far16(fn, SP_BANK16(BANK_VIEW))
#define FAR_MENU(fn)  sp_far16(fn, SP_BANK16(BANK_MENU))
#define FAR_LOAD(fn)  sp_far16(fn, SP_BANK16(BANK_LOAD))

#endif
