/* The keepers. A dive is a script of the original: the box that stops the ball, the time,
 * two pictures, the line, and the step to the side. */
#include "inside.h"

#define ORIG_CATCH 0xA519
#define ORIG_UP    0xA54F
#define ORIG_DOWN  0xA585
#define ORIG_BOXES 0xA656

/* Back to the middle of the goal. */
static void keeper_stand(man_t *m)
{
    m->frame = m->id & 0x80 ? 0x40 : 0x44;
    m->low = match.kit[TEAM(m->id)][0];
}

/* The hands stop the ball. */
static void keeper_save(man_t *m)
{
    uint8_t box[4], high = match.z >> 8, y = match.y >> 8, e, a;

    orig_copy(box, match.dive_box, 4);
    if (high >= box[0] || high < box[1] || y >= box[2] || y < box[3])
        return;
    e = (uint8_t)match.x;
    if (m->id & 0x80) {
        if (match.x >> 8 != 3)
            return;
        e = 0 - e;
    } else if (match.x >> 8)
        return;
    a = 0xA8 - y;
    if (a >= e)
        return;
    a += 8;
    if (a < e)
        return;
    match.vx = m->id & 0x80 ? 0xFE40 : 0x01C0;
    match.last = m->id;
    sound_play(SOUND_KICK);
    ++match.dive_seed;
    a = rom_get(match.dive_seed);
    match.vy += SIGNED(a);
}

static void keeper_dive(man_t *m)
{
    man_t *o = &match.men[MAN_OTHER];
    uint8_t s[6], side;

    if (--match.dive_time) {
        keeper_save(m);
        return;
    }
    match.dive_time = 1;
    if (--match.dive_left == 0) {
        m->state &= ~KEEP_DIVE;
        m->flags &= ~MAN_FREE;
        o->flags = 0;
        keeper_stand(m);
        return;
    }
    if (match.dive_left == 1) {
        /* he waits while a man is in his place */
        if (taken(m, m->id & 0x80 ? 0x039A : 0x0064, 0x46)) {
            match.dive_left = 2;
            keeper_save(m);
            return;
        }
        o->shirt = o->low = MAN_HIDDEN;
    }
    if (m->state & KEEP_FIRST) {
        m->low = m->shirt;
        m->flags |= MAN_FREE;
        m->state &= ~KEEP_FIRST;
        o->flags |= MAN_KEEPER;
    }
    orig_copy(s, match.dive_script, 6);
    match.dive_script += 6;
    match.dive_box = ORIG_BOXES + (uint8_t)(s[0] << 2);
    match.dive_time = s[1];
    m->y = o->y = s[4];
    side = s[5];
    if (m->id & 0x80) {
        side = 0 - side;
        m->frame = s[3] + 0x16;
        o->frame = s[2] + 0x16;
    } else {
        m->frame = s[2];
        o->frame = s[3];
    }
    m->x += SIGNED(side);
    o->x = m->x + (match.dive_side & 0x80 ? 0x10 : 0xFFF0);
    keeper_save(m);
}

void keeper_move(man_t *m)
{
    man_t *o = &match.men[MAN_OTHER];
    uint8_t keys, team = TEAM(m->id);

    if (m->state & KEEP_DIVE) {
        keeper_dive(m);
        return;
    }
    if (match.holder == NOBODY && (((uint8_t)match.vx & 0xE0) | (match.vx >> 8) | (match.vy >> 8)))
        choose(m);
    ball_hit(m);
    if (match.chosen[team] != m->id) {
        keeper_stand(m);
        return;
    }
    keys = match.computer & (team ? 2 : 1) ? keeper_think() : match.keys[team];
    m->frame = team ? 0x5E : 0x49;
    if (keys & 1)
        return;
    m->state |= KEEP_DIVE;
    match.dive_left = 10;
    keys >>= 1;                 /* 0 up, 1 down, 2 right, 3 left */
    if ((uint8_t)~keys & (team ? 0x09 : 0x05)) {
        match.dive_script = ORIG_UP;
        match.dive_side = 0x80;
    } else if ((uint8_t)~keys & (team ? 0x06 : 0x0A)) {
        match.dive_script = ORIG_DOWN;
        match.dive_side = 0;
    } else {
        match.dive_script = ORIG_CATCH;
        return;
    }
    o->shirt = o->low = m->shirt;
    m->state |= KEEP_FIRST;
    match.dive_side ^= m->id;
}

/* Halfway between two points, again and again, until both parts are the same. The first
 * point is where the ball comes to the line, the second is where it is. */
static uint8_t half(uint8_t a, uint8_t b)
{
    uint8_t v = a - b;

    v = (v >> 1) | (a < b ? 0x80 : 0);
    return v + b;
}

static uint8_t meet(uint8_t h, uint8_t l, uint8_t d, uint8_t e)
{
    uint8_t a, b, falls = l < e;

    for (;;) {
        b = half(d, h);
        a = falls ? half(e, l) : half(l, e);
        if (a == b)
            return a;
        if (a < b) {
            d = b;
            e = a;
        } else {
            l = a;
            h = b;
        }
    }
}

/* The keys for a keeper of the computer. */
uint8_t keeper_think(void)
{
    uint8_t h, l, d, e, a, y = match.y >> 8, high = match.z >> 8, sure;

    h = (uint8_t)match.next_x;
    a = match.next_x >> 8;
    if (a) {
        if (a < 3)
            return 0xFF;
        h = 0 - h;
    }
    l = 0xA4 - match.next_y;
    d = (uint8_t)match.x;
    a = match.x >> 8;
    if (a) {
        if (a < 3)
            return 0xFF;
        d = 0 - d;
    }
    e = 0xA4 - y;
    if (high) {
        if (y < 0x28 || y >= 0x60 || e >= d)
            return 0xFF;
        sure = (uint8_t)(e - d) >= 0xE0;
    } else {
        if (y >= 0x78 || e >= d || (uint8_t)(e - d) < 0xB8)
            return 0xFF;
        sure = 1;
    }
    if (h >= l) {
        if (!(match.vz & 0x8000))
            return 0xFF;
        a = match.next_y;
    } else {
        if (!sure || d < h)
            return 0xFF;
        a = 0xA4 - meet(h, l, d, e);
    }
    if (a < 0x42)
        return 0xFC;
    if (a >= 0x4D)
        return 0xFA;
    return high ? 0xFE : 0xFF;
}
