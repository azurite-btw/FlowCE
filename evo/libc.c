/* What FlowCE needs of the C library otherwise than the SDK (or newlib) has it. */
#include <stdlib.h>
#include <string.h>
/* The sort is stable, as on the PC (glibc): equal terms keep their order. newlib's also keeps its own values in r9 while it calls the
comparison, and an app's code finds its address table through r9: this one is compiled as the app is. Binary insertion.
shortcut: moves grow with n*n, a merge sort if thousands of elements are ever sorted */
void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *)) {
    char *b = base, t[size ? size : 1];
    for (size_t i = 1; i < n; i++) {
        size_t lo = 0, hi = i;
        char *x = b + i * size;
        if (cmp(x - size, x) <= 0) continue;
        while (lo < hi) { size_t m = (lo + hi) / 2; if (cmp(b + m * size, x) <= 0) lo = m + 1; else hi = m; }
        memcpy(t, x, size); memmove(b + (lo + 1) * size, b + lo * size, (i - lo) * size); memcpy(b + lo * size, t, size);
    }
}
/* 31 bits, as giac takes them (first.h's RAND_MAX): with the SDK's 15 its random polynomials are all 0 and factor(x^8-1) never ends */
static unsigned state = 1;
void srand(unsigned seed) { state = seed ? seed : 1; }
int rand(void) { state ^= state << 13; state ^= state >> 17; state ^= state << 5; return (int)(state >> 1); }
