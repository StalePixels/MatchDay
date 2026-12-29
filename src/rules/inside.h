/* What the files of bank rules share. */
#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

#include "rules/rules.h"

/* The original's tables, copied once. */
#define ORIG_PLACES 0xA22F
#define PLACES_SIZE 0x1D6
#define ORIG_BALL   0xA0D8      /* speed x, speed y, 8 words each, then the ball's place at his feet, 8 and 8 bytes */
#define BALL_SIZE   0x30
#define ORIG_KICKS  0xAB00
#define KICKS_SIZE  0x13E
#define ORIG_THINK  0xAFC8      /* 32 ways, 16 zones, 9 and 9 keys */
#define THINK_SIZE  0x3E
#define ORIG_WAYS   0xB132      /* 16 keys */
extern uint8_t *t_places, *t_ball, *t_kicks, *t_think, *t_ways, *t_dirs;

#define TEAM(id) ((id) >> 7)
#define HALVE(v) ((uint16_t)(((v) >> 1) | ((v) & 0x8000)))
#define NEGATE(v) ((uint16_t)(0 - (v)))
#define SIGNED(b) ((uint16_t)(int16_t)(int8_t)(b))

/* men.c */
void man_move(man_t *m);
void man_act(man_t *m);
uint8_t steer(man_t *m, uint16_t x, uint8_t y);
uint8_t home(man_t *m, uint8_t who);
void place_of(man_t *m, uint8_t who, uint16_t *x, uint8_t *y);
uint8_t cell_of(uint16_t x, uint8_t y);
uint8_t taken(man_t *m, uint16_t x, uint8_t y);
void choose(man_t *m);
void ball_hit(man_t *m);
extern uint8_t cell_new;

/* keeper.c */
void keeper_move(man_t *m);
uint8_t keeper_think(void);

/* computer.c */
uint8_t think(man_t *m);
uint8_t random_get(void);
uint8_t random_press(void);

/* ball.c */
void ball_move(void);
void ball_at(man_t *m);
void ball_kick(man_t *m);
void ball_stop(void);
void plan_set(uint8_t n);

/* kicks.c */
uint8_t kick_take(man_t *m);
void kick_set(uint8_t kind);

#endif
