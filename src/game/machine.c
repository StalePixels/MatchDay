/* The machine for the rest of the game: frames, keys, and the original's bytes. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "irq/irq.h"
#include "palette/palette.h"
#include "game/game.h"

volatile uint8_t frames;
int16_t frame_time;

/* The card failed after the start-up: the red border says so. */
void stop(void)
{
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
    for (;;)
        ;
}

void frame_isr(void)
{
    ++frames;
    sound_frame();
}

void frame_wait(void)
{
    frames = 0;
    while (!frames)
        ;
}

/* A line is 224 T-states of 3.5 MHz with the timing of a 48K Spectrum or a Pentagon, and
 * 228 with the others. */
void machine_first(void)
{
    uint8_t timing = ZXN_READ_REG(REG_MACHINE_TYPE) & 0x70, fast = sp_video_is_60hz();

    if (timing == RMT_TIMING_PENTAGON)
        frame_time = 1120;
    else if (timing == RMT_TIMING_48)
        frame_time = fast ? 924 : FIFTIETH;
    else
        frame_time = fast ? 940 : 1108;
}

static uint8_t orig_page(uint16_t from)
{
    if (from < 0xC000)
        return PAGE_LOW + (uint8_t)((from - 0x5B00) >> 13);
    return PAGE_HIGH + (uint8_t)((from - 0xC3AE) >> 13);
}

static uint16_t orig_place(uint16_t from)
{
    return WINDOW3 + ((from - (from < 0xC000 ? 0x5B00 : 0xC3AE)) & 0x1FFF);
}

void orig_copy(void *to, uint16_t from, uint16_t len)
{
    uint8_t old = ZXN_READ_MMU3(), page = orig_page(from);
    uint8_t *p = to;
    const uint8_t *s = SP_PTR(orig_place(from));

    ZXN_WRITE_MMU3(page);
    while (len--) {
        *p++ = *s++;
        if ((uint16_t)s == WINDOW3 + 0x2000) {
            s = SP_PTR(WINDOW3);
            ZXN_WRITE_MMU3(++page);
        }
    }
    ZXN_WRITE_MMU3(old);
}

uint8_t orig_get(uint16_t from)
{
    uint8_t old = ZXN_READ_MMU3(), v;

    ZXN_WRITE_MMU3(orig_page(from));
    v = *SP_PTR(orig_place(from));
    ZXN_WRITE_MMU3(old);
    return v;
}

/* The ROM is in MMU0. */
uint8_t rom_get(uint8_t n)
{
    return *SP_PTR(0x0500 + n);
}

/* The original takes the refresh register. */
uint8_t noise_get(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    ld l,a
    ret
__endasm;
}

uint8_t keys_row(uint8_t row)
{
    return ~z80_inp((uint16_t)(uint8_t)~(1 << row) << 8 | 0xFE) & 0x1F;
}

void colours_load(uint8_t select, uint16_t from)
{
    uint8_t old = ZXN_READ_MMU3();

    ZXN_WRITE_MMU3(PAGE_COLOURS);
    sp_pal_9bit_load(select, 0, SP_PTR(WINDOW3 + from), 256);
    ZXN_WRITE_MMU3(old);
}

/* The eight colours of a Spectrum. */
static const uint8_t borders[8] = { 0x00, 0x03, 0xC0, 0xC3, 0x18, 0x1B, 0xD8, 0xDB };

void border_set(uint8_t n)
{
    ZXN_WRITE_REG(REG_FALLBACK_COLOR, borders[n & 7]);
}
