/* The names of the teams. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"

#define TEXT_NAMES   0x62F4
#define TEXT_FOOT    0x6324
#define TEXT_TYPE    0x641E
#define PLACES_NAMES 0x5B7F
#define DEFAULTS     0x6573     /* two names of 14 bytes, for a name that is empty */
#define BLINK        12         /* frames */
#define NAME_MOST    13

static uint8_t now, seen;

static uint8_t length(const uint8_t *s)
{
    uint8_t n = 0;

    while (!(*s++ & 0x80))
        ++n;
    return n;
}

static void name_at(uint8_t n)
{
    text_at(0x62, 0x11 + (uint8_t)(n << 4));
}

static void name_xor(uint8_t n, uint8_t ink)
{
    uint8_t k;

    name_at(n);
    text_ink = ink;
    for (k = 14; k; --k)
        text_put(' ');
    name_at(n);
    text_mine(name_of(n));
}

static uint8_t name_ink(uint8_t n)
{
    return n > players_n ? 0x57 : 0x4F;
}

static void turn(uint8_t ink)
{
    seen ^= 1;
    name_xor(now, ink);
}

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static const uint8_t keys_all[41] = " zxcvasdfgqwert1234509876poiuy\rlkjh  mnb";
static const uint8_t *keys_first = keys_all;

/* A key as a character: small letters, or large ones with CAPS SHIFT. 12: delete, 13: enter,
 * 7: clear. 0: none, or more than one. */
static uint8_t key_char(void)
{
    const uint8_t *k = keys_first;
    uint8_t row, bit, v, c = 0, caps = keys_row(0) & 1;

    for (row = 0; row != 8; ++row) {
        v = keys_row(row);
        for (bit = 5; bit; --bit, v >>= 1, ++k) {
            if (!(v & 1) || (row == 0 && bit == 5) || (row == 7 && bit == 4))
                continue;
            if (c)
                return 0;
            c = *k;
        }
    }
    if (caps && c >= 'a')
        return c - 32;
    if (caps && c == '0')
        return 12;
    if (caps && c == '1')
        return 7;
    return c;
}

/* The two parts of the cursor, after the name or on its last letter. */
static void cursor(void)
{
    uint8_t x = text_x, y = text_y, n = length(name_of(now));

    text_x = 0x62 + 6 * n + (n == NAME_MOST || !(name_of(now)[n] & 0x7F) ? 0 : 6);
    text_y = 0x10 + (uint8_t)(now << 4);
    text_put(0x7C);
    text_x -= 6;
    text_y += 2;
    text_put(0x7B);
    text_at(x, y);
}

static void name_edit(void)
{
    uint8_t c, last = 13, wait = BLINK, on = 0, n;
    uint8_t *s = name_of(now);
    static uint8_t which;

    if (!seen)
        turn(name_ink(now));
    lines_clear(0x90, 48);
    text_say(TEXT_TYPE);
    name_at(now);
    text_ink = 0x47;
    for (c = 14; c; --c)
        text_put(' ');
    for (;;) {
        screen_show();
        frame_wait();
        if (!--wait) {
            wait = BLINK;
            on ^= 1;
            cursor();
        }
        c = key_char();
        if (c == last)
            continue;
        last = c;
        if (!c)
            continue;
        if (on) {
            cursor();
            on = 0;
        }
        name_xor(now, 0x47);
        n = length(s);
        if (c == 13)
            break;
        if (c == 12) {
            if (n)
                s[n - 1] |= 0x80;
            else
                s[0] = 0x80;
        } else if (c == 7)
            s[0] = 0x80;
        else if (!(s[n] & 0x7F))
            s[n] = c | 0x80;
        else if (n != NAME_MOST - 1) {
            s[n] &= 0x7F;
            s[n + 1] = c | 0x80;
        }
        name_xor(now, 0x47);
    }
    /* a name with nothing in it gets one of two */
    for (n = 0; (s[n] & 0x7F) <= ' ' && !(s[n] & 0x80); ++n)
        ;
    if ((s[n] & 0x7F) <= ' ') {
        orig_copy(s, DEFAULTS + (which ? 14 : 0), 14);
        which ^= 1;
    }
    name_xor(now, name_ink(now));
    seen = 1;
}

static void foot(void)
{
    lines_clear(0x90, 48);
    text_say(TEXT_FOOT);
    dots(0x8F);
    dots(0xBF);
}

void names_menu(void)
{
    uint8_t n, key, wait = BLINK;

    screen_clear();
    text_say(TEXT_NAMES);
    for (n = 0; n != 8; ++n)
        name_xor(n, name_ink(n));
    choice_open(PLACES_NAMES, 0);
    foot();
    now = 0;
    seen = 1;
    choice_on(now);
    for (;;) {
        key = key_get(WANT_ENTER | WANT_SYM);
        if (keys_row(0) & 1)
            return;
        if (!--wait) {
            wait = BLINK;
            turn(name_ink(now));
        }
        if (key == KEY_ENTER) {
            name_edit();
            foot();
            keys_up();
        } else if (key == KEY_SYM) {
            if (!seen)
                turn(name_ink(now));
            choice_off(now);
            now = (now + 1) & 7;
            choice_on(now);
        }
    }
}
