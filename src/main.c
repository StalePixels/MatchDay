/* The start-up, then the menus, which never return. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "game/game.h"
#include "rules/rules.h"

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    z80_outp(0xFE, 0);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0x00);
    if (load_group(GROUP_LOW) != SPO_OK || load_group(GROUP_HIGH) != SPO_OK || FAR_LOAD(load_all))
        stop();
    machine_first();
    sounds_first();
    FAR_RULES((sp_far16_fn_t)tables_load);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_isr);
    FAR_MENU(menu_run);
    for (;;)
        ;
}
