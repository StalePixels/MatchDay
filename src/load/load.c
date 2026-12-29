/* The original's memory, and the game's own data with the original's pixels under its masks.
 * All of it is in RAM after this. tools/pack_game.py makes the same plain forms. */
#include <stdint.h>
#include <arch/zxn.h>

#include "file/file.h"
#include "game/game.h"

#define KEY        0x78         /* the tape has every byte XORed with this */
#define LOW_SIZE   0x62AE
#define HIGH_SIZE  0x3C51
#define FRAMES     0xC460       /* 56 bytes each: 16x28 */
#define UPPERS     0xDDC0       /* 36 bytes each: 16x18 */
#define CROWD      0xE048       /* 96 bytes each: 32x24 */
#define TROPHY     0xB54A

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static const uint8_t pairs_all[4] = { 0x00, 0x0F, 0xF0, 0xFF };
static const uint8_t *pairs = pairs_all;
static uint8_t bytes_all[96];
static uint8_t *bytes = bytes_all;

/* Reads from data/game.bin to pages, 8K each. */
static uint8_t own_read(uint32_t at, uint8_t page, uint32_t size)
{
    uint8_t old = ZXN_READ_MMU3(), ok = 1;
    uint16_t n;

    if (sp_nex_data_seek(at - GAME_SIZE))
        return 0;
    while (size) {
        n = size > 8192 ? 8192 : (uint16_t)size;
        ZXN_WRITE_MMU3(page);
        ok &= sp_nex_data_read(SP_PTR(WINDOW3), n) == n;
        size -= n;
        ++page;
    }
    ZXN_WRITE_MMU3(old);
    return ok;
}

static void decode(uint8_t page, uint16_t size)
{
    uint8_t *p;
    uint16_t n;

    while (size) {
        ZXN_WRITE_MMU3(page);
        ++page;
        n = size > 8192 ? 8192 : size;
        size -= n;
        for (p = SP_PTR(WINDOW3); n; --n)
            *p++ ^= KEY;
    }
}

/* Two pixels to a byte. */
static uint8_t *under_pairs(uint8_t *p, const uint8_t *from, uint8_t n)
{
    const uint8_t *pair = pairs;
    uint8_t v, k;

    for (; n; --n) {
        v = *from++;
        for (k = 4; k; --k) {
            *p++ ^= pair[v >> 6];
            v <<= 2;
        }
    }
    return p;
}

static void figures_make(void)
{
    uint8_t n;
    uint8_t *p;

    for (n = 0; n != FIGURE_COUNT; ++n) {
        if (n < FIGURE_UPPER)
            orig_copy(bytes, FRAMES + (uint16_t)n * 56, 56);
        else
            orig_copy(bytes, UPPERS + (uint16_t)(n - FIGURE_UPPER) * 36, 36);
        ZXN_WRITE_MMU3(PAGE_FIGURES + (n >> 5));
        p = SP_PTR(WINDOW3 + ((uint16_t)(n & 31) << 8));
        if (n < FIGURE_UPPER)
            under_pairs(p + 32, bytes, 56);     /* below four empty lines */
        else
            under_pairs(p, bytes, 36);
    }
}

static uint8_t *under_bytes(uint8_t *p, uint8_t v)
{
    uint8_t k;

    if (!v)
        return p + 8;
    for (k = 8; k; --k, v <<= 1, ++p)
        if (v & 0x80)
            *p = ~*p;
    return p;
}

static void crowd_make(void)
{
    uint8_t n, i;
    uint8_t *p;
    const uint8_t *from;

    for (n = 0; n != 12; ++n) {
        orig_copy(bytes, CROWD + (uint16_t)(n % 3) * 96, 96);
        ZXN_WRITE_MMU3(n < 10 ? PAGE_CROWD : PAGE_CROWD + 1);
        p = SP_PTR(WINDOW3) + (uint16_t)(n < 10 ? n : n - 10) * 768;
        from = bytes;
        for (i = 96; i; --i)
            p = under_bytes(p, *from++);
    }
}

/* The trophy is packed: bit 7 of a byte says one value many times, 0 or 255, and bit 6 the
 * byte after it. The other bits are a count. The order is that of the screen. */
static void trophy_make(void)
{
    uint16_t from = TROPHY + 4, at = 0;
    uint8_t v, n, line, kind;

    while (at < 6144) {
        kind = orig_get(from++);
        n = (kind & 63) + 1;
        v = kind & 0x40 ? 0xFF : 0;
        if ((kind & 0xC0) == 0x40)
            v = orig_get(from++);
        for (; n && at < 6144; --n, ++at) {
            if (!(kind & 0xC0))
                v = orig_get(from++);
            line = (uint8_t)(at >> 5 & 0xC0) | (uint8_t)(at >> 2 & 0x38) | ((uint8_t)(at >> 8) & 7);
            ZXN_WRITE_MMU3(PAGE_TROPHY + (line >> 5));
            under_bytes(SP_PTR(WINDOW3 + ((uint16_t)(line & 31) << 8 | (uint8_t)((uint8_t)at << 3))), v);
        }
    }
}

void *load_all(void)
{
    uint8_t old3 = ZXN_READ_MMU3();

    if (!own_read(0, PAGE_PITCH, PITCH_SIZE) || !own_read(PLACE_TUNNEL, PAGE_TUNNEL, 2 * 49152UL) ||
        !own_read(PLACE_FIGURES, PAGE_FIGURES, (uint32_t)FIGURE_COUNT * FIGURE_SIZE) ||
        !own_read(PLACE_CROWD, PAGE_CROWD, CROWD_SIZE) || !own_read(PLACE_COLOURS, PAGE_COLOURS, COLOURS_SIZE))
        return (void *)1;
    decode(PAGE_LOW, LOW_SIZE);
    decode(PAGE_HIGH, HIGH_SIZE);
    figures_make();
    crowd_make();
    trophy_make();
    ZXN_WRITE_MMU3(old3);
    return 0;
}
