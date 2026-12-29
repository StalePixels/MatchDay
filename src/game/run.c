/* One half of a match: the time, the keys, the rules and the pictures in turn.
 *
 * The original has no pace of its own: a pass takes as long as its work. pass_time has that
 * time, from what the pass did. Between two passes everything slides. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "input/input.h"
#include "game/game.h"
#include "rules/rules.h"

game_t game;
setup_t setup;
uint8_t kits[8];
uint8_t view_frames;
uint16_t ticks_run;             /* of the rules, since the last pass. A test reads it */
static int16_t ticks;           /* time that has no tick yet */
static uint8_t minute, scored;

/* A row of the port and a mask for each key, with 0 for its bit. Left, right, down, up and
 * kick for player 1, one that is not used, the same for player 2, then the two keys that
 * make a pause together. The menu can change them. */
uint8_t key_ports[28];

static uint8_t key_down(const uint8_t *k)
{
    return (uint8_t)(z80_inp((uint16_t)k[0] << 8 | 0xFE) | k[1]) != 0xFF;
}

/* 0 is down: bit 0 kick, 1 up, 2 down, 3 right, 4 left. */
static uint8_t control_read(uint8_t n)
{
    uint8_t v = 0, k, bit;
    const uint8_t *p;

    if (n >= 10)
        return 0xFF;
    if (n >= 8) {
        p = key_ports + (n == 8 ? 0 : 12);
        for (k = 5, bit = 0x10; k; --k, bit >>= 1, p += 2)
            if (key_down(p))
                v |= bit;
        return ~v;
    }
    switch (n) {
    case 0:                             /* Interface II, left: 1 to 5 are left, right, down, up, kick */
        k = keys_row(3);
        if (k & 1) v |= 0x10;
        if (k & 2) v |= 0x08;
        if (k & 4) v |= 0x04;
        if (k & 8) v |= 0x02;
        if (k & 16) v |= 0x01;
        break;
    case 1:                             /* right: 6 to 0, the same order */
        k = keys_row(4);
        if (k & 16) v |= 0x10;
        if (k & 8) v |= 0x08;
        if (k & 4) v |= 0x04;
        if (k & 2) v |= 0x02;
        if (k & 1) v |= 0x01;
        break;
    case 3:                             /* cursor: 5 6 7 8 and 0 */
        if (keys_row(3) & 16) v |= 0x10;
        k = keys_row(4);
        if (k & 16) v |= 0x04;
        if (k & 8) v |= 0x02;
        if (k & 4) v |= 0x08;
        if (k & 1) v |= 0x01;
        break;
    default:                            /* Kempston, and the ones that a Next does not have */
        k = n == 2 ? sp_joy1_read() : sp_joy2_read();
        if (k & 1) v |= 0x08;
        if (k & 2) v |= 0x10;
        if (k & 4) v |= 0x04;
        if (k & 8) v |= 0x02;
        if (k & 16) v |= 0x01;
    }
    return ~v;
}

void goal_scored(uint8_t right)
{
    uint8_t *s = &game.score[right ^ (game.half & 1) ^ 1];

    if ((++*s & 15) == 10)
        *s += 6;
    scored = 1;
}

/* How long the original needs for the pass, in units of 64 T-states. */
static uint16_t pass_time(void)
{
    const man_t *m = match.men;
    uint16_t t = 443 + (uint16_t)match.moved * 40;
    uint8_t n;

    if (match.scrolled)
        t += 594;
    if (match.z >> 8)
        t += 120;
    if (match.moved == 1)
        return t + 150;
    t += 137;
    for (n = 16; n; --n, ++m)
        if ((uint16_t)(m->x + 8 - match.scroll) < 272 && m->y < 0x98)
            t += 141;
    return t;
}

/* The rules tick 50 times a second at any rate of the display. */
void ticks_frame(void)
{
    ticks += frame_time;
    while (ticks >= FIFTIETH) {
        ticks -= FIFTIETH;
        ++ticks_run;
        FAR_RULES((sp_far16_fn_t)match_tick);
    }
}

/* The tune goes on while a picture is made. */
void ticks_missed(void)
{
    uint8_t n;

    intrinsic_di();
    n = frames;
    frames = 0;
    intrinsic_ei();
    for (; n; --n)
        ticks_frame();
}

uint8_t match_run(void)
{
    int16_t due = 0;
    uint16_t time;
    uint8_t n, second = game.half & 1;

    FAR_RULES((sp_far16_fn_t)match_begin);
    ticks = 0;
    ticks_run = 0;
    frames = 0;
    if (!game.half)
        FAR_VIEW(view_tunnel);
    FAR_VIEW(view_first);
    FAR_MENU(panel_first);
    ticks_missed();
    FAR_VIEW(view_pitch);
    minute = match.minute;
    scored = 0;
    ticks_missed();
    for (;;) {
        while (!frames)
            ;
        FAR_VIEW(view_frame);
        /* more than one frame can go by when a pass has much to do */
        intrinsic_di();
        n = frames;
        frames = 0;
        intrinsic_ei();
        for (; n; --n) {
            ticks_frame();
            due -= match.busy ? frame_time >> 1 : frame_time;
        }
        if (due <= 0) {
            if (match.over)
                return 1;
            if (!game.demo && key_down(key_ports + 24) && key_down(key_ports + 26)) {
                sound_quiet();
                if (FAR_MENU(panel_pause))
                    return 0;
                due = 0;
                frames = 0;
            }
            if (game.demo && (keys_row(0) | keys_row(1) | keys_row(2) | keys_row(3) | keys_row(4) | keys_row(5) | keys_row(6) | keys_row(7)))
                return 0;
            match.keys[0] = control_read(game.control[second]);
            match.keys[1] = control_read(game.control[second ^ 1]);
            FAR_RULES((sp_far16_fn_t)match_pass);
            time = pass_time();
            due += time;
            view_frames = (uint8_t)((time + (frame_time >> 1)) / (uint16_t)frame_time);
            if (!view_frames)
                view_frames = 1;
            FAR_VIEW(view_pass);
            ticks_run = 0;
            if (match.minute != minute) {
                minute = match.minute;
                FAR_MENU(panel_clock);
            }
            if (scored) {
                scored = 0;
                FAR_MENU(panel_score);
            }
        }
        FAR_VIEW(view_make);
    }
}
