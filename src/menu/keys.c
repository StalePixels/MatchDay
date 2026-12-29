/* The keys of the menus. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"

#define AGAIN_FIRST 20          /* frames until a key that stays down comes again */
#define AGAIN_NEXT  10

static uint8_t last, wait;

uint8_t any_key(void)
{
    uint8_t row, v = 0;

    for (row = 0; row != 8; ++row)
        v |= keys_row(row);
    return v;
}

void keys_up(void)
{
    do {
        screen_show();
        frame_wait();
    } while (any_key());
}

/* A key counts only when it is the one key that is down. */
uint8_t key_get(uint8_t want)
{
    uint8_t row, v, found = 0, key = KEY_NONE;

    screen_show();
    frame_wait();
    for (row = 0; row != 8; ++row) {
        v = keys_row(row);
        if (!v)
            continue;
        if (found)
            return KEY_NONE;
        found = 1;
        if (row == 6 && v == 1 && want & WANT_ENTER)
            key = KEY_ENTER;
        if (row == 7 && v == 1 && want & WANT_SPACE)
            key = KEY_SPACE;
        if (row == 7 && v == 2 && want & WANT_SYM)
            key = KEY_SYM;
    }
    if (key != last) {
        last = key;
        wait = AGAIN_FIRST;
        if (key)
            beep(key == KEY_ENTER ? 1 : key == KEY_SPACE ? 2 : 0);
        return key;
    }
    if (!key || --wait)
        return KEY_NONE;
    wait = AGAIN_NEXT;
    beep(key == KEY_ENTER ? 1 : key == KEY_SPACE ? 2 : 0);
    return key;
}
