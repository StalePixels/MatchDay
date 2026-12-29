/* The notes of the original, one after the other. The rules wait for some of them. */
#include "inside.h"

typedef struct {
    uint16_t from;
    uint16_t count;             /* one more than there are notes */
} tune_t;

static const tune_t tunes[4] = {
    { 0xB2F8, 2 }, { 0xB2F1, 8 }, { 0xB2EC, 13 }, { 0xB1E3, 0x0107 }
};

static uint16_t from, left;
static uint8_t ticks;

void sound_play(uint8_t n)
{
    if (n == SOUND_KICK && match.busy)
        return;
    from = tunes[n].from;
    left = tunes[n].count;
    ticks = 1;
    sound_kind = n;
    match.busy = 1;
}

void sound_tick(void)
{
    uint8_t v;

    if (!match.busy || --ticks)
        return;
    if (--left == 0) {
        match.busy = 0;
        sound_note = 0;
        sound_new = 1;
        return;
    }
    orig_copy(&v, from, 1);
    ++from;
    ticks = (v >> 4 & 14) + 2;
    v = (v & 31) + 7;
    if (v == 0x26)
        v = 0xFF;
    sound_note = v;
    sound_new = 1;
}
