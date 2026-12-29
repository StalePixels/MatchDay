/* The first menu, a game from its kick-off menu to its result, and what the menus share.
 * The texts are the original's, from its memory. */
#include <stdint.h>
#include <arch/zxn.h>

#include "layer2/layer2.h"
#include "inside.h"
#include "rules/rules.h"

/* Texts and tables of the original. */
#define TEXT_MAIN    0x7214
#define PLACES_MAIN  0x71E8
#define TEXT_RESULT  0x7AFF
#define TEXT_REPLAY  0x7868
#define TEXT_BEFORE  0x7B65
#define TEXT_CHOOSE  0x7B8A
#define TEXT_KICK    0x7BAB
#define TEXT_MORE    0x7BB7
#define PLACES_KICK  0x77F3
#define TEXT_LEAVE   0x7C40
#define TEXT_CANCEL  0x7CE3
#define TEXT_NAMES   0x7E04
#define TEXT_WHO     0x7C5D
#define TEXT_WHO_2   0x7C71     /* places the second one */
#define TEXT_COMPUTER 0x7813
#define TEXT_PLAYER1 0x781B
#define TEXT_PLAYER2 0x7823
#define TEXT_KEYS    0x689C
#define ARROWS       0x660C     /* 4 pictures of 8x8 */
#define LENGTHS      0xA890     /* interrupts in a minute, for each length of a half */
#define DEMO_WAIT    3180       /* frames */

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static uint8_t names_all[8 * 14];
static uint8_t *names_first = names_all;
uint8_t length_n, skill_n, players_n, computer_on;
static uint8_t cup;             /* a game of the cup */
static uint8_t round_text;

static uint16_t choice_places;
static uint8_t choice_icon;

void code2(uint8_t a, uint8_t b)
{
    uint8_t t[3];

    t[0] = a;
    t[1] = b;
    t[2] = 0x80;
    text_mine(t);
}

static void choice_at(uint8_t n)
{
    text_at(orig_get(choice_places + 2 * n), orig_get(choice_places + 2 * n + 1));
}

void choice_reuse(uint16_t places, uint8_t icon)
{
    choice_places = places;
    choice_icon = icon;
}

void choice_open(uint16_t places, uint8_t icon)
{
    uint8_t n;

    choice_reuse(places, icon);
    for (n = 0; orig_get(places + 2 * n) != 0xFF; ++n) {
        choice_at(n);
        text_ink = 0x46;
        code2(0x01, icon + 4);
    }
}

/* The key and the arrow take each other's place. */
static void choice_turn(uint8_t n, uint8_t ink)
{
    choice_at(n);
    text_ink = ink;
    code2(0x01, choice_icon);
    code2(0x17, 0xE8);
    code2(0x01, choice_icon + 4);
}

void choice_on(uint8_t n) { choice_turn(n, 0x47); }
void choice_off(uint8_t n) { choice_turn(n, 0x46); }

void choice_line(uint8_t ink)
{
    uint8_t n;

    text_ink = ink;
    for (n = 37; n; --n)
        text_put(' ');
}

uint8_t chance(void)
{
    static uint8_t at;

    return (*SP_PTR(0x2000 + ++at) & 7) + 1;
}

/* ---- A game ---- */

uint8_t *name_of(uint8_t n)
{
    return names_first + (uint8_t)((n & 7) * 14);
}

void name_print(uint8_t n)
{
    const uint8_t *s = name_of(n);
    uint8_t len = 1;

    while (!(*s++ & 0x80))
        ++len;
    text_x += 0x34 - (3 * len + 10);
    text_mine(name_of(n));
}

/* A number of two digits has small ones. */
#define SMALL 0x7688

void score_print(uint8_t v)
{
    uint8_t line, y, low;

    text_x += 14;
    if (v == 0xFF) {
        text_put(' ');
        return;
    }
    if (v < 10) {
        text_put('0' + v);
        return;
    }
    for (line = 0; line != 7; ++line) {
        y = orig_get(SMALL + (uint8_t)(v >> 4) * 8 + line) & 0xF0;
        low = orig_get(SMALL + (uint8_t)(v & 15) * 8 + line) & 0x0F;
        line_put(text_x, text_y - 1 + line, y | low);
    }
    text_put(' ');
}

/* The names and the scores. The teams change places with their sides. */
void teams_print(void)
{
    uint8_t first = game.half & 1;

    name_print(game.name[first]);
    score_print(game.score[first]);
    text_x = 0x95;
    name_print(game.name[first ^ 1]);
    score_print(game.score[first ^ 1]);
}

static void who_print(uint8_t second)
{
    text_say(second ? (game.name[1] & 0x80 ? TEXT_COMPUTER : TEXT_PLAYER2) : TEXT_PLAYER1);
}

static void whos_print(void)
{
    uint8_t first = game.half & 1;

    text_say(TEXT_WHO);
    who_print(first);
    text_say(TEXT_WHO_2);
    who_print(first ^ 1);
}

void keys_line(void)
{
    uint8_t n, x;

    text_say(TEXT_KEYS);
    for (n = 0, x = 0x57; n != 4; ++n, x += 0x18)
        picture_orig(ARROWS + 8 * n, x, 0xA6);
    dots(0xA0);
}

static void before_page(uint16_t what)
{
    uint8_t row, column, team, legs;

    screen_clear();
    text_say(TEXT_BEFORE);
    text_kept = what;
    text_say(TEXT_NAMES);
    teams_print();
    whos_print();
    /* the word in the middle, and which round of the cup it is */
    text_put(0x5C);
    text_at(0x6A, 0x04);
    text_ink = 0x47;
    code2(0x05, cup ? round_text : 0);
    /* two boxes in the colours of the pitch */
    for (team = 0; team != 2; ++team) {
        legs = kits[2 * (team ^ (game.half & 1))] & 7;
        for (row = 0; row != 4; ++row)
            for (column = 0; column != 6; ++column)
                attr_put((team ? 22 : 4) + column, row, (kits[4 + 1] & 0xF8) | (row < 3 ? kits[2 * (team ^ (game.half & 1)) + 1] & 7 : legs));
    }
    text_say(TEXT_CHOOSE);
    keys_line();
    dots(0x40);
    text_say(TEXT_KICK);
    text_again();
    text_say(TEXT_MORE);
    controls_show();
    choice_open(PLACES_KICK, 0);
    FAR_VIEW(view_figures);
}

/* The menu before a half. 0: the player leaves the game. */
static uint8_t before_menu(uint16_t what)
{
    uint8_t n = 0, key;

    for (;;) {
        before_page(what);
        keys_up();
        for (;;) {
            choice_on(n);
            choice_line(0x47);
            for (;;) {
                key = key_get(WANT_ENTER | WANT_SYM);
                if (keys_row(0) & 1) {
                    if (!cup)
                        return 0;
                    lines_clear(0x48, 15 * 8);
                    text_say(TEXT_LEAVE);
                    text_say(TEXT_CANCEL);
                    if (!leave_ask())
                        return 0;
                    break;
                }
                if (key)
                    break;
            }
            if (key == KEY_NONE)
                break;
            if (key == KEY_SYM) {
                choice_off(n);
                choice_line(0x44);
                n = (n + 1) & 3;
                continue;
            }
            if (n == 0)
                return 1;
            FAR_VIEW(view_off);
            if (n == 1)
                kits_menu();
            else if (n == 2)
                controls_menu();
            else {
                controls_swap();
                controls_show();
                choice_off(n);
                choice_line(0x44);
                n = 0;
                FAR_VIEW(view_figures);
                continue;
            }
            break;
        }
    }
}

/* 1: go on. CAPS SHIFT leaves, any other key goes on. */
uint8_t leave_ask(void)
{
    keys_up();
    do {
        screen_show();
        frame_wait();
    } while (!any_key());
    return !(keys_row(0) & 1);
}

uint8_t half_play(void)
{
    uint8_t n;

    setup.half = game.half;
    orig_copy(&setup.length, LENGTHS + 2 * length_n, 2);
    setup.from = game.half & 1 ? match.minute : 0;
    setup.half_at = game.half < 2 ? 0x45 : 0x15;
    setup.end_at = game.half < 2 ? 0x90 : 0x30;
    for (n = 0; n != 4; ++n)
        setup.kit[n] = kits[n];
    FAR_VIEW(view_off);
    n = match_run();
    menu_open();
    return n;
}

void game_begin(uint8_t a, uint8_t b, uint8_t demo, uint8_t skill)
{
    game.name[0] = a;
    game.name[1] = b;
    game.score[0] = game.score[1] = 0;
    game.half = 0;
    game.demo = demo;
    setup.skill = skill;
    setup.computer = (a >> 7) | (b >> 7 << 1);
    controls_take();
}

static void cup_lose(void);

/* The kick-off, the second half, and two more when nobody has won. */
static const uint16_t halves[4] = { 0x782E, 0x7836, 0x7847, 0x7857 };

uint8_t game_play(void)
{
    for (game.half = 0; game.half != 4; ++game.half) {
        if (game.half == 2 && game.score[0] != game.score[1])
            break;
        if (!before_menu(halves[game.half]))
            return 0;
        controls_take();
        if (!half_play()) {
            /* who leaves a game of the cup loses it */
            if (cup)
                cup_lose();
            break;
        }
    }
    screen_clear();
    text_say(TEXT_RESULT);
    if (cup) {
        /* the round takes the place of the name of the game */
        text_ink = 0x07;
        text_at(0x6B, 0x00);
        code2(0x05, 0);
        text_at(0x6B, 0x00);
        code2(0x05, round_text);
    }
    text_ink = 0x47;
    text_at(0x03, 0x49);
    teams_print();
    whos_print();
    text_put(0x5C);
    if (game.score[0] == game.score[1])
        text_say(TEXT_REPLAY);
    keys_up();
    do {
        screen_show();
        frame_wait();
    } while (!any_key());
    return 1;
}

static void cup_lose(void)
{
    /* the other team gets one goal more than the player's */
    if (game.score[0] < game.score[1] && game.name[1] & 0x80)
        return;
    if (game.score[1] < game.score[0] && game.name[0] & 0x80)
        return;
    if (game.name[1] & 0x80 || (!(game.name[0] & 0x80) && chance() & 1))
        game.score[1] = bcd_more(game.score[0]);
    else
        game.score[0] = bcd_more(game.score[1]);
}

uint8_t bcd_more(uint8_t v)
{
    return (++v & 15) == 10 ? v + 6 : v;
}

void cup_set(uint8_t on, uint8_t text)
{
    cup = on;
    round_text = text;
}

/* ---- The first menu ---- */

/* The colours of the menus, and Layer 2 with the screen of the texts. */
void menu_open(void)
{
    sp_l2_hide();
    border_set(0);
    FAR_VIEW(view_off);
    screen_clear();
    screen_show();
    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, COLOURS_MENU);
    sp_l2_show();
}

static void demo_play(void)
{
    cup = 0;
    game_begin(0x80, 0x81, 1, 1);
    half_play();
}

static void first_values(void)
{
    orig_copy(names_first, 0x5B90, 8 * 14);
    orig_copy(kits, 0x80F5, 8);
    length_n = 0;
    skill_n = 0;
    players_n = 0;
    computer_on = 1;
    controls_first();
}

void *menu_run(void)
{
    uint8_t n = 0, key;
    uint16_t idle;

    text_first();
    first_values();
    trophy_show();
    menu_open();
    for (;;) {
        cup = 0;
        screen_clear();
        dots(0x38);
        text_say(TEXT_MAIN);
        dots(0xA0);
        dots(0xBF);
        choice_open(PLACES_MAIN, 0);
        idle = DEMO_WAIT;
        for (;;) {
            choice_on(n);
            choice_line(0x47);
            do {
                key = key_get(WANT_ENTER | WANT_SYM);
            } while (!key && --idle);
            if (key != KEY_SYM)
                break;
            idle = DEMO_WAIT;
            choice_off(n);
            choice_line(0x44);
            if (++n == 5)
                n = 0;
        }
        if (!key)
            demo_play();
        else if (n == 0) {
            game_begin(0x00, 0x81, 0, 2 - skill_n);
            game_play();
        } else if (n == 1) {
            game_begin(0x00, 0x01, 0, 2 - skill_n);
            game_play();
        } else if (n == 2)
            special_play();
        else if (n == 3)
            details_menu();
        else
            names_menu();
    }
}
