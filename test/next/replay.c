/* The rules on this computer with what the Next did.
 *
 * usage: replay MEM.BIN LOG HALF COMPUTER SKILL LENGTH KIT1 KIT2 KIT3 KIT4
 *
 * Compile it with -fpack-struct=1, as the Next has the state. LOG is that of probe.lua. Each pass gets the same keys and ticks. After it, `match` must be
 * the same, byte for byte. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

match_t match;
volatile uint8_t sound_note, sound_new, sound_kind;
setup_t setup;
static match_t theirs, before;
static uint8_t memory[65536], rom[256];
void orig_copy(void *to, uint16_t from, uint16_t len) { memcpy(to, memory + from, len); }
uint8_t rom_get(uint8_t n) { return rom[n]; }
static uint8_t more;           /* men who turned after the one that took a random number */
uint8_t noise_get(void) { return theirs.round_count - 1 + more; }
void goal_scored(uint8_t right) { (void)right; }

static void hex(uint8_t *to, const char *s, int n)
{
    unsigned v;

    while (n--) {
        sscanf(s, "%2x", &v);
        *to++ = v;
        s += 2;
    }
}

int main(int argc, char **argv)
{
    static char line[4096];
    FILE *f = fopen(argv[1], "rb");
    int ticks, frame, at, pass = 0, n, first = 0, last = 0;

    if (argc < 2) {
        printf("%d\n", (int)sizeof(match_t));
        return 0;
    }
    fread(memory, 1, 65536, f);
    fclose(f);
    setup.half = atoi(argv[3]);
    setup.computer = atoi(argv[4]);
    setup.skill = atoi(argv[5]);
    setup.length = strtol(argv[6], 0, 0);
    for (n = 0; n != 4; ++n)
        setup.kit[n] = atoi(argv[7 + n]);
    setup.half_at = 0x45;
    setup.end_at = 0x90;
    tables_load();
    match_begin();
    f = fopen(argv[2], "r");
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "ROM ", 4))
            hex(rom, line + 4, 256);
        if (sscanf(line, "P %d %d %n", &ticks, &frame, &at) != 2)
            continue;
        hex((uint8_t *)&theirs, line + at, sizeof theirs);
        if (!first) {
            first = frame;          /* how it starts */
            if (memcmp(&match, &theirs, sizeof match))
                printf("DIFFERENT at the start\n");
            continue;
        }
        last = frame;
        while (ticks--)
            match_tick();
        match.keys[0] = theirs.keys[0];
        match.keys[1] = theirs.keys[1];
        before = match;
        for (more = 0; more != 8; ++more) {
            match = before;
            match_pass();
            if (!memcmp(&match, &theirs, sizeof match))
                break;
        }
        ++pass;
        if (memcmp(&match, &theirs, sizeof match)) {
            printf("DIFFERENT after pass %d, frame %d:", pass, frame);
            for (n = 0; n != sizeof match; ++n)
                if (((uint8_t *)&match)[n] != ((uint8_t *)&theirs)[n])
                    printf(" [%d] %02x not %02x", n, ((uint8_t *)&theirs)[n], ((uint8_t *)&match)[n]);
            printf("\n");
            return 1;
        }
    }
    printf("equal: %d passes in %d frames, minute %02x, ball %d,%d\n", pass, last - first, match.minute, match.x, match.y >> 8);
    return pass == 0;
}
