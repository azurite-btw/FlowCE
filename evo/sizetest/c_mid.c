#include "sizetest.h"
__attribute__((noinline)) int mid_check(int x) { return x * 5 + 1; }
__attribute__((noinline)) u32 bad_word(const u32 *p, const u32 *end, u32 seed) {
    for (u32 i = 0; p + i < end; i++) if (((const volatile u32 *)p)[i] != FILL(i, seed)) return i;
    return ~0u;
}
