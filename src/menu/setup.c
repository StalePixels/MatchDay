/* The details of a match, and the colours of the teams. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "inside.h"

#define TEXT_DETAILS  0x73AC
#define PLACES_ITEMS  0x75B9
#define TEXT_KITS     0x7636
#define KITS          0x96EE    /* 8 rows of 6 */

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static const uint16_t places_all[4] = { 0x75DF, 0x7626, 0x7607, 0x75F4 };
static const uint16_t *places = places_all;
static uint8_t *const values_all[4] = { &length_n, &skill_n, &players_n, &computer_on };
static uint8_t *const *values = values_all;
static const uint8_t most_all[4] = { 3, 3, 8, 2 };
static const uint8_t *most = most_all;

/* The word for a value turns white, or green again. */
static void value_colour(uint8_t item, uint8_t ink)
{
    uint8_t v = *values[item], column, row, n;

    switch (item) {
    case 0: column = 5 + 8 * v; row = 3; n = 2; break;
    case 1: column = v ? (v == 1 ? 11 : 22) : 4; row = 8; n = v ? 10 : 5; break;
    case 2: column = 6 + 2 * v; row = 13; n = 1; break;
    default: column = 10 + 4 * v; row = 18; n = 3;
    }
    for (; n; --n, ++column)
        attr_put(column & 31, row, ink);
}

/* The arrows under the values, with the key at the one that is chosen. A second call takes
 * them away. */
static void values_show(uint8_t item)
{
    choice_open(places[item], 1);
    choice_on(*values[item]);
}

void details_menu(void)
{
    uint8_t n = 0, item = 0, key;

    screen_clear();
    text_say(TEXT_DETAILS);
    dots(0xA8);
    dots(0xBF);
    for (n = 0; n != 4; ++n)
        value_colour(n, 0x47);
    choice_open(PLACES_ITEMS, 0);
    for (;;) {
        choice_reuse(PLACES_ITEMS, 0);
        choice_on(item);
        choice_line(0x47);
        values_show(item);
        for (;;) {
            key = key_get(WANT_SPACE | WANT_SYM);
            if (keys_row(0) & 1)
                return;
            if (key == KEY_SYM)
                break;
            if (key != KEY_SPACE)
                continue;
            if (item == 3)
                values_show(item);      /* the original draws both arrows again */
            else
                choice_off(*values[item]);
            value_colour(item, 0x44);
            if (++*values[item] == most[item])
                *values[item] = 0;
            if (item == 3)
                values_show(item);
            else
                choice_on(*values[item]);
            value_colour(item, 0x47);
        }
        values_show(item);
        choice_reuse(PLACES_ITEMS, 0);
        choice_off(item);
        choice_line(0x44);
        item = (item + 1) & 3;
    }
}

void kits_menu(void)
{
    static uint8_t row;
    uint8_t key;

    for (;;) {
        screen_clear();
        text_say(TEXT_KITS);
        screen_show();
        FAR_VIEW(view_kits);
        for (;;) {
            key = key_get(WANT_SPACE | WANT_SYM);
            if (keys_row(0) & 1) {
                FAR_VIEW(view_off);
                screen_mark(1);
                return;
            }
            if (key == KEY_SYM) {
                row = (row + 1) & 7;
                orig_copy(kits, KITS + 6 * row, 6);
                FAR_VIEW(view_kits);
            } else if (key == KEY_SPACE) {
                kits[6] = (kits[6] + 1) & 7;
                border_set(kits[6]);
            }
        }
    }
}
