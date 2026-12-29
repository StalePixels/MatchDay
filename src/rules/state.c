/* What must be in main memory: the state of the match, which the view and the tests read, and
 * the note for the interrupt, which can come while any bank is mapped. */
#include "rules/rules.h"

match_t match;
volatile uint8_t sound_note, sound_new, sound_kind;
