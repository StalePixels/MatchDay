/* The cup: eight teams, quarter finals, semi finals and the final. The program plays the
 * games of two computers by itself. A draw is played again. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"

#define BOX_ROWS   0x76E4       /* rows of 15 or 7 bytes */
#define BOX_LIST   0x7777       /* 39 of them make a box for two teams */
#define ROOM_LIST  0x779E       /* a square: 6 rows, one of them 29 times, 5 more */
#define PLACES     0x77E3       /* x and y of the first team of each game */
#define BLINK      16           /* frames */
#define WINNER     7            /* after the last game */

#define HUMAN(t)   (!((t) & 0x80))
#define WON        0x40         /* he is still in */

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static uint8_t team_all[14], goals_all[14], still_all[8];
static uint8_t *team = team_all;        /* two for each game: number, 0x80 computer */
static uint8_t *goals = goals_all;
static uint8_t *still = still_all;      /* who can be drawn, or 0xFF */
static const uint8_t column_all[7] = { 0, 16, 0, 16, 0, 16, 8 }, y_all[7] = { 1, 1, 49, 49, 105, 105, 153 };
static const uint8_t *cx = column_all, *cy = y_all;
static uint8_t humans, others;
static uint8_t game_now, played, again;
static uint8_t word;

/* A team from the list, of the kind that is asked for. */
static uint8_t draw(uint8_t computer)
{
    uint8_t n, v;

    do {
        n = chance() - 1;
        v = still[n];
    } while (v == 0xFF || (v & 0x80) != computer);
    still[n] = 0xFF;
    return v;
}

/* Players and computers in turn. */
static void draw_all(uint8_t *to)
{
    while (humans || others) {
        if (humans) {
            --humans;
            *to++ = draw(0);
        }
        if (others) {
            --others;
            *to++ = draw(0x80);
        }
    }
}

/* Winners of the games from `first` on can be drawn again. */
static void winners(uint8_t first, uint8_t n)
{
    uint8_t k, v;

    humans = others = 0;
    for (k = 0; k != 8; ++k)
        still[k] = 0xFF;
    for (k = 0; k != n; ++k) {
        v = goals[2 * (first + k)] > goals[2 * (first + k) + 1] ? team[2 * (first + k)] : team[2 * (first + k) + 1];
        still[k] = v;
        if (HUMAN(v))
            ++humans;
        else
            ++others;
    }
}

static void box(uint8_t column, uint8_t y, uint8_t ink, uint16_t list, uint8_t bytes, uint8_t square)
{
    uint8_t n, k, row, lines = square ? 40 : 39, back = 0;
    static uint8_t line[15];
    const uint8_t *l = line;

    text_ink = ink;
    for (n = 0; n != lines; ++n, ++y) {
        row = orig_get(list + n - back);
        if (square && n >= 5 && n < 5 + 29)
            ++back;
        if (square && n == 5 + 29)
            row = orig_get(list + n - back);
        orig_copy(line, BOX_ROWS + row, bytes);
        for (k = 0; k != bytes; ++k)
            line_put((column + k) << 3, y, l[k]);
    }
}

static void game_print(uint8_t n)
{
    uint8_t k, x = orig_get(PLACES + 2 * n), y = orig_get(PLACES + 2 * n + 1), t, i;

    for (k = 0; k != 2; ++k, y += 16) {
        t = team[2 * n + k];
        text_ink = HUMAN(t) ? 0x4F : 0x57;
        text_at(x, y);
        for (i = 14; i; --i)
            text_put(' ');
        if (t == 0xFF) {
            text_x += 14;
            text_put(' ');
            continue;
        }
        text_at(x, y);
        text_mine(name_of(t));
        text_at(x + 14 * 6, y);
        score_print(goals[2 * n + k]);
    }
}

#define PRESS_A_KEY 9           /* a word of the list */

/* Which games come next, and "press a key". A second time takes them away. */
static void words_put(uint8_t ink)
{
    text_ink = ink;
    text_at(0xC8, 0xA0);
    code2(0x05, PRESS_A_KEY);
    text_at(0x08, 0xA0);
    code2(0x05, word);
}

static void page(void)
{
    uint8_t n, x, y, ink = game_now == WINNER ? 0x57 : game_now == 6 ? 0x70 : game_now > 3 ? 0x68 : 0x60, wait = BLINK;

    screen_clear();
    for (n = 0; n != 7; ++n)
        box(cx[n], cy[n], n < 4 ? 0x44 : n < 6 ? 0x45 : 0x46, BOX_LIST, 15, 0);
    box(0, 0x98, 0x44, ROOM_LIST, 7, 1);
    box(24, 0x98, 0x44, ROOM_LIST, 7, 1);
    for (y = 19; y != 24; ++y)
        for (x = 0; x != 7; ++x) {
            attr_put(x, y, ink);
            attr_put(24 + x, y, ink);
        }
    for (n = 0; n != 7; ++n)
        game_print(n);
    /* quarter, semi, final, and "again" after a draw */
    word = game_now == WINNER ? 8 : game_now == 6 ? 5 + again : game_now > 3 ? 3 + again : 1 + again;
    words_put(ink);
    keys_up();
    do {
        screen_show();
        frame_wait();
        if (!--wait) {
            wait = BLINK;
            words_put(ink);
        }
    } while (!any_key());
}

/* 0: the players leave the cup. */
static uint8_t game_one(uint8_t n)
{
    uint8_t a = team[2 * n], b = team[2 * n + 1], x, y, skill;

    game_now = n;
    if (played & 1 << n)
        return 1;
    if (!HUMAN(a) && !HUMAN(b)) {
        do {
            x = chance();
            y = chance();
        } while (x == y);
    } else if (HUMAN(a) != HUMAN(b) && !computer_on) {
        do {
            x = chance();
            y = chance();
        } while (HUMAN(a) ? x <= y : y <= x);
    } else {
        page();
        skill = 2 - skill_n;
        if (n >= 4 && skill)
            --skill;
        if (n == 6)
            skill = 0;
        cup_set(1, word);
        game_begin(a, b, 0, skill);
        if (!game_play())
            return 0;
        x = game.score[0];
        y = game.score[1];
    }
    goals[2 * n] = x;
    goals[2 * n + 1] = y;
    if (x != y)
        played |= 1 << n;
    return 1;
}

static uint8_t round(uint8_t first, uint8_t n)
{
    uint8_t k, all;

    again = 0;
    for (;;) {
        all = 1;
        for (k = first; k != first + n; ++k) {
            if (!game_one(k))
                return 0;
            if (!(played & 1 << k))
                all = 0;
        }
        if (all)
            return 1;
        again = 1;
    }
}

void special_play(void)
{
    uint8_t n;

    for (n = 0; n != 14; ++n)
        team[n] = goals[n] = 0xFF;
    humans = players_n + 1;
    others = 8 - humans;
    if (players_n == 7)
        computer_on = 0;
    for (n = 0; n != 8; ++n)
        still[n] = n < humans ? n : 0x80 | n;
    played = 0;
    draw_all(team);
    if (!round(0, 4))
        return;
    winners(0, 4);
    draw_all(team + 8);
    if (!round(4, 2))
        return;
    winners(4, 2);
    team[12] = still[0];
    team[13] = still[1];
    if (!round(6, 1))
        return;
    game_now = WINNER;
    page();
}
