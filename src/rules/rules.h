/* The rules of a match. They change the state here and never the screen. docs/map.md has
 * the numbers. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define MEN        17           /* 8 of each team, then the other half of a diving keeper */
#define MAN_OTHER  16
#define NOBODY     0xFF
#define MAN_HIDDEN 0xFF         /* a shirt that nobody sees */

/* man_t.flags */
#define MAN_ARMS   0x01         /* his arms are up: `upper` shows over his legs */
#define MAN_STOP   0x04         /* something was in his way */
#define MAN_AVOID  0x08         /* he goes round it */
#define MAN_KEEPER 0x10
#define MAN_FREE   0x80         /* he may be below the pitch; a keeper is in the air */

/* man_t.state */
#define KEEP_DIVE  0x01
#define KEEP_FIRST 0x02
#define MAN_AWAIT  0x40         /* he is not on the pitch yet */

typedef struct {
    uint8_t flags;
    uint8_t dir;                /* 0 left, 1 left and down, 2 down, 3 right and down, ... 7 left and up */
    uint8_t frame;
    uint16_t x;
    uint8_t y;                  /* the line of his feet is 40 below */
    uint8_t shirt, low;         /* Spectrum colours */
    uint8_t upper;
    uint8_t id;                 /* 0 to 7, 0x80 to 0x87 */
    uint8_t avoid;
    uint8_t state;
    uint8_t wait;
} man_t;

typedef struct {
    man_t men[MEN];
    uint8_t cell[16];           /* the part of the pitch that each man is in */

    /* the ball */
    uint8_t x_part;
    uint16_t x;
    uint16_t y;                 /* 8 bits are the part of a line; so are they in z and the speeds */
    uint16_t z;
    uint16_t vx, vy, vz;
    uint16_t gravity;
    uint16_t next_x;            /* where it goes to */
    uint8_t next_y;
    uint8_t slide;              /* passes before the grass slows it down */
    uint8_t deaf;               /* passes before a man in the air can hit it again */
    uint8_t dead;               /* not 0: nobody can take it */
    uint8_t holder, last;
    uint8_t zone;
    uint8_t place;              /* how the ball is checked: PLAY and so on */
    uint16_t out_x;             /* where it went out */
    uint8_t out_y;

    /* teams */
    uint8_t kit[2][2];          /* [team][0] legs, [1] shirt */
    uint8_t computer;           /* bit 0: team 0, bit 1: team 1 */
    uint8_t keys[2];            /* 0 is down: bit 0 kick, 1 up, 2 down, 3 right, 4 left */
    uint8_t chosen[2], choice[2];
    uint8_t chosen_man[2];      /* the same as an index */
    uint16_t nearest[2];
    uint8_t turn, order;
    uint8_t anim, anim_wait;

    /* who stands where */
    uint8_t mirror;
    uint16_t plan[2];           /* offsets in the table of places */

    /* free kicks, throws and the rest */
    uint8_t taker;              /* not 0: bit 7 is the team that takes it */
    uint8_t taker_ready;
    uint8_t taker_wait;
    uint8_t taker_frame;
    uint8_t kind;               /* KICK_... */
    uint8_t goal_wait, goal_step, goal;

    /* a way round a man */
    uint8_t round_count;
    uint8_t round_way;

    /* keepers */
    uint8_t dive_side, dive_time, dive_left, dive_seed;
    uint16_t dive_script, dive_box;     /* addresses in the original */

    /* the computer */
    uint8_t press_wait, shoot_wait, seed, think_wait;
    uint16_t aside;
    uint8_t near_far, near_close, dull;

    /* the view */
    uint16_t scroll;
    uint8_t scrolls;

    /* the clock */
    uint8_t clock_on;
    uint16_t clock_left, clock_length;
    uint8_t clock_roll;         /* ticks while the digits roll */
    uint8_t minute;             /* BCD */
    uint8_t minute_half, minute_end;    /* BCD */
    uint8_t over;               /* 1 half, 2 full time */

    /* sound */
    uint8_t busy;               /* a sound plays */
    uint8_t restart;            /* set in a pass that starts the scene again */
    uint8_t moved, scrolled;    /* what the last pass did, for its time */
} match_t;

extern match_t match;

enum { PLAY, OUT_SIDE, OUT_END, IN_GOAL, IN_NET };
enum { KICK_CORNER_TOP, KICK_CORNER_LOW, KICK_GOAL, KICK_THROW, KICK_OFF, KICK_THROW_NOW };

/* What a match starts with. */
typedef struct {
    uint8_t half;               /* bit 0: the teams have changed sides */
    uint8_t computer;           /* bit 0: the first team, bit 1: the second team */
    uint8_t skill;              /* 0 is the best */
    uint8_t kit[4];             /* legs and shirt of the first team, then of the second */
    uint16_t length;            /* ticks for a minute, without the 32 of the digits */
    uint8_t from;               /* BCD minute */
    uint8_t half_at, end_at;
} setup_t;

void match_setup(const setup_t *s);     /* the men come out */
void match_begin(void);                 /* match_setup(&setup) */
extern setup_t setup;
void match_pass(void);
void match_tick(void);                  /* 50 times a second: the clock and the length of a sound */

/* Bank rules needs these from outside. */
void tables_load(void);                 /* once, after the original is in RAM */
void orig_copy(void *to, uint16_t from, uint16_t len);
uint8_t rom_get(uint8_t n);             /* the ROM's byte at 0x0500 + n */
uint8_t noise_get(void);                /* any number */
void goal_scored(uint8_t right);        /* 1: in the goal on the right */

#define SOUND_KICK    0
#define SOUND_WHISTLE 1
#define SOUND_START   2
#define SOUND_TUNE    3
void sound_play(uint8_t n);             /* starts it, and sets match.busy */
void sound_tick(void);
/* the sound that plays, for the player */
extern volatile uint8_t sound_note;     /* a new note: 1 and up. 0xFF: a rest */
extern volatile uint8_t sound_new, sound_kind;

#endif
