/* The keys and joysticks of both players. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"

/* 13 controls: left, right, down, up, kick and the joystick for each player, then the pause.
 * A name is a character, 0 for CAPS SHIFT, 1 for SPACE, 2 for ENTER and 3 for SYMBOL SHIFT. */
#define ORIG_KEYS    0x670D     /* 14 names, then 14 pairs of a row of the port and a mask */
#define CONTROLS     13
#define STICK        5
#define PAUSE        12

#define TEXT_KEY_CAPS  0x5C42
#define TEXT_KEY_SPACE 0x5C46
#define TEXT_KEY_SYM   0x5C44
#define PICTURE_ENTER  0x65FC
#define TEXT_PLAYER1 0x718C
#define TEXT_PLAYER2 0x7196
#define WORDS        0x71A0     /* 5 bytes each: left, right, down, up, kick */
#define STICKS       0x7021     /* 18 bytes each */
#define TEXT_THIS    0x6877
#define TEXT_BACK    0x6893
#define TEXT_MOVE    0x68D0
#define TEXT_USING   0x67EB
#define TEXT_ON_STICK 0x6AE4
#define TEXT_ON_KEYS 0x6B30
#define TEXT_CHANGING 0x6965
#define TEXT_PAUSE   0x6C8D
#define TEXT_AND     0x6CA2
#define NUMBERS      0x65DC     /* the small 1 and 2 in the pictures, two sizes of each */
#define TEXT_ENTER   0x6AA8
#define TEXT_SELECT_KEYBOARD 0x6AAB
#define TEXT_SELECT_STICK    0x6AB5
#define PLACES_CONTROLS 0x70BF
#define ARROWS       0x660C     /* left, right, down, up */
#define PICTURES     0x662C     /* 16x16 each */
#define KEY_NAMES    0x6E34     /* 4 rows of 10 */

uint8_t control_names[14];
static uint8_t *cn = control_names;

void controls_first(void)
{
    orig_copy(control_names, ORIG_KEYS, 14);
    orig_copy(key_ports, ORIG_KEYS + 14, 28);
}

/* The keys and joysticks that the rules' players get. */
void controls_take(void)
{
    uint8_t p, v;

    for (p = 0; p != 2; ++p) {
        v = cn[p ? 11 : STICK];
        game.control[p] = v & 0x80 ? 8 + p : v & 7;
        if (game.name[p] & 0x80)
            game.control[p] = 10;
    }
}

static void key_name(uint8_t c)
{
    if (c >= 0x20) {
        text_put(c);
        return;
    }
    text_x -= 3;
    if (c == 2) {
        picture_orig(PICTURE_ENTER, text_x - 2, text_y);
        picture_orig(PICTURE_ENTER + 8, text_x + 6, text_y);
        return;
    }
    text_say(c == 0 ? TEXT_KEY_CAPS : c == 1 ? TEXT_KEY_SPACE : TEXT_KEY_SYM);
}

/* The table at the bottom: one line for each player. */
void controls_show(void)
{
    uint8_t p, n, first, x;

    for (p = 0; p != 2; ++p) {
        first = p ? 6 : 0;
        text_at(0x10, p ? 0xB8 : 0xB0);
        right_clear();
        text_say(p ? TEXT_PLAYER2 : TEXT_PLAYER1);
        if (cn[first + STICK] & 0x80) {
            for (n = 0, x = 0x58; n != 5; ++n, x += 0x18) {
                text_x = x;
                key_name(cn[first + n]);
            }
        } else {
            text_x += 0x1A;
            text_say(STICKS + 18 * (cn[first + STICK] & 7));
        }
        text_at(0xE1, p ? 0xB8 : 0xB0);
        text_ink = 0x44;
        key_name(cn[PAUSE + p]);
    }
}

void controls_swap(void)
{
    uint8_t n, v;

    for (n = 0; n != 6; ++n) {
        v = cn[n];
        cn[n] = cn[n + 6];
        cn[n + 6] = v;
    }
    for (n = 0; n != 12; ++n) {
        v = key_ports[n];
        key_ports[n] = key_ports[n + 12];
        key_ports[n + 12] = v;
    }
}

static uint8_t player_of(uint8_t n) { return n >= 6; }
static uint8_t kind_of(uint8_t n) { return n >= 6 ? n - 6 : n; }

static void title(uint8_t n, uint8_t changing)
{
    uint8_t k = kind_of(n), p = player_of(n);

    text_at(0x10, 0x04);
    right_clear();
    if (changing) {
        text_say(TEXT_CHANGING);
    }
    if (n == PAUSE) {
        text_say(TEXT_PAUSE);
        key_name(cn[12]);
        text_say(TEXT_AND);
        key_name(cn[13]);
        return;
    }
    text_say(p ? TEXT_PLAYER2 : TEXT_PLAYER1);
    text_put(':');
    if (!(cn[p ? 11 : STICK] & 0x80)) {
        text_say(TEXT_ON_STICK);
        return;
    }
    if (k == STICK) {
        text_say(TEXT_ON_KEYS);
        return;
    }
    if (k != 4)
        text_say(TEXT_MOVE);
    else
        text_put(' ');
    text_say(WORDS + 5 * k);
    text_say(TEXT_USING);
    key_name(cn[n]);
}

static void pictures(void)
{
    uint8_t p, n, x;

    for (p = 0; p != 2; ++p)
        for (n = 0; n != 6; ++n) {
            x = 0x10 + p * 0x68 + n * 0x10;
            text_ink = p ? 0x46 : 0x47;
            picture16(PICTURES + 32 * n, x, 0x10);
        }
    for (p = 0; p != 2; ++p) {
        text_ink = p ? 0x46 : 0x47;
        for (n = 0; n != 6; ++n) {
            x = 0x14 + p * 0x68 + n * 0x10;
            if (n < 4)
                picture_orig(NUMBERS + 16 * p, x, 0x14);
            else
                picture_orig(NUMBERS + 16 * p + 8, x + 4, 0x10);
        }
    }
    text_ink = 0x44;
    picture16(PICTURES + 6 * 32, 0xE0, 0x10);
}

void picture16(uint16_t from, uint8_t x, uint8_t y)
{
    uint8_t line, two[2];

    for (line = 0; line != 16; ++line) {
        orig_copy(two, from + 2 * line, 2);
        line_put(x, y + line, two[0]);
        line_put(x + 8, y + line, two[1]);
    }
}

#define CAP       0x28          /* black on light blue */
#define CAP_ON    0x78          /* black on white */
#define TEXT_FLASHING 0x69FE    /* "= Select flashing key", with its place */

/* A key as a cap: two cells with its name. */
static void cap_put(uint8_t row, uint8_t column, uint8_t ink)
{
    uint8_t v = orig_get(KEY_NAMES + 10 * row + column), x = column * 3 + (row == 1) + 2 * (row == 2), y = 12 + 2 * row;

    text_ink = ink;
    text_at((uint8_t)(x << 3) + 5, (uint8_t)(y << 3) + 1);
    key_name(v);
    attr_put(x, y, ink);
    attr_put(x + 1, y, ink);
}

static void code_line(uint8_t x, uint8_t y, uint8_t icon, uint16_t arrow)
{
    text_at(x, y);
    text_ink = 0x47;
    code2(0x01, icon);
    text_ink = 0x46;
    text_put('=');
    text_x += 12;
    picture_orig(arrow, text_x, text_y);
}

/* The keyboard: SYMBOL SHIFT goes down, SPACE goes right, ENTER takes the key. */
static uint8_t key_pick(void)
{
    static uint8_t row, column;
    uint8_t r, c, key;

    lines_clear(0x28, 0xA0 - 0x28);
    text_say(TEXT_FLASHING);
    code_line(0x20, 0x40, 0, ARROWS + 16);
    code_line(0x90, 0x40, 1, ARROWS + 8);
    for (r = 0; r != 4; ++r)
        for (c = 0; c != 10; ++c)
            cap_put(r, c, CAP);
    for (;;) {
        cap_put(row, column, CAP_ON);
        cap_put(row, column, CAP_ON);
        do {
            key = key_get(WANT_ENTER | WANT_SPACE | WANT_SYM);
        } while (!key);
        cap_put(row, column, CAP);
        cap_put(row, column, CAP);
        if (key == KEY_ENTER)
            return row * 10 + column;
        if (key == KEY_SPACE)
            column = column == 9 ? 0 : column + 1;
        else
            row = (row + 1) & 3;
    }
}

/* The port and the mask of a key: rows of five that go out from the middle. */
static void key_store(uint8_t slot, uint8_t k)
{
    /* the half rows from the top: 1-5 and 0-6, Q-T and P-Y, A-G and ENTER-H, CAPS-V and SPACE-B */
    static const uint8_t rows_all[8] = { 0xF7, 0xEF, 0xFB, 0xDF, 0xFD, 0xBF, 0xFE, 0x7F };
    const uint8_t *rows = rows_all;
    uint8_t r = k / 10, c = k % 10, v = orig_get(KEY_NAMES + k);

    cn[slot] = v;
    key_ports[2 * slot] = rows[2 * r + (c >= 5)];
    c = c < 5 ? c : 9 - c;
    key_ports[2 * slot + 1] = (uint8_t)~(1 << c);
}

static void stick_pick(uint8_t slot)
{
    uint8_t n = cn[slot] & 7, k, key;

    for (;;) {
        lines_clear(0x5A, 70);
        text_ink = 0x44;
        for (k = 0; k != 8; ++k) {
            text_at(k & 1 ? 0x84 : 0x0C, 0x62 + (k >> 1) * 14);
            text_say(STICKS + 18 * k);
        }
        text_ink = 0x47;
        for (k = 0; k != 8; ++k)
            if (k == n)
                choice_box(k & 1 ? 0x84 : 0x0C, 0x62 + (k >> 1) * 14);
        do {
            key = key_get(WANT_ENTER | WANT_SPACE);
        } while (!key);
        if (key == KEY_ENTER)
            break;
        n = (n + 1) & 7;
    }
    cn[slot] = n;
}

/* The line under a word. */
void choice_box(uint8_t x, uint8_t y)
{
    uint8_t n;

    for (n = 0; n != 13; ++n)
        line_put(x + 8 * n, y + 9, 0xFF);
}

static void page(uint8_t n)
{
    uint8_t stick = cn[player_of(n) ? 11 : STICK];

    screen_clear();
    pictures();
    dots(0x24);
    dots(0x58);
    dots(0xA0);
    text_at(0x10, 0x3C);
    if (n != PAUSE && kind_of(n) != STICK && !(stick & 0x80)) {
        text_say(TEXT_ENTER);
        text_say(TEXT_SELECT_KEYBOARD);
    } else if (kind_of(n) == STICK && n != PAUSE) {
        text_say(TEXT_ENTER);
        text_say(TEXT_SELECT_STICK);
    } else
        text_say(TEXT_THIS);
    text_at(0x10, 0x48);
    text_say(TEXT_BACK);
    keys_line();
    controls_show();
    choice_open(PLACES_CONTROLS, 1);
    choice_on(n);
    title(n, 0);
    /* what the control is now */
    if (n == PAUSE)
        return;
    text_ink = 0x47;
    if (!(stick & 0x80)) {
        picture16(PICTURES + 5 * 32, 0x48, 0x60);
        text_at(0x10, 0x84);
        text_say(STICKS + 18 * (stick & 7));
    } else if (kind_of(n) != STICK) {
        text_ink = 0x78;
        text_at(0x15, 0x71);
        key_name(cn[n]);
        attr_put(2, 14, 0x78);
        attr_put(3, 14, 0x78);
    }
}

void controls_menu(void)
{
    uint8_t n = 0, key, p;

    for (;;) {
        page(n);
        do {
            key = key_get(WANT_ENTER | WANT_SPACE);
            if (keys_row(0) & 1)
                return;
        } while (!key);
        if (key == KEY_SPACE) {
            if (++n == CONTROLS)
                n = 0;
            continue;
        }
        p = player_of(n) ? 11 : STICK;
        if (n == PAUSE) {
            title(n, 1);
            key_store(12, key_pick());
            title(n, 1);
            key_store(13, key_pick());
        } else if (kind_of(n) == STICK)
            stick_pick(n);
        else if (!(cn[p] & 0x80))
            cn[p] |= 0x80;
        else {
            title(n, 1);
            key_store(n, key_pick());
        }
        keys_up();
    }
}
