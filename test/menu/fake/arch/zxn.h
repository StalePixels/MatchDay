/* The part of the Next that src/menu needs, for a computer: a memory of 224 pages. */
#include <stdint.h>
extern uint8_t mmu[8], ram[224][8192];
#define ZXN_READ_MMU2() mmu[2]
#define ZXN_READ_MMU3() mmu[3]
#define ZXN_WRITE_MMU2(v) (mmu[2] = (v))
#define ZXN_WRITE_MMU3(v) (mmu[3] = (v))
#define ZXN_WRITE_REG(r, v) ((void)(v))
enum { REG_TILEMAP_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0 };
