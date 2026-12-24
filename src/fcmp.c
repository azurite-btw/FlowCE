// The float comparisons of the whole app: tools/dev/fcmp_ir.py turns each into a call of these at the link step.
// By the bits, as whole numbers: no call of the OS's comparison. (A float comparison written here would call itself.)
#include <string.h>
#include <stdbool.h>
#ifdef TICE
#define FCMP __attribute__((const, used, noinline))
#define INF 0x7f800000l // beyond it, on either side: not a number
static inline long order(float f){ long i; memcpy(&i, &f, 4); return i < 0 ? (long)(0x80000000ul - (unsigned long)i) : i; } // (-0 is 0)
FCMP bool flt_olt(float a, float b){ const long x = order(a), y = order(b); return x < y && x >= -INF && y <= INF; }
FCMP bool flt_ole(float a, float b){ const long x = order(a), y = order(b); return x <= y && x >= -INF && y <= INF; }
FCMP bool flt_oeq(float a, float b){ const long x = order(a), y = order(b); return x == y && x >= -INF && x <= INF; }
#endif
