/* src/menu on this computer.
 *
 * usage: host ROM MEM.BIN FRAMES EVERY "FROM TO ROW BIT;..." FOLDER
 *
 * MEM.BIN is the original's memory. Row 0 is that of CAPS SHIFT. A match ends at once, with
 * the score 0 to 0. It saves the screen of the texts at every EVERYth frame. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arch/zxn.h"
#include "../../src/menu/inside.h"
#include "rules/rules.h"

uint8_t mmu[8], ram[224][8192];
static uint8_t memory[65536];
static struct { int from, to, row, bit; } key[400];
static int keys, now, last, every;
static const char *folder;

volatile uint8_t frames;
int16_t frame_time = 1108;
game_t game;
setup_t setup;
match_t match;
uint8_t kits[8], key_ports[28], view_frames;

void frame_wait(void)
{
    char path[512];
    FILE *f;

    ++now;
    if (now % every == 0) {
        snprintf(path, sizeof path, "%s/%05d.scr", folder, now);
        f = fopen(path, "wb");
        fwrite(ram[PAGE_SCREEN], 1, 6912, f);
        fclose(f);
    }
    if (now >= last)
        exit(0);
}

uint8_t keys_row(uint8_t row)
{
    int n;
    uint8_t v = 0;

    for (n = 0; n != keys; ++n)
        if (key[n].row == row && now >= key[n].from && now < key[n].to)
            v |= 1 << key[n].bit;
    return v;
}

void orig_copy(void *to, uint16_t from, uint16_t len) { memcpy(to, memory + from, len); }
uint8_t orig_get(uint16_t from) { return memory[from]; }
void colours_load(uint8_t select, uint16_t from) { (void)select; (void)from; }
void border_set(uint8_t n) { (void)n; }
void beep(uint8_t n) { (void)n; }
uint8_t match_run(void) { return 1; }
void *view_off(void) { return 0; }
void *view_figures(void) { return 0; }
void *view_kits(void) { return 0; }

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    const char *s = argv[5];
    int n;

    (void)argc;
    mmu[0] = 0; mmu[1] = 1; mmu[2] = 10; mmu[3] = 11;
    fread(ram[0], 1, 16384, f);
    fclose(f);
    f = fopen(argv[2], "rb");
    fread(memory, 1, 65536, f);
    fclose(f);
    last = atoi(argv[3]);
    every = atoi(argv[4]);
    folder = argv[6];
    while (sscanf(s, "%d %d %d %d%n", &key[keys].from, &key[keys].to, &key[keys].row, &key[keys].bit, &n) == 4) {
        ++keys;
        s += n;
        if (*s++ != ';')
            break;
    }
    menu_run();
    return 0;
}

/* The trophy does not count: the menu is there at frame 0. */
void trophy_show(void) { now = 0; }
void ticks_missed(void) {}
