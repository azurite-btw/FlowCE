/* newlib's qsort keeps its own values in r9 while it calls the comparison, and an app's code finds its address table through r9: so the
port has its own, compiled as the app is. Binary insertion: equal elements keep their order, as on the PC (glibc).
shortcut: moves grow with n*n, a merge sort if thousands of elements are ever sorted */
#include <stdlib.h>
#include <string.h>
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
