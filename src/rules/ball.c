/* The ball: how it goes, where it ends, and which part of the pitch it is in. */
#include "inside.h"

void ball_stop(void)
{
    match.z = match.vx = match.vy = match.vz = 0;
}

/* The men get other places. 0 to 31: the ball's part of the pitch. From 32 on: a kick-off,
 * a corner and so on. */
void plan_set(uint8_t n)
{
    uint8_t mirror = 0;
    uint16_t a, b;

    if (n < 0x20) {
        if (n >= 0x10) {
            n = t_places[n - 0x10];
            mirror = 0xFF;
        }
        a = 0xA244 - ORIG_PLACES + 7 * n;
        b = 0xA2B4 - ORIG_PLACES + 7 * n;
    } else {
        n -= 0x20;
        mirror = n & 1 ? 0xFF : 0;
        n >>= 1;
        a = 0xA324 - ORIG_PLACES + 7 * n;
        b = 0xA35C - ORIG_PLACES + 7 * n;
    }
    match.mirror = mirror;
    match.plan[mirror ? 1 : 0] = a;
    match.plan[mirror ? 0 : 1] = b;
}

/* Seven parts of eight. A little below 0 is 0. */
static uint16_t slower(uint16_t v, uint8_t fault)
{
    uint16_t half = HALVE(v), more = HALVE(half);

    v = half + more;
    if (fault)                  /* the original loses the high byte here, for the speed in y */
        more = (more & 0xFF00) | (uint8_t)((uint8_t)more >> 1 | (more & 0x80));
    else
        more = HALVE(more);
    v += more;
    if (v >= 0xFFC0)
        v = 0;
    return v;
}

static void ball_out(uint8_t place)
{
    match.place = place;
    if (match.holder != NOBODY)
        match.nearest[TEAM((uint8_t)(match.holder + 1))] = 0;
    sound_play(SOUND_WHISTLE);
    match.clock_on = 0;
    match.holder = NOBODY;
    match.dead = 0xFF;
    match.out_x = match.x;
    match.out_y = match.y >> 8;
}

/* In play: is it out, in a goal, or does it hit the frame? x and y are the new place. The
 * place that counts afterwards is the old one, with a fault in the part of the line. */
static uint8_t in_play(uint16_t *x, uint16_t *y)
{
    uint8_t line = *y >> 8, right = (match.x >> 9) & 1, high = match.z >> 8, n, busy;
    uint16_t to_end;

    if (line < 0x0F || line >= 0x90)
        ball_out(OUT_SIDE);
    else {
        to_end = *x & 0x0200 ? 0x03FE - *x : *x;
        if (to_end >= (uint8_t)(0x9F - line))
            return 0;
        if (line < 0x32 || line >= 0x58)
            ball_out(OUT_END);
        else if (line < 0x38 || line >= 0x52 || high >= 0x1E) {
            /* the frame */
            busy = match.busy;
            sound_play(SOUND_KICK);
            if (((uint8_t)match.vx & 0xE0) | (match.vx >> 8))
                match.vx = NEGATE(match.vx);
            else
                match.vx = right ? 0xFE40 : 0x01C0;
            match.holder = NOBODY;
            *x = match.x;
            *y = (match.y & 0xFF00) | (busy ? *y & 0xFF : 0xF9);
            return 0;
        } else {
            for (n = right ? 1 : 9; n != (right ? 8 : 16); ++n)
                match.men[n].flags |= MAN_ARMS;
            match.taker = (uint8_t)(right << 7) | (uint8_t)((match.x >> 8 & 1) << 6) | (uint8_t)((match.x >> 8) >> 2 & 0x3F) | 1;
            plan_set(0x26);
            goal_scored(right);
            ball_out(IN_GOAL);
        }
    }
    *x = match.x;
    *y = (match.y & 0xFF00) | 0xE9;
    return 1;
}

/* Does it lie still, or is it at the edge of all? */
static uint8_t ended(uint16_t x, uint16_t *y)
{
    uint8_t line = *y >> 8, h = x >> 8, a = (uint8_t)x;

    if (line >= 0x98) {
        if (line < 0xC0)
            return 1;
        *y &= 0x00FF;
    }
    if (h == 0 || h > 2) {
        if (h)
            a = 0 - a - 2;
        if (a < 4)
            return 1;
    }
    if ((match.vx >> 8) | (match.vy >> 8) | (match.z >> 8))
        return 0;
    a = match.vz >> 8;
    return (uint8_t)(a + (a & 1)) == 0;
}

static uint8_t went_far(void)
{
    uint16_t away = match.out_x - match.x;

    if (match.out_x < match.x)
        away = NEGATE(away);
    return away >= 0x90;
}

/* The other team gets the ball. */
static void take_from(uint8_t kind)
{
    match.taker = ~match.last;
    match.place = PLAY;
    if (kind != KICK_OFF)
        kick_set(kind);
}

static void at_side(uint16_t *x, uint16_t *y)
{
    if (!ended(*x, y) && !went_far())
        return;
    take_from(KICK_THROW);
    ball_stop();
    *x = match.out_x;
    if (match.out_y >= 0x40) {
        *y = 0x8F06;
        match.taker_frame = 0x46;
    } else {
        *y = 0x0F06;
        match.taker_frame = 0x42;
    }
}

/* A corner or a kick from the goal. */
static void at_end(uint16_t *x, uint16_t *y)
{
    uint8_t right = (match.out_x >> 9) & 1, plan, frame, corner;
    uint16_t in;

    if (!ended(*x, y) && !went_far())
        return;
    ball_stop();
    corner = !(((right << 7) ^ match.last) & 0x80);
    take_from(match.out_y < 0x40 ? (corner ? KICK_CORNER_TOP : KICK_GOAL) : (corner ? KICK_CORNER_LOW : KICK_GOAL));
    if (match.out_y < 0x40) {
        plan = corner ? 0x2E : 0x2A;
        *y = corner ? 0x0F42 : 0x2840;
        in = corner ? 0x0091 : 0x0094;
        frame = corner ? 0x42 : 0x44;
    } else {
        plan = corner ? 0x2C : 0x28;
        *y = corner ? 0x8F47 : 0x6840;
        in = corner ? 0x0010 : 0x0064;
        frame = corner ? 0x45 : 0x44;
    }
    if (right) {
        in = 0x03FE - in;
        frame = (uint8_t)*y;
        ++plan;
    }
    match.taker_frame = frame;
    *x = in;
    plan_set(plan);
}

static void net_stop(void)
{
    match.vz = match.vx = match.vy = 0;
}

/* The net holds the ball. When it lies still, the men go back for a kick-off. */
static void in_net(uint16_t *x, uint16_t *y)
{
    uint8_t line = *y >> 8, low = (uint8_t)*x, end, a;

    if (line < 0x38) {
        *y = 0x3800 | (uint8_t)*y;
        net_stop();
    } else if (line >= 0x53) {
        *y = 0x5200 | (uint8_t)*y;
        net_stop();
    }
    end = 0x93 - (uint8_t)(*y >> 8);
    if (*x & 0x0200) {
        a = 0 - low - 2;
        if (a < end) {
            low = 0 - end - 2;
            net_stop();
        }
    } else if (low < end) {
        low = end;
        net_stop();
    }
    *x = (*x & 0xFF00) | low;
    if ((match.vx >> 8) | (match.z >> 8) | (match.vy >> 8))
        return;
    if ((uint8_t)match.vz & 0xF0)
        return;
    a = match.vz >> 8;
    if ((uint8_t)(a + (a >> 7)))
        return;
    ball_stop();
    match.taker = ~match.last;
    match.place = IN_NET;
    plan_set(0x22);
    match.goal_wait = 0x60;
    match.goal = 0x70;
    *x = match.x;
    *y = match.y;
}

static void check(uint16_t *x, uint16_t *y)
{
    switch (match.place) {
    case PLAY: in_play(x, y); break;
    case OUT_SIDE: at_side(x, y); break;
    case OUT_END: at_end(x, y); break;
    case IN_GOAL: in_net(x, y); break;
    }
}

void ball_at(man_t *m)
{
    uint16_t x = m->x + SIGNED(t_ball[32 + (m->dir & 7)]);
    uint16_t y = (uint16_t)(uint8_t)(m->y + t_ball[40 + (m->dir & 7)]) << 8;

    check(&x, &y);
    match.x = x;
    match.y = y;
}

void ball_kick(man_t *m)
{
    const uint8_t *give = t_ball + ((m->dir & 7) << 1);

    match.slide = 0x38;
    match.holder = NOBODY;
    match.gravity = 0x0D;
    match.vx = (uint16_t)(give[0] | (uint16_t)give[1] << 8);
    match.vy = (uint16_t)(give[16] | (uint16_t)give[17] << 8);
    if (!(m->frame & 0x40))
        match.vz = 0x01C0;
}

static void ball_free(void)
{
    uint8_t high = match.z >> 8;
    uint16_t x, y, low;

    low = (uint16_t)(match.x << 8 | match.x_part);
    low += match.vx;
    /* x has 24 bits: a carry goes into the high byte */
    x = (uint16_t)(((uint8_t)(match.x >> 8) + (match.vx & 0x8000 ? 0xFF : 0) + (low < match.vx)) << 8) | (low >> 8);
    match.x_part = (uint8_t)low;
    y = match.y + match.vy;
    if (!high && !match.slide) {
        match.vx = slower(match.vx, 0);
        match.vy = slower(match.vy, 1);
    }
    check(&x, &y);
    match.x = x;
    match.y = y;
    match.z += match.vz;
    if (match.z & 0x8000) {
        match.z = NEGATE(match.z);
        low = NEGATE(match.vz);
        match.vz = low >> 1;
        if (match.vz + (low & 1) > 0x4E)
            sound_play(SOUND_KICK);
    }
    if (match.z)
        match.vz -= match.gravity;
}

static void scroll_move(uint8_t held)
{
    uint8_t a = (uint8_t)(match.x - match.scroll), left = 0x64, right = 0x9C;

    if (!held && !match.scrolls) {
        left = 0x58;
        right = 0xA8;
    }
    match.scrolled = 0;
    match.scrolls = 1;
    if (a < left) {
        if (!match.scroll)
            return;
        match.scroll -= 2;
    } else if (a >= right) {
        if (match.scroll >> 8 == 3)
            return;
        match.scroll += 2;
    } else {
        match.scrolls = 0;
        return;
    }
    match.scrolled = 1;
}

/* Where the ball will come down, or stop. */
static void ball_ahead(void)
{
    uint8_t low = match.x_part, n, sign = match.vx & 0x8000 ? 0xFF : 0, a;
    uint16_t x = match.x, y = match.y, z = match.z, vz = match.vz, add;
    uint8_t part = (uint8_t)match.vx;
    uint16_t whole = (uint16_t)(sign << 8) | (match.vx >> 8);

    if (z >> 8) {
        if (!(uint8_t)match.gravity)
            goto here;
        for (;;) {
            z += vz;
            if (z & 0x8000)
                break;
            vz -= match.gravity;
            y += match.vy;
            low += part;
            x += whole + (low < part);
        }
    } else {
        if ((!match.vx && !match.vy) || !match.slide)
            goto here;
        for (n = match.slide; n; --n) {
            low += part;
            add = whole + (low < part);
            x += add;
            y += match.vy;
        }
    }
    match.next_x = (x >> 8) & 0xF0 ? 0 : x;
    a = (uint8_t)(y >> 8) - 0x10;
    if (a >= 0xB0)
        a = 0;
    a += 0x10;
    match.next_y = a < 0x91 ? a : 0x90;
    return;
here:
    match.next_x = match.x;
    match.next_y = match.y >> 8;
}

static void zone_check(void)
{
    uint8_t y = match.y >> 8, zone;

    if (match.taker)
        return;
    y = y < 0x10 ? 0 : y - 0x10;
    if (y >= 0x80)
        y = 0x7F;
    zone = (uint8_t)((uint8_t)(match.x >> 5) & 0x1C) | (y >> 5);
    if (zone == match.zone)
        return;
    match.zone = zone;
    plan_set(zone);
}

void ball_move(void)
{
    uint8_t held;

    if (match.deaf)
        --match.deaf;
    held = match.holder != NOBODY;
    if (!held)
        ball_free();
    scroll_move(held);
    zone_check();
    ball_ahead();
    if (match.slide)
        --match.slide;
}
