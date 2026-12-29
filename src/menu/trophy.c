/* The trophy, before the first menu. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "layer2/layer2.h"
#include "inside.h"

#define TROPHY_WAIT 588         /* frames, as the original */

void trophy_show(void)
{
    uint8_t n, old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3();
    uint16_t left;

    /* the loading screen stays until somebody presses a key */
    do
        frame_wait();
    while (!any_key());
    sp_l2_hide();
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU2(PAGE_TROPHY + n);
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + n);
        sp_dma_copy(SP_PTR(WINDOW2), SP_PTR(WINDOW3), 8192);
    }
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, COLOURS_TROPHY);
    sp_l2_show();
    for (left = TROPHY_WAIT; left; --left)
        frame_wait();
}
