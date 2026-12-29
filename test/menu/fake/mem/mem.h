#include <stdint.h>
extern uint8_t mmu[8], ram[224][8192];
static inline uint8_t *SP_PTR(uint16_t a) { return ram[mmu[a >> 13]] + (a & 0x1FFF); }
#define SP_BANK16(n) (n)
static inline void *sp_far16(void *(*fn)(void), uint8_t page) { (void)page; return fn(); }
