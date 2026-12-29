/* Kick-offs, throws, corners and kicks from the goal. */
#include "inside.h"

#define KICKS(a) ((a) - ORIG_KICKS)

void kick_set(uint8_t kind)
{
    match.kind = kind;
    match.taker_wait = 4;
}

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(p[0] | (uint16_t)p[1] << 8);
}

/* A table has three speeds for each of the ways that the keys can ask for. */
static void speeds(uint8_t keys, uint16_t ways, uint16_t table)
{
    const uint8_t *p = t_kicks + table + 6 * t_kicks[ways + ((uint8_t)~(keys >> 1) & 15)];

    match.vx = word(p);
    match.vy = word(p + 2);
    match.vz = word(p + 4);
}

/* The match goes on. */
static void go_on(man_t *m)
{
    match.taker = 0;
    match.taker_ready = 0;
    match.dead = 0;
    m->wait = 0;
    match.holder = NOBODY;
    match.clock_on = 1;
}

static void shoot(man_t *m, uint8_t keys, uint16_t table)
{
    if (keys & 1)
        return;
    speeds(keys, m->id & 0x80 ? KICKS(0xAC1E) : KICKS(0xAC0E), table);
    if (m->id & 0x80)
        match.vx = NEGATE(match.vx);
    match.slide = 0x38;
    go_on(m);
}

/* At a kick-off he looks where the keys are. */
static void kick_off(man_t *m, uint8_t keys)
{
    uint8_t second = m->id & 0x80;

    if ((keys & 0x06) == 0x06)
        m->dir = second ? 0 : 4;
    else if (!(keys & 0x04))
        m->dir = second ? 1 : 3;
    else
        m->dir = second ? 7 : 5;
    m->x = second ? 0x0206 : 0x01FA;
    ball_at(m);
    match.gravity = 0x0D;
    shoot(m, keys, KICKS(0xABD8));
}

/* He goes behind the line and takes the ball in his hands. */
static void throw_ready(man_t *m)
{
    if ((match.y >> 8) < 0x40) {
        ++m->y;
        match.y = 0x1000 | (uint8_t)match.y;
        m->upper = 2;
    } else {
        match.y = 0x8F00 | (uint8_t)match.y;
        m->upper = 6;
    }
    match.z = 0x1C00 | (uint8_t)match.z;
    match.x = (match.x & 0xFFFE) - 1;
    m->flags |= MAN_ARMS;
    match.gravity = 0;
    match.vz = 0;
    match.kind = KICK_THROW_NOW;
}

static void throw_in(man_t *m, uint8_t keys)
{
    uint8_t up = m->dir & 4;

    if (keys & 1)
        return;
    speeds(keys, up ? KICKS(0xAC2E) : KICKS(0xAC0E), KICKS(0xABA2));
    if (up)
        match.vy = NEGATE(match.vy);
    match.gravity = 0x0D;
    m->flags &= ~MAN_ARMS;
    match.z = 0x1D00 | (uint8_t)match.z;
    go_on(m);
}

static uint8_t whistle_wait(man_t *m)
{
    if (match.goal_wait) {
        if (--match.goal_wait)
            return home(m, m->id);
        match.restart = 1;
        return 0xFF;
    }
    /* they walk back when the last man stands still */
    if (match.men[15].frame < 0x40 || --match.goal_step)
        return home(m, m->id);
    match.goal_step = 0x28;
    plan_set(m->id & 0x80 ? 0x25 : 0x24);
    match.goal = 0;
    return home(m, 14);         /* a fault of the original: the wrong place for one pass */
}

uint8_t kick_take(man_t *m)
{
    uint8_t keys;

    if ((match.taker ^ m->id) & 0x80)
        return home(m, m->id);
    if (match.goal)
        return whistle_wait(m);
    if (!(match.taker_ready & 0x80)) {
        keys = steer(m, match.x & 0xFFFE, match.y >> 8);
        if (keys != 0xFF || m->flags & (MAN_STOP | MAN_AVOID))
            return keys;
        if (match.busy)
            return 0;
        if (--match.taker_wait)
            return 0xC9;        /* what the original has in its register here: he stands */
        sound_play(SOUND_START);
        match.taker_ready = 0xFF;
        match.last = m->id;
        m->frame = match.taker_frame;
        m->dir = match.taker_frame & 7;
        ball_at(m);
    }
    if (match.busy)
        return 0xFF;
    keys = match.computer & (m->id & 0x80 ? 2 : 1) ? random_press() : match.keys[TEAM(m->id)];
    switch (match.kind) {
    case KICK_CORNER_TOP: match.gravity = 7; shoot(m, keys, KICKS(0xAB36)); break;
    case KICK_CORNER_LOW: match.gravity = 7; shoot(m, keys, KICKS(0xAB6C)); break;
    case KICK_GOAL: match.gravity = 7; shoot(m, keys, KICKS(0xAB00)); break;
    case KICK_THROW: throw_ready(m); break;
    case KICK_OFF: kick_off(m, keys); break;
    default: throw_in(m, keys);
    }
    return 0xFF;
}
