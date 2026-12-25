// The input line's arrows by the noted positions (mi_caret, mi_move) against the full search, at every position of each
// line of the files given. g++ -O2 -DMI_TEST -DHOSTGIAC -Isrc tools/dev/caret_test.cc src/mathinput.cc -o x && x <files>
#include "mathinput.h"
#include <stdio.h>
#include <string.h>
extern int mi_test_errors; // (MI_TEST)
static int width(const char * s, int n, int sm, int st) { // proportional, as the real fonts
  int w = 0;
  for (int i = 0; i < n; ++i) if ((s[i] & 0xC0) != 0x80) w += (sm ? 4 : 7) + (s[i] * 7 + st) % 5;
  return w;
}
int main(int argc, char ** argv) {
  static const char * const extra[] = {
  "[[1,2],[3,4]]", "[[,],[,]]", "[[],[]]", "1+[[1,,3],[4,5,]]^2", "[[x/2,1],[3", "det([[1,2],[3,4]])+1", "tran([[1,2],[3,4]])*x",
  "matpow([[1,2],[3,4]],n+1)", "matpow(a+b,2)", "floor(x/2)+ceil(x)", "floor()", "conj(z+1)/2", "binomial(n,k+1)*x", "binomial(,)", "product(1/k,k,1,n)+1", "product(,k,,)","", "x", "sqrt()", "()/()", "integrate(,x)", "integrate(,x,,)", "sum(,k,,)", "limit(,x,)", "ans()+1", "x^()", "[[1,2],[3,4]]",
    "diff(,x)", "2_m", "x<=2", "((x)", "abs(x", "1/2/3", "e^(x^(2))", "log(8,2)", "surd(x,3)", "\xCF\x80x", "sin()^2", ",", "x+y=1,x-y=3", ",,", "x/2=1,,y^2=(3)/(4)",
    "subst(,x=)", "5+subst(x^(2)+1,x=3)+1", "subst(x*y,x=2,y=3)", "2*subst((1)/(x),x=)", "subst(x^(2),x=2,)", "subst(x,x", "subst(subst(x*y,x=2),y=(1)/(2))"};
  mi_metrics M[3];
  M[0] = mi_default_metrics; M[1] = mi_default_metrics;
  M[1].wf = width; M[1].big.asc = 20; M[1].big.desc = 6; M[1].flags = MI_F_CALLBOX | MI_F_HINTS;
  M[2] = M[1]; M[2].flags |= MI_F_SYSTEM; // (x+y=1,x-y=3 after a brace)
  long n = 0, bad = 0;
  int texts = 0;
  char b[4096];
  for (int f = 0; f < argc; ++f) {
    FILE * F = f ? fopen(argv[f], "r") : 0;
    if (f && !F) { printf("cannot read %s\n", argv[f]); return 1; }
    for (unsigned k = 0; f ? fgets(b, sizeof b, F) != 0 : k < sizeof extra / sizeof *extra; ++k) {
      if (!f) strcpy(b, extra[k]);
      b[strcspn(b, "\t\r\n")] = 0;
      const int l = strlen(b);
      ++texts;
      for (int j = 0; j < 3; ++j) {
        const mi_metrics other = M[j]; // (the same sizes elsewhere: not the noted ones, the full search)
        mi_layout A, B;
        mi_build(b, l, 0, M[j], A);
        for (int c = 0; c <= l; ++c) {
          for (int dir = 0; dir < 2; ++dir) {
            const int q = mi_move(b, l, c, dir, M[j]);
            if (q != mi_move(b, l, c, dir, other)) { if (++bad < 9) printf("move %d from %d: %s\n", dir, c, b); }
            ++n;
          }
          const bool ok = mi_caret(b, l, c, M[j], A);
          if (!ok && l <= 160) { if (++bad < 9) printf("not noted: %s\n", b); }
          mi_build(b, l, c, other, B);
          if (ok && (A.cx != B.cx || A.cy != B.cy || A.ch != B.ch)) { if (++bad < 9) printf("caret at %d: %s\n", c, b); }
          mi_build(b, l, 0, M[j], A);
        }
      }
    }
    if (F) fclose(F);
  }
  printf("%d texts, %ld moves, %ld differ, %d layout errors\n", texts, n, bad, mi_test_errors);
  return bad || mi_test_errors;
}
