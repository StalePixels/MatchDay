#ifndef MENU_INSIDE_H
#define MENU_INSIDE_H

#include "game/game.h"

/* A Spectrum screen in page PAGE_SCREEN: 6144 bytes of pixels in the order of the screen,
 * 768 colours, and a byte for each cell that says that it is new. */
#define SCREEN_COLOURS 6144
#define SCREEN_NEW     6912

/* ---- text.c: prints to that screen as the original does. What is there already goes away
 * when it is printed again. ---- */

extern uint8_t text_x, text_y;
extern uint8_t text_ink, text_ink2;
extern uint16_t text_kept;      /* a text of the original, for text_again */

void text_first(void);
void text_put(uint8_t c);
void text_say(uint16_t from);   /* a text of the original, with its codes */
void text_mine(const uint8_t *s);       /* the same from main memory or from this bank */
void text_again(void);
void text_at(uint8_t x, uint8_t y);
void picture_put(const uint8_t *from, uint8_t x, uint8_t y);    /* 8x8 */
void picture_orig(uint16_t from, uint8_t x, uint8_t y);
void screen_clear(void);
void lines_clear(uint8_t y, uint8_t n);
void right_clear(void);         /* from the place of the text on, 8 lines */
void dots(uint8_t y);
void attr_put(uint8_t column, uint8_t row, uint8_t v);
uint8_t pixels_get(uint8_t x, uint8_t y);       /* 8 pixels, x is a multiple of 8 */
void screen_show(void);         /* the new cells to Layer 2 */
void screen_mark(uint8_t new);  /* 1: all cells are new, 0: none */

void line_put(uint8_t x, uint8_t y, uint8_t v);         /* 8 pixels */
void picture16(uint16_t from, uint8_t x, uint8_t y);
void choice_box(uint8_t x, uint8_t y);

/* ---- keys.c ---- */

#define KEY_NONE  0
#define KEY_ENTER 1
#define KEY_SPACE 2
#define KEY_SYM   3
#define WANT_ENTER 1
#define WANT_SPACE 2
#define WANT_SYM   4
uint8_t key_get(uint8_t want);  /* waits for a frame. A key that stays down comes again */
uint8_t any_key(void);
void keys_up(void);

/* ---- setup.c, names.c, keys_menu.c, cup.c ---- */

void details_menu(void);
void names_menu(void);
void kits_menu(void);
void controls_menu(void);
void controls_show(void);
void controls_swap(void);
void special_play(void);
uint8_t half_play(void);        /* a half of the game that is set up. 0: the player left */
uint8_t chance(void);           /* 1 to 8 */
uint8_t *name_of(uint8_t n);    /* 14 bytes. Bit 7 ends the name */
extern uint8_t length_n, skill_n, players_n, computer_on;

/* menu.c */
typedef struct {
    uint16_t places;            /* x and y of each item, in the original */
    uint8_t icon;
} choice_t;
void choice_open(uint16_t places, uint8_t icon);        /* an arrow at each item */
void choice_on(uint8_t n);      /* the key at the item, in white */
void choice_off(uint8_t n);
void choice_reuse(uint16_t places, uint8_t icon);       /* choice_on and choice_off work there again */
void choice_line(uint8_t ink);  /* the text after the last item's icon */
void game_begin(uint8_t a, uint8_t b, uint8_t demo, uint8_t skill);
uint8_t game_play(void);        /* a whole game, with extra time after a draw. 0: left */

uint8_t game_rest(void);        /* the halves of the game that is set up */
void cup_set(uint8_t on, uint8_t text);
void keys_line(void);
void menu_open(void);
uint8_t leave_ask(void);
uint8_t bcd_more(uint8_t v);
void name_print(uint8_t n);
void score_print(uint8_t v);
void teams_print(void);
void code2(uint8_t a, uint8_t b);
void controls_first(void);
void controls_take(void);
void trophy_show(void);

#endif
