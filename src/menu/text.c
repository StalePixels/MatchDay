/* Prints texts and small pictures to a Spectrum screen in RAM, and turns what is new there
 * into Layer 2 pixels. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "inside.h"

#define FONT        0x5CCF      /* 4 bytes for a character: 6 rows of 5 bits, then one that says "one line lower" */
#define TOKENS      0x5FDE
#define ICONS       0x5B00      /* 16 bytes each, two pictures of 8x8 */

#define COLOUR_INK   64         /* Layer 2: 8 lines for each colour */
#define COLOUR_PAPER 128
#define COLOUR_SHADE 0

uint8_t text_x, text_y, text_ink, text_ink2;
uint16_t text_kept;

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static uint8_t font_all[96 * 4], eight_all[8];
static uint8_t *font = font_all, *eight = eight_all;
static uint8_t kept_page;

static void open(void)
{
    kept_page = ZXN_READ_MMU3();
    ZXN_WRITE_MMU3(PAGE_SCREEN);
}

static void close(void)
{
    ZXN_WRITE_MMU3(kept_page);
}

static uint16_t cell_at(uint8_t column, uint8_t y)
{
    return (uint16_t)(y & 0xF8) << 2 | column;
}

static uint16_t byte_at(uint8_t column, uint8_t y)
{
    return (uint16_t)(y & 0xC0) << 5 | (uint16_t)(y & 7) << 8 | (uint8_t)((y & 0x38) << 2) | column;
}

/* The screen is open: XORs a byte, and gives its cell the colour. */
static void ink_put(uint8_t column, uint8_t y, uint8_t v, uint8_t colour)
{
    uint8_t *p;

    if (y >= 192)
        return;
    if (column > 31) {
        column &= 31;           /* over the right edge: the start of the next row of cells */
        y += 8;
    }
    if (v)
        *SP_PTR(WINDOW3 + byte_at(column, y)) ^= v;
    p = SP_PTR(WINDOW3 + SCREEN_COLOURS + cell_at(column, y));
    *p = colour;
    p[SCREEN_NEW - SCREEN_COLOURS] = 1;
}

void text_first(void)
{
    orig_copy(font, FONT, 96 * 4);
    screen_clear();
}

void text_at(uint8_t x, uint8_t y)
{
    text_x = x;
    text_y = y;
}

void text_put(uint8_t c)
{
    const uint8_t *f = font + (uint16_t)(uint8_t)(c - 0x20) * 4;
    uint8_t row, k, v = 0, bits = 0, left = 0, column = text_x >> 3, shift = text_x & 7, y = text_y;

    if (f[3] & 2)
        ++y;
    open();
    if (c == ' ') {
        /* it gives its colour to the cells at its first and its last line */
        for (row = 0; row != 2; ++row, y += 5) {
            ink_put(column, y, 0, text_ink);
            if (shift >= 3)
                ink_put(column + 1, y, 0, text_ink);
        }
        close();
        text_x += 6;
        return;
    }
    for (row = 6; row; --row, ++y) {
        for (k = 5; k; --k) {
            if (!left) {
                bits = *f++;
                left = 8;
            }
            v = v << 1 | bits >> 7;
            bits <<= 1;
            --left;
        }
        v <<= 3;
        ink_put(column, y, v >> shift, text_ink);
        if (shift >= 3)
            ink_put(column + 1, y, (uint8_t)(v << (8 - shift)), text_ink);
        v = 0;
    }
    close();
    text_x += 6;
}

void line_put(uint8_t x, uint8_t y, uint8_t v)
{
    uint8_t shift = x & 7, column = x >> 3;

    open();
    if (v >> shift)
        ink_put(column, y, v >> shift, text_ink);
    if (shift && (uint8_t)(v << (8 - shift)))
        ink_put(column + 1, y, (uint8_t)(v << (8 - shift)), text_ink);
    close();
}

/* A picture gives its colour only to the lines that have something. */
void picture_put(const uint8_t *from, uint8_t x, uint8_t y)
{
    uint8_t n;

    for (n = 8; n; --n, ++y)
        line_put(x, y, *from++);
}

void picture_orig(uint16_t from, uint8_t x, uint8_t y)
{
    orig_copy(eight, from, 8);
    picture_put(eight, x, y);
}

static const uint8_t *mine;     /* 0: the text is the original's */

static uint8_t letter(uint16_t *at)
{
    if (mine)
        return *mine++;
    return orig_get((*at)++);
}

static void say(uint16_t at)
{
    uint8_t c, v;
    uint16_t place;
    const uint8_t *kept;

    for (;;) {
        c = letter(&at);
        v = c & 0x7F;
        if (v >= 0x20) {
            text_put(v);
            if (c & 0x80)
                return;
            continue;
        }
        switch (v) {
        case 0x00:
            if (c & 0x80)
                return;
            break;
        case 0x01:                      /* a key: its two halves */
            place = ICONS + (uint16_t)letter(&at) * 16;
            picture_orig(place, text_x, text_y);
            picture_orig(place + 8, text_x + 8, text_y);
            text_x += 0x18;
            break;
        case 0x04:                      /* go on from here. A carry goes from x to y */
            v = letter(&at);
            text_y += letter(&at) + ((uint8_t)(text_x + v) < v);
            text_x += v;
            break;
        case 0x05:                      /* a word of the list */
            v = letter(&at);
            place = TOKENS + 2 * v;
            kept = mine;
            mine = 0;
            say((uint16_t)orig_get(place) | (uint16_t)orig_get(place + 1) << 8);
            mine = kept;
            break;
        case 0x0D:
            text_x = 0;
            text_y += 8;
            break;
        case 0x10:
            text_ink = letter(&at);
            break;
        case 0x11:
            text_ink = text_ink2;
            break;
        case 0x16:
            text_x = letter(&at);
            text_y = letter(&at);
            break;
        case 0x17:
            text_x += letter(&at);
        }
    }
}

void text_say(uint16_t from)
{
    mine = 0;
    say(from);
}

void text_mine(const uint8_t *s)
{
    mine = s;
    say(0);
    mine = 0;
}

void text_again(void)
{
    text_say(text_kept);
}

void lines_clear(uint8_t y, uint8_t n)
{
    uint8_t *p;

    open();
    for (; n; --n, ++y) {
        memset(SP_PTR(WINDOW3 + byte_at(0, y)), 0, 32);
        if (y & 7)
            continue;
        p = SP_PTR(WINDOW3 + SCREEN_COLOURS + cell_at(0, y));
        memset(p, 0, 32);
        memset(p + (SCREEN_NEW - SCREEN_COLOURS), 1, 32);
    }
    close();
    text_ink = 0;
}

void screen_clear(void)
{
    lines_clear(0, 192);
}

void right_clear(void)
{
    uint8_t n, column, y = text_y, first = text_x >> 3, keep = (uint8_t)~(0xFF >> (text_x & 7));
    uint8_t *p;

    open();
    for (n = 8; n; --n, ++y) {
        p = SP_PTR(WINDOW3 + byte_at(first, y));
        *p++ &= keep;
        for (column = first + 1; column < 32; ++column)
            *p++ = 0;
        for (column = first; column < 32; ++column)
            *SP_PTR(WINDOW3 + SCREEN_NEW + cell_at(column, y)) = 1;
    }
    close();
}

void dots(uint8_t y)
{
    uint8_t n;
    uint16_t at;

    text_ink = 0x47;
    open();
    for (n = 1; n != 31; ++n) {
        *SP_PTR(WINDOW3 + byte_at(n, y)) = 0xAA;
        at = cell_at(n, y);
        *SP_PTR(WINDOW3 + SCREEN_COLOURS + at) = 0x47;
        *SP_PTR(WINDOW3 + SCREEN_NEW + at) = 1;
    }
    close();
}

void attr_put(uint8_t column, uint8_t row, uint8_t v)
{
    uint16_t at = (uint16_t)row << 5 | column;

    open();
    *SP_PTR(WINDOW3 + SCREEN_COLOURS + at) = v;
    *SP_PTR(WINDOW3 + SCREEN_NEW + at) = 1;
    close();
}

uint8_t pixels_get(uint8_t x, uint8_t y)
{
    uint8_t v;

    open();
    v = *SP_PTR(WINDOW3 + byte_at(x >> 3, y));
    close();
    return v;
}

void screen_mark(uint8_t new)
{
    open();
    memset(SP_PTR(WINDOW3 + SCREEN_NEW), new, 768);
    close();
}

/* The ground behind the texts: the bands of a pitch at night. */
static uint8_t ground(uint8_t column, uint8_t row)
{
    return (((column + row) >> 2) & 1) + 1;
}

/* One cell. A letter has a colour for each line, light at the top, and a shadow. */
static void cell_show(uint8_t column, uint8_t row)
{
    uint8_t colour, y = row << 3, line, k, v, above, back, ink, shade = COLOUR_SHADE;
    uint8_t *to;
    const uint8_t *from, *left;

    colour = *SP_PTR(WINDOW3 + SCREEN_COLOURS + ((uint16_t)row << 5 | column));
    back = colour >> 3 & 7;
    back = back ? COLOUR_PAPER + back : ground(column, row);
    ink = COLOUR_INK + ((colour & 7) << 3);
    if (!(colour & 7))
        shade = back;           /* a black letter has no shadow */
    ZXN_WRITE_MMU2(SPO_PAGE_L2 + (row >> 2));
    to = SP_PTR(WINDOW2 + ((uint16_t)(y & 31) << 8 | (uint8_t)(column << 3)));
    above = 0;
    if (row) {
        above = *SP_PTR(WINDOW3 + byte_at(column, y - 1)) >> 1;
        if (column)
            above |= *SP_PTR(WINDOW3 + byte_at(column - 1, y - 1)) << 7;
    }
    from = SP_PTR(WINDOW3 + byte_at(column, y));
    left = column ? from - 1 : 0;
    for (line = 8; line; --line, ++ink) {
        v = *from;
        if (v | above) {
            for (k = 8; k; --k) {
                *to++ = v & 0x80 ? ink : above & 0x80 ? shade : back;
                v <<= 1;
                above <<= 1;
            }
            to += 256 - 8;
        } else {
            memset(to, back, 8);
            to += 256;
        }
        above = *from >> 1;
        from += 256;
        if (left) {
            above |= *left << 7;
            left += 256;
        }
    }
}

void screen_show(void)
{
    uint8_t old = ZXN_READ_MMU2(), row, column;
    uint8_t *p = SP_PTR(WINDOW3 + SCREEN_NEW);

    open();
    for (row = 0; row != 24; ++row)
        for (column = 0; column != 32; ++column, ++p)
            if (*p) {
                *p = 0;
                cell_show(column, row);
            }
    close();
    ZXN_WRITE_MMU2(old);
}
