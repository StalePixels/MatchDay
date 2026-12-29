/* Runs the original's menus in the test's own 48K Spectrum.
 *
 * usage: original ROM MEMORY FRAMES EVERY "FROM TO ROW BIT;..." FOLDER
 *
 * The same arguments as test/menu/host.c. Row 8 is a Kempston joystick. It saves the screen at
 * every EVERYth frame. */
#include <stdio.h>
#include <string.h>
#include "z80.h"

static int frame, keys;
static struct { int from, to, row, bit; } key[400];

static uint8_t port_in(uint16_t port)
{
    int n;
    uint8_t v = 0;

    if ((port & 255) == 0x1F) {
        for (n = 0; n != keys; ++n)
            if (key[n].row == 8 && frame >= key[n].from && frame < key[n].to)
                v |= 1 << key[n].bit;
        return v;
    }
    if (port & 1)
        return 0xFF;
    for (n = 0; n != keys; ++n)
        if (key[n].row != 8 && frame >= key[n].from && frame < key[n].to && !(port >> 8 & 1 << key[n].row))
            v |= 1 << key[n].bit;
    return ~v & 0xBF;
}

static void port_out(uint16_t port, uint8_t v) { (void)port; (void)v; }

int main(int argc, char **argv)
{
    static uint8_t rom[16384];
    char path[512];
    const char *s = argv[5];
    FILE *f = fopen(argv[1], "rb");
    int last = atoi(argv[3]), every = atoi(argv[4]), n;
    uint64_t next = FRAME_T;

    (void)argc;
    fread(rom, 1, 16384, f);
    fclose(f);
    f = fopen(argv[2], "rb");
    fread(mem, 1, 65536, f);
    fclose(f);
    memcpy(mem, rom, 16384);
    while (sscanf(s, "%d %d %d %d%n", &key[keys].from, &key[keys].to, &key[keys].row, &key[keys].bit, &n) == 4) {
        ++keys;
        s += n;
        if (*s++ != ';')
            break;
    }
    pc = 0x71F6;
    sp = 0x5E93;
    iy = 0x5C3A;
    reg_i = 0x3F;
    while (frame < last) {
        if (now >= next) {
            next += FRAME_T;
            ++frame;
            if (iff1) {
                iff1 = 0;
                halted = 0;
                push(pc);
                pc = reg_i == 0x3F ? 0x38 : mem[reg_i << 8 | 255] | mem[(reg_i << 8 | 255) + 1] << 8;
                now += 13;
            }
            if (frame % every == 0) {
                snprintf(path, sizeof path, "%s/%05d.scr", argv[6], frame);
                f = fopen(path, "wb");
                fwrite(mem + 0x4000, 1, 6912, f);
                fclose(f);
            }
        }
        step();
    }
    return 0;
}
