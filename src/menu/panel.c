/* What stays in its place while the pitch scrolls: the names and the scores at the bottom,
 * and the clock at the top right. They are tiles over Layer 2. */
#include <stdint.h>
#include <arch/zxn.h>

#include "palette/palette.h"
#include "inside.h"
#include "rules/rules.h"

/* The tilemap is 40x32, two bytes a cell, at the start of bank 5. Its tiles follow. */
#define MAP        0x4000
#define TILES      0x4A00
#define TILE_BYTES 32
#define TILE_CLEAR 0
#define TILE_SCORE 1            /* 32 */
#define TILE_CLOCK 33           /* 4 by 3 */
#define TILE_PAUSE 45           /* 28 by 3 */
#define LEFT       4            /* cells beside the 256 pixels of Layer 2 */
#define TOP        4

/* Colours, 4 bits: 0 is the ground of the panel, 15 is clear. A letter has a colour for two
 * lines each. */
#define SHADOW     1
#define WHITE      2
#define YELLOW     6
#define DIAL       10

#define TEXT_SCORE 0x7DF9
#define TEXT_CANCEL 0x7CE3
#define TEXT_PAUSE 0x7D23
#define DIAL_AT    0xE4C8       /* 32 bytes for each five minutes: 16x16 */
#define DIGITS     0xA8A1       /* 8 bytes each */

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static uint8_t dial_all[32], cell_all[8];
static uint8_t *dial = dial_all, *cell = cell_all;
static const uint8_t colours_all[32] = {
    0x01, 1, 0x00, 0, 0xFF, 1, 0xDB, 1, 0xB7, 0, 0x92, 0, 0xFE, 1, 0xF9, 1, 0xF4, 1, 0xD0, 0,
    0xFF, 1, 0x9B, 1, 0xE0, 0, 0x49, 0, 0x25, 0, 0xE3, 1
};

/* A tile from 8 bytes. What is not ink is the ground, with a shadow under the ink. */
static void tile_put(uint8_t tile, const uint8_t *from, uint8_t ink, uint8_t flat)
{
    uint8_t *to = SP_PTR(TILES + (uint16_t)tile * TILE_BYTES);
    uint8_t y, k, v, above = 0, c, two;

    for (y = 0; y != 8; ++y) {
        v = *from++;
        c = flat ? ink : ink + (y >> 1);
        for (k = 4; k; --k) {
            two = v & 0x80 ? c << 4 : above & 0x80 ? SHADOW << 4 : 0;
            two |= v & 0x40 ? c : above & 0x40 ? SHADOW : 0;
            *to++ = two;
            v <<= 2;
            above <<= 2;
        }
        above = from[-1] >> 1;
    }
}

static void cell_set(uint8_t column, uint8_t row, uint8_t tile)
{
    uint8_t *p = SP_PTR(MAP) + (uint16_t)row * 80 + 2 * column;

    p[0] = tile;
    p[1] = 0;
}

/* A line of cells from the screen of the texts. */
static void row_put(uint8_t tile, uint8_t row, uint8_t n, uint8_t ink)
{
    uint8_t column, y;

    for (column = 0; column != n; ++column, ++tile) {
        for (y = 0; y != 8; ++y)
            cell[y] = pixels_get(column << 3, (row << 3) + y);
        tile_put(tile, cell, ink, 0);
    }
}

void *panel_score(void)
{
    lines_clear(0xB8, 8);
    text_say(TEXT_SCORE);
    text_at(3, 0xB9);
    teams_print();
    row_put(TILE_SCORE, 23, 32, WHITE);
    screen_mark(0);             /* the panel shows it, and not Layer 2 */
    return 0;
}

void *panel_clock(void)
{
    uint8_t v = match.minute, n, y;

    /* a turn of the dial is 45 minutes. In the second half it starts again */
    y = v >= 0x45 ? v - 0x45 : v;
    if (v >= 0x45 && (v & 15) < 5)
        y -= 6;
    n = (uint8_t)((y >> 4) << 1) + ((y & 15) >= 5);
    orig_copy(dial, DIAL_AT + (uint16_t)n * 32, 32);
    for (n = 0; n != 4; ++n) {
        for (y = 0; y != 8; ++y)
            cell[y] = dial[(n & 2 ? 16 : 0) + 2 * y + (n & 1)];
        tile_put(TILE_CLOCK + 2 + (n & 1) + (n & 2 ? 4 : 0), cell, DIAL, 1);
    }
    orig_copy(cell, DIGITS + (uint8_t)((v >> 4) << 3), 8);
    tile_put(TILE_CLOCK + 8, cell, YELLOW, 0);
    orig_copy(cell, DIGITS + (uint8_t)((v & 15) << 3), 8);
    tile_put(TILE_CLOCK + 9, cell, YELLOW, 0);
    return 0;
}

void *panel_first(void)
{
    uint8_t *p = SP_PTR(MAP);
    uint16_t n;
    uint8_t x, y;

    /* WORKAROUND(z88dk #3217): the address of the array, not the array */
    sp_pal_9bit_load(RPC_SELECT_TILEMAP_PALETTE_0, 0, colours_all, 16);
    for (n = 0; n != 40 * 32; ++n) {
        *p++ = TILE_CLEAR;
        *p++ = 0;
    }
    p = SP_PTR(TILES);
    for (n = TILE_BYTES; n; --n)
        *p++ = 0xFF;
    for (n = 12 * TILE_BYTES, p = SP_PTR(TILES + TILE_CLOCK * TILE_BYTES); n; --n)
        *p++ = 0;
    for (x = 0; x != 32; ++x)
        cell_set(LEFT + x, TOP + 23, TILE_SCORE + x);
    for (y = 0; y != 3; ++y)
        for (x = 0; x != 4; ++x)
            cell_set(LEFT + 28 + x, TOP + y, TILE_CLOCK + (y << 2) + x);
    ticks_missed();
    panel_score();
    ticks_missed();
    panel_clock();
    ZXN_WRITE_REG(REG_TILEMAP_BASE_ADDRESS, 0x00);
    ZXN_WRITE_REG(REG_TILE_DEFINITIONS_BASE_ADDRESS, 0x0A);
    ZXN_WRITE_REG(REG_TILEMAP_TRANSPARENCY_INDEX, 0x0F);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, RTC_ENABLE_TILEMAP | RTC_FORCE_TILEMAP_OVER_ULA);
    return 0;
}

static void pause_cells(uint8_t on)
{
    uint8_t x, y;

    for (y = 0; y != 3; ++y)
        for (x = 0; x != 28; ++x)
            cell_set(LEFT + x, TOP + y, on ? TILE_PAUSE + y * 28 + x : TILE_CLEAR);
}

void *panel_pause(void)
{
    uint8_t y, go;

    lines_clear(0, 24);
    text_say(TEXT_PAUSE);
    text_say(TEXT_CANCEL);
    for (y = 0; y != 3; ++y)
        row_put(TILE_PAUSE + y * 28, y, 28, WHITE);
    screen_mark(0);
    pause_cells(1);
    go = leave_ask();
    pause_cells(0);
    return (void *)(uint16_t)!go;
}
