#pragma once
// RAMFUNC: a small function called all the time runs from RAM (src/ramcode.c tells why). Each byte
// is one less for the heap, so only the ones a profile shows.
#if defined(TICE) && !defined(HOSTGIAC) && __clang_major__ >= 19
#define RAMFUNC __attribute__((section(".data.ramfunc"), noinline))
// the same for a routine kept as an array of machine code (ui_blit_code.h)
#define RAMCODE_ARRAY __attribute__((section(".data.ramarray")))
#else
#define RAMFUNC
#define RAMCODE_ARRAY const
#endif
