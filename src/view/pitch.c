/* The pitch on Layer 2. The hardware scrolls it. The column that comes in at one side is
 * drawn over the one that went out at the other. The crowd is above: blocks of 32 pixels
 * that change their picture now and then. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"
#include "rules/rules.h"

#define CROWD_LINES 24
#define CROWD_WAIT  12          /* passes that a block keeps its picture */
#define ORIG_WAVES  0x9A02      /* the pictures that a block shows, one after the other. 0xFF ends it */
#define WAVES_MOST  32

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static uint8_t crowd_all[8], crowd_wait_all[8], wave_all[WAVES_MOST];
static uint8_t *crowd = crowd_all, *crowd_wait = crowd_wait_all, *wave = wave_all;
static uint8_t wave_at, crowd_new, old2, old3;

uint16_t scroll_now;
static int16_t scroll_way;      /* what is left to go, in 1/256 of a pixel */
static int16_t scroll_step;

static void windows_open(void)
{
    old2 = ZXN_READ_MMU2();
    old3 = ZXN_READ_MMU3();
}

static void windows_close(void)
{
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}

/* Copies n bytes downwards on the screen.
 *     while (n--) { *to = *from++; to += 256; } */
static void column_part(const uint8_t *from, uint8_t *to, uint8_t n) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from;
    (void)to;
    (void)n;
__asm
    pop bc
    pop hl
    pop de
    dec sp
    pop af                      ; a = n
    push bc
    ld b,a
column_next:
    ld a,(hl)
    ld (de),a
    inc hl
    inc d
    djnz column_next
    ret
__endasm;
}

/* The same with steps of 32 in the picture: a column of a crowd block. */
static void column_crowd(const uint8_t *from, uint8_t *to) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from;
    (void)to;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld b,24
crowd_next:
    ld a,(hl)
    ld (de),a
    ld a,32
    add hl,a
    inc d
    djnz crowd_next
    ret
__endasm;
}

/* The picture of a crowd block, in MMU2. A page has ten. */
static uint8_t *crowd_open(uint8_t block)
{
    uint8_t n = (block & 3) * 3 + crowd[block & 7], page = PAGE_CROWD;

    if (n >= 10) {
        n -= 10;
        ++page;
    }
    ZXN_WRITE_MMU2(page);
    return SP_PTR(WINDOW2 + (uint16_t)n * 768);
}

/* Column x of the pitch, 0 to 1023, to its place on Layer 2. The crowd is in lines 0 to 23
 * of the first page of Layer 2, which needs a window of its own. */
static uint8_t strip_all[CROWD_LINES];
static uint8_t *strip_first = strip_all;        /* as the pointers above */

static void column_draw(uint16_t x)
{
    uint8_t part = (uint8_t)(x >> 4), page = PAGE_PITCH, left = (uint8_t)x, n;
    const uint8_t *from;
    uint8_t *strip = strip_first;
    const uint8_t *s;
    uint8_t *to;

    while (part >= 3) {
        part -= 3;
        ++page;
    }
    s = crowd_open((uint8_t)(x >> 5)) + (left & 31);
    for (n = CROWD_LINES; n; --n) {
        *strip++ = *s;
        s += 32;
    }
    ZXN_WRITE_MMU3(page);
    from = SP_PTR(WINDOW3) + (uint16_t)((part << 4) + (left & 15)) * PITCH_LINES;
    ZXN_WRITE_MMU2(SPO_PAGE_L2);
    strip = strip_first;
    to = SP_PTR(WINDOW2) + left;
    column_part(strip, to, CROWD_LINES);
    column_part(from, to + (CROWD_LINES << 8), 8);
    from += 8;
    for (n = 1; n != 6; ++n) {
        ZXN_WRITE_MMU2(SPO_PAGE_L2 + n);
        column_part(from, to, 32);
        from += 32;
    }
}

/* The part of a block, 0 to 31, that the screen shows. */
static void crowd_draw(uint8_t block)
{
    uint16_t x = (uint16_t)block << 5;
    uint8_t n;
    const uint8_t *from = crowd_open(block);

    ZXN_WRITE_MMU3(SPO_PAGE_L2);
    for (n = 32; n; --n, ++x, ++from)
        if (x >= scroll_now && x < scroll_now + 256)
            column_crowd(from, SP_PTR(WINDOW3 + (uint8_t)x));
}

static void scroll_set(void)
{
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_X, (uint8_t)scroll_now);
}

static void pitch_draw(void)
{
    uint16_t x;

    scroll_now = match.scroll;
    scroll_way = scroll_step = 0;
    windows_open();
    for (x = scroll_now; x != scroll_now + 256; ++x) {
        column_draw(x);
        if (!((uint8_t)x & 7))
            ticks_missed();     /* the tune goes on */
    }
    windows_close();
    scroll_set();
}

void pitch_first(void)
{
    uint8_t n;

    orig_copy(wave_all, ORIG_WAVES, WAVES_MOST);
    for (n = 0; n != 8; ++n) {
        crowd[n] = n % 3;
        crowd_wait[n] = 1 + n;
    }
    crowd_new = 0;
    pitch_draw();
}

void pitch_pass(void)
{
    uint8_t n;

    n = (uint8_t)(match.scroll - scroll_now) + 8;
    if (match.scroll + 8 - scroll_now > 16) {
        pitch_draw();           /* back to the middle for a kick-off */
        n = 8;
    }
    scroll_way = (int16_t)(int8_t)(n - 8) << 8;
    scroll_step = scroll_way / view_frames;
    for (n = 0; n != 8; ++n)
        if (--crowd_wait[n] == 0) {
            crowd_wait[n] = CROWD_WAIT;
            if (wave[wave_at] == 0xFF)
                wave_at = 0;
            crowd[n] = wave[wave_at++];
            crowd_new |= 1 << n;
        }
}

/* Right after a frame starts: the columns that come in, then the hardware's scroll. */
void pitch_frame(void)
{
    uint16_t next;
    int16_t way = scroll_way;
    uint8_t n, block;

    if (!way && !crowd_new)
        return;
    windows_open();
    if (way) {
        way -= scroll_step;
        if ((scroll_step > 0 && way < 0) || (scroll_step < 0 && way > 0) || !scroll_step)
            way = 0;
        scroll_way = way;
        next = match.scroll - (uint16_t)((way + (way < 0 ? 0 : 255)) >> 8);
        while (scroll_now < next) {
            column_draw(scroll_now + 256);
            ++scroll_now;
        }
        while (scroll_now > next) {
            --scroll_now;
            column_draw(scroll_now);
        }
        scroll_set();
    }
    if (crowd_new) {
        /* one block for each frame */
        for (n = 0; !(crowd_new & 1 << n); ++n)
            ;
        crowd_new &= ~(1 << n);
        for (block = n; block < 32; block += 8)
            if ((uint16_t)(block << 5) + 31 >= scroll_now && (uint16_t)(block << 5) < scroll_now + 256)
                crowd_draw(block);
    }
    windows_close();
}
