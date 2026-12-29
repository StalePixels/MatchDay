/* A match from its first pass to the end of a half, and the clock. */
#include "inside.h"

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static uint8_t places_all[PLACES_SIZE], ball_all[BALL_SIZE], kicks_all[KICKS_SIZE], think_all[THINK_SIZE], ways_all[16], dirs_all[8];
uint8_t *t_places = places_all, *t_ball = ball_all, *t_kicks = kicks_all, *t_think = think_all, *t_ways = ways_all, *t_dirs = dirs_all;

#define ORIG_DIRS    0x846A
#define DIGITS_TICKS 0x20

void tables_load(void)
{
    orig_copy(t_places, ORIG_PLACES, PLACES_SIZE);
    orig_copy(t_ball, ORIG_BALL, BALL_SIZE);
    orig_copy(t_kicks, ORIG_KICKS, KICKS_SIZE);
    orig_copy(t_think, ORIG_THINK, THINK_SIZE);
    orig_copy(t_ways, ORIG_WAYS, 16);
    orig_copy(t_dirs, ORIG_DIRS, 8);
    /* what the original has when it is loaded */
    match.press_wait = 0x10;
    match.think_wait = 8;
    match.shoot_wait = match.seed = match.dive_time = 1;
    match.goal_step = 0x28;
    match.gravity = 0x0D;
    match.last = 0xFF;
    match.dive_left = 8;
    match.turn = match.round_count = match.round_way = 1;
    match.chosen[0] = match.choice[0] = 6;
    match.chosen[1] = match.choice[1] = 0x86;
    match.anim_wait = 5;
}

/* All men at their places of a plan. state: MAN_AWAIT when they come out one by one. */
static void men_set(uint8_t plan, uint8_t state, uint8_t wait)
{
    man_t *m = match.men;
    uint8_t n, id;

    plan_set(plan);
    match.dead = 0xFF;
    for (n = 0; n != MEN; ++n, ++m) {
        id = n < 8 ? n : 0x78 + n;
        m->flags = n == 0 || n == 8 ? MAN_KEEPER : 0;
        m->dir = m->frame = m->upper = m->avoid = 0;
        m->id = id;
        m->state = state;
        if (n == 8)
            wait = state ? 0xF6 : wait;
        m->wait = state ? wait : 0;
        wait += 0x22;
        m->low = match.kit[TEAM(id)][0];
        m->shirt = match.kit[TEAM(id)][1];
        place_of(m, id, &m->x, &m->y);
        if (n < 16)
            match.cell[n] = cell_of(m->x, m->y);
    }
}

static void ball_new(void)
{
    match.holder = NOBODY;
    match.goal = 0;
    match.taker = match.taker_ready = match.dead = match.goal_wait = 0;
    match.place = PLAY;
    match.x = 0x0200;
    match.y = 0x4700;
    match.next_x = 0;
    match.next_y = 0;
    ball_stop();
}

static void taker_set(uint8_t right)
{
    match.taker = right ? 0x81 : 1;
    match.taker_frame = right ? 0x40 : 0x44;
}

void match_setup(const setup_t *s)
{
    uint8_t second = s->half & 1;

    match.clock_length = match.clock_left = s->length;
    match.clock_on = 0;
    match.clock_roll = 0;
    match.over = 0;
    match.minute = s->from;
    match.minute_half = s->half_at;
    match.minute_end = s->end_at;
    match.near_far = 0x20;
    match.dull = 0;
    if (s->skill) {
        match.near_far = s->skill == 1 ? 0x24 : 0x28;
        match.dull = s->skill == 1 ? 6 : 16;
    }
    match.near_close = match.near_far - 6;
    match.kit[0][0] = s->kit[second ? 2 : 0];
    match.kit[0][1] = s->kit[second ? 3 : 1];
    match.kit[1][0] = s->kit[second ? 0 : 2];
    match.kit[1][1] = s->kit[second ? 1 : 3];
    match.computer = second ? (s->computer >> 1 & 1) | (s->computer << 1 & 2) : s->computer;
    match.scroll = 0x0180;
    match.restart = 0;
    sound_play(SOUND_TUNE);
    ball_new();
    kick_set(KICK_OFF);
    taker_set(0);
    match.goal = 0x44;          /* the kick waits until all men are there */
    men_set(0x20, MAN_AWAIT, 0xDF);
    plan_set(0x22);
}

/* The teams stand for a kick-off after a goal. */
static void start_again(void)
{
    uint8_t right = match.x & 0x0200 ? 1 : 0;

    match.restart = 0;
    match.scroll = 0x0180;
    ball_new();
    kick_set(KICK_OFF);
    taker_set(right);
    men_set(0x22 + right, 0, 0);
    plan_set(0x24 + right);
    if (match.clock_roll) {
        match.clock_roll = 0;
        match.clock_left = match.clock_length;
    }
}

/* The men move in every second pass, all of them, or all but the one with the ball. He
 * moves in the pass between. */
static void men_move(void)
{
    uint8_t n = 16, turn = --match.turn, skip = NOBODY;
    man_t *m = match.men;

    if (turn >= 3) {
        if (turn & 1)
            return;
    } else {
        if (turn == 1) {
            if (match.holder != NOBODY) {
                match.moved = 1;
                man_act(&match.men[(match.holder & 7) | (match.holder & 0x80 ? 8 : 0)]);
            }
            return;
        }
        skip = match.holder;
    }
    match.nearest[0] = match.nearest[1] = 0xFFFF;
    match.choice[0] = match.chosen[0];
    match.choice[1] = match.chosen[1];
    match.moved = 16;
    if (!(--match.order & 1)) {
        for (; n; --n, ++m)
            if (skip == NOBODY || match.holder != m->id) {
                man_move(m);
                if (match.restart)
                    return;
            }
    } else {
        for (m += 15; n; --n, --m)
            if (skip == NOBODY || match.holder != m->id) {
                man_move(m);
                if (match.restart)
                    return;
            }
    }
    match.chosen[0] = match.choice[0];
    match.chosen[1] = match.choice[1];
    m = &match.men[match.chosen_man[0]];
    m->low = match.kit[0][1];
    m = &match.men[match.chosen_man[1]];
    m->low = match.kit[1][1];
}

void match_pass(void)
{
    if (--match.anim_wait == 0) {
        match.anim_wait = 8;
        match.anim = ~match.anim;
    }
    match.moved = 0;
    men_move();
    if (match.restart) {
        start_again();
        return;
    }
    ball_move();
    if (!match.turn)
        match.turn = 10;
}

void match_tick(void)
{
    if (match.clock_on) {
        if (match.clock_roll) {
            if (--match.clock_roll == 0) {
                match.clock_left = match.clock_length;
                if (match.minute == match.minute_half)
                    match.over = 1;
                else if (match.minute == match.minute_end)
                    match.over = 2;
            }
        } else if (--match.clock_left == 0) {
            match.clock_roll = DIGITS_TICKS;
            if ((++match.minute & 15) == 10)
                match.minute += 6;
        }
    }
    sound_tick();
}

void match_begin(void)
{
    match_setup(&setup);
}
