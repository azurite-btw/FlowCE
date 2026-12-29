// focus_steps.cc - the steps screen (the steps build, FLOWCE_STEPS): a calculation's steps
// (steps.cc) as a worked example, down the screen with room around each step: the problem, then
// for each step its number, its name and the rule it uses (gray) on the left, its working
// (u = x   dv = sin(x) dx) and what it gives in the middle; a line going on with an equation has
// its = under the = above. A part worked out inside a step (an integral within) is a step of its
// own, then "Back to step n" goes on with the step it was for. The answer last, in a box. The
// step being read is highlighted: up/down (left/right) go to the step before/after. EXIT, CLEAR,
// EXE: back. Enter after a derivative or an integral opens it (console.cc). The PC tools draw it
// too (tools/hostgiac -V).
#include <string.h>
#include <stdlib.h>
#include <string>
#include <giac/giacPCH.h> // first: its "#define std ustl", as in main.cc
#include "k_csdk.h"       // GetKey, the key codes
#include "focus.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_fontdata.h"
#include "ui_math.h"
extern "C" volatile unsigned char focus_phase; // focus.cc: timing probe (tools/emu/phases.py: 130 the steps, 131 their layout, 132 laid out)
#include "steps.h"
#include "answer.h"
#include "analyze.h"

extern giac::context * contextptr;
namespace giac { extern bool (*control_c_hook)(); }
extern "C" { extern volatile char oom_hit; } // allocator_custom.c: memory ran out
void oom_rearm(); // main.cc: the memory reserve, taken again
#ifdef ANDEBUG // (a test build: #define ANDEBUG at the top of this file)
#include <stdio.h>
#define ADBG(...) sprintf((char *)0xFB0000, __VA_ARGS__)
#endif
#if !defined HOSTGIAC || defined FLOWCE_EVO
extern int dconsole_mode; // console.cc: 0, giac's notes ("Unable to isolate x...") go nowhere
static void quiet(int on) { dconsole_mode = !on; }
#else
static void quiet(int) {}
#endif

static bool starts(const char * s, const char * p) { return !strncmp(s, p, strlen(p)); }
// the name in s (its length in vn) besides the calls: the first one; 0 if there is none, or, when one
// is set, if a different second one is met (3x+2=11: x; x+y: 0 for one, x for any number)
static const char * names(const char * s, int & vn, bool one) {
  const char * v = 0;
  for (const char * p = s; *p;) {
    if (!isalpha((unsigned char)*p) && *p != '_') { ++p; continue; }
    const char * q = p;
    while (isalnum((unsigned char)*q) || *q == '_') ++q;
    if (*q != '(') {
      if (!v) { v = p; vn = q - p; }
      else if (one && (q - p != vn || strncmp(v, p, vn))) return 0;
    }
    p = q;
  }
  return v;
}
// the substrings the checks refuse, each with the checks it is refused by (bits): solve( and factor(
// (NA), factor( only (NF: x in sqrt( and /( stay possible for solve( ), one_name (N1), ineq_able (NI);
// a line holding one of a check's is not for it (sin(x), x^(y), x<2: not an equation in one letter)
enum { NA = 1, NF = 2, N1 = 4, NI = 8 };
static bool refused(const char * s, int who) {
  static const struct { const char * w; unsigned char m; } no[] = {
    {"<", NA}, {">", NA}, {"[", NA | NI}, {"abs(", NA | N1}, {"surd(", NA | NI}, {"log", NA | N1 | NI}, {"ln(", NA | N1 | NI},
    {"exp(", NA | N1 | NI}, {"sin(", NA | N1 | NI}, {"cos(", NA | N1 | NI}, {"tan(", NA | N1 | NI}, {"^(", NA | N1 | NI},
    {"e^", NA | N1 | NI}, {"!", NA | NI}, {"%", NA | NI}, {"|", NA}, {"sqrt(", NF | N1 | NI}, {"/(", NF}, {"=>", NI}, {":=", NI}};
  for (unsigned k = 0; k < sizeof(no) / sizeof(no[0]); ++k) if ((no[k].m & who) && strstr(s, no[k].w)) return true;
  return false;
}
// a calculation the steps screen can show: a derivative, an integral, a limit, a sum, a Taylor
// polynomial, also inside another command (subst(diff(f,x,3),x=0), solve(diff(f,x)=0,x): the
// steps take the calculus part first, then the rest); an application (area, volume...)
// (DeltaCE) solve( and factor( typed as such: steps for a polynomial in one letter only (steps.cc's
// equations and factoring), told from the text: the chip and Enter promised steps for every solve,
// and "No steps" came back for inequalities, systems, |x|, roots, logs (the user, in class)
static int alg_able(const char * s) {
  int d = 0; // the call is the whole line: factor(Ans)x^2-5x+6 is a product, not factoring (its steps: none)
  const char * c = strchr(s, '(');
  for (; c && *c; ++c) if (*c == '(') ++d; else if (*c == ')' && !--d) break;
  if (!c || !*c || c[1]) return 0;
  // (solve: square roots and x in a denominator too, the radical and rational equations; one root a side)
  const bool eq = starts(s, "solve(");
  if (refused(s, eq ? NA : NA | NF)) return 0;
  if (eq) { int n = 0; for (const char * p = s; (p = strstr(p, "sqrt(")); ++p) ++n; if (n > 2) return 0; }
  int vn = 0; // one name besides the calls (3x+2=11 and its x: x); factor: any number (x^2-y^2)
  const char * v = names(s, vn, eq);
  for (const char * p = s; (p = strpbrk(p, "/^")); ++p) // (factor(1/x): x in a denominator; 2^x: in an exponent)
    if (isalpha((unsigned char)p[1]) && (*p == '^' || !eq)) return 0;
  if (v && starts(s, "solve(") && !strncmp(s + 6, v, vn) && s[6 + vn] == '=') { // x=5: already solved
    const char * r = s + 7 + vn, * e = strrchr(r, ','); // (its right side: up to ",x)")
    bool again = false;
    for (const char * p = r; *p && (!e || p < e); ++p)
      if (!strncmp(p, v, vn) && !isalnum((unsigned char)p[vn]) && (p == r || (!isalpha((unsigned char)p[-1]) && p[-1] != '_'))) again = true; // (2b: b)
    if (!again) return 0;
  }
  return v != 0;
}
// solutions in decimals, none typed: found by numbers (x^5-x-1=0), no steps lead there. Complex ones of solve(...): its steps say no real solution
static int by_number(const char * s, const char * ans) {
  if (!ans || strchr(s, '.')) return 0;
  for (const char * p = ans; *p;) {
    const int n = strcspn(p, ",");
    if (memchr(p, '.', n) && (*s == 'c' || !memchr(p, 'i', n))) return 1;
    p += n + (p[n] == ',');
  }
  return 0;
}
// (DeltaCE) one name besides the calls, no function of it (x^2+6x+5, propfrac((x^3+1)/(x-2)))
static int one_name(const char * s) {
  if (refused(s, N1)) return 0;
  int vn;
  return names(s, vn, true) != 0;
}
// (DeltaCE) the steps' systems, exponential, log and trig equations, told from the text too. v: the
// one name besides the calls, pi and e (e^x); its every place inside the argument of a call of fs
// (log(x-3), sin(2x)) or in an exponent (2^(x+1), e^x): x+e^x and x*sin(x) are not theirs
static bool has(const char * s, const char * const * w, unsigned n) {
  for (unsigned k = 0; k < n; ++k) if (strstr(s, w[k])) return true;
  return false;
}
static int inside(const char * s, const char * const * fs, unsigned nf, bool expo) {
  const char * v = 0;
  int vn = 0, allow = 0, d = 0;
  unsigned char st[24];
  const char * end = s + strlen(s); // (solve(...,x): up to its x)
  for (const char * p = s; *p; ++p) {
    if (*p == '(') ++d; else if (*p == ')') --d; else if (*p == ',' && d == 1) end = p;
  }
  d = 0;
  for (const char * p = s; p < end; ++p) {
    if (*p == '(') {
      if (d == 24) return 0;
      bool a = expo && p > s && p[-1] == '^';
      for (unsigned k = 0; k < nf && !a; ++k) { const int n = strlen(fs[k]); a = p - s >= n && !strncmp(p - n, fs[k], n) && (p - n == s || !(isalpha((unsigned char)p[-n - 1]) || p[-n - 1] == '_')); } // (2sin(x))
      st[d++] = a; allow += a;
      continue;
    }
    if (*p == ')') { if (d) allow -= st[--d]; continue; }
    if (!isalpha((unsigned char)*p) || (p > s && (isalpha((unsigned char)p[-1]) || p[-1] == '_'))) continue; // (2x: x)
    const char * q = p;
    while (isalnum((unsigned char)*q) || *q == '_') ++q;
    const int n = q - p;
    if (*q != '(' && !(n == 2 && !strncmp(p, "pi", 2)) && !(n == 1 && *p == 'e' && *q == '^')) {
      if (!v) { v = p; vn = n; }
      else if (n != vn || strncmp(v, p, n)) return 0; // (two names)
      if (!allow && !(expo && p > s && p[-1] == '^')) return 0; // (x outside: x+e^x)
    }
    p = q - 1;
  }
  return v != 0;
}
// -1: none of these (alg_able's then)
static int more_able(const char * s) {
  static const char * const bad[] = {"<", ">", "!", "%", "|", "abs(", "sqrt(", "surd(", "asin(", "acos(", "atan(", "sec(", "csc(", "cot("};
  static const char * const trig[] = {"sin(", "cos(", "tan("};
  static const char * const logs[] = {"log", "ln(", "exp(", "e^"};
  const unsigned nb = sizeof(bad) / sizeof(bad[0]);
  if (starts(s, "solve([")) { // a system: no calls, no x in a denominator, whole numbers and fractions
    if (strchr(s, '.') || has(s, bad, nb)) return 0;
    for (const char * p = s + 6; (p = strchr(p, '(')); ++p) if (isalpha((unsigned char)p[-1])) return 0; // (2(x+1): yes; a call: no)
    return 1;
  }
  // (sqrt(3) tan(x) = 1: a number; x in sqrt( or abs(: outside the calls, no)
  if (has(s, trig, 3)) {
    if (has(s, bad, 5) || has(s, bad + 7, nb - 7) || has(s, logs, 4) || strstr(s, "^(") || strchr(s, '[')) return 0;
    if (!giac::angle_radian(contextptr)) return 0; // (the steps' angles: radians)
    static const char * const tn[] = {"sin", "cos", "tan"};
    return inside(s, tn, 3, false);
  }
  bool e = has(s, logs, 4);
  for (const char * p = s; !e && (p = strchr(p, '^')); ++p) e = isalpha((unsigned char)p[1]) || p[1] == '(';
  if (!e) return -1;
  static const char * const fs[] = {"log", "log10", "logb", "ln", "exp"};
  if (has(s, bad, 5) || has(s, bad + 7, nb - 7) || strchr(s, '[')) return 0;
  return inside(s, fs, 5, true) ? 1 : -1;
}
// (DeltaCE) a division of polynomials typed, (x^3-8)/(x-2): its methods (steps.cc div_of: long
// division, synthetic division, factor and cancel). Each side's degree in the one name as written:
// sums, products (2x(x+1) too), whole powers, parentheses; -1 if not a polynomial ((x+1)/2, x^n)
static int tdeg(const char *& p, const char * e);
static int tprim(const char *& p, const char * e) {
  int d;
  if (p < e && *p == '(') { ++p; d = tdeg(p, e); if (d < 0 || p >= e || *p != ')') return -1; ++p; }
  else if (p < e && isalpha((unsigned char)*p)) { while (p < e && (isalnum((unsigned char)*p) || *p == '_')) ++p; d = 1; }
  else if (p < e && isdigit((unsigned char)*p)) { while (p < e && isdigit((unsigned char)*p)) ++p; d = 0; }
  else return -1;
  if (p < e && *p == '^') {
    if (++p >= e || !isdigit((unsigned char)*p)) return -1;
    int k = 0;
    while (p < e && isdigit((unsigned char)*p) && k < 1000) k = 10 * k + *p++ - '0';
    d *= k;
  }
  return d;
}
static int tdeg(const char *& p, const char * e) {
  int d = 0;
  if (p < e && (*p == '-' || *p == '+')) ++p;
  for (;;) {
    int t = 0;
    for (bool first = true;; first = false) { // a term: its factors' degrees added
      if (!first && p < e && *p == '*') ++p;
      else if (!first && !(p < e && (*p == '(' || isalnum((unsigned char)*p)))) break;
      const int f = tprim(p, e);
      if (f < 0) return -1;
      t += f;
    }
    if (t > d) d = t;
    if (p < e && (*p == '+' || *p == '-')) ++p; else break;
  }
  return d;
}
static int text_deg(const char * a, const char * b) { const char * p = a; const int d = tdeg(p, b); return p == b ? d : -1; }
// the one top-level / of s[0,n), 0 if none or several
static const char * top_slash(const char * s, const char * e) {
  const char * sl = 0;
  int d = 0;
  for (const char * p = s; p < e; ++p) {
    if (*p == '(') ++d;
    else if (*p == ')') --d;
    else if (*p == '/' && !d) { if (sl) return 0; sl = p; }
  }
  return sl;
}
// the top's degree not lower than the bottom's (long division), or a factor cancelled: the answer
// ans has a bottom of lower degree ((x+2)/(x^2-4) is 1/(x-2))
static int div_able(const char * s, const char * ans) {
  if (!one_name(s)) return 0;
  for (const char * p = s; *p; ++p)
    if (strchr("=,[<>!|.%", *p) || (*p == '(' && p > s && (isalnum((unsigned char)p[-1]) || p[-1] == '_'))) return 0; // (no calls, no decimals)
  const char * e = s + strlen(s), * sl = top_slash(s, e);
  if (!sl || sl == s || sl + 1 == e) return 0;
  const int dn = text_deg(s, sl), dd = text_deg(sl + 1, e);
  if (dn < 0 || dd < 1) return 0;
  if (dn >= dd) return 1;
  if (!ans) return 0;
  const char * ae = ans + strlen(ans), * as = top_slash(ans, ae);
  const int ad = !strchr(ans, '/') ? text_deg(ans, ae) >= 0 ? 0 : -1 : as ? text_deg(as + 1, ae) : -1;
  return ad >= 0 && ad < dd;
}
// (DeltaCE) inequalities and absolute values (steps.cc ineq_steps, abs_steps): one name, no
// function but abs; -1: neither (another check's)
// k u of 2x, 2*x, x: k, u after it
static int times(const char * & p) {
  int k = 0;
  while (isdigit((unsigned char)*p) && k < 1000) k = 10 * k + *p++ - '0';
  if (k && *p == '*') ++p;
  return k ? k : 1;
}
// two calls sin or cos an identity makes one (steps.cc tr_same): cos(2u) with cos(u) or sin(u); the same
// angle, one of them squared everywhere (sq: bit 0 the first, bit 1 the second)
static bool same_trig(const char * f, int fn, const char * g, int gn, int sq) {
  if (*f == 't' || *g == 't') return false;
  if (fn == gn && !strncmp(f + 3, g + 3, fn - 3)) return sq;
  const char * a = f + 4, * b = g + 4;
  const int ka = times(a), kb = times(b), n = f + fn - a;
  return n == g + gn - b && !strncmp(a, b, n) && ((*f == 'c' && ka == 2 * kb) || (*g == 'c' && kb == 2 * ka));
}
// 2sin(x)^2 > 1, tan(2x) <= sqrt(3), cos(2x) < cos(x): in radians, one trig function (of one letter) or
// two that same_trig takes, in terms of their own, besides them numbers, pi and roots
static bool trig_ineq(const char * s) {
  if (!giac::angle_radian(contextptr) || strpbrk(s, "[|!%")) return false;
  const char * f[2] = {0, 0}, * end = 0, * le = 0; // the calls; where the last one ended; the end of ln( around a whole side
  int fn[2], sq = 3, last = 0;
  for (const char * p = s; *p;) {
    if (!isalpha((unsigned char)*p)) { ++p; continue; }
    const char * q = p;
    while (isalnum((unsigned char)*q) || *q == '_') ++q;
    const int n = q - p;
    if (*q == '(' && n == 3 && (starts(p, "sin") || starts(p, "cos") || starts(p, "tan"))) {
      int d = 0;
      do d += *q == '(' ? 1 : *q == ')' ? -1 : 0; while (*q++ && d);
      int i = 0;
      while (i < 2 && f[i] && (q - p != fn[i] || strncmp(f[i], p, fn[i]))) ++i;
      if (i == 2) return false;
      f[i] = p; fn[i] = q - p;
      if (q[0] != '^' || q[1] != '2' || isdigit((unsigned char)q[2])) sq &= ~(1 << i);
      if (end && i != last) { // (sin(x)*cos(x): no)
        while (end < p && !strchr("+-<>", *end)) ++end;
        if (end == p) return false;
      }
      end = q; last = i;
    }
    else if (!le && n == 2 && starts(p, "ln(") && !f[0]) { // (ln(sin(x)) < 0)
      int d = 0;
      le = q;
      do d += *le == '(' ? 1 : *le == ')' ? -1 : 0; while (*le++ && d);
      if (d || !strchr("<>", *le) || !*le) return false;
    }
    else if (*q == '(' ? !(n == 5 && starts(p, "solve")) && !(n == 4 && starts(p, "sqrt")) : !(n == 2 && starts(p, "pi")) && !(p > s && p[-1] == ',')) return false; // (",x)": solve's letter)
    p = q;
  }
  if (le) return f[0] && !f[1] && end < le;
  return f[0] && (!f[1] || same_trig(f[0], fn[0], f[1], fn[1], sq));
}
static int ineq_able(const char * s, const char * ans) {
  if (!strchr(s, '<') && !strchr(s, '>') && !strstr(s, "abs(")) return -1;
  if (trig_ineq(s)) return strpbrk(s, "<>") != 0;
  if (ans && starts(ans, "cases(") && (strstr(s, "sin(") || strstr(s, "cos(") || strstr(s, "tan(") || strstr(s, "exp(") || strstr(s, "ln("))) return steps_root_able(s, contextptr); // (a*sin(x)>1)
  if (starts(s, "solve(") && strstr(s, "sqrt(") && !strstr(s, "abs(") && !strstr(s, " and ")) return steps_root_able(s, contextptr) && !(ans && strstr(ans, "could not"));
  if (refused(s, NI)) return 0;
  if (const char * r = strpbrk(s, "<>")) if (strstr(s, " and ") || strpbrk(r + 1, "<>")) return 0; // (-2<2x<5: an answer only)
  if (const char * a = strstr(s, "abs(")) if ((strpbrk(s, "<>") && strstr(a + 4, "abs(")) || strchr(s, '^')) return 0; // (linear; several: in an equation, steps_pw.inc)
  const char * v = 0; // one name besides solve( and abs(
  int vn = 0;
  bool more = false;
  for (const char * p = s; *p;) {
    if (!isalpha((unsigned char)*p)) { ++p; continue; }
    const char * q = p;
    while (isalnum((unsigned char)*q) || *q == '_') ++q;
    if (*q == '(') { if (!(q - p == 5 && !strncmp(p, "solve", 5)) && !(q - p == 3 && !strncmp(p, "abs", 3))) return 0; }
    else if (!v) { v = p; vn = q - p; }
    else if (q - p != vn || strncmp(v, p, vn)) more = true;
    p = q;
  }
  if (more) return !strstr(s, "abs(") && ans && (starts(ans, "cases(") || (strpbrk(ans, "<>") && !strstr(s, ans))); // (a*x>1: solved by the letter's sign; y<2x+1: as typed)
  return v != 0;
}
// (DeltaCE) an equation or an inequality typed alone (the console solves it), = < > at the top
static bool relation(const char * s) {
  int d = 0;
  for (const char * p = s; *p; ++p) {
    if (*p == '(' || *p == '[') ++d;
    else if (*p == ')' || *p == ']') --d;
    else if (!d && (*p == '<' || *p == '>' || (*p == '=' && p > s && !strchr(":=!<>", p[-1]) && p[1] != '=' && p[1] != '>'))) return true;
  }
  return false;
}
// factor(x^2-5x+6), (x^3-8)/(x-2) while x holds a value: the answer is a number, nothing to show
static __attribute__((noinline)) bool holds(const char * s) {
  int n = 0;
  const char * v = names(s, n, false);
  if (!v) return false;
  const giac::gen id(giac::identificateur(std::string(v, n)));
  return !(giac::eval(id, 1, contextptr) == id);
}
// integrate(f,x) typed: two arguments
static __attribute__((noinline)) bool indefinite(const char * p) {
  if (!starts(p, "integrate(") && !starts(p, "int(")) return false;
  int c = 0, depth = 0;
  for (p = strchr(p, '(') + 1; *p && depth >= 0; ++p) {
    if (*p == '(' || *p == '[') ++depth;
    else if (*p == ')' || *p == ']') --depth;
    else if (*p == ',' && !depth) ++c;
  }
  return c == 1;
}
static int steps_able(const char * s, const char * ans);
// the editor's powers as the checks read them: x^(2) (the ^ and x^2 keys) is x^2 (every polynomial typed
// had "^(": no steps for algebra); a copy (malloc) when s has one, else 0 (the copy on the stack made
// steps_able's frame too large to reach its variables quickly: 2 KB more code)
// and sin^2(x) is sin(x)^2
static __attribute__((noinline)) const char * trig_pow(const char * p) { // sin^2(: where its ( is, else 0
  if (!starts(p, "sin^") && !starts(p, "cos^") && !starts(p, "tan^")) return 0;
  const char * d = p += 4;
  while (*d >= '0' && *d <= '9') ++d;
  return d > p && *d == '(' ? d : 0;
}
static __attribute__((noinline)) char * plain_pows(const char * s) {
  bool any = strstr(s, "^(") != 0;
  for (const char * p = s; *p && !any; ++p) any = trig_pow(p) != 0;
  char * t = any ? (char *)malloc(strlen(s) + 1) : 0, * q = t;
  if (!t) return 0;
  for (const char * p = s; *p;) {
    if (const char * a = trig_pow(p)) {
      const char * e = a;
      int d = 0;
      do d += *e == '(' ? 1 : *e == ')' ? -1 : 0; while (*e++ && d);
      if (d) { strcpy(q, p); return t; } // (a parenthesis missing)
      memcpy(q, p, 3); q += 3;
      memcpy(q, a, e - a); q += e - a;
      memcpy(q, p + 3, a - p - 3); q += a - p - 3;
      p = e;
      continue;
    }
    if (p[0] == '^' && p[1] == '(' && p[2] >= '0' && p[2] <= '9') {
      const char * d = p + 2;
      while (*d >= '0' && *d <= '9') ++d;
      if (*d == ')') { *q++ = '^'; for (p += 2; p < d;) *q++ = *p++; ++p; continue; }
    }
    *q++ = *p++;
  }
  *q = 0;
  return t;
}
void deriv_notation(char * buf, int cap); // answer.cc: f^(95)(0) of a defined f
// diff(x^2,x)+x with a value in x: x is free in diff and has its value outside, steps_of shows none
// shortcut: a call alone is not looked at, integrate(x^2,x,0,x) is still offered then
static __attribute__((noinline)) bool two_meanings(const char * s) {
  if (contextptr->tabptr->empty() || !strchr(s, ',') || !strpbrk(s, "+-*/^")) return false;
  const char * p = s;
  while (isalpha((unsigned char)*p)) ++p;
  int d = 0;
  if (p > s && *p == '(') { do d += *p == '(' ? 1 : *p == ')' ? -1 : 0; while (*p++ && d); if (!d && !*p) return false; }
  const giac::gen g(s, contextptr);
  return steps_free(g, contextptr).both;
}
std::string cases_text(const giac::gen & g); // answer.cc: g printed, a piecewise function as cases(...)
// z+2conj(z)=3+i: no steps (they read conj(z) as z)
static __attribute__((noinline)) bool complex_equation(const char * s) {
  static const char * const fs[] = {"conj(", "re(", "im("};
  if (strchr(s, '='))
    for (unsigned k = 0; k < sizeof(fs) / sizeof(*fs); ++k)
      for (const char * p = s; (p = strstr(p, fs[k])); ++p) if (p == s || !isalpha((unsigned char)p[-1])) return true;
  return false;
}
int focus_steps_able(const char * s, const char * ans) {
  if (*s == '\1') return one_name(s + 1) && !holds(s + 1); // (F4's completed square: main.cc)
  if (complex_equation(s)) return 0;
  const char * c = strstr(s, "cases(");
  if (!c) c = strstr(s, "piecewise(");
  if (c) { // a piecewise function: worked out, in one operation (steps_pw.inc)
    if (ans && starts(ans, "undefined") && !starts(s, "limit(")) return 0; // (no piece holds there)
    if (c > s && c[-1] == '=') { // f(2)=cases(...): its value (answer.cc)
      char * const v = (char *)malloc(2 * strlen(s) + 64);
      if (!v) return 0;
      strcpy(v, s); typed_call(v, 2 * strlen(s) + 64);
      const int r = starts(v, "subst(");
      free(v);
      return r;
    }
    static const char * const ops[] = {"solve(", "diff(", "integrate(", "limit(", "subst(", "laplace("};
    for (unsigned k = 0; k < sizeof(ops) / sizeof(*ops); ++k) if (starts(s, ops[k])) return 1;
    return ans && starts(ans, "cases(") && (c > s || strcmp(s, ans)) && !strchr(s, '='); // (2 times one, the sum of two: put together)
  }
  char * const w = strlen(s) < 300 && (strpbrk(s, "=<>") ? strchr(s, '\'') || strstr(s, "/d") || (!starts(s, "solve(") && (strchr(s, ',') || strstr(s, " and "))) || (starts(s, "solve([") && !strstr(s, "],["))
                                    : strstr(s, "lim(") || strstr(s, "derivative(") || strstr(s, "integral(") || starts(s, "iquorem(")) ? (char *)malloc(2 * strlen(s) + 64) : 0; // (a system, a differential equation typed alone)
  if (w) { strcpy(w, s); typed_call(w, 2 * strlen(s) + 64); s = w; }
  char * d = strstr(s, ")(") || strstr(s, "+)") || strstr(s, "-)") ? (char *)malloc(2 * strlen(s) + 64) : 0; // (f^(n)(a): its derivative, before plain_pows reads n as a power; limit(f,x,0+))
  if (d) { strcpy(d, s); deriv_notation(d, 2 * strlen(s) + 64); s = d; }
  char * t = plain_pows(s);
  const int r = steps_able(t ? t : s, ans) && !two_meanings(s);
  free(t);
  free(d);
  free(w);
  return r;
}
#ifdef FLOWCE_SERIES
extern char ti_seq_names[4]; // (tiinput_glue.cc: the sequences' names)
#endif
#if defined FLOWCE_VECTORS || defined HOSTGIAC
static __attribute__((noinline)) bool list_call(const char * s) { // idivis(12), reverse([1,2]): a list by a named function, or just typed: no vector steps
  if (*s == '[' || *s == '{') {
    int d = 0;
    const char * p = s;
    do d += (*p == '[' || *p == '{') - (*p == ']' || *p == '}'); while (*p++ && d);
    if (!*p) return true;
  }
  static const char * const own[] = {"dot(", "norm(", "l2norm(", "simplify(", "subst(", "grad(", "solve(", "factor(", "abs("};
  unsigned n = 0;
  while (isalnum((unsigned char)s[n]) || s[n] == '_') ++n;
  if (n < 3 || s[n] != '(') return false;
  for (unsigned k = 0; k < sizeof(own) / sizeof(*own); ++k) if (starts(s, own[k])) return false;
  return true;
}
#endif
// 1 relation, no letter but one alone on a side (x>1): solved as it is
static bool plain_side(const char * a, const char * b, bool & letter) { // [a,b): x (letter) or a number
  while (a < b && *a == ' ') ++a;
  while (b > a && b[-1] == ' ') --b;
  letter = b - a == 1 && isalpha((unsigned char)*a);
  if (!letter) for (const char * p = a; p < b; ++p) {
    if (!isalpha((unsigned char)*p)) continue;
    if (starts(p, "pi")) ++p; else if (starts(p, "sqrt(")) p += 3; else return false;
  }
  return b > a;
}
// conditions joined by and, or, and 1<2x+1<5 (steps.cc joined_steps): each has steps or is solved, not all solved; -1: something else
static int joined_able(const char * s, const char * ans) {
  const bool so = starts(s, "solve(");
  std::string t(so ? s + 6 : s);
  if (strpbrk(t.c_str(), "[")) return -1;
  if (so) { const size_t k = t.rfind(','); if (k == std::string::npos) return -1; t.resize(k); }
  int n = 0, open = 0;
  for (const char * p = t.c_str();; ++n) {
    const char * a = p, * r[3]; // a condition [a,p): the places of its relations
    int d = 0, k = 0;
    for (; *p && !(!d && (starts(p, " or ") || starts(p, " and "))); ++p) {
      if (*p == '(') ++d;
      else if (*p == ')') --d;
      else if (!d && (*p == '<' || *p == '>' || (*p == '=' && p > a && !strchr("<>:=", p[-1])))) { if (k == 2) return -1; r[k++] = p; }
    }
    if (!k || (!n && k == 1 && !*p)) return -1; // (one relation alone: steps_able's own, not asked again from here)
    r[k] = p;
    for (int i = 0; i < k; ++i) { // (lo<mid<hi: two)
      const char * x = i ? r[0] + 1 : a, * y = r[i] + 1;
      if (i && *x == '=') ++x;
      if (*y == '=') ++y;
      bool l1, l2;
      if (plain_side(x, r[i], l1) && plain_side(y, r[i + 1], l2) && l1 != l2) continue;
      ++open;
      const std::string q(x, r[i + 1] - x);
      if (!steps_able(q.c_str(), 0)) return 0;
    }
    if (!*p) break;
    p += p[1] == 'o' ? 4 : 5;
  }
  return open && !(ans && strstr(ans, "could not"));
}
static int steps_able(const char * s, const char * ans) {
#ifdef WITH_DESOLVE
  if (starts(s, "desolve(")) return !(ans && strstr(ans, "integrate(") && !strstr(ans, "=x+C2") && !strstr(ans, ",t,")) && steps_de_able(s, contextptr);
  if (starts(s, "laplace(") || starts(s, "ilaplace(")) return steps_lp_able(s, contextptr);
#endif
  { const int k = joined_able(s, ans); if (k >= 0) return k; }
  if (strstr(s, "desolve(")) return 0; // (its diff(y,x) is the equation, not a derivative to work out)
#ifdef FLOWCE_SERIES
  if (isalpha((unsigned char)*s) && (s[1] == '(' || s[1] == '_') && strchr(ti_seq_names, *s)) return 1; // (a_3 of a recurrence: its terms one by one)
#endif
  if (starts(s, "implicitdiff(")) return 1;
  if (starts(s, "csolve(")) return !strpbrk(s, "<>[") && !strstr(s, "sqrt(") && alg_able(s + 1) && !by_number(s, ans); // (a polynomial's, as solve(...)'s, its complex solutions too)
#if defined FLOWCE_VECTORS || defined HOSTGIAC
  static const char * const lists[] = {"mean(", "median(", "stddev(", "variance(", "covariance(", "correlation(", "linear_regression(", "quartile", "sum([", "max(", "min(", "len(", "sort(", "append(", "apply(", "charpoly(", "pcoeff("}; // (lists, no vectors: no steps)
  if ((strstr(s, "[") && starts(s, "limit(")) || starts(s, "rref(") || starts(s, "det(") || starts(s, "inv(") || starts(s, "eigenv") || starts(s, "egv") || strstr(s, "^-1") || strstr(s, "^(-1)")) {
    const int k = steps_la_able(s, ans, contextptr);
    if (k >= 0) return k;
  }
  bool list = false;
  for (unsigned k = 0; k < sizeof(lists) / sizeof(*lists); ++k) list = list || starts(s, lists[k]);
  if (strstr(s, "[[") || starts(s, "range(") || starts(s, "makelist(") || starts(s, "seq(") || (starts(s, "solve(") && !starts(s, "solve([") && ans && strstr(ans, "],"))) { if (!list) return 0; } // (matrices, lists made: worked out, no steps)
  if (starts(s, "solve([")) {
    if (ans && (strstr(ans, "could not") || strstr(ans, "rootof(") || strlen(ans) > 400)) return 0;
    if (!strpbrk(s, "<>")) {
      int m = 0; // (fewer equations than letters: endless many)
      for (const char * p = s; *p; ++p) m += *p == '=';
      const char * p = strrchr(s, '[');
      for (--m; *p; ++p) m -= *p == ',';
      if (m < 0) return 0;
    }
  }
  if (!list) { // (M3: vectors, typed or the answer one; their computations and the lines' and curves' forms)
    static const char * const vops[] = {"\xc3\x97", "\xc2\xb7", "proj_", "scal_", "angle(", "pn(", "cross(", "lines(", "tanline(",
                                        "arclen(", "arcparam(", "posvel(", "meets(", "oncurve(", "line2p(", "param(", "domr(", "abs((", "curl(", "div(", "divergence(", "crit(", "extrema("};
    for (unsigned k = 0; k < sizeof(vops) / sizeof(*vops); ++k) if (strstr(s, vops[k])) return 1;
    if ((strchr(s, '[') || (ans && *ans == '[')) && !list_call(s)) return 1;
  }
#endif
  if (!starts(s, "solve(") && strlen(s) < 200 && relation(s)) { // as solve(...)
    char b[210];
    strcpy(b, "solve("); strcat(b, s); strcat(b, ")");
    return steps_able(b, ans);
  }
  if (starts(s, "solve(") && strpbrk(s, "<>") && strstr(s, "])")) return steps_iq_able(s, contextptr);
  if (starts(s, "solve(")) { int k = ineq_able(s, ans); if (k >= 0) return k; k = more_able(s); if (k >= 0) return k; }
  if (starts(s, "propfrac(") || starts(s, "partfrac(")) return one_name(s) && !holds(s);
  if (starts(s, "canonical_form(")) return ans && strstr(ans, ")^2") && one_name(s) && !holds(s); // (x^2+4: nothing to complete)
  // (an antiderivative giac left as an integral with a root in it, or in rootof: no method of the steps finds it)
  if (ans && starts(ans, "integrate(") && indefinite(s)) return 0; // (it came back: no formula)
  if (ans && (strstr(ans, "rootof(") || (strstr(ans, "integrate(") && strstr(ans, "sqrt("))) && indefinite(s)) return 0;
  if (ans && starts(s, "integrate(") && !indefinite(s) && (strstr(ans, "*i") || !strcmp(ans, "i"))) return 0; // (a definite integral that is not real)
  static const char * const ops[] = {"diff(", "integrate(", "int(", "derive(", "limit(", "series(", "taylor(", "sum(",
                                     "area(", "volume(", "arclength(", "surfacearea(", "average(", "diffquot(", "combfg(", "tangent(", "invf(", "lineeq("};
  for (const char * p = s; *p; ++p)
    if (p == s || !isalnum((unsigned char)p[-1]))
      for (unsigned k = 0; k < sizeof(ops) / sizeof(ops[0]); ++k)
        if (starts(p, ops[k])) return 1;
  if ((starts(s, "solve(") || (starts(s, "factor(") && !strchr(s, '.') && !holds(s))) && alg_able(s)) return !by_number(s, ans); // (factor(0.5x^2-2): decimals)
  if (isalpha((unsigned char)*s) && strchr(s, '(') && steps_user_series(s, contextptr)) return 1; // (f(1) of a series f defined)
  return div_able(s, ans) && !holds(s);
}

// The page: items laid out once (page coordinates: y from the top of the page), drawn in bands.
// Labels, names and rules at the margin X; the math in groups (an equation and the lines going
// on with it, the working of a step), each centered as a block.
enum { Y0 = FOCUS_SB, X = 14, XR = 306, W = XR - X, LVMIN = 6, LVWRAP = 5 };
enum { K_HEAD, K_LINE, K_LABEL, K_TITLE, K_FORM, K_WORK, K_EQ, K_ANS, K_TEXT, K_MATH, K_TABLE, K_CHIP, K_RULE };
// (K_TEXT: a text of the analysis, num 0 gray (a label, " or "), 1 ink; K_MATH: its math beside a label;
// K_TABLE: a synthetic division's table, steps_table's text; K_CHIP: the method's name)
struct item {
  char * s;      // its text (malloc), or 0
  int x, y, w, h, base, eqx; // box; base: the baseline below y; eqx: an equation's = after x, -1
  int kind, lv, num, grp, sec; // num: K_EQ 1, a line going on (= first); K_WORK 2, the second
};                             // item of its line; K_LABEL 0 a step's (its number is shown), 1 text, 2 only over a part shown alone, 3 over its rows; K_ANS: + C after it
static item * P;
static char * HEAD; // the problem's text, for the line over a step shown alone (malloc)
static bool report_; // the page is an analysis
static const char * work_of_; // the part whose work is the page, 0: the report
static int c_dx;     // (its part shown alone) its lines moved right by so much: centered as a block
static int NP, CAPN, PH, GRP, SEC; // items, capacity, page height, the group, the section

static item * put(int kind, char * s, int x, int y, int w, int h, int base, int lv) {
  if (NP == CAPN) {
    item * q = (item *)realloc(P, (CAPN + 16) * sizeof(item));
    if (!q) { free(s); return 0; }
    P = q; CAPN += 16;
  }
  item & it = P[NP++];
  it.s = s; it.x = x; it.y = y; it.w = w; it.h = h; it.base = base; it.eqx = -1;
  it.kind = kind; it.lv = lv; it.num = 0; it.sec = SEC;
  it.grp = kind == K_HEAD || kind == K_WORK || kind == K_EQ || kind == K_ANS ? GRP : 0;
  return &it;
}
static void drop_layouts();
static void clear_page() {
  report_ = false;
  drop_layouts(); // (the items' layouts: keyed by their places in P)
  for (item * p = P; p < P + NP; ++p) free(p->s); // (a formula's text too: add_math copies it, and it was never freed)
  free(P); P = 0; NP = CAPN = PH = 0;
  free(HEAD); HEAD = 0;
}
static char * dup(const char * s, int n) {
  char * d = (char *)malloc(n + 1);
  if (d) { memcpy(d, s, n); d[n] = 0; }
  return d;
}
static char * digits(char * q, int m) { // m written at q: the end
  char t[4];
  int n = 0;
  do { t[n++] = '0' + m % 10; m /= 10; } while (m && n < 3);
  while (n) *q++ = t[--n];
  *q = 0;
  return q;
}

// the index of the first top-level c (c '=': not in <= >= != ==) of s, -1 if none
static int top(const char * s, char c) {
  int depth = 0;
  for (int i = 0; s[i]; ++i) {
    const char d = s[i];
    if (d == '(' || d == '[') ++depth;
    else if (d == ')' || d == ']') --depth;
    else if (!depth && d == c && (c != '=' || (i && !strchr("<>!=", s[i - 1]) && s[i + 1] != '='))) return i;
  }
  return -1;
}
// giac prints u=(x^2), dv=(sin(x)*dx): the parentheses around a whole side of = or a whole item
// of a list go (DeltaCE: of < > <= >= too, (3x-5+5)<(7+5))
static __attribute__((noinline)) void unwrap(char * s) {
  for (char * a = s; *a;) {
    int n = top(a, ','), e = top(a, '=');
    const int lt = top(a, '<'), gt = top(a, '>');
    if (lt >= 0 && (e < 0 || lt < e)) e = lt;
    if (gt >= 0 && (e < 0 || gt < e)) e = gt;
    if (n < 0) n = strlen(a);
    if (e >= 0 && e < n) n = e;
    char * b = a + n;
    if (n >= 2 && *a == '(' && b[-1] == ')') {
      int d = 0;
      char * q = a;
      for (; q < b; ++q) { if (*q == '(') ++d; else if (*q == ')' && !--d) break; else if (*q == ',' && d == 1) d = 99; } // (a point: (0,4))
      if (q == b - 1) { memmove(b - 1, b, strlen(b) + 1); memmove(a, a + 1, strlen(a)); b -= 2; }
    }
    a = *b ? b + 1 + ((*b == '<' || *b == '>') && b[1] == '=') : b;
  }
  for (char * p = s; (p = strstr(p, ", ")); ++p) // diff(sin(x), x): the blank stood in d x
    if (isalpha((unsigned char)p[2]) && p[3] == ')') memmove(p + 1, p + 2, strlen(p + 1));
}
// a fraction times pi as one fraction, as the answers write it: 1/6*pi -> pi/6, 5/6*pi -> 5*pi/6
static __attribute__((noinline)) void pi_top(char * s) {
  for (char * p = s; (p = strstr(p, "*pi")); p += 3) {
    if (isalnum((unsigned char)p[3]) || p[3] == '_' || p[3] == '(' || p[3] == '^') continue;
    char * b = p, * a;
    while (b > s && isdigit((unsigned char)b[-1])) --b;
    if (b == p || b == s || b[-1] != '/') continue;
    for (a = b - 1; a > s && isdigit((unsigned char)a[-1]); --a);
    if (a == b - 1 || (a > s && (isalnum((unsigned char)a[-1]) || strchr("^/*.)_", a[-1])))) continue;
    const bool one = b - a == 2 && *a == '1';
    char t[24]; // (/6, moved behind the pi)
    const int n = p - b + 1;
    if (n >= (int)sizeof(t)) continue;
    memcpy(t, b - 1, n);
    char * d = one ? a : b - 1;
    memmove(d, p + one, 3 - one);
    d += 3 - one;
    memcpy(d, t, n);
    memmove(d + n, p + 3, strlen(p + 3) + 1);
    p = a;
  }
}
// where a line of s[0,n) may break: before a + or - between terms, at top level, after the =; after
// a comma of a list (x=pi/12,x=pi/6,...: the answer ran off the box)
static int cuts(const char * s, int n, short * at, int max) {
  int depth = 0, k = 0, eq = top(s, '=');
  const int s0 = eq < 0 ? 0 : eq + 1; // (every parenthesis counted: from 1, ((u)-(v))/(1-w)^2 was cut
  for (int i = s0; i < n && k < max; ++i) { // inside (1-w), a garbled line; no cut at the start)
    const char c = s[i];
    if (c == '(' || c == '[') ++depth;
    else if (c == ')' || c == ']') --depth;
    else if (!depth && i > s0 + 1 && (c == '+' || c == '-') && !strchr("+-*/^(,=", s[i - 1]) &&
             !(s[i - 1] == 'e' && i > 1 && s[i - 2] >= '0' && s[i - 2] <= '9')) at[k++] = i;
    else if (!depth && c == ',' && i + 1 < n) at[k++] = i + 1;
  }
  return k;
}

// the math fonts by level (upright, italic): the = of a line going on, + C
static const ui_face * const FACE[2][UI_NSIZES] = {
  {&ui_mu28, &ui_mu28, &ui_mu20, &ui_mu20, &ui_mu17, &ui_mu14, &ui_mu12, &ui_mu10},
  {&ui_mi28, &ui_mi28, &ui_mi20, &ui_mi20, &ui_mi17, &ui_mi14, &ui_mi12, &ui_mi10}};
static int gap(int lv) { return ui_math_metrics(lv, MI_F_IMPLDOT).opgap; }
static int eqw(int lv) { return ui_text_width(FACE[0][lv], "=", -1) + 2 * gap(lv); } // " = "
static int lay(const char * s, int n, int lv, mi_layout & L) {
  mi_build(s, n, -1, ui_math_metrics(lv, MI_F_IMPLDOT), L);
  return L.width;
}
static int wide(const char * s, int n, int lv, mi_layout & L) { // (its size only: no display list)
  mi_measure(s, n, ui_math_metrics(lv, MI_F_IMPLDOT), false, L);
  return L.width;
}
// s[0,n) at x, y, at most w wide (lead: after "=", a line going on with an equation): the largest
// level from lv0 down to LVMIN that fits; wider, lines broken between terms (one item each, the next
// ones further in). Returns the height used.
static int add_math(const char * s, int n, int x, int y, int w, int lv0, int kind, int lead = 0) {
  mi_layout L;
  int lv = ui_math_fit(s, n, -1, lv0, w - (lead ? eqw(lv0) : 0), 200, MI_F_IMPLDOT | MI_F_SIZE, L, LVMIN), a = 0, h = -4;
  if (L.width + (lead ? eqw(lv) : 0) <= w && lv <= LVMIN) {
    item * it = put(kind, dup(s, n), x, y, (lead ? eqw(lv) : 0) + L.width, L.asc + L.desc, L.asc, lv);
    if (it && lead) { it->num = 1; it->eqx = 0; }
    return L.asc + L.desc;
  }
  const int e = lead || top(s, ',') >= 0 ? -1 : top(s, '='); // (a list: cut after its commas, below)
  if (e > 0 && e < n) { // too wide: its left side, then "= the right side" below (a product had no
    const int h1 = add_math(s, e, x, y, w, lv0, kind); // place to break: clipped at both edges)
    return h1 + 4 + add_math(s + e + 1, n - e - 1, x, y + h1 + 4, w, lv0, kind, 1);
  }
  short at[24];
  const int nc = cuts(s, n, at, 24), lr = lead ? eqw(LVWRAP) : 0;
  while (a < n) {
    const int xi = x + (a ? (lead ? lr : 20) : 0), wi = w - (xi - x) - (a ? 0 : lr);
    int best = -1, k = 0;
    while (k < nc && at[k] <= a) ++k;
    for (int lo = k, hi = nc, j = nc; lo <= hi; j = (lo + hi) / 2) { // the longest line that fits: all that is left first
      const int e = j < nc ? at[j] : n;
      if (wide(s + a, e - a, LVWRAP, L) <= wi) { best = e; lo = j + 1; }
      else hi = j - 1;
    }
    if (best < 0) best = k < nc ? at[k] : n; // (too wide anyway: smaller, down to 10 px, then clipped)
    const int ln = best - a - (best - a > 1 && s[best - 1] == ','); // (a list's line: its comma dropped)
    int lv = LVWRAP;
    while (wide(s + a, ln, lv, L) > wi && lv < UI_NSIZES - 1) ++lv;
    item * it = put(kind, dup(s + a, ln), xi, y + h + 4, (a ? 0 : lr) + L.width, L.asc + L.desc, L.asc, lv);
    if (it && lead && !a) { it->num = 1; it->eqx = 0; }
    h += L.asc + L.desc + 4;
    a = best;
  }
  return h;
}
// the end of a part: the second items of the working's lines in one column when they all fit;
// each group of math centered as a block
static void finish(int k0) {
  item * const p0 = P + k0, * const end = P + NP, * p;
  int col = 0;
  for (p = p0; p + 1 < end; ++p)
    if (p[1].num == 2 && p->kind == K_WORK && p->num != 2 && p->x + p->w + 24 > col) col = p->x + p->w + 24;
  for (p = p0; p < end; ++p) if (p->num == 2 && p->kind == K_WORK && col + p->w > XR) col = 0;
  if (col) for (p = p0; p < end; ++p) if (p->num == 2 && p->kind == K_WORK) p->x = col;
  for (p = p0; p < end;) {
    item * q = p;
    int a = XR, b = X;
    for (; q < end && q->grp == p->grp; ++q) {
      if (q->x < a) a = q->x;
      if (q->x + q->w > b) b = q->x + q->w;
    }
    if (p->grp) for (; p < q; ++p) p->x += X + (b - a < W ? (W - (b - a)) / 2 : 0) - a; // (wider: at the left, cut at the right only)
    p = q;
  }
}
// a part: a thin line, then its label (kind: K_LABEL's num) in the row of what comes next
static void section(const char * label, int kind, int & y) {
  ++SEC;
  put(K_LINE, 0, X, y, W, 1, 0, 0);
  y += 11;
  item * it = put(K_LABEL, dup(label, strlen(label)), X, y, 0, 14, 11, 0);
  if (it) it->num = kind;
}

// (DeltaCE) a table's cells (steps_table's text) at level lv: the columns' widths cw, the rows'
// ascents ra and heights rh (16 columns, 4 rows at most); its width, 0 if larger. Column 0 is c,
// a bar after it; numbers at the right of their column
enum { TG = 12, TB = 7 }; // the gap between columns, each side of c's bar
static int table_geom(const char * s, int lv, short * cw, short * ra, short * rh, int & nc, int & nr) {
  mi_layout L;
  nc = nr = 0;
  for (int j = 0; j < 16; ++j) cw[j] = 0;
  for (const char * p = s;;) {
    if (nr == 4) return 0;
    int a = 0, d = 0, c = 0;
    for (;;) {
      const char * q = p;
      while (*q && *q != '\t' && *q != '\n') ++q;
      if (c == 16) return 0;
      const char * t = *p == '\1' ? p + 1 : p;
      if (q > t) {
        wide(t, q - t, lv, L);
        if (L.width > cw[c]) cw[c] = L.width;
        if (L.asc > a) a = L.asc;
        if (L.desc > d) d = L.desc;
      }
      ++c;
      p = q;
      if (*p != '\t') break;
      ++p;
    }
    if (c > nc) nc = c;
    if (!a) { a = nr ? ra[0] : 11; d = nr ? rh[0] - 8 - ra[0] : 3; } // (an empty row keeps its place)
    ra[nr] = a; rh[nr] = a + d + 8; ++nr;
    if (*p != '\n') break;
    ++p;
  }
  int w = cw[0] + 2 * TB + 1;
  for (int j = 1; j < nc; ++j) w += cw[j] + (j > 1 ? TG : 0);
  return w;
}
static void draw_table(const item & it, int y, int bg) {
  short cw[16], ra[4], rh[4], cx[16];
  int nc, nr;
  if (!table_geom(it.s, it.lv, cw, ra, rh, nc, nr)) return;
  cx[0] = it.x;
  for (int j = 1; j < nc; ++j) cx[j] = j == 1 ? it.x + cw[0] + 2 * TB + 1 : cx[j - 1] + cw[j - 1] + TG;
  const int ln = ui_col(0, UC_SUB);
  mi_layout L;
  const char * p = it.s;
  int ry = y;
  for (int i = 0; i < nr; ++i) {
    for (int c = 0;; ++c) {
      const char * q = p;
      while (*q && *q != '\t' && *q != '\n') ++q;
      const bool nw = *p == '\1';
      const char * t = nw ? p + 1 : p;
      if (q > t && c < nc) {
        lay(t, q - t, it.lv, L);
        ui_math_draw(L, t, it.lv, cx[c] + cw[c] - L.width, ry + 4 + ra[i], 0, nw ? UC_ACC : UC_INK, bg, UC_ACC);
      }
      p = q;
      if (*p != '\t') break;
      ++p;
    }
    if (*p == '\n') ++p;
    ry += rh[i];
  }
  if (nr < 3 || nc < 3) return;
  const int x1 = cx[1] - TB / 2, x2 = cx[nc - 1] + cw[nc - 1] + 2;
  ui_fill(it.x + cw[0] + TB, y + 2, 1, rh[0] + rh[1] - 2, ln); // c's bar
  ui_fill(x1, y + rh[0] + rh[1], x2 - x1, 1, ln);                // the line above the sums
  ui_fill(cx[nc - 1] - TG / 2, y + rh[0] + rh[1] + 2, 1, rh[2] - 4, ln); // the remainder apart
}

// One step on the screen (the steps open so; F5: the long page): the same items, those of one part.
// Its K_LINE says where it belongs: lv its depth, num its step (a "back to": the step gone back to)
static bool cards;      // one step at a time is shown
static int NSTEP;       // the steps in all
static bool inner(int cur, const char *& s, int & n);
static bool card(int cur, int off, int methods);
static bool unsolved() { // the first step's equations have a part worked out later (blue in it)
  static const char * const ops[] = {"int", "diff(", "derive(", "limit(", "sum("};
  for (const item * p = P; p < P + NP; ++p)
    if (p->sec == 1 && (p->kind == K_EQ || p->kind == K_WORK))
      for (unsigned k = 0; k < sizeof(ops) / sizeof(*ops); ++k) if (strstr(p->s, ops[k])) return true;
  return false;
}
// The first step as soon as it is laid out, the rest laid out after it (35 steps: 10 s of layout, one
// screen of it seen); a key pressed meanwhile is kept, and read when all is done
static bool early_; // done
static void first_screen() {
  early_ = cards = true;
  focus_phase = 138;
  focus_busy(0);
  focus_status_msg(0);
  card(1, 0, steps_methods);
  drop_layouts(); // (keyed by the items' places, which move as more come)
}
// the steps of v as items (ans: the answer, as on the console; plusc: an antiderivative)
static __attribute__((noinline)) void lay_steps(const char * head, const std::vector<step_t> & v, const char * ans, bool plusc) {
  int y = 10, num = 0, prevd = 0, fe = -1, eqn = 0, k0 = 0; // fe: the part's last equation, its
  // left side s[0,eqn) (the lines going on with it have their = under its =)
  unsigned char last[8] = {0}; // the number of the last step at each depth
  unsigned short lastv[8];      // that step
  SEC = 0; GRP = 1;
  early_ = false;
  HEAD = dup(head, strlen(head));
  y += add_math(head, strlen(head), X, y, W, 2, K_HEAD) + 16;
  if (steps_methods > 1 && *steps_method_name) { // (DeltaCE) the method, under the problem (F4: the next)
    put(K_CHIP, dup(steps_method_name, strlen(steps_method_name)), X, y - 4, 0, 14, 11, 0);
    y += 18;
  }
  giac::gen sa;
  const unsigned nv = ans && *ans && steps_answer(v, sa) ? v.size() - 1 : v.size(); // (DeltaCE: the steps' answer, in the box only)
  NSTEP = 0;
  for (unsigned i = 0; i < nv; ++i) NSTEP += *steps_title(v[i]) != 0;
  NSTEP += ans && *ans; // (the answer's page is counted: Step 4 of 4 was not the last one)
  for (unsigned i = 0; i < nv; ++i) {
    const int d = v[i].depth < 7 ? v[i].depth : 7;
    const char * title = steps_title(v[i]);
    focus_phase = 133;
    const std::string tb = steps_table(v[i], contextptr); // (DeltaCE: a synthetic division's table)
    std::string t = tb.empty() ? steps_math(v[i], contextptr).print(contextptr) : tb;
    focus_phase = 134;
    if (early_) key_latch();
    if (oom_hit) break;
    char * s = dup(t.c_str(), t.size());
    if (!s) break;
    if (tb.empty()) { unwrap(s); pi_top(s); }
    if (*title || (d < prevd && last[d])) { // a part: a step, or back to the one a part was for
      finish(k0);
      char lb[96];
      strcpy(lb, *title ? "Step " : "Back to step ");
      digits(lb + strlen(lb), *title ? (last[d] = ++num) : last[d]);
      if (*title) lastv[d] = i;
      else { // (Back to step 2: Sum rule, when it fits)
        const char * t = steps_title(v[lastv[d]]);
        const int n = strlen(lb);
        if (n + strlen(t) + 3 < sizeof(lb)) {
          strcpy(lb + n, ": ");
          strcpy(lb + n + 2, t);
          if (ui_text_width(&ui_tb12, lb, -1) > W) lb[n] = 0;
        }
        title = ""; // (steps_title's text is one buffer)
      }
      k0 = NP;
#if !defined HOSTGIAC || defined FLOWCE_EVO
      { // (the first step is whole once the part of its integral in blue is known, or there is none)
        const char * t; int n;
        if (!early_ && SEC && (inner(1, t, n) || (SEC == 1 && (!d || !unsolved())))) first_screen();
      }
#endif
      section(lb, !*title, y);
      if (!*title) y += 22;
      if (NP > k0 && P[k0].kind == K_LINE) { P[k0].lv = d; P[k0].num = last[d]; }
      if (*title) {
        put(K_TITLE, dup(title, strlen(title)), X, y, 0, 14, 11, 0); // (steps_title's text lasts till its next call)
        y += 22;
        const char * f = steps_formula(v[i]);
        if (f) y += add_math(f, strlen(f), X, y, W, 5, K_FORM) + 14;
      }
      fe = -1;
    }
    prevd = d;
    if (!tb.empty()) { // the table centered, at the largest level that fits
      short cw[16], ra[4], rh[4];
      int nc, nr, lv = 3, w = 0;
      while (lv <= LVMIN && ((w = table_geom(s, lv, cw, ra, rh, nc, nr)) == 0 || w > W)) ++lv;
      if (w && w <= W) {
        int h = 0;
        for (int r = 0; r < nr; ++r) h += rh[r];
        put(K_TABLE, s, X + (W - w) / 2, y, w, h, 0, lv); // (put frees s if it cannot keep it)
        y += h + 12;
      }
      else free(s);
      continue;
    }
    const int eq = top(s, '=');
    if (eq > 0 && top(s, ',') < 0 && (starts(s, "integrate(") || starts(s, "diff(") || starts(s, "derive(") || starts(s, "int(")
#if defined FLOWCE_VECTORS || defined HOSTGIAC
        || (v[i].rule >= steps_m3_rule0 && v[i].rule != steps_m3_noalign) // (M3: u x v = det(...), then = i(...)-j(...)+k(...) under it, as on paper)
#endif
        )) {
      if (fe >= 0 && eq == eqn && !strncmp(s, P[fe].s, eq)) { // = under the = above
        const int ex = P[fe].x + P[fe].eqx, lv0 = P[fe].lv, n = strlen(s + eq + 1);
        mi_layout L;
        const int lv = ui_math_fit(s + eq + 1, n, -1, lv0, XR - ex - eqw(lv0), 200, MI_F_IMPLDOT | MI_F_SIZE, L);
        if (lv <= LVMIN && ex + eqw(lv) + L.width <= XR) {
          item * it = put(K_EQ, dup(s + eq + 1, n), ex, y, eqw(lv) + L.width, L.asc + L.desc, L.asc, lv);
          if (it) it->num = 1;
          y += L.asc + L.desc + 12;
        }
        else y += add_math(s + eq + 1, n, X, y, W, lv0, K_EQ, 1) + 12; // (too long there)
      }
      else { // a new equation: where its = is (its left side's width) when on one line
        const int k = NP;
        ++GRP;
        y += add_math(s, strlen(s), X, y, W, 3, K_EQ) + 12;
        fe = -1;
        if (NP == k + 1) { mi_layout L; P[k].eqx = wide(s, eq, P[k].lv, L); fe = k; eqn = eq; }
      }
    }
    else { // working (u = x, dv = ...; an identity): the items of a line side by side when they fit
      if (P[NP - 1].kind != K_WORK) ++GRP;
      const int k0 = NP;
      for (int a = 0; s[a];) {
        int n = top(s + a, ',');
        if (n < 0) n = strlen(s + a);
        mi_layout L;
        const int lv = ui_math_fit(s + a, n, -1, 4, W, 60, MI_F_IMPLDOT | MI_F_SIZE, L);
        const item * p = P + NP - 1;
        const int px = p->x + p->w + 24, pb = p->y + p->base;
        if (a && p->kind == K_WORK && lv <= LVMIN && px + L.width <= XR) { // beside the one before
          item * c = put(K_WORK, dup(s + a, n), px, pb - L.asc, L.width, L.asc + L.desc, L.asc, lv);
          if (c) c->num = 2;
          if (pb + L.desc + 10 > y) y = pb + L.desc + 10;
        }
        else y += add_math(s + a, n, X, y, W, 4, K_WORK) + 10;
        a += n + (s[a + n] == ',');
      }
      if (NP - k0 > 2) for (int k = k0 + 1; k < NP; ++k) if (P[k].num == 2) P[k].num = 3; // (a = 1, b = -5, c = 6)
      y += 4;
    }
    free(s);
  }
  finish(k0);
  if (ans && *ans) { // the answer, a part of its own (instead of a last line "= the answer")
    if (NP > 1 && P[NP - 2].kind != K_TITLE && ((P[NP - 1].kind == K_EQ && P[NP - 1].num == 1) || P[NP - 1].kind == K_WORK) && !strcmp(P[NP - 1].s, ans)) { y = P[NP - 1].y; free(P[--NP].s); }
    k0 = NP;
    section("Answer", 1, y);
    y += 22;
    ++GRP;
    static const char DNE[] = "does not exist", DIV[] = "diverges", CNV[] = "converges", NOS[] = "no solution"; // (a limit's, a series', an equation's text answer)
    const char * tx = starts(ans, DNE) || starts(ans, "no limit") ? DNE : starts(ans, DIV) ? DIV : starts(ans, CNV) ? CNV : starts(ans, NOS) ? NOS : 0; // (sin(1/x) at 0: "no limit (it oscillates)")
    const int b = NP, h = tx ? (put(K_TITLE, dup(tx, strlen(tx)), X + (W - ui_text_width(&ui_tb12, tx, -1)) / 2, y, 0, 16, 13, 0), 16)
                             : add_math(ans, strlen(ans), X, y, W - 12 - (plusc ? 44 : 0), 2, K_ANS);
    if (plusc && NP > b) { // + C after the last line
      item & l = P[NP - 1];
      l.num = ui_text_width(FACE[0][l.lv], "+ ", -1) + ui_text_width(FACE[1][l.lv], "C", -1);
      l.w += 8 + l.num;
    }
    y += h;
    const std::string iv = *head == '[' ? std::string() : interval_text(ans); // (an inequality's: the same in interval notation, under it)
    mi_layout L;
    if (!iv.empty() && ui_math_fit(iv.c_str(), iv.size(), -1, 4, W, 60, MI_F_IMPLDOT | MI_F_SIZE, L) <= LVMIN && L.width <= W) {
      ++GRP;
      y += 10 + add_math(iv.c_str(), iv.size(), X, y + 10, W, 4, K_WORK);
    }
    finish(k0);
  }
  PH = y + 12;
}

// drawing: the math layouts of the last NCL items drawn are kept while the page is shown (a scroll
// draws the same ones again: laying them out was 40% of it; an item cut by a band's edge is drawn
// twice); with no memory for them, the last one only
enum { NCL = 8 };
static mi_layout * CLS;          // heap: NCL layouts
static const item * clk[NCL];    // their items
static unsigned char cln;        // the next one replaced
static mi_layout * CL;
static const item * cl_p;
static void drop_layouts() {
  delete[] CLS; CLS = 0;
  for (int k = 0; k < NCL; ++k) clk[k] = 0;
}
static const mi_layout & item_layout(const item & it) {
  if (!CLS) CLS = new mi_layout[NCL];
  if (CLS) {
    for (int k = 0; k < NCL; ++k) if (clk[k] == &it) return CLS[k];
    const int k = cln;
    cln = (unsigned char)(k + 1 == NCL ? 0 : k + 1);
    clk[k] = 0;
    lay(it.s, strlen(it.s), it.lv, CLS[k]);
    clk[k] = &it;
    return CLS[k];
  }
  if (!CL) CL = new mi_layout;
  if (cl_p != &it) { lay(it.s, strlen(it.s), it.lv, *CL); cl_p = &it; }
  return *CL;
}
static const item * line_of(int sec) {
  for (const item * p = P; p < P + NP; ++p) if (p->kind == K_LINE && p->sec == sec) return p;
  return P;
}
static bool unnamed(int sec) { return report_ && line_of(sec)[1].num == 2; } // (Intercepts, Extrema: on the long page their rows' labels stand for the name)
enum { NX = 18 }; // the long page: a step's title and formula, after its number
static void draw_item(const item & it, int y, bool lit) { // y: its top on the screen; lit: of the part selected
  const int bg = UC_BG;
  const int b = y + it.base, ink = it.kind == K_FORM || (it.kind == K_MATH && it.num == 9) ? UC_SUB : UC_INK;
  const bool alone = cards && report_;
  int x = it.x + (alone && !it.grp ? c_dx : 0);
  if (!cards && it.x == X && (it.kind == K_TITLE || (it.kind == K_FORM && it.w + NX <= W))) x += NX;
  switch (it.kind) {
  case K_LINE: case K_RULE: ui_fill(x, y, it.w, 1, ui_col(0, UC_LINE)); return;
  case K_LABEL:
    if (alone || (cards && it.num == 1)) ui_draw_text(&ui_tb12, it.s, -1, X, b, ui_ramp(0, UC_INK, bg), 0); // (as a step's title)
    else if (it.num != 2) {
      char n[6];
      if (!it.num && !report_) digits(n, line_of(it.sec)->num);
      ui_draw_text(it.num || report_ ? &ui_tr12 : &ui_tb12, it.num || report_ ? it.s : n, -1, x, b, ui_ramp(0, lit ? UC_ACC : UC_SUB, bg), 0);
    }
    return;
  case K_TITLE: ui_draw_text(&ui_tb12, it.s, -1, x, b, ui_ramp(0, UC_INK, bg), 0); return;
  case K_TEXT: ui_draw_text(&ui_tr12, it.s, -1, x, b, ui_ramp(0, it.num ? UC_INK : lit && it.x == X && unnamed(it.sec) ? UC_ACC : UC_SUB, bg), 0); return;
  case K_TABLE: draw_table(it, y, bg); return;
  case K_CHIP: ui_draw_text(&ui_tr12, it.s, -1, x, b, ui_ramp(0, UC_SUB, bg), 0); return;
  case K_WORK: // (a working line broken at its =: the = too)
  case K_EQ:
    if (it.num == 1) { // a line going on: its = first
      ui_draw_text(FACE[0][it.lv], "=", -1, x + gap(it.lv), b, ui_ramp(0, UC_INK, bg), 0);
      x += eqw(it.lv);
    }
  }
  ui_math_draw(item_layout(it), it.s, it.lv, x, b, 0, ink, bg, UC_ACC);
  if (it.kind == K_ANS && it.num) { // + C
    const unsigned char * r = ui_ramp(0, UC_SUB, bg);
    x = it.x + it.w - it.num;
    x += ui_draw_text(FACE[0][it.lv], "+ ", -1, x, b, r, 0);
    ui_draw_text(FACE[1][it.lv], "C", -1, x, b, r, 0);
  }
}
// the page part sec: its top and bottom (its line, the next part's), the page's end
static void part(int sec, int & y0, int & y1) {
  y0 = -1; y1 = PH;
  for (const item * p = P; p < P + NP; ++p)
    if (p->kind == K_LINE) { if (p->sec == sec) y0 = p->y; else if (p->sec == sec + 1) { y1 = p->y; break; } }
}
// The long page's window: under the strip with the problem, over the line of keys (the whole page while the
// steps are worked out). It starts at the page's row top0: the problem is in the strip
static int VT = Y0, VB = UI_H;
static int top0() {
  int y = 0;
  for (const item * p = P; p < P + NP; ++p) {
    if (p->kind == K_LINE) return y ? y - 8 : p->y + 1;
    if (p->kind != K_HEAD && (!y || p->y < y)) y = p->y; // (lines before the first part, a tall one's top)
  }
  return 0;
}
static void scroll_bar(int top) { // where we are
  const int vis = VB - VT, t0 = VT > Y0 ? top0() : 0, ph = PH - t0;
  if (ph <= vis) return;
  const int th = vis - 8, bh = th * vis / ph > 8 ? th * vis / ph : 8;
  ui_fill(UI_W - 5, VT + 4, 2, th, ui_col(0, UC_LINE));
  ui_fill(UI_W - 5, VT + 4 + (th - bh) * (top - t0) / (ph - vis), 2, bh, ui_col(0, UC_SUB));
}
// the page from its row top, in its window: rows [y0, y1); part cur marked at the left;
// stops: at a key (kept for the next getkey); returns the row it reached
static int paint(int top, int cur, bool stops, int y0, int y1) {
  cl_p = 0;
  int h0, h1, b = y0;
  part(cur, h0, h1);
  const int rows = ui_band_open(48);
  for (int e; b < y1; b = e) {
    if (stops && b > y0 && key_waiting()) break;
    e = rows && b + rows < y1 ? b + rows : y1;
    if (e < y1) // the band ends over the first formula its end would cut (drawn twice, its signs' lines each time)
      for (const item * p = P; p < P + NP; ++p) {
        const int y = VT + p->y - top - 2;
        if (y < e && y > b + 8 && y + p->h + 8 > e && p->kind != K_TABLE && p->kind != K_LINE && p->h + 8 <= rows) e = y;
      }
    if (rows) ui_band_begin(b, e);
    ui_fill(0, b, UI_W, e - b, ui_col(0, UC_BG));
    ui_clip(0, b, UI_W, e);
    if (h0 >= 0) ui_mark(VT + h0 + 1 - top, h1 - h0 - 1, 0);
    for (const item * p = P; p < P + NP; ++p) {
      const int y = VT + p->y - top;
      if (y < e && y + p->h + 4 > b) draw_item(*p, y, p->sec == cur);
    }
    ui_noclip();
    scroll_bar(top);
    if (rows) ui_band_end();
  }
  ui_band_close();
  delete CL; CL = 0;
  return b;
}
// the strip over a part or the long page: what is worked on
struct strip { mi_layout H; const char * tag, * s; int n, lv, x, h, base; };
static void strip_fit(strip & t, const char * tag, const char * s, int n) {
  int fl = MI_F_TIDY | MI_F_IMPLDOT;
  if (n > 2 && *s == '[' && strpbrk(s, "=<>") && strchr(s, ',') && s[n - 1] == ']') { ++s; n -= 2; fl = MI_F_TIDY | MI_F_SYSTEM; } // (a system: after a brace)
  t.tag = tag; t.s = s ? s : ""; t.n = n;
  t.x = X + ui_text_width(&ui_tr12, tag, -1) + 10;
  t.lv = ui_math_fit(t.s, n, -1, 5, XR - t.x, 34, fl, t.H);
  t.h = t.H.asc + t.H.desc + 8 > 20 ? t.H.asc + t.H.desc + 8 : 20;
  t.base = Y0 + (t.h + t.H.asc - t.H.desc) / 2;
}
static void strip_draw(const strip & t, int ink) {
  ui_strip(Y0, t.h, 0);
  ui_draw_text(&ui_tr12, t.tag, -1, X, t.base, ui_ramp(0, UC_SUB, UC_BG), 0);
  ui_math_draw(t.H, t.s, t.lv, t.x, t.base, 0, ink, UC_BG, UC_ACC);
}
// ------------------------------------------------------------------ one step at a time
// what part sec works out: the left side of its first equation, or of the next part's at its depth
static bool goal(int sec, const char *& s, int & n) {
  static const char * const ops[] = {"integrate(", "diff(", "int(", "derive(", "limit(", "sum("};
  const int d = line_of(sec)->lv;
  int at = d;
  for (const item * p = line_of(sec); p < P + NP; ++p) {
    if (p->kind == K_LINE && (at = p->lv) < d) break;
    if (at != d || p->num == 1 || (p->kind != K_EQ && p->kind != K_WORK)) continue;
    for (unsigned k = 0; k < sizeof(ops) / sizeof(*ops); ++k)
      if (starts(p->s, ops[k])) { s = p->s; n = top(s, '='); if (n < 0) n = strlen(s); return true; }
  }
  return false;
}
// what the steps inside part cur work out first (blue in its last equation)
static bool inner(int cur, const char *& s, int & n) {
  return cur < SEC && line_of(cur + 1)->lv > line_of(cur)->lv && goal(cur + 1, s, n);
}
enum { CB = 220 }; // the row of the keys' line
static int c_y, c_in, c_sh, c_max; // the step's first row on the screen, its first item's row on the page,
                                   // the shift of its math (centered in the room left), the rows to scroll
static bool c_head(const item & p) { return p.kind == K_FORM || ((report_ || p.num == 1) && p.kind == K_LABEL) || (p.kind == K_TITLE && line_of(p.sec)->num); }
static bool c_skip(const item & p, int cur) { // not drawn: the status bar says it
  if (report_) return p.kind == K_LINE || p.kind == K_HEAD || (p.sec != cur && (p.sec || cur != 1));
  return p.sec != cur || p.kind == K_LINE || (p.kind == K_LABEL && p.num != 1);
}
static int c_low; // an analysis' lines before its first part (the period, the window shown) go under that part's: down by so much
static int c_row(const item & p) { return p.y + (p.sec ? 0 : c_low) - (report_ && p.kind == K_LABEL ? p.num == 3 ? 4 : 26 : 0); } // an item's row of the page, as shown alone (a part's name over its rows)
static void c_place(int cur, int y0) {
  int t = -1, h = 0, m = -1, b = 0, x0 = XR, x1 = X;
  if (report_ && cur == 1) {
    int y0, y1;
    part(1, y0, y1);
    c_low = 0;
    for (const item * p = P; p < P + NP && !c_low; ++p) if (!p->sec && p->kind != K_HEAD) c_low = y1 - p->y;
  }
  for (const item * p = P; p < P + NP; ++p) {
    if (c_skip(*p, cur)) continue;
    const int y = c_row(*p);
    if (t < 0 || (y < t && report_)) { t = y; if (h < y) h = y; }
    if (c_head(*p)) { if (y + p->h > h) h = y + p->h; }
    else {
      if (m < 0 || y < m) m = y;
      if (!p->grp) { if (p->x < x0) x0 = p->x; if (p->x + p->w > x1) x1 = p->x + p->w; }
    }
    if (y + p->h > b) b = y + p->h;
  }
  c_dx = x1 > x0 && x1 - x0 < W ? X + (W - (x1 - x0)) / 2 - x0 : 0;
  c_y = y0 + 10; c_in = t;
  const int room = CB - 8 - c_y - (b - t);
  c_max = room < -6 ? -room : 0; // (a few rows over: into the space over the keys, nothing to scroll)
  c_sh = m >= 0 && room > 0 ? (room + 8 - (m - h)) / 2 : 0; // (to the line, not to its margin)
  if (c_sh < 0) c_sh = 0;
}
static int c_hint(int x, const char * k, const char * t, int ink = UC_SUB) { // a key and what it does; the x after them
  x += ui_draw_text(&ui_tb9, k, -1, x, CB + 14, ui_ramp(0, ink, UC_BG), 0) + 4;
  return x + ui_draw_text(&ui_tr9, t, -1, x, CB + 14, ui_ramp(0, ink, UC_BG), 0) + 14;
}
static void c_arrow(int x, int dx, int dy) { // a small triangle at x, pointing at dx, dy
  for (int k = 0; k < 4; ++k)
    if (dx) ui_fill(x + (dx < 0 ? k : 3 - k), CB + 10 - k, 1, 2 * k + 1, ui_col(0, UC_SUB));
    else ui_fill(x + 3 - k, CB + (dy < 0 ? 8 + k : 11 - k), 2 * k + 1, 1, ui_col(0, UC_SUB));
}
// part cur, off rows scrolled: the line saying what it is about, its title and formula, its math
// centered under them, the keys. Stops at a key (kept for the next getkey), false then
// a step taller than the screen: over rows [a, b), where it goes on above and below, and a bar at the right
enum { SGN = 14 };
static __attribute__((noinline)) void c_signs(int a, int b, int off) {
  for (int k = 0; k < 2; ++k) {
    if (k ? off >= c_max : !off) continue;
    static const char * const t[] = {"more above", "more below"};
    const int y = k ? b - SGN : a, x = (UI_W - 11 - ui_text_width(&ui_tr10, t[k], -1)) / 2;
    ui_fill(0, y, UI_W, SGN, ui_col(0, UC_BG));
    for (int i = 0; i < 4; ++i) ui_fill(x + i, k ? y + 5 + i : y + 8 - i, 7 - 2 * i, 1, ui_col(0, UC_ACC));
    ui_draw_text(&ui_tr10, t[k], -1, x + 11, y + 11, ui_ramp(0, UC_ACC, UC_BG), 0);
  }
  const int h = b - a - 8, bh = h * (b - a) / (b - a + c_max);
  ui_fill(UI_W - 5, a + 4, 2, h, ui_col(0, UC_LINE));
  ui_fill(UI_W - 5, a + 4 + (h - bh) * off / c_max, 2, bh, ui_col(0, UC_SUB));
}
// the report's part cur if its work can be shown (its name), else 0
static __attribute__((noinline)) const char * work_at(int cur) {
  if (!report_ || work_of_) return 0;
  for (const item * p = line_of(cur); p < P + NP; ++p)
    if (p->kind == K_LABEL) return analyze_work(p->s, 0, contextptr) ? p->s : 0;
  return 0;
}
static __attribute__((noinline)) bool card(int cur, int off, int methods) {
  const item * const l = line_of(cur);
  const char * s = HEAD, * in = 0;
  int n = s ? strlen(s) : 0, nin = 0;
  char tag[24];
  strcpy(tag, report_ ? "Function" : "Problem");
  if (l->lv && goal(cur, in, nin)) { // (the step it is inside of: the last one before it less deep)
    int q = cur - 1;
    while (q > 1 && line_of(q)->lv >= l->lv) --q;
    strcpy(tag, "Inside step "); digits(tag + 12, line_of(q)->num);
    s = in; n = nin;
  }
  strip H;
  strip_fit(H, tag, s, n);
  key_latch(); // (here and below: each formula takes 50 to 200 ms, a quick press was lost)
  const int sh = H.h, ink = s && s == in ? UC_ACC : UC_INK; // (before inner, which moves in)
  c_place(cur, Y0 + sh);
  const int ya = Y0 + sh + (off > 0 ? SGN : 0), yb = CB - (off < c_max ? SGN : 0); // the step's rows, its signs left out
  const item * bl = 0; // the equation with the integral worked out next, from x0 to BL's caret
  mi_layout BL;
  int x0 = 0;
  if (inner(cur, in, nin))
    for (const item * p = P; p < P + NP && !bl; ++p) {
      if (p->sec != cur || p->kind != K_EQ) continue;
      int d = 0;
      const char * a = p->s;
      for (; *a && (a == p->s || d || strncmp(a, in, nin)); ++a) d += *a == '(' ? 1 : *a == ')' ? -1 : 0; // (at the
      if (!*a || a[-1] == '/' || a[nin] == '/' || a[nin] == '^') continue; // start: its left side; alone on its rows only)
      const mi_metrics & M = ui_math_metrics(p->lv, MI_F_IMPLDOT);
      mi_build(p->s, strlen(p->s), a - p->s, M, BL);
      x0 = BL.cx;
      key_latch();
      mi_build(p->s, strlen(p->s), a - p->s + nin, M, BL);
      bl = p;
      key_latch();
    }
  const int rows = ui_band_open(48);
  int b = Y0;
  for (int e; b < UI_H; b = e) {
    if (b > Y0 && !early_ && key_waiting()) break; // (the first one is whole: the rest is laid out after it)
    e = rows && b + rows < UI_H ? b + rows : UI_H;
    if (e < CB) // (as paint: the band ends over the first formula it would cut)
      for (const item * p = P; p < P + NP; ++p) {
        const int y = c_skip(*p, cur) ? UI_H : c_y + c_row(*p) - c_in - off + (c_head(*p) ? 0 : c_sh) - 2;
        if (y < e && y > b + 8 && y >= Y0 + sh && y + p->h + 8 > e && p->h + 8 <= rows) e = y;
      }
    if (rows) ui_band_begin(b, e);
    ui_fill(0, b, UI_W, e - b, ui_col(0, UC_BG));
    ui_clip(0, b, UI_W, e);
    if (b < Y0 + sh) strip_draw(H, ink);
    const int t0 = b > ya ? b : ya, t1 = e < yb ? e : yb;
    for (const item * p = P; p < P + NP && t0 < t1; ++p) {
      if (c_skip(*p, cur)) continue;
      const int y = c_y + c_row(*p) - c_in - off + (c_head(*p) ? 0 : c_sh);
      if (y >= t1 || y + p->h + 4 <= t0) continue;
      ui_clip(0, t0, UI_W, t1);
      draw_item(*p, y, false);
      key_latch();
      if (p == bl) {
        const int x = p->x + (p->num == 1 ? eqw(p->lv) : 0);
        ui_clip(x + x0, t0, x + BL.cx + 1, t1);
        ui_math_draw(BL, p->s, p->lv, x, y + p->base, 0, UC_ACC, UC_BG, UC_ACC);
        key_latch();
      }
    }
    ui_clip(0, b, UI_W, e);
    if (c_max) c_signs(Y0 + sh, CB, off);
    if (e > CB) {
      ui_fill(0, CB, UI_W, 1, ui_col(0, UC_LINE));
      c_arrow(X, -1, 0); c_arrow(X + 8, 1, 0);
      int x = c_hint(X + 12, "", report_ && !work_of_ ? "part" : "step");
      if (work_at(cur)) x = c_hint(x, "enter", "work", UC_ACC);
      if (!report_ || work_of_) x = c_hint(x, "enter", early_ || cur < SEC || off < c_max ? "next" : work_of_ ? "report" : "done", UC_ACC);
      if (work_of_ && cur < SEC) x = c_hint(x, "clear", "report");
      if (methods > 1) c_hint(x, "F4", "method");
      const char * const all = report_ && !work_of_ ? "full report" : "all steps";
      c_hint(XR - ui_text_width(&ui_tb9, "F5", -1) - 4 - ui_text_width(&ui_tr9, all, -1), "F5", all);
    }
    ui_noclip();
    if (rows) ui_band_end();
  }
  ui_band_close();
  delete CL; CL = 0; cl_p = 0;
  return b == UI_H;
}
static char * put_s(char * q, const char * s) { strcpy(q, s); return q + strlen(q); }
static const char * card_label(int cur) { // Step 3 of 8 (back to step 2: 2 of 8), Answer, 8 of 8; the long page: All steps, 3 of 8
  static char lbl[32];
  for (const item * p = line_of(cur); p < P + NP; ++p)
    if (p->kind == K_LABEL) {
      const bool a = *p->s == 'A'; // (the answer)
      char * q = put_s(lbl, !cards ? "All steps \xc2\xb7 " : a ? "Answer \xc2\xb7 " : "Step ");
      q = digits(q, a ? NSTEP : atoi(p->s + (p->num ? 13 : 5)));
      digits(put_s(q, " of "), NSTEP);
      break;
    }
  return lbl;
}
static const char * where(int cur) { // an analysis' part: Analysis, 3 of 8; its work: Slope, 1 of 3
  static char lbl[32];
  if (work_of_) digits(put_s(digits(put_s(put_s(lbl, work_of_), " \xc2\xb7 "), cur), " of "), SEC);
  else digits(put_s(digits(put_s(lbl, cards ? "Analysis \xc2\xb7 " : "Full report \xc2\xb7 "), cur), " of "), SEC);
  return lbl;
}
// up/down: the rest of a step taller than the screen, then the next one
static void card_move(int dir, int & cur, int & off) {
  if (dir > 0 ? off < c_max : off > 0) {
    off += dir * 100;
    if (off < 0) off = 0;
    if (off > c_max) off = c_max;
  }
  else if (cur + dir >= 1 && cur + dir <= SEC) { cur += dir; off = 0; }
}

// part cur's mark on or off in the screen's rows [v0, v1) (its number or name too)
static void light(int top, int cur, int part_, int v0, int v1) {
  int h0, h1;
  part(part_, h0, h1);
  if (h0 < 0) return;
  int a = VT + h0 + 1 - top, b = VT + h1 - top;
  if (a < v0) a = v0;
  if (b > v1) b = v1;
  if (a >= b) return;
  ui_noclip();
  if (part_ == cur) ui_mark(a, b - a, 0); else ui_fill(0, a, 3, b - a, ui_col(0, UC_BG));
  const int l = unnamed(part_) ? b : VT + h0 + 28 - top; // (its label's rows)
  if (a < l) paint(top, cur, false, a, l < b ? l : b);
}
// the page on screen (its rows [v0, v1) are right: from row ptop, part pcur lit) turned to row top,
// part cur: its pixels moved and recolored, the rows uncovered painted; v0, v1: the rows right after
static void turn(int top, int cur, int ptop, int pcur, int & v0, int & v1) {
  const int d = top - ptop;
  if (v0 < v1) {
    if (v0 - d < VT) v0 = VT + d; // (the rows that stay on the screen)
    if (v1 - d > VB) v1 = VB + d;
  }
  if (v1 - v0 < 40) { v0 = VT; v1 = paint(top, cur, true, VT, VB); return; }
  if (d) memmove(ui_fb + (v0 - d) * UI_W, ui_fb + v0 * UI_W, (v1 - v0) * UI_W);
  v0 -= d; v1 -= d;
  if (cur != pcur) { light(top, cur, pcur, v0, v1); light(top, cur, cur, v0, v1); }
  ui_noclip();
  ui_fill(0, VT, UI_W, v0 - VT, ui_col(0, UC_BG));
  ui_fill(0, v1, UI_W, VB - v1, ui_col(0, UC_BG));
  ui_fill(UI_W - 5, VT, 2, VB - VT, ui_col(0, UC_BG)); // (the old bar, moved)
  scroll_bar(top);
  if (v0 > VT && paint(top, cur, true, VT, v0) >= v0) v0 = VT;
  if (v1 < VB && !key_waiting()) v1 = paint(top, cur, true, v1, VB);
}
// the last row the long page can start at
static int last_top() { const int t0 = top0(); return PH - t0 > VB - VT ? PH - (VB - VT) : t0; }
// the long page's frame: the strip, the keys; its window set
static void frame(int methods) {
  strip H;
  strip_fit(H, report_ ? "Function" : "Problem", HEAD, HEAD ? strlen(HEAD) : 0);
  ui_noclip();
  strip_draw(H, UC_INK);
  VT = Y0 + H.h; VB = CB;
  ui_fill(0, CB, UI_W, UI_H - CB, ui_col(0, UC_BG));
  ui_fill(0, CB, UI_W, 1, ui_col(0, UC_LINE));
  c_arrow(X, 0, -1); c_arrow(X + 10, 0, 1);
  const int x = c_hint(X + 17, "", report_ && !work_of_ ? "part" : "step");
  if (work_at(1)) c_hint(x, "enter", "work", UC_ACC);
  if (methods > 1) c_hint(x, "F4", "method");
  static const char one[] = "one at a time";
  c_hint(XR - ui_text_width(&ui_tb9, "F5", -1) - 4 - ui_text_width(&ui_tr9, one, -1), "F5", one);
}
// where the page starts when part sec is read: its line near the top (the problem above part 1)
static int stop(int sec, int maxtop) {
  int y0, y1;
  part(sec, y0, y1);
  y0 = sec <= 1 ? top0() : y0 + 1;
  return y0 < maxtop ? y0 : maxtop;
}

// While the steps are worked out (seconds on the CE; Enter showed nothing, the user said): at
// once the problem, as at the top of the page, over "Working out the steps" and the dots of
// "Calculating" (focus_busy_tick, from giac's control_c checks; ON stops, as for any calculation)
static void waiting(const char * head, const char * T = "Working out the steps") {
  SEC = 0; GRP = 1;
  const int wait_y = (Y0 + 10 + add_math(head, strlen(head), X, 10, W, 2, K_HEAD) + UI_H) / 2;
  finish(0);
  if (NP) paint(0, 0, false, VT, VB);
  clear_page();
  ui_fill(0, FOCUS_SB, UI_W, Y0 - FOCUS_SB, ui_col(0, UC_BG)); // (the page starts under them: a graph's rows stayed)
  ui_draw_text(&ui_tr12, T, -1, (UI_W - ui_text_width(&ui_tr12, T, -1)) / 2, wait_y, ui_ramp(0, UC_SUB, UC_BG), 0);
  focus_busy(wait_y + 10);
  focus_status_msg(STOP_KEYS);
}

// the steps of the calculation typed as in (its answer ans): computed (the waiting screen, ON
// stops) and laid out; 0 if done, else why not
static __attribute__((noinline)) const char * build(const char * in, const char * ans) {
  const int S = strlen(in), cap = 2 * S + 32 > 256 ? 2 * S + 32 : 256;
  char * buf = (char *)malloc(cap);
  if (!buf) return "Out of memory";
  const bool square = *in == '\1'; // (F4's completed square of what follows)
  strcpy(buf, in + square);
  answer_prepass(buf, cap, true);
  std::vector<step_t> v;
  std::string head;
  bool ok = false;
  giac::ctrl_c = giac::kbd_interrupted = giac::interrupted = false;
  {
    giac::gen g(buf, contextptr);
    if (square) g = giac::symbolic(giac::at_canonical_form, g);
    if (!giac::interrupted) {
      const steps_free fr(g, contextptr);
      const bool so = g.is_symb_of_sommet(giac::at_solve) && g._SYMBptr->feuille.type == giac::_VECT && !g._SYMBptr->feuille._VECTptr->empty();
      const giac::gen & q = so ? g._SYMBptr->feuille._VECTptr->front() : g;
      if (q.is_symb_of_sommet(giac::at_ou) || q.is_symb_of_sommet(giac::at_and)) { // as typed (giac's has parentheses around each)
        head = so && starts(in, "solve(") ? in + 6 : in;
        if (so) head.resize(head.rfind(','));
      }
      else head = cases_text(steps_problem(g, contextptr));
      if (char * h = dup(head.c_str(), head.size())) {
        unwrap(*h == '[' ? h + 1 : h); pi_top(h);
        for (char * p = h; *p; ++p) if (*p == '(' && isalpha((unsigned char)p[1]) && p[2] == '\'' && p[3] == ')') { p[0] = p[1]; p[1] = '\''; memmove(p + 2, p + 4, strlen(p + 3)); } // ((y')': y'')
        head = h; free(h); } // (2(x+3)=4x-5, not =(4x-5))
      waiting(head.c_str());
      giac::control_c_hook = focus_busy_tick;
      quiet(1);
      focus_phase = 130;
      ok = steps_of(g, v, contextptr);
      focus_phase = 131;
      quiet(0);
    }
  }
  const bool stopped = giac::interrupted || giac::ctrl_c;
  giac::control_c_hook = 0;
  free(buf);
  const char * why = oom_hit ? "Out of memory" : giac::stack_hit ? "Too many recursion levels" : stopped ? "Stopped" :
    !ok || v.empty() ? "No steps for this one" : 0;
  giac::ctrl_c = giac::kbd_interrupted = giac::interrupted = giac::stack_hit = false;
  if (!why) {
    const char * p = in; // an antiderivative (integrate with 2 arguments): + C
    while (*p == ' ') ++p;
    const bool plus_c = indefinite(p);
    giac::gen sa;
    std::string a2; // the answer box: the steps' value for a sum left as is, a series without O(...)
    if (ans && strstr(ans, "sum(") && !v.empty() && (!*steps_title(v.back()) || !strcmp(steps_title(v.back()), "Its limit")))
      ans = (a2 = v.back().b.print(contextptr)).c_str();
    else if (ans && (starts(p, "series(") || starts(p, "taylor(")) && !v.empty()) { // (the steps' polynomial: 1-(x-1)+(x-1)^2,
      if (!giac::is_zero(v.back().b)) ans = (a2 = v.back().b.print(contextptr)).c_str(); // not giac's 1-x+1+(x-1)^2+O((x-1)^3))
      else { // (a last line "p_3(x) = ...", the interval of a series in sigma: the answer as the console has it, no O)
        a2 = ans;
        const size_t o = a2.rfind("+O(");
        if (o != std::string::npos && o && a2[a2.size() - 1] == ')') a2.erase(o);
        ans = a2.c_str();
      }
    }
    else if (ans && steps_answer(v, sa)) // (DeltaCE: a division typed, quotient plus remainder over the divisor)
      ans = (a2 = sa.print(contextptr)).c_str();
    lay_steps(head.c_str(), v, ans, plus_c);
    focus_phase = 132;
    if (oom_hit) { giac::ctrl_c = giac::interrupted = false; why = NP ? 0 : "Out of memory"; }
  }
  focus_busy(0);
  v.clear();
  if (oom_hit) oom_rearm();
  return why;
}

// ---------------------------------------------------------------- the analysis (DeltaCE)
// A row of the report, a table of two columns: its label (gray), its items from COL, on as many lines as
// they need (a line's items on one baseline); no label: its part's name is there.
enum { COL = X + 108 };
static int col_; // where the math starts, after the labels: COL (a step of the work: after its own ones)
static int row(const an_line & l, int y) {
  const bool lab = l.text && *l.text;
  const int lw = lab ? ui_text_width(&ui_tr12, l.text, -1) : 0;
  if (lab && l.math.empty()) { // a sentence
    const int k = NP;
    if (put(K_TEXT, dup(l.text, strlen(l.text)), col_ + lw > XR ? XR - lw : col_, y, lw, 14, 11, 0)) P[k].num = 1;
    return y + 14;
  }
  static const char CUP[] = {MI_CUP, 0};
  const char * sep = l.sep == AN_CUP ? CUP : l.sep == AN_SPACE ? " " : ", ";
  mi_layout SL; // the union sign: math, at the intervals' largest size
  if (l.sep == AN_CUP) ui_math_fit(CUP, 1, -1, 4, 40, 40, MI_F_IMPLDOT | MI_F_SIZE, SL);
  const int sw = l.sep == AN_CUP ? SL.width : ui_text_width(&ui_tr12, sep, -1) + (l.sep == AN_SPACE ? 0 : 5), x0 = col_;
  struct ent { const char * s; int n, x, w, asc, desc, lv, text; } e[16];
  int ne = 0, x = x0, top = y;
  if (lab) { // the label: the first line's first item
    e[ne].s = l.text; e[ne].n = strlen(l.text); e[ne].x = X; e[ne].w = lw; e[ne].asc = 11; e[ne].desc = 3; e[ne].lv = 0; e[ne].text = 2; ++ne;
  }
  const auto place = [&] { // the line's items on one baseline: the row after them
    int a = 0, d = 0;
    for (int i = 0; i < ne; ++i) { if (e[i].asc > a) a = e[i].asc; if (e[i].desc > d) d = e[i].desc; }
    for (int i = 0; i < ne; ++i) {
      const int k = NP;
      if (put(e[i].text ? K_TEXT : K_MATH, dup(e[i].s, e[i].n), e[i].x, top + a - e[i].asc, e[i].w, e[i].asc + e[i].desc, e[i].asc, e[i].lv)) P[k].num = e[i].text == 1;
    }
    return top + a + d;
  };
  const char * m = l.math.c_str();
  for (int first = 1;; first = 0) {
    const char * nl = strchr(m, '\n');
    const int n = nl ? nl - m : strlen(m);
    const bool tx = n && m[0] == '\1';
    mi_layout L;
    int w, asc = 11, desc = 3, lv = 0;
    if (tx) w = ui_text_width(&ui_tr12, m + 1, n - 1);
    else { lv = ui_math_fit(m, n, -1, 4, XR - x0, 60, MI_F_IMPLDOT | MI_F_SIZE, L); w = L.width; asc = L.asc; desc = L.desc; }
    const int need = (first ? 0 : sw) + w;
    if ((x + need > XR && x > x0) || ne > 13) { // the line is full: placed on its baseline (a comma
      if (!first && l.sep == AN_COMMA) { // ends it, a union sign starts the next one)
        e[ne].s = ","; e[ne].n = 1; e[ne].x = x + 2; e[ne].w = ui_text_width(&ui_tr12, ",", 1); e[ne].asc = 11; e[ne].desc = 3; e[ne].lv = 0; e[ne].text = 2; ++ne;
      }
      top = place() + 6; ne = 0; x = x0;
      if (l.sep == AN_COMMA) first = 1;
    }
    if (!first) { e[ne].s = sep; e[ne].n = strlen(sep); e[ne].x = l.sep == AN_SPACE || !ne ? x : l.sep == AN_CUP ? x : x + 2; // (a comma apart from a bracket)
      e[ne].w = sw; e[ne].asc = 11; e[ne].desc = 3; e[ne].lv = 0; e[ne].text = 2;
      if (l.sep == AN_CUP) { e[ne].w = SL.width; e[ne].asc = SL.asc; e[ne].desc = SL.desc; e[ne].lv = 4; e[ne].text = 0; }
      ++ne; x += sw; }
    e[ne].s = tx ? m + 1 : m; e[ne].n = tx ? n - 1 : n; e[ne].x = x; e[ne].w = w; e[ne].asc = asc; e[ne].desc = desc; e[ne].lv = lv; e[ne].text = tx; ++ne;
    x += w;
    if (!nl) break;
    m = nl + 1;
  }
  return place();
}
// the rows of a table (AN_CELLS) from line i on, their cells in columns, thin lines between: the row after them
static __attribute__((noinline)) unsigned cells(const std::vector<an_line> & v, unsigned i, int & y) {
  enum { NC = 4, GAP = 18 };
  short cw[NC];
  int lv = 4, w;
  unsigned e = i;
  while (e < v.size() && v[e].kind == AN_CELLS) ++e;
  for (;; ++lv) { // the largest size all fit in
    w = -GAP;
    for (int c = 0; c < NC; ++c) cw[c] = 0;
    for (unsigned k = i; k < e; ++k) {
      const char * p = v[k].math.c_str();
      for (int c = 0; c < NC; ++c) {
        const int n = strcspn(p, "\t");
        mi_layout L;
        const int t = !n ? 0 : *p == '\1' ? ui_text_width(&ui_tr12, p + 1, n - 1) : wide(p, n, lv, L);
        if (t > cw[c]) cw[c] = t;
        p += n; p += *p == '\t';
      }
    }
    for (int c = 0; c < NC; ++c) w += cw[c] + GAP;
    if (w <= W || lv >= LVMIN) break;
  }
#ifdef FLOWCE_EVO // (its words are wider: the gaps give)
  const int gap = w <= W ? GAP : w <= W + 3 * (GAP - 6) ? GAP - (w - W + 2) / 3 : 6;
#else
  enum { gap = GAP };
#endif
  for (; i < e && !oom_hit; ++i) {
    int a = 11, d = 3;
    for (int pass = 0; pass < 2; ++pass) { // (the row's baseline, then its cells)
      const char * p = v[i].math.c_str();
      for (int c = 0, x = X; c < NC; x += cw[c++] + gap) {
        const int n = strcspn(p, "\t");
        mi_layout L;
        if (n && *p != '\1') { wide(p, n, lv, L); if (!pass) { if (L.asc > a) a = L.asc; if (L.desc > d) d = L.desc; } }
        if (n && pass) {
          item * it = *p == '\1' ? put(K_TEXT, dup(p + 1, n - 1), x, y + a - 11, ui_text_width(&ui_tr12, p + 1, n - 1), 14, 11, 0)
                                 : put(K_MATH, dup(p, n), x, y + a - L.asc, L.width, L.asc + L.desc, L.asc, lv);
          if (it) it->num = !v[i].sep;
        }
        p += n; p += *p == '\t';
      }
    }
    y += a + d + 5;
    if (i + 1 < e) put(K_RULE, 0, X, y, w < W ? w : W, 1, 0, 0);
    y += 6;
  }
  return i;
}
static __attribute__((noinline)) void lay_report(const std::vector<an_line> & v) {
  int y = 10;
  SEC = 0; GRP = 1;
  report_ = true;
  col_ = COL;
  for (unsigned i = 0; i < v.size() && !oom_hit; ++i) {
    const an_line & l = v[i];
    if (l.kind == AN_CELLS) i = cells(v, i, y) - 1;
    else if (l.kind == AN_EQ) {
      char * const s = dup(l.math.c_str(), l.math.size());
      if (!s) break;
      unwrap(s); pi_top(s);
      an_line t = l;
      t.math = s; free(s); t.text = "";
      const int p0 = NP;
      const int c = col_; // (the labels' column is for the rows after it)
      col_ = X;
      y = row(t, y) + 8;
      col_ = c;
      if (*l.text) for (int k = p0; k < NP; ++k) P[k].num = 9; // (a rule)
    }
    else if (l.kind == AN_HEAD) {
      HEAD = dup(l.math.c_str(), l.math.size());
      y += add_math(l.math.c_str(), l.math.size(), X, y, W, 2, K_HEAD) + 14;
    }
    else if (l.kind == AN_SECTION) { // (its name on its first row, unless that has a label of its own)
      const an_line * q = i + 1 < v.size() ? &v[i + 1] : 0;
      const int own = q && q->text && *q->text && !q->math.empty(), as = work_of_ || (own && starts(l.text, "Asym")); // (Vertical, Horizontal: of what is said over them)
      section(l.text ? l.text : l.math.c_str(), as ? 3 : own ? 2 : 0, y);
      if (as) y += 22;
      if (work_of_) {
        col_ = X;
        for (unsigned k = i + 1; k < v.size() && v[k].kind == AN_ROW; ++k) {
          const int w = *v[k].text && !v[k].math.empty() ? X + ui_text_width(&ui_tr12, v[k].text, -1) + 16 : 0;
          if (w > col_) col_ = w;
        }
      }
    }
    else y = row(l, y) + 8;
    key_latch();
  }
  finish(0);
  PH = y;
}
// the analysis of the function typed as in (a calculation's text): computed (the waiting screen,
// ON stops) and laid out; 0 if done, else why not
static __attribute__((noinline)) const char * build_report(const char * in) {
  const int S = strlen(in), cap = 2 * S + 32 > 256 ? 2 * S + 32 : 256;
  char * buf = (char *)malloc(cap);
  if (!buf) return "Out of memory";
  strcpy(buf, in);
  answer_prepass(buf, cap, true);
  std::vector<an_line> v;
  const char * why = 0;
  giac::ctrl_c = giac::kbd_interrupted = giac::interrupted = false;
  {
    giac::gen g(buf, contextptr);
    if (!giac::interrupted) {
      std::string head = giac::eval(g, 1, contextptr).print(contextptr); // (cos(x)^2-sin(x), not as typed)
      waiting(head.c_str(), "Analyzing");
      giac::control_c_hook = focus_busy_tick;
      quiet(1);
      why = analyze_of(g, v, contextptr, true);
      quiet(0);
    }
  }
  const bool stopped = giac::interrupted || giac::ctrl_c;
  giac::control_c_hook = 0;
  free(buf);
  if (oom_hit) why = "Out of memory";
  else if (giac::stack_hit) why = "Too many recursion levels";
  else if (stopped) why = "Stopped";
  giac::ctrl_c = giac::kbd_interrupted = giac::interrupted = giac::stack_hit = false;
#ifdef ANDEBUG // the report as text on CEmu's debug console (scripts/emu_analyze_corpus.py; -A's format)
  ADBG("== %s   [%s]\n", in, why ? why : "ok");
  for (unsigned i = 0; i < v.size(); ++i) {
    std::string m = v[i].math;
    for (unsigned k = 0; k < m.size(); ++k) { if (m[k] == '\n') m[k] = '|'; else if (m[k] == '\1') m[k] = '~'; }
    if (v[i].kind == AN_SECTION) ADBG("  %s\n", v[i].text ? v[i].text : m.c_str());
    else ADBG("    %s%s%s\n", v[i].text ? v[i].text : "", v[i].text && *v[i].text && !m.empty() ? ":  " : "", m.c_str());
  }
#endif
  if (!why) {
    lay_report(v);
    if (oom_hit) { giac::ctrl_c = giac::interrupted = false; why = NP ? 0 : "Out of memory"; }
  }
  focus_busy(0);
  v.clear();
  if (oom_hit) oom_rearm();
  return why;
}

// up/down from part cur at top: within a part taller than the screen, else to the next part
static void move(int dir, int & cur, int & top, int maxtop) {
  const int vis = VB - VT;
  int y0, y1;
  part(cur, y0, y1);
  if (dir > 0 && y1 > top + vis && top < maxtop) { // the rest of the part, a screen at most
    top = y1 - vis + 6 < top + vis - 40 ? y1 - vis + 6 : top + vis - 40;
    if (top > maxtop) top = maxtop;
  }
  else if (dir < 0 && top > stop(cur, maxtop)) top = top - (vis - 40) > stop(cur, maxtop) ? top - (vis - 40) : stop(cur, maxtop);
  else if (cur + dir >= 1 && cur + dir <= SEC) { cur += dir; top = stop(cur, maxtop); }
}

static int show(const char * why, int methods);
void focus_steps(const char * in, const char * ans) {
  steps_method = 0;
  for (;;) { // (DeltaCE) F4: the problem's next method (a division: long, synthetic, factor and cancel)
    focus_status_label("Steps");
    const char * why = build(in, ans);
    if (why && !strcmp(why, "No steps for this one")) focus_steps_none(in);
    if (show(why, steps_methods) != KEY_CTRL_F4) break;
    ++steps_method;
  }
  steps_method = 0;
}
// DeltaCE: a function's analysis (analyze.cc), on the steps' page
int focus_analyze(const char * in) { // the key that left
  focus_status_label("Analysis");
  const int key = show(build_report(in), 0);
  analyze_forget();
  return key;
}
// (DeltaCE) the page's keys: up/down read on (a part taller than the screen a screen at a time),
// left/right a whole part, 2nd up/down the first part and the answer; the status bar says where.
// F4 with methods (more than one) leaves for the next. A part at a time first, F5 changes between that
// and the page. Returns the key that left
// the work's first step, drawn before the rest is worked out (up to 8 s); keys pressed meanwhile are kept
static bool work_tick() { key_latch(); return false; }
static void first_work(const std::vector<an_line> & v) {
  char * const h = HEAD;
  lay_report(v);
  HEAD = h;
  if (oom_hit) return;
  focus_status_label(work_of_); // (how many steps: not known yet)
  early_ = cards = true;
  card(1, 0, 0);
  drop_layouts();
  giac::control_c_hook = work_tick;
}
// that part's work as the page (HEAD: the function's text); 0, else why not
static __attribute__((noinline)) const char * lay_work(const char * part) {
  std::vector<an_line> v;
  giac::ctrl_c = giac::kbd_interrupted = giac::interrupted = false;
  char * const h = dup(HEAD, strlen(HEAD));
  P = 0; HEAD = h; NP = CAPN = 0;
  drop_layouts();
  early_ = false;
  work_of_ = part;
  quiet(1);
  analyze_first = first_work;
  analyze_work(part, &v, contextptr);
  analyze_first = 0;
  giac::control_c_hook = 0;
  quiet(0);
  const char * const why = oom_hit ? "Out of memory" : giac::interrupted || giac::ctrl_c ? "Stopped" : 0;
  giac::ctrl_c = giac::kbd_interrupted = giac::interrupted = giac::stack_hit = false;
  if (oom_hit) { v.clear(); oom_rearm(); }
  if (why) return why;
  HEAD = 0;
  clear_page(); // (the first step alone)
  lay_report(v);
  HEAD = h;
  if (oom_hit) { giac::ctrl_c = giac::interrupted = false; v.clear(); oom_rearm(); }
  return 0;
}
// enter on the report's part cur: its work, and the report back after it
static __attribute__((noinline)) void open_work(int cur) {
  const char * const part = work_at(cur);
  if (!part) return;
  item * const p = P;
  char * const h = HEAD;
  const int n = NP, c = CAPN, ph = PH, g = GRP, s = SEC;
  const bool k = cards;
  const char * const why = lay_work(part);
  if (why) {
#if !defined HOSTGIAC || defined FLOWCE_EVO
    while (key_waiting()) key_discard(); // (the clear that stopped it)
#endif
    clear_page();
    early_ = false; // (the report is drawn again)
  }
  else show(0, 0);
  work_of_ = 0;
  P = p; HEAD = h; NP = n; CAPN = c; PH = ph; GRP = g; SEC = s;
  cards = k; report_ = true;
  if (why) focus_status_msg(why);
}
static int show(const char * why, int methods) {
  focus_status_msg(0);
  int key;
  if (why && !strcmp(why, "No steps for this one")) { // (not an error: said in the status bar, the console back)
    clear_page();
    focus_status_label(0);
    focus_invalidate();
    focus_status_msg("No steps for this one");
    return 0;
  }
  if (why) {
    clear_page();
    focus_note(why, 0);
    GetKey(&key);
    key = 0; // (a key after an error leaves)
  }
  else {
    int maxtop = 0, top = 0, cur = 1, ptop = 0, pcur = 1, v0 = 0, v1 = 0, off = 0; // (ptop, pcur: the page on screen, its rows [v0, v1) finished)
    cards = SEC;
    for (;;) {
      if (cards) {
        focus_status_label(report_ ? where(cur) : card_label(cur));
        bool whole = true, out = false;
        if (!early_) whole = card(cur, off, methods);
        else c_place(1, c_y - 10); // (drawn before the rest was laid out)
        early_ = false;
        const int c0 = cur, o0 = off;
        do {
          GetKey(&key);
          if (report_) focus_status_msg(0); // (Stopped)
          if (report_ && !work_of_ && (key == KEY_CTRL_EXE || key == KEY_CTRL_OK)) { // (its work; a part without: nothing)
            if (work_at(cur)) { open_work(cur); break; }
            continue;
          }
          out = key == KEY_CTRL_EXIT || key == KEY_CTRL_AC || key == KEY_CTRL_F5 || (key == KEY_CTRL_F4 && methods > 1);
          if (key == KEY_CTRL_EXE || key == KEY_CTRL_OK) { // on, as down; after the last step out
            card_move(1, cur, off);
            out = cur == c0 && off == o0;
          }
          if (key == KEY_CTRL_DOWN) card_move(1, cur, off);
          if (key == KEY_CTRL_UP) card_move(-1, cur, off);
          if (key == KEY_CTRL_RIGHT && cur < SEC) { ++cur; off = 0; }
          if (key == KEY_CTRL_LEFT && cur > 1) { --cur; off = 0; }
          if (key == KEY_CTRL_PAGEDOWN) { cur = SEC; off = 0; }
          if (key == KEY_CTRL_PAGEUP) { cur = 1; off = 0; }
        } while (!out && whole && cur == c0 && off == o0);
        if (!out) continue;
        if (key != KEY_CTRL_F5) break;
        cards = false;
      }
      if (VB != CB) { // (the long page, now shown)
        frame(methods);
        maxtop = last_top();
        ptop = top = stop(cur, maxtop); v0 = v1 = VT;
      }
      if (SEC > 1) focus_status_label(report_ ? where(cur) : card_label(cur));
      if (top != ptop || cur != pcur || v0 > VT || v1 < VB) turn(top, cur, ptop, pcur, v0, v1);
      ptop = top; pcur = cur;
      GetKey(&key);
      if (report_ && !work_of_ && (key == KEY_CTRL_EXE || key == KEY_CTRL_OK)) { open_work(cur); continue; }
      if (key == KEY_CTRL_EXIT || key == KEY_CTRL_AC || (key == KEY_CTRL_F4 && methods > 1)) break;
      if (key == KEY_CTRL_EXE || key == KEY_CTRL_OK) {
        move(1, cur, top, maxtop);
        if (cur == pcur && top == ptop) break;
      }
      if (key == KEY_CTRL_F5 && SEC) { cards = true; VT = Y0; VB = UI_H; off = 0; continue; }
      if (key == KEY_CTRL_DOWN) move(1, cur, top, maxtop);
      if (key == KEY_CTRL_UP) move(-1, cur, top, maxtop);
      if (key == KEY_CTRL_RIGHT && cur < SEC) top = stop(++cur, maxtop);
      if (key == KEY_CTRL_LEFT && cur > 1) top = stop(--cur, maxtop);
      if (key == KEY_CTRL_PAGEDOWN) top = stop(cur = SEC, maxtop);
      if (key == KEY_CTRL_PAGEUP) top = stop(cur = 1, maxtop);
    }
  }
  cards = false;
  VT = Y0; VB = UI_H;
  clear_page();
  focus_status_label(0);
  focus_invalidate();
  return key;
}

#ifdef HOSTGIAC
// tools/hostgiac -W, -V: the screen of an analysis, of the steps of in (answer ans) after stop presses
// of down, drawn off screen; the number of parts, -1 if none
static int preview(const char * why, int stop) {
  if (why) { clear_page(); return -1; }
  int top = 0, cur = 1;
  if (const char * w = getenv("WORK")) for (int k = 1; k <= SEC; ++k) if (const char * p = work_at(k)) if (!strcmp(w, p)) { lay_work(p); break; } // (WORK=Slope: that part's)
  cards = SEC && !getenv("LONG"); // (LONG=1: the long page)
  if (cards) for (int i = 0; card(cur, top, steps_methods), i < stop; ++i) card_move(1, cur, top);
  else {
    frame(steps_methods);
    const int maxtop = last_top();
    top = top0();
    for (int i = 0; i < stop; ++i) move(1, cur, top, maxtop);
    paint(top, cur, false, VT, VB);
  }
  cards = false;
  VT = Y0; VB = UI_H;
  const int n = SEC;
  clear_page();
  work_of_ = 0; analyze_forget();
  return n;
}
int focus_analyze_preview(const char * in, int stop) { return preview(build_report(in), stop); }
int focus_steps_preview(const char * in, const char * ans, int stop) { return preview(build(in, ans), stop); }
#endif
