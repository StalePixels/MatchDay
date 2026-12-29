/* What a man of the computer wants. */
#include "inside.h"

uint8_t random_get(void)
{
    return rom_get(match.seed++);
}

/* For a free kick: nothing most of the time, then a kick in some direction. */
uint8_t random_press(void)
{
    if (--match.press_wait)
        return 0xFF;
    match.press_wait = 0x10;
    return t_ways[random_get() & 15] & 0xFE;
}

/* Is a man of his team in the part of the pitch that these keys lead to? */
static uint8_t alone(man_t *m, uint8_t keys)
{
    uint8_t b = match.zone, a, n;
    const uint8_t *cell;

    if (!(keys & 0x02)) {
        a = b & 3;
        --b;
        if (!a)
            return 1;
        if (a != 1)
            --b;
    }
    if (!(keys & 0x04)) {
        ++b;
        a = b & 3;
        if (!a)
            return 1;
        if (a != 3)
            ++b;
    }
    if (!(keys & 0x08))
        b += 4;
    if (!(keys & 0x10))
        b -= 4;
    cell = &match.cell[m->id & 0x80 ? 9 : 1];
    for (n = 7; n; --n)
        if (*cell++ == b)
            return 0;
    return 1;
}

/* Where to go with the ball. *other: he wants to kick it soon. */
static uint8_t way_random(man_t *m, uint8_t *other)
{
    uint8_t second = m->id & 0x80, h = m->x >> 8, a, c, v;
    const uint8_t *keys;

    if (h == (second ? 0 : 3)) {
        /* near the goal */
        a = second ? (uint8_t)m->x : 0xFF - (uint8_t)m->x;
        c = 0;
        if (a < 0x4C)
            c |= 8;
        if ((uint8_t)(a - 0x4C) < 0x20)
            c |= 4;
        if (m->y < 0x38)
            c |= 2;
        if ((uint8_t)(m->y - 0x38) < 0x18)
            c |= 1;
        *other = 0;
        return (t_think + (second ? 0x2C : 0x35))[t_think[0x20 + c]] & 0xFE;
    }
    c = t_think[random_get() & 0x1F];
    if (h == (second ? 3 : 0)) {
        if (c < 3)
            c = c ? 3 : 4;
        else if (c == 6 || c == 7 || c > 8)
            c = 5;
    }
    keys = t_think + (second ? 0x35 : 0x2C);
    v = keys[c];
    *other = alone(m, v);
    if (*other)
        match.shoot_wait = 1;
    return v & 0xFE;
}

/* `keys` lead round the man who is in the way. */
static uint8_t past(const man_t *o, uint8_t keys)
{
    uint8_t y = match.y >> 8;

    if (y >= o->y) {
        keys &= ~0x04;
        if (y < 0x80)
            return keys;
    } else {
        keys &= ~0x02;
        if (y >= 0x20)
            return keys;
    }
    match.shoot_wait = 1;
    return 0xFF;
}

static uint8_t with_ball(man_t *m)
{
    uint8_t second = m->id & 0x80, v, a, c, other;
    const man_t *o;
    uint16_t away, close;

    if (--match.shoot_wait == 0) {
        match.shoot_wait = (random_get() & 0x1F) + 1;
        v = way_random(m, &other);
        if (!other || --match.think_wait == 0) {
            match.think_wait = 0x10;
            if (!(match.zone & 2)) {
                if (v & 0x02)
                    return v;
                c = 6;
                v |= 0xE7;
                if (v != 0xFF)
                    c = v & 0x10 ? 5 : 7;
            } else {
                if (v & 0x04)
                    return v;
                c = 2;
                v |= 0xE7;
                if (v != 0xFF)
                    c = v & 0x10 ? 3 : 1;
            }
            m->dir = c;
            return 0xFE;
        }
    }
    if (!second) {
        o = &match.men[match.chosen_man[1]];
        away = o->x;
        close = m->x;
        v = 0xF7;
    } else {
        o = &match.men[match.chosen_man[0]];
        away = m->x;
        close = o->x;
        v = 0xEF;
    }
    /* far - 4 - near, and each borrow counts */
    a = away < 4;
    away -= 4;
    if (away < close || (uint16_t)(away - close) < a)
        return v;
    away -= close + a;
    if (away >= 0x20) {
        if (away - 0x20 >= 0x44)
            return v;
        return past(o, v);
    }
    a = m->y - o->y;
    if (m->y < o->y)
        a = 0 - a;
    m->dir = a & 0x80 ? 4 : 0;
    a <<= 1;
    if (away >= a)
        return past(o, 0xFF);
    return second ? 0xEF : 0xF7;
}

/* The way to the ball, beside the man who has it. */
static uint8_t to_man(const man_t *o, man_t *m)
{
    return steer(m, match.x & 0xFFFE, o->y);
}

static uint8_t to_ahead(man_t *m)
{
    uint16_t x = match.aside;

    if (x) {
        x += x & 0x8000 ? 2 : 0xFFFE;
        x &= 0xFFFE;
        match.aside = x;
    }
    x += match.next_x;
    return steer(m, x & 0xFFFE, match.next_y);
}

static uint8_t dodge(man_t *m, uint8_t dir, uint16_t aside)
{
    m->dir = dir;
    m->flags |= MAN_AVOID;
    match.aside = aside;
    m->avoid = (random_get() & 7) + 6;
    return home(m, m->id);
}

/* The other team has the ball. */
static uint8_t against(man_t *m)
{
    uint8_t second = m->id & 0x80, y = match.y >> 8, v, a;
    const man_t *o = &match.men[match.chosen_man[second ? 0 : 1]];
    uint16_t away;

    if (!second) {
        away = o->x + 4;
        if (away < m->x) {
            if (m->id >= 3)
                return (match.x >> 8) != 3 ? 0xF7 : home(m, 4);
            return y < 0x46 ? steer(m, 0x0040, 0x28) : home(m, 4);      /* a fault: it does not go to the lower corner */
        }
        away -= m->x;
    } else {
        away = o->x - 4;
        if (m->x < away) {
            if (m->id >= 0x83)
                return (match.x >> 8) ? 0xEF : home(m, 0xFC);
            return y < 0x46 ? steer(m, 0x03C0, 0x28) : home(m, 0xFC);   /* the same fault */
        }
        away = m->x - away;
    }
    if (away >= match.near_far)
        return to_ahead(m);
    if (away < 0x0A)
        return second ? dodge(m, 4, 0x0030) : dodge(m, 0, 0xFFD0);
    m->flags &= ~MAN_STOP;
    if (!second) {
        a = (o->dir + 1) & 7;
        if (a < 3)
            return to_ahead(m);
        v = to_man(o, m) | 0x08;
        away = o->x - m->x;
        return away >= match.near_close ? v : v & 0xEF;
    }
    a = o->dir - 3;
    if (o->dir >= 3 && a < 3)
        return to_ahead(m);
    v = to_man(o, m) | 0x10;
    away = m->x - o->x;
    return away >= match.near_close ? v : v & 0xF7;
}

uint8_t think(man_t *m)
{
    uint8_t v;

    if (match.holder == m->id)
        return with_ball(m);
    if (match.holder != NOBODY)
        return against(m);
    if (match.chosen[TEAM(m->id)] != m->id) {
        if (match.last == m->id)
            m->wait = 0;
        v = steer(m, match.x & 0xFFFE, match.y >> 8);
    } else
        v = steer(m, match.next_x & 0xFFFE, match.next_y);
    if (v != 0xFF)
        return v;
    v = match.dull;
    if (!v) {
        if (match.next_x != match.x)
            return 0xFF;
        v = 4;
    }
    m->avoid = v;
    m->dir = (m->dir + 1) & 7;
    m->flags |= MAN_AVOID;
    return 0xFF;
}
