#include "evo_api.h"
/* word i of a filler: different everywhere, so a part that is missing, repeated or moved shows (build.py) */
#define FILL(i, seed) (((i) + 1u) * 0x9E3779B1u ^ (seed))
extern const u32 fill1[], fill1_end[], fill2[], fill2_end[];
int mid_check(int x);
int end_check(int x);
u32 bad_word(const u32 *p, const u32 *end, u32 seed); /* the first wrong word, ~0: none */
