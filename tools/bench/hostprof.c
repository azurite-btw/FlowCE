// LD_PRELOAD sampling profiler for the PC build: raw stacks (frame pointers) every 0.5 ms of CPU to $HOSTPROF. Read by hostprof.py.
#define _GNU_SOURCE
#include <signal.h>
#include <stdlib.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>
#include <fcntl.h>
static int fd; static char *top;
static void h(int s, siginfo_t *i, void *u) {
  greg_t *r = ((ucontext_t *)u)->uc_mcontext.gregs; unsigned long b[402]; int n = 1; b[n++] = r[REG_RIP];
  char *sp = (char *)r[REG_RSP]; unsigned long *f = (unsigned long *)r[REG_RBP];
  while (n < 401 && (char *)f >= sp && (char *)f < top - 16 && !((unsigned long)f & 7)) { b[n++] = f[1]; if ((unsigned long *)f[0] <= f) break; f = (unsigned long *)f[0]; }
  b[0] = n - 1; if (write(fd, b, n * 8)) {}
}
__attribute__((constructor)) static void go(void) {
  char *p = getenv("HOSTPROF"); if (!p) return; top = (char *)environ;
  fd = open(p, O_CREAT | O_TRUNC | O_WRONLY, 0644); struct sigaction a = {0}; a.sa_sigaction = h; a.sa_flags = SA_SIGINFO | SA_RESTART; sigaction(SIGPROF, &a, 0);
  struct itimerval t = {{0, 500}, {0, 500}}; setitimer(ITIMER_PROF, &t, 0);
}
