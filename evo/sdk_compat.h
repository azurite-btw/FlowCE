// Before every C++ file of FlowCE in an app: the SDK's C headers lack a few things that giac and the PC build's test code name.
// (sys/types.h is still the compiler's own: without its time_t, which isn't the SDK's)
#include <time.h>
#include <math.h>
#undef iszero // (giac has a function of that name)
#define _TIME_T_DECLARED
#define __time_t_defined
#include <sys/types.h>
#include <sys/_timespec.h>
#define CLOCK_MONOTONIC ((clockid_t)4)
extern "C" {
  int clock_gettime(clockid_t,struct timespec *);
  int getchar(void);
  static inline char * getenv(const char *){ return 0; }
}
