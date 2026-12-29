#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include "game/game.h"

/* pitch.c */
void pitch_first(void);
void pitch_pass(void);          /* a new place to scroll to, and the crowd */
void pitch_frame(void);
extern uint16_t scroll_now;     /* what the screen shows */

/* men.c */
void men_first(void);

#endif
