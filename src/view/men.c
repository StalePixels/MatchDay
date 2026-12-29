/* The men and the ball: hardware sprites of 16x32 pixels, two for each man.
 *
 * Each man has room for two pictures in pattern RAM. A new picture goes to the one that is
 * not shown. All attributes change together after a frame. The nearest man is on top. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "dma/dma.h"
#include "layer2/layer2.h"
#include "palette/palette.h"
#include "sprite/sprite.h"
#include "inside.h"
#include "rules/rules.h"

#define SPRITES    38
#define TOP_FIRST  0x40         /* NextReg 0x15: sprite 0 is on top */
#define JUMP_MOST  20           /* a longer way is not a move */
#define BALL       MEN          /* in the lists of things */
#define THINGS     (MEN + 1)
#define SLOT_BALL  (4 * MEN)    /* then its shadow */
#define PAL_REFEREE 12
#define PAL_BALL   13
#define NO_FIGURE  0xFFFF

/* A thing on the pitch. x and y are where it is on the screen now, in 1/16 of a pixel. */
typedef struct {
    int16_t x, y;               /* in the world: the left side, the line of the feet */
    int16_t step_x, step_y;
    uint8_t slides;             /* frames */
    uint16_t figure;            /* the frame, and 256 times the upper half */
    uint8_t half;               /* 0 or 2: the patterns that it shows */
    uint8_t colours;
    uint16_t to_x;
    uint8_t to_y;
} thing_t;

/* WORKAROUND(z88dk #3217): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static thing_t things_all[THINGS];
static uint8_t order_all[MEN], attributes_all[5 * SPRITES];
static thing_t *things = things_all;
static uint8_t *order = order_all, *attributes = attributes_all;
static uint8_t *next;
static int16_t ball_z, ball_z_left;
static int16_t ball_z_step;
static uint8_t made;

/* The skin of each man of a team. */
static const uint8_t skins_all[8] = { 0, 1, 0, 2, 0, 1, 2, 0 };
static const uint8_t *skins = skins_all;

/* The ball, 8x8 in the corner of a pattern: 4 bits for a pixel, 3 is clear. */
static const uint8_t ball_picture[5][4] = {
    { 0x31, 0x11, 0x33, 0x33 }, { 0x11, 0x12, 0x23, 0x33 }, { 0x11, 0x41, 0x23, 0x33 }, { 0x12, 0x11, 0x23, 0x33 }, { 0x32, 0x22, 0x33, 0x33 }
};
static const uint8_t shadow_picture[2][4] = { { 0x35, 0x55, 0x33, 0x33 }, { 0x55, 0x55, 0x53, 0x33 } };
/* 0 not used, white, grey, clear, dark, shadow */
static const uint8_t ball_colours[12] = { 0, 0, 0xFF, 1, 0xB6, 1, 0xE3, 1, 0x49, 0, 0x08, 1 };

static void pattern_small(uint8_t slot, const uint8_t *from, uint8_t lines)
{
    uint8_t y, k;

    IO_SPRITE_SLOT = (slot >> 1) | (uint8_t)(slot << 7);
    for (y = 0; y != 16; ++y)
        for (k = 0; k != 8; ++k)
            IO_SPRITE_PATTERN = y < lines && k < 4 ? *from++ : 0x33;
}

static void colour_put(const uint8_t *from)
{
    ZXN_WRITE_REG(REG_PALETTE_VALUE_16, from[0]);
    ZXN_WRITE_REG(REG_PALETTE_VALUE_16, from[1]);
}

/* The 16 colours of a man: tools/art/common.py has the same order. */
static void man_palette(uint8_t n, uint8_t shirt, uint8_t low, uint8_t skin)
{
    static const uint8_t black[2] = { 0, 0 }, white[2] = { 0xFF, 1 }, clear[2] = { 0xE3, 1 }, leather[2] = { 0x49, 0 };
    const uint8_t *cloth = SP_PTR(WINDOW3 + COLOURS_CLOTH), *skin_at = SP_PTR(WINDOW3 + COLOURS_SKIN) + (uint8_t)(skin << 3);
    const uint8_t *s = cloth + (uint8_t)((shirt & 7) * 6), *l = cloth + (uint8_t)((low & 7) * 6);

    ZXN_WRITE_REG(REG_PALETTE_INDEX, n << 4);
    colour_put(black);
    colour_put(skin_at);
    colour_put(skin_at + 2);
    colour_put(clear);
    colour_put(skin_at + 4);
    colour_put(skin_at + 6);
    colour_put(s);
    colour_put(s + 2);
    colour_put(s + 4);
    colour_put(l);
    colour_put(l + 2);
    colour_put(l);
    colour_put(l + 4);
    colour_put(black);
    colour_put(leather);
    colour_put(white);
}

/* Palette offsets: 6 for each team. A pair for each skin: his own shorts, and shorts in the
 * colour of the shirt for the man that the player moves. */
static void kits_set(const uint8_t *kit)
{
    uint8_t old = ZXN_READ_MMU3(), team, skin, n = 0;

    ZXN_WRITE_MMU3(PAGE_COLOURS);
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, RPC_SELECT_SPRITES_PALETTE_0);
    for (team = 0; team != 2; ++team, kit += 2)
        for (skin = 0; skin != 3; ++skin) {
            man_palette(n++, kit[1], kit[0], skin);
            man_palette(n++, kit[1], kit[1], skin);
        }
    man_palette(PAL_REFEREE, 0, 0, 0);
    ZXN_WRITE_MMU3(old);
    sp_pal_9bit_load(RPC_SELECT_SPRITES_PALETTE_0, (uint8_t)(PAL_BALL << 4), ball_colours, 6);
}

void *view_first(void)
{
    /* black until the pitch is ready */
    sp_l2_hide();
    sp_spr_hide_all(0, 0);
    kits_set(match.kit[0]);
    return 0;
}

/* Bytes to pattern RAM by the zxnDMA, from memory to a port that stays the same. */
static uint8_t dma_all[] = {
    0x83,                       /* off */
    0x7D, 0, 0, 0, 0,           /* from port A, its start, the length */
    0x54, 0x02,                 /* port A: memory, upwards */
    0x68, 0x02,                 /* port B: a port that stays */
    0xAD, 0x5B, 0x00,           /* without a pause, to the pattern port */
    0x82, 0xCF, 0x87            /* stop at the end, load, go */
};

/* n is not 0. */
static void patterns_send(uint16_t from, uint16_t n)
{
    uint8_t *d = dma_all;

    d[2] = (uint8_t)from;
    d[3] = from >> 8;
    d[4] = (uint8_t)n;
    d[5] = n >> 8;
    z80_otir(d, __IO_DMA, sizeof(dma_all));
}

/* A figure to patterns: 16 lines each. With an upper half, the legs start at line 18. */
static void figure_send(uint8_t slot, uint16_t figure)
{
    uint8_t old = ZXN_READ_MMU3(), n = (uint8_t)figure, up = (uint8_t)(figure >> 8);

    IO_SPRITE_SLOT = (slot >> 1) | (uint8_t)(slot << 7);
    if (up) {
        --up;
        up += FIGURE_UPPER;
        ZXN_WRITE_MMU3(PAGE_FIGURES + (up >> 5));
        patterns_send(WINDOW3 + ((uint16_t)(up & 31) << 8), 144);
        ZXN_WRITE_MMU3(PAGE_FIGURES + (n >> 5));
        patterns_send(WINDOW3 + ((uint16_t)(n & 31) << 8) + 144, 112);
    } else {
        ZXN_WRITE_MMU3(PAGE_FIGURES + (n >> 5));
        patterns_send(WINDOW3 + ((uint16_t)(n & 31) << 8), 256);
    }
    ZXN_WRITE_MMU3(old);
}

/* A new place: the thing slides there in some frames, or it jumps. */
static void thing_go(thing_t *t, uint16_t x, uint8_t y, uint8_t time)
{
    int16_t way_x, way_y;

    if (t->to_x == x && t->to_y == y)
        return;
    t->to_x = x;
    t->to_y = y;
    way_x = (int16_t)(x << 4) - t->x;
    way_y = (int16_t)((uint16_t)y << 4) - t->y;
    if (way_x > (JUMP_MOST << 4) || way_x < -(JUMP_MOST << 4) || way_y > (JUMP_MOST << 4) || way_y < -(JUMP_MOST << 4)) {
        t->x = (int16_t)(x << 4);
        t->y = (int16_t)((uint16_t)y << 4);
        t->slides = 0;
        return;
    }
    if (time < 1)
        time = 1;
    t->slides = time;
    t->step_x = way_x / time;
    t->step_y = way_y / time;
}

static void thing_step(thing_t *t)
{
    if (!t->slides)
        return;
    if (--t->slides) {
        t->x += t->step_x;
        t->y += t->step_y;
    } else {
        t->x = (int16_t)(t->to_x << 4);
        t->y = (int16_t)((uint16_t)t->to_y << 4);
    }
}

static uint16_t man_figure(const man_t *m)
{
    if (m->flags & MAN_ARMS)
        return (uint16_t)(m->upper + 1) << 8 | m->frame;
    return m->frame;
}

static void man_look(thing_t *t, const man_t *m, uint8_t n)
{
    uint16_t figure = man_figure(m);
    uint8_t team = n == MAN_OTHER ? !(match.men[0].state & KEEP_DIVE) : m->id >> 7;

    t->colours = team * 6 + (uint8_t)(skins[m->id & 7] << 1) + (m->low == m->shirt);
    if (n == MAN_OTHER && !(m->flags & MAN_KEEPER))
        t->colours = HIDDEN;
    if (m->shirt == MAN_HIDDEN)
        t->colours = HIDDEN;
    /* who is far from the screen needs no picture now */
    if ((uint16_t)(m->x + 32 - match.scroll) >= 320)
        t->colours = HIDDEN;
    if (t->figure == figure || t->colours == HIDDEN)
        return;
    t->figure = figure;
    t->half ^= 2;
    figure_send((uint8_t)(n << 2) + t->half, figure);
}

static uint8_t size;            /* 0, or 0x0A for a sprite of twice the size */

static void sprite_add(int16_t x, int16_t y, uint8_t slot, uint8_t colours)
{
    if (x <= -32 || x >= 256 || y <= -32 || y >= 192)
        return;
    x += 32;
    y += 32;
    next[0] = (uint8_t)x;
    next[1] = (uint8_t)y;
    next[2] = (uint8_t)(colours << 4) | ((uint8_t)(x >> 8) & 1);
    next[3] = 0xC0 | slot >> 1;
    next[4] = (slot & 1 ? 0xC0 : 0x80) | size;
    next += 5;
}

static void attributes_send(void);
static void sprites_end(void);
static void sprites_on(void);

/* The nearest first. */
static void order_make(void)
{
    uint8_t i, k, n;
    int16_t y;
    uint8_t *o;

    for (i = 1; i != MEN; ++i) {
        n = order[i];
        y = things[n].y;
        for (k = i, o = order + i; k && things[o[-1]].y < y; --k, --o)
            *o = o[-1];
        *o = n;
    }
}

void *view_make(void)
{
    uint8_t i, n, slot;
    thing_t *t = things;
    int16_t x, y, by, height;
    uint8_t ball_done = 0;
    uint16_t scroll = scroll_now;

    for (i = THINGS; i; --i, ++t)
        thing_step(t);
    if (things[BALL].slides || ball_z_left) {
        ball_z += ball_z_step;
        if (!things[BALL].slides || --ball_z_left <= 0) {
            ball_z = (int16_t)(match.z >> 8) << 4;
            ball_z_left = 0;
        }
    }
    order_make();
    next = attributes;
    t = things + BALL;
    by = t->y >> 4;
    x = (t->x >> 4) - scroll;
    height = ball_z >> 4;
    for (i = 0; i != MEN; ++i) {
        n = order[i];
        if (!ball_done && things[n].y <= t->y) {
            ball_done = 1;
            sprite_add(x, by - 4 - height, SLOT_BALL, PAL_BALL);
        }
        if (things[n].colours == HIDDEN)
            continue;
        slot = (uint8_t)(n << 2) + things[n].half;
        y = (things[n].y >> 4) - 31;
        sprite_add((things[n].x >> 4) - scroll, y, slot, things[n].colours);
        sprite_add((things[n].x >> 4) - scroll, y + 16, slot + 1, things[n].colours);
    }
    if (!ball_done)
        sprite_add(x, by - 4 - height, SLOT_BALL, PAL_BALL);
    if (height)
        sprite_add(x, by - 1, SLOT_BALL + 1, PAL_BALL);
    sprites_end();
    made = 1;
    return 0;
}

void *view_frame(void)
{
    if (made) {
        attributes_send();
        made = 0;
    }
    pitch_frame();
    return 0;
}

void *view_pass(void)
{
    const man_t *m = match.men;
    thing_t *t = things;
    uint8_t n, time = view_frames;

    pitch_pass();
    /* most men move in every second pass */
    if (match.turn > 2)
        time <<= 1;
    for (n = 0; n != MEN; ++n, ++m, ++t) {
        man_look(t, m, n);
        thing_go(t, m->x - 8, m->y + 40, time);
    }
    n = things[BALL].to_x != match.x - 2 || things[BALL].to_y != (uint8_t)((match.y >> 8) + 40);
    thing_go(t, match.x - 2, (uint8_t)(match.y >> 8) + 40, match.holder == NOBODY ? view_frames : time);
    if (n || ball_z != (int16_t)((match.z >> 8) << 4)) {
        ball_z_left = view_frames;
        ball_z_step = ((int16_t)((match.z >> 8) << 4) - ball_z) / view_frames;
        if (!t->slides)
            t->slides = 1;
    }
    return 0;
}

static void men_all(void)
{
    uint8_t n;
    thing_t *t = things;

    for (n = 0; n != THINGS; ++n, ++t) {
        t->to_x = 0xFFFF;
        t->x = t->y = -0x4000;
        t->slides = 0;
        t->figure = NO_FIGURE;
        t->colours = HIDDEN;
        if (n < MEN)
            order[n] = n;
    }
    pattern_small(SLOT_BALL, ball_picture[0], 5);
    pattern_small(SLOT_BALL + 1, shadow_picture[0], 2);
    ball_z = ball_z_left = 0;
}

void *view_pitch(void)
{
    uint8_t old = ZXN_READ_MMU3();

    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, COLOURS_PLAY);
    view_frames = 1;
    men_all();
    pitch_first();
    view_pass();
    view_make();
    /* the grass in the colour of the menu */
    ZXN_WRITE_MMU3(PAGE_COLOURS);
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_0, 8, SP_PTR(WINDOW3 + COLOURS_GROUND) + (uint8_t)((kits[5] >> 3 & 7) << 4), 8);
    ZXN_WRITE_MMU3(old);
    border_set(kits[6]);
    sprites_on();
    sp_l2_show();
    return 0;
}

static void attributes_send(void)
{
    IO_SPRITE_SLOT = 0;
    z80_otir(attributes, __IO_SPRITE_ATTRIBUTE, sizeof(attributes_all));
}

static void sprites_end(void)
{
    while (next < attributes + sizeof(attributes_all)) {
        next[3] = 0x40;
        next += 5;
    }
}

static void sprites_on(void)
{
    ZXN_WRITE_REG(REG_SPRITE_LAYER_SYSTEM, TOP_FIRST | RSLS_LAYER_PRIORITY_SUL | RSLS_SPRITES_VISIBLE);
}

void *view_off(void)
{
    sp_spr_hide_all(0, 0);
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_X, 0);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, 0);
    return 0;
}

/* Two halves, one above the other. */
static void figure_add(int16_t x, int16_t y, uint8_t slot, uint8_t colours)
{
    sprite_add(x, y, slot, colours);
    sprite_add(x, y + (size ? 32 : 16), slot + 1, colours);
}

#define FIGURE_RIGHT 0x45       /* he looks to the right and down, and the other one to the left */
#define FIGURE_LEFT  0x47

static uint8_t kit_all[4];
static uint8_t *kit_now = kit_all;

/* Two men in the boxes of the kick-off menu. */
void *view_figures(void)
{
    uint8_t *kit = kit_now;
    uint8_t n, side = game.half & 1 ? 2 : 0;

    for (n = 0; n != 4; ++n)
        kit[n] = kits[n ^ side];
    kits_set(kit);
    figure_send(0, FIGURE_RIGHT);
    figure_send(2, FIGURE_LEFT);
    next = attributes;
    size = 0;
    figure_add(48, 2, 0, 0);
    figure_add(192, 2, 2, 6);
    sprites_end();
    attributes_send();
    sprites_on();
    return 0;
}

static void lines_fill(uint8_t y, uint8_t n, uint8_t light, uint8_t dark)
{
    uint8_t x, *p;

    for (; n; --n, ++y) {
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + (y >> 5));
        p = SP_PTR(WINDOW3 + ((uint16_t)(y & 31) << 8));
        x = 0;
        do
            *p++ = (uint8_t)(x + y) & 32 ? light : dark;
        while (++x);
    }
}

/* The choice of kits: a part of the pitch with two men at twice their size and a ball. The
 * colours are those of the menus. */
void *view_kits(void)
{
    uint8_t old = ZXN_READ_MMU3(), paper = kits[5] >> 3 & 7, above = kits[4] >> 3 & 7;

    lines_fill(0, 40, 128 + above, 128 + above);
    lines_fill(40, 96, 128 + paper, 136 + paper);
    lines_fill(64, 2, 64 + 7 * 8, 64 + 7 * 8);
    ZXN_WRITE_MMU3(old);
    kits_set(kits);
    figure_send(0, FIGURE_RIGHT);
    figure_send(2, FIGURE_LEFT);
    pattern_small(SLOT_BALL, ball_picture[0], 5);
    next = attributes;
    size = 0x0A;
    figure_add(48, 64, 0, 0);
    figure_add(160, 64, 2, 6);
    sprite_add(122, 97, SLOT_BALL, PAL_BALL);
    size = 0;
    sprites_end();
    attributes_send();
    sprites_on();
    return 0;
}

/* ---- The teams come out ---- */

#define RUNNERS     3
#define RUN_FROM    40          /* pixels */
#define RUN_TO      208
#define RUN_NEXT    48          /* a man every 48 pixels */
#define TUNNEL_EDGE 72          /* the wall hides what is left of it */
#define STEP_TIME   7000        /* 4 pixels, in units of 64 T-states */
#define REFEREE     0x47
#define REFEREE_UP  0x46

static const uint8_t run_frames_all[RUNNERS] = { 0x22, 0x20, 0x26 }, run_y_all[RUNNERS] = { 54, 70, 54 };
static const uint8_t *run_frames = run_frames_all, *run_y = run_y_all;

void *view_tunnel(void)
{
    static const uint8_t kit[4] = { 6, 7, 7, 6 };
    uint8_t n, half = 0, old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3();
    int16_t x = RUN_FROM, at;
    uint16_t time = 0;

    sp_l2_hide();
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU2(PAGE_TUNNEL + n);
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + n);
        sp_dma_copy(SP_PTR(WINDOW2), SP_PTR(WINDOW3), 8192);
    }
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, COLOURS_PLAY);
    kits_set(kit);
    figure_send(4 * RUNNERS, REFEREE);
    figure_send(4 * RUNNERS + 2, REFEREE_UP);
    size = 0x0A;
    sp_spr_clip_set(TUNNEL_EDGE, 255, 0, 191);
    sprites_on();
    sp_l2_show();
    ticks_missed();
    while (x < RUN_TO) {
        half ^= 2;
        next = attributes;
        for (n = 0; n != RUNNERS; ++n) {
            at = x - n * RUN_NEXT;
            if (at < RUN_FROM)
                break;
            figure_send((uint8_t)(n << 2) + half, 0x20 | ((run_frames[n] + (uint8_t)((at - RUN_FROM) >> 2)) & 7));
            figure_add(at, run_y[n] - 8, (uint8_t)(n << 2) + half, n == 1 ? 6 : 0);
        }
        figure_add(192, 128 - 8, 4 * RUNNERS + (n == RUNNERS ? 2 : 0), PAL_REFEREE);
        sprites_end();
        while (!frames)
            ;
        attributes_send();
        intrinsic_di();
        n = frames;
        frames = 0;
        intrinsic_ei();
        for (; n; --n) {
            ticks_frame();
            time += frame_time;
        }
        for (; time >= STEP_TIME / 4; time -= STEP_TIME / 4)
            ++x;
    }
    size = 0;
    sp_spr_clip_set(0, 255, 0, 191);
    return 0;
}
