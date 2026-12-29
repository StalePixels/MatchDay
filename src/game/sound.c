/* The sound. The original makes it with the speaker in its interrupt: a pattern of 24 steps,
 * again and again, with a length of a step for each note. Here the copper writes a sample to
 * the DACs at every second line, and the frame interrupt makes the samples of a frame from
 * the same patterns. */
#include <stdint.h>
#include <arch/zxn.h>

#include "irq/irq.h"
#include "game/game.h"
#include "rules/rules.h"

#define NOTES     0xB47B        /* 3 bytes each: the length of a step, high and low, and a count */
#define STEP_MORE 142           /* T-states that a step has besides, on average */
#define WAVE      64            /* samples in one time of a pattern */
#define WAVES     6
#define REST_LEVEL 0x80
#define LOUD      40

#define SAMPLE_REG 0x2D         /* the DACs of both sides */

volatile uint8_t samples_on;
static uint8_t wave_room[(WAVES + 1) * WAVE + 255];
static uint8_t waves;           /* the high byte of the first one: they are in 256 bytes each way */
static uint8_t count, first;    /* samples in a frame, and the one that is a little ahead of the beam */
static uint16_t steps[39];      /* how far a sample goes, in 1/65536 of a pattern */
static uint8_t kind;
uint16_t sample_at, sample_step;
uint8_t sample_wave, beep_left;

/* The patterns: two for the tune, in turn, one for a whistle, one for a kick. */
static const uint16_t patterns[4] = { 0xB1DD, 0xB1E0, 0xB2E9, 0xB2F9 };

static uint8_t copper_byte(uint16_t at, uint8_t v)
{
    ZXN_WRITE_REG(REG_COPPER_CONTROL_L, (uint8_t)at);
    ZXN_WRITE_REG(REG_COPPER_CONTROL_H, (uint8_t)(at >> 8));
    ZXN_WRITE_REG(REG_COPPER_DATA, v);
    return v;
}

static void wave_make(uint8_t n, const uint8_t *bits)
{
    uint8_t *w = SP_PTR((uint16_t)waves << 8) + (uint16_t)n * WAVE;
    uint8_t i, k, at, on;

    /* a sample is 3/8 of a step: the mean of three parts of an eighth */
    for (i = 0; i != WAVE; ++i) {
        on = 0;
        for (k = 0; k != 3; ++k) {
            at = (uint8_t)(((uint16_t)i * 3 + k) >> 3);
            if (bits[at >> 3] & (0x80 >> (at & 7)))
                on += LOUD * 2 / 3;
        }
        w[i] = REST_LEVEL - LOUD + on;
    }
}

void sounds_first(void)
{
    uint16_t i, at;
    uint8_t n, three[3];
    uint8_t line = frame_time == 1108 || frame_time == 940 ? 228 : 224;     /* T-states */

    waves = (uint8_t)(((uint16_t)wave_room + 255) >> 8);
    for (n = 0; n != 4; ++n) {
        orig_copy(three, patterns[n], 3);
        wave_make(n, three);
    }
    /* a plain tone for the menus */
    three[0] = 0xFF;
    three[1] = 0xF0;
    three[2] = 0;
    wave_make(4, three);
    for (n = 7; n != 39; ++n) {
        orig_copy(three, NOTES + 3 * n, 2);
        i = ((uint16_t)three[0] << 8 | three[1]) + STEP_MORE;
        /* a sample is two lines: 65536 * 2 * line / (24 * i) */
        steps[n] = (uint16_t)(line * 5461UL / i);
    }
    count = sp_video_is_60hz() ? 131 : 156;
    /* bit 3: the DACs */
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);
    ZXN_WRITE_REG(REG_COPPER_CONTROL_H, 0);
    for (i = 0, at = 0; i != count; ++i, at += 4) {
        copper_byte(at, 0x80 | (uint8_t)(i >> 7));          /* wait for line 2 * i */
        copper_byte(at + 1, (uint8_t)(i << 1));
        copper_byte(at + 2, SAMPLE_REG);
        copper_byte(at + 3, REST_LEVEL);
    }
    copper_byte(at, 0xFF);
    copper_byte(at + 1, 0xFF);
    ZXN_WRITE_REG(REG_COPPER_CONTROL_L, 0);
    ZXN_WRITE_REG(REG_COPPER_CONTROL_H, 0xC0);              /* from the top at each frame */
    first = (uint8_t)(count - 20);
}

/* n samples from number `from` on, to the copper's list.
 *     for (; n; --n, ++from) {
 *         copper_byte(4 * from + 3, wave[sample_at >> 10]);
 *         sample_at += sample_step;
 *     } */
static void samples_send(uint8_t from, uint8_t n) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from;
    (void)n;
__asm
    pop hl
    pop bc                      ; c = from, b = n
    push hl
    ld l,c
    ld h,0
    add hl,hl
    add hl,hl
    inc hl
    inc hl
    inc hl                      ; hl = the byte in the copper memory
    ld a,b
    or a,a
    ret z
    push hl
    exx
    pop hl
    exx
    ld hl,(_sample_at)
    ld de,(_sample_step)
samples_next:
    ld a,(_samples_on)
    or a,a
    ld a,0x80
    jr z,samples_rest
    ld a,h
    rrca
    rrca
    and 63
    ld c,a
    ld a,(_sample_wave)
    or a,c
    ld c,a
    push hl
    ld a,(_samples_page)
    ld h,a
    ld l,c
    ld a,(_sample_wave_high)
    add a,h
    ld h,a
    ld a,(hl)
    pop hl
samples_rest:
    exx
    ld b,a
    ld a,l
    nextreg 0x61,a
    ld a,h
    or a,0xC0
    nextreg 0x62,a
    ld a,b
    nextreg 0x60,a
    ld a,4
    add a,l
    ld l,a
    jr nc,samples_same
    inc h
samples_same:
    exx
    add hl,de
    djnz samples_next
    ld (_sample_at),hl
    ret
__endasm;
}

uint8_t samples_page, sample_wave_high;

static void samples_frame(void)
{
    samples_page = waves;
    samples_send(first, count - first);
    samples_send(0, first);
}

static void wave_set(uint8_t n)
{
    sample_wave = (uint8_t)(n << 6);
    sample_wave_high = n >> 2;
}

void sound_frame(void)
{
    static uint8_t turn;
    uint8_t v;

    if (sound_new) {
        sound_new = 0;
        v = sound_note;
        kind = sound_kind;
        samples_on = v && v != 0xFF;
        if (samples_on)
            sample_step = steps[v];
        else
            samples_frame();
    }
    if (beep_left && !--beep_left) {
        samples_on = 0;
        samples_frame();
    }
    if (!samples_on)
        return;
    if (!beep_left) {
        turn ^= 1;
        wave_set(kind == SOUND_TUNE ? turn : kind == SOUND_KICK ? 3 : 2);
    }
    samples_frame();
}

void sound_quiet(void)
{
    beep_left = 1;
}

/* The original's: 2123 Hz for 21 waves, and two more that are close to it. */
void beep(uint8_t n)
{
    static const uint16_t rate[3] = { 17786, 14400, 14100 };

    beep_left = 0;
    wave_set(4);
    sample_step = rate[n];
    samples_on = 1;
    beep_left = 3;
}
