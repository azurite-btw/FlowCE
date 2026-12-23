// The toolchain's function prologues and a faster division, run from RAM (.data, copied there when
// the app starts) in place of the library's in flash: a flash read takes ~10 cycles on the
// calculators before hardware revision M, a RAM read 4, and nearly every function calls one of the
// two prologues (12% of a calculation). Revision M's cached flash is as fast as RAM: with a modelled
// cache, all of this and the changes with it saved 3% of the time, against 16-20% without.
// GNU as syntax: CEdev v15 and later; older toolchains keep the library's.
#include "ramcode.h"
#if defined(TICE) && __clang_major__ >= 19
__asm__(
  ".section .data.ramcode,\"aw\",@progbits\n"
  ".global __frameset\n"
  "__frameset:\n"
  "  pop de\n"
  "  push ix\n"
  "  ld ix, 0\n"
  "  add ix, sp\n"
  "  add hl, sp\n"
  "  ld sp, hl\n"
  "  ex de, hl\n"
  "  jp (hl)\n"
  ".global __frameset0\n"
  "__frameset0:\n"
  "  pop hl\n"
  "  push ix\n"
  "  ld ix, 0\n"
  "  add ix, sp\n"
  "  jp (hl)\n"
  // int hl / int bc, all registers but hl kept. A vector's size is a division by sizeof(gen), 5, of
  // a multiple of it, ~1000 cycles in the boot code's loop. q = n * (1/5 mod 2^24) is n/5 when
  // 0 <= q <= (2^23-1)/5 (then 5q does not wrap, so n = 5q); otherwise, the boot code's division
  ".global __idivs\n"
  "__idivs:\n"
  "  push af\n"
  "  push de\n"
  "  push hl\n"
  "  ld hl, 5\n"
  "  or a, a\n"
  "  sbc hl, bc\n"
  "  pop hl\n"
  "  jr nz, 1f\n"
  "  push hl\n"
  "  push bc\n"
  "  ld bc, 0xCCCCCD\n"
  "  call __imulu\n"
  "  pop bc\n"
  "  ex de, hl\n"
  "  ld hl, 1677721\n"
  "  or a, a\n"
  "  sbc hl, de\n"
  "  pop hl\n"
  "  jr c, 1f\n"
  "  ex de, hl\n"
  "  pop de\n"
  "  pop af\n"
  "  ret\n"
  "1:\n"
  "  pop de\n"
  "  pop af\n"
  "  jp 0x00013C\n" // ti.idivs, in the boot code's jump table
  ".text\n"
);
#endif
