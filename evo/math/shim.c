/* The Evo's processor without the Evo: start, memory and system calls for run.py's emulator. A call to HOST(n) is answered there. */
#include <errno.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#define HOST(n) ((int (*)(int, const void *, int))(0x30000001u + 2 * (n)))
extern char __bss_start[], __bss_end[], _GLOBAL_OFFSET_TABLE_[];
void *__real_malloc(size_t); void __real_free(void *);
extern void (*__init_array_start[])(void), (*__init_array_end[])(void);
int main(int, char **);
void *__dso_handle;
char *heap_at, *heap_end; /* set by run.py, not in .bss */
unsigned heap_live, heap_peak;
static void *reserve;
__attribute__((used)) static void start(int argc, char **argv, char *heap, char *end) {
    memset(__bss_start, 0, (size_t)(__bss_end - __bss_start));
    heap_at = heap; heap_end = end;
    for (void (**f)(void) = __init_array_start; f < __init_array_end; f++) (*f)();
    reserve = __real_malloc(8192);
    exit(main(argc, argv));
}
__attribute__((naked, section(".text.entry"))) void _start(void) { __asm__("b start"); }
/* the C library calls these with its own values in r9 (strtod's malloc): the table's address back for as long as they run.
An app isn't told where its table is by any fixed address, so there the C library's part must be built as the app is. */
#define CALLED_BY_LIBC(name) __attribute__((naked)) void name(void) { __asm__("push {r9, lr}\nldr r9, 1f\nbl my_" #name "\npop {r9, pc}\n.align 2\n1: .word got_start"); }
CALLED_BY_LIBC(_sbrk) CALLED_BY_LIBC(__wrap_malloc) CALLED_BY_LIBC(__wrap_free) CALLED_BY_LIBC(__wrap_calloc) CALLED_BY_LIBC(__wrap_realloc)
#define MINE __attribute__((used)) static
MINE void *my__sbrk(ptrdiff_t n) {
    char *p = heap_at;
    if (n > heap_end - p) { errno = ENOMEM; return (void *)-1; }
    heap_at = p + n;
    return p;
}
/* what is allocated, headers included */
static void *count(void *p) { if (p && (heap_live += malloc_usable_size(p) + 4) > heap_peak) heap_peak = heap_live; return p; }
/* memory runs out: as src/allocator_custom.c does on the CE, the reserve is given back and giac asked to stop, once */
extern volatile _Bool _ZN4giac6ctrl_cE, _ZN4giac11interruptedE, _ZN4giac8oom_stopE;
MINE void *my___wrap_malloc(size_t n) {
    void *p = __real_malloc(n);
    if (!p && reserve) {
        HOST(3)(0, 0, (int)n);
        __real_free(reserve); reserve = 0;
        _ZN4giac6ctrl_cE = _ZN4giac11interruptedE = _ZN4giac8oom_stopE = 1;
        p = __real_malloc(n);
    }
    return count(p);
}
MINE void my___wrap_free(void *p) { if (p) heap_live -= malloc_usable_size(p) + 4; __real_free(p); }
MINE void *my___wrap_calloc(size_t a, size_t b) { void *p = my___wrap_malloc(a * b); return p ? memset(p, 0, a * b) : p; }
MINE void *my___wrap_realloc(void *p, size_t n) {
    if (!p) return my___wrap_malloc(n);
    void *q = my___wrap_malloc(n); size_t o = malloc_usable_size(p);
    if (q) { memcpy(q, p, o < n ? o : n); my___wrap_free(p); }
    return q;
}
int _write(int fd, const void *b, int n) { return HOST(1)(fd, b, n); }
void _exit(int c) { HOST(0)(c, 0, 0); for (;;) { } }
int clock_gettime(clockid_t c, struct timespec *t) { unsigned long long us = 0; (void)c; HOST(2)(0, &us, 0); t->tv_sec = (time_t)(us / 1000000); t->tv_nsec = (long)(us % 1000000) * 1000; return 0; }
int setitimer(int w, const struct itimerval *restrict a, struct itimerval *restrict b) { (void)w; (void)a; (void)b; return 0; }
int _open(const char *n, int f, int m) { (void)n; (void)f; (void)m; errno = ENOENT; return -1; }
int _read(int fd, void *b, int n) { (void)fd; (void)b; (void)n; return 0; }
int _close(int fd) { (void)fd; return -1; }
int _lseek(int fd, int o, int w) { (void)fd; (void)o; (void)w; return 0; }
int _fstat(int fd, struct stat *s) { (void)fd; s->st_mode = S_IFCHR; return 0; }
int _isatty(int fd) { (void)fd; return 1; }
int _kill(int p, int s) { (void)p; _exit(128 + s); return -1; }
int _getpid(void) { return 1; }
