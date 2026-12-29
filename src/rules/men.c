/* How a man walks, what stops him, and who is next to the ball. */
#include "inside.h"

uint8_t cell_new;

/* The keys for a direction. */
static uint8_t way_keep(man_t *m, uint8_t dir)
{
    uint8_t v = t_dirs[dir & 7];

    if (--m->avoid == 0)
        m->flags &= ~MAN_AVOID;
    return v;
}

static uint8_t way_round(man_t *m)
{
    uint8_t dir;

    m->flags = (m->flags | MAN_AVOID) & ~MAN_STOP;
    m->avoid = 10;
    dir = match.round_way + m->dir;
    if (--match.round_count == 0) {
        match.round_count = (noise_get() & 15) + 1;
        match.round_way = 0 - match.round_way;
    }
    return way_keep(m, dir);
}

static uint8_t way_to(man_t *m, uint16_t x, uint8_t y)
{
    uint8_t v = 0xFF;

    if (x > m->x)
        v &= ~0x08;
    else if (x < m->x)
        v &= ~0x10;
    if (y < m->y)
        v &= ~0x02;
    else if (y > m->y)
        v &= ~0x04;
    return v;
}

uint8_t steer(man_t *m, uint16_t x, uint8_t y)
{
    if (m->flags & MAN_STOP)
        return way_round(m);
    if (m->flags & MAN_AVOID)
        return way_keep(m, m->dir);
    return way_to(m, x, y);
}

/* To the place of `who` in the plan. */
uint8_t home(man_t *m, uint8_t who)
{
    uint16_t x;
    uint8_t y;

    if (m->flags & MAN_STOP)
        return way_round(m);
    if (m->flags & MAN_AVOID)
        return way_keep(m, m->dir);
    if (m->flags & MAN_FREE)
        return 0xFD;
    place_of(m, who, &x, &y);
    return way_to(m, x, y);
}

void place_of(man_t *m, uint8_t who, uint16_t *x, uint8_t *y)
{
    uint8_t v;

    *y = 0x46;
    if (!(who & 0x7F)) {
        *x = who & 0x80 ? 0x039A : 0x0064;
        return;
    }
    v = t_places[match.plan[TEAM(who)] + (uint8_t)((who & 0x7F) - 1)];
    *x = (uint16_t)((uint16_t)(v & 0xF8) << 2) + ((match.mirror ^ m->id) & 0x80 ? 8 : 0xFFF8);
    *y = (uint8_t)(((v & 7) << 4) + 0x16);
    if (match.mirror)
        *x = 0x03FE - *x;
}

/* The pitch in 8 by 4 parts. 32: outside. */
uint8_t cell_of(uint16_t x, uint8_t y)
{
    y -= 0x10;
    if (y >= 0x80)
        return 0x20;
    return (uint8_t)((uint8_t)(x >> 5) & 0x1C) | (y >> 5);
}

/* Is another man there? He must be in the same part of the pitch. */
uint8_t taken(man_t *m, uint16_t x, uint8_t y)
{
    uint8_t n = 16, self = (m->id & 7) | (m->id & 0x80 ? 8 : 0);
    const man_t *o;
    uint16_t away;

    cell_new = cell_of(x, y);
    if (cell_new == 0x20)
        return 0;
    if (m->id >= 0x88)
        self = 16;
    while (n) {
        --n;
        if (match.cell[n] != cell_new || n == self)
            continue;
        o = &match.men[n];
        if ((uint8_t)(o->y + 4) < y || (uint8_t)(y + 4) < o->y)
            continue;
        away = o->x + 9;
        if (x >= away || x < (uint16_t)(away - 0x11))
            continue;
        return 1;
    }
    return 0;
}

/* The edges of the pitch and the frame of a goal. */
static uint8_t outside(man_t *m, uint16_t x, uint8_t y)
{
    uint8_t c, a, b = 0x18, h = x >> 8;

    if (y < 0x0C)
        return 1;
    if (y >= 0x98)
        return !(m->flags & MAN_FREE);
    m->flags &= ~MAN_FREE;
    if (h == 1 || h == 2)
        return 0;
    c = (uint8_t)x;
    if (h == 0) {
        if (c < 8)
            return 1;
    } else {
        if (c >= 0xF8)
            return 1;
        c = (uint8_t)(0 - c) - 2;
    }
    if (y < 0x32 || y >= 0x58)
        return 0;
    if (y >= 0x38 && y < 0x52)
        b = 0x0A;
    a = 0x8E - y;
    if (a >= c)
        return 0;
    return (uint8_t)(a + b) >= c;
}

static void stand(man_t *m)
{
    m->frame = m->dir | 0x40;
}

static void arms(man_t *m)
{
    if (!(m->flags & MAN_ARMS))
        return;
    if (match.taker_ready)
        m->upper = (m->dir >> 2 & 1) + 0x10;
    else
        m->upper = (match.anim & 8) | (m->dir & 7);
}

/* The original's table: the direction for the four keys, or 8 for none that is one. */
#define GO_DIR (t_kicks + 0xAC0E - ORIG_KICKS)

static void man_step(man_t *m, uint8_t keys)
{
    uint8_t go = (uint8_t)~keys >> 1 & 15, dir, legs = m->frame & 7, y = m->y;
    uint16_t x = m->x;

    arms(m);
    dir = GO_DIR[go];
    if (dir == 8) {
        stand(m);
        return;
    }
    if (go & 1)
        --y;
    if (go & 2)
        ++y;
    if (go & 4)
        x += 2;
    if (go & 8)
        x -= 2;
    if ((go & 8) || go == 1)
        --legs;
    else
        ++legs;
    m->dir = dir;
    m->frame = (uint8_t)(dir << 3) | (legs & 7);
    if (taken(m, x, y) || outside(m, x, y)) {
        m->flags |= MAN_STOP;
        arms(m);
        stand(m);
        return;
    }
    m->x = x;
    m->y = y;
    match.cell[(m->id & 7) | (m->id & 0x80 ? 8 : 0)] = cell_new;
}

static uint8_t man_keys(man_t *m)
{
    uint8_t team = TEAM(m->id);

    if (match.chosen[team] == m->id)
        m->wait = 0x10;
    else {
        if (!m->wait)
            return home(m, m->id);
        --m->wait;
    }
    if (match.taker)
        return kick_take(m);
    if (match.computer & (team ? 2 : 1))
        return think(m);
    return match.keys[team];
}

/* The man nearest to where the ball goes gets the keys. The one who has them is a little
 * nearer than he is. */
void choose(man_t *m)
{
    uint8_t team = TEAM(m->id), v;
    uint16_t away, down;

    if (match.holder != NOBODY && !((match.holder ^ m->id) & 0x80))
        return;
    away = match.next_x - m->x;
    if (match.next_x < m->x)
        away = NEGATE(away);
    v = match.next_y - m->y;
    if (match.next_y < m->y)
        v = 0 - v;
    down = (uint16_t)v << 1;
    if (down >= away)
        away = down;
    if (m->id == match.chosen[team])
        away = away < 0x10 ? away >> 1 : away - 8;
    if (match.nearest[team] < away)
        return;
    match.nearest[team] = away;
    match.choice[team] = m->id;
    match.chosen_man[team] = (m->id & 7) | (team ? 8 : 0);
}

/* A body or a head changes the speed. dirs: the speed that he gives it. */
static uint16_t deflect(uint16_t v, uint8_t back, uint8_t stands, const uint8_t *give)
{
    if (back)
        v = NEGATE(v);
    if (!stands)
        v += (uint16_t)(give[0] | (uint16_t)give[1] << 8);
    return HALVE(v);
}

static void ball_bump(man_t *m, uint8_t body)
{
    const uint8_t *give = t_ball + ((m->dir & 7) << 1);
    uint8_t stands = m->frame & 0x40;

    match.vx = deflect(match.vx, body, stands, give);
    match.vy = deflect(match.vy, body, stands, give + 16);
}

void ball_hit(man_t *m)
{
    uint8_t high, y;
    uint16_t away;

    if (match.dead)
        return;
    y = (uint8_t)(match.y >> 8) - 3;
    if (y >= m->y)
        return;
    y += 5;
    if (y < m->y)
        return;
    away = match.x + 5;
    if (away < m->x || (uint16_t)(away - m->x) >= 0x0B)
        return;
    high = match.z >> 8;
    if (high < 4 && !(m->flags & MAN_KEEPER)) {
        if (high)
            sound_play(SOUND_KICK);
        ball_stop();
        match.holder = match.last = m->id;
        match.choice[TEAM(m->id)] = m->id;
        match.chosen_man[TEAM(m->id)] = (m->id & 7) | (m->id & 0x80 ? 8 : 0);
        return;
    }
    if (match.deaf || high >= 0x1D)
        return;
    sound_play(SOUND_KICK);
    match.gravity = 0x0D;
    match.last = m->id;
    if (high < 0x1A) {
        match.deaf = 8;
        ball_bump(m, 1);
    } else {
        match.deaf = 6;
        match.vz = 0xC0;
        ball_bump(m, 0);
    }
}

void man_act(man_t *m)
{
    uint8_t keys = man_keys(m);

    if (match.restart)
        return;
    man_step(m, keys);
    if (match.holder == m->id) {
        match.last = m->id;
        ball_at(m);
        if (!(keys & 1) && match.holder == m->id) {
            match.nearest[TEAM(m->id)] = 0;
            ball_kick(m);
        }
        return;
    }
    choose(m);
    ball_hit(m);
}

void man_move(man_t *m)
{
    if (m->flags & MAN_KEEPER) {
        keeper_move(m);
        return;
    }
    if (m->state & MAN_AWAIT) {
        if (--m->wait)
            return;
        m->state &= ~MAN_AWAIT;
        m->x = m->id & 0x80 ? 0x0212 : 0x01EE;
        m->y = 0xB8;
        m->flags |= MAN_FREE;
        return;
    }
    m->low = match.kit[TEAM(m->id)][0];
    man_act(m);
}
