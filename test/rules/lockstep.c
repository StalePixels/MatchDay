/* The original's code and src/rules, pass by pass, in one program.
 *
 * usage: lockstep ROM MEM.BIN SEED PASSES COMPUTER SKILL LENGTH HALF [chase]
 *
 * Both get the same keys, ticks and random numbers. It stops at the first difference. */
#include <stdio.h>
#include <string.h>
#include "z80.h"
#include "rules/rules.h"

match_t match;
volatile uint8_t sound_note, sound_new, sound_kind;
setup_t setup;
static uint32_t dice = 1;
static uint8_t noise;
static int goals[2];

static uint32_t roll(uint32_t n) { dice = dice * 1103515245u + 12345u; return (dice >> 16) % n; }
static uint8_t port_in(uint16_t port) { (void)port; return 0xFF; }
static void port_out(uint16_t port, uint8_t v) { (void)port; (void)v; }
void orig_copy(void *to, uint16_t from, uint16_t len) { memcpy(to, mem + from, len); }
uint8_t rom_get(uint8_t n) { return mem[0x500 + n]; }
uint8_t noise_get(void) { return noise; }
void goal_scored(uint8_t right) { ++goals[right]; }

static int bad;
static void same(const char *name, int n, unsigned o, unsigned v)
{
    if (o != v) {
        printf("  %s[%d]: original %x, ours %x\n", name, n, o, v);
        ++bad;
    }
}
#define W(a) (mem[a] | mem[(a) + 1] << 8)

static void compare(void)
{
    int n;
    const man_t *m = match.men;

    for (n = 0; n != 17; ++n, ++m) {
        const uint8_t *o = mem + 0xB4FC + 27 * n;
        if (n == 16 && !(o[0] & 0x10)) {
            same("other.flags", n, 0, m->flags & 0x10);
            continue;
        }
        if (n < 16)
            same("man.flags", n, o[0] & 0x9D, m->flags);
        if (n < 16)
            same("man.dir", n, o[1], m->dir);
        same("man.frame", n, o[3], m->frame);
        same("man.x", n, o[5] | o[6] << 8, m->x);
        same("man.y", n, o[7], m->y);
        same("man.shirt", n, o[14] == mem[0xE60E] ? MAN_HIDDEN : o[14], m->shirt);
        same("man.low", n, o[15] == mem[0xE60E] ? MAN_HIDDEN : o[15], m->low);
        if (n == 16)
            continue;
        if (o[0] & 1)
            same("man.upper", n, o[16], m->upper);
        same("man.id", n, o[19], m->id);
        same("man.avoid", n, o[24], m->avoid);
        same("man.state", n, o[25] & 0x7F, m->state);
        same("man.wait", n, o[26], m->wait);
        same("cell", n, mem[0xB6C7 + n], match.cell[n]);
    }
#define S1(f, a) same(#f, 0, mem[a], match.f)
#define S2(f, a) same(#f, 0, W(a), match.f)
    S1(x_part, 0xA0C4); S2(x, 0xA0C5); S2(y, 0xA0C7); S2(z, 0xA0C9); S2(vx, 0xA0CB); S2(vy, 0xA0CD); S2(vz, 0xA0CF);
    S2(gravity, 0xA0BD); S2(next_x, 0xA0D5); S1(next_y, 0xA0D7); S1(slide, 0xA0BF); S1(deaf, 0xA0B9); S1(dead, 0xA0BA);
    S1(holder, 0xA0BB); S1(last, 0xA0BC); S1(zone, 0xA0B3); S1(chosen[0], 0x898C); S1(chosen[1], 0x898D);
    S1(taker, 0xAC40); S1(taker_ready, 0xAC41); S1(taker_frame, 0xA0B2); S1(taker_wait, 0xAC42); S1(goal_wait, 0xAC3F); S1(goal, 0xAC43); S1(goal_step, 0xAC3E);
    S1(turn, 0x897D); S1(anim, 0x898F); S2(scroll, 0xE60B); S1(minute, 0xA89E); S1(over, 0xA89F);
    S1(press_wait, 0xB12C); S1(think_wait, 0xB12D); S1(seed, 0xB12E); S1(shoot_wait, 0xB12F); S2(aside, 0xB130); S1(dive_left, 0xA44A); S1(dive_time, 0xA44B);
    same("busy", 0, mem[0xB19C] != 0xC9, match.busy);
    same("clock_on", 0, mem[0xA6B7] == 0xC3, match.clock_on);
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    static uint8_t rom[16384];
    setup_t s;
    uint8_t keys[2] = { 0xFF, 0xFF };
    int passes = atoi(argv[4]), pass = 0, k, half = atoi(argv[8]), held[2] = { 0, 0 }, events = 0, n;
    long steps = 0;
    int chase = argc > 9;
    uint8_t was = 0;

    fread(rom, 1, 16384, f);
    fclose(f);
    f = fopen(argv[2], "rb");
    fread(mem, 1, 65536, f);
    fclose(f);
    memcpy(mem, rom, 16384);
    dice = atoi(argv[3]) * 7919 + 1;
    fast = 1;
    tables_load();
    s.half = half;
    s.computer = atoi(argv[5]);
    s.skill = atoi(argv[6]);
    memcpy(s.kit, mem + 0x80F5, 4);
    s.length = atoi(argv[7]);
    s.from = 0;
    s.half_at = 0x45;
    s.end_at = 0x90;
    mem[0x80FC] = s.computer;
    mem[0x80FD] = s.skill;
    mem[0x80F2] = mem[0x80F3] = 10;
    mem[0xA890] = (uint8_t)s.length;
    mem[0xA891] = s.length >> 8;
    mem[0x80F4] = 0;
    pc = 0x8111;
    sp = 0x5E80;
    r8[A] = half;
    r8[F] = 0;
    iy = 0x5C3A;
    reg_i = 0x3F;
    if (half & 1) {                     /* the second half follows a first one */
        r8[A] = 0;
        while (pc != 0x817F)
            step();
        pc = 0x8111;
        sp = 0x5E80;
        r8[A] = half;
        mem[0x897D] = 1; mem[0x8990] = 5;
    }
    for (;;) {
        if (++steps > 20000000) {
            printf("the original hangs at %04x sp %04x in pass %d, over %d\n", pc, sp, pass, mem[0xA89F]);
            return 1;
        }
        if (pc == 0x8443) {
            r8[A] = noise;
            pc += 2;
            continue;
        }
        if (pc == 0x7D9A) {             /* a goal: nobody needs its text here */
            pc = pop();
            continue;
        }
        if (pc != 0x817F) {
            step();
            continue;
        }
        steps = 0;
        if (!pass)
            match_setup(&s);
        else
            match_pass();
        compare();
        if (bad) {
            printf("DIFFERENT after pass %d. ball %x,%x,%x holder %x place %d taker %x kind %d goals %d %d, keys before %02x %02x\n",
                pass, match.x, match.y, match.z, match.holder, match.place, match.taker, match.kind, goals[0], goals[1], keys[0], keys[1]);
            return 1;
        }
        if (match.taker && !was)
            ++events;
        was = match.taker;
        if (++pass > passes)
            break;
        noise = roll(256);
        for (n = 0; n != 2; ++n)
            if (chase && roll(5)) {
                /* a player who goes after the ball and kicks now and then */
                const man_t *m = &match.men[match.chosen_man[n]];
                uint8_t k2 = 0xFF, by = match.y >> 8;

                if (match.holder == m->id)
                    k2 = roll(6) ? (n ? ~0x10 : ~0x08) & (roll(4) ? 0xFF : ~(2 << roll(2))) : 0xE0 | roll(32);
                else {
                    if (match.x > m->x) k2 &= ~0x08;
                    if (match.x < m->x) k2 &= ~0x10;
                    if (by < m->y) k2 &= ~0x02;
                    if (by > m->y) k2 &= ~0x04;
                    if (!roll(12) || match.taker) k2 &= ~(1 | roll(8) << 1);
                }
                keys[n] = k2;
            } else if (--held[n] <= 0) {
                held[n] = 1 + roll(24);
                keys[n] = 0xFF & ~(2 << roll(4)) & (roll(3) ? 0xFF : ~(2 << roll(4))) & (roll(3) ? 0xFF : 0xFE);
            }
        for (k = 1 + roll(5); k; --k) {
            push(0x817F);
            pc = 0x89F0;
            n = sp;
            while (pc != 0x817F || sp != (uint16_t)(n + 2)) {
                /* the notes themselves take a long time here */
                if (pc == 0xB2FC)
                    pc = pop();
                else
                    step();
            }
            match_tick();
        }
        if (match.over || mem[0xA89F]) {        /* the original leaves the match after this pass */
            if (match.over == mem[0xA89F])
                break;
            printf("DIFFERENT end: original %d, ours %d\n", mem[0xA89F], match.over);
            return 1;
        }
        mem[0x8B44] = keys[0];
        mem[0x8B43] = keys[1];
        match.keys[0] = keys[0];
        match.keys[1] = keys[1];
        step();
    }
    printf("equal: %d passes, minute %02x, goals %d %d, %d free kicks\n", pass - 1, match.minute, goals[0], goals[1], events);
    return 0;
}
