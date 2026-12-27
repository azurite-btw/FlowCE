// focus_menu.cc - the menus of the Focus interface (focus.h): F1-F5 and the math key open a page of
// templates or actions between the status bar and the key bar, in the look of the steps one at a time:
// its name in the gray strip at the top, its items between thin lines, blue only for the one selected.
// Repaints go through bands, so moving the selection never shows a blank frame.
#include <string.h>
#include <time.h>              // clock (before console.h: giac's first.h defines a clock macro)
#include "console.h"           // Console_*, Line[]; maps std to ustl
#include "focus.h"
#include "k_defs.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_fontdata.h"
#include "ui_math.h"
#include "mathedit.h"

extern "C" void GetKey(int * key); // k_csdk.c
const char * console_fkey_label(int layer, int k); // console.cc: an F-key's label (layer 0, 2nd, alpha)

// an item: a template (KhiCAS text, the caret moved back by `back` after insertion; empty
// arguments are drawn as boxes) or an action; pv: the preview when it differs from the template
struct fm_item { const char * text; signed char back; const char * pv; const char * label; const char * hint; char act; };
// kind: 0 a list (number, preview, label), 1 a grid of previews, 2 a grid of cards (a large
// preview over its label); wide: the last item is a bar across the card under the grid (its
// preview, label and hint in a row: the steps build's Applications)
struct fm_menu { char grid, cols; short n; const fm_item * items; char wide; };

static const fm_item m_alg[] = { // (each example of what it takes or gives over its name)
  {"solve(,x)", 3, "x^2=4", "Solve for x", 0, 0},
  {"solve([,],[x,y])", 9, "x+y=3,x-y=1", "Solve a system", 0, 0}, // (DeltaCE: its steps, elimination)
  {"solve(>,x)", 4, "x^2>4", "Inequality", 0, 0},
  {"factor()", 1, "x(x+1)", "Factor", 0, 0},
  {"expand()", 1, "x^2+x", "Expand", 0, 0},
  {"simplify()", 1, "sqrt(8)", "Simplify", 0, 0},
  {"partfrac()", 1, "1/x-1/(x+1)", "Partial fractions", 0, 0},
  {"subst(,x=)", 4, "f(3)=6", "Value at x", 0, FA_VALUE}, // (DeltaCE; a fraction is the / key)
  {"csolve()", 1, "x^2=-4", "Complex solutions", 0, 0},
  {0, 0, "cases(x^2,x<0,x,x>0)", "Applications", "piecewise, inverse, square, line", FA_AAPPS},
};
static const fm_item m_aapps[] = { // the algebra menu's applications
  {"cases(,,,)", 4, "cases(x^2,x<0,x+1,x>0)", "Piecewise function", 0, FA_PW}, // (value, condition, ...: answer.cc)
  {0, 0, "(f∘g)(x)", "Combine functions", 0, FA_CB},
  {0, 0, "(f(x+h)-f(x))/h", "Difference quotient", 0, FA_DQ},
  {0, 0, "f^(-1)(x)", "Inverse function", 0, FA_IV},
  {0, 0, "(x+3)^2-4", "Complete square", 0, FA_SQ},
  {0, 0, "y=m*x+b", "Line, two points", 0, FA_LN},
};
static const fm_item m_calc[] = {
  {"integrate(,x)", 3, 0, "Antiderivative", 0, 0},
  {"integrate(,x,,)", 5, 0, "Definite integral", 0, 0},
  {"diff(,x)", 3, 0, "Derivative", 0, 0},
  {"limit(,x,)", 4, 0, "Limit", 0, 0},
  {"sum(,k,,)", 5, 0, "Sum or series", 0, 0},
  {"series(,x,0,5)", 7, 0, "Taylor series", 0, 0},
  {"implicitdiff(,x,y)", 5, "(dy)/(dx)", "Implicit dy/dx", 0, 0}, // (DeltaCE: kmisc.cc, steps.cc)
  {"analyze()", 1, "f(x)", "Analyze: max, min", 0, 0}, // (DeltaCE: analyze.cc, the report on the steps' page)
#ifdef WITH_DESOLVE // (the differential equations' pack)
  {"desolve(diff(y,x)=,x,y)", 5, "diff(y,x)=f", "Diff. equation", 0, 0},
#elif defined FLOWCE_SERIES // (without it: the Taylor series in summation notation, steps.cc ksigma)
  {"series(,x,0,inf)", 9, 0, "Taylor series (sum)", 0, 0}, // (the caret in f)
#else
  {"limit(,n,inf)", 7, 0, "Limit at infinity", 0, 0},
#endif
  {0, 0, "integrate(f-g,x,a,b)", "Applications", "area, volume, tangent line, more", FA_APPS},
};
#ifdef FLOWCE_VECTORS
// the vectors' card (3.0's vectors pack, opened from "more"): r(t) in t, u x v, u.v, |u|, proj, scal, the
// angle; across it, the vectors' word problems, each its form (the steps' calls, steps_m3.inc)
static const fm_item m_vec[] = {
  {"integrate(,t)", 3, 0, "Antiderivative", 0, 0},
  {"integrate(,t,,)", 5, 0, "Definite integral", 0, 0},
  {"diff(,t)", 3, 0, "Derivative", 0, 0},
  {"\xc3\x97", 0, "u\xc3\x97v", "Cross product", 0, 0},
  {"\xc2\xb7", 0, "u\xc2\xb7v", "Dot product", 0, 0},
  {"abs()", 1, "abs(u)", "Magnitude", 0, 0},
  {"proj_()", 1, "proj_v u", "Projection", 0, 0}, // (the subscript box, then u after it: two boxes needed two right arrows)
  {"scal_()", 1, "scal_v u", "Scalar projection", 0, 0},
  {"angle(,)", 2, "\xce\xb8", "Angle of u and v", 0, 0},
  {0, 0, "u=P+N", "Vectors, lines, curves", "u = P + N, lines, tangent lines, arc length", FA_VAPPS},
};
#endif
// the calculus card's applications (steps.cc): each card shows its integral; a, b left empty: where
// the curves meet
#ifdef FLOWCE_VECTORS // (the vectors' word problems, each its form; the steps' calls, steps_m3.inc)
static const fm_item m_vapps[] = {
  {0, 0, "u=P+N", "Split u = P + N along v", 0, 0},
  {0, 0, "L_1,L_2", "Two lines: parallel, meet, skew", 0, 0},
  {0, 0, "l(t)", "Tangent line to r(t)", 0, 0},
  {0, 0, "s", "Arc length of r(t)", 0, 0},
  {0, 0, "p(s)", "Arclength parameterization", 0, 0},
  {0, 0, "r(t)", "r(t) from r'(t) and r(t0)", 0, 0},
  {0, 0, "t", "Where r(t) meets a surface", 0, 0},
  {0, 0, "r(t)=P", "Is the point on r(t)?", 0, 0},
  {0, 0, "PQ", "Line through two points", 0, 0},
  {0, 0, "x=t", "Parameterize a line or curve", 0, 0},
  {0, 0, "dom", "Domain of r(t)", 0, 0},
};
#endif
static const fm_item m_apps[] = { // (each opens its form: app_form)
  {0, 0, "integrate(f-g,x,a,b)", "Area of a region", 0, 0},
  {0, 0, "pi*integrate(R^2-r^2,x,a,b)", "Disks / washers", 0, 0},
  {0, 0, "2*pi*integrate(r*h,x,a,b)", "Shells", 0, 0},
  {0, 0, "integrate(sqrt(1+(dy/dx)^2),x,a,b)", "Arc length", 0, 0},
  {0, 0, "integrate(2*pi*r,s)", "Surface area", 0, 0},
  {0, 0, "1/(b-a)*integrate(f,x,a,b)", "Average value", 0, 0},
  {0, 0, "y-f(a)=f'(a)*(x-a)", "Tangent line", 0, 0},
};
static const fm_item m_trig[] = {
  {"sin()", 1, 0, 0, 0, 0}, {"cos()", 1, 0, 0, 0, 0}, {"tan()", 1, 0, 0, 0, 0},
  {"asin()", 1, 0, 0, 0, 0}, {"acos()", 1, 0, 0, 0, 0}, {"atan()", 1, 0, 0, 0, 0},
  {"sec()", 1, 0, 0, 0, 0}, {"csc()", 1, 0, 0, 0, 0}, {"cot()", 1, 0, 0, 0, 0},
  {"sinh()", 1, 0, 0, 0, 0}, {"cosh()", 1, 0, 0, 0, 0}, {"tanh()", 1, 0, 0, 0, 0},
};
static const fm_item m_sym[] = { // what the keypad has no key for, or hides behind 2nd/alpha
  {"pi", 0, 0, 0, 0, 0}, {"e", 0, 0, 0, 0, 0}, {"oo", 0, 0, 0, 0, 0}, {"theta", 0, 0, 0, 0, 0},
  {"sqrt()", 1, 0, 0, 0, 0}, {"surd(,)", 2, 0, 0, 0, 0}, {"abs()", 1, 0, 0, 0, 0}, {"!", 0, "n!", 0, 0, 0},
  // the prime: y'=2y in desolve, f'(x) of a defined f (no key has it; in place of ^(), the ^ key)
  {"'", 0, "y'", 0, 0, 0}, {"exp()", 1, 0, 0, 0, 0}, {"ln()", 1, 0, 0, 0, 0}, {"()/()", 4, 0, 0, 0, 0},
  {"=", 0, 0, 0, 0, 0}, {"<=", 0, 0, 0, 0, 0}, {">=", 0, 0, 0, 0, 0}, {"!=", 0, 0, 0, 0, 0},
  {"<", 0, 0, 0, 0, 0}, {">", 0, 0, 0, 0, 0}, {"∘", 0, "f∘g", 0, 0, 0},
};
static const fm_item m_more[] = {
  {0, 0, 0, "Graph", "line or answer", FA_GRAPH},
  {0, 0, 0, "All commands", "search", FA_CATALOG},
  {0, 0, 0, "Themes", "colors", FA_THEME},
  {0, 0, 0, "Other plots", "polar, parametric, fields", FA_PLOT},
#ifdef FLOWCE_VECTORS
  {0, 0, 0, "Vectors", "dot, cross, lines, curves", FA_VEC},
#endif
#if defined WITH_STATS // (the statistics pack)
  {0, 0, 0, "Statistics", "data, fits", FA_STATS}, // (DeltaCE: focus_stats.cc)
  {0, 0, 0, "Probability", "curves, tests", FA_PROB}, // (DeltaCE: focus_stats.cc)
#endif
  {0, 0, 0, "File", "save, load", FA_FILE},
  {0, 0, 0, "Matrices", "det, inverse, row reduce", FA_MATRIX},
  {0, 0, 0, "Quit", "or 2nd mode", FA_QUIT},
};
static const fm_item m_math[] = {
  {"()/()", 4, 0, 0, 0, 0}, {"sqrt()", 1, 0, 0, 0, 0}, {"abs()", 1, 0, 0, 0, 0},
  {"integrate(,x)", 3, 0, 0, 0, 0}, {"integrate(,x,,)", 5, 0, 0, 0, 0}, {"diff(,x)", 3, 0, 0, 0, 0},
  {"limit(,x,)", 4, 0, 0, 0, 0}, {"sum(,k,,)", 5, 0, 0, 0, 0}, {"^()", 1, 0, 0, 0, 0},
  // the 0 key: log with a base, the caret in the base first (the TI's logBASE); the n-th root, e^
  {"logb(,)", 1, 0, 0, 0, 0}, {"surd(,)", 2, 0, 0, 0, 0}, {"exp()", 1, 0, 0, 0, 0},
};
#define N(a) (char)(sizeof(a) / sizeof(a[0]))
static const fm_menu M_APPS = {2, 3, N(m_apps), m_apps}, M_AAPPS = {2, 3, N(m_aapps), m_aapps};
#ifdef FLOWCE_VECTORS
static const fm_menu M_VEC = {2, 3, N(m_vec), m_vec, 1}; // (three by three, its forms across: the 0 key)
static const fm_menu M_VAPPS = {0, 1, N(m_vapps), m_vapps}; // (a list, each its form)
#endif
#define CALC_MENU {2, 3, N(m_calc), m_calc, 1}
static const fm_menu MENUS[6] = { // F1 F2 F3 F4 F5 math
  {2, 3, N(m_alg), m_alg, 1}, CALC_MENU, {1, 3, N(m_trig), m_trig},
  {1, 4, N(m_sym), m_sym}, {0, 1, N(m_more), m_more}, {1, 3, N(m_math), m_math},
};
#undef N

enum { RH = 29, CH2 = 60, BH = 34, ST = FOCUS_SB, SBOT = UI_H - FOCUS_MB, // BH: a wide item's bar
       PT = ST + 24, X0 = 14, X1 = UI_W - 14 }; // the page under its strip; its lines' and texts' ends
static int cw, ch;             // a grid's cells
static int part, pw;           // the items of its last row when that is not full, each so wide: they fill it (0: full)
// a list with formulas (the algebra menu, the fits, the graph's points): its rows taller (a fraction, d/dx)
static int formulas(const fm_menu & m) { for (int k = 0; k < m.n; ++k) if (m.items[k].text) return 1; return 0; }
static const char * title;     // the page's name
static int top, vis = 99, rh = RH; // a list: the first row shown, the rows shown, their height
static int named(const fm_item & it) { return it.text && it.label && it.pv && it.pv != it.text; } // (its words first, pv an example)
static int flags_of(const fm_item & it) { return !it.pv ? MI_F_CALLBOX : named(it) && strchr(it.pv, ',') ? MI_F_TIDY | MI_F_SYSTEM : MI_F_IMPLDOT; }
static int rh_need; // (prepare) the rows a list's formulas need, at one size
// rmin: a list's rows at least so tall (its formulas'), fewer of them shown when it scrolls
static void geometry(const fm_menu & m, int rmin = 0) {
  if (m.grid) {
    const int rows = (m.n - m.wide + m.cols - 1) / m.cols; // (without the bar)
    cw = (X1 - X0) / m.cols;
    part = (m.n - m.wide) % m.cols;
    pw = part ? (X1 - X0) / part : cw;
    ch = (SBOT - PT - (m.wide ? BH : 0)) / rows;
  } else { // (a long list: vis rows, scrolled; the rows lower when they do not fit)
    const int r0 = rmin > RH ? rmin : RH;
    int rows = m.n < vis ? m.n : vis;
    if (rows * r0 > SBOT - PT) {
      if (rmin && vis < 99) rows = vis = (SBOT - PT) / r0;
      rh = (SBOT - PT) / rows;
    } else rh = r0;
  }
}

// the box of item k (screen coordinates)
static void item_box(const fm_menu & m, int k, int & x, int & y, int & w, int & h) {
  if (m.grid && m.wide && k == m.n - 1) { x = 0; y = SBOT - BH; w = UI_W; h = BH; }
  else if (m.grid) { // (additions: a division is a slow helper call, and every band asks for every item)
    x = X0; y = PT; w = k >= m.n - m.wide - part ? pw : cw; h = ch;
    for (; k >= m.cols; k -= m.cols) y += h;
    for (; k > 0; --k) x += w;
  }
  else { x = 0; y = PT + (k - top) * rh; w = m.n > vis ? UI_W - 6 : UI_W; h = rh; }
}

// a list row's width for its formula: from after the digit to its label, apart
static int lroom(const fm_menu & m, int k) {
  const fm_item & it = m.items[k];
  const int w = X1 - 54 - (it.label ? ui_text_width(&ui_tr10, it.label, -1) : 0);
  return w > 40 ? w : 40;
}
// the previews of the open menu, laid out once (empty arguments drawn as boxes); PLV: their levels
// (a list's items: 60 at most; 16 overran into the next variables with the graph's points)
static mi_layout * PL;
static signed char PLV[60];
// The fixed menus' previews (the F-keys' cards, the applications'), kept once laid out: laying them
// out again took a third of the calculus card's opening. Given back when the heap runs out.
struct kept { mi_layout * L; short h; signed char lv[20]; };
enum { NKEPT = 10 }; // (the six tabs' cards; the applications', the vectors' card, its forms, algebra's applications)
static kept * KP[NKEPT];
static void drop_pl() { // PL let go (kept ones stay)
  for (int c = 0; c < NKEPT; ++c) if (PL && KP[c] && PL == KP[c]->L) { PL = 0; return; }
  delete[] PL;
  PL = 0;
}
int steps_release(); // steps.cc: the steps' templates kept parsed
extern "C" int focus_menu_release(void) { // (allocator_custom.c) the kept previews not in use
  int r = 0;
  for (int c = 0; c < NKEPT; ++c)
    if (KP[c] && KP[c]->L != PL) { delete[] KP[c]->L; delete KP[c]; KP[c] = 0; r = 1; }
  r |= steps_release();
  return r;
}
static void prepare(const fm_menu & m);
static void prepare_kept(const fm_menu & m, int c) { // menu c's previews: kept, or laid out and kept
  kept * k = KP[c];
  const short h = (short)(m.grid ? 0 : rh); // (a list's previews fit its rows; a grid's, its cells)
  if (k && k->h == h) { drop_pl(); PL = k->L; memcpy(PLV, k->lv, sizeof k->lv); return; }
  if (k) { if (PL == k->L) PL = 0; delete[] k->L; delete k; KP[c] = 0; }
  prepare(m);
  if (m.n > (int)sizeof k->lv || !PL || !(k = new kept)) return;
  k->L = PL; k->h = h; memcpy(k->lv, PLV, sizeof k->lv);
  KP[c] = k;
}
static void prepare(const fm_menu & m) {
  drop_pl();
  PL = new mi_layout[m.n];
  for (int k = 0; k < m.n; ++k) {
    const fm_item & it = m.items[k];
    const char * t = it.pv ? it.pv : it.text;
    PLV[k] = -1;
    if (!t) continue;
    if (!m.grid && !it.text) { // a list's symbol column: text, but the curves' list's formulas
#ifdef FLOWCE_VECTORS
      if (m.items == m_vapps) PLV[k] = (signed char)ui_math_fit(t, strlen(t), -1, 4, 56, rh - 2, MI_F_IMPLDOT, PL[k]);
#endif
      continue;
    }
    // (a card's formula, its pv: products without dots, 2 pi r h; a template: boxes in its calls;
    // the bar's preview at its left)
    const int fl = flags_of(it);
    key_latch(); // (the calculus card takes half a second: a key pressed meanwhile is kept)
    if (m.grid && m.wide && k == m.n - 1) PLV[k] = (signed char)ui_math_fit(t, strlen(t), -1, 3, 64, BH - 10, fl, PL[k]);
    else if (m.grid == 2) PLV[k] = (signed char)ui_math_fit(t, strlen(t), -1, 3, (k < m.n - m.wide - part ? cw : pw) - 10, (ch > CH2 ? CH2 : ch) - 26, fl, PL[k]);
    else if (m.grid) PLV[k] = (signed char)ui_math_fit(t, strlen(t), -1, 3, cw - 10, ch - 10, MI_F_CALLBOX, PL[k]);
    else PLV[k] = (signed char)ui_math_fit(t, strlen(t), -1, 4, lroom(m, k), 200, fl, PL[k]); // (its width)
  }
  if (m.grid) return;
  // a list's formulas one size: the smallest any needs for its width (12 px at least: smaller
  // ones alone); rh_need: the rows as tall as the tallest at that size (focus_card_list makes
  // them so); in shorter rows, the tall ones smaller
  int lv = 0, hm;
  for (int k = 0; k < m.n; ++k) if (PLV[k] > lv && PLV[k] <= 6) lv = PLV[k];
  for (int pass = 0; pass < 2; ++pass)
    for (;;) { // (pass 0: the size; a size smaller when the tallest needs more than 40 px: 4 rows shown)
      hm = 0;
      for (int k = 0; k < m.n; ++k) {
        if (PLV[k] < 0) continue;
        const fm_item & it = m.items[k];
        const char * t = it.pv ? it.pv : it.text;
        if (pass ? PL[k].asc + PL[k].desc > rh - 6 : PLV[k] < lv)
          PLV[k] = (signed char)ui_math_fit(t, strlen(t), -1, pass ? PLV[k] : lv, lroom(m, k), pass ? rh - 6 : 200, flags_of(it), PL[k]);
        if (PL[k].asc + PL[k].desc > hm) hm = PL[k].asc + PL[k].desc;
      }
      if (!pass) rh_need = hm + 8;
      if (pass || hm <= 40 || lv >= 6) break;
      ++lv;
    }
}
// then their signs made of lines (ui_shape), a preview a time: drawn in the strip, not shown, they are kept
static void warm_shapes(int nw) {
  static unsigned char c, k; // the next preview
  for (; c < nw; ++c, k = 0) {
    const fm_menu & m = c < 6 ? MENUS[c] : M_APPS;
    const kept * q = KP[c];
    if (!q) continue;
    for (; k < m.n; ++k) {
      const mi_layout & L = q->L[k];
      int has = 0;
      if (q->lv[k] >= 0)
        for (unsigned j = 0; j < L.ops.size(); ++j) has |= L.ops[j].code == MI_SQRT;
      if (!has) continue;
      if (ui_band_open(64) < 64) return;
      const char * t = m.items[k].pv ? m.items[k].pv : m.items[k].text;
      ui_band_begin(ST, ST + 64);
      ui_fill(0, ST, UI_W, 64, ui_col(1, UC_BG));
      PL = q->L; // (in use: not given back if the drawing runs out of memory)
      ui_math_draw(L, t, q->lv[k], 20, ST + 4 + L.asc, 1, UC_INK, UC_BG, UC_SUB);
      PL = 0;
      ui_band_drop();
      ++k;
      return;
    }
  }
}
// getkey at the console, idle (no card open): the next fixed menu's previews laid out and kept, so
// even its first opening is quick (laying them out was a third of the calculus card's 0.46 s); a key
// pressed meanwhile is kept (prepare latches keys) and read right after
enum { NW = 7 };
static bool warm_menu() { // false: all done, or the heap short (the screen's strip would go)
  static signed char next;
  while (next < NW && KP[next]) ++next;
  if (next >= NW || (int)(size_t)malloc(0xffffff) < 40 * 1024) return false;
  const int c = next++;
  const fm_menu & m = c < 6 ? MENUS[c] : M_APPS;
  geometry(m);
  prepare_kept(m, c);
  drop_pl();
  return true;
}
extern "C" void focus_warm(void) { // (the menus before the history's older entries: opened first, right after the start)
  static unsigned char calls;
  if (focus_peek_warm() || focus_forms_warm() || warm_menu()) return;
  if ((++calls & 7) || focus_hist_warm()) return; // (every 0.32 s: an entry takes up to 0.13 s, every 40 ms quick presses were lost)
  if (KP[NW - 1]) warm_shapes(NW);
}
// item k's preview, centered vertically at ymid; centered in w if center, else from x
static void preview(int k, const char * t, int x, int ymid, int w, int ink, int bg, int center) {
  if (PLV[k] < 0) return;
  const mi_layout & L = PL[k];
  int xx = center ? x + (w - L.width) / 2 : x, base = ymid - (L.asc + L.desc) / 2 + L.asc;
  ui_math_draw(L, t, PLV[k], xx, base, 1, ink, bg, ink == UC_ACC ? UC_ACC : UC_SUB); // (its boxes blue only when selected)
}

// a list's symbol (==, %, and): large and crisp in the math face when it has the glyphs (words and
// # %: bold UI text), its ink centered at (cx, cy)
static void sym_text(const char * s, int cx, int cy, int fg, int bg) {
  const ui_face * f = &ui_mu17;
  for (const char * p = s; *p; ++p)
    if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p != ' ' && !ui_glyph_of(f, (unsigned char)*p))) { f = &ui_tb12; break; }
  int t = 99, b = -99;
  for (const char * p = s; *p; ++p) {
    const ui_glyph * g = ui_glyph_of(f, (unsigned char)*p);
    if (g && g->h) { if (g->oy < t) t = g->oy; if (g->oy + g->h > b) b = g->oy + g->h; }
  }
  if (t > b) return;
  ui_draw_text(f, s, -1, cx - ui_text_width(f, s, -1) / 2, cy - (t + b) / 2, ui_ramp(1, fg, bg), 0);
}

static __attribute__((noinline)) void paint_item(const fm_menu & m, int k, int sel) {
  const fm_item & it = m.items[k];
  int x, y, w, h;
  item_box(m, k, x, y, w, h);
  const int on = k == sel, bg = UC_BG, fg = on ? UC_ACC : UC_INK, sub = on ? UC_ACC : UC_SUB;
  const int bar = m.grid && m.wide && k == m.n - 1, line = ui_col(1, UC_LINE);
  const char * const t = it.pv ? it.pv : it.text;
  ui_clip(x, y, x + w, y + h);
  ui_fill(x, y, w, h, ui_col(1, UC_BG));
  // the thin lines: under a row (not under the last, on the key bar), over a grid's bar
  if (!m.grid && y + h < SBOT - 6) ui_fill(X0, y + h - 1, X1 - X0, 1, line);
  if (bar) ui_fill(X0, y, X1 - X0, 1, line);
  if (m.grid && !bar) { // a cell: the grid's lines at its right and under it, none along the page's edges
    const int c = (x - X0) / w, last = k - c + m.cols >= m.n - m.wide, more = c < (last && part ? part : m.cols) - 1;
    if (more) ui_fill(x + w - 1, y, 1, h - (last ? 4 : 0), line);
    if (!last) ui_fill(x, y + h - 1, (more ? x + w : X1) - x, 1, line);
  }
  if (bar) { // the bar: its preview, the label over the hint, a chevron
    preview(k, t, X0, y + h / 2, 64, fg, bg, 0);
    ui_draw_text(&ui_tr12, it.label, -1, 88, y + 15, ui_ramp(1, fg, bg), 0);
    if (it.hint) ui_draw_text(&ui_tr10, it.hint, -1, 88, y + 28, ui_ramp(1, UC_SUB, bg), 0);
    for (int i = 0; i < 4; ++i) ui_fill(X1 - 4 + 3 - i, y + h / 2 - i, 1, 2 * i + 1, ui_col(1, sub));
  }
  else if (m.grid == 2) { // a cell: the preview, its label under it (a label alone: centered)
    const int alone = PLV[k] < 0;
    if (h > CH2) { y += (h - CH2) / 2; h = CH2; } // (two rows on the page: the pair stays together)
    preview(k, t, x + 4, y + (h - 18) / 2, w - 8, fg, bg, 1);
    if (it.label) {
      const ui_face * f = alone ? &ui_tr12 : &ui_tr10;
      ui_draw_text(f, it.label, -1, x + (w - ui_text_width(f, it.label, -1)) / 2, alone ? y + h / 2 + 4 : y + h - (h < 54 ? 7 : 9), ui_ramp(1, alone ? fg : sub, bg), 0);
    }
  }
  else if (m.grid) preview(k, t, x + 4, y + h / 2, w - 8, fg, bg, 1);
  else { // a row: its digit, its words, a hint or an example at the right; a formula: its label at the right
    const int b = y + h / 2 + 4, xr = w == UI_W ? X1 : w - 8;
    if (k < 10) { const char num[2] = {(char)(k < 9 ? '1' + k : '0'), 0}; ui_draw_text(&ui_tr10, num, -1, X0, b, ui_ramp(1, sub, bg), 0); }
    int lx = X0 + 20;
    if (it.text && !named(it)) {
      if (it.label) ui_draw_text(&ui_tr10, it.label, -1, xr - ui_text_width(&ui_tr10, it.label, -1), b, ui_ramp(1, UC_SUB, bg), 0);
      ui_clip(x, y, lx + lroom(m, k), y + h);
      preview(k, t, lx, y + h / 2, 0, fg, bg, 0);
      ui_noclip();
      return;
    }
    if (named(it)) preview(k, t, xr - (PLV[k] < 0 ? 0 : PL[k].width), y + h / 2, 0, UC_SUB, bg, 0);
    else if (it.pv) { if (PLV[k] >= 0) preview(k, t, lx - 4, y + h / 2, 56, fg, bg, 1); else sym_text(it.pv, lx + 20, y + h / 2, fg, bg); lx += PLV[k] >= 0 ? 60 : 50; } // the symbol column
    ui_draw_text(&ui_tr12, it.label, -1, lx, b, ui_ramp(1, fg, bg), 0);
    if (it.hint) ui_draw_text(&ui_tr10, it.hint, -1, xr - ui_text_width(&ui_tr10, it.hint, -1), b, ui_ramp(1, UC_SUB, bg), 0);
  }
  ui_noclip();
}

// the page's ground and its strip, the name t in it (a key's word: its first letter made large)
static void page_bg(const char * t) {
  ui_fill(0, PT, UI_W, SBOT - PT, ui_col(1, UC_BG));
  ui_strip(ST, PT - ST, 1);
  char b[40];
  while (*t == ' ') ++t;
  strncpy(b, t, 39); b[39] = 0;
  if (b[0] >= 'a' && b[0] <= 'z') b[0] -= 32;
  ui_draw_text(&ui_tr12, b, -1, (UI_W - ui_text_width(&ui_tr12, b, -1)) / 2, ST + 14, ui_ramp(1, UC_INK, UC_BG), 0);
}
// a band's end at an item's edge, the last one up to e (an item split between two bands was
// painted twice), else e
static int snap(const fm_menu & m, int b, int e) {
  int best = 0;
  for (int k = 0; k < m.n; ++k) {
    if (!m.grid && (k < top || k >= top + vis)) continue;
    int x, y, w, h;
    item_box(m, k, x, y, w, h);
    if (y > b + 8 && y <= e && y > best) best = y;
    if (y + h > b + 8 && y + h <= e && y + h > best) best = y + h;
  }
  return best ? best : e;
}
static int only = -1; // (paint_rows, not all) with sel, the only items painted (-1: every one)
static char over; // another menu's page is on the screen as this one opens (its key in an open menu)
// paints rows [y0, y1) of the page. all: it opens; 0 when a key that closes it came meanwhile (the
// rest is not painted)
static int paint_rows(const fm_menu & m, int y0, int y1, int sel, int all) {
  int stop = 0;
  const int rows = ui_band_open(48);
  for (int b = y0, e; b < y1 && !stop; b = e) {
    e = rows && b + rows < y1 ? snap(m, b, b + rows) : y1;
    if (rows) { ui_band_begin(b, e); if (!all) ui_band_load(); }
    else ui_clip(0, b, UI_W, e);
    if (all) page_bg(title);
    for (int k = 0; k < m.n && !stop; ++k) { // the items this band touches
      if (!m.grid && (k < top || k >= top + vis)) continue; // scrolled out of a long list
      if (only >= 0 && k != only && k != sel) continue;
      int x, y, w, h;
      item_box(m, k, x, y, w, h);
      if (y < e && y + h > b) { paint_item(m, k, sel); stop = key_closes_card(m.n) && all && !over; }
    }
    if (!m.grid && m.n > vis) { // a long list's scroll bar
      const int th = vis * rh - 8, tx = UI_W - 5;
      if (rows) ui_noclip(); else ui_clip(0, b, UI_W, e);
      ui_fill(tx, PT + 4, 2, th, ui_col(1, UC_LINE));
      ui_fill(tx, PT + 4 + th * top / m.n, 2, th * vis / m.n, ui_col(1, UC_SUB));
    }
    if (rows) ui_band_end();
  }
  ui_noclip();
  return !stop;
}

// the selection moved from item old to sel: both in one band when it holds them (two were lit for a
// few frames), else the old one first
static void repaint_sel(const fm_menu & m, int old, int sel) {
  int x, y, w, h, x2, y2, w2, h2;
  item_box(m, old, x, y, w, h);
  item_box(m, sel, x2, y2, w2, h2);
  const int a = y < y2 ? y : y2, b = y + h > y2 + h2 ? y + h : y2 + h2;
  only = old;
  if (b - a <= ui_band_open(48)) paint_rows(m, a, b, sel, 0);
  else {
    paint_rows(m, y, y + h, sel, 0);
    paint_rows(m, y2, y2 + h2, sel, 0);
  }
  only = -1;
}

static void tab_text(int i, const char * w);
// opens page m (its geometry set) over the stage, tab col of the bar drawn open (layer 0: its
// word; 2nd, alpha: its label)
static const char * tab_word_; // (DeltaCE) the open tab's word instead of the console's (the graph's menus)
static void open_tab(int col, int layer) {
  const int band = ui_band_open(32) >= 32;
  if (band) { ui_band_begin(SBOT, UI_H); ui_band_load(); }
  if (tab_word_) tab_text(col, tab_word_);
  else if (!layer) focus_tab(col, 1, 1);
  else tab_text(col, console_fkey_label(layer, col));
  ui_noclip();
  if (band) ui_band_end();
}
static void open_page(const fm_menu & m, int col, int layer, int sel) {
  const int whole = paint_rows(m, ST, SBOT, sel, 1);
  if (over) focus_bar_redraw(); // (that menu's tab)
  over = 0;
  if (whole && col < 5) open_tab(col, layer);
  ui_band_close();
}
// closes the page: the stage is repainted (repaint) unless a view owns the screen (the graph redraws
// itself); bar0: the bar's plain layer
static char af_nest; // a menu opened from an application's form: it repaints itself
static void close_page(int bar0, int repaint) {
  drop_pl();
  if (af_nest || focus_view || !repaint) return;
  focus_repaint(ST, SBOT);
  if (bar0) focus_bar_reset();
  else focus_bar_redraw();
}
static int cur; // the open menu (focus_popover's id, focus_fmenu's index): its own key closes it
// the menu keys (1: not one): F1-F5 and math switch popovers (-2 - id), 2nd/alpha F-keys switch
// KhiCAS's menus (-2 - index), a plain F-key closes those
static int fk_pop(int k) {
  int nk = k == KEY_CTRL_SYMB ? 5 : (k >= KEY_CTRL_F1 && k <= KEY_CTRL_F5) ? k - KEY_CTRL_F1 : -1;
  return nk < 0 ? 1 : nk == cur ? -1 : -2 - nk;
}
int focus_card_key; // focus_card_list closed by another tab's key: that key (the graph opens it)
static int fk_tab(int k) {
  if (k < KEY_CTRL_F1 || k > KEY_CTRL_F5) return 1;
  if (k - KEY_CTRL_F1 != cur) focus_card_key = k;
  return -1;
}
static int fk_kh(int k) {
  int j = k >= KEY_CTRL_F1 && k <= KEY_CTRL_F6 ? k - KEY_CTRL_F1 : k >= KEY_CTRL_F7 && k <= KEY_CTRL_F20 ? k - KEY_CTRL_F7 + 6 : -1;
  return j < 0 ? 1 : (j == cur || j < 5) ? -1 : -2 - j;
}
// the keys of an open card: arrows, 1-9 and EXE pick (the item, >= 0), EXIT/AC cancel (-1); fk:
// the menu keys; a long list scrolls. The arrows wrap around, as in the TI's menus: in a grid,
// left of the first item of a row is its last one (right: the reverse), up from the top row is
// the bottom of the column (down: the reverse); in a list, up from the top is the bottom. A wide
// item's bar is a row of its own under the grid: up and down come back to the column they left.
static int run_sel; // run_keys: the item selected when a key of fk ended it
static int run_keys(const fm_menu & m, int sel, int (*fk)(int)) {
  static int wcol = 1; // the column the bar was entered from
  for (;;) {
    int k;
    GetKey(&k);
    if (k == KEY_CTRL_SHIFT || k == KEY_CTRL_ALPHA) continue;
    if (k == KEY_CTRL_EXIT || k == KEY_CTRL_AC) return -1;
    int f = fk ? fk(k) : 1, n = m.n, c = m.grid ? m.cols : 1, ns = sel;
    if (f != 1) { run_sel = sel; return f; }
    if (m.grid && m.wide && sel == n - 1) { // the bar: left and right stay
      const int gn = n - 1, col = wcol < c ? wcol : 0, last = (gn - 1) / c * c + col;
      if (k == KEY_CTRL_UP) ns = last < gn ? last : gn - 1;
      if (k == KEY_CTRL_DOWN) ns = col < gn ? col : 0;
    }
    else if (m.grid) {
      const int gn = n - m.wide, r0 = sel - sel % c, r1 = r0 + c - 1 < gn - 1 ? r0 + c - 1 : gn - 1; // the row
      if (k == KEY_CTRL_LEFT) ns = sel > r0 ? sel - 1 : r1;
      if (k == KEY_CTRL_RIGHT) ns = sel < r1 ? sel + 1 : r0;
      if (k == KEY_CTRL_UP) ns = sel >= c ? sel - c : m.wide ? n - 1 : sel + (gn - 1 - sel) / c * c;
      if (k == KEY_CTRL_DOWN) ns = sel + c < gn ? sel + c : r1 < gn - 1 ? gn - 1 : // (a last row of fewer, wider cells)
        m.wide ? n - 1 : sel % c;
      if (ns == n - 1 && m.wide) wcol = sel % c;
    } else {
      if (k == KEY_CTRL_UP) ns = sel > 0 ? sel - 1 : n - 1;
      if (k == KEY_CTRL_DOWN) ns = sel < n - 1 ? sel + 1 : 0;
      if (k == KEY_CTRL_LEFT && n > vis) ns = sel > vis ? sel - vis : 0; // (a page)
      if (k == KEY_CTRL_RIGHT && n > vis) ns = sel + vis < n ? sel + vis : n - 1;
    }
    if (k >= KEY_CHAR_1 && k <= KEY_CHAR_9 && k < KEY_CHAR_1 + n) return k - KEY_CHAR_1; // not = < > (past 9)
    if (k == KEY_CHAR_0 && m.wide) return n - 1; // (the bar: the steps build's Applications)
    if (k == KEY_CHAR_0 && n >= 10) return 9; // (0 is the tenth, as on the OS: the math card's log base)
    if (k == KEY_CTRL_EXE || k == KEY_CTRL_OK) return sel;
    if (ns != sel) {
      int old = sel, nt = ns < top ? ns : ns >= top + vis ? ns - vis + 1 : top;
      sel = ns;
      if (nt != top) { // a long list scrolled: all its rows
        top = nt;
        paint_rows(m, PT, PT + vis * rh, sel, 0);
      } else {
        repaint_sel(m, old, sel);
      }
      ui_band_close();
    }
  }
}

// a list under a title: KhiCAS's own menus (doMenu: config, variables,
// file...) and confirmations. A long list scrolls. Returns the item chosen, -1 if cancelled.
static int list_card(const char * t, const char * const * labels, int n, int sel, const char * const * hints, const char * const * syms, int (*fk)(int));
int focus_list(const char * t, const char * const * labels, int n, int sel, const char * const * hints, const char * const * syms) {
  return list_card(t, labels, n, sel, hints, syms, 0);
}
static int list_card(const char * t, const char * const * labels, int n, int sel, const char * const * hints, const char * const * syms, int (*fk)(int)) {
  if (n < 1) return -1;
  fm_item * it = new fm_item[n];
  for (int k = 0; k < n; ++k) { it[k].text = 0; it[k].back = 0; it[k].pv = syms ? syms[k] : 0; it[k].label = labels[k]; it[k].hint = hints ? hints[k] : 0; it[k].act = 0; }
  fm_menu m = {0, 1, (short)n, it};
  title = t ? t : "Menu";
  rh = n > 6 ? 25 : RH;
  vis = (SBOT - PT) / rh;
  if (vis > n) vis = n;
  if (sel < 0 || sel >= n) sel = 0;
  top = sel >= vis ? sel - vis + 1 : 0;
  PL = 0;
  open_page(m, 5, 0, sel);
  int res = run_keys(m, sel, fk);
  top = 0; vis = 99; rh = RH;
  delete[] it;
  close_page(0, 1);
  return res;
}

// a question before something is erased: the last choice, Cancel, is selected (clear, clear, enter erased the history)
int focus_choose(const char * t, const char * const * labels, int n) { return focus_list(t, labels, n, n - 1, 0); }
static int choose_yk;

// a page to read or to type on: the name t in the strip, s centered under it (note) or s over the line
// typed (focus_prompt), the keys at the bottom. The F-key bar stays; the caller repaints the rest
static void plain_page(const char * t, const char * s, int note) {
  const int rows = ui_band_open(48);
  for (int b = ST, e; b < SBOT; b = e) {
    e = rows && b + rows < SBOT ? b + rows : SBOT;
    if (rows) ui_band_begin(b, e); else ui_clip(0, b, UI_W, e);
    page_bg(t);
    if (s) focus_text_wrapped(s, note ? PT : PT + 24, note ? SBOT - 20 : PT + 64, X1 - X0);
    ui_fill(0, SBOT - 20, UI_W, 1, ui_col(1, UC_LINE));
    if (!note) focus_key_hint(X0, SBOT - 6, "enter", "OK", UC_ACC);
    const char * const back = note ? "back" : "cancel";
    focus_key_hint(UI_W - focus_key_hint(0, 0, "clear", back, 0, 0), SBOT - 6, "clear", back);
    if (rows) ui_band_end();
  }
  ui_band_close();
  ui_noclip();
}
// a message (KhiCAS's print_msg12): title t, text s; the caller reads the key, the next focus_disp
// repaints everything
void focus_note(const char * t, const char * s) {
  const int two = s && *s;
  plain_page(two && t ? t : "Message", two ? s : t, 1);
  focus_invalidate();
}

// the graph's table of values: head[ncol], nrow rows of cells (row by row). Drawn in bands (no flicker).
// a column's name: its letter in italics (17 px), its number as an index (y1); its width
static int head_name(const char * h, int x, int y, const unsigned char * r) {
  char a[8];
  int n = 0;
  while (h[n] && !(h[n] >= '0' && h[n] <= '9') && n < 7) { a[n] = h[n]; ++n; }
  a[n] = 0;
  const int w = ui_math_text(a, 4, x, y, r);
  return h[n] ? w + 1 + ui_math_text(h + n, 6, x + w + 1, y + 4, r) : w;
}
// a value: a number in the answers' digits, a word (undefined) in the text face
static int cell(const char * t, int lv, int x, int y, const unsigned char * r) {
  if (t[0] >= 'a' && t[0] <= 'z') return r ? ui_draw_text(&ui_tr10, t, -1, x, y, r, 0) : ui_text_width(&ui_tr10, t, -1);
  return ui_math_text(t, lv, x, y, r);
}
// a whole page, the F-key bar's rows too: its name t in the strip, its keys on the last line
enum { KEYS = UI_H - 20 }; // (that line's rule)
static void full_page(const char * t, const char * scroll, const char * label) {
  page_bg(t);
  ui_fill(0, SBOT, UI_W, UI_H - SBOT, ui_col(1, UC_BG));
  ui_fill(0, KEYS, UI_W, 1, ui_col(1, UC_LINE));
  if (scroll) { focus_key_hint(X0, KEYS + 14, "^", ""); focus_key_hint(X0 + 10, KEYS + 14, "v", scroll); }
  focus_key_hint(UI_W - focus_key_hint(0, 0, "clear", label, 0, 0), KEYS + 14, "clear", label);
}
// the graph's table: the names in the strip, each column's values right-aligned, the widest in
// the column's middle, a thin line under each row
void focus_table(const char * const * head, int ncol, const char * const * cells, int nrow, const char *) {
  const int rh2 = 20, cwid = UI_W / ncol, lv = ncol > 3 ? 6 : 5; // (14 px, 12 with 4 columns)
  short R[5];
  for (int c = 0; c < ncol && c < 5; ++c) {
    int w = 0;
    for (int r = 0; r < nrow; ++r) { const int v = cell(cells[r * ncol + c], lv, 0, 0, 0); if (v > w) w = v; }
    R[c] = (short)(c * cwid + (cwid + w) / 2);
  }
  int rows = ui_band_open(48);
  for (int b = ST; b < UI_H; b += rows ? rows : UI_H - ST) {
    int e = rows && b + rows < UI_H ? b + rows : UI_H;
    if (rows) ui_band_begin(b, e);
    else ui_clip(0, b, UI_W, e);
    full_page("", "more", "back");
    for (int c = 0; c < ncol; ++c)
      head_name(head[c], c * cwid + (cwid - head_name(head[c], 0, 0, 0)) / 2, ST + 14, ui_ramp(0, UC_INK, UC_BG));
    for (int r = 0; r < nrow; ++r) {
      const int y = PT + r * rh2;
      if (r < nrow - 1) ui_fill(X0, y + rh2 - 1, X1 - X0, 1, ui_col(0, UC_LINE));
      for (int c = 0; c < ncol; ++c) {
        const char * t = cells[r * ncol + c];
        cell(t, lv, R[c] - cell(t, lv, 0, 0, 0), y + 14, ui_ramp(0, c ? UC_INK : UC_SUB, UC_BG));
      }
    }
    if (rows) ui_band_end();
  }
  ui_noclip();
}

// a text to read (About, Shortcuts): t in the strip, s word-wrapped (\n: a new paragraph,
// a line starting with a word ending in ':' bold), up/down scroll, EXIT/EXE close (fk: F1-F5 too,
// any layer). The caller repaints the console afterwards. Returns the key that closed it.
int focus_text(const char * t, const char * s, int fk) {
  enum { LMAX = 120, LH = 17, W = X1 - X0, Y0 = PT + 4 };
  static short ls[LMAX], ll[LMAX];
  int n = 0, i = 0;
  while (s[i] && n < LMAX) { // greedy wrap at spaces
    int j = i, last = -1;
    while (s[j] && s[j] != '\n' && ui_text_width(&ui_tr12, s + i, j + 1 - i) <= W) { if (s[j] == ' ') last = j; ++j; }
    if (s[j] && s[j] != '\n' && last > i) j = last;
    ls[n] = i; ll[n] = j - i; ++n;
    i = j;
    if (s[i] == ' ' || s[i] == '\n') ++i;
  }
  const int vis = (KEYS - Y0) / LH;
  int top = 0, key;
  for (;;) {
    int rows = ui_band_open(48);
    for (int b = ST; b < UI_H; b += rows ? rows : UI_H) {
      int e = rows && b + rows < UI_H ? b + rows : UI_H;
      if (rows) ui_band_begin(b, e);
      full_page(t, n > vis ? "scroll" : 0, "back");
      for (int k = 0; k < vis && top + k < n; ++k) {
        const char * l = s + ls[top + k];
        const int bold = ll[top + k] > 1 && l[ll[top + k] - 1] == ':' && (!l[ll[top + k]] || l[ll[top + k]] == '\n'); // (a whole line)
        ui_draw_text(bold ? &ui_tb12 : &ui_tr12, l, ll[top + k], X0, Y0 + 12 + k * LH, ui_ramp(0, UC_INK, UC_BG), 0);
      }
      if (n > vis) { // scroll bar
        int th = vis * LH;
        ui_fill(UI_W - 5, Y0, 2, th, ui_col(0, UC_LINE));
        ui_fill(UI_W - 5, Y0 + th * top / n, 2, th * vis / n, ui_col(0, UC_SUB));
      }
      if (rows) ui_band_end();
    }
    GetKey(&key);
    if (key == KEY_CTRL_EXIT || key == KEY_CTRL_AC || key == KEY_CTRL_EXE || key == KEY_CTRL_OK) break;
    if (fk && key >= KEY_CTRL_F1 && key <= KEY_CTRL_F15) break;
    if (key == KEY_CTRL_DOWN && top + vis < n) ++top;
    if (key == KEY_CTRL_UP && top) --top;
    if (key == KEY_CTRL_RIGHT) top = top + 2 * vis < n ? top + vis : n > vis ? n - vis : 0;
    if (key == KEY_CTRL_LEFT) top = top > vis ? top - vis : 0;
  }
  focus_invalidate();
  return key;
}

// The start screen's way out into the app: the name, its line and the wave rise, faster and faster, while
// every color fades into the background. Then the console is drawn at the background's color and fades in
// (focus_fade_in). The block moves through the screen's rows (memmove), the colors through the palette: no
// flicker. A key ends it at once, and is kept: the console takes it.
static int ease_out(int u) { u = u < 0 ? 0 : u > 256 ? 256 : u; return u * (512 - u) / 256; }
static long splash_until; // the start screen is held until then (0: not held)
// The Coal theme's greeting: Clawd pops up behind the name, hops, waves and blinks, all within the start screen's own
// time (ms since its start; the session loading holds one pose). greet_t0 0: no greeting
static long greet_t0;
static void greet() {
  enum { FL = 72, TOP = 32, X = 136, W = 3, H = 6 }; // (its feet's line, over the name; its left edge; a cell)
  static short was;
  if (!greet_t0) return;
  const int t = (int)(((long)(clock)() - greet_t0) * 1000 / 32768), u = t < 330 ? (330 - t) * 256 / 180 : 0;
  const int v = t - 430, hop = v > 0 && v < 240 ? 36 * v / 240 * (240 - v) / 240 : 0; // (9 px at most: TOP is 10 above its head)
  const int rise = t < 150 ? 0 : t < 390 ? 37 - 37 * u / 256 * u / 256 : 34 + hop; // (3 px too high, then down)
  const int arm = t < 690 ? 0 : t < 1450 ? 1 + (t - 690) / 110 % 2 : 1;
  const bool blink = t >= 930 && t < 1010;
  const short now = (short)(rise * 8 + arm * 2 + blink);
  if (now == was) return;
  was = now;
  const bool band = ui_band_open(FL - TOP) >= FL - TOP;
  if (band) ui_band_begin(TOP, FL);
  else ui_clip(0, TOP, UI_W, FL);
  ui_fill(0, TOP, UI_W, FL - TOP, ui_col(0, UC_BG));
  // cells of the body, arms and feet: column, row, columns, px down, height
  static const signed char body[][5] = {{3, 0, 12, 0, H}, {3, 1, 12, 0, H}, {1, 2, 14, 0, H}, {3, 3, 12, 0, H}, {4, 4, 1, 0, H},
    {6, 4, 1, 0, H}, {11, 4, 1, 0, H}, {13, 4, 1, 0, H}}, arms[3][2][5] = {{{15, 2, 2, 0, H}, {15, 2, 2, 0, H}},
    {{15, 1, 2, 0, H}, {16, 0, 2, -4, 10}}, {{15, 1, 2, 0, H}, {17, 1, 2, -3, H}}};
  const int y = FL - rise + 4;
  for (int k = 0; k < 10; ++k) {
    const signed char * c = k < 8 ? body[k] : arms[arm][k - 8];
    ui_fill(X + c[0] * W, y + c[1] * H + c[3], c[2] * W, c[4], ui_col(0, UC_ACC));
  }
  for (int k = 5; k < 13; k += 7) ui_fill(X + k * W, y + H + (blink ? 2 : 0), W, blink ? 2 : H, ui_col(0, UC_BG)); // (the eyes)
  if (band) ui_band_end();
  ui_noclip();
}
void focus_splash_exit() {
  enum { BOT = 160, T = 340 }; // (the splash's rows: the name, its line, the wave; ms)
  const int TOP = greet_t0 ? 32 : 64;
  if (splash_until) {
    focus_hist_load();
    bool menu = true; // (the first menu laid out meanwhile, 0.24 s; a second one would hold the screen longer)
    while ((long)(clock)() < splash_until && !key_waiting()) {
      greet();
      if (!(menu && warm_menu()) && !focus_hist_warm()) os_wait_1ms(10);
      menu = false;
    }
    key_discard();
    splash_until = 0;
  }
  ui_noclip();
  const long t0 = (long)(clock)();
  int moved = 0;
  for (bool last = false; !last;) {
    int t = (int)(((long)(clock)() - t0) * 1000 / 32768);
    if (t >= T || key_waiting()) t = T, last = true;
    // risen u^2 of 110 px (faster and faster), faded into the background
    const int u = t * 256 / T, d = 110 * u / 256 * u / 256, dy = d - moved;
    if (dy > 0) {
      const int top = TOP - moved, src = top < dy ? dy : top, dst = src - dy, n = BOT - moved - src;
      ui_scan_clear(dst - (BOT - TOP), BOT - moved);
      if (n > 0) memmove(ui_fb + dst * UI_W, ui_fb + src * UI_W, n * UI_W);
      int fy = BOT - moved - dy, fh = dy; // (where the block's bottom was)
      if (fy < 0) { fh += fy; fy = 0; }
      if (fh > 0) ui_fill(0, fy, UI_W, fh, ui_col(0, UC_BG));
      moved = d;
    }
    ui_fade(256 - u);
  }
  ui_fill(0, 0, UI_W, UI_H, ui_col(0, UC_BG)); // (unseen)
}
// the console, drawn at the background's color after focus_splash_exit, faded in: fast, then settling
void focus_fade_in() {
  enum { T = 260 };
  const long t0 = (long)(clock)();
  for (int t = 0; t < T;) {
    t = (int)(((long)(clock)() - t0) * 1000 / 32768);
    if (t > T || key_waiting()) t = T;
    ui_fade(ease_out(t * 256 / T));
  }
}
// a lent ramp (entries e, e+1, e+2: 1/3, 2/3, all of fg over bg) a/256 of the way from bg
static void splash_shade(int e, const unsigned char * fg, const unsigned char * bg, int a) {
  for (int s = 1; s <= 3; ++s) {
    unsigned char c[3];
    for (int j = 0; j < 3; ++j) c[j] = (unsigned char)(bg[j] + (fg[j] - bg[j]) * s * a / 768);
    ui_borrow(e + s - 1, c);
  }
}
// the start screen: a curve drawn left to right under "FlowCE", each letter fading in as the
// curve's end passes under it, then the tag line, then held (about 1.2 s in all, once per start;
// any key skips it and is not typed); first 1 (no saved session): "press any key" (the caller
// reads it); 2: played again (turned on). The text is drawn once, in palette entries lent by
// KhiCAS's screens (32-52) that go from the background to its colors: a frame writes those and
// the curve's new segments only.
void focus_splash(int first) {
  static bool animated;
  const int y = 100;
  ui_noclip();
  if (first == 1 && animated) { // (no session: the screen drawn stays, its key line under it; drawn
    const char * go = "press any key"; // again, it flickered and the name moved)
    ui_fill(0, 0, UI_W, ST, ui_col(0, UC_BG)); // (the loader's status line gone)
    ui_draw_text(&ui_tb12, go, -1, (UI_W - ui_text_width(&ui_tb12, go, -1)) / 2, y + 82, ui_ramp(0, UC_ACC, UC_BG), 0);
    focus_invalidate();
    return;
  }
  ui_fill(0, 0, UI_W, UI_H, ui_col(0, UC_BG));
  static const char * const cr[] = {"by Tommy Bell, based on KhiCAS by Bernard Parisse",
                                    "version " FLOWCE_VERSION " \xc2\xb7 free software, GNU GPL v3"};
  for (int k = 0; k < 2; ++k)
    ui_draw_text(&ui_tr10, cr[k], -1, (UI_W - ui_text_width(&ui_tr10, cr[k], -1)) / 2, UI_H - 24 + 16 * k, ui_ramp(0, UC_SUB, UC_BG), 0);
  // the name's letters: their face and color (the upright math faces have no capitals; the italic
  // ones no +)
  static const char name[] = "FlowCE";
  enum { NL = 6 };
  static const unsigned char lcol[NL] = {UC_INK, UC_INK, UC_INK, UC_INK, UC_ACC, UC_ACC};
  enum { NT = 0 };
  const char * tag = "calculus on your TI-84 Plus CE";
  const ui_face * lf[NL];
  int w = 0;
  for (int i = 0; i < NL; ++i) { lf[i] = name[i] == '+' ? &ui_mu28 : &ui_mi28; w += ui_text_width(lf[i], name + i, 1) + (name[i] == ' ' ? 9 : 0); }
  const int x0 = (UI_W - w) / 2;
  const int tx = (UI_W - ui_text_width(&ui_tr12, tag, -1)) / 2;
  static const signed char wave[16] = {0, 43, 79, 103, 112, 103, 79, 43, 0, -43, -79, -103, -112, -103, -79, -43}; // 7 sin, 1/16 px
  const int wx = 48, np = 57, wy = (y + 46) * 16; // 57 points 4 px apart: a period of 64 px
  const ui_theme * th = ui_theme_now();
  const unsigned char * bg = th->rgb[UC_BG];
  unsigned char rp[NL + 1][4]; // the letters' ramps, then the tag line's (lent entries, the background at first)
  int lx[NL];
  for (int i = 0; i <= NL; ++i) {
    rp[i][0] = ui_col(0, UC_BG);
    for (int s = 1; s <= 3; ++s) rp[i][s] = (unsigned char)(32 + 3 * i + s - 1);
    splash_shade(32 + 3 * i, bg, bg, 0);
  }
  for (int i = 0, x = x0; i < NL; ++i) {
    lx[i] = x;
    const int a = ui_text_width(lf[i], name + i, 1);
    if (i >= NT) ui_draw_text(lf[i], name + i, 1, x, y, rp[i], 0); // (KhiCAS's letters: drawn as typed)
    x += a + (name[i] == ' ' ? 9 : 0);
  }
  ui_draw_text(&ui_tr12, tag, -1, tx, y + 26, rp[NL], 0);
  // the curve 0-700 ms (smoothstep from 0.12: moving at once, fast, slow); a letter from 12 px
  // before the curve's end reaches it to 36 px after; the tag line 600-900 ms
  int skip = animated && first != 2, drawn = 0, t = 0;
  animated = true;
  if (NT > 0 && !skip) { // KhiCAS typed on an old computer's terminal: a letter every 80 ms behind a block
    // cursor, the cursor held after it a moment (each step: the cursor's box cleared, the letter
    // before it drawn again for its italic overhang, the new letter, the cursor after it)
    const unsigned char * ink = ui_ramp(0, UC_INK, UC_BG);
    const int cy = y - 25, ch = 29, cw = 13;
    const long c0 = (long)(clock)();
    int i = 0;
    for (;; ++i) {
      if (i) {
        ui_fill(lx[i - 1] + 2, cy, cw, ch, ui_col(0, UC_BG));
        if (i > 1) ui_draw_text(lf[i - 2], name + i - 2, 1, lx[i - 2], y, ink, 0);
        ui_draw_text(lf[i - 1], name + i - 1, 1, lx[i - 1], y, ink, 0);
      }
      ui_fill(lx[i] + 2, cy, cw, ch, ui_col(0, UC_INK));
      const long due = c0 + (long)(i + 2) * 2621 + (i == NT ? 6554 : 0); // (the cursor alone 160 ms; 80 ms a letter; 200 ms after the last)
      while (!skip && (long)(clock)() < due)
        if (key_waiting()) { skip = 1; key_discard(); }
      if (skip || i == NT) break;
    }
    ui_fill(lx[i] + 2, cy, cw, ch, ui_col(0, UC_BG)); // (the cursor gone: + Flow flows in)
    for (int k = 0; k < NL; ++k) ui_draw_text(lf[k], name + k, 1, lx[k], y, k < NT ? ink : rp[k], 0); // (+ Flow still the background)
  }
  greet_t0 = 0;
  if (ui_theme_now() == ui_themes[9]) greet_t0 = (long)(clock)(); // (Coal)
  const long t0 = (long)(clock)(); // 32768 Hz ((clock): giac's first.h makes clock() 0)
  while (t < 900) {
    t = skip ? 900 : (int)(((long)(clock)() - t0) * 1000 / 32768);
    const int u = t < 700 ? 120 + t * 880 / 700 : 1000, p = u * u / 1000 * (3000 - 2 * u) / 1000;
    const int pts = 1 + p * (np - 1) / 1000, pen = wx + 4 * (pts - 1);
    for (; drawn + 1 < pts; ++drawn)
      ui_seg16((wx + 4 * drawn) * 16, wy - wave[drawn & 15], (wx + 4 * drawn + 4) * 16, wy - wave[(drawn + 1) & 15], 28, ui_ramp(0, UC_ACC, UC_BG));
    for (int i = 0; i <= NL; ++i) {
      int a = i < NL ? (pen - lx[i] + 12) * 256 / 48 : (t - 600) * 256 / 300;
      a = a < 0 ? 0 : a > 256 ? 256 : a;
      splash_shade(32 + 3 * i, th->rgb[i < NL ? lcol[i] : UC_SUB], bg, a);
    }
    greet();
    if (!skip && key_waiting()) { skip = 1; key_discard(); }
  }
  // the same text in the theme's own shades (the same colors), the lent entries given back
  for (int i = 0; i < NL; ++i) ui_draw_text(lf[i], name + i, 1, lx[i], y, ui_ramp(0, lcol[i], UC_BG), 0);
  ui_draw_text(&ui_tr12, tag, -1, tx, y + 26, ui_ramp(0, UC_SUB, UC_BG), 0);
  ui_borrow_end();
  if (first == 1) { // (the console shows its keys once past this screen)
    const char * go = "press any key";
    ui_draw_text(&ui_tb12, go, -1, (UI_W - ui_text_width(&ui_tb12, go, -1)) / 2, y + 82, ui_ramp(0, UC_ACC, UC_BG), 0);
  }
  else if (!skip) splash_until = (long)(clock)() + 18022; // held 550 ms (it flashed by; the greeting's wave ends in it), the session loading meanwhile
  focus_invalidate();
}

// a value prompt (KhiCAS's inputline): title t, label sub over an edit field. Keys as inputline:
// characters, DEL, AC/CLEAR (clears, then cancels), arrows, EXE. Returns KEY_CTRL_EXE or
// KEY_CTRL_EXIT.
int focus_prompt(const char * t, const char * sub, std::string & s, bool numeric) {
  enum { Y = 100, H = 36 }; // (the rows of the line typed)
  plain_page(t ? t : "Value", sub, 0);
  int pos = s.size(), res = 0;
  while (!res) {
    // the line, centered, a size smaller when long, then scrolled so that the caret shows
    const char * c = s.c_str();
    const ui_face * f = ui_text_width(&ui_mu20, c, -1) > X1 - X0 ? &ui_mu17 : &ui_mu20;
    int beg = 0, n;
    while (ui_text_width(f, c + beg, pos - beg) > X1 - X0) ++beg;
    for (n = beg; c[n] && ui_text_width(f, c + beg, n + 1 - beg) <= X1 - X0;) ++n;
    const int x = (UI_W - ui_text_width(f, c + beg, n - beg)) / 2, band = ui_band_open(H) >= H;
    if (band) ui_band_begin(Y, Y + H);
    ui_fill(0, Y, UI_W, H, ui_col(1, UC_BG));
    ui_draw_text(f, c + beg, n - beg, x, Y + 26, ui_ramp(1, UC_INK, UC_BG), 0);
    ui_fill(x + ui_text_width(f, c + beg, pos - beg), Y + 4, 2, H - 8, ui_col(1, UC_ACC));
    if (band) ui_band_end();
    int key;
    GetKey(&key);
    if (key == KEY_CHAR_PMINUS) key = '-';
    if (key == KEY_CTRL_EXE || key == KEY_CTRL_OK) res = KEY_CTRL_EXE;
    else if (key == KEY_CTRL_EXIT) res = KEY_CTRL_EXIT;
    else if (key == KEY_CTRL_AC) { if (s.empty()) res = KEY_CTRL_EXIT; else { s = ""; pos = 0; } }
    else if (key == KEY_CTRL_DEL) { if (pos) { s.erase(s.begin() + pos - 1); --pos; } }
    else if (key == KEY_CTRL_LEFT) { if (pos) --pos; }
    else if (key == KEY_CTRL_RIGHT) { if (pos < (int)s.size()) ++pos; }
    else if (key >= 32 && key < 128 && s.size() < 60 &&
             (!numeric || key == '-' || key == '.' || key == 'e' || key == 'E' || (key >= '0' && key <= '9'))) {
      s.insert(s.begin() + pos, char(key));
      ++pos;
    }
    else if (!numeric) // the keys that type a word: pi, sqrt(, sin(, ^2 (as on the edit line)
      if (const char * a = keytostring(key, 0, false))
        for (; *a && s.size() < 60; ++a, ++pos) s.insert(s.begin() + pos, *a);
  }
  ui_band_close();
  if (!focus_view) {
    focus_repaint(ST, SBOT);
    focus_bar_redraw();
  }
  return res;
}

// KhiCAS's own F-key menus (their config is in console.cc: the 2nd and alpha layers, plot,
// matrices, lists...) as a grid of cards: the command drawn in 2D over a short label.
static const char * const fm_lab[] = { // command, label, picture (0: the call with its boxes)
  "mod", "Modulo", "17 % 5", "iquorem", "Divide", "17=5*3+2", "ifactor", "Prime factors", "2^2*3",
  "gcd", "GCD", "gcd(a,b)", "isprime", "Is prime?", "7 prime?", "nextprime", "Next prime", "7->11",
  "powmod", "Power mod", "a^n % m", "exact", "Exact", "0.5->1/2",
  "approx", "Decimal", "pi \xe2\x89\x88" "3.14", "floor", "Floor", "floor(x)", "ceil", "Ceiling", "ceil(x)",
  "round", "Round", "2.7->3", "sign", "Sign", "\xc2\xb1" "1", "max", "Maximum", "max(a,b)",
  "min", "Minimum", "min(a,b)", "abs", "Modulus", "abs(z)", "arg", "Argument", "arg(z)", "re", "Real part", "re(z)",
  "im", "Imaginary part", "im(z)", "conj", "Conjugate", "conj(z)", "csolve", "Solve", "x^2=-4",
  "cfactor", "Factor", "(x-i)(x+i)", "cpartfrac", "Partial fractions", "1/(x-i)", 
  "pcoeff", "From roots", "(x-a)(x-b)",
  "egcd", "Bezout", "au+bv=d", "resultant", "Resultant", "Res(p,q)", "matrix", "New matrix", "[[,],[,]]",
  "det", "Determinant", "det(A)", "ranm", "Random", "[[3,1],[4,8]]",
  "rref", "Row reduce", "[[1,0],[0,1]]", "tran", "Transpose", "tran(A)", "egvl", "Eigenvalues", "\xce\xbb",
  "inv", "Inverse", "A^(-1)", "egv", "Eigenvectors", "Av=\xce\xbb" "v", "range", "Range", "[0,1,2]",
  "seq", "Sequence", "[f(1),f(2)]", "len", "Length", "n(L)", "append", "Append", "[1,2,x]",
  "ranv", "Random", "[5,2,9]", "sort", "Sort", "1<=2<=3", "apply", "Apply", "f(L)",
  "f", "Function", 0, "plot", "Function", "y=f(x)",
  "plotparam", "Parametric", "(x(t),y(t))", "plotpolar", "Polar", "r=f(theta)",
  "plotfield", "Slope field", "(dy)/(dx)", "plotode", "Solution curve", "y(x)", "draw_pixel", "Pixel", 0,
  "draw_line", "Line", 0, "draw_rectangle", "Rectangle", 0, "draw_polygon", "Polygon", 0, "draw_circle", "Circle", 0,
  "draw_string", "Text", 0, "get_pixel", "Read pixel", 0, "clearscreen", "Clear", 0, "rand", "Random", "0<x<1",
  "randint", "Random integer", "1<=n<=6", "binomial", "Binomial", "binomial(n,k)", "and", "And", 0, "or", "Or", 0,
};
static int namec(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }
static const char * const * fm_label(const char * s) { // its label, then its picture; 0: none
  while (*s == ' ') ++s;
  int n = 0;
  while (namec(s[n])) ++n;
  if (!n) return 0;
  for (unsigned i = 0; i < sizeof(fm_lab) / sizeof(fm_lab[0]); i += 3)
    if (!strncmp(fm_lab[i], s, n) && !fm_lab[i][n]) return fm_lab + i + 1;
  return 0;
}
// the open menu's tab when the bar shows text (2nd, alpha): bright, in bank 1
static void tab_text(int i, const char * w) {
  char b[16];
  int n = 0;
  while (*w == ' ') ++w;
  while (w[n] && n < 15) { b[n] = w[n]; ++n; }
  while (n && b[n - 1] == ' ') --n;
  b[n] = 0;
  if (b[0] >= 'a' && b[0] <= 'z') b[0] -= 32;
  focus_tab_ground(i, 1);
  ui_draw_text(&ui_tr10, b, -1, 32 + 64 * i - ui_text_width(&ui_tr10, b, -1) / 2, SBOT + 16, ui_ramp(1, UC_ACC, UC_BAR), 0);
  ui_noclip();
}
// (DeltaCE) a list on F-key col's tab (word: the tab's), its items' math (or 0) and words, 6 rows
// shown at most (scrolled): the item picked, -1 if none
int focus_card_list(int col, const char * word, const char * const * maths, const char * const * labels, const char * const * hints, int n, int sel) {
  if (n <= 0) return -1;
  fm_item * it = (fm_item *)malloc(n * sizeof(fm_item));
  if (!it) return -1;
  for (int k = 0; k < n; ++k) { // (the math as formulas: a x + b, x^3 sin(x), without product dots)
    it[k].text = it[k].pv = maths ? maths[k] : 0; it[k].back = 0; it[k].label = labels[k]; it[k].hint = hints ? hints[k] : 0; it[k].act = 0;
  }
  const fm_menu m = {0, 1, (char)(n > 60 ? 60 : n), it};
  vis = 6; top = sel >= vis ? sel - vis + 1 : 0; rh = RH;
  tab_word_ = word; title = !strcmp(word, "Dist.") ? "Distribution" : word;
  geometry(m);
  prepare(m);
  if (maths && rh_need > rh) { // (a tall formula, d/dx: taller rows, fewer of them shown)
    geometry(m, rh_need);
    top = sel >= vis ? sel - vis + 1 : 0;
    prepare(m);
  }
  open_page(m, col, 0, sel);
  cur = col;
  focus_card_key = 0;
  const int r = run_keys(m, sel, fk_tab);
  close_page(0, 0);
  tab_word_ = 0; vis = 99; top = 0;
  free(it);
  return r;
}
// idx: the menu, numbered as console_menu does (key - F1: 0-4 plain, 5-9 2nd, 10-14 alpha, 15+
// others). Returns the entry chosen, -1 if cancelled, -2 - j to open menu j instead.
int focus_fmenu(int idx, const char * const * e, int n) {
  if (n > 9) n = 9;
  if (n < 1) return -1;
  fm_item it[9];
  char pv[9][24];
  for (int k = 0; k < n; ++k) {
    const char * s = e[k];
    int L = strlen(s), w = L > 0, sym = L > 0;
    for (int i = 0; i < L; ++i) {
      if (!namec(s[i]) || (s[i] >= '0' && s[i] <= '9')) w = 0;
      if (namec(s[i])) sym = 0;
    }
    it[k].text = s; it[k].back = 0; it[k].pv = 0; it[k].hint = 0; it[k].act = 0;
    const char * const * lb = fm_label(s);
    it[k].label = lb ? lb[0] : 0;
    if (lb && lb[1]) { it[k].pv = lb[1]; continue; }
    if (*s == '!') { it[k].pv = "n!"; it[k].label = "Factorial"; }
    else if (s[0] == ' ' || sym || (!it[k].label && w)) { // an operator ( mod ) or a symbol (& #): the text alone, upright
      int a = 0, b = L;
      while (s[a] == ' ') ++a;
      while (b > a && s[b - 1] == ' ') --b;
      if (b - a > 22) b = a + 22;
      memcpy(pv[k], s + a, b - a); pv[k][b - a] = 0;
      if (pv[k][0] >= 'a' && pv[k][0] <= 'z') pv[k][0] -= 32;
      it[k].label = pv[k]; it[k].text = 0;
    }
    else if (L > 1 && L < 23 && s[L - 1] == '(') { // irem( drawn as it goes in: irem(□,□)
      if (!focus_call_template(s, pv[k], sizeof(pv[k]), 0)) { memcpy(pv[k], s, L); pv[k][L] = ')'; pv[k][L + 1] = 0; }
      it[k].pv = pv[k];
    }
  }
  fm_menu m = {2, 3, (char)n, it};
  int col = idx < 5 ? 4 : idx < 15 ? idx % 5 : 5;
  geometry(m);
  prepare(m);
  title = idx >= 5 && idx < 15 ? console_fkey_label(idx / 5, col) : "Plots";
  while (*title == ' ') ++title;
  open_page(m, col, focus_bar_layer() ? idx / 5 : 0, 0); // (More's Matrices: More stays the tab)
  cur = idx;
  int res = run_keys(m, 0, fk_kh);
  close_page(1, 1); // 2nd and alpha were used up by the key that opened the menu
  return res;
}

// New matrix: its size picked on a page, 2 to 4 rows of 1 to 4 columns; its text with empty cells, [[,],[,]], 0 if cancelled
const char * focus_matrix_new(void) {
  enum { C = 4, R = 3 };
  static char c[48];
  char pv[C * R][5];
  fm_item it[C * R];
  for (int k = 0; k < C * R; ++k) {
    memcpy(pv[k], "2\xc3\x97" "1", 5);
    pv[k][0] += k / C; pv[k][3] += k % C;
    it[k].text = it[k].pv = pv[k]; it[k].back = 0; it[k].label = it[k].hint = 0; it[k].act = 0;
  }
  const fm_menu m = {1, C, C * R, it};
  geometry(m);
  prepare(m);
  title = "New matrix: rows by columns";
  open_page(m, 5, 0, 1);
  const int r = run_keys(m, 1, 0);
  close_page(1, 1);
  if (r < 0) return 0;
  char * p = c;
  *p++ = '[';
  for (int i = 0; i < 2 + r / C; ++i) {
    if (i) *p++ = ',';
    *p++ = '[';
    for (int j = 0; j < r % C; ++j) *p++ = ',';
    *p++ = ']';
  }
  *p++ = ']'; *p = 0;
  return c;
}

// ------------------------------------------------------------------ the applications' forms
// An application picked on the calculus card's Applications opens its form in the card's place:
// a field per input, typed and drawn as on the edit line (mathedit.h, mathinput.h), its label on
// its left (between y =), the hint of the field typed under them. enter: the next field; on the
// last, the call (area(f,g,a,b)...) for the console to run. clear: empties a field; on an empty
// one, the applications' card again. The values stay for the next form (the volume of the region
// whose area was just found); a line typed before the menu goes in the first field.
const char * focus_form_line;
enum { AF_F, AF_G, AF_A, AF_B, AF_X, AF_V, AF_CF, AF_CG, AF_CO, AF_CX, AF_PW, AF_PX, AF_ID, AF_NF, AF_W = 96, AF_BOT = 20 };
static short af_rh, af_r0, af_top, af_fx, af_fw; // the form shown: its rows' height, the first one's, its top; its boxes' left and width (af_place)
static char af_val[AF_NF][AF_W];    // the curve, the other curve, the bounds, the axis, the value of x; the functions to combine, the x they are at; a piecewise function, its x; where a function to invert is taken
// how f and g are combined (AF_CO: a row to choose from), at x: % its place
static const char * const AF_OPS[] = {"f(%)+g(%)", "f(%)-g(%)", "f(%)*g(%)", "f(%)/g(%)", "(f∘g)(%)", "(g∘f)(%)"};
static const char * const AF_OPN[] = {"f+g", "f-g", "f*g", "f/g", "(f∘g)(x)", "(g∘f)(x)"};
enum { AF_NOP = 6 };
static signed char af_op = 4;
static signed char af_last = -1; // the application the axis was typed for (each has its own)
static const char * af_err;      // why enter could not compute (the field to fill is selected)
struct af_field { char role; const char * word, * var, * empty, * hint; }; // empty: an empty field's meaning (0: needed)
// field c of an application: 1 2 its curves, a b its bounds (empty: where the curves meet), c f its
// curve, A B its bounds, y x its axis (empty: y = 0, x = 0)
static const af_field & af_field_of(char c) {
#ifdef FLOWCE_VECTORS
  static const char codes[] = "12abcfAByxnFGoX{}DjkmuvLMrpsqdiwSPQE";
#else
  static const char codes[] = "12abcfAByxnFGoX{}Djkm";
#endif
  static const af_field F[] = {
    {AF_F, "between", "y", 0, "a curve, in x"},
    {AF_G, "and", "y", "0: the x-axis", "the other curve"},
    {AF_A, "from", "x", "where they meet", "where the region starts"},
    {AF_B, "to", "x", "where they meet", "where it ends"},
    {AF_F, "curve", "y", 0, "the curve, in x"},
    {AF_F, 0, "f(x)", 0, "the function, in x"},
    {AF_A, "from", "x", 0, "where it starts"},
    {AF_B, "to", "x", 0, "where it ends"},
    {AF_X, "around", 0, "y = 0: the x-axis", "the axis: y = c, or x = c"},
    {AF_X, "around", 0, "x = 0: the y-axis", "the axis: x = c, or y = c"},
    {AF_V, 0, "x", 0, "the value of x"},
    {AF_CF, 0, "f(x)", 0, "a function, in x"},
    {AF_CG, 0, "g(x)", 0, "another function, in x"},
    {AF_CO, 0, 0, "", "left, right: how to combine them"},
    {AF_CX, "at", "x", "any x", "a number, or empty for the formula"},
    {AF_PW, 0, "f(x)", 0, "a value, its condition; comma: one more piece"},
    {AF_PX, "at", "x", "none: keep it as f(x)", "a number: the value there"},
    {AF_ID, "for", 0, "every x", "part of f, like x>=0 or 0<=x<=3"},
    {AF_F, "through", 0, 0, "a point: (1,2)"},
    {AF_G, "and", 0, 0, "another point: (3,4)"},
    {AF_F, 0, "f(x)", 0, "a quadratic: x^2+6x+5"},
#ifdef FLOWCE_VECTORS
    {AF_F, "split", "u", 0, "the vector: (a,b,c), or its name"},
    {AF_G, "along", "v", 0, "the direction: (a,b,c), or its name"},
    {AF_F, 0, "l_1(t)", 0, "the first line: (2t,t,t+1)"},
    {AF_G, 0, "l_2(t)", 0, "the second line, in t too"},
    {AF_F, 0, "r(t)", 0, "the curve: (x(t),y(t),z(t))"},
    {AF_A, "at", 0, 0, "the point (x,y,z), or the time t"},
    {AF_A, "from", 0, 0, "a point (x,y,z), or a time t"},
    {AF_B, "to", 0, 0, "a point (x,y,z), or a time t"},
    {AF_F, 0, "r'(t)", 0, "the velocity: (x'(t),y'(t),z'(t))"},
    {AF_G, 0, "r(t_0)", 0, "the position then: (a,b,c)"},
    {AF_A, "at", "t_0", "0", "the time of that position"},
    {AF_G, "surface", 0, 0, "its equation: x^2+y^2=9 or 3x+3y+4z=7"},
    {AF_F, 0, "P", 0, "a point: (x,y,z)"},
    {AF_G, 0, "Q", 0, "another point: (x,y,z)"},
    {AF_F, "curve", 0, 0, "its equation: 2x+3y=5 or x^2+y^2=9"},
#endif
  };
  return F[strchr(codes, c) - codes];
}
// m_apps' order, then (vectors pack) m_vapps' from AF_VEC on
#ifdef FLOWCE_VECTORS
enum { AF_VEC = 7 };
static const char * const AF_SPEC[] = {"12ab", "12aby", "12abx", "cAB", "cABy", "fAB", "fn",
  "uv", "LM", "rp", "rsq", "r", "diw", "rS", "rp", "PQ", "E", "r", "m", "jk", "fD", "{}", "FGoX", "f", "fn"};
static const char * const AF_NAME[] = {"area(", "volume(", "volume(", "arclength(", "surfacearea(", "average(", "tangent(",
  "pn(", "lines(", "tanline(", "arclen(", "arcparam(", "posvel(", "meets(", "oncurve(", "line2p(", "param(", "domr(", "canonical_form(", "lineeq(", "invf(", "cases(", "combfg(", "diffquot(", "subst("};
#define AF_LABEL(k) ((k) == AF_VALUE ? "Value at x" : (k) == AF_DQ ? "Difference quotient" : (k) == AF_CB ? "Combine functions" : (k) == AF_PC ? "Piecewise function" : (k) == AF_IV ? "Inverse function" : (k) == AF_SQ ? "Complete the square" : (k) == AF_LN ? "Line through two points" : (k) >= AF_VEC ? m_vapps[(k) - AF_VEC].label : m_apps[k].label)
#else
enum { AF_VEC = 99 };
static const char * const AF_SPEC[] = {"12ab", "12aby", "12abx", "cAB", "cABy", "fAB", "fn", "m", "jk", "fD", "{}", "FGoX", "f", "fn"};
static const char * const AF_NAME[] = {"area(", "volume(", "volume(", "arclength(", "surfacearea(", "average(", "tangent(", "canonical_form(", "lineeq(", "invf(", "cases(", "combfg(", "diffquot(", "subst("};
#define AF_LABEL(k) ((k) == AF_VALUE ? "Value at x" : (k) == AF_DQ ? "Difference quotient" : (k) == AF_CB ? "Combine functions" : (k) == AF_PC ? "Piecewise function" : (k) == AF_IV ? "Inverse function" : (k) == AF_SQ ? "Complete the square" : (k) == AF_LN ? "Line through two points" : m_apps[k].label)
#endif

enum { AF_VALUE = sizeof(AF_SPEC) / sizeof(*AF_SPEC) - 1, AF_DQ = AF_VALUE - 1, AF_CB = AF_DQ - 1, AF_PC = AF_CB - 1, AF_IV = AF_PC - 1, AF_LN = AF_IV - 1, AF_SQ = AF_LN - 1 }; // (the last seven: the algebra menu's value at x, difference quotient, functions to combine, piecewise function, inverse, line, square)

// application k's call from its fields; 0 (*bad: the field to fill first, af_err why) if one is missing
static const char * af_call(int k, int * bad) {
  static char c[16 + 5 * AF_W];
  const char * sp = AF_SPEC[k];
  const bool a = af_val[AF_A][0], b = af_val[AF_B][0];
  for (int i = 0; sp[i]; ++i) { // needed, or a bound without the other
    const af_field & f = af_field_of(sp[i]);
    if (!af_val[f.role][0] && (!f.empty || (k < AF_VEC && ((f.role == AF_A && b) || (f.role == AF_B && a))))) { // (a vectors' form: an optional box is optional alone)
      *bad = i;
      af_err = f.empty ? "this one too, or neither" : "fill this in first";
      return 0;
    }
  }
  if (k == AF_PC) { // subst(cases(...),x=2); without a value of x: f(x)=cases(...)
    const char * const v = af_val[AF_PW], * const x = af_val[AF_PX];
    if (strstr(v, "(,") || strstr(v, ",,")) { *bad = 0; af_err = "fill in each piece first"; return 0; }
    strcpy(c, *x ? "subst(" : "f(x)="); strcat(c, v);
    if (*x) { strcat(c, ",x="); strcat(c, x); strcat(c, ")"); }
    return c;
  }
  strcpy(c, AF_NAME[k]);
  if (k == AF_VALUE) { strcat(c, af_val[AF_F]); strcat(c, ",x="); strcat(c, af_val[AF_V]); strcat(c, ")"); return c; }
  if (af_field_of(sp[1] ? sp[1] : *sp).role == AF_V) { strcat(c, af_val[AF_F]); strcat(c, ","); strcat(c, af_val[AF_V]); strcat(c, ")"); return c; } // tangent(f,a)
  if (k == AF_DQ || k == AF_IV || k == AF_SQ) { // invf(x^2,x>=0)
    strcat(c, af_val[AF_F]);
    if (k == AF_IV && *af_val[AF_ID]) { strcat(c, ","); strcat(c, af_val[AF_ID]); }
    strcat(c, ")");
    return c;
  }
  if (k == AF_CB) { // combfg(f(g(-1)),f=x^2,g=x+1)
    char * e = c + strlen(c);
    for (const char * p = AF_OPS[af_op]; *p; ++p)
      if (*p != '%') { *e++ = *p; *e = 0; }
      else { strcpy(e, *af_val[AF_CX] ? af_val[AF_CX] : "x"); e += strlen(e); }
    strcpy(e, ", f="); strcat(e, af_val[AF_CF]); strcat(e, ", g="); strcat(e, af_val[AF_CG]); strcat(e, ")");
    return c;
  }
  if (k >= AF_VEC || k == AF_LN) for (int i = 0;; ++i) {
    if (!sp[i]) { strcat(c, ")"); return c; } // (a point typed (4,0,-3): [4,0,-3]; an empty optional box: 0)
    const char * v = af_val[af_field_of(sp[i]).role];
    const int n = strlen(v);
    if (i) strcat(c, ",");
    if (!n) { strcat(c, "0"); continue; }
    char * e = c + strlen(c);
    strcat(c, v);
    if (v[0] == '(' && v[n - 1] == ')' && strchr(v, ',')) { e[0] = '['; e[n - 1] = ']'; }
  }
  strcat(c, af_val[AF_F]);
  if (strchr(sp, '2') && (af_val[AF_G][0] || !a)) { // one curve and no bounds: with the x-axis
    strcat(c, ",");
    strcat(c, af_val[AF_G][0] ? af_val[AF_G] : "0");
  }
  if (a) { strcat(c, ","); strcat(c, af_val[AF_A]); strcat(c, ","); strcat(c, af_val[AF_B]); }
  if (const char * x = strpbrk(sp, "xy")) { // the axis: c alone is y = c (x = c for shells)
    strcat(c, *x == 'x' ? ",x=" : ",y=");
    const char * v = af_val[AF_X];
    if (strchr(v, '=')) c[strlen(c) - 2] = 0;
    strcat(c, *v ? v : "0");
  }
  strcat(c, ")");
  return c;
}

// key typed in field s at *p (m: the metrics it is drawn with), as on the edit line (console.cc):
// its 2D keys, ^ and sin( with their parentheses, deleting by structure. 0: not an editing key
static int af_edit(char * s, int * p, int key, const mi_metrics & m) {
  const int len = strlen(s), q = *p;
  if (key == KEY_CTRL_LEFT || key == KEY_CTRL_RIGHT) { *p = mi_move(s, len, q, key == KEY_CTRL_RIGHT, m); return 1; }
  if (key == KEY_CTRL_DEL) {
    int depth = 0, from, to;
    for (int i = 0; i < q - 1; ++i) depth += s[i] == '(' ? 1 : s[i] == ')' ? -1 : 0;
    if (q && s[q - 1] == ')' && depth > 0) { *p = q - 1; return 1; } // sin(x)| -> sin(x|)
    if (me_backspace(s, p)) return 1;
    if (q >= 2 && q < len && (s[q - 2] == '/' || s[q - 2] == '^') && s[q - 1] == '(' && s[q] == ')') { from = q - 2; to = q + 1; }
    else if (q && s[q - 1] == '/') { from = q - 1; to = q; }
    else if (q && q < len && s[q - 1] == '(' && s[q] == ')' && !(q >= 2 && namec(s[q - 2]))) { from = q - 1; to = q + 1; }
    else { from = to = q; *p = mi_backspace(s, len, q, from, to, m); }
    if (to > from) { memmove(s + from, s + to, len - to + 1); *p = from; }
    return 1;
  }
  if (key == '\t') key = KEY_CHAR_RECIP; // (the CE's x^-1 key)
  if (key == KEY_CHAR_PMINUS) key = '-';
  const int mk = key == KEY_CHAR_SQUARE ? ME_SQUARE : key == KEY_CHAR_RECIP ? ME_RECIP : key > 0 && key < 128 && strchr("/(),=<>+-[]{}", key) ? key : 0;
  if (mk && me_key(s, AF_W, p, mk)) return 1;
  char t[24];
  const char * w = key >= ' ' && key < 127 ? 0 : keytostring(key, 0, false);
  if (w ? strlen(w) > 20 : key < ' ' || key >= 127) return 0;
  if (w) strcpy(t, w); else { t[0] = (char)key; t[1] = 0; }
  int n = strlen(t), in = n; // in: the caret after the text
  if (!strcmp(t, "^")) { strcpy(t, "^()"); n = 3; in = 2; }
  else if (n > 1 && t[n - 1] == '(') { t[n++] = ')'; t[n] = 0; }
  if (len + n >= AF_W) return 1;
  memmove(s + *p + n, s + *p, len - *p + 1);
  memcpy(s + *p, t, n);
  *p += in;
  return 1;
}

static mi_layout AFL[5]; // the fields laid out
static signed char AFV[5], af_k, af_sel; // (af_k, af_sel: the form shown, its field typed)
static int af_y(int i) { return af_top + (i ? af_r0 + (i - 1) * af_rh : 0); } // row i: its top, its height
static int af_h(int i) { return i ? af_rh : af_r0; }
static void af_layout(const char * sp, int i, int caret) {
  if (sp[i] == 'o') return;
  const char * s = af_val[af_field_of(sp[i]).role];
  AFV[i] = (signed char)ui_math_fit(s, strlen(s), caret, 4, (sp[i] == '{' ? 1 : 2) * (af_fw - 12), af_h(i) - 10, MI_F_CALLBOX, AFL[i]);
  key_latch(); // (the form opens in half a second: a key typed meanwhile is kept)
}
// a field's name, right-aligned at x (the word, the variable in math, =); its width. by 0: only that
static int af_name(const af_field & f, int x, int by) {
  int lx = x;
  if (f.var) { // (= apart: alone after it, the layout's = shows an empty box)
    mi_layout V;
    const int lv = ui_math_fit(f.var, strlen(f.var), -1, 4, 60, 20, 0, V);
    lx -= ui_text_width(&ui_mu17, "=", -1);
    if (by) ui_draw_text(&ui_mu17, "=", -1, lx, by, ui_ramp(1, UC_SUB, UC_BG), 0);
    lx -= V.width + 4;
    if (by) ui_math_draw(V, f.var, lv, lx, by, 1, UC_SUB, UC_BG, UC_ACC);
    if (f.word) lx -= 6;
  }
  if (f.word) {
    lx -= ui_text_width(&ui_tr12, f.word, -1);
    if (by) ui_draw_text(&ui_tr12, f.word, -1, lx, by, ui_ramp(1, UC_SUB, UC_BG), 0);
  }
  return x - lx;
}
// where a form's fields go: the rows share the page's height, the names and boxes together are centered
static void af_place(const char * sp) {
  const int n = strlen(sp), room = SBOT - AF_BOT - PT - 6; // (its last line apart from the hints')
  int nw = 0;
  for (int i = 0; i < n; ++i) { const int w = af_name(af_field_of(sp[i]), 0, 0); if (w > nw) nw = w; }
  af_rh = (short)(room / n < 44 ? room / n : 44);
  af_top = (short)(PT + (room - n * af_rh) / 2);
  af_r0 = af_rh;
  if (*sp == '{') { af_rh = 36; af_r0 = (short)(room - 36); af_top = PT; } // (its pieces, one under the other)
  af_fw = (short)(X1 - X0 - nw - 10 < 200 || *sp == '{' ? X1 - X0 - nw - 10 : 200);
  af_fx = (short)((UI_W - nw - 10 - af_fw) / 2 + nw + 10);
}
// the form's rows [b, e) in the band being drawn (all: with the card)
static void af_band(int b, int e, int all) {
  const int k = af_k, sel = af_sel;
  const char * sp = AF_SPEC[k];
  const int n = strlen(sp), fx = af_fx, fw = af_fw, hy = SBOT - AF_BOT;
  if (all) page_bg(AF_LABEL(k)); // the page, the application's name
  for (int i = 0; i < n; ++i) { // a field: its name, its text over a thin line (the one typed in: thicker, the accent color)
    const int rh = af_h(i), y = af_y(i), my = y + rh / 2, by = my + 5, on = i == sel;
    if (y >= e || y + rh <= b) continue;
    const af_field & f = af_field_of(sp[i]);
    const char * s = af_val[f.role];
    ui_clip(0, y, UI_W, y + rh);
    ui_fill(0, y, UI_W, rh, ui_col(1, UC_BG));
    if (f.role == AF_CO) { // the ways to combine: the one chosen in the accent color, as a menu's cell (typed elsewhere: in ink)
      for (int j = 0, cx = X0, w; j < AF_NOP; ++j, cx += w) {
        w = j < 2 ? 50 : j < 4 ? 29 : 67; // (fg is short, (f∘g)(x) wide)
        mi_layout L;
        const char * const t = AF_OPN[j];
        const int lv = ui_math_fit(t, strlen(t), -1, 4, w - 4, rh - 8, MI_F_IMPLDOT, L), x = cx + (w - L.width) / 2, c = j == af_op;
        ui_math_draw(L, t, lv, x, my - 1 - (L.asc + L.desc) / 2 + L.asc, 1, !c ? UC_SUB : on ? UC_ACC : UC_INK, UC_BG, UC_ACC);
      }
      ui_noclip();
      continue;
    }
    af_name(f, fx - 10, by);
    ui_fill(fx, y + rh - 4 - on, fw, 1 + on, ui_col(1, on ? UC_ACC : UC_LINE));
    ui_clip(fx, y, fx + fw, y + rh - 5);
    if (*s) {
      const mi_layout & L = AFL[i];
      int x = fx + 4;
      if (on && x + L.cx > fx + fw - 6) x = fx + fw - 6 - L.cx; // (long: scrolled to the caret)
      const int base = L.asc + L.desc > 26 ? my - 2 - (L.asc + L.desc) / 2 + L.asc : by; // (on its name's line, unless tall)
      ui_math_draw(L, s, AFV[i], x, base, 1, UC_INK, UC_BG, UC_ACC);
      if (on) ui_math_caret(L, x, base, 1, UC_ACC);
    } else {
      if (f.empty) ui_draw_text(&ui_tr10, f.empty, -1, fx + 9, by - 1, ui_ramp(1, UC_SUB, UC_BG), 0);
      if (on) ui_fill(fx + 4, by - 13, 2, 16, ui_col(1, UC_ACC));
    }
    ui_noclip();
  }
  if (hy < e && hy + AF_BOT > b) { // the field's hint (or why enter could not compute), what enter does
    ui_clip(0, hy, UI_W, SBOT);
    ui_fill(0, hy, UI_W, AF_BOT, ui_col(1, UC_BG));
    ui_fill(0, hy, UI_W, 1, ui_col(1, UC_LINE));
    focus_key_hint(X0, hy + 14, "enter", sel < n - 1 ? "next" : "compute", UC_ACC);
    const char * const w = af_err ? af_err : af_field_of(sp[sel]).hint;
    ui_draw_text(&ui_tr10, w, -1, X1 - ui_text_width(&ui_tr10, w, -1), hy + 14, ui_ramp(1, af_err ? UC_RED : UC_SUB, UC_BG), 0);
    ui_noclip();
  }
}
// rows [y0, y1) of the form (all: with the card)
static void af_paint(int y0, int y1, int all) {
  const int rows = ui_band_open(48);
  for (int b = y0; b < y1; b += rows ? rows : y1 - y0) {
    const int e = rows && b + rows < y1 ? b + rows : y1;
    if (rows) { ui_band_begin(b, e); ui_band_load(); }
    else ui_clip(0, b, UI_W, e);
    af_band(b, e, all);
    if (rows) ui_band_end();
    ui_noclip();
    key_latch();
  }
}

// application k's form in the place of the applications' menu: the call to run, 0 when closed. F3, F4
// and math open their menus over it: what they insert
// goes in the field (sec, abs, a template)
static signed char af_tab = 1; // (the tab whose card opened the form)
static const char * form_run(int k) {
  if (k != af_last) af_val[AF_X][0] = 0;
  af_last = (signed char)k;
  if (focus_form_line && *focus_form_line && strlen(focus_form_line) < AF_W) strcpy(af_val[af_field_of(*AF_SPEC[k]).role], focus_form_line);
  focus_form_line = 0;
  const char * sp = AF_SPEC[k];
  const int n = strlen(sp);
  int caret[5];
  static const char PW0[] = "cases(,,,)"; // (the pieces' box when empty)
  if (k == AF_PC && !*af_val[AF_PW]) strcpy(af_val[AF_PW], PW0);
  for (int i = 0; i < n; ++i) caret[i] = strlen(af_val[af_field_of(sp[i]).role]);
  if (k == AF_PC && !strcmp(af_val[AF_PW], PW0)) caret[0] = 6;
  af_k = (signed char)k;
  af_sel = 0;
  af_place(sp);
  for (int i = 0; i < n; ++i) af_layout(sp, i, i ? -1 : caret[0]);
  af_err = 0;
  af_paint(ST, SBOT, 1);
  open_tab(af_tab, 0);
  int next = 0; // another menu's key left the card: that menu's id + 1
  for (;;) {
    int key, sel = af_sel;
    if (!next) GetKey(&key);
    else key = next == 6 ? KEY_CTRL_SYMB : KEY_CTRL_F1 + next - 1;
    next = 0;
    if (key == KEY_CTRL_SHIFT || key == KEY_CTRL_ALPHA) continue;
    char * s = af_val[af_field_of(sp[sel]).role];
    const int os = sel, oe = af_err != 0;
    const mi_metrics & m = ui_math_metrics(AFV[sel], MI_F_CALLBOX);
    af_err = 0;
    if (sp[sel] == 'o') { // (a row to choose from: nothing typed)
      if (key == KEY_CTRL_LEFT || key == KEY_CTRL_RIGHT) { af_op = (signed char)((af_op + (key == KEY_CTRL_RIGHT ? 1 : AF_NOP - 1)) % AF_NOP); af_paint(af_y(sel), af_y(sel) + af_h(sel), 0); continue; }
      if (key != KEY_CTRL_EXE && key != KEY_CTRL_OK && key != KEY_CTRL_UP && key != KEY_CTRL_DOWN && key != KEY_CTRL_EXIT && key != KEY_CTRL_AC && key != KEY_CTRL_QUIT) continue;
    }
    if (key == KEY_CTRL_EXE || key == KEY_CTRL_OK) {
      if (sel < n - 1) ++sel;
      else if (const char * c = af_call(k, &sel)) return c;
    }
    else if (key == KEY_CTRL_EXIT || key == KEY_CTRL_AC) {
      const bool pw = sp[sel] == '{';
      if (!strcmp(s, pw ? PW0 : "")) return 0;
      strcpy(s, pw ? PW0 : "");
      caret[sel] = pw ? 6 : 0;
    }
    else if (key == KEY_CTRL_QUIT) return 0;
    else if (key == KEY_CTRL_UP || key == KEY_CTRL_DOWN) { // in a fraction, else to the field above or below
      const int up = key == KEY_CTRL_UP, q = mi_move(s, strlen(s), caret[sel], up ? 2 : 3, m);
      if (q >= 0) caret[sel] = q;
      else if (up ? sel > 0 : sel < n - 1) sel += up ? -1 : 1;
    }
    else if (key == KEY_CTRL_F3 || key == KEY_CTRL_F4 || key == KEY_CTRL_SYMB) {
      const char * t = 0;
      int back = 0;
      af_nest = 1;
      const int a = focus_popover(key, &t, &back);
      af_nest = 0;
      const int len = strlen(s), tl = t ? strlen(t) : 0;
      if (a == FA_NONE) next = back;
      if (a == FA_INSERT && tl && len + tl < AF_W) {
        memmove(s + caret[sel] + tl, s + caret[sel], len - caret[sel] + 1);
        memcpy(s + caret[sel], t, tl);
        caret[sel] += tl - back;
      }
      af_layout(sp, sel, caret[sel]);
      af_paint(ST, SBOT, 1);
      focus_bar_redraw();
      open_tab(af_tab, 0);
      continue;
    }
    else if (!af_edit(s, &caret[sel], key, m)) continue;
    af_sel = (signed char)sel;
    af_layout(sp, sel, caret[sel]);
    const int y = af_y(sel), hy = SBOT - AF_BOT;
    af_paint(y, y + af_h(sel), 0);
    if (os != sel) {
      af_layout(sp, os, -1);
      af_paint(af_y(os), af_y(os) + af_h(os), 0);
    }
    if (os != sel || oe || af_err) af_paint(hy, hy + AF_BOT, 0);
  }
}

// the algebra menu's forms of one function open empty, and leave the calculus forms their curve
static const char * app_form(int k) {
  if (k < AF_SQ || k == AF_PC || k == AF_CB) return form_run(k); // (f and g stay, to combine them another way)
  char f[AF_W], g[AF_W];
  strcpy(f, af_val[AF_F]); strcpy(g, af_val[AF_G]);
  af_val[AF_F][0] = af_val[AF_G][0] = af_val[AF_V][0] = 0;
  const char * r = form_run(k);
  strcpy(af_val[AF_F], f); strcpy(af_val[AF_G], g);
  return r;
}

// ------------------------------------------------------------------ the themes
// more > Themes: the themes as a grid in the more card's place, each tile in its own colors
// (palette entries lent by KhiCAS's screens: ui_borrow): its name, four of its colors; the one
// selected shows at once, on the whole screen. enter or its digit keeps it, clear the one before.
enum { TW = 150, THH = 29, TY = PT };
static void theme_inks() { // the tiles' lent entries
  static const unsigned char dot[4] = {UC_ACC, UC_RED, UC_ORANGE, UC_GREEN};
  for (int k = 0; k < UI_NTHEMES; ++k) {
    const ui_theme & t = *ui_themes[k];
    const int b = 32 + 8 * k;
    ui_borrow(b, t.rgb[UC_BG]);
    ui_borrow_mix(b + 1, t.rgb[UC_BG], t.rgb[UC_INK], 1); ui_borrow_mix(b + 2, t.rgb[UC_BG], t.rgb[UC_INK], 2);
    ui_borrow(b + 3, t.rgb[UC_INK]);
    for (int j = 0; j < 4; ++j) ui_borrow(b + 4 + j, t.rgb[dot[j]]);
  }
}
static void theme_tile(int k, int on) {
  const int x = X0 + (k & 1) * TW, y = TY + k / 2 * THH, b = 32 + 8 * k, w = TW - 8, x1 = x;
  const unsigned char ink[4] = {(unsigned char)b, (unsigned char)(b + 1), (unsigned char)(b + 2), (unsigned char)(b + 3)};
  ui_clip(x, y, x + w, y + THH);
  ui_fill(x, y, w, THH, ui_col(1, UC_BG));
  ui_fill(x1, y + 4, w, THH - 8, ui_col(1, on ? UC_ACC : UC_LINE)); // (its frame; the one shown: 2 px)
  ui_fill(x1 + 1 + on, y + 5 + on, w - 2 - 2 * on, THH - 10 - 2 * on, (unsigned char)b);
  ui_draw_text(&ui_tr12, ui_theme_names[k], -1, x1 + 12, y + THH / 2 + 4, ink, 0);
  for (int j = 0; j < 4; ++j) // accent, red, orange, green
    ui_fill(x1 + w - 60 + 13 * j, y + THH / 2 - 4, 8, 8, (unsigned char)(b + 4 + j));
  ui_noclip();
}
static void theme_paint(int sel, int y0, int y1, int all) { // rows [y0, y1): the card (all), its tiles
  const int rows = ui_band_open(48);
  for (int b = y0; b < y1; b += rows ? rows : y1 - y0) {
    const int e = rows && b + rows < y1 ? b + rows : y1;
    if (rows) { ui_band_begin(b, e); ui_band_load(); }
    else ui_clip(0, b, UI_W, e);
    if (all) page_bg("Themes");
    for (int k = 0; k < UI_NTHEMES; ++k) {
      const int y = TY + k / 2 * THH;
      if (y < e && y + THH > b) theme_tile(k, k == sel);
    }
    if (rows) ui_band_end();
    ui_noclip();
    key_latch();
  }
}
// the grid on tab id, in the place of the menu shown there
static void theme_card(int id) {
  const int k0 = focus_theme();
  int sel = k0;
  theme_inks();
  theme_paint(sel, ST, SBOT, 1);
  open_tab(id, 0);
  for (;;) {
    int key;
    GetKey(&key);
    if (key == KEY_CTRL_SHIFT || key == KEY_CTRL_ALPHA) continue;
    int ns = sel, done = 0;
    if (key == KEY_CTRL_EXIT || key == KEY_CTRL_AC || key == KEY_CTRL_F5 || key == KEY_CTRL_QUIT) { ns = k0; done = 1; }
    else if (key == KEY_CTRL_EXE || key == KEY_CTRL_OK) done = 2;
    else if (key >= KEY_CHAR_1 && key <= KEY_CHAR_9) { ns = key - KEY_CHAR_1; done = 2; }
    else if (key == KEY_CHAR_0) { ns = 9; done = 2; }
    else if (key == KEY_CTRL_LEFT || key == KEY_CTRL_RIGHT) ns = sel ^ 1;
    else if (key == KEY_CTRL_UP) ns = sel >= 2 ? sel - 2 : sel + UI_NTHEMES - 2;
    else if (key == KEY_CTRL_DOWN) ns = sel + 2 < UI_NTHEMES ? sel + 2 : sel & 1;
    if (ns != sel) { // that theme at once, everywhere
      ui_set_theme(ui_themes[ns]);
      theme_inks();
      const int o = TY + sel / 2 * THH, n = TY + ns / 2 * THH;
      sel = ns;
      if (!done) { theme_paint(sel, o, o + THH, 0); if (n != o) theme_paint(sel, n, n + THH, 0); }
    }
    if (done) {
      if (done == 2) focus_set_theme(sel); // (kept: saved)
      return;
    }
  }
}

static signed char pop_last[6], sub_last[4]; // (DeltaCE) each menu opens on the item picked last (sub_last: the applications' card, the vectors' card, its forms)
static int sub_slot(const fm_menu * sub) {
#ifdef FLOWCE_VECTORS
  if (sub == &M_VEC) return 1;
  if (sub == &M_VAPPS) return 2;
#endif
  if (sub == &M_AAPPS) return 3;
  return 0;
}
int focus_popover(int key, const char ** text, int * back) {
  int id = key == KEY_CTRL_SYMB ? 5 : key - KEY_CTRL_F1;
  if (id < 0 || id > 5) return FA_NONE;
  const fm_menu * sub = 0; // the card opened from a card (the calculus card's applications)
  for (;;) {
    const fm_menu & m = sub ? *sub : MENUS[id];
    const int ss = sub_slot(sub), sel = sub ? (sub_last[ss] < m.n ? sub_last[ss] : 0) : pop_last[id] < m.n ? pop_last[id] : 0;
    static const char * const NAME[] = {"Algebra", "Calculus", "Trig", "Symbols", "More", "Math", "Applications", "Vectors", "Vectors, lines, curves", "Applications"};
    title = NAME[sub ? 6 + ss : id];
    geometry(m);
    prepare_kept(m, sub ? 6 + ss : id);
    open_page(m, id, 0, sel);
    cur = id;
    int r = run_keys(m, sel, fk_pop), res = FA_NONE;
    if (r >= 0) {
      if (sub) sub_last[ss] = (signed char)r; else pop_last[id] = (signed char)r;
      const fm_item & it = m.items[r];
      *text = it.text; *back = it.back;
      res = it.act ? it.act : FA_INSERT;
    }
    if (res == FA_VALUE) { // the value at x: its form on an empty line; in a longer one, its text there
      res = FA_INSERT;
      if (!af_nest && !focus_view && focus_form_line && !*focus_form_line) {
        drop_pl();
        af_tab = (signed char)id;
        if (!(*text = app_form(AF_VALUE))) { focus_form_line = ""; continue; }
        close_page(0, 1);
        return FA_RUN;
      }
    }
    if (res == FA_PW && (af_nest || focus_view || (focus_form_line && *focus_form_line && strncmp(focus_form_line, "cases(", 6)))) res = FA_INSERT; // (in a longer line: its template)
    if (res == FA_DQ || res == FA_CB || res == FA_PW || res == FA_IV || res == FA_SQ || res == FA_LN) { // the algebra menu's application (not over a form: nothing)
      const int f = res == FA_CB ? AF_CB : res == FA_PW ? AF_PC : res == FA_IV ? AF_IV : res == FA_SQ ? AF_SQ : res == FA_LN ? AF_LN : AF_DQ;
      res = FA_NONE;
      if (!af_nest && !focus_view) {
        drop_pl();
        af_tab = (signed char)id;
        if (!(*text = app_form(f))) { focus_form_line = ""; continue; }
        close_page(0, 1);
        return FA_RUN;
      }
    }
    if ((sub == &M_APPS || ss == 2) && r >= 0) { // an application: its form in the card's place; closed, the
      drop_pl();                  // applications' card again
      af_tab = (signed char)id;
      if ((*text = app_form(ss == 2 ? AF_VEC + r : r))) {
        close_page(0, 1);
        return FA_RUN;
      }
      continue;
    }
    if (res == FA_AAPPS) { drop_pl(); sub = &M_AAPPS; continue; }
    if ((res == FA_APPS || res == FA_VEC || res == FA_VAPPS) && !af_nest) { // the applications' menu in its place
      drop_pl();
#ifdef FLOWCE_VECTORS
      sub = res == FA_VEC ? &M_VEC : res == FA_VAPPS ? &M_VAPPS : &M_APPS;
#else
      sub = &M_APPS;
#endif
      continue;
    }
    if (res == FA_THEME) { // the themes' grid in the card's place (not over a form: nothing)
      res = FA_NONE;
      if (!af_nest)
      {
        drop_pl();
        theme_card(id);
        close_page(0, 1);
        ui_borrow_end(); // (the tiles gone)
        return FA_NONE;
      }
    }
    if (r < -1 && af_nest) { // over a form: it is repainted before that card opens (app_form)
      drop_pl();
      *back = -1 - r;
      return FA_NONE;
    }
    if (r < -1 && !focus_view) { // another menu's key: its page drawn over this one
      drop_pl();
      over = 1;
      id = -2 - r;
      sub = 0;
      continue;
    }
    // the card's rows are repainted from the stage (not under the command search, which covers
    // the screen at once, nor for a template: the console draws the line it went to, all of the screen)
    close_page(0, res != FA_CATALOG && res != FA_INSERT);
    if (!af_nest)
    if (res == FA_INSERT) focus_invalidate();
    if (r > -2) return res;
    id = -2 - r;
    sub = 0;
  }
}
