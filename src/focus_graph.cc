// focus_graph.cc - DeltaCE's graph screen: y = f(x) (one to four functions), equations in x and y,
// parametric and polar curves (plotparam, plotpolar), slope fields and their solutions (plotfield,
// plotode); KhiCAS's own plots and graph view are not built. Made to be easier than the
// calculator's own grapher:
// - a bar that says what the keys do: pan/trace, zoom, points, table, more;
// - pan: the arrows move the view while held, + and - zoom while held (on the middle of the
//   screen); trace: the arrows move a cursor along a curve (up/down: the next curve);
// - the grid and its numbers follow the zoom (steps of 1, 2, 5 x 10^k); zoomed in, dots on the
//   curves at the grid's x, and their coordinates when that setting is on;
// - the key points (zeros, extrema, inflection points from the analysis, analyze.cc; where the
//   curves cross), exact; the cursor jumps to them (F3, 2nd left/right);
// - a table of values, the tangent line, the area under the curve, f' too, the analysis.
// Fast: each function is compiled to a small program over floats (giac's evalf took 0.4-0.8 s a
// redraw on the calculator). A frame is about 0.5 s; while a key is held, 0.1 to 0.2 s (every 4th
// column, lines without anti-aliasing; a view moved by whole pixels reuses the rows it had).
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifdef FLOWCE_EVO
#include "evo_api.h"
#include "evo_runtime.h"
#endif
#include <giac/giacPCH.h> // first: its "#define std ustl"
#include "k_csdk.h"
#include "focus.h"
#include "ui_gfx.h"
#include "ramcode.h"
#include "ui_font.h"
#include "ui_fontdata.h"
#include "ui_math.h"
#include "analyze.h"
using namespace giac;
extern giac::context * contextptr;
extern "C" { extern volatile char oom_soft; } // allocator_custom.c: malloc returns 0 when memory is short
extern int dconsole_mode; // console.cc: 0, giac's notes go nowhere
#define NOINL __attribute__((noinline))

int focus_prompt(const char * title, const char * label, std::string & s, bool numeric); // focus_menu.cc

// ---------------------------------------------------------------- the functions, compiled
enum { O_X, O_C, O_ADD, O_MUL, O_NEG, O_INV, O_IPOW, O_POW, O_ROOT, O_F1, O_Y, O_T, O_IF, O_GOTO, O_WAVE }; // (O_IF: skips fn operations unless the value it takes is > 0, or = 0 with c = 1; O_WAVE: stepped(), below)
enum { F_SIN, F_COS, F_TAN, F_EXP, F_LN, F_SQRT, F_ABS, F_ASIN, F_ACOS, F_ATAN, F_SINH, F_COSH, F_TANH, F_LOG10, F_FLOOR, F_CEIL };
enum { NMAX = 6, NGRP = 4, PMAX = 80, SMAX = 20, NT = 4, NC = 60, CR = 40 };
struct prog { unsigned char op[PMAX], fn[PMAX]; float c[PMAX]; unsigned char n, depth, ok, pole, jump; }; // (pole: 1/x, tan, a sign change through infinity; jump: floor, ceil, a piecewise function)
// Drawing the equations not solved for y (implicit(), below)
struct wav { int p, d, n; short i0, i1; unsigned char k; }; // sin, cos or tan (k) of what is linear along a row: its phase at column 0, its step; the operations it stands for; not for i0..i1
struct imp {
  prog t, q[2];                    // the equation with its parts in x alone as tables (O_T), then with y's put in, for two rows
  float x[NC], T[NT][NC], V[2][NC]; // the columns' x, those parts there, the two rows' values
  signed char S[2][NC];            // their signs (-1, 1; 0: none; 2: not evaluated)
  unsigned char Z[2][NC];          // where F is 0 between a corner and the next (zero_at; 255: not worked out)
  int L[13][18]; unsigned char E[13][18]; // F at the corners of the 24 px blocks, one more around: 16 bits, its exponent (255: none)
  unsigned short skip[NGRP][10];   // the blocks no curve enters (a bit per column of blocks)
  int nt, g, i, nx; bool lat;          // tables used; the cells' size they are for (0: none); the column evaluated; skip is this view's
  wav R[4];                        // the two rows' (two each)
  int rn[2];                       // which rows of corners V, S and q are for (-1: none)
  float y[2]; bool put[2];         // those rows' y; it is put into q
  // The cells of 6 px stay where they are on the plane while the view pans: F at their corners is kept (C, CR
  // rows of NC, the plane's columns and rows modulo that), and only what comes into view worked out
  float * C;                       // (0: no room, or several equations)
  int px, py, ox, oy, gc, gr;      // the view's shift since C was empty; what the first cell sticks out by, left and above (up to a block of 24 px); its place
  int lc, lr; bool lk;             // the place L is for; it can be used
};
static imp * IW_;
static prog * P_;          // the functions' programs
static gen * F_;           // the functions (giac), F_[i]
static int NF;             // how many
static gen * X_;           // the variable
static gen * Yv_;          // y, in equations (x^2+y^2=25); 0: none
// What is drawn: the curves y = f(x) (F_, P_; an equation solved for y gives one per solution:
// y = sqrt(25-x^2), y = -sqrt(25-x^2)) and the vertical lines (x = 3: VX), each of an equation typed
// (GRP: its color); the equations that are not solved for y as such (F(x, y) = 0: IM_, IP_, IG_)
static unsigned char GRP[NMAX];
static float VX[NMAX];     // a vertical line's x, NAN for a curve
static gen * IM_;          // F(x, y) of an equation drawn as such (x^3+y^3=6xy)
static prog * IP_;
static unsigned char IG_[NGRP];
static struct { int o[4]; unsigned char n; } LV_[NGRP]; // n > 0: the equation is u = o[i]/65536 + k for every whole k, IM_ u itself (tan(xy) = 1: xy/pi = 1/4 + k)
static int NI, NGR;        // how many such equations; how many typed
static bool rel_;          // one is not of the kind y = f(x) (a circle, x = 3)
static gen * EQ_;          // each typed one as F(x, y) = 0 (y-f(x) for a function): where two cross
static prog * RG_;         // inequalities (y<-2): each as F(x, y) > 0, its border drawn as an equation, the region of all of them tinted
static int NR_;            // how many
static unsigned char RI_[NGRP]; // which typed one each is
static short * RR_;        // the region: 4 runs of rows a strip (strip_of), for the view RV_
static float RV_[5];
static unsigned char dash_; // the typed ones (a bit each) whose border does not count
static float * DAT_;       // (DeltaCE) data points drawn with the curves (focus_stats.cc: the points
static int DATN_;          // a curve was fitted to): their x, then their y (by x); how many
static int tpi;            // the point traced (tf == NF: the points)
static const unsigned char COLS[NGRP] = {UC_ACC, UC_RED, UC_PURPLE, UC_ORANGE};
static float ang_ = 1;      // an angle's unit in radians: with Degrees set, pi/180 (sin(x)'s first window: -360 to 360)
static unsigned char trig_; // what is drawn has a sin, cos or tan of what is linear in x and y (1); of another argument, an asin, acos or atan (2)
static bool wide() { return ang_ != 1 && (trig_ & 1); }
static NOINL float fl(const gen & g);
static bool fin(float v);
static NOINL void see_trig(const gen & g) {
  if (g.type == _VECT) { for (unsigned i = 0; i < g._VECTptr->size(); ++i) see_trig((*g._VECTptr)[i]); return; }
  static const unary_function_ptr * const fs[] = {at_sin, at_cos, at_tan, at_asin, at_acos, at_atan};
  for (int k = 0; k < 6; ++k) {
    const vecteur w = lop(g, fs[k]);
    for (unsigned i = 0; i < w.size(); ++i) {
      const gen & a = w[i]._SYMBptr->feuille;
      const vecteur ids = lidnt(a);
      bool lin = k < 3;
      for (unsigned j = 0; j < ids.size(); ++j) if (evalf(ids[j], 1, contextptr).type != _DOUBLE_ && !fin(fl(derive(a, ids[j], contextptr)))) lin = false;
      trig_ |= lin ? 1 : 2;
    }
  }
}
static inline unsigned char col(int i) { return COLS[GRP[i] & 3]; }

static NOINL bool emit(prog & p, int op, float c, int fn, int d) {
  if (p.n >= PMAX) return false;
  p.op[p.n] = (unsigned char)op; p.c[p.n] = c; p.fn[p.n] = (unsigned char)fn; ++p.n;
  if (d > p.depth) p.depth = (unsigned char)d;
  if (op == O_INV || (op == O_IPOW && fn < 64) || (op == O_F1 && fn == F_TAN)) p.pole = 1;
  if (op == O_IF || (op == O_F1 && fn >= F_FLOOR)) p.jump = 1;
  return d < SMAX;
}
// g as a float (NAN: not a real number)
static NOINL float fl(const gen & g) {
  const gen z = evalf(g, 1, contextptr);
  return z.type == _INT_ ? (float)z.val : z.type == _DOUBLE_ ? (float)z._DOUBLE_val : NAN;
}
static bool fin(float v);
static NOINL bool cnum(const gen & g, float & v) { // a number (pi, 2/3, sqrt(2) too)
  if (g.type == _IDNT && (g == *X_ || (Yv_ && g == *Yv_))) return false;
  v = fl(g);
  return fin(v);
}
static bool comp(prog & p, const gen & g, int d);
// condition c (a < b, a >= b..., and): its O_IFs, to be given what to skip, are added to at[n]
static bool cond(prog & p, const gen & c, int d, unsigned char * at, int & n) {
  if (c.type != _SYMB || c._SYMBptr->feuille.type != _VECT) return false;
  const unary_function_ptr & s = c._SYMBptr->sommet;
  const vecteur & v = *c._SYMBptr->feuille._VECTptr;
  if (s == at_and) {
    for (unsigned i = 0; i < v.size(); ++i) if (!cond(p, v[i], d, at, n)) return false;
    return true;
  }
  const bool lt = s == at_inferieur_strict || s == at_inferieur_egal, eq = s == at_inferieur_egal || s == at_superieur_egal;
  if (v.size() != 2 || n == 4 || !(lt || eq || s == at_superieur_strict)) return false;
  if (!comp(p, v[lt], d) || !comp(p, v[!lt], d + 1) || !emit(p, O_NEG, 0, 0, d + 2) || !emit(p, O_ADD, 0, 0, d + 2)) return false;
  at[n++] = p.n;
  return emit(p, O_IF, eq, 0, d + 1);
}
// piecewise(c1, v1, c2, v2, ..., else) from its i-th argument, when(c, a, b): only the part that holds is worked out
static bool parts(prog & p, const vecteur & v, unsigned i, int d) {
  if (i == v.size()) return emit(p, O_C, NAN, 0, d + 1); // (none holds, no else)
  if (i + 1 == v.size()) return comp(p, v[i], d);
  unsigned char at[4];
  int n = 0;
  if (!cond(p, v[i], d, at, n) || !comp(p, v[i + 1], d)) return false;
  const int go = p.n;
  if (!emit(p, O_GOTO, 0, 0, d + 1)) return false;
  for (int k = 0; k < n; ++k) p.fn[at[k]] = (unsigned char)(p.n - 1 - at[k]);
  if (!parts(p, v, i + 2, d)) return false;
  p.fn[go] = (unsigned char)(p.n - 1 - go);
  return true;
}
// g compiled into p, its value at stack depth d (+1)
static bool comp(prog & p, const gen & g, int d) {
  float v;
  if (g.type == _IDNT && g == *X_) return emit(p, O_X, 0, 0, d + 1);
  if (g.type == _IDNT && Yv_ && g == *Yv_) return emit(p, O_Y, 0, 0, d + 1);
  if (g.type != _SYMB) return cnum(g, v) && emit(p, O_C, v, 0, d + 1);
  if (!depend(g, *X_->_IDNTptr) && !(Yv_ && depend(g, *Yv_->_IDNTptr))) return cnum(g, v) && emit(p, O_C, v, 0, d + 1);
  const unary_function_ptr & s = g._SYMBptr->sommet;
  const gen & a = g._SYMBptr->feuille;
  if (s == at_plus || s == at_prod) {
    if (a.type != _VECT || a._VECTptr->empty()) return false;
    const vecteur & v2 = *a._VECTptr;
    if (!comp(p, v2[0], d)) return false;
    for (unsigned i = 1; i < v2.size(); ++i)
      if (!comp(p, v2[i], d + 1) || !emit(p, s == at_plus ? O_ADD : O_MUL, 0, 0, d + 1)) return false;
    return true;
  }
  if (!Yv_ && a.type == _VECT && (s == at_piecewise || s == at_when)) return parts(p, *a._VECTptr, 0, d); // (not for fold: no jumps)
  if (s == at_neg) return comp(p, a, d) && emit(p, O_NEG, 0, 0, d + 1);
  if (s == at_inv) return comp(p, a, d) && emit(p, O_INV, 0, 0, d + 1);
  if (s == at_pow && a.type == _VECT && a._VECTptr->size() == 2) {
    const gen & b = a[0], & e = a[1];
    if (e.type == _INT_ && e.val >= -64 && e.val <= 64) return comp(p, b, d) && emit(p, O_IPOW, 0, e.val + 64, d + 1); // (the exponent + 64)
    if (e.type == _FRAC && e._FRACptr->num.type == _INT_ && e._FRACptr->den.type == _INT_) {
      const int q = e._FRACptr->den.val, n = e._FRACptr->num.val;
      if (q == 2 && n == 1) return comp(p, b, d) && emit(p, O_F1, 0, F_SQRT, d + 1);
      if (q & 1) // an odd root, real for negative bases too (the textbooks' cube root of -8: -2)
        return comp(p, b, d) && emit(p, O_ROOT, 1.0f / q, 0, d + 1) && (n == 1 || emit(p, O_IPOW, 0, n + 64, d + 1)); // (1/q: no division at each x)
    }
    return comp(p, b, d) && comp(p, e, d + 1) && emit(p, O_POW, 0, 0, d + 2);
  }
  if (s == at_surd && a.type == _VECT && a._VECTptr->size() == 2 && a[1].type == _INT_)
    return comp(p, a[0], d) && emit(p, O_ROOT, 1.0f / a[1].val, 0, d + 1);
  static const unary_function_ptr * const * const fs[] = {&at_sin, &at_cos, &at_tan, &at_exp, &at_ln, &at_sqrt, &at_abs,
    &at_asin, &at_acos, &at_atan, &at_sinh, &at_cosh, &at_tanh, &at_log10, &at_floor, &at_ceil};
  for (int k = 0; k < (int)(sizeof(fs) / sizeof(fs[0])); ++k)
    if (s == **fs[k]) {
      if (!comp(p, a, d)) return false;
      if (ang_ != 1 && k <= F_TAN && (!emit(p, O_C, ang_, 0, d + 2) || !emit(p, O_MUL, 0, 0, d + 2))) return false;
      if (!emit(p, O_F1, 0, k, d + 1)) return false;
      return ang_ == 1 || k < F_ASIN || k > F_ATAN || (emit(p, O_C, 1 / ang_, 0, d + 2) && emit(p, O_MUL, 0, 0, d + 2));
    }
  return false;
}
// sin and cos for the curves' pixels (quick_): a table, 3e-5; sinf takes 20 float operations, each a
// call to the OS's routines (1000 cycles), this 3. A period is 2^22, the phase the low bits of u 2^22/2pi.
static const unsigned short QS[129] = {
  0, 804, 1608, 2412, 3216, 4019, 4821, 5623, 6424, 7223, 8022, 8820, 9616, 10411, 11204, 11996,
  12785, 13573, 14359, 15142, 15924, 16703, 17479, 18253, 19024, 19792, 20557, 21319, 22078, 22834, 23586, 24334,
  25079, 25820, 26557, 27291, 28020, 28745, 29465, 30181, 30893, 31600, 32302, 32999, 33692, 34379, 35061, 35738,
  36409, 37075, 37736, 38390, 39039, 39682, 40319, 40950, 41575, 42194, 42806, 43411, 44011, 44603, 45189, 45768,
  46340, 46905, 47464, 48014, 48558, 49095, 49624, 50145, 50659, 51166, 51664, 52155, 52638, 53113, 53580, 54039,
  54490, 54933, 55367, 55794, 56211, 56620, 57021, 57413, 57797, 58171, 58537, 58895, 59243, 59582, 59913, 60234,
  60546, 60850, 61144, 61429, 61704, 61970, 62227, 62475, 62713, 62942, 63161, 63371, 63571, 63762, 63943, 64114,
  64276, 64428, 64570, 64703, 64826, 64939, 65042, 65136, 65219, 65293, 65357, 65412, 65456, 65491, 65515, 65530,
  65535};
static bool quick_;
// a float's bits (s.m: the 16 highest of its value's 24, the first not kept: always 1; s.e: its sign, its exponent / 2)
union fbits { float f; unsigned long u; struct __attribute__((packed)) { unsigned char l; unsigned short m; unsigned char e; } s; };
static inline int expo2(const volatile fbits & b) { // (volatile: read by bytes. As a long shifted by 23, a loop, it took 0.3 s a frame)
  return (b.s.e & 0x7f) << 1 | b.s.m >> 15; }
// u's phase, a period 2^24 (in whole numbers: the CE's conversion is wrong from -2^24 to -2^23, sin x from -25 to -12.6)
static NOINL int turn(float u) {
  volatile fbits p;
  p.f = u * 2670176.86f;
  const int e = expo2(p) - 150;
  unsigned m = (unsigned)(p.u & 0x7fffffUL) | 0x800000;
  m = e < -23 ? 0 : e < 0 ? m >> -e : m << e;
  return (int)(p.s.e & 128 ? 0 - m : m) & 0xFFFFFF;
}
static NOINL int qs(int t) { // sin at phase t, x 65535
  const int q = t >> 20 & 3;
  int r = t & 0xFFFFF;
  if (q & 1) r = 0x100000 - r;
  const int i = r >> 13, f = r & 0x1FFF; // (128 steps a quarter)
  const int v = i == 128 ? QS[128] : QS[i] + (((int)QS[i + 1] - (int)QS[i]) * f >> 13);
  return q & 2 ? -v : v;
}
static NOINL float wave(int k, int t) { // k (sin, cos, tan) at turn t
  t >>= 2;
  const int s = k == F_COS ? 0 : qs(t), c = k == F_SIN ? 0 : qs(t + 0x100000);
  return k == F_TAN ? (float)s / (float)c : (k == F_SIN ? s : c) * (1.0f / 65535);
}
static bool wider(float a, float b);
static float fun1(int k, float u) {
  if (quick_ && k <= F_TAN && wider(u, 1) && wider(3000, u)) return wave(k, turn(u)); // (|u| < 1: x - sin(x) over x^3 there, the table's error was a spike)
  switch (k) {
  case F_SIN: return sinf(u); case F_COS: return cosf(u); case F_TAN: return tanf(u);
  case F_EXP: return expf(u); case F_LN: return u > 0 ? logf(u) : NAN;
  case F_SQRT: return u >= 0 ? sqrtf(u) : NAN; case F_ABS: return fabsf(u);
  case F_ASIN: return u >= -1 && u <= 1 ? asinf(u) : NAN; case F_ACOS: return u >= -1 && u <= 1 ? acosf(u) : NAN;
  case F_ATAN: return atanf(u); case F_SINH: return sinhf(u); case F_COSH: return coshf(u); case F_TANH: return tanhf(u);
  case F_LOG10: return u > 0 ? log10f(u) : NAN; case F_FLOOR: return floorf(u); case F_CEIL: return ceilf(u);
  }
  return NAN;
}
// v a number (not NaN, not infinite), by its bits: the CE's float library compares NaN equal to itself
static NOINL bool fin(float v) {
  union { float f; unsigned long u; } q;
  q.f = v;
  return (q.u & 0x7f800000UL) != 0x7f800000UL;
}
// Once an e^u was too large for a float (BIG): what an operation makes of it. 1/(3+BIG) is 0; with
// BIG where the size counts (BIG/BIG, BIG-BIG, 0 BIG, a root), the value is not known.
// 0: nothing large here, as usual; 1: done (*sp, or sp[-1] of two); -1: not known
static const float BIG = 1.6e38f;
#define LARGE(b) (((b) & 0x7f) >= 0x7d) // (a float's top byte: its sign, its exponent / 2; from 1e37)
static NOINL int bigop(int op, int fn, float * sp) {
  if (op == O_X || op == O_Y || op == O_C || op == O_T || op == O_NEG || op == O_WAVE) return 0;
  unsigned char * const a = (unsigned char *)sp + 3, * const b = a - 4;
  const bool two = op == O_ADD || op == O_MUL || op == O_POW, lb = two && LARGE(*b);
  if (!LARGE(*a)) { if (!lb) return 0; }
  else {
    if (op == O_INV || (op == O_IPOW && fn < 64)) { *sp = 0; return 1; }
    if (op == O_F1 && fn == F_EXP) return 0;
    if (op == O_IPOW) { if (!(fn & 1)) *a &= 0x7f; return 1; } // (its square: BIG)
    if (lb) return -1;
  }
  if (op == O_ADD) return 0; // (BIG + 3: BIG)
  if (op != O_MUL || !(*a & 0x7f) || !(*b & 0x7f)) return -1; // (0 BIG)
  sp[-1] = (*a ^ *b) & 0x80 ? -BIG : BIG;
  return 1;
}
// a comparison written out takes 100 to 150 bytes: where speed does not matter, these
static NOINL bool under(float a, float b) { return a < b; }
static NOINL bool wider(float a, float b) { // |a| > |b|, by their bits
  union { float f; unsigned long u; } p, q;
  p.f = a; q.f = b;
  return (p.u & 0x7fffffffUL) > (q.u & 0x7fffffffUL);
}
// g at x: its program p, else giac (a function the programs cannot do: slow)
static NOINL float exec(const prog & p, int s, int e, float x, float yv) { // (its operations s to e - 1)
  // (pointers, no index: an index is a multiplication, a helper call on the eZ80)
  float st[SMAX], * sp = st - 1;
  const unsigned char * op = p.op + s, * fn = p.fn + s;
  const float * cc = p.c + s;
  bool big = false;
  for (int j = e - s; j > 0; --j, ++op, ++fn, ++cc) {
    if (big) {
      const int k = bigop(*op, *fn, sp);
      if (k < 0) return NAN;
      if (k) { if (*op == O_MUL) --sp; continue; }
    }
    switch (*op) {
    case O_X: *++sp = x; break;
    case O_Y: *++sp = yv; break;
    case O_T: *++sp = IW_->T[*fn][IW_->i]; if (!fin(*sp)) return NAN; break;
    case O_C: *++sp = *cc; break;
    case O_ADD: sp[-1] += *sp; --sp; break;
    case O_MUL: sp[-1] *= *sp; --sp; break;
    case O_NEG: *sp = -*sp; break;
    case O_WAVE: {
      const wav & w = IW_->R[*fn];
      const int i = IW_->i, k = w.n;
      if (i >= w.i0 && i <= w.i1) break;
      *++sp = wave(w.k, (w.p + i * w.d) & 0xFFFFFF);
      if (!fin(*sp)) return NAN;
      j -= k; op += k; fn += k; cc += k;
    } break;
    case O_IF: { const float u = *sp--; if (u > 0 || (u == 0 && *cc != 0)) break; } // (else as O_GOTO, right below)
    case O_GOTO: { const int k = *fn; j -= k; op += k; fn += k; cc += k; } break;
    case O_INV: *sp = 1 / *sp; if (!fin(*sp)) return NAN; break;
    case O_IPOW: { // (x^2: one multiplication)
      int e = *fn - 64;
      float b = e < 0 ? 1 / *sp : *sp, r = 1;
      bool one = true;
      for (e = e < 0 ? -e : e;;) {
        if (e & 1) { r = one ? b : r * b; one = false; }
        if (!(e >>= 1)) break;
        b *= b;
      }
      *sp = r;
    } break;
    case O_POW: if (sp[-1] < 0 && floorf(*sp) != *sp) return NAN; // (powf gives 0 there)
      sp[-1] = powf(sp[-1], *sp); --sp; if (!fin(*sp)) return NAN; break;
    case O_ROOT: { const float u = *sp; *sp = u < 0 ? -powf(-u, *cc) : powf(u, *cc); } break;
    case O_F1: *sp = fun1(*fn, *sp); if (!fin(*sp)) { if (*fn != F_EXP) return NAN; *sp = BIG; big = true; } break; // (the OS's float routines do not carry a NaN on: 1/2*sqrt(-1) was a number)
    }
  }
  return sp == st && !(big && LARGE(((unsigned char *)st)[3])) ? *st : NAN;
}
static NOINL float run_prog(const prog & p, const gen & g, float x, float yv = 0) {
  if (!p.ok) return fl(subst(Yv_ ? subst(g, *Yv_, gen((double)yv), false, contextptr) : g, *X_, gen((double)x), false, contextptr));
  return exec(p, 0, p.n, x, yv);
}
static NOINL float val(int i, float x) { return fin(VX[i]) ? NAN : run_prog(P_[i], F_[i], x); } // f_i at x (a vertical line: none)

// ---------------------------------------------------------------- the view
enum { GT = FOCUS_SB, GB = UI_H - FOCUS_MB, GH = GB - GT, BAR_H = UI_H - GB };
static float vx0, vx1, vy0, vy1;          // the window
static float w0;                          // its width when the graph opened: zoomed in from it, dots
// (the frame: frame below)
static int mode;                          // 0 pan, 1 trace
static int tf;                            // trace: the curve
static float tx;                          // trace: x
static bool coords, grid = true;          // dots' coordinates shown; the grid
static bool klabels;                      // the key points' coordinates on the graph
static bool tang, nrm, osc;               // the tangent line, the normal line, the osculating circle at the trace point
static char feat;                         // the one of them turned on last (1, 2, 3): its equation in the readout
static bool showeq = true;                // (FlowCE: the equation first, X,T,θ,n: m and R)
static float area_a, area_b;              // the area under the curve shaded (a < b), else a = b
static float fan_a, fan_b;                // a polar curve's area shaded: θ from a to b (a < b)
static char note[64];                     // the readout's own line (a key point, the area, the tangent)
static bool note_any;                     // ... shown at any trace point, not only the one it was made for
static float note_t; static int note_f;   // ... its x or t, its curve
static int area_f;                        // the curve the area is under

static NOINL float col_x(float c) { return vx0 + (vx1 - vx0) * c / (UI_W - 1); }
static NOINL float row_of(float y) { return GT + (vy1 - y) * (GH - 1) / (vy1 - vy0); }
static NOINL int clampi(float v) { return v < -1000 ? -1000 : v > 2000 ? 2000 : v >= 0 ? (int)(v + 0.5f) : -(int)(0.5f - v); } // (rounded; no floorf)
static NOINL int px_of(float x) { return clampi((x - vx0) * (UI_W - 1) / (vx1 - vx0)); }
static NOINL int py_of(float y) { return clampi(row_of(y)); }

// the step of the grid: 1, 2 or 5 x 10^k, at least minpx pixels apart (no log10f, powf: slow)
static NOINL float step_of(float range, int pixels, int minpx) {
  const float raw = range * minpx / pixels;
  float m = 1;
  for (int k = 0; m * 10 <= raw && k < 40; ++k) m *= 10;
  for (int k = 0; m > raw && k < 40; ++k) m /= 10;
  const float r = raw / m;
  return (r <= 1 ? 1 : r <= 2 ? 2 : r <= 5 ? 5 : 10) * m;
}
// the x grid's and the table's: with degrees 15, 30, 45, 90...
static NOINL float xstep_of(float range, int pixels, int minpx) {
  const float raw = range * minpx / pixels;
  static const short st[] = {15, 30, 45, 90, 180, 360};
  if (wide() && raw > 10) for (int k = 0; k < 6; ++k) if (raw < 1.15f * st[k]) return st[k];
  return step_of(range, pixels, minpx);
}
// v with dec decimals (at most 5); from a million: 1.23e7
static void fmtd(char * b, float v, int dec);
static NOINL void trim(char * b) { // 2.500: 2.5, 3.000: 3 (not 1.5e10)
  char * d = strchr(b, '.');
  if (!d || strchr(d, 'e')) return;
  char * e = b + strlen(b) - 1;
  while (e > d && *e == '0') *e-- = 0;
  if (e == d) *e = 0;
}
static NOINL void expo(char * b, int e) { // e-5, e7
  b += strlen(b); *b++ = 'e';
  if (e < 0) { *b++ = '-'; e = -e; }
  char t[4]; int n = 0;
  do { t[n++] = '0' + e % 10; e /= 10; } while (e && n < 3);
  while (n) *b++ = t[--n];
  *b = 0;
}
static void fmtd(char * b, float v, int dec) {
  float a = fabsf(v), sc = 1;
  if (a >= 1e6f) {
    int e = 0;
    while (a >= 10 && e < 40) { a /= 10; ++e; }
    fmtd(b, v < 0 ? -a : a, 2); trim(b); expo(b, e);
    return;
  }
  for (int k = 0; k < dec; ++k) sc *= 10;
  while (dec > 0 && a * sc >= 2e9f) { --dec; sc /= 10; } // (a long)
  long n = (long)(a * sc + 0.5f), ip = n;
  if (v < 0 && n) *b++ = '-';
  for (int k = 0; k < dec; ++k) ip /= 10;
  char t[12]; int m = 0;
  do { t[m++] = '0' + ip % 10; ip /= 10; } while (ip && m < 11);
  while (m) *b++ = t[--m];
  if (dec) {
    long fr = n;
    char d[8];
    for (int k = dec - 1; k >= 0; --k) { d[k] = '0' + fr % 10; fr /= 10; }
    *b++ = '.';
    for (int k = 0; k < dec; ++k) *b++ = d[k];
  }
  *b = 0;
}
// v written with the decimals the step needs (step 0.05: 2), at most 5 (no log10f: slow)
static NOINL void fmt(char * b, float v, float step) {
  int dec = 0;
  for (float t = step; t < 0.999f && dec < 5; t *= 10) ++dec;
  fmtd(b, fabsf(v) < step * 1e-3f ? 0 : v, dec);
}
// v with 6 significant digits, no trailing zeros (the table, the tangent): 7940, 0.333333, 1.2e-5
static NOINL void fmtg(char * b, float v, int sig = 6) {
  float a = fabsf(v);
  if (a != 0 && a < 1e-4f) {
    int e = 0;
    while (a < 1 && e < 40) { a *= 10; ++e; }
    fmtd(b, v < 0 ? -a : a, 3); trim(b); expo(b, -e);
    return;
  }
  int d = sig;
  for (float t = 1; t <= a && d > 0; t *= 10) --d;
  fmtd(b, v, d > 5 ? 5 : d); trim(b);
}

// The frame: what is drawn, worked out once (floats, slow on the eZ80: the OS's routines), then
// drawn band by band in integers
enum { NONE = -0x7fff00, TOPC = (GT - 64 * GH) * 16, BOTC = (GB + 64 * GH) * 16, NG = 16, ND = 40, NKP = 40,
       NL = 6 }; // NL: the numbers' size on the graph (ui_math's levels: 12 px), digits as in the answers
struct gl { float v; int p; unsigned char w; char t[14]; }; // a grid line: its value, where, its number
struct dt { int x, y; unsigned char f, w; char t[30]; };  // a dot on a curve: where, its coordinates
struct frame {
  int y[NMAX * UI_W];            // the curves' rows at each column, 1/16 px (NONE: none)
  unsigned char j[NMAX * UI_W];  // joined to the column sampled before
  gl gx[NG], gy[NG];
  dt d[ND];
  int kx[NKP], ky[NKP];          // the key points
  short lx[NKP], ly[NKP];        // their coordinates' places (lx < 0: not shown, over another)
  char ln[64];                   // the readout's line
  int ngx, ngy, nd;
  float gkx[3], gky[3];          // the view and step the grid lines are for
  short ec[16]; unsigned char ei[16]; int ex[16], ey[16]; int ne; // where a curve's domain ends between two columns (sqrt(25-x^2) at 5): to there from column ec
};
static frame * FR;
// y's row in 1/16 px, within 64 screens above and below (TOPC, BOTC); NONE: not a number
static int row16(float v) {
  if (!fin(v)) return NONE;
  const float h = vy1 - vy0;
  if (v > vy1 + 64 * h) return TOPC;
  if (v < vy0 - 64 * h) return BOTC;
  return (int)(GT * 16 + (vy1 - v) * (16 * (GH - 1)) / h);
}
// curve i continuous from column c0 (row a) to c1 (row z): a steep step is halved, on the side of the
// larger part, until that is less than half the step (not joined across tan(x)'s asymptote: halfway it
// is not between them; nor at a jump, floor(x): it stays as high)
static NOINL bool joined(int i, int c0, int c1, int a, int z) {
  const int d = abs(a - z) / 2;
  if (d <= (P_[i].jump ? 24 : GH * 16 / 6) || (a < GT * 16 && z < GT * 16) || (a > GB * 16 && z > GB * 16)) return true; // (both off one side: not drawn)
  float l = col_x(c0), r = col_x(c1);
  for (int t = 0; t < 10; ++t) {
    const float x = (l + r) * 0.5f;
    const int m = row16(val(i, x));
    if (m == NONE || m < (a < z ? a : z) - 32 || m > (a < z ? z : a) + 32) return false;
    if (abs(a - m) > abs(z - m)) { z = m; r = x; } else { a = m; l = x; }
    if (abs(a - z) < d - (d >> 3)) return true; // (not at just half: sign(x) is 0 at 0)
  }
  return false;
}
// the curves' rows (every 4 columns while a key is held); each float operation is a call to the
// OS (1000 cycles): the fewest, the row as A - v k
struct view { float x, y, w, h; };
// v the view now; true: it was that size, moved by nx, ny whole pixels since
static NOINL bool moved(view & v, int & nx, int & ny) {
  const float w = vx1 - vx0, h = vy1 - vy0;
  bool re = fabsf(w - v.w) <= w * 1e-5f && fabsf(h - v.h) <= h * 1e-5f;
  nx = ny = 0;
  if (re) {
    const float fx = (vx0 - v.x) * (UI_W - 1) / w, fy = (vy0 - v.y) * (GH - 1) / h;
    nx = clampi(fx); ny = clampi(fy);
    re = fabsf(fx - nx) < 0.02f && fabsf(fy - ny) < 0.02f && nx > -UI_W / 2 && nx < UI_W / 2 && ny > -GH && ny < GH;
  }
  v.x = vx0; v.y = vy0; v.w = w; v.h = h;
  return re;
}
static view lv_;               // the view the rows are for
static int lev;                // ... sampled every lev columns (0: none, the functions changed)
static int accy;               // rows moved up or down since all were evaluated (TOPC, BOTC: kept)
static int shx, shy;           // the last sample's shift (pixels; -1000: not a shift)
static bool still_;            // the last sample: the view had not moved, every row kept
static int lnk = -1;           // the key points the frame's pixels are for (-2: new ones)
static float spw_, sk_, sa_, stop_, sbot_; // a column's width, the row's k and A, the highest and lowest y kept
static float * SV_;            // while a graph opens: the curves at every 4th column, evaluated already to choose the window (0: none)
static NOINL int rowat(int i, int c) { // curve i's row at column c, evaluated
  const float v = SV_ && !(c & 3) ? SV_[i * (UI_W / 4) + c / 4] : val(i, c == UI_W - 1 ? vx1 : vx0 + c * spw_);
  return !fin(v) ? NONE : v > stop_ ? TOPC : v < sbot_ ? BOTC : (int)(sa_ - v * sk_);
}
// The row at c from those s, 3s and 5s columns away on both sides, in integers: a cubic through the
// four nearest, 1/2 of 1/16 px off at most when their fourth differences are small (the error is
// 3/128 of one); NONE where all six are; EVAL: not smooth enough here (a corner, a pole, a jump, an
// end), to be evaluated.
// shortcut: a spike narrower than 4 columns between smooth samples is not seen, zoom in for it.
enum { EVAL = NONE + 1 };
static NOINL int between(const int * y, int c, int s) {
  if (c < 5 * s || c + 5 * s >= UI_W) return EVAL;
  int p[6], none = 0;
  y += c - 5 * s;
  for (int k = 0; k < 6; ++k, y += 2 * s) none += (p[k] = *y) == NONE;
  if (none) return none == 6 ? NONE : EVAL;
  const int m = p[2] + p[3], t = 3 * (p[2] - p[3]) + p[4] - p[1];
  const int q = t - (p[3] - 3 * (p[2] - p[1]) - p[0]), u = p[5] - 3 * (p[4] - p[3]) - p[2] - t;
  if (q > 16 || q < -16 || u > 16 || u < -16) return EVAL;
  return (9 * m - p[1] - p[4] + 8) >> 4;
}
// a polynomial: nothing narrow in it that columns further apart would miss
static NOINL bool smooth(const prog & p) {
  for (int k = 0; k < p.n; ++k) {
    const unsigned char o = p.op[k];
    if (o != O_X && o != O_C && o != O_ADD && o != O_MUL && o != O_NEG && (o != O_IPOW || p.fn[k] < 64)) return false;
  }
  return p.ok;
}
static NOINL void sample(int every) {
  const float w = vx1 - vx0, h = vy1 - vy0, pw = w / (UI_W - 1), k = 16 * (GH - 1) / h;
  spw_ = pw; sk_ = k; sa_ = GT * 16 + vy1 * k; stop_ = vy1 + 64 * h; sbot_ = vy0 - 64 * h;
  // The view moved by whole pixels (pan): the rows reused, shifted; only the columns that came
  // into view evaluated (left, right), or none (up, down: those beyond a screen only)
  int nx, ny;
  // (a frame every 4 columns keeps the other rows it had, and marks the columns it did not sample
  // (j bit 2): the next full frame evaluates those only. A tap of an arrow evaluated the whole
  // curve again: 0.7 s)
  bool re = moved(lv_, nx, ny) && lev;
  accy = re ? accy + ny : 0;
  if (accy > 32 * GH || accy < -32 * GH) re = false, accy = 0; // (a point beyond 64 screens could be nearer now)
  still_ = re && !nx && !ny && lev == 1;
  if (still_) { shx = shy = 0; return; } // (trace: only the dot moves)
  const bool last = !re || (nx && lev != 1); // the last column: sampled always, not where its old one went
  quick_ = h > 0.05f; // (zoomed in further: 2e-5 shows)
  lev = every;
  const int n0 = re && nx < 0 ? -nx : 0, n1 = re && nx > 0 ? UI_W - nx : UI_W; // reused: n0 to n1
  shx = re ? nx : -1000; shy = ny;
  for (int i = 0; i < NF; ++i) {
    int * y = FR->y + i * UI_W;
    unsigned char * j = FR->j + i * UI_W;
    if (re && nx > 0) { memmove(y, y + nx, (UI_W - nx) * sizeof(int)); memmove(j, j + nx, UI_W - nx); }
    if (re && nx < 0) { memmove(y - nx, y, (UI_W + nx) * sizeof(int)); memmove(j - nx, j, UI_W + nx); }
    for (int c = 0; c < UI_W; ++c) // the rows it had (j bit 2: none)
      if (re && c >= n0 && c < n1 && !(j[c] & 2) && !(c == UI_W - 1 && last)) {
        j[c] = 0;
        if (ny && y[c] != NONE && y[c] != TOPC && y[c] != BOTC) y[c] += 16 * ny;
      }
      else { y[c] = NONE; j[c] = 2; }
    const int far = smooth(P_[i]) ? 16 : 4;
    for (int c = 0;; c = c + far < UI_W ? c + far : UI_W - 1) {
      if (j[c]) { y[c] = rowat(i, c); j[c] = 0; }
      if (c == UI_W - 1) break;
    }
    // the others: between those where the curve is smooth, else evaluated
    for (int s = far / 2; s >= every; s >>= 1)
      for (int c = s; c < UI_W; c += 2 * s) {
        if (!j[c]) continue;
        const int r = between(y, c, s);
        y[c] = r == EVAL ? rowat(i, c) : r; j[c] = 0;
      }
    int pc = -1;
    for (int c = 0;; c = c + every < UI_W ? c + every : UI_W - 1) {
      if (y[c] == NONE) pc = -1;
      else { if (pc >= 0) j[c] = joined(i, pc, c, y[pc], y[c]); pc = c; }
      if (c == UI_W - 1) break;
    }
  }
  quick_ = false;
  FR->ne = 0; // the domain's ends between two columns (full frames): found by halving, the curve drawn to them
  if (every == 1)
    for (int i = 0; i < NF; ++i) {
      const int * y = FR->y + i * UI_W;
      for (int c = 0; c + 1 < UI_W && FR->ne < 16; ++c) {
        const bool a = y[c] != NONE;
        if (a == (y[c + 1] != NONE)) continue;
        float xd = vx0 + (a ? c : c + 1) * pw, xu = vx0 + (a ? c + 1 : c) * pw;
        for (int t = 0; t < 12; ++t) { const float m = (xd + xu) / 2; if (fin(val(i, m))) xd = m; else xu = m; }
        const int r = row16(val(i, xd));
        if (r == NONE) continue;
        FR->ec[FR->ne] = (short)(a ? c : c + 1); FR->ei[FR->ne] = (unsigned char)i;
        FR->ex[FR->ne] = (int)((xd - vx0) / pw * 16) + 8; FR->ey[FR->ne++] = r;
      }
    }
}

// ---------------------------------------------------------------- parametric and polar curves
// x = x(t), y = y(t) (plotparam: the programs P_[2c], P_[2c+1]) and r = r(θ) (plotpolar: P_[c],
// x = r cos θ, y = r sin θ), t from PT0 to PT1 (X_ is t): sampled in t for the view, more points
// where the curve bends or leaves its domain; drawn from them by the view's mapping each frame,
// sampled again when the view is twice as wide or narrow
static int KIND_;               // 0: y = f(x), 1: parametric, 2: polar, 3: a slope field (its solutions: the curves)
static int NC_;                 // the parametric or polar curves
static float PT0[NGRP], PT1[NGRP];
enum { PSMAX = 400, SOLMAX = 240 };
static float * PS_;             // the curves' points (x, y; NAN: a break), PSS_ / 2 each
static int PSS_;
static int PSN[NGRP];
static float psw;               // the view's width they were sampled for (0: none)
static int * PM_;               // their places this frame (1/16 px)
static float sol_y(int c, float x);
static NOINL bool pt_at(int c, float t, float & x, float & y) { // curve c at t (false: none; a solution: at x = t)
  if (KIND_ == 3) { x = t; y = sol_y(c, t); }
  else if (KIND_ == 1) { x = run_prog(P_[2 * c], F_[2 * c], t); y = fin(x) ? run_prog(P_[2 * c + 1], F_[2 * c + 1], t) : NAN; }
  else { const float r = run_prog(P_[c], F_[c], t); x = r * fun1(F_COS, t * ang_); y = r * fun1(F_SIN, t * ang_); }
  if (fin(x) && fin(y)) return true;
  x = y = NAN;
  return false;
}
static float * ps_; static int psn_, pscap_; static float pkx, pky; // (the sampling: its points, the last one this step may add, pixels a unit)
static NOINL void ps_put(float x, float y) { if (psn_ < PSMAX) { ps_[2 * psn_] = x; ps_[2 * psn_ + 1] = y; ++psn_; } }
static NOINL float pgap(float ax, float ay, float bx, float by) { return fabsf(bx - ax) * pkx + fabsf(by - ay) * pky; }
// the points after (ta: a) up to (tb: b), halved while two are more than 5 px apart (4 times at
// most, within this step's share of the points; still apart, and the middle far off the chord:
// a jump, tan's asymptote, not joined)
static bool pin_;  // zoomed in: the points go to the part in view
static bool pcut_; // a step off the view was left whole: sampled again when the view moves there
// both ends of a step off the same side of the view, by half a view and the step's length g
static NOINL bool aside(float ax, float ay, float bx, float by, float g) {
  const int n = clampi(g), m = UI_W / 2 + (n > 800 ? 800 : n), x0 = px_of(ax), x1 = px_of(bx), y0 = py_of(ay), y1 = py_of(by); // (within -1000 to 2000)
  if (!((x0 < -m && x1 < -m) || (x0 > UI_W + m && x1 > UI_W + m) || (y0 < GT - m && y1 < GT - m) || (y0 > GB + m && y1 > GB + m))) return false;
  return pcut_ = true;
}
static void ps_seg(int c, float ta, float ax, float ay, float tb, float bx, float by, int d);
// from a to b, one of them beyond the domain's end (fa: b): the end by halving, the points to there
static NOINL void ps_end(int c, float ta, float ax, float ay, float tb, float bx, float by, bool fa) {
  float l = ta, r = tb, x, y, ex = fa ? ax : bx, ey = fa ? ay : by;
  for (int k = 0; k < 12; ++k) {
    const float t = (l + r) * 0.5f;
    const bool f = pt_at(c, t, x, y);
    if (f) { ex = x; ey = y; }
    if (f == fa) l = t; else r = t;
  }
  if (fa) { ps_seg(c, ta, ax, ay, l, ex, ey, 1); ps_put(NAN, NAN); }
  else { ps_put(ex, ey); ps_seg(c, r, ex, ey, tb, bx, by, 1); }
}
static void ps_seg(int c, float ta, float ax, float ay, float tb, float bx, float by, int d) {
  const bool fa = fin(ax), fb = fin(bx);
  if (fa != fb) { ps_end(c, ta, ax, ay, tb, bx, by, fa); return; }
  const float g = fa ? pgap(ax, ay, bx, by) : 0;
  if (g > 5 && !(pin_ && aside(ax, ay, bx, by, g))) {
    const float tm = (ta + tb) * 0.5f;
    float mx, my;
    pt_at(c, tm, mx, my);
    if (d < 4 && psn_ < pscap_) {
      ps_seg(c, ta, ax, ay, tm, mx, my, d + 1);
      ps_seg(c, tm, mx, my, tb, bx, by, d + 1);
      return;
    }
    // (or the two beyond opposite sides of the view, the middle not halfway: tan(t)'s x from +1e6 to -1e6 at -pi/2)
    const bool across = (ax < vx0 && bx > vx1) || (ax > vx1 && bx < vx0) || (ay < vy0 && by > vy1) || (ay > vy1 && by < vy0);
    if (g > 40 && (!(fin(mx) && pgap(ax, ay, mx, my) + pgap(mx, my, bx, by) < 1.5f * g) || (across && wider(4 * pgap(mx, my, (ax + bx) / 2, (ay + by) / 2), g)))) ps_put(NAN, NAN);
  }
  ps_put(bx, by);
}
static void solve_ode(int c);
static float sxl, sxh, syl, syh; // the x (and y) the points were worked out over
// the view is twice as wide or narrow as the points were worked out for, or beyond their part
static NOINL bool resample(float w) {
  return under(w, psw / 2) || under(2 * psw, w) || ((KIND_ == 3 || pcut_) && (under(vx0, sxl) || under(sxh, vx1))) || (pcut_ && (under(vy0, syl) || under(syh, vy1)));
}
static float * PB_; // while a graph opens: the points at the 96 steps' ends, worked out already for the window (0: none)
static NOINL void base_at(int c, int k, float t, float & x, float & y) {
  if (PB_) { const float * p = PB_ + 2 * (97 * c + k); x = p[0]; y = p[1]; } else pt_at(c, t, x, y);
}
static NOINL void psample() {
  pkx = (UI_W - 1) / (vx1 - vx0); pky = (GH - 1) / (vy1 - vy0);
  psw = vx1 - vx0;
  sxl = vx0 - psw / 2; sxh = vx1 + psw / 2; // (the view and half a view each side)
  const float h = 0.5f * UI_W / pky;
  syl = vy0 - h; syh = vy1 + h;
  pcut_ = false; pin_ = under(psw, 0.7f * w0);
  if (KIND_ == 3) {
    for (int c = 0; c < NC_; ++c) solve_ode(c);
    return;
  }
  for (int c = 0; c < NC_; ++c) {
    ps_ = PS_ + PSS_ * c;
    const float dt = (PT1[c] - PT0[c]) / 96;
    int need = 96; // (the steps in view; zoomed in, counted first)
    for (int q = !pin_; q < 2; ++q) {
      if (!q) need = 0;
      psn_ = 0;
      float t = PT0[c], ax, ay;
      base_at(c, 0, t, ax, ay);
      ps_put(ax, ay);
      for (int k = 1; k <= 96; ++k) {
        const float tb = k == 96 ? PT1[c] : t + dt;
        float bx, by;
        base_at(c, k, tb, bx, by);
        const bool in = !pin_ || !fin(ax) || !fin(bx) || !aside(ax, ay, bx, by, pgap(ax, ay, bx, by));
        if (!q) need += in;
        else {
          const int left = PSMAX - 7 - psn_ - (97 - k); // (beyond a point for each step left and 5 this one may go over)
          pscap_ = left > 0 ? psn_ + 1 + left / (need > 0 ? need : 1) : 0; // (shared by the steps left: the curve reaches its end)
          need -= in;
          ps_seg(c, t, ax, ay, tb, bx, by, 0);
        }
        t = tb; ax = bx; ay = by;
      }
    }
    PSN[c] = psn_;
  }
  free(PB_); PB_ = 0;
}
// ---------------------------------------------------------------- slope fields
// y' = f(x, y) (plotfield, plotode: P_[0], x X_, y Yv_): short segments of slope f over the view,
// the solutions through points (SX0, SY0) by Runge-Kutta, from the point both ways (the curves)
static float SX0[NGRP], SY0[NGRP];
static float fy0_, fy1_;        // the y range given
enum { NFS = 320 };
static int * FS_;               // the segments this frame (1/16 px: x0, y0, x1, y1; its place in the grid: j, i, a byte each)
static int nfs_;
static NOINL float fxy(float x, float y) { return run_prog(P_[0], F_[0], x, y); }
// a Runge-Kutta step (NAN: a slope that is not a number; the OS's float routines do not carry one)
static NOINL float rk4(float x, float y, float h) {
  const float k1 = fxy(x, y);
  if (!fin(k1)) return NAN;
  const float k2 = fxy(x + h / 2, y + h / 2 * k1);
  if (!fin(k2)) return NAN;
  const float k3 = fxy(x + h / 2, y + h / 2 * k2);
  if (!fin(k3)) return NAN;
  const float k4 = fxy(x + h, y + h * k3);
  return fin(k4) ? y + h / 6 * (k1 + 2 * k2 + 2 * k3 + k4) : NAN;
}
// a step of a solution from (x, y) by h (shorter where it is steep: 6 px up or down at most and
// within 1/4 px of two half steps, h/32 at least); false where it ends: a slope not a number, beyond 64 views, vertical on the screen
// (400 px up a pixel across), a steep slope that turns over (sl: the last step's, in pixels):
// x^2+y^2=2 from y' = -x/y ends at x = sqrt(2), it does not go on
static NOINL bool sol_step(float & x, float & y, float h, float ym, float lim, float & sl) {
  const float m = fxy(x, y) * pky / pkx, hv = vy1 - vy0;
  if (!fin(m) || fabsf(m) > 400 || (fabsf(sl) > 1.5f && fabsf(m) > 1.5f && (m < 0) != (sl < 0))) return false;
  sl = m;
  for (int k = 0;; ++k, h /= 2) {
    const float u = rk4(x, y, h);
    if (!fin(u) || fabsf(u - ym) > lim) return false;
    // (off the screen by a view: no shorter steps, the points last to the ends of the x range)
    const bool off = (y > vy1 + hv && u > vy1 + hv) || (y < vy0 - hv && u < vy0 - hv);
    float err = 0; // (steep: the step against two half steps; they differ near a vertical tangent,
    if (fabsf(m) > 1 && !off) { // where a whole step jumped over its end: y' = -x/y went on past x = sqrt(2))
      const float u2 = rk4(x + h / 2, rk4(x, y, h / 2), h / 2);
      err = fin(u2) ? fabsf(u - u2) * pky : 1e9f;
    }
    if ((fabsf(u - y) * pky <= 6 && err <= 0.25f) || k == 5 || off) {
      if (err > 2) return false;
      const float m2 = fxy(x + h, u) * pky / pkx; // (the end turning over too: not kept)
      if (!fin(m2) || (fabsf(m) > 1.5f && fabsf(m2) > 1.5f && (m2 < 0) != (m < 0))) return false;
      x += h; y = u;
      return true;
    }
  }
}
// solution c from sxl to sxh (SOLMAX points at most, in x order) through (SX0, SY0): back from the
// point (then reversed), then on
static void solve_ode(int c) {
  float * p = PS_ + PSS_ * c;
  const float h = (sxh - sxl) / (SOLMAX - 4), lim = 64 * (vy1 - vy0), ym = (vy0 + vy1) / 2;
  float x = SX0[c], y = SY0[c];
  int nb = x > sxl ? (int)((x - sxl) / h) + 16 : 0, n = 0;
  if (nb > SOLMAX - 2) nb = SOLMAX - 2;
  float sl = 0;
  for (; n < nb && x > sxl && sol_step(x, y, -h, ym, lim, sl); ++n) { p[2 * n] = x; p[2 * n + 1] = y; }
  for (int i = 0, j = n - 1; i < j; ++i, --j)
    for (int k = 0; k < 2; ++k) { const float t = p[2 * i + k]; p[2 * i + k] = p[2 * j + k]; p[2 * j + k] = t; }
  x = SX0[c]; y = SY0[c];
  p[2 * n] = x; p[2 * n + 1] = y; ++n;
  for (sl = 0; n < SOLMAX && x < sxh && sol_step(x, y, h, ym, lim, sl); ++n) { p[2 * n] = x; p[2 * n + 1] = y; }
  PSN[c] = n; PT0[c] = p[0]; PT1[c] = p[2 * n - 2];
}
// solution c at x (a Runge-Kutta step from its point before x: the table's 6 digits), NAN outside
static float sol_y(int c, float x) {
  const float * p = PS_ + PSS_ * c;
  int lo = 0, hi = PSN[c] - 1;
  if (hi < 1 || !(x >= p[0] && x <= p[2 * hi])) return NAN;
  while (hi - lo > 1) { const int m = (lo + hi) / 2; if (p[2 * m] <= x) lo = m; else hi = m; }
  return x == p[2 * lo] ? p[2 * lo + 1] : rk4(p[2 * lo], p[2 * lo + 1], x - p[2 * lo]);
}
// the field's segments this frame: every 20 px (at multiples of that step: still while panning),
// 14 px long
static int fi_, fj_, fin_, fjn_; // the grid's points they are for: the first, how many
static NOINL void fieldseg(bool re, int nx, int ny) { // (re: the view only moved, by nx, ny: those still in it kept)
  const float w = vx1 - vx0, h = vy1 - vy0, kx = (UI_W - 1) / w, ky = (GH - 1) / h, sx = 20 / kx, sy = 20 / ky;
  const int i0 = (int)ceilf(vx0 / sx), j0 = (int)ceilf(vy0 / sy), ni = (int)floorf(vx1 / sx) - i0 + 1, nj = (int)floorf(vy1 / sy) - j0 + 1;
  int n = 0;
  for (int k = 0; k < nfs_ && re; ++k) {
    const int * p = FS_ + 5 * k;
    if ((unsigned char)(p[4] - i0) >= ni || (unsigned char)((p[4] >> 8) - j0) >= nj) continue;
    int * q = FS_ + 5 * n++;
    q[0] = p[0] - 16 * nx; q[1] = p[1] + 16 * ny; q[2] = p[2] - 16 * nx; q[3] = p[3] + 16 * ny; q[4] = p[4];
  }
  nfs_ = n;
  for (int j = j0; j < j0 + nj; ++j)
    for (int i = i0; i < i0 + ni && nfs_ < NFS; ++i) {
      if (re && i >= fi_ && i < fi_ + fin_ && j >= fj_ && j < fj_ + fjn_) continue;
      const float x = i * sx, y = j * sy, m = fxy(x, y);
      if (!fin(m)) continue;
      float dx = kx, dy = -m * ky; // (pixels, y down)
      if (fabsf(dy) > 1e4f * kx) { dx = 0; dy = 7 * 16; }
      else { const float s = 7 * 16 / sqrtf(dx * dx + dy * dy); dx *= s; dy *= s; }
      const int cx = (int)((x - vx0) * kx * 16) + 8, cy = (int)(GT * 16 + (vy1 - y) * ky * 16);
      int * q = FS_ + 5 * nfs_++;
      q[0] = cx - (int)dx; q[1] = cy - (int)dy; q[2] = cx + (int)dx; q[3] = cy + (int)dy; q[4] = (j & 255) << 8 | (i & 255);
    }
  fi_ = i0; fj_ = j0; fin_ = ni; fjn_ = nj;
}
// the points' places this frame, 1/16 px (within 64 screens), NONE: a break
static view pv_; // the view they are for
// v (1/16 px) as an integer from lo to hi (comparing floats was half of placing a point)
static NOINL int whole(float v, int lo, int hi) {
  fbits u;
  u.f = v;
  if (expo2(u) >= 147) return v < 0 ? lo : hi; // (2^20 and more)
  const int r = (int)v;
  return r < lo ? lo : r > hi ? hi : r;
}
static NOINL void pmap(bool fresh) { // (fresh: the points are new. Moved by whole pixels: theirs shifted)
  int nx, ny;
  const bool re = moved(pv_, nx, ny);
  if (KIND_ == 3 && (!re || nx || ny || !nfs_)) fieldseg(re && nfs_, nx, ny);
  if (re && !fresh) {
    if (!nx && !ny) return;
    for (int c = 0; c < NC_; ++c) {
      int * m = PM_ + PSS_ * c;
      for (int k = PSN[c]; k > 0; --k, m += 2) if (m[0] != NONE) { m[0] -= 16 * nx; m[1] += 16 * ny; }
    }
    return;
  }
  const float w = vx1 - vx0, h = vy1 - vy0, kx = 16 * (UI_W - 1) / w, ky = 16 * (GH - 1) / h;
  for (int c = 0; c < NC_; ++c) {
    const float * p = PS_ + PSS_ * c;
    int * m = PM_ + PSS_ * c;
    for (int k = PSN[c]; k > 0; --k, p += 2, m += 2) {
      if (!fin(p[0])) { m[0] = NONE; continue; }
      m[0] = whole((p[0] - vx0) * kx, -64 * 16 * (UI_W - 1), 65 * 16 * (UI_W - 1)) + 8; // (64 screens each way)
      m[1] = whole((vy1 - p[1]) * ky, -64 * 16 * (GH - 1), 65 * 16 * (GH - 1)) + GT * 16;
    }
  }
}
// one coordinate's range over the points v (n): all of it, or its middle 80% when the rest is
// more than 10 times wider (tan(t) near its asymptotes: x to 1e6, the curve a flat line)
static NOINL void prange(float * v, int n, float & lo, float & hi) {
  for (int g = 121; g; g /= 3) // (Shell's sort)
    for (int i = g; i < n; ++i)
      for (int j = i; j >= g && v[j] < v[j - g]; j -= g) { const float t = v[j]; v[j] = v[j - g]; v[j - g] = t; }
  lo = v[0]; hi = v[n - 1];
  const float a = v[n / 10], b = v[n - 1 - n / 10];
  if (hi - lo > 10 * (b - a) + 1e-6f) { lo = a - (b - a) / 4; hi = b + (b - a) / 4; }
}
// the extent of the curves (their 97 points in t), with equal units and a margin: the window
static NOINL void pfit() {
  float * xs = (float *)malloc(2 * 97 * NGRP * sizeof(float)), * ys = xs + 97 * NGRP, x0 = -10, x1 = 10, y0 = -10, y1 = 10;
  int n = 0;
  free(PB_);
  float * b = PB_ = (float *)malloc(2 * 97 * NC_ * sizeof(float));
  quick_ = true;
  for (int c = 0; c < NC_ && xs; ++c)
    for (int k = 0; k <= 96; ++k) {
      float x, y;
      const bool ok = pt_at(c, PT0[c] + (PT1[c] - PT0[c]) * k / 96, x, y);
      if (b) { *b++ = x; *b++ = y; }
      if (ok && fabsf(x) < 1e6f && fabsf(y) < 1e6f) { xs[n] = x; ys[n++] = y; }
    }
  if (n) { prange(xs, n, x0, x1); prange(ys, n, y0, y1); }
  quick_ = false;
  free(xs);
  const float w = 1.25f * (x1 - x0 > (y1 - y0) * UI_W / GH ? x1 - x0 : (y1 - y0) * UI_W / GH) + 1e-3f, h = w * (GH - 1) / (UI_W - 1);
  vx0 = (x0 + x1) / 2 - w / 2; vx1 = vx0 + w; vy0 = (y0 + y1) / 2 - h / 2; vy1 = vy0 + h;
  if (!xs || h <= 0.05f) { free(PB_); PB_ = 0; } // (the quick values are not good enough)
  psw = 0;
}
// the trace point (false: y not a number there; a function's x is tx all the same)
static NOINL bool tpt(float & x, float & y) {
  if (KIND_) return pt_at(tf, tx, x, y);
  if (tf == NF && DATN_) { x = DAT_[tpi]; y = DAT_[DATN_ + tpi]; return true; } // (DeltaCE: a data point)
  x = tx; y = val(tf, tx);
  return fin(y);
}

// ---------------------------------------------------------------- the key points
struct kpt { float x, y, t; unsigned char kinds, f, lw; char * label; char lt[24]; }; // kinds: 1 << kind; label: math (giac syntax); lt: in decimals, lw wide; t: a parametric curve's
static kpt * K_;
static int NK = -1; // -1: not computed yet
static const char * const KIND[] = {"Zero", "y-intercept", "Local max", "Local min", "Inflection", "Crossing", "Horizontal tangent", "Vertical tangent"};
// a point's name: its main kind (x^2's (0, 0): local min, sin's zeros: zero, not inflection); a
// parametric curve's zero: an x-intercept
static NOINL const char * kname(int m) {
  static const unsigned char order[8] = {2, 3, 6, 7, 0, 4, 5, 1};
  for (int k = 0; k < 8; ++k) if (m >> order[k] & 1) return KIND_ && !order[k] ? "x-intercept" : KIND[order[k]];
  return "";
}
static inline unsigned char ccol(int c) { return KIND_ ? COLS[c & 3] : col(c); } // curve c's color (f: a function; else a curve)
// a key point of curve f (a function; a parametric curve at t)
static NOINL void kpt_add(int kind, int f, const gen & x, const gen & y, float t = NAN) {
  if (NK >= 40) return;
  const float xf = fl(x);
  if (!fin(xf)) return;
  float yf = fl(y);
  if (!fin(yf) && !KIND_) yf = val(f, xf);
  for (int j = 0; j < NK; ++j) // one point: its kinds (x^2's zero, minimum, y-intercept; a period's both ends; the circle's halves at (5, 0))
    if ((KIND_ ? K_[j].f == f : GRP[K_[j].f] == GRP[f]) && fabsf(K_[j].x - xf) <= 1e-3f * (1 + fabsf(xf)) && !(fabsf(K_[j].y - yf) > 1e-3f * (1 + fabsf(yf)))) { K_[j].kinds |= 1 << kind; return; }
  kpt & k = K_[NK];
  k.x = xf;
  k.y = yf;
  k.t = t;
  k.kinds = (unsigned char)(1 << kind); k.f = (unsigned char)f;
  { // its coordinates in decimals, for the graph: (1.73, 0)
    char u[16];
    strcpy(k.lt, "("); fmtg(u, k.x, 3); strcat(k.lt, u); strcat(k.lt, ", ");
    if (fin(k.y)) fmtg(u, k.y, 3); else strcpy(u, "?");
    strcat(k.lt, u); strcat(k.lt, ")");
    k.lw = (unsigned char)ui_math_text(k.lt, NL, 0, 0, 0);
  }
  std::string s = "(";
  s += x.print(contextptr); s += ","; s += y.print(contextptr); s += ")";
  k.label = (char *)malloc(s.size() + 1);
  if (k.label) { strcpy(k.label, s.c_str()); ++NK; }
}
static void kpt_clear() {
  for (int i = 0; i < (NK > 0 ? NK : 0); ++i) free(K_[i].label);
  NK = -1;
}
// x and y of a parametric or polar curve (giac)
static NOINL void pxy(int c, gen & gx, gen & gy) {
  if (KIND_ == 1) { gx = F_[2 * c]; gy = F_[2 * c + 1]; return; }
  gx = F_[c] * symbolic(at_cos, *X_); gy = F_[c] * symbolic(at_sin, *X_);
}
// a parametric or polar curve's key points: where y = 0, x = 0, dy/dt = 0 (a horizontal tangent),
// dx/dt = 0 (vertical), t from PT0 to PT1, exact when giac finds them
static NOINL void pkpt_curve(int c) {
  const gen & t = *X_;
  gen gx, gy;
  pxy(c, gx, gy);
  static const unsigned char kd[4] = {0, 1, 6, 7};
  for (int q = 0; q < 4 && !giac::ctrl_c && !giac::interrupted; ++q) {
    const gen & u = q & 1 ? gx : gy;
    vecteur r;
    analyze_zeros(q < 2 ? u : eval(derive(u, t, contextptr), 1, contextptr), t, PT0[c], PT1[c], false, r, contextptr);
    for (unsigned j = 0; j < r.size(); ++j) {
      const float v = fl(r[j]);
      if (!(v >= PT0[c] - 1e-4f && v <= PT1[c] + 1e-4f)) continue;
      kpt_add(kd[q], c, normal(eval(subst(gx, t, r[j], false, contextptr), 1, contextptr), contextptr),
              normal(eval(subst(gy, t, r[j], false, contextptr), 1, contextptr), contextptr), v);
    }
  }
}
// The key points of the curves y = f(x): the analysis' (analyze.cc), a periodic one's repeated from
// the period at mid outwards, over the view's width w each side
static bool kper_; static float kmid_; // a curve is periodic; the x its points are around
static NOINL void kpt_curves(float mid, float w) {
  std::vector<an_pt> pts;
  gen per;
  for (int i = 0; i < NF && !giac::ctrl_c && !giac::interrupted; ++i) {
    if (fin(VX[i])) continue; // (a vertical line)
    if (i && GRP[i] == GRP[i - 1] && is_zero(ratnormal(F_[i] + F_[i - 1], contextptr))) // (y^2 = x^3 - x: the lower half mirrors the upper one)
      for (unsigned j = 0; j < pts.size(); ++j) {
        pts[j].y = -pts[j].y;
        if ((pts[j].kind & 6) == 2) pts[j].kind ^= 1; // (a maximum: a minimum)
      }
    else { pts.clear(); analyze_points(F_[i], pts, per, contextptr); }
    int n = 1, k0 = 0;
    if (!is_zero(per)) { const float p = fl(per); k0 = (int)floorf(mid / p); n = (int)(w / p); n = n < 0 || n > 38 ? 80 : 2 * n + 4; kper_ = true; }
    const int most = NGR > 1 ? 30 * (i + 1) / NF : 40; // (places left for the other curves and the crossings)
    for (int k = 0; k < n && (n == 1 || NK < most); ++k) { // (all kinds of a period together)
      const gen d = gen(k0 + (k & 1 ? k / 2 + 1 : -(k / 2))) * per;
      for (unsigned j = 0; j < pts.size(); ++j)
        if (pts[j].kind != 1) kpt_add(pts[j].kind, i, n == 1 ? pts[j].x : ratnormal(pts[j].x + d, contextptr), pts[j].y);
        else if (!k) kpt_add(1, i, pts[j].x, pts[j].y);
    }
  }
}
static void paint(bool fast);
// The key points of every curve and where two curves cross; a few seconds on the calculator: when
// first needed, for a periodic curve again (again, or the view moved by more than its width)
static NOINL void kpt_find(bool again) {
  const float mid = mode ? tx : (vx0 + vx1) / 2, w = vx1 - vx0;
  if (NK >= 0 && !(kper_ && (again || wider(mid - kmid_, w)))) return;
  kpt_clear();
  lnk = -2;
  if (!K_) K_ = (kpt *)malloc(40 * sizeof(kpt));
  if (!K_) return;
  NK = 0; kper_ = false; kmid_ = mid;
  focus_status_msg("Finding the key points");
  focus_busy(UI_H / 2);
  giac::control_c_hook = focus_busy_tick;
  dconsole_mode = 0;
  for (int c = 0; c < NC_ && (KIND_ == 1 || KIND_ == 2); ++c) pkpt_curve(c);
  if (!KIND_) kpt_curves(mid, w);
  for (int g = 0; g < NGR; ++g) // two typed curves crossing: both equations, x and y solved for (y-f(x) for a function)
    for (int h = g + 1; h < NGR && !giac::ctrl_c; ++h) {
      gen sv = makevecteur(*X_, Yv_ ? *Yv_ : gen(identificateur("y")));
      gen s2 = _solve(makesequence(makevecteur(symbolic(at_equal, makesequence(EQ_[g], 0)), symbolic(at_equal, makesequence(EQ_[h], 0))), sv), contextptr);
      if (s2.type != _VECT) continue;
      for (unsigned k = 0; k < s2._VECTptr->size(); ++k) {
        const gen p = s2[k];
        if (p.type != _VECT || p._VECTptr->size() != 2) continue;
        const gen x = normal(p[0], contextptr), y = normal(p[1], contextptr);
        const float xf = fl(x), yf = fl(y);
        int f = -1; // the curve it is on (the circle's upper half, a line; a vertical one when no other is)
        for (int i = 0; i < NF; ++i)
          if ((GRP[i] == g || GRP[i] == h) && (f < 0 || fin(VX[f])) && (fin(VX[i]) || !(fabsf(val(i, xf) - yf) > 1e-3f * (1 + fabsf(yf))))) f = i;
        if (f >= 0) kpt_add(5, f, x, y);
      }
    }
  for (int i = 1; i < NK; ++i) // left to right (parametric: by curve, t)
    for (int j = i; j > 0 && (KIND_ ? K_[j].f < K_[j - 1].f || (K_[j].f == K_[j - 1].f && K_[j].t < K_[j - 1].t) : K_[j].x < K_[j - 1].x); --j) { const kpt t = K_[j]; K_[j] = K_[j - 1]; K_[j - 1] = t; }
  giac::control_c_hook = 0;
  dconsole_mode = 1;
  focus_busy(0);
  giac::ctrl_c = giac::interrupted = false;
  focus_status_msg(0);
  paint(false); // (the busy dots gone)
}

// ---------------------------------------------------------------- drawing
static NOINL void hline(int y, int c) { if (y >= GT && y < GB) ui_fill(0, y, UI_W, 1, ui_col(0, c)); }
static NOINL void vline(int x, int c) { if (x >= 0 && x < UI_W) ui_fill(x, GT, 1, GH, ui_col(0, c)); }
// the dots (radius 2 to 5) as ui_rrect draws them, their pixels worked out once (tools: the same
// formula): 0 untouched, 1-3 the color's shade; the corners' arithmetic took 15% of a frame with 40
// key points
static const unsigned char DOT2[25] = {2,3,3,3,2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,3,3,3,2};
static const unsigned char DOT3[49] = {0,2,3,3,3,2,0,2,3,3,3,3,3,2,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,3,3,3,3,3,2,0,2,3,3,3,2,0};
static const unsigned char DOT4[81] = {0,1,3,3,3,3,3,1,0,1,3,3,3,3,3,3,3,1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,3,3,3,3,3,3,3,1,0,1,3,3,3,3,3,1,0};
static const unsigned char DOT5[121] = {0,0,1,2,3,3,3,2,1,0,0,0,1,3,3,3,3,3,3,3,1,0,1,3,3,3,3,3,3,3,3,3,1,2,3,3,3,3,3,3,3,3,3,2,
  3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,3,3,3,3,3,3,3,3,3,2,1,3,3,3,3,3,3,3,3,3,1,0,1,3,3,3,3,3,3,3,1,0,0,0,1,2,3,3,3,2,1,0,0};
// a dot of radius r in color c (ramp 0: the background, all of it: a halo)
static NOINL void dot(int X, int Y, int r, const unsigned char * ramp) {
  const unsigned char * m = r == 2 ? DOT2 : r == 3 ? DOT3 : r == 4 ? DOT4 : DOT5, bg = ui_col(0, UC_BG);
  const int n = 2 * r + 1;
  unsigned char * row = ui_fb + (Y - r) * UI_W;
  for (int j = 0, y = Y - r; j < n; ++j, ++y, row += UI_W) {
    if (y < ui_cy0 || y >= ui_cy1) { m += n; continue; }
    for (int i = 0, x = X - r; i < n; ++i, ++x, ++m)
      if (*m && x >= ui_cx0 && x < ui_cx1) row[x] = ramp ? ramp[*m] : bg;
  }
}
// a point: a dot, with a ring of the background around it (halo) to stand off its curve
static NOINL void disc(int X, int Y, int r, int c, bool halo) {
  if (X < -r - 1 || X >= UI_W + r + 1 || Y < ui_cy0 - r - 1 || Y >= ui_cy1 + r + 1) return;
  if (halo) dot(X, Y, r + 1, 0);
  dot(X, Y, r, ui_ramp(0, c, UC_BG));
}
// dx n / d, dx a segment's width: by floats when the product may pass 32 bits (a long one, zoomed in far)
static NOINL int part(int dx, int n, int d) { return dx > -8192 && dx < 8192 ? (int)((long)dx * n / d) : (int)((float)dx * n / d); }
// a segment (1/16 px) cut to the rows lo..hi (1/16 px): a curve going off the screen, its visible part
static NOINL void seg16(int x0, int y0, int x1, int y1, int lo, int hi, int th, const unsigned char * r) {
  if (y0 > y1) { int t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
  if (y1 < lo || y0 > hi) return;
  if (y0 < lo) { x0 += part(x1 - x0, lo - y0, y1 - y0); y0 = lo; }
  if (y1 > hi) { x1 = x0 + part(x1 - x0, hi - y0, y1 - y0); y1 = hi; }
  ui_seg16(x0, y0, x1, y1, th, r);
}
// a polar area's region: the pole, then the curve from θ = fan_a to fan_b (1/16 px); its points (0: none)
static int FAN_[2 * 66];
static NOINL int fan_of(int * fan) {
  if (KIND_ != 2 || !(fan_a < fan_b)) return 0;
  const float kx = 16 * (UI_W - 1) / (vx1 - vx0), ky = 16 * (GH - 1) / (vy1 - vy0);
  fan[0] = (int)(-vx0 * kx) + 8; fan[1] = (int)(GT * 16 + vy1 * ky);
  int n = 1;
  for (int k = 0; k <= 64; ++k) {
    float x, y;
    if (!pt_at(area_f, fan_a + (fan_b - fan_a) * k / 64, x, y) || fabsf(x - vx0) > 64 * (vx1 - vx0) || fabsf(y - vy0) > 64 * (vy1 - vy0)) continue;
    fan[2 * n] = (int)((x - vx0) * kx) + 8; fan[2 * n + 1] = (int)(GT * 16 + (vy1 - y) * ky); ++n;
  }
  return n < 3 ? 0 : n;
}
// the polygon xy (n points, 1/16 px) filled in the band's rows b..e (even-odd: a polar area's fan)
static NOINL void fillpoly(const int * xy, int n, int b, int e, unsigned char c) {
  if (n < 3) return;
  for (int y = b; y < e; ++y) {
    const int yc = y * 16 + 8;
    int xs[16], m = 0;
    for (int i = 0, j = n - 1; i < n && m < 16; j = i++) {
      const int y0 = xy[2 * j + 1], y1 = xy[2 * i + 1];
      if ((y0 <= yc) == (y1 <= yc)) continue;
      const int x = xy[2 * j] + part(xy[2 * i] - xy[2 * j], yc - y0, y1 - y0);
      int k = m++;
      for (; k > 0 && xs[k - 1] > x; --k) xs[k] = xs[k - 1];
      xs[k] = x;
    }
    for (int k = 0; k + 1 < m; k += 2) {
      int x0 = xs[k] >> 4, x1 = xs[k + 1] >> 4;
      if (x0 < 0) x0 = 0;
      if (x1 >= UI_W) x1 = UI_W - 1;
      if (x1 >= x0) ui_fill(x0, y, x1 - x0 + 1, 1, c);
    }
  }
}
// a curve's segment while a key is held: a run of pixels per column, 2 at least (no anti-aliasing:
// 15 thousand cycles a segment less); x in pixels, y in 1/16 px, the band's rows lo..hi
static NOINL void runs(int x0, int y0, int x1, int y1, int lo, int hi, unsigned char col) {
  const int n = x1 - x0, d = n > 1 ? (y1 - y0) / n : y1 - y0;
  for (int k = 0, y = y0; k < n; ++k, y += d) {
    int a = y >> 4, z = (k == n - 1 ? y1 : y + d) >> 4;
    if (a > z) { const int t = a; a = z; z = t; }
    if (z - a < 1) z = a + 1;
    if (a < lo) a = lo;
    if (z >= hi) z = hi - 1;
    for (unsigned char * p = ui_fb + a * UI_W + x0 + k; a <= z; ++a, p += UI_W) *p = col;
  }
}
// a number on the grid: on the background (not crossed by its line), if in the band b..e
static NOINL int text_at(const char * s, int w, int x, int base, int c, int b, int e) {
  if (base + 3 < b || base - 9 >= e) return w;
  ui_fill(x - 2, base - 9, w + 4, 12, ui_col(0, UC_BG));
  ui_math_text(s, NL, x, base, ui_ramp(0, c, UC_BG));
  return w;
}
// a key point's coordinates: on a tile by the point
static NOINL void chip_at(const char * s, int w, int x, int base, int b, int e) {
  if (base + 3 < b || base - 11 >= e) return;
  ui_fill(x - 4, base - 11, w + 8, 15, ui_col(0, UC_TILE));
  ui_math_text(s, NL, x, base, ui_ramp(0, UC_INK, UC_TILE));
}
static bool tang_on() { return (tang || nrm || (osc && KIND_ != 3)) && mode && (KIND_ || tf < NF); } // (DeltaCE: not on data points)
static char * tang_note();
// the readout's note: the tangent's, the normal's or the circle's (its equation, or m and R not
// fitting after x and y), else a key point's or an area's
static bool tang_shown() { return tang_on() && tang_note()[0]; }
static bool shown_note() { return tang_shown() || (note[0] && (note_any || (note_t == tx && note_f == tf))); }
static void note_here() { note_any = false; note_t = tx; note_f = tf; }
static float slope(int i, float x);
static float tslope();
static NOINL void line_text(char * t, const char * w, float m, float b);
static NOINL bool line16(float x, float y, float m, int * tl);
static NOINL bool corner_at(float y);
static NOINL bool tvel(float & dx, float & dy);
static NOINL float circle16(float x, float y, bool note);
enum { NCIR = 96 };
static int CIR_[2 * (NCIR + 1)], ncir; // the osculating circle's points (1/16 px; ncir: their number, 0: none)
static bool tline; // the tangent's note is m and R (too long for the line above): drawn as that line
// the readout: at the bottom left as wide as what it says: x and y of the trace point (pan:
// none, the axes' numbers say where the view is), the note under them (a key point's exact values,
// the tangent, the area)
static void readout(int b, int e) {
  const bool n = shown_note();
  if ((!mode && !n) || e <= GB - 72) return; // (the tile: 66 rows high at most)
  enum { X0 = 4, LV = 5 }; // (LV: 14 px)
  // the note's line: its words, then its math (a fraction: the tile taller)
  const bool ln = n && tline && tang_shown();
  const char * nt = n ? (tang_shown() ? tang_note() : note) : 0, * m = n && !ln ? strchr(nt, '\x01') : 0;
  const int tw = ln ? 12 + ui_math_text(nt, LV, 0, 0, 0) : n ? ui_text_width(&ui_tr10, nt, m ? (int)(m - nt) : -1) : 0;
  mi_layout L;
  int lv = 0, asc = 10, desc = 3, nw = tw;
  if (m) {
    lv = ui_math_fit(m + 1, strlen(m + 1), -1, LV, UI_W - 2 * X0 - 26 - tw, 40, 0, L);
    if (L.asc > asc) asc = L.asc;
    if (L.desc > desc) desc = L.desc;
    nw += 6 + L.width;
  }
  // the trace point's line: its curve's dot, then x and y (after \x02, in words: undefined)
  char * u = strchr(FR->ln, '\x02');
  if (u) *u = 0;
  const int lw = mode ? 12 + ui_math_text(FR->ln, LV, 0, 0, 0) + (u ? ui_text_width(&ui_tr10, "undefined", -1) : 0) : 0;
  const int w = (lw > nw ? lw : nw) + 20, h = 12 + (mode ? 14 : 0) + (mode && n ? 6 : 0) + (n ? asc + desc : 0), yy = GB - h;
  if (yy < e) {
    ui_fill(0, yy, X0 + w, GB - yy, ui_col(0, UC_BG)); // (the corner, two thin lines around it)
    ui_fill(0, yy, X0 + w, 1, ui_col(0, UC_LINE)); ui_fill(X0 + w, yy, 1, GB - yy, ui_col(0, UC_LINE));
    int y = yy + 6;
    if (mode) {
      ui_rrect(0, X0 + 10, y + 4, 6, 6, 3, ccol(tf), UC_BG);
      const int x = X0 + 22 + ui_math_text(FR->ln, LV, X0 + 22, y + 11, ui_ramp(0, UC_INK, UC_BG));
      if (u) ui_draw_text(&ui_tr10, "undefined", -1, x, y + 11, ui_ramp(0, UC_SUB, UC_BG), 0);
      y += 20;
    }
    if (ln) ui_math_text(nt, LV, X0 + 22, y + 11, ui_ramp(0, UC_INK, UC_BG)); // (under x and y)
    else if (n) {
      ui_draw_text(&ui_tr10, nt, m ? (int)(m - nt) : -1, X0 + 10, y + asc, ui_ramp(0, UC_SUB, UC_BG), 0);
      if (m) ui_math_draw(L, m + 1, lv, X0 + 16 + tw, y + asc, 0, UC_INK, UC_BG, UC_ACC);
    }
  }
  if (u) *u = '\x02';
}
// q's operations s to e - 1 (a part in x alone) worked out at the n columns, a table read in their place
static NOINL void tab(prog & q, int s, int e, int n) {
  imp & W = *IW_;
  if (e - s < 2 || W.nt == NT) return;
  for (int i = 0; i < n; ++i) W.T[W.nt][i] = exec(q, s, e, W.x[i], 0);
  q.op[s] = O_T; q.fn[s] = (unsigned char)W.nt++; ++s;
  memmove(q.op + s, q.op + e, q.n - e); memmove(q.fn + s, q.fn + e, q.n - e); memmove(q.c + s, q.c + e, (q.n - e) * sizeof(float));
  q.n -= e - s;
}
// p into q, the same operations in the same order: n > 0, the largest parts in x alone as tables at
// the n columns; n = 0, those without x worked out for this y (ok: 0, one is not a number)
static NOINL void fold(const prog & p, prog & q, float y, int n) {
  unsigned char at[SMAX], dep[SMAX]; // the values on the stack: where they start in q, what they depend on (1: x, 2: y)
  int d = 0;
  q.n = 0; q.ok = 1;
  for (int j = 0; j < p.n; ++j) {
    const int op = p.op[j];
    if (op == O_X || op == O_Y || op == O_C || op == O_T) { at[d] = q.n; dep[d++] = op == O_C ? 0 : op == O_Y ? 2 : 1; }
    else if (op == O_ADD || op == O_MUL || op == O_POW) {
      --d;
      if (n && (dep[d] | dep[d - 1]) == 3) {
        if (dep[d] == 1) tab(q, at[d], q.n, n);
        if (dep[d - 1] == 1) tab(q, at[d - 1], at[d], n);
      }
      dep[d - 1] |= dep[d];
    }
    q.op[q.n] = p.op[j]; q.fn[q.n] = p.fn[j]; q.c[q.n++] = p.c[j];
    if (n || (dep[d - 1] & 1) || op == O_C) continue;
    const int s = at[d - 1];
    const float v = exec(q, s, q.n, 0, y);
    if (!fin(v)) { q.ok = 0; return; }
    q.op[s] = O_C; q.c[s] = v; q.n = (unsigned char)(s + 1);
  }
}
// Row s's program q: a sin, cos or tan of what is linear in x (sin(x*y): y a number now) by its phase, a
// step at each of the n columns; its operations stay after the O_WAVE, for |u| < 1
static NOINL void stepped(prog & q, int s, int n) {
  imp & W = *IW_;
  unsigned char at[SMAX], lin[SMAX]; // the values on the stack: where they start; 2: a number, 1: linear in x, 0: neither
  int d = 0, r = 2 * s;
  for (int j = 0; j < q.n; ++j) {
    const int op = q.op[j];
    if (op == O_X || op == O_C || op == O_T) { at[d] = j; lin[d++] = op == O_C ? 2 : op == O_X; continue; }
    if (op == O_ADD || op == O_MUL || op == O_POW) {
      const int a = lin[--d], b = lin[d - 1];
      lin[d - 1] = op == O_POW || !a || !b || (op == O_MUL && a + b < 3) ? 0 : a < b ? a : b;
      continue;
    }
    if (op == O_NEG) continue;
    const int a = at[d - 1], was = lin[d - 1];
    lin[d - 1] = 0;
    if (op != O_F1 || q.fn[j] > F_TAN || was != 1 || r == 2 * s + 2 || q.n == PMAX) continue;
    const float u = exec(q, a, j, W.x[0], 0), v = exec(q, a, j, W.x[n - 1], 0), st = (v - u) / (n - 1);
    if (!fin(u) || !fin(v) || !wider(st, 1e-3f) || wider(u, 3000) || wider(v, 3000)) continue;
    wav & w = W.R[r];
    const int e = clampi((-1 - u) / st), f = clampi((1 - u) / st);
    w.i0 = (short)((e < f ? e : f) - 1); w.i1 = (short)((e < f ? f : e) + 1);
    w.p = turn(u); w.d = turn(st); w.n = j - a + 1; w.k = q.fn[j];
    memmove(q.op + a + 1, q.op + a, q.n - a); memmove(q.fn + a + 1, q.fn + a, q.n - a); memmove(q.c + a + 1, q.c + a, (q.n - a) * sizeof(float));
    q.op[a] = O_WAVE; q.fn[a] = (unsigned char)r++; ++q.n; ++j;
  }
}
// The 24 px blocks the curves do not enter: F of one sign at their corners, the least of them more
// than what it bends by between them (4 times over), by the second differences with the corners
// around; in integers, the block's values to one exponent. Not for the periodic functions (a wave
// as narrow as a block is not seen) and floor, ceil: no block skipped.
static inline int modp(int a, int m) { a %= m; return a < 0 ? a + m : a; }
static bool unknown_at(const float & v) { fbits p; p.f = v; return p.u == 0x7FA5A5A5UL; }
static NOINL void settle_cells() { // the 6 px cells for a view that moved (shx, shy; or is another one)
  imp & W = *IW_;
  const bool all = shx == -1000 || W.px > 1000000 || W.px < -1000000 || W.py > 1000000 || W.py < -1000000;
  if (all) W.px = W.py = 0; else { W.px += shx; W.py -= shy; }
  if (all) W.lk = false;
  if (!W.C) return;
  W.ox = modp(W.px, 24); W.oy = modp(W.py, 24);
  const int c = (W.px - W.ox) / 6, r = (W.py - W.oy) / 6;
  fbits no;
  no.u = 0x7FA5A5A5UL;
  for (int j = 0; j < CR; ++j) {
    float * v = W.C + modp(r + j, CR) * NC;
    const bool row = all || r + j < W.gr || r + j >= W.gr + CR;
    for (int i = 0; i < NC; ++i)
      if (row || c + i < W.gc || c + i >= W.gc + NC) v[modp(c + i, NC)] = no.f;
  }
  W.gc = c; W.gr = r;
}
static NOINL void lattice() {
  static const unsigned char AT[12] = {18, 19, 20, 21, 36, 37, 38, 39, 1, 55, 2, 56}; // the block's two rows, the ends of its two columns
  imp & W = *IW_;
  const float bx = 24 * (vx1 - vx0) / (UI_W - 1), by = 24 * (vy1 - vy0) / (GH - 1), x0 = vx0 - W.ox * bx / 24, y0 = vy1 + W.oy * by / 24;
  memset(W.skip, 0, sizeof(W.skip));
  for (int m = 0; m < NI; ++m) {
    const prog & p = IP_[m];
    bool ok = p.ok && !LV_[m].n;
    for (int j = 0; j < p.n; ++j) if (p.op[j] == O_F1 && (p.fn[j] <= F_TAN || p.fn[j] >= F_FLOOR)) ok = false;
    if (!ok) continue;
    const int di = W.lk ? (W.gc - W.lc) / 4 : 99, dj = (W.gr - W.lr) / 4; // (blocks the view moved by since)
    for (int a = 0; a < 13; ++a) { // (kept values moved to their new place: in the order that writes over none still needed)
      const int j = dj < 0 && di != 99 ? 12 - a : a;
      bool put = false;
      key_latch();
      for (int b = 0; b < 18; ++b) {
        const int i = di < 0 ? 17 - b : b;
        if (di != 99 && j + dj >= 0 && j + dj < 13 && i + di >= 0 && i + di < 18) { W.L[j][i] = W.L[j + dj][i + di]; W.E[j][i] = W.E[j + dj][i + di]; continue; }
        if (!put) { fold(p, W.q[0], y0 - (j - 1) * by, 0); put = true; }
        fbits u;
        u.f = W.q[0].ok ? exec(W.q[0], 0, W.q[0].n, x0 + (i - 1) * bx, 0) : NAN;
        const int v = u.s.m | 0x8000;
        W.L[j][i] = u.s.e & 128 ? -v : v;
        W.E[j][i] = fin(u.f) ? (unsigned char)expo2(u) : 255;
      }
    }
    W.lk = W.C != 0; W.lc = W.gc; W.lr = W.gr;
    for (int j = 0; j < 10; ++j)
      for (int i = 0; i < 15; ++i) {
        const int * l = W.L[j] + i;
        const unsigned char * x = W.E[j] + i;
        int v[12], em = 0, none = 0;
        for (int k = 0; k < 12; ++k) { const int t = x[AT[k]]; if (t > em) em = t; none += t == 255; }
        if (none && none < 12) continue;
        for (int k = 0; k < 12; ++k) { const int d = em - x[AT[k]], t = l[AT[k]]; v[k] = d > 15 ? 0 : (l[19] < 0 ? -t : t) >> d; }
        const int a = abs(v[0] - v[1] - v[2] + v[3]), b = abs(v[4] - v[5] - v[6] + v[7]), c = abs(v[8] - v[1] - v[5] + v[9]), d = abs(v[10] - v[2] - v[6] + v[11]);
        const int q = (a > b ? a : b) + (c > d ? c : d);
        if (none || (4 * v[1] > q && 4 * v[2] > q && 4 * v[5] > q && 4 * v[6] > q)) W.skip[m][j] |= 1u << i;
      }
  }
}
// v in 1/65536, modulo 256, and v's exponent in the highest byte: from its bits (three float subtractions and
// conversions a cell were half the time of sin(xy) = 1/2)
static NOINL unsigned long turns(float f) {
  volatile fbits p;
  p.f = f;
  const int e = expo2(p), d = e - 134; // (f = its 24 bits times 2^(e - 150))
  unsigned u = (unsigned)(p.s.m | 0x8000) << 8 | p.s.l;
  u = d > 23 || d < -23 ? 0 : d < 0 ? u >> -d : u << d;
  if (p.s.e & 0x80) u = 0 - u;
  return (unsigned long)(unsigned char)e << 24 | (u & 0xFFFFFF);
}
// F at corner i of row k (its program, its values)
static NOINL void corner(int m, int k, int i, float y) {
  imp & W = *IW_;
  prog & q = W.q[k];
  W.i = i;
  fbits v;
  float * const c = W.C && W.g == 6 ? W.C + modp(W.gr + W.rn[k], CR) * NC + modp(W.gc + i, NC) : 0;
  if (c && !unknown_at(*c)) v.f = *c;
  else {
    if (IP_[m].ok && !W.put[k]) { fold(W.t, q, W.y[k], 0); if (quick_ && q.ok) stepped(q, k, W.nx); W.put[k] = true; }
    v.f = !IP_[m].ok ? run_prog(IP_[m], IM_[m], W.x[i], y) : q.ok ? exec(q, 0, q.n, W.x[i], y) : NAN;
    if (c) *c = v.f;
  }
  W.V[k][i] = v.f;
  W.S[k][i] = !fin(v.f) ? 0 : v.u > 0x80000000UL ? -1 : 1;
  if (LV_[m].n) { v.u = turns(v.f); W.V[k][i] = v.f; } // (levels)
}
// where between two corners len apart F, there a and b of opposite signs, is 0: by their 16 highest bits, whole
// numbers (by floats, 3.8 s of the 10 s of sin(xy) = 1/2)
static NOINL int zero_at(float a, float b, unsigned len) {
  volatile fbits p, q;
  p.f = a; q.f = b;
  unsigned u = p.s.m | 0x8000, v = q.s.m | 0x8000;
  const int d = expo2(p) - expo2(q);
  if (d > 0) v = d > 15 ? 0 : v >> d; else u = d < -15 ? 0 : u >> -d;
  return (int)(u * len / (u + v)); // (len <= 224: 24 bits)
}
// F at the crossing found at x, y between corners where it is a and b: a zero's is nearer 0 than the
// corner's of its sign, further off at a pole
static NOINL bool pole_at(int m, float x, float y, float a, float b) {
  const float u = run_prog(IP_[m], IM_[m], x, y);
  return wider(u, under(u, 0) == under(a, 0) ? a : b); // (NaN: the widest)
}
// The lines u = o[i]/65536 + k (LV_[m]) across a cell of L 1/16 px at X, Y, u at its corners in v, clockwise from the
// top left (turns); in whole numbers, 1/65536, from the first corner's (by floats, 17 s for sin(xy) = 1/2).
// shortcut: more than 6 lines of a kind in a cell (1 px apart, or a pole of u) are not drawn
static NOINL void levels(int m, const float * v, int X, int Y, int L, int lo, int hi, const unsigned char * rp) {
  int w[5], mn, mx;
  unsigned char e0 = 255, e1 = 0;
  fbits p;
  p.f = v[0];
  const unsigned o = (unsigned)p.u;
  mn = mx = w[0] = w[4] = o & 0xFFFF;
  for (int j = 0; j < 4; ++j) {
    p.f = v[j];
    if (p.s.e < e0) e0 = p.s.e;
    if (p.s.e > e1) e1 = p.s.e;
    const int d = (int)((unsigned)p.u - o); // (modulo 256)
    if (d > 60 * 65536 || d < -60 * 65536) return;
    const int u = w[j] = w[0] + d;
    if (u < mn) mn = u;
    if (u > mx) mx = u;
  }
  if (e1 >= 134 && e1 - e0 > 1) return; // (128 and more, the corners far apart: their difference means nothing)
  if (mx - mn > 6 * 65536) return;
  for (int i = 0; i < LV_[m].n; ++i)
    for (int l = mn + ((LV_[m].o[i] - mn) & 0xFFFF); l <= mx; l += 65536) {
      int px[4], py[4], n = 0;
      for (int k = 0; k < 4; ++k) { // (the edges: top, right, bottom, left)
        int a = w[k] - l, c = w[k + 1] - l;
        if ((a < 0) == (c < 0)) continue;
        a = abs(a); c = abs(c);
        if (a + c > 0xFFFF) { a >>= 4; c >>= 4; }
        int t = (unsigned)a * L / (unsigned)(a + c); // (L <= 224: 24 bits)
        if (k & 2) t = L - t; // (from right to left, from the bottom up)
        px[n] = X + (k & 1 ? 0 : t) + (k == 1 ? L : 0);
        py[n++] = Y + (k & 1 ? t : 0) + (k == 2 ? L : 0);
      }
      for (int k = 0; k + 1 < n; k += 2) seg16(px[k], py[k], px[k + 1], py[k + 1], lo, hi, 26, rp);
    }
}
// The equations F(x, y) = 0 not solved for y, in the band b..e: F at the corners of G x G pixel
// cells, the curve across each cell between the edges where its sign changes (marching squares).
// true: stopped for a key
static NOINL bool implicit(int b, int e, int G) { // (G >= 6)
  imp & W = *IW_;
  const int ox = G == 6 ? W.ox : 0, oy = G == 6 ? W.oy : 0, nx = (UI_W - 3 + ox) / G + 2, lo = (b - 2) * 16, hi = (e + 2) * 16, L = G * 16;
  const float pw = (vx1 - vx0) / (UI_W - 1), ph = (vy1 - vy0) / (GH - 1), pw16 = pw * 0.0625f, ph16 = ph * 0.0625f;
  W.nx = nx;
  { float x = vx0 - ox * pw; for (int i = 0; i < nx; ++i, x += G * pw) W.x[i] = x; } // (the columns' x once)
  for (int m = 0; m < NI; ++m) {
    const unsigned char * rp = ui_ramp(0, COLS[IG_[m] & 3], UC_BG);
    int n = (b - GT + oy) / G, r = GT - oy + n * G; // (n: the row of cells, its corners' in W's row n & 1, those below in the other)
    if (NI > 1 || W.g != G) {
      W.rn[0] = W.rn[1] = -1; W.g = G;
      if (IP_[m].ok) { W.nt = 0; fold(IP_[m], W.t, 0, nx); }
    }
    float y = 0;
    for (bool first = true; r < e; first = false, r += G, ++n) {
      if (G < 14 && key_waiting()) return true; // (a key: the frame stops, the key is read next)
      const float ya = first ? vy1 - (r - GT) * ph : y;
      const unsigned skip = G == 6 ? W.skip[m][n >> 2] : 0;
      const int kr = n & 1;
      const float * A = W.V[kr], * B = W.V[!kr];
      const signed char * SA = W.S[kr], * SB = W.S[!kr];
      y = ya - G * ph;
      for (int j = !first; j < 2; ++j) { // (the rows of the band above that this one starts with: known)
        const int s = kr ^ j;
        if (W.rn[s] == n + j) continue;
        W.rn[s] = n + j;
        W.y[s] = j ? y : ya; W.put[s] = false;
        memset(W.S[s], 2, NC); memset(W.Z[s], 255, NC);
      }
      int zr = 255, ir = 0; // the last cell's right edge: its crossing, the cell after it
      for (int i = 0; i + 1 < nx; ++i) {
        if (skip && (skip >> (i >> 2) & 1)) { i |= 3; continue; }
        if (SA[i] == 2) corner(m, kr, i, ya);
        if (SA[i + 1] == 2) corner(m, kr, i + 1, ya);
        if (SB[i] == 2) corner(m, !kr, i, y);
        if (SB[i + 1] == 2) corner(m, !kr, i + 1, y);
        const signed char sg4[4] = {SA[i], SA[i + 1], SB[i + 1], SB[i]}; // the corners, clockwise from the top left
        if (!sg4[0] || !sg4[1] || !sg4[2] || !sg4[3]) continue;
        if (LV_[m].n) {
          const float v[4] = {A[i], A[i + 1], B[i + 1], B[i]};
          levels(m, v, (i * G - ox) * 16 + 8, r * 16, L, lo, hi, rp);
          continue;
        }
        if (sg4[0] == sg4[1] && sg4[1] == sg4[2] && sg4[2] == sg4[3]) continue;
        const float v[4] = {A[i], A[i + 1], B[i + 1], B[i]};
        const int n0 = n;
        int px[4], py[4], n = 0, bad = 0;
        const int X = (i * G - ox) * 16 + 8, Y = r * 16;
        for (int k = 0; k < 4; ++k) { // the edges (top, right, bottom, left) where the sign changes, the crossing by interpolation
          if (sg4[k] == sg4[(k + 1) & 3]) continue;
          static const unsigned char c0[4] = {0, 1, 3, 0}, c1[4] = {1, 2, 2, 3}; // (its corners: the left one, the upper one first)
          const float a = v[c0[k]], c = v[c1[k]];
          unsigned char * z = k & 1 ? 0 : W.Z[k ? !kr : kr] + i; // (each is an edge of two cells)
          int t = z ? *z : k == 3 && ir == i ? zr : 255;
          if (t == 255) { t = zero_at(a, c, L); if (z) *z = (unsigned char)t; }
          if (k == 1) { zr = t; ir = i + 1; }
          px[n] = X + (k & 1 ? 0 : t) + (k == 1 ? L : 0);
          py[n] = Y + (k & 1 ? t : 0) + (k == 2 ? L : 0);
          if (dash_ >> IG_[m] & 1 && (i + n0 + W.gc + W.gr) & 1) bad = 3;
          if (IP_[m].pole && !(n & 1) && (k & 1 ? pole_at(m, W.x[i + (k == 1)], ya - t * ph16, a, c) : pole_at(m, W.x[i] + t * pw16, k ? y : ya, a, c))) bad |= 1 << n;
          ++n;
        }
        for (int k = 0; k + 1 < n; k += 2) if (!(bad >> k & 1)) seg16(px[k], py[k], px[k + 1], py[k + 1], lo, hi, 26, rp);
      }
    }
  }
  return false;
}
static char tnote[72]; // (a circle's equation: 3 numbers of up to 11 characters)
static char * tang_note() { return tnote; }
// the grid's lines from lo to hi at step st (k st, k an integer), their numbers
// (the n0 lines g had, for the view and step in key: kept when those are the same; the numbers still in
// view when only moved: writing them out took 25 ms a frame)
static gl GL_[NG];
static NOINL int lines_of(gl * g, int n0, float * key, float lo, float hi, float st, bool x) {
  const float now[3] = {lo, hi, st};
  if (!memcmp(now, key, sizeof(now))) return n0;
  if (memcmp(key + 2, &st, sizeof(st))) n0 = 0;
  memcpy(key, now, sizeof(now));
  memcpy(GL_, g, sizeof(GL_));
  int n = 0;
  for (long k = (long)ceilf(lo / st), k1 = (long)floorf(hi / st); k <= k1 && n < NG; ++k, ++g, ++n) {
    const float v = k * st;
    const gl * o = GL_, * const e = GL_ + n0;
    while (o < e && memcmp(&o->v, &v, sizeof(v))) ++o;
    if (o < e) *g = *o;
    else {
      g->v = v;
      g->t[0] = 0;
      if (k) { fmt(g->t, v, st); trim(g->t); } // (0.5, 1, 1.5: not 1.0)
      g->w = (unsigned char)ui_math_text(g->t, NL, 0, 0, 0);
    }
    g->p = x ? px_of(v) : py_of(v);
  }
  return n;
}
// key point k's tile with its text at x, baseline y: on the plot, over no tile placed before it (2
// px apart) and no key point; strict: over no curve (y = f(x): the columns sampled while a key is
// held, the same tiles then)
static NOINL bool tile_ok(const frame & F, int k, int x, int y, bool strict) {
  const int x0 = x - 4, x1 = x + K_[k].lw + 4, y0 = y - 11, y1 = y + 3;
  if (x0 < 2 || x1 > UI_W - 2 || y0 < GT + 2 || y1 > GB - 2) return false;
  for (int j = 0; j < NK && j < NKP; ++j) {
    if (j < k && F.lx[j] >= 0 && x0 < F.lx[j] + K_[j].lw + 6 && F.lx[j] - 6 < x1 && y0 < F.ly[j] + 5 && F.ly[j] - 13 < y1) return false;
    if (F.ky[j] != NONE && F.kx[j] + 5 > x0 && F.kx[j] - 5 < x1 && F.ky[j] + 5 > y0 && F.ky[j] - 5 < y1) return false;
  }
  if (strict && !KIND_)
    for (int i = 0; i < NF; ++i)
      for (int c = x0 / 3 * 3; c < x1; c += 3) { // (each step of the curve over the tile's columns)
        const int a = F.y[i * UI_W + c], z = c + 3 < UI_W ? F.y[i * UI_W + c + 3] : NONE;
        if (a == NONE) continue;
        const int lo = z == NONE || z > a ? a : z, hi = z == NONE || z < a ? a : z;
        if (hi >= (y0 - 1) * 16 && lo <= (y1 + 1) * 16) return false;
      }
  return true;
}
// What a frame may leave as it is, by band (bit k: the k-th from the top), the view not moved: a band
// drawn whole at full quality, without the trace point before and now, above the readout
static unsigned char stale_ = 255; // bands not drawn so since something changed
static unsigned char dots_;        // bands that show the trace point
static bool noted_;                // the readout had a note
static bool cut_;                  // the last full frame stopped for a key: it is not finished
extern "C" { volatile unsigned graph_frames; } // frames drawn (for tools/emu: frames a second)
// a segment one column wide, a row high at least (16 <= |z - a| <= 4096), from column c to the next:
// ui_seg16's
// (the divisions by du below 128, most: from tables. Each is 0.1 ms, 85 ms of a frame of sin(x))
static const unsigned char SHW[112] = {78, 73, 69, 54, 52, 49, 47, 45, 34, 33, 32, 30, 29, 28, 27, 20, 19, 18, 18, 17, 17, 16, 16, 16, 15, 15, 9, 9, 9, 9, 9, 8, 8, 8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}; // 208 (floor(sqrt(du^2 + 256)) - du) / du, du from 16
static const unsigned short SREC[112] = {4096, 3855, 3640, 3449, 3276, 3120, 2978, 2849, 2730, 2621, 2520, 2427, 2340, 2259, 2184, 2114, 2048, 1985, 1927, 1872, 1820, 1771, 1724, 1680, 1638, 1598, 1560, 1524, 1489, 1456, 1424, 1394, 1365, 1337, 1310, 1285, 1260, 1236, 1213, 1191, 1170, 1149, 1129, 1110, 1092, 1074, 1057, 1040, 1024, 1008, 992, 978, 963, 949, 936, 923, 910, 897, 885, 873, 862, 851, 840, 829, 819, 809, 799, 789, 780, 771, 762, 753, 744, 736, 728, 720, 712, 704, 697, 689, 682, 675, 668, 661, 655, 648, 642, 636, 630, 624, 618, 612, 606, 601, 595, 590, 585, 579, 574, 569, 564, 560, 555, 550, 546, 541, 537, 532, 528, 524, 520, 516}; // 65536 / du
typedef union { int v; struct __attribute__((packed)) { unsigned char f; short p; } s; } by256; // (s.p: v >> 8, a helper call)
static NOINL void steep(int c, int a, int z, int b, int e, const unsigned char * r) {
  int v = (c * 16 + 8) * 16;
  bool neg = false;
  if (z < a) { const int t = a; a = z; z = t; v += 256; neg = true; }
  const int du = z - a;
  int i = (a + 1) >> 4, i1 = (z - 2) >> 4;
  const bool cut = i < b;
  if (cut) i = b;
  if (i1 >= e) i1 = e - 1;
  if (i > i1) return;
  int hw = 208, st, o = i * 16 + 8 - a; // (the first row's middle from the start)
  if (du < 128) {
    const int rec = SREC[du - 16];
    by256 q;
    hw += SHW[du - 16];
    q.v = rec * 16; st = q.s.p;
    if (cut) o = o * 256 / du;
    else { q.v = (o < 0 ? -o : o) * rec; o = o < 0 ? -q.s.p : q.s.p; }
  }
  else { st = 4096 / du; o = o * 256 / du; }
  if (neg) { st = -st; o = -o; }
  v += o;
  for (unsigned char * d = ui_fb + i * UI_W; i <= i1; ++i, d += UI_W, v += st) ui_stroke(d, 1, v, hw, 0, UI_W, r);
}
// from row p on, by st, the first one not above lim (up) or not below it; e: none
RAMFUNC static const int * past(const int * p, const int * e, int lim, bool up, int st) {
  if (up) while (p < e && *p < lim) p += st;
  else while (p < e && *p > lim) p += st;
  return p;
}
// curve i in the band b..e. A flat segment (one column, less than one row) covers its two columns, each
// around the curve's row there: a column's two segments drawn at once, the thicker (no square root,
// no division: ui_seg16 took 1 to 2 ms a segment)
static NOINL void curve(int i, int b, int e, bool fast) {
  static const unsigned char HW[16] = {0, 0, 0, 0, 0, 0, 13, 13, 13, 26, 26, 39, 52, 52, 65, 65}; // 13 floor(sqrt(256 + d^2)) - 208
  const int * yr = FR->y + i * UI_W;
  const unsigned char * jn = FR->j + i * UI_W, * r = ui_ramp(0, col(i), UC_BG);
  const int lo = (b - 2) * 16, hi = (e + 2) * 16, st = fast ? 4 : 1;
  int dp = dash_ >> GRP[i] & 1 ? 0 : -9999; // (dashed: the column in its 12)
  int pc = -1, a = 0, hp = 0; // (hp: the segment before, flat: its half height, 0: none)
  for (int c = 0;; c = c + st < UI_W ? c + st : UI_W - 1) {
    if (!(c & 31)) key_latch(); // (0.2 s a band: a second tap meanwhile was lost)
    const int z = yr[c];
    int hn = 0;
    if (z != NONE && pc >= 0 && jn[c] && dp <= 7 && (!fast || lev != 1 || c < 4 || (jn[c - 1] && jn[c - 2] && jn[c - 3])) // (fast over full rows: each step joined)
        && !((a < lo && z < lo) || (a > hi && z > hi))) {
      const int d = z > a ? z - a : a - z;
      if (fast) runs(pc, a, c, z, b, e, r[3]);
      else if (d < 16) hn = 208 + HW[d];
      else if (d <= 4096) steep(pc, a, z, b, e, r);
      else seg16(pc * 16 + 8, a, c * 16 + 8, z, lo, hi, 26, r);
    }
    if (hp || hn) ui_stroke(ui_fb + pc, 0, a * 16, hp > hn ? hp : hn, b, e, r);
    hp = hn;
    pc = z == NONE ? -1 : c; a = z;
    if ((dp += st) > 11) dp -= 12;
    if (!hp && (a < lo || a > hi)) { // on to where it comes into the band (walked column by column, this was a quarter of a frame)
      const int * q = past(yr + c, yr + UI_W, a < lo ? lo : hi, a < lo, st);
      const int n = (int)(q - yr) - st;
      if (n > c) { c = n; a = yr[c]; pc = a == NONE ? -1 : c; if (dp >= 0) dp = (c + st) % 12; }
    }
    if (c == UI_W - 1) break;
  }
  if (hp) ui_stroke(ui_fb + pc, 0, a * 16, hp, b, e, r);
}
// the region where every inequality holds, by strips of columns: its runs of rows, worked out once a view. An inequality changes
// where its border runs (FR->y, known already): F at the top and at the bottom then agree with the number of crossings;
// else (a border drawn as F(x, y) = 0, one only touched) F is looked at every 8 rows, its zero by interpolation
static NOINL void strip_of(short * R, int col) {
  const float ph = (vy1 - vy0) / (GH - 1), x = vx0 + col * (vx1 - vx0) / (UI_W - 1);
  short cr[32], ck[32];
  bool sg[NGRP];
  int nc = 0, in = 0, n = 0;
  R[0] = R[2] = R[4] = R[6] = 0; R[1] = R[3] = R[5] = R[7] = 0;
  for (int k = 0; k < NR_; ++k) {
    const prog & p = RG_[k];
    float a = exec(p, 0, p.n, x, vy1);
    const float z = exec(p, 0, p.n, x, vy0);
    if (!fin(a) || !fin(z)) return;
    sg[k] = under(0, a); in += sg[k];
    const int n0 = nc;
    bool odd = sg[k] != under(0, z), im = false;
    for (int m = 0; m < NI; ++m) im = im || IG_[m] == RI_[k];
    for (int i = 0; i < NF && !im; ++i) {
      const int y = GRP[i] == RI_[k] && !fin(VX[i]) ? FR->y[i * UI_W + col] : NONE;
      if (y != NONE && y > GT * 16 && y < GB * 16 && nc < 32) { cr[nc] = (short)(y >> 4); ck[nc++] = (short)k; odd = !odd; }
    }
    if (!im && !odd) continue;
    nc = n0;
    for (int r = GT + 8; r < GB + 8; r += 8) {
      const float v = exec(p, 0, p.n, x, vy1 - (r - GT) * ph);
      if (!fin(v)) return;
      if (under(0, a) != under(0, v) && nc < 32) { cr[nc] = (short)(r - 8 + (int)(8 * a / (a - v))); ck[nc++] = (short)k; }
      a = v;
    }
  }
  int r0 = GT;
  for (;;) { // the crossings from the top down
    int m = -1;
    for (int i = 0; i < nc; ++i) if (cr[i] >= 0 && (m < 0 || cr[i] < cr[m])) m = i;
    const int r = m < 0 ? GB : cr[m];
    if (in == NR_ && r > r0) { R[n] = (short)r0; R[n + 1] = (short)r; n += 2; }
    if (m < 0 || n == 8) return;
    r0 = r; cr[m] = -1;
    bool & q = sg[ck[m]];
    in += q ? -1 : 1; q = !q;
  }
}
static NOINL void region(int b, int e, bool fast) {
  float v[5] = {vx0, vx1, vy0, vy1, fast ? 16.0f : 4.0f};
  const bool same = !memcmp(v, RV_, 4 * sizeof(float)) && RV_[4] && (fast || !under(4, RV_[4])); // (traced: the fine strips it had, kept)
  if (same) v[4] = RV_[4];
  const int st = (int)v[4];
  memcpy(RV_, v, sizeof(v));
  short * R = RR_;
  for (int c = 0; c < UI_W; c += st, R += 8) {
    if (!same) { key_latch(); strip_of(R, fast ? c : c + 2); }
    for (int k = 0; k < 8; k += 2) {
      const int r0 = R[k] > b ? R[k] : b, r1 = R[k + 1] < e ? R[k + 1] : e;
      if (r1 > r0) ui_fill(c, r0, st, r1 - r0, ui_col(0, UC_ACCSOFT));
    }
  }
}
static NOINL void paint(bool fast) {
  frame & F = *FR;
  ++graph_frames;
  if (!KIND_) sample(fast ? 4 : 1);
  else { // (curves: sampled again for a view twice as wide or narrow, not while a key is held)
    bool fresh = false;
    if (!psw || (!fast && resample(vx1 - vx0))) { quick_ = vy1 - vy0 > 0.05f; psample(); quick_ = false; fresh = true; }
    pmap(fresh);
  }
  const float sx = xstep_of(vx1 - vx0, UI_W, 44), sy = step_of(vy1 - vy0, GH, 32);
  const int ax = px_of(0), ay = py_of(0);
  F.ngx = lines_of(F.gx, F.ngx, F.gkx, vx0, vx1, sx, true);
  F.ngy = lines_of(F.gy, F.ngy, F.gky, vy0, vy1, sy, false);
  if (NI) {
    if (!still_) { IW_->g = IW_->lat = 0; settle_cells(); }
    if (!fast && !IW_->lat) { quick_ = vy1 - vy0 > 0.05f; lattice(); quick_ = false; IW_->lat = true; }
  }
  F.nd = 0; // zoomed in: the curves' points at the grid's x, their coordinates
  if (!KIND_ && (coords || vx1 - vx0 <= w0 / 2))
    for (int i = 0; i < NF; ++i) {
      int le = -99; // (where the last coordinates end)
      for (int k = 0; k < F.ngx && F.nd < ND; ++k) {
        const float xg = F.gx[k].v, y = val(i, xg);
        if (!fin(y)) continue;
        dt & d = F.d[F.nd];
        d.x = F.gx[k].p; d.y = py_of(y); d.f = (unsigned char)i; d.t[0] = 0; d.w = 0;
        if (d.y < GT - 3 || d.y > GB + 3) continue;
        if (coords && d.x + 4 > le + 4) {
          char u[16];
          strcpy(d.t, "("); fmt(u, xg, sx); trim(u); strcat(d.t, u); strcat(d.t, ", ");
          fmtg(u, y, 4); strcat(d.t, u); strcat(d.t, ")");
          d.w = (unsigned char)ui_math_text(d.t, NL, 0, 0, 0);
          le = d.x + 4 + d.w;
        }
        ++F.nd;
      }
    }
  for (int k = 0; k < NK && k < NKP; ++k)
    if (shx != -1000 && lnk == NK) { F.kx[k] -= shx; if (F.ky[k] != NONE) F.ky[k] += shy; }
    else { F.kx[k] = px_of(K_[k].x); F.ky[k] = fin(K_[k].y) ? py_of(K_[k].y) : NONE; }
  lnk = NK;
  for (int k = 0; k < NK && k < NKP; ++k) { // the coordinates' tiles: by the point (a maximum's above
    // it, a minimum's below, the others at a corner first), the first place over no tile, point or
    // curve; else over a curve; else none
    F.lx[k] = -1;
    const int X = F.kx[k], Y = F.ky[k], m = K_[k].kinds, w = K_[k].lw, u = m & 8 ? -1 : 1; // (u: a minimum's upside down)
    if (!klabels || Y == NONE) continue;
    const short px[6] = {(short)(X - w / 2), (short)(X + 7), (short)(X - 7 - w), (short)(X + 7), (short)(X - 7 - w), (short)(X - w / 2)};
    const short py[6] = {(short)(u > 0 ? Y - 10 : Y + 18), (short)(u > 0 ? Y - 7 : Y + 15), (short)(u > 0 ? Y - 7 : Y + 15),
                         (short)(u > 0 ? Y + 15 : Y - 7), (short)(u > 0 ? Y + 15 : Y - 7), (short)(u > 0 ? Y + 18 : Y - 10)};
    static const unsigned char ord[2][6] = {{0, 1, 2, 3, 4, 5}, {1, 2, 3, 4, 0, 5}};
    for (int s = 1; s >= 0 && F.lx[k] < 0; --s)
      for (int c = 0; c < 6; ++c) {
        const int q = ord[!(m & 12)][c];
        if (tile_ok(F, k, px[q], py[q], s)) { F.lx[k] = px[q]; F.ly[k] = py[q]; break; }
      }
  }
  int tl[4], nl[4]; // the tangent, the normal, cut to the plot (1/16 px)
  float tpxf, tpyf;
  const bool tok = mode && tpt(tpxf, tpyf);
  bool here = tok && (KIND_ || tf < NF); // (not on data points)
  bool tg = tang && here, ng = nrm && here;
  char tsh[40]; // the short readout: m (the curve's slope) and R (the circle's radius), after x and y
  tsh[0] = 0;
  tnote[0] = 0;
  tline = false;
  ncir = 0;
  if (!KIND_ && (tg || ng || (osc && here)) && corner_at(tpyf)) { tg = ng = here = false; strcpy(tnote, "No tangent here"); }
  if (tg || ng || (osc && here)) { // (showeq: the equation of the one turned on last in the readout, for the trace point)
    const float x = tpxf, y = tpyf, m = tslope(), mn = !fin(m) ? 0 : fabsf(m) < 1e-6f ? NAN : -1 / m;
    const bool og = osc && KIND_ != 3;
    const int f = (feat == 1 && tg) || (feat == 2 && ng) || (feat == 3 && og) ? feat : tg ? 1 : ng ? 2 : 3;
    if (showeq && f < 3) {
      const float s = f == 1 ? m : mn;
      const char * w = f == 1 ? "Tangent" : "Normal";
      if (!fin(s)) { // (vertical: x = c)
        char u[16];
        strcpy(tnote, w); strcat(tnote, "\x01x="); fmtg(u, x); strcat(tnote, u);
      } else line_text(tnote, w, s, y - s * x);
    }
    if (tg) tg = line16(x, y, m, tl);
    if (ng) ng = line16(x, y, mn, nl);
    const float R = og ? circle16(x, y, showeq && f == 3) : NAN;
    if (!showeq) {
      char u[16];
      if (tang || nrm) { strcpy(tsh, "m = "); if (fin(m)) { fmtg(u, m, 4); strcat(tsh, u); } else strcat(tsh, "\xe2\x88\x9e"); }
      if (og && (fin(R) || R > 0)) { // (R infinite: straight here; none: no circle there)
        if (tsh[0]) strcat(tsh, "   ");
        strcat(tsh, "R = ");
        if (fin(R)) { fmtg(u, R, 4); strcat(tsh, u); } else strcat(tsh, "\xe2\x88\x9e");
      }
    }
  }
  const float ty = mode ? tpyf : 0;
  const int tpx = mode && (tok || !KIND_) ? px_of(KIND_ ? tpxf : tx) : -100, tpy = tok ? py_of(ty) : NONE;
  { // the readout's line (a curve: t first; polar: θ and r)
    char b1[24], b2[24];
    const float x = mode ? (KIND_ ? tpxf : tx) : (vx0 + vx1) / 2, y = mode ? ty : (vy0 + vy1) / 2;
    F.ln[0] = 0;
    if (KIND_ && KIND_ != 3 && mode) {
      fmtg(b1, tx, 4);
      strcpy(F.ln, KIND_ == 2 ? "\xce\xb8 = " : "t = "); strcat(F.ln, b1); strcat(F.ln, "   ");
      if (KIND_ == 2) { fmtg(b2, run_prog(P_[tf], F_[tf], tx), 4); strcat(F.ln, "r = "); strcat(F.ln, tok ? b2 : "\x02"); }
    }
    if (KIND_ != 2 || !mode) {
      if (KIND_ == 1 && mode) { fmtg(b1, x, 4); fmtg(b2, y, 4); } // (a curve's point: as t)
      else { fmt(b1, x, sx / 100); fmt(b2, y, sy / 100); trim(b1); trim(b2); }
      if (!KIND_ || !mode || tok) { strcat(F.ln, "x = "); strcat(F.ln, b1); strcat(F.ln, "   y = "); }
      strcat(F.ln, fin(y) && (!KIND_ || !mode || tok) ? b2 : "\x02"); // (\x02: undefined, in words)
    }
    if (tsh[0]) { // m and R: on the same line when the readout stays on the screen, else under it
      if (strlen(F.ln) + strlen(tsh) + 4 < sizeof(F.ln) && ui_math_text(F.ln, 5, 0, 0, 0) + ui_math_text(tsh, 5, 0, 0, 0) + 30 < UI_W - 44) {
        strcat(F.ln, "   "); strcat(F.ln, tsh);
      }
      else { strcpy(tnote, tsh); tline = true; }
    }
  }
  const int pa = area_a < area_b ? (px_of(area_a) < 0 ? 0 : px_of(area_a)) : 1, pb = area_a < area_b ? (px_of(area_b) >= UI_W ? UI_W - 1 : px_of(area_b)) : 0;
  const int nfan = fan_of(FAN_); // (static: a big array in paint's frame put its other locals beyond
  // the eZ80's 8-bit IX offsets, 9 KB more code)
  const int lb = ay + 13 < GB - 4 ? (ay < GT ? GT + 12 : ay + 13) : GB - 4; // the x numbers' baseline
  const int rows = ui_band_open(64), r0 = rows ? (GH % rows ? GH % rows : rows) : GH; // (the bands end at the bottom: the card in one)
  const bool noted = shown_note(), some = still_ && !KIND_ && mode && !noted && !noted_ && !tg && !ng && !(osc && here) && pa > pb && rows >= 32; // (8 bands at most)
  noted_ = noted;
  cut_ = false;
  if (!some) stale_ = 255;
  unsigned char bit = 1;
  for (int b = GT, e = GT + r0; b < GB; b = e, e += rows, bit <<= 1) {
    const bool dot = mode && (tpy == NONE || (tpy + 7 >= b && tpy - 7 < e));
    if (some && !dot && !((stale_ | dots_) & bit) && e <= GB - 72) continue;
    if (!fast && b > GT && key_waiting()) { cut_ = true; break; } // (a key: stopped, the key read next)
    if (fast) stale_ |= bit; else stale_ &= ~bit;
    if (dot) dots_ |= bit; else dots_ &= ~bit;
    const int lo = (b - 2) * 16, hi = (e + 2) * 16;
    if (rows) ui_band_begin(b, e);
    ui_clip(0, b, UI_W, e);
    ui_fill(0, b, UI_W, e - b, ui_col(0, UC_BG));
    if (NR_) region(b, e, fast);
    if (grid) { // the grid, the axes over it
      for (int k = 0; k < F.ngx; ++k) vline(F.gx[k].p, UC_LINE);
      for (int k = 0; k < F.ngy; ++k) hline(F.gy[k].p, UC_LINE);
    }
    for (int c = pa; c <= pb; ++c) { // the area under the curve: shaded from the x-axis
      const int * yr = F.y + area_f * UI_W + c;
      int r = *yr;
      for (int k = 1; r == NONE && k < 4 && c >= k; ++k) r = yr[-k]; // (fast: every 4 columns)
      if (r == NONE) continue;
      int r0 = r / 16, r1 = ay;
      if (r0 > r1) { const int t = r0; r0 = r1; r1 = t; }
      if (r0 < b) r0 = b;
      if (r1 > e) r1 = e;
      if (r1 > r0) ui_fill(c, r0, 1, r1 - r0, ui_col(0, UC_ACCSOFT));
    }
    fillpoly(FAN_, nfan, b, e, ui_col(0, UC_ACCSOFT)); // (none: 0 points; called always: the band loop not duplicated)
    vline(ax, UC_SUB); hline(ay, UC_SUB);
    for (int k = 0; k < F.ngx; ++k) { // the numbers: under the x-axis (or at the bottom), left of the y-axis
      const gl & g = F.gx[k];
      const int x = g.p - g.w / 2;
      if (g.t[0] && x > 2 && x + g.w < UI_W - 2) text_at(g.t, g.w, x, lb, UC_SUB, b, e);
    }
    for (int k = 0; k < F.ngy; ++k) {
      const gl & g = F.gy[k];
      // left of the y-axis (right of it near the left edge); the axis off the screen: at that edge
      const int x = ax < 0 ? 4 : ax >= UI_W ? UI_W - 4 - g.w : ax - 6 - g.w >= 3 ? ax - 6 - g.w : ax + 6;
      if (g.t[0] && g.p + 4 > GT + 10 && g.p + 4 < GB - 3) text_at(g.t, g.w, x, g.p + 4, UC_SUB, b, e);
    }
    if (KIND_ == 3) { // a slope field's segments
      const unsigned char * r = ui_ramp(0, UC_SUB, UC_BG);
      const int * q = FS_;
      for (int k = nfs_; k > 0; --k, q += 5)
        if ((q[1] >= lo || q[3] >= lo) && (q[1] <= hi || q[3] <= hi)) seg16(q[0], q[1], q[2], q[3], lo, hi, 16, r);
    }
    for (int c = 0; c < NC_ && KIND_; ++c) { // parametric, polar: from point to point (a field's solutions)
      const int * m = PM_ + PSS_ * c;
      const unsigned char * r = ui_ramp(0, ccol(c), UC_BG);
      for (int k = 1, n; k < PSN[c]; k += n, m += 2 * n) {
        n = fast && k + 1 < PSN[c] && m[2] != NONE && m[4] != NONE ? 2 : 1; // (a key held: every other point)
        const int y0 = m[1], y1 = m[2 * n + 1];
        if ((y0 >= lo || y1 >= lo) && (y0 <= hi || y1 <= hi) && m[0] != NONE && m[2 * n] != NONE) seg16(m[0], m[1], m[2 * n], m[2 * n + 1], lo, hi, 26, r);
      }
    }
    for (int i = 0; i < NF && !KIND_; ++i) { // the curves
      curve(i, b, e, fast);
      if (fin(VX[i])) { // (x = 3; dashed: x < 3)
        const int X = px_of(VX[i]) * 16 + 8, ds = dash_ >> GRP[i] & 1;
        for (int r = ds ? (b - GT) / 12 * 12 + GT : 0; r < e; r += ds ? 12 : e) seg16(X, ds ? r * 16 : lo, X, ds ? (r + 7) * 16 : hi, lo, hi, 26, ui_ramp(0, col(i), UC_BG));
      }
    }
    for (int k = 0; k < F.ne; ++k) // to where a domain ends
      seg16(F.ec[k] * 16 + 8, F.y[F.ei[k] * UI_W + F.ec[k]], F.ex[k], F.ey[k], lo, hi, 26, ui_ramp(0, col(F.ei[k]), UC_BG));
    if (NI) {
      quick_ = vy1 - vy0 > 0.05f; // (as sample)
      if (implicit(b, e, fast ? 14 : 6)) stale_ |= bit;
      quick_ = false;
    }
    for (int k = 0; k < F.nd; ++k) { // the dots, their coordinates
      const dt & d = F.d[k];
      if (d.y + 3 >= b && d.y - 3 < e) disc(d.x, d.y, 2, col(d.f), false);
      if (d.t[0] && d.y - 6 > GT + 10 && d.y - 6 < GB - 4) text_at(d.t, d.w, d.x + 5, d.y - 6, col(d.f), b, e);
    }
    for (int k = 0; k < DATN_; ++k) { // (DeltaCE) the data points
      const int X = px_of(DAT_[k]), Y = py_of(DAT_[DATN_ + k]);
      if (Y + 5 >= b && Y - 5 < e) disc(X, Y, 3, UC_INK, true);
    }
    for (int k = 0; k < NK && k < NKP; ++k) // the key points, then their coordinates over any of them
      if (F.ky[k] != NONE && F.ky[k] + 5 >= b && F.ky[k] - 5 < e) disc(F.kx[k], F.ky[k], 3, ccol(K_[k].f), true);
    for (int k = 0; k < NK && k < NKP; ++k)
      if (F.ky[k] != NONE && F.lx[k] >= 0) chip_at(K_[k].lt, K_[k].lw, F.lx[k], F.ly[k], b, e);
    if (tg) seg16(tl[0], tl[1], tl[2], tl[3], lo, hi, 18, ui_ramp(0, UC_SUB, UC_BG)); // the tangent
    if (ng) seg16(nl[0], nl[1], nl[2], nl[3], lo, hi, 18, ui_ramp(0, UC_SUB, UC_BG)); // the normal
    for (int k = 0; k + 1 < ncir; ++k) seg16(CIR_[2 * k], CIR_[2 * k + 1], CIR_[2 * k + 2], CIR_[2 * k + 3], lo, hi, 18, ui_ramp(0, UC_SUB, UC_BG)); // the circle
    if (mode) { // the trace point: a dot (no y there: a faint line at its x)
      if (tpy != NONE) disc(tpx, tpy, 4, ccol(tf), true);
      else vline(tpx, UC_ACCSOFT);
    }
    readout(b, e);
    ui_noclip();
    if (rows) ui_band_end();
  }
  ui_band_close();
}
static NOINL void tabs(int on) { // (on: the mode's, or an open menu's)
  static const char * const lab[2][5] = {{"Pan", "Zoom", "Points", "Table", "More"}, {"Trace", "Zoom", "Points", "Table", "More"}};
  focus_bar_tabs(lab[mode], on);
}
static NOINL void bar() {
  tabs(0);
  focus_status_label(mode ? "Graph \xc2\xb7 Trace" : "Graph \xc2\xb7 Pan");
}

// ---------------------------------------------------------------- moving
enum { KB_DOWN = 1, KB_LEFT = 2, KB_RIGHT = 4, KB_UP = 8, KB_ADD = 2, KB_SUB = 4 };
static NOINL void zoom_at(float cx, float cy, float f) {
  const float w = (vx1 - vx0) * f, m = fabsf(cx) > fabsf(cy) ? fabsf(cx) : fabsf(cy);
  if (f < 1 && w < 2e-4f * (1 + m)) return; // (floats: 7 digits; a pixel no finer)
  if (f > 1 && w > 1e7f) return;
  vx0 = cx + (vx0 - cx) * f; vx1 = cx + (vx1 - cx) * f;
  vy0 = cy + (vy0 - cy) * f; vy1 = cy + (vy1 - cy) * f;
}
static NOINL void follow() { // the trace point on the screen
  float x, y;
  const bool ok = tpt(x, y);
  if (KIND_ && !ok) return;
  const float w = vx1 - vx0, h = vy1 - vy0;
  if (x < vx0 + w / 20 || x > vx1 - w / 20) { vx0 = x - w / 2; vx1 = vx0 + w; }
  if (ok && (y < vy0 + h / 20 || y > vy1 - h / 20)) { vy0 = y - h / 2; vy1 = vy0 + h; }
}
// where zooming centers: the trace point, else the middle
static NOINL void zcenter(float & cx, float & cy) {
  cx = (vx0 + vx1) / 2; cy = (vy0 + vy1) / 2;
  if (!mode) return;
  float x, y;
  const bool ok = tpt(x, y);
  if (ok) { cx = x; cy = y; }
  else if (!KIND_) cx = x;
}
// a curve's t nearest the middle of the view (trace starts there)
static NOINL float tnear(int c) {
  float best = 1e30f, bt = PT0[c];
  const float mx = (vx0 + vx1) / 2, my = (vy0 + vy1) / 2;
  for (int k = 0; k <= 96; ++k) {
    const float t = PT0[c] + (PT1[c] - PT0[c]) * k / 96;
    float x, y;
    if (!pt_at(c, t, x, y)) continue;
    const float d = fabsf(x - mx) * pkx + fabsf(y - my) * pky;
    if (d < best) { best = d; bt = t; }
  }
  return bt;
}
// a key that moves (arrows; + -): moved while it is held, a frame at a time, faster the longer
// (key: the one that called; let go already, a tap: it moves once)
#ifdef FLOWCE_EVO // (it draws faster than a view can be followed: 25 frames a second, each half the CE's step but the first, a tap's)
enum { FRAME_MS = 40, HALF = 2 };
#define PART (fr ? 2 : 1)
#define ZOOM (fr ? 0.94f : 0.88f)
#else
enum { HALF = 1, PART = 1 };
static const float ZOOM = 0.88f;
#endif
static NOINL void hold(int key) {
  const unsigned ka = key == KEY_CTRL_LEFT ? KB_LEFT : key == KEY_CTRL_RIGHT ? KB_RIGHT : key == KEY_CTRL_UP ? KB_UP : key == KEY_CTRL_DOWN ? KB_DOWN : 0;
  const unsigned kz = key == KEY_CHAR_PLUS ? KB_ADD : key == KEY_CHAR_MINUS ? KB_SUB : 0;
  int fr = 0;
  for (;; ++fr) {
#ifdef FLOWCE_EVO
    const unsigned t0 = evo_api()->ticks();
#endif
    kb_scan();
    unsigned a = kb_row(7), z = kb_row(6);
    const bool tap = !fr && !(a & ka) && !(z & kz);
    if (tap) { a = ka; z = kz; }
    if (!(a & 15) && !(z & (KB_ADD | KB_SUB))) break;
    const float sp = fr < 4 * HALF ? 1 : fr < 12 * HALF ? 2 : 3, w = vx1 - vx0, h = vy1 - vy0;
    float cx, cy;
    if (z & (KB_ADD | KB_SUB)) zcenter(cx, cy);
    if (z & KB_ADD) zoom_at(cx, cy, ZOOM);
    if (z & KB_SUB) zoom_at(cx, cy, 1 / ZOOM);
    if (vy0 != vy0 || vy1 - vy0 <= 0) { vy0 = -10; vy1 = 10; }
    if (!mode) {
      const float dx = 8 / PART * sp * w / (UI_W - 1), dy = 8 / PART * sp * h / (GH - 1); // (whole pixels: the rows reused; 8: every 4)
      if (a & KB_LEFT) { vx0 -= dx; vx1 -= dx; }
      if (a & KB_RIGHT) { vx0 += dx; vx1 += dx; }
      if (a & KB_UP) { vy0 += dy; vy1 += dy; }
      if (a & KB_DOWN) { vy0 -= dy; vy1 -= dy; }
    } else if (a & (KB_LEFT | KB_RIGHT)) { // (a curve: t by 1/360 of its range)
      tx += (a & KB_RIGHT ? 1 : -1) * (KIND_ ? (PT1[tf] - PT0[tf]) / 360 : w / (UI_W - 1)) * (fr < 6 * HALF ? 1 : fr < 16 * HALF ? 3 : 6) / PART;
      if (KIND_) tx = tx < PT0[tf] ? PT0[tf] : tx > PT1[tf] ? PT1[tf] : tx;
      follow();
    }
    if (tap) break;
    paint(!(IW_ && IW_->C && !NF && !z && fr < 4)); // (an equation alone: the cells it has make the full frame as quick)
#ifdef FLOWCE_EVO
    { const unsigned d = evo_api()->ticks() - t0; if (d < FRAME_MS) os_wait_1ms(FRAME_MS - d); }
#endif
    for (int i = 0; fr == 0 && i < 20; ++i) { // (a tap moves once)
      os_wait_1ms(10);
      kb_scan();
      if (!(kb_row(7) & 15) && !(kb_row(6) & (KB_ADD | KB_SUB))) break;
    }
  }
  if (fr > 1) { // (the presses the OS saw meanwhile; after a tap, a key is the next one)
    key_discard();
    while (key_waiting()) key_discard();
  }
  paint(false);
}

// ---------------------------------------------------------------- the menus
// the y range of the curves over the view (lo, hi: what is known of it, from the columns before c0 and between)
static NOINL void fit_y(float lo, float hi, int c0, int st) {
  for (int i = 0; i < NF; ++i)
    for (int c = c0; c < UI_W; c += st) {
      const float y = val(i, col_x(c));
      if (fin(y)) { if (y < lo) lo = y; if (y > hi) hi = y; }
    }
  if (lo > hi) { lo = -10; hi = 10; }
  if (hi - lo < 1e-6f) { lo -= 1; hi += 1; }
  const float m = (hi - lo) / 4; // (the lows clear the readout's box; the center stays the curves')
  vy0 = lo - m; vy1 = hi + m;
}
static NOINL void fit_all() { fit_y(1e30f, -1e30f, 0, 2); }
static NOINL void fit_rest(bool out, int all, float lo, float hi) { // (functions of their own: with the arguments, the compiler lost the call in run)
  if (out || (all && under(hi - lo, 5))) fit_y(lo, hi, 2, 4);
}
static NOINL bool ask(const char * t, const char * sub, float & v, gen * exact = 0, bool keep = false) {
  std::string s;
  const int k = focus_prompt(t, sub, s, false);
  stale_ = 255; // (its page was drawn over the bands)
  if (keep && k == KEY_CTRL_EXE && s.empty()) return true;
  if (k != KEY_CTRL_EXE || s.empty()) return false; // (pi/3, sqrt(2), 1/2)
  const gen e(s, contextptr);
  if (exact) *exact = eval(e, 1, contextptr);
  v = fl(e);
  return fin(v);
}
static void bar();
static void tabs(int);
static NOINL int menu(int col, const char * word, const char * const * maths, const char * const * labels, const char * const * hints, int n, int sel) {
  tabs(col);
  return focus_card_list(col, word, maths, labels, hints, n, sel);
}
static void redraw() { bar(); paint(false); } // (a menu closed: gone before a prompt)
static void square_view() { const float m = (vy0 + vy1) / 2, h = (vx1 - vx0) * GH / UI_W; vy0 = m - h / 2; vy1 = m + h / 2; } // (equal units)
static NOINL void zoom_menu() {
  static const char * const lab[] = {"Zoom in", "Zoom out", "Fit the curve", "Standard", "Trig", "Square", "Window..."};
  const char * hint[] = {"+", "-", 0, "-10 to 10", ang_ == 1 ? "x: -2\xcf\x80 to 2\xcf\x80" : "x: -360 to 360", "equal units", 0};
  const int c = menu(1, "Zoom", 0, lab, hint, 7, 0);
  float cx, cy;
  zcenter(cx, cy);
  switch (c) {
  case 0: zoom_at(cx, cy, 0.5f); break;
  case 1: zoom_at(cx, cy, 2); break;
  case 2: if (KIND_ == 1 || KIND_ == 2) pfit(); else if (!KIND_) fit_all(); break;
  case 3: vx0 = vy0 = -10; vx1 = vy1 = 10; break;
  case 4: vx1 = ang_ == 1 ? 6.2832f : 360; vx0 = -vx1; vy0 = -4; vy1 = 4; break;
  case 5: square_view(); break;
  case 6: {
    redraw();
    float a = vx0, b = vx1, p = vy0, q = vy1;
    float * const v[] = {&a, &b, &p, &q};
    static const char * const nm[] = {"x min", "x max", "y min", "y max"};
    int k = 0;
    for (; k < 4; ++k) { // (each says its present value: enter alone keeps it)
      char l[40];
      strcpy(l, nm[k]); strcat(l, " (now "); fmtg(l + strlen(l), *v[k]); strcat(l, ")");
      if (!ask("Window", l, *v[k], 0, true)) break;
    }
    if (k == 4) {
      if (under(a, b) && under(p, q)) { vx0 = a; vx1 = b; vy0 = p; vy1 = q; }
      else focus_status_msg("Each min must be below its max");
    }
  } break;
  }
}
// giac at work: "Calculating" after a moment, ON stops it, its notes nowhere
static NOINL void working(bool on) {
  if (on) { focus_busy(UI_H / 2); giac::control_c_hook = focus_busy_tick; dconsole_mode = 0; return; }
  dconsole_mode = 1;
  giac::control_c_hook = 0;
  focus_busy(0);
  giac::ctrl_c = giac::interrupted = false;
}
// (x,y), or x=x without y, in giac syntax into b (n bytes); else in decimals
static NOINL void gtext(char * b, int n, const gen & x, const gen * y) {
  std::string m = y ? "(" : "x=";
  m += x.print(contextptr);
  if (y) { m += ","; m += y->print(contextptr); m += ")"; }
  if ((int)m.size() < n) { strcpy(b, m.c_str()); return; }
  char u[16];
  strcpy(b, y ? "(" : "x="); fmtg(u, fl(x), 4); strcat(b, u);
  if (y) { strcat(b, ","); fmtg(u, fl(*y), 4); strcat(b, u); strcat(b, ")"); }
}
// f_i at x, exact (sin(pi/3): sqrt(3)/2), its value v; false if not a real number there
static NOINL bool exact_at(int i, const gen & x, gen & y, float & v) {
  y = normal(eval(subst(F_[i], *X_, x, false, contextptr), 1, contextptr), contextptr);
  v = fl(y);
  if (fin(v)) return true;
  if (is_undef(y) || is_inf(y)) return false; // (tan at pi/2, a large number by floats)
  v = val(i, fl(x)); // (x^(1/3) at -8: complex for giac, -2 on the curve)
  if (!fin(v)) return false;
  char b[24];
  fmtg(b, v);
  y = gen(b, contextptr);
  return true;
}
// the trace point on curve i at x (exact x, y); the readout's note: words, then (x, y)
static NOINL void point_at(int i, const gen & x, const gen & y, const char * words) {
  mode = 1; tf = i; tx = fl(x);
  follow();
  strcpy(note, words); strcat(note, "\x01");
  gtext(note + strlen(note), sizeof(note) - strlen(note), x, &y);
  note_here();
}
// Value at x: an x typed (exact: pi/3), the point there (also enter in trace mode)
static NOINL void value_at() {
  float x, y;
  gen gx, gy;
  if (!ask("Value at x =", "x", x, &gx)) return;
  if (!exact_at(tf, gx, gy, y)) { focus_status_msg("Not defined there"); return; }
  point_at(tf, gx, gy, "Point");
}
// Solve f(x) = c: every x (sin, cos, tan: in the view and a screen each side), exact when giac
// finds it; several: a list to pick from
static NOINL void solve_for() {
  float c;
  gen gc;
  if (!ask("Solve  f(x) =", "y", c, &gc)) return;
  if (gc.type == _DOUBLE_) gc = exact(gc, contextptr); // (giac finds no x for sin(x) = 0.5)
  const std::string fs = F_[tf].print(contextptr);
  const bool t = fs.find("sin") != std::string::npos || fs.find("cos") != std::string::npos || fs.find("tan") != std::string::npos;
  const float w = vx1 - vx0;
  vecteur r;
  working(true);
  analyze_zeros(F_[tf] - gc, *X_, t ? vx0 - w : 0, t ? vx1 + w : 0, false, r, contextptr);
  working(false);
  const int n = r.size() < 24 ? r.size() : 24;
  paint(false); // (the prompt gone)
  if (!n) { focus_status_msg(t ? "No x near the view" : "No x gives that y"); return; }
  int k = 0;
  char * pool = n > 1 ? (char *)malloc(n * 48) : 0;
  if (pool) { // which one: x exact, in decimals
    const char * mth[24], * lab[24];
    const float mid = mode ? tx : (vx0 + vx1) / 2;
    int sel = 0;
    for (int j = 0; j < n; ++j) {
      const float v = fl(r[j]);
      gtext(pool + 48 * j, 32, r[j], 0);
      fmtg(pool + 48 * j + 32, v, 4);
      mth[j] = pool + 48 * j; lab[j] = pool + 48 * j + 32;
      if (fabsf(v - mid) < fabsf(fl(r[sel]) - mid)) sel = j; // (opens on the one nearest the middle)
    }
    k = menu(2, "Points", mth, lab, 0, n, sel);
    free(pool);
    if (k < 0) return;
  }
  point_at(tf, r[k], gc, "Solution");
}
// Max and min on [a, b]: f at a, at b and where f' is 0 or undefined between: the largest, the
// smallest (exact); the two to go to
static NOINL void extrema_on() {
  float a, b;
  gen ga, gb;
  if (!ask("Max and min from x =", "a", a, &ga) || !ask("Max and min to x =", "b", b, &gb) || a == b) return;
  if (a > b) { const float t = a; a = b; b = t; }
  vecteur r;
  working(true);
  analyze_zeros(eval(derive(F_[tf], *X_, contextptr), 1, contextptr), *X_, a, b, true, r, contextptr);
  r.push_back(ga); r.push_back(gb);
  gen bx[2], by[2];
  float bv[2] = {0, 0};
  bool any = false, gap = false; // (gap: no value somewhere on [a, b], 1/x at 0)
  const float m = 1e-4f * (1 + fabsf(a) + fabsf(b));
  for (unsigned j = 0; j < r.size() && !giac::ctrl_c; ++j) {
    gen y;
    float v;
    const float x = fl(r[j]);
    if (under(x, a - m) || under(b + m, x)) continue;
    if (!exact_at(tf, r[j], y, v)) { if (!under(x, a) && !under(b, x)) gap = true; continue; }
    for (int q = 0; q < 2; ++q)
      if (!any || (q ? v < bv[1] : v > bv[0])) { bx[q] = r[j]; by[q] = y; bv[q] = v; }
    any = true;
  }
  working(false);
  paint(false);
  bool more = false; // (a value of f beyond the two: tan(x) on [0, 3], a zero of f' not found)
  const float tol = 1e-3f * (1 + fabsf(bv[0]) + fabsf(bv[1]));
  for (int k = 1; k < 64 && any && !gap; ++k) {
    const float v = val(tf, a + (b - a) * k / 64);
    if (fin(v) && (under(bv[0] + tol, v) || under(v, bv[1] - tol))) more = true;
  }
  if (more) { focus_status_msg("Max and min not found"); return; }
  if (!any || gap) { focus_status_msg(any ? "Not continuous on [a, b]" : "Not defined there"); return; }
  char ms[2][48];
  const char * mth[2] = {ms[0], ms[1]}, * lab[2] = {"Absolute max", "Absolute min"};
  for (int q = 0; q < 2; ++q) gtext(ms[q], 48, bx[q], &by[q]);
  const int k = menu(2, "Points", mth, lab, 0, 2, 0);
  if (k >= 0) point_at(tf, bx[k], by[k], lab[k]);
}
static NOINL void jump_to(int k) { // the trace cursor on key point k
  mode = 1; tf = K_[k].f; tx = KIND_ ? K_[k].t : K_[k].x;
  follow();
  strcpy(note, kname(K_[k].kinds)); strcat(note, "\x01");
  strncat(note, K_[k].label, sizeof(note) - strlen(note) - 1);
  note_here();
}
// a parametric or polar curve at a t typed (exact: pi/3): the trace point there
static NOINL void pvalue_at() {
  float t;
  gen gt, gx, gy;
  if (!ask(KIND_ == 2 ? "Value at \xce\xb8 =" : "Value at t =", KIND_ == 2 ? "\xce\xb8" : "t", t, &gt)) return;
  pxy(tf, gx, gy);
  const gen x = normal(eval(subst(gx, *X_, gt, false, contextptr), 1, contextptr), contextptr), y = normal(eval(subst(gy, *X_, gt, false, contextptr), 1, contextptr), contextptr);
  if (!fin(fl(x)) || !fin(fl(y))) { focus_status_msg("Not defined there"); return; }
  mode = 1; tx = t;
  follow();
  strcpy(note, "Point\x01");
  gtext(note + strlen(note), sizeof(note) - strlen(note), x, &y);
  note_here();
}
// F3: the tools on top, then the key points (zeros, extrema, inflection points, crossings)
// F3 for a slope field: the solution through a point typed (four), or none
static NOINL void fpoints_menu() {
  static const char * const lab[2] = {"Solution through a point", "Clear the solutions"};
  const int c = menu(2, "Points", 0, lab, 0, NC_ ? 2 : 1, 0);
  if (c == 1) { NC_ = 0; mode = 0; tang = nrm = osc = false; return; }
  if (c) return;
  if (NC_ >= NGRP) { focus_status_msg("Four solutions at most"); return; }
  redraw();
  float x, y;
  if (!ask("Solution through x =", "x0", x) || !ask("Solution through y =", "y0", y)) return;
  SX0[NC_] = x; SY0[NC_] = y;
  solve_ode(NC_);
  pv_.w = 0; // (its points are not mapped yet)
  mode = 1; tf = NC_++; tx = x; // (traced from the point)
}
static NOINL void points_menu() {
  if (KIND_ == 3) { fpoints_menu(); return; }
  kpt_find(false);
  enum { NT = 4 };
  const char * lab[NT + 40], * mth[NT + 40], * hint[NT + 40];
  static const char * const tools[NT] = {"Value at x", "Solve  f(x) = ...", "Max and min on [a, b]", "Labels on the graph"};
  static const char * const ptools[2] = {"Value at t", "Labels on the graph"}; // (a curve: its t)
  const int nt = KIND_ ? 2 : NT, n = nt + (NK > 0 ? NK : 0);
  for (int k = 0; k < n; ++k) {
    lab[k] = k < nt ? (KIND_ ? ptools[k] : tools[k]) : kname(K_[k - nt].kinds);
    mth[k] = k < nt ? 0 : K_[k - nt].label;
    hint[k] = 0;
  }
  if (KIND_ == 2) lab[0] = "Value at \xce\xb8";
  hint[nt - 1] = klabels ? "on" : "off";
  const int c = menu(2, "Points", mth, lab, hint, n, 0);
  if (c >= nt) { jump_to(c - nt); return; }
  if (c < 0 || c == nt - 1) { if (c == nt - 1) klabels = !klabels; return; }
  redraw();
  if (KIND_) { pvalue_at(); return; }
  if (c == 0) value_at();
  if (c == 1) solve_for();
  if (c == 2) extrema_on();
}
static NOINL void next_point(int dir) { // 2nd left/right: the key point before/after the trace point
  int best = -1;
  for (int q = 0; q < 2 && best < 0; ++q) { // (past the last one of a periodic curve: found again from here)
    kpt_find(q);
    for (int k = 0; k < NK; ++k) { // (a curve: by t, on it)
      if (K_[k].f != tf && (mode || KIND_)) continue;
      const float d = ((KIND_ ? K_[k].t : K_[k].x) - tx) * dir;
      if (d > (KIND_ ? (PT1[tf] - PT0[tf]) / 4000 : (vx1 - vx0) / 1000) && (best < 0 || d < ((KIND_ ? K_[best].t : K_[best].x) - tx) * dir)) best = k;
    }
  }
  if (best >= 0) jump_to(best);
}
static NOINL void table() { // x around the trace point (the middle) by steps of 1, 2 or 5 x 10^k; up/down: more
  // (a curve: t from its start, or around the trace point, each curve's x and y; polar: θ and r)
  const bool cv = KIND_ == 1 || KIND_ == 2; // (a field's solutions: by x)
  const float st = cv ? step_of(PT1[tf] - PT0[tf], 32, 1) : xstep_of(vx1 - vx0, UI_W, 14);
  float x0 = cv && !mode ? ceilf(PT0[tf] / st - 1e-3f) * st : floorf((mode ? tx : (vx0 + vx1) / 2) / st + 0.5f) * st - 4 * st;
  if (cv && x0 < PT0[tf]) x0 = ceilf(PT0[tf] / st - 1e-3f) * st; // (a curve: its t from its start)
  static char cells[9 * 5][16];
  const char * c[9 * 5];
  static const char * const hf[5] = {"x", "y1", "y2", "y3", "y4"}, * const hp[5] = {"t", "x1", "y1", "x2", "y2"}, * const hr[5] = {"\xce\xb8", "r1", "r2", "r3", "r4"};
  static const char * const hp1[3] = {"t", "x", "y"}, * const hr1[2] = {"\xce\xb8", "r"}, * const hf1[2] = {"x", "y"}; // (one curve)
  const char * const * head = KIND_ == 1 ? (NC_ > 1 ? hp : hp1) : KIND_ == 2 ? (NC_ > 1 ? hr : hr1) : (KIND_ == 3 ? NC_ : NF) > 1 ? hf : hf1;
  const int n = KIND_ == 3 ? NC_ : NF, nc = n + 1 > 5 ? 5 : n + 1;
  for (;;) {
    for (int r = 0; r < 9; ++r)
      for (int k = 0; k < nc; ++k) {
        const float x = x0 + r * st, y = !k ? x : KIND_ == 3 ? sol_y(k - 1, x) : val(k - 1, x);
        char * t = cells[r * nc + k];
        if (!k) { fmt(t, x, st); trim(t); }
        else if (fin(y)) fmtg(t, y);
        else strcpy(t, "undefined");
        c[r * nc + k] = t;
      }
    focus_table(head, nc, c, 9);
    int key;
    GetKey(&key);
    if (key == KEY_CTRL_UP) x0 -= 4 * st;
    else if (key == KEY_CTRL_DOWN) x0 += 4 * st;
    else break;
  }
}
// The slope of curve i at x: its derivative compiled (exact: x^3-3x at 1 is 0, a difference
// quotient gave 0.002), else a difference quotient
static prog * DP_;
static gen * DF_;
static NOINL float slope(int i, float x) {
  if (!DP_) { DP_ = (prog *)calloc(NMAX, sizeof(prog)); DF_ = new gen[NMAX]; }
  if (DP_ && !DP_[i].depth && !DP_[i].ok) {
    DF_[i] = ratnormal(eval(derive(F_[i], *X_, contextptr), 1, contextptr), contextptr);
    DP_[i].depth = 1; // (tried)
    DP_[i].ok = comp(DP_[i], DF_[i], 0);
  }
  if (DP_ && DP_[i].ok) return run_prog(DP_[i], DF_[i], x);
  const float h = KIND_ ? (PT1[0] - PT0[0]) / 4000 : (vx1 - vx0) / 4000;
  return (val(i, x + h) - val(i, x - h)) / (2 * h);
}
// a curve's velocity at the trace point: x'(t), y'(t) (polar: from r and r'); false where not finite
static NOINL bool tvel(float & dx, float & dy) {
  if (KIND_ == 1) { dx = slope(2 * tf, tx); dy = slope(2 * tf + 1, tx); }
  else {
    const float r = run_prog(P_[tf], F_[tf], tx), dr = slope(tf, tx), c = cosf(tx * ang_), s = sinf(tx * ang_), q = r * ang_;
    dx = dr * c - q * s; dy = dr * s + q * c;
  }
  return fin(dx) && fin(dy);
}
// dy/dx at the trace point (a curve: dy/dt over dx/dt; NAN: a vertical tangent)
static NOINL float tslope() {
  if (!KIND_) return slope(tf, tx);
  if (KIND_ == 3) return fxy(tx, sol_y(tf, tx)); // (the field)
  float dx, dy;
  tvel(dx, dy);
  return fabsf(dx) <= 1e-6f * (1 + fabsf(dy)) ? NAN : dy / dx;
}
// the line through (x, y) of slope m (not finite: vertical), cut to the plot (1/16 px): false, it misses it
// no tangent at the trace point: f' has no value, and f does not go straight up (as a cube root at 0,
// its slope over a 16th of the way larger): a corner (|x|: the same slope)
static NOINL bool corner_at(float y) {
  if (fin(slope(tf, tx))) return false;
  float h = (vx1 - vx0) / 4000;
  for (int k = 0; k < 2; ++k, h = -h) {
    const float b = val(tf, tx + h / 16) - y;
    if (fin(b) && wider(14 * b, val(tf, tx + h) - y)) return false;
  }
  return true;
}
static NOINL bool line16(float x, float y, float m, int * tl) {
  if (!fin(m)) {
    tl[0] = tl[2] = px_of(x) * 16 + 8; tl[1] = (GT - 2) * 16; tl[3] = (GB + 2) * 16;
    return true;
  }
  float xa = 0, xb = UI_W - 1, ra = row_of(y + m * (vx0 - x)), rb = row_of(y + m * (vx1 - x));
  if (ra > rb) { float t = ra; ra = rb; rb = t; t = xa; xa = xb; xb = t; }
  if (rb < GT - 2 || ra > GB + 2) return false;
  if (ra < GT - 2) { xa += (xb - xa) * (GT - 2 - ra) / (rb - ra); ra = GT - 2; }
  if (rb > GB + 2) { xb = xa + (xb - xa) * (GB + 2 - ra) / (rb - ra); rb = GB + 2; }
  tl[0] = (int)(xa * 16); tl[1] = (int)(ra * 16); tl[2] = (int)(xb * 16); tl[3] = (int)(rb * 16);
  return true;
}
// the traced curve at t (a function: x = t); false where it is not defined
static NOINL bool cpt(float t, float & x, float & y) {
  if (KIND_) return pt_at(tf, t, x, y);
  x = t; y = val(tf, t);
  return fin(y);
}
// the osculating circle at the trace point (x, y): from x', y', x'', y'' in t (central differences:
// the first over a 4000th of the range; the second over a 100th and a 50th, extrapolated (Richardson):
// its rounding small, its error of the 4th order; 4 digits right),
// the radius of curvature R = (x'^2 + y'^2)^(3/2) / |x' y'' - y' x''|, the center R along the normal,
// towards the curve's bend. Its points into CIR_ (drawn while R is at most 4 views wide: more, it is a
// straight line here); note: its equation in the readout's note, (x - a)^2 + (y - b)^2 = R^2.
// Returns R (infinite: straight here; NAN: no circle there)
static NOINL float circle16(float x, float y, bool note) {
  const float r = KIND_ ? PT1[0] - PT0[0] : vx1 - vx0, h = r / 4000, H = r / 100;
  float xa, ya, xb, yb, xc, yc, xd, yd, xe, ye, xf, yf;
  if (!cpt(tx - h, xa, ya) || !cpt(tx + h, xb, yb) || !cpt(tx - H, xc, yc) || !cpt(tx + H, xd, yd) || !cpt(tx - 2 * H, xe, ye) || !cpt(tx + 2 * H, xf, yf)) {
    if (note) strcpy(tnote, "No circle here");
    return NAN;
  }
  const float dx = KIND_ ? (xb - xa) / (2 * h) : 1, dy = (yb - ya) / (2 * h), H3 = 3 * H * H;
  const float ddx = KIND_ ? (4 * (xd - 2 * x + xc) - (xf - 2 * x + xe) / 4) / H3 : 0, ddy = (4 * (yd - 2 * y + yc) - (yf - 2 * y + ye) / 4) / H3;
  const float s = dx * dx + dy * dy, d = dx * ddy - dy * ddx, R = s * sqrtf(s) / fabsf(d), view = vx1 - vx0 + vy1 - vy0;
  if (!fin(s) || d != d) { if (note) strcpy(tnote, "No circle here"); return NAN; } // (not computed there)
  if (!fin(R) || R > 1e4f * view) { if (note) strcpy(tnote, "No circle: straight here"); return INFINITY; }
  const float cx = x - dy * s / d, cy = y + dx * s / d;
  if (note) {
    char u[20];
    strcpy(tnote, "Circle\x01");
    for (int k = 0; k < 2; ++k) { // (x - a)^2 + (y - b)^2 = R^2 (a = 0: x^2)
      const float v = k ? cy : cx;
      const char * w = k ? "y" : "x";
      if (fabsf(v) > 1e-4f * R) { strcat(tnote, "("); strcat(tnote, w); strcat(tnote, v < 0 ? "+" : "-"); fmtg(u, fabsf(v), 4); strcat(tnote, u); strcat(tnote, ")"); }
      else strcat(tnote, w);
      strcat(tnote, k ? "^2=" : "^2+");
    }
    fmtg(u, R, 4); strcat(tnote, u); strcat(tnote, "^2");
  }
  if (R > 4 * view) return R;
  const float kx = 16 * (UI_W - 1) / (vx1 - vx0), ky = 16 * (GH - 1) / (vy1 - vy0), cd = cosf(6.2831853f / NCIR), sd = sinf(6.2831853f / NCIR);
  float c = 1, sn = 0; // (turned by 2 pi / NCIR each point: no sinf, cosf in the loop)
  for (int k = 0; k <= NCIR; ++k) {
    const float X = (cx + R * c - vx0) * kx + 8, Y = GT * 16 + (vy1 - cy - R * sn) * ky;
    CIR_[2 * k] = X < -16000 ? -16000 : X > 32000 ? 32000 : (int)X; CIR_[2 * k + 1] = Y < -16000 ? -16000 : Y > 32000 ? 32000 : (int)Y;
    const float t = c * cd - sn * sd;
    sn = sn * cd + c * sd; c = t;
  }
  ncir = NCIR + 1;
  return R;
}
// a line's equation: y = m x + b, its terms when not 0 (after \x01: math); w: its name
static NOINL void line_text(char * t, const char * w, float m, float b) {
  char u[20];
  strcpy(t, w); strcat(t, "\x01y=");
  const bool mz = fabsf(m) < 1e-5f, bz = fabsf(b) < 1e-5f * (1 + fabsf(m));
  if (!mz) {
    if (fabsf(m - 1) < 1e-6f) strcat(t, "x");
    else if (fabsf(m + 1) < 1e-6f) strcat(t, "-x");
    else { fmtg(u, m); strcat(t, u); strcat(t, "x"); }
  }
  if (!bz || mz) {
    fmtg(u, mz ? b : fabsf(b));
    if (!mz) strcat(t, b < 0 ? "-" : "+");
    strcat(t, u);
  }
}
static NOINL bool add_curve(const gen & f, int g, float vx);
// what = the integral of f from a to b, into the note: exact when giac finds it (short), else in decimals
static NOINL void int_note(const char * what, const gen & f, const gen & a, const gen & b) {
  working(true);
  // (Degrees: worked out in radians, giac's integrals are wrong in degrees)
  const gen F = ang_ == 1 ? f : radians_of(f, *X_, contextptr);
  angle_radian(true, contextptr);
  gen I = _integrate(makesequence(F, *X_, a, b), contextptr);
  const float v = fl(I); // (not found exactly: numerically)
  working(false);
  std::string ex = I.print(contextptr);
  if (ang_ != 1) {
    angle_radian(false, contextptr);
    if (ex.find("sin(") != std::string::npos || ex.find("cos(") != std::string::npos || ex.find("tan(") != std::string::npos) I = undef; // (their angles: radians)
  }
  strcpy(note, what);
  if (!is_undef(I) && I.type != _DOUBLE_ && ex.size() < 30 && ex.find('.') == std::string::npos && ex.find("int") == std::string::npos) {
    strcat(note, " = \x01"); strcat(note, ex.c_str()); // exact: 8/3
  }
  else if (fin(v)) {
    char t[20];
    fmtg(t, v);
    strcat(note, " = \x01"); strcat(note, t);
  }
  else strcat(note, ": not found");
  note_any = true;
}
// F5 for a parametric or polar curve: the tangent, the arc length from t = a to b, a polar curve's area
static const char * onoff(bool b) { return b ? "on" : "off"; }
// a feature at the trace point turned on or off (k: 1 the tangent, 2 the normal, 3 the circle): tracing
// if it was not, the readout showing its equation
static NOINL void feature(bool & b, int k, float x0) {
  b = !b;
  if (b) { feat = (char)k; if (!mode) { mode = 1; tx = x0; } }
  if (b && k == 3) square_view(); // (as KhiCAS: a circle that looks round)
  if (b) focus_status_msg(showeq ? "X,T,\xce\xb8,n: m and R" : "X,T,\xce\xb8,n: its equation"); // (until a key)
}
static NOINL void pmore_menu() {
  enum { TAN, NRM, OSC, ARC, PAREA, GRID };
  static const char * const lab[6] = {"Tangent line here", "Normal line here", "Osculating circle", "Arc length", "Area (polar)", "Grid"};
  const int pol = KIND_ == 2, fld = KIND_ == 3; // (a slope field: the tangent, the normal, the grid)
  unsigned char id[6];
  int n = 0;
  id[n++] = TAN; id[n++] = NRM;
  if (!fld) { id[n++] = OSC; id[n++] = ARC; if (pol) id[n++] = PAREA; }
  id[n++] = GRID;
  const char * l[6], * hint[6];
  for (int k = 0; k < n; ++k) {
    const int i = id[k];
    l[k] = lab[i];
    hint[k] = i == TAN ? onoff(tang) : i == NRM ? onoff(nrm) : i == OSC ? onoff(osc) : i == PAREA ? "1/2 r^2" : i == GRID ? onoff(grid) : 0;
  }
  const int k = menu(4, "More", 0, l, hint, n, 0);
  if (k < 0) return;
  const int c = id[k] == ARC ? 1 : id[k] == PAREA ? 2 : -1;
  if (id[k] == GRID) grid = !grid;
  if (id[k] <= OSC && (!fld || NC_)) feature(id[k] == TAN ? tang : id[k] == NRM ? nrm : osc, id[k] + 1, tnear(tf));
  if (c < 0) return;
  redraw();
  float a, b;
  gen ga, gb, gx, gy;
  const char * w = pol ? "\xce\xb8" : "t";
  char t1[24], t2[24];
  strcpy(t1, c == 1 ? "Arc length from " : "Area from "); strcat(t1, w); strcat(t1, " =");
  strcpy(t2, c == 1 ? "Arc length to " : "Area to "); strcat(t2, w); strcat(t2, " =");
  if (!ask(t1, w, a, &ga) || !ask(t2, w, b, &gb) || a == b) return;
  const gen & t = *X_;
  if (c == 2) { // (1/2 r^2 dθ), the region swept shaded
    int_note("Area", F_[tf] * F_[tf] / 2 * (ang_ == 1 ? gen(1) : cst_pi / 180), ga, gb);
    fan_a = a < b ? a : b; fan_b = a < b ? b : a; area_f = tf;
    return;
  }
  pxy(tf, gx, gy); // the arc: sqrt(x'^2 + y'^2) dt
  const gen dx = derive(gx, t, contextptr), dy = derive(gy, t, contextptr);
  int_note("Arc length", symbolic(at_sqrt, simplify(eval(dx * dx + dy * dy, 1, contextptr), contextptr)), ga, gb);
}
static NOINL void more_menu() {
  static const char * const lab[] = {"Tangent line here", "Normal line here", "Osculating circle", "Area under the curve", "Graph f' too", "Analyze f(x)", "Point coordinates", "Grid"};
  const char * hint[8] = {onoff(tang), onoff(nrm), onoff(osc), 0, 0, "the report", onoff(coords), onoff(grid)};
  int c = menu(4, "More", 0, lab, hint, 8, 0);
  if (c >= 0 && c <= 2) { feature(c == 0 ? tang : c == 1 ? nrm : osc, c + 1, (vx0 + vx1) / 2); return; } // (drawn at the trace point, the equation in the readout: paint)
  if (c > 2) c -= 2; // (then as before the two)
  if (c == 1) { // from a to b: shaded, its value (giac: exact when it can)
    redraw();
    float a, b;
    gen ga, gb;
    if (ask("Area from x =", "a", a, &ga) && ask("Area to x =", "b", b, &gb) && a != b) {
      area_a = a < b ? a : b; area_b = a < b ? b : a; area_f = tf;
      // the integral from a to b (signed: below the x-axis counts less), exact when giac finds it
      int_note("Integral", F_[tf], ga, gb);
    }
  }
  if (c == 2) { // f' as another curve, its own color
    const gen d = ratnormal(eval(derive(F_[tf], *X_, contextptr), 1, contextptr), contextptr);
    bool dup = false;
    for (int i = 0; i < NF; ++i) if (F_[i] == d) dup = true;
    if (dup || NGR == NGRP || !add_curve(d, NGR, NAN)) { focus_status_msg(dup ? "Already on the graph" : "No room for one more curve"); return; }
    EQ_[NGR++] = gen(identificateur("y")) - d;
    lev = 0;
    kpt_clear();
  }
  if (c == 3) { // the analysis' report (its screen), then the graph again
    std::string s = F_[tf].print(contextptr);
    focus_analyze(s.c_str());
  }
  if (c == 4) coords = !coords;
  if (c == 5) grid = !grid;
}

// (DeltaCE) data points drawn with the curves (DAT_, DATN_ above): a copy; the y range is theirs
void focus_graph_points(const float * x, const float * y, int n) {
  free(DAT_); DAT_ = 0; DATN_ = 0;
  if (n <= 0 || !(DAT_ = (float *)malloc(2 * n * sizeof(float)))) return;
  memcpy(DAT_, x, n * sizeof(float)); memcpy(DAT_ + n, y, n * sizeof(float)); DATN_ = n;
  for (int i = 1; i < n; ++i) // by x (the trace steps from one to the next)
    for (int j = i; j > 0 && DAT_[j - 1] > DAT_[j]; --j) {
      float t = DAT_[j]; DAT_[j] = DAT_[j - 1]; DAT_[j - 1] = t;
      t = DAT_[n + j]; DAT_[n + j] = DAT_[n + j - 1]; DAT_[n + j - 1] = t;
    }
}
static NOINL int point_near(float x) { // the point nearest to x
  int k = 0;
  for (int i = 1; i < DATN_; ++i) if (fabsf(DAT_[i] - x) < fabsf(DAT_[k] - x)) k = i;
  return k;
}
static NOINL void fit_points() { // the view's y range: the points' (an eighth more above and below)
  float lo = 1e30f, hi = -1e30f;
  for (int k = 0; k < DATN_; ++k) { const float y = DAT_[DATN_ + k]; if (fin(y)) { if (y < lo) lo = y; if (y > hi) hi = y; } }
  if (lo > hi) return;
  if (hi - lo < 1e-6f) { lo -= 1; hi += 1; }
  const float m = (hi - lo) / 8;
  vy0 = lo - m; vy1 = hi + m;
}

// ---------------------------------------------------------------- the screen
static NOINL void run(float a, float b, bool eqs, const char * msg) { // (msg: until a key)
  const bool given = under(a, b);
  if (!given) { b = wide() ? 360 : 10; a = -b; }
  vx0 = a; vx1 = b; vy0 = -10; vy1 = 10;
  if (KIND_ == 3) { vy0 = fy0_; vy1 = fy1_; } // (a field: the ranges given, else equal units)
  else if (KIND_) pfit(); // (parametric, polar: the curves' extent, equal units)
  else if (eqs) { // equations: equal units (a circle round), the curves' extent in view (x: the range given)
    float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
    // the curves with ends (a circle: defined at neither -20 nor 20) and the vertical lines; none: all
    // (y^2 = x^3-x: 89 high at 20, all of it was 200 wide: again, no higher than 10)
    float top = 1e4f;
    const float far = wide() ? 360 : 20;
    for (int pass = 0, i = 0; pass < 3 && (x0 > x1 || (pass == 2 && y1 - y0 > 50)); ++pass, i = 0) {
     if (pass == 2) { top = 10; x0 = y0 = 1e30f; x1 = y1 = -1e30f; }
     for (; i < NF; ++i)
      if (pass || fin(VX[i]) || (!fin(val(i, -far)) && !fin(val(i, far))))
      for (int c = 0; c <= 80; ++c) {
        const float x = fin(VX[i]) ? VX[i] : -far + c * (far / 40), y = fin(VX[i]) ? 0 : val(i, x);
        if (fin(y) && fabsf(y) < top) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
      }
    }
    if (x0 > x1) { x1 = far == 20 ? 10 : far; x0 = -x1; y0 = y1 = 0; }
    if (x1 - x0 < 1e-4f && y1 - y0 < 1e-4f) { x0 -= 10; x1 += 10; } // (x = 3 alone: 20 wide around it)
    if (!given) {
      const float w = 1.3f * (x1 - x0 > (y1 - y0) * UI_W / GH ? x1 - x0 : (y1 - y0) * UI_W / GH) + 1e-3f;
      vx0 = (x0 + x1) / 2 - w / 2; vx1 = vx0 + w;
    }
    const float h = (vx1 - vx0) * (GH - 1) / (UI_W - 1);
    vy0 = (y0 + y1) / 2 - h / 2; vy1 = vy0 + h;
    if (far != 20 && !NI && NF && vx1 - vx0 > 100) fit_all(); // (y^2 = sin(x)+1, 720 wide: a flat line)
  }
  w0 = vx1 - vx0;
  int in = 0, all = 0; // y from -10 to 10, unless the curves are mostly outside, or within a quarter
  float lo = 1e30f, hi = -1e30f; // of it (sin x was a flat line): fitted to them
  if (!eqs && !KIND_ && NF) SV_ = (float *)malloc(NF * (UI_W / 4) * sizeof(float));
  float * sv = SV_;
  quick_ = true;
  for (int i = 0; i < NF && !eqs && !KIND_; ++i)
    for (int c = 0; c < UI_W; c += 4) {
      const float y = val(i, col_x(c));
      if (sv) *sv++ = y;
      if (fin(y)) { ++all; if (y >= -10 && y <= 10) ++in; if (y < lo) lo = y; if (y > hi) hi = y; }
    }
  fit_rest(4 * in < all, all, lo, hi);
  quick_ = false;
  if (vy1 - vy0 > 1e4f && !KIND_) { vy0 = -10; vy1 = 10; } // (1/x: not its 1e8 near 0)
  if (DATN_ && !KIND_) fit_points();
  mode = 0; tf = 0; tx = 0; tang = nrm = osc = false; area_a = area_b = fan_a = fan_b = 0; note[0] = 0;
  while (tf < NF - 1 && fin(VX[tf])) ++tf; // (trace: a curve y = f(x))
  focus_view = 1;
  bar();
  if (vy1 - vy0 <= 0.05f) { free(SV_); SV_ = 0; } // (the quick values are not good enough)
  paint(false);
  free(SV_); SV_ = 0;
  focus_status_msg(msg);
  for (;;) {
    int key;
    while (cut_ && !key_waiting()) paint(false); // (the key that stopped the frame drew none)
    if ((key = focus_card_key)) focus_card_key = 0; else GetKey(&key); // (F4 in the zoom menu: the table)
    const unsigned char st = stale_;
    stale_ = 255;
    focus_status_msg(0);
    if (key == KEY_CTRL_EXIT || key == KEY_CTRL_AC || key == KEY_CTRL_QUIT) break;
    if (key == KEY_CTRL_LEFT || key == KEY_CTRL_RIGHT || key == KEY_CTRL_UP || key == KEY_CTRL_DOWN || key == KEY_CHAR_PLUS || key == KEY_CHAR_MINUS) {
      if (mode && (key == KEY_CTRL_UP || key == KEY_CTRL_DOWN)) { // trace: the next curve (not a vertical line; DeltaCE: the points after the curves)
        const int n = KIND_ ? NC_ : NF + (DATN_ ? 1 : 0);
        for (int k = 0; k < n; ++k) { tf = (tf + (key == KEY_CTRL_DOWN ? 1 : n - 1)) % n; if (KIND_ || tf == NF || !fin(VX[tf])) break; }
        if (!KIND_ && tf == NF) { tpi = point_near(tx); tx = DAT_[tpi]; }
        if (KIND_) tx = tx < PT0[tf] ? PT0[tf] : tx > PT1[tf] ? PT1[tf] : tx;
        follow(); paint(false);
        continue;
      }
      if (mode && !KIND_ && tf == NF) { // (DeltaCE) trace on the points: the next one
        if (key == KEY_CTRL_LEFT && tpi > 0) --tpi;
        if (key == KEY_CTRL_RIGHT && tpi < DATN_ - 1) ++tpi;
        if (key == KEY_CTRL_LEFT || key == KEY_CTRL_RIGHT) { tx = DAT_[tpi]; follow(); paint(false); continue; }
      }
      stale_ = st;
      hold(key);
      continue;
    }
    if (key == KEY_SHIFT_LEFT || key == KEY_SHIFT_RIGHT || key == KEY_CTRL_PAGEUP || key == KEY_CTRL_PAGEDOWN) {
      next_point(key == KEY_SHIFT_RIGHT || key == KEY_CTRL_PAGEDOWN ? 1 : -1);
      bar(); paint(false);
      continue;
    }
    if (key == KEY_CTRL_F1) { // pan <-> trace
      if (!mode && !DATN_ && (!NF || fin(VX[tf]))) { focus_status_msg("Trace: only y = f(x)"); continue; }
      if (!mode && KIND_ == 3 && !NC_) { focus_status_msg("Add a solution first"); continue; }
      mode = !mode;
      if (mode) { tx = KIND_ ? tnear(tf) : (vx0 + vx1) / 2; if (!KIND_ && tf == NF) { tpi = point_near(tx); tx = DAT_[tpi]; } follow(); }
      bar(); paint(false);
      if (mode) focus_status_msg("2nd left/right: key points");
      continue;
    }
    if (!KIND_ && (!NF || (mode && tf == NF)) && (key == KEY_CTRL_EXE || key == KEY_CTRL_F3 || key == KEY_CTRL_F5 || (!NF && key == KEY_CTRL_F4))) {
      focus_status_msg(NF ? "Up or down: the curve" : NI ? "Not for this kind of equation" : "Fit a curve first"); // (DeltaCE: the points alone; Statistics fits one)
      continue;
    }
    if (key == KEY_CTRL_EXE && mode) { // trace: an x to go to, its point exact
      redraw();
      if (KIND_ == 3) { float x; if (ask("Value at x =", "x", x) && fin(sol_y(tf, x))) { tx = x; follow(); } }
      else if (KIND_) pvalue_at(); else value_at();
      bar(); paint(false);
      continue;
    }
    if (key == KEY_CTRL_XTT && tang_on()) { // the readout: m and R, or the equation (B. Parisse)
      showeq = !showeq;
      paint(false);
      continue;
    }
    if (key == KEY_CTRL_F2) zoom_menu();
    else if (key == KEY_CTRL_F3) points_menu();
    else if (key == KEY_CTRL_F4) table();
    else if (key == KEY_CTRL_F5) { if (KIND_) pmore_menu(); else more_menu(); }
    else continue;
    bar(); paint(false);
  }
  focus_view = 0;
  focus_status_label(0);
  focus_invalidate();
}

// one more curve y = f in equation g's color (false: no room)
static NOINL bool add_curve(const gen & f, int g, float vx) {
  if (NF >= NMAX) return false;
  F_[NF] = f; GRP[NF] = (unsigned char)g; VX[NF] = vx;
  memset(&P_[NF], 0, sizeof(prog));
  if (!fin(vx)) P_[NF].ok = comp(P_[NF], f, 0);
  ++NF;
  return true;
}
// the vertical lines where D (of x alone) is 0, as many as there is room for
static NOINL void vlines(const gen & D, int g) {
  const gen r = _solve(makesequence(symbolic(at_equal, makesequence(D, 0)), *X_), contextptr);
  for (unsigned k = 0; r.type == _VECT && k < r._VECTptr->size(); ++k) { const float c = fl(r[k]); if (fin(c)) add_curve(r[k], g, c); }
}
// D(x) = 0 repeats (sin(x) = 0) and D changes sign at each solution giac gives: drawn as F(x, y) = 0,
// all its lines in any window (cos(x) = 1 only touches 0: giac's lines)
static NOINL bool waves(const gen & D) {
  if (!contains(D, at_sin) && !contains(D, at_cos) && !contains(D, at_tan)) return false;
  const gen r = _solve(makesequence(symbolic(at_equal, makesequence(D, 0)), *X_), contextptr);
  if (r.type != _VECT || r._VECTptr->empty()) return false;
  for (unsigned k = 0; k < r._VECTptr->size(); ++k) {
    const float c = fl(r[k]);
    if (!fin(c) || !(fl(subst(D, *X_, gen((double)(c - 0.01f)), false, contextptr)) * fl(subst(D, *X_, gen((double)(c + 0.01f)), false, contextptr)) < 0)) return false;
  }
  return true;
}
// D = 0 with x and y in one sin, cos or tan only: D becomes its inside u over the period, LV_[NI] the values u takes there (the branches
// of tan(xy) = 1 lie closer together than the cells F's sign is looked at in)
static NOINL void periodic(gen & D) {
  static const unary_function_ptr * const fs[] = {at_sin, at_cos, at_tan};
  gen T = 0;
  int kind = 0;
  for (int k = 0; k < 3; ++k) { const vecteur w = lop(D, fs[k]); if (!w.empty()) { if (!is_zero(T)) return; T = w[0]; kind = k; } }
  if (is_zero(T)) return;
  const gen z(identificateur(" z")), h = subst(D, T, z, false, contextptr);
  if (depend(h, *X_->_IDNTptr) || depend(h, *Yv_->_IDNTptr)) return;
  const gen r = _solve(makesequence(symbolic(at_equal, makesequence(h, 0)), z), contextptr);
  if (r.type != _VECT || r._VECTptr->size() > 2) return;
  const float pt = (kind == 2 ? 3.14159265f : 6.2831853f); // the period
  int n = 0;
  for (unsigned i = 0; i < r._VECTptr->size(); ++i) {
    const float c = fl(r[i]);
    if (!fin(c)) return;
    if (kind < 2 && (c > 1 || c < -1)) continue;
    const float a = kind == 2 ? atanf(c) : kind ? acosf(c) : asinf(c), b = kind ? -a : pt / 2 - a;
    LV_[NI].o[n++] = (int)(a / pt * 65536);
    if (kind < 2 && c > -1 && c < 1) LV_[NI].o[n++] = (int)(b / pt * 65536);
  }
  if (!n) return;
  LV_[NI].n = (unsigned char)n;
  D = T._SYMBptr->feuille * gen((double)(ang_ / pt));
}
// equation L = R (the g-th typed): y = f(x) as is; without y, its vertical lines (x = 3); a
// polynomial of degree 1 or 2 in y, solved for it (a curve each: y = 3+sqrt(...), y = 3-sqrt(...));
// else drawn as F(x, y) = 0 (marching squares). false: not drawn (no room, other letters)
static NOINL bool add_eq(const gen & L, const gen & R, int g) {
  const gen & y = *Yv_;
  gen D = eval(L - R, 1, contextptr);
  EQ_[g] = D;
  if (L == y && !depend(R, *y._IDNTptr)) return add_curve(R, g, NAN);
  if (R == y && !depend(L, *y._IDNTptr)) return add_curve(L, g, NAN);
  rel_ = true;
  if (!depend(D, *y._IDNTptr) && !waves(D)) { // x = 3, x^2 = 4: vertical lines
    vlines(D, g);
    return true;
  }
  const bool xonly = !depend(D, *y._IDNTptr);
  const vecteur ly = xonly ? vecteur() : lvarx(D, y);
  const gen N = xonly ? D : _numer(D, contextptr), cf = xonly ? D : _coeff(makesequence(N, y), contextptr); // (a y^2 + b y + c: [a, b, c])
  if (ly.size() == 1 && ly[0] == y && cf.type == _VECT && (cf._VECTptr->size() == 2 || cf._VECTptr->size() == 3)) {
    const gen f = _gcd(cf, contextptr); // (x y = x: x (y - 1), the line x = 0 too)
    if (depend(f, *X_->_IDNTptr)) vlines(f, g);
    // degree 1 or 2 in y: solved by the formula (giac's solve took 3 s on the calculator for a circle)
    if (cf._VECTptr->size() == 2) return add_curve(normal(-cf[1] / cf[0], contextptr), g, NAN);
    const gen a = cf[0], b = cf[1], c = cf[2], d = normal(b * b - 4 * a * c, contextptr);
    if (is_zero(d)) return add_curve(normal(-b / (2 * a), contextptr), g, NAN);
    const gen r = normal(symbolic(at_sqrt, d), contextptr); // (2*sqrt(25-x^2))
    return NF + 2 <= NMAX && add_curve(normal((-b + r) / (2 * a), contextptr), g, NAN) && add_curve(normal((-b - r) / (2 * a), contextptr), g, NAN);
  }
  if (NI >= NGRP) return false;
  LV_[NI].n = 0;
  if (!xonly) periodic(D);
  IM_[NI] = D; IG_[NI] = (unsigned char)g;
  memset(&IP_[NI], 0, sizeof(prog));
  IP_[NI].ok = comp(IP_[NI], D, 0);
  ++NI;
  return true;
}
// in: name(...) (balanced: not plot(x)+plot(y)): its arguments parsed (a sequence for several)
static NOINL bool call_args(const char * in, const char * name, gen & a) {
  const int n = strlen(name);
  if (strncmp(in, name, n) || in[n] != '(') return false;
  const char * e = in + strlen(in);
  while (e > in + n && e[-1] == ' ') --e;
  if (e[-1] != ')') return false;
  int d = 0;
  for (const char * p = in + n; p < e - 1; ++p) if ((d += *p == '(' ? 1 : *p == ')' ? -1 : 0) <= 0) return false;
  const int len = e - in - n - 2;
  char * b = (char *)malloc(len + 1);
  if (!b) return false;
  int m = 0, st = 0; // (the template's empty arguments left out: plotpolar(r,,,): their defaults)
  d = 0;
  for (const char * p = in + n + 1, * q = p + len; p <= q; ++p) {
    const char c = p < q ? *p : ',';
    d += c == '(' || c == '[' || c == '{' ? 1 : c == ')' || c == ']' || c == '}' ? -1 : 0;
    if (c != ',' || d) { b[m++] = c; continue; }
    int k = st;
    while (k < m && b[k] == ' ') ++k;
    if (k == m) m = st; // (blank)
    else if (p < q) b[m++] = ',';
    st = m;
  }
  if (m && b[m - 1] == ',') --m;
  b[m] = 0;
  a = gen(b, contextptr);
  free(b);
  return true;
}
// a plot's arguments: what is drawn (e), its letter (v: 0 if none given), its range (lo, hi, if
// given): plot(e, x), plot(e, x=a..b), plot(e, x, a, b), plot(e, a..b); options (xstep=1) skipped
static NOINL void plot_args(const gen & a, gen & e, gen & v, float & lo, float & hi) {
  const vecteur w = a.type == _VECT && a.subtype == _SEQ__VECT ? *a._VECTptr : vecteur(1, a);
  e = w.empty() ? gen(0) : w[0];
  v = 0;
  for (unsigned i = 1; i < w.size(); ++i) {
    gen u = w[i];
    if (u.is_symb_of_sommet(at_equal) && u._SYMBptr->feuille[0].type == _IDNT) {
      if (!u._SYMBptr->feuille[1].is_symb_of_sommet(at_interval)) continue;
      v = u._SYMBptr->feuille[0]; u = u._SYMBptr->feuille[1];
    }
    if (u.type == _IDNT && is_zero(v)) { v = u; continue; }
    if (u.is_symb_of_sommet(at_interval)) { lo = fl(u._SYMBptr->feuille[0]); hi = fl(u._SYMBptr->feuille[1]); continue; }
    const float f = fl(u), g = i + 1 < w.size() ? fl(w[i + 1]) : NAN;
    if (fin(f) && fin(g)) { lo = f; hi = g; ++i; }
  }
}
// the one letter of the expressions in v (not a constant, not y in equations): into x if x is 0;
// false: another letter
static NOINL bool one_letter(const vecteur & v, gen & x, const gen * y) {
  for (unsigned i = 0; i < v.size(); ++i) {
    vecteur ids = lidnt(v[i]);
    for (unsigned j = 0; j < ids.size(); ++j) {
      if (evalf(ids[j], 1, contextptr).type == _DOUBLE_ || (y && ids[j] == *y)) continue;
      if (is_zero(x)) x = ids[j];
      else if (ids[j] != x) return false;
    }
  }
  return true;
}
// plotparam([x(t), y(t)], t, a, b) (or x(t)+i*y(t), or a list of [x, y]: three curves at most),
// plotpolar(r(θ), θ, a, b) (a list: four): the curves, t from 0 to 2 pi unless given
static NOINL bool curves_of(const gen & a, gen & t, float & lo, float & hi) {
  gen e;
  plot_args(a, e, t, lo, hi);
  e = eval(e, 1, contextptr);
  vecteur v;
  if (KIND_ == 2) v = e.type == _VECT ? *e._VECTptr : vecteur(1, e);
  else if (e.type == _VECT && e._VECTptr->size() == 2 && e[0].type != _VECT) v.push_back(e);
  else if (e.type == _VECT) v = *e._VECTptr;
  else v.push_back(makevecteur(re(e, contextptr), im(e, contextptr))); // (x + i y)
  if (v.empty() || (int)v.size() > (KIND_ == 1 ? NMAX / 2 : NGRP)) return false;
  if (!one_letter(v, t, 0)) return false;
  if (is_zero(t)) t = gen(identificateur(KIND_ == 2 ? "theta" : "t")); // (r = 2: a circle)
  see_trig(e);
  if (!(lo < hi)) { lo = 0; hi = KIND_ == 2 || wide() ? 6.2831853f / ang_ : 6.2831853f; }
  *X_ = t;
  for (unsigned c = 0; c < v.size(); ++c, ++NC_) {
    PT0[c] = lo; PT1[c] = hi;
    if (KIND_ == 2) { if (!add_curve(v[c], c, NAN)) return false; continue; }
    if (v[c].type != _VECT || v[c]._VECTptr->size() != 2) return false;
    if (!add_curve(v[c][0], c, NAN) || !add_curve(v[c][1], c, NAN)) return false;
  }
  PS_ = (float *)malloc(NC_ * 2 * PSMAX * sizeof(float));
  PM_ = (int *)malloc(NC_ * 2 * PSMAX * sizeof(int));
  return PS_ && PM_;
}
// plotfield(f(x, y), [x=a..b, y=c..d]) and plotode(f, [x=a..b, y], [x0, y0]) (or plotode=[x0, y0]):
// y' = f, the solution through (x0, y0); x is the letter that is not y (t), x from -6 to 6 and y
// in equal units unless given
static NOINL bool field_of(const gen & a, float & lo, float & hi) {
  const vecteur w = a.type == _VECT && a.subtype == _SEQ__VECT ? *a._VECTptr : vecteur(1, a);
  if (w.empty()) return false;
  gen xv = 0, yv = 0;
  float y0 = 0, y1 = 0;
  for (unsigned i = 1; i < w.size(); ++i) {
    gen u = w[i];
    if (u.is_symb_of_sommet(at_equal)) u = u._SYMBptr->feuille[1]; // (plotode=[0,1])
    if (u.type != _VECT) continue;
    const vecteur & l = *u._VECTptr;
    if (l.size() == 2 && l[0].type != _IDNT && fin(fl(l[0])) && fin(fl(l[1]))) { // a point
      if (NC_ < NGRP) { SX0[NC_] = fl(l[0]); SY0[NC_] = fl(l[1]); ++NC_; }
      continue;
    }
    for (unsigned j = 0; j < l.size(); ++j) { // the letters, their ranges
      gen v = l[j];
      float p = 0, q = 0;
      if (v.is_symb_of_sommet(at_equal) && v._SYMBptr->feuille[1].is_symb_of_sommet(at_interval)) {
        const gen & r = v._SYMBptr->feuille[1]._SYMBptr->feuille;
        p = fl(r[0]); q = fl(r[1]); v = v._SYMBptr->feuille[0];
      }
      if (v.type != _IDNT) continue;
      if (is_zero(xv)) { xv = v; if (p < q) { lo = p; hi = q; } }
      else if (is_zero(yv)) { yv = v; y0 = p; y1 = q; }
    }
  }
  if (is_zero(yv)) yv = gen(identificateur("y"));
  *Yv_ = yv;
  const gen f = eval(w[0], 1, contextptr);
  if (!one_letter(vecteur(1, f), xv, Yv_)) return false;
  if (is_zero(xv)) xv = gen(identificateur("x"));
  *X_ = xv;
  see_trig(f);
  if (!(lo < hi)) { hi = wide() ? 360 : 6; lo = -hi; }
  if (!(y0 < y1)) { const float h = (hi - lo) * (GH - 1) / (UI_W - 1); y0 = -h / 2; y1 = h / 2; }
  fy0_ = y0; fy1_ = y1;
  if (!add_curve(f, 0, NAN)) return false;
  PS_ = (float *)malloc(NGRP * PSS_ * sizeof(float));
  PM_ = (int *)malloc(NGRP * PSS_ * sizeof(int));
  FS_ = (int *)malloc(5 * NFS * sizeof(int));
  return PS_ && PM_ && FS_;
}
// The functions of plot(f), plot([f,g]), plot(f,x=a..b) typed (or the Graph actions' input), and
// equations in x and y (plot(x^2+y^2=25), plot([x^2+y^2=25, y=x+1])); parametric and polar
// curves (plotparam, plotpolar); slope fields (plotfield, plotode): shown here. 0: not a plot,
// -1: one it cannot draw (other letters, too many curves, no memory)
int focus_graph_input(const char * in) {
  gen a;
  const int kind = call_args(in, "plot", a) || call_args(in, "plotfunc", a) ? 0 : call_args(in, "plotparam", a) ? 1 : call_args(in, "plotpolar", a) ? 2 :
    call_args(in, "plotfield", a) || call_args(in, "plotode", a) ? 3 : -1;
  if (kind < 0) return 0;
  static gen * xs, * ys;
  if (!xs) { xs = new gen; ys = new gen(identificateur("y")); }
  ang_ = angle_radian(contextptr) ? 1 : 0.0174532925f;
  focus_card_key = 0;
  trig_ = 0;
  KIND_ = kind; NC_ = 0; psw = 0; nfs_ = 0; PSS_ = kind == 3 ? 2 * SOLMAX : 2 * PSMAX;
  X_ = xs; Yv_ = 0;
  NF = NI = NGR = NR_ = dash_ = 0; rel_ = false;
  F_ = new gen[NMAX]; EQ_ = new gen[NGRP]; IM_ = new gen[NGRP];
  P_ = (prog *)calloc(NMAX, sizeof(prog)); IP_ = (prog *)calloc(NGRP, sizeof(prog));
  oom_soft = 1; // (no block that large: not drawn; malloc ended the app)
  FR = (frame *)calloc(1, sizeof(frame)); // (zeroed: a curve's domain ends (ne) are only found for functions; the last graph's were drawn again)
  oom_soft = 0;
  bool ok = P_ && IP_ && FR, eqs = false, ineq = false;
  float lo = 0, hi = 0;
  if (ok && kind == 3) { Yv_ = ys; ok = field_of(a, lo, hi); }
  else if (ok && kind) { gen t; ok = curves_of(a, t, lo, hi); }
  else if (ok) {
    gen fs, x;
    plot_args(a, fs, x, lo, hi);
    vecteur v = fs.type == _VECT ? *fs._VECTptr : vecteur(1, fs), rg;
    ok = (!v.empty() || DATN_) && v.size() <= NGRP; // (DeltaCE: plot([]) with data points: the points alone)
    for (unsigned i = 0; i < v.size() && ok; ++i) { // a function of one letter (the same), or an equation in x and y
      v[i] = eval(v[i], 1, contextptr);
      see_trig(v[i]);
      const bool gt = v[i].is_symb_of_sommet(at_superieur_strict), lt = v[i].is_symb_of_sommet(at_inferieur_strict);
      if (gt || lt || v[i].is_symb_of_sommet(at_superieur_egal) || v[i].is_symb_of_sommet(at_inferieur_egal)) {
        const gen l = v[i]._SYMBptr->feuille[0], r = v[i]._SYMBptr->feuille[1];
        if (gt || lt) dash_ |= 1 << i;
        RI_[rg.size()] = (unsigned char)i;
        rg.push_back(lt || v[i].is_symb_of_sommet(at_inferieur_egal) ? r - l : l - r);
        v[i] = symbolic(at_equal, makesequence(l, r));
      }
      eqs = eqs || v[i].is_symb_of_sommet(at_equal);
      ok = v[i].type != _VECT && v[i].type != _STRNG && !(v[i].type == _INT_ && v[i].subtype == _INT_BOOLEAN); // (5>=3: true, no curve)
    }
    if (ok && !one_letter(v, x, eqs ? ys : 0)) { ok = false; ineq = !rg.empty(); }
    if (is_zero(x)) x = gen(identificateur("x"));
    ok = ok && !(eqs && x == *ys);
    *xs = x; Yv_ = eqs ? ys : 0;
    if (ok && !rg.empty()) {
      RV_[4] = 0;
      ok = (RG_ = (prog *)calloc(rg.size(), sizeof(prog))) && (RR_ = (short *)calloc(UI_W / 4 * 8, sizeof(short)));
      for (; ok && NR_ < (int)rg.size(); ++NR_) ok = comp(RG_[NR_], eval(rg[NR_], 1, contextptr), 0);
    }
    if (ok && eqs) working(true); // (solving for y)
    for (unsigned i = 0; i < v.size() && ok; ++i, ++NGR) {
      if (v[i].is_symb_of_sommet(at_equal)) ok = add_eq(v[i]._SYMBptr->feuille[0], v[i]._SYMBptr->feuille[1], i);
      else { EQ_[i] = *ys - v[i]; ok = add_curve(v[i], i, NAN); }
    }
    if (eqs) working(false);
    if (!NF && !NI && !DATN_) ok = false; // (x^2 = -1: nothing to draw)
    if (ok && NI && !(IW_ = (imp *)calloc(1, sizeof(imp)))) ok = false;
    if (ok && NI == 1) { oom_soft = 1; IW_->C = (float *)malloc(CR * NC * sizeof(float)); oom_soft = 0; }
  }
  if (ok) {
    NK = -1; lev = 0;
    run(lo, hi, rel_, ang_ == 1 || !(trig_ || KIND_ == 2) ? "arrows move,  +  -  zoom" : "Angles in degrees");
  }
  kpt_clear();
  free(K_); K_ = 0;
  delete[] F_; F_ = 0; delete[] EQ_; EQ_ = 0; delete[] IM_; IM_ = 0;
  free(RG_); RG_ = 0; free(RR_); RR_ = 0; NR_ = 0;
  free(P_); P_ = 0; free(IP_); IP_ = 0; if (IW_) free(IW_->C);
  free(IW_); IW_ = 0;
  free(FR); FR = 0;
  free(DP_); DP_ = 0;
  delete[] DF_; DF_ = 0;
  free(PS_); PS_ = 0; free(PM_); PM_ = 0; free(FS_); FS_ = 0;
  if (Yv_) *ys = gen(identificateur("y")); // (a field's other letter)
  Yv_ = 0; KIND_ = 0;
  giac::ctrl_c = giac::interrupted = false; // (DeltaCE: clear, the key that left, read as a stop: what evaluates next would fail)
  return ok ? 1 : ineq ? -2 : -1;
}
