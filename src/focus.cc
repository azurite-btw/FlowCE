// focus.cc - the Focus interface of the console (focus.h; the design and its prototype are in
// notes/ui). The console's lines are read as entries (an input line and its output lines); the
// edit line is drawn large and centered, entries are stacked above it, the last result is shown
// large right after an evaluation. Cursor moves into the history select an entry (its input or
// its result). All text is drawn with ui_math (STIX Two, 4 shades) and ui_font (Atkinson).
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef TICE
#include <time.h>              // clock (before console.h: giac's first.h defines a clock macro)
#endif
#include "console.h"           // Line[], Last_Line, Cursor, menus; maps std to ustl
#include "focus.h"
#include "ui_gfx.h"
#include "ui_font.h"
#include "ui_fontdata.h"
#include "ui_math.h"
#include "mathedit.h"          // me_key
#ifdef TICE
#include <sys/power.h>
#include <sys/lcd.h>             // (the palette)
#include <sys/rtc.h>
#endif

#ifdef TICE
extern "C" { extern volatile char oom_soft; } // allocator_custom.c: malloc returns 0 when memory is short
#else
static char oom_soft;
#endif
extern "C" int os_get_angle_unit();
extern "C" int os_key_flags();      // k_csdk.c: 1 2nd, 2 alpha, 4 alpha lock, 8 lowercase
bool console_edit2d();              // console.cc: the edit line is math (not Python)
extern "C" bool console_python_mode(); // main.cc: Python syntax (KhiCAS build's status bar)
int console_caret();                // console.cc: caret index in the edit line, -1 if in the history
extern const char * console_form_name; // main.cc: the form F4 last gave (console_form_of)
bool console_form_check(const char * s); // main.cc: s shows the check of an antiderivative (no + C)
bool console_form_of(const char * s);
int console_forms_known(const char * s); // main.cc: F4 has other forms of s (worked out while idle): 1, 0 none, -1 not known
bool console_forms_warm(int l);
const char * console_form_steps(const char * s); // main.cc: F4's form on line s has steps: their input
extern const char * steps_why; // steps.cc: which test the series just summed converges by
extern const char * console_approx_for; // main.cc: the decimal value of that printed result
extern bool answer_simplify_on;     // answer.cc: Simplify answers (mode) is on, as last read
const char * console_approx();
std::string interval_text(const char * s); // answer.cc: an inequality's answer in interval notation
int console_answer_row(const char ** lab, signed char * idx); // console.cc: the answer's likeliest actions (the row under it)

// what a result line shows: giac prints the lists of solve as list[a,b], shown [a,b]
static const char * shown(const char * s) { return s && !strncmp(s, "list[", 5) ? s + 4 : s; }
const char * console_fkey_label(int layer, int k); // console.cc: F-key label (layer 0, 2nd, alpha)

// timing probe for tools/emu (sampled with peek): the step of the drawing in progress, 0 when done
extern "C" { volatile unsigned char focus_phase; }
static int theme_i; // the theme, of ui_themes (more > Themes: focus_set_theme)
static int matrix_grid(const char * r, int top, int maxh, int maxw, int lv0, int right, int draw);
enum { NMSG = 2 };

enum { SB = 16, MB = 22, ST = SB, SBOT = UI_H - MB, SH = SBOT - ST, PEEK = 20, HB = SBOT - PEEK, MAXE = 64, // (HB: the history's entries end there, its keys under them)
      
       IN_LV = 5, OUT_LV = 3, HERO_LV = 1, W_IN = 284, W_OUT = 292, IN_MAXH = 34, TOP = 0, HX = 12 };

static int hero_last;      // the last result is shown large (until edited or cleared)
static int hero_lv = HERO_LV;
static int hscroll;        // history mode: top of the view in the entry column
static char smsg[40];      // status bar message

static unsigned char col(int c) { return ui_col(0, c); }
static const unsigned char * ramp(int fg, int bg) { return ui_ramp(0, fg, bg); }

// ------------------------------------------------------------------ fitted layouts (cached)
struct fitc { const char * p; unsigned hash; signed char maxlv, lv; short maxw, maxh, flags, w, a, d; };
enum { NFC = 72 }; // history lines + the hero: a miss costs 1-3 mi_build
// heap, allocated on first use: KhiCAS's static data must fit the 8400 bytes of pixelShadow
static fitc * FC;
static int fcn;
static unsigned shash(const char * s, int n = -1) { unsigned h = 5381; while (n-- && *s) h = h * 33 + (unsigned char)*s++; return h; } // (its first n chars, -1: all)
// built layouts of the last strings drawn: a banded repaint draws an entry once per band
enum { NLC = 16 }; // a screen of entries (input and result) plus the hero
struct lckey { const char * p; unsigned hash; signed char lv; char flags; };
static lckey LCK[NLC];
static mi_layout * LCL; // heap (new[]: no static constructors in KhiCAS)
static int lcn;
static mi_layout & lc_slot(const char * s, unsigned h, int lv, int flags) { // (the oldest one)
  if (!LCL) LCL = new mi_layout[NLC];
  int i = lcn;
  lcn = (lcn + 1) % NLC;
  LCK[i].p = s; LCK[i].hash = h; LCK[i].lv = (signed char)lv; LCK[i].flags = (char)flags;
  return LCL[i];
}
static const mi_layout & layout_of(const char * s, int lv, int flags, int n) {
  unsigned h = shash(s, n);
  if (LCL)
    for (int i = 0; i < NLC; ++i)
      if (LCK[i].p == s && LCK[i].hash == h && LCK[i].lv == lv && LCK[i].flags == flags) return LCL[i];
  mi_layout & L = lc_slot(s, h, lv, flags);
  mi_build(s, n < 0 ? strlen(s) : n, -1, ui_math_metrics(lv, flags), L);
  return L;
}
static fitc fitted(const char * s, int maxlv, int maxw, int maxh, int flags, int n = -1) { // (n: its first n chars)
  unsigned h = shash(s, n);
  if (!FC) FC = (fitc *)calloc(NFC, sizeof(fitc));
  for (int i = 0; i < NFC; ++i) {
    const fitc & c = FC[i];
    if (c.p == s && c.hash == h && c.maxlv == maxlv && c.maxw == maxw && c.maxh == maxh && c.flags == flags)
      return c;
  }
  fitc & c = FC[fcn];
  fcn = (fcn + 1) % NFC;
  mi_layout L;
  c.lv = (signed char)ui_math_fit(s, n < 0 ? strlen(s) : n, -1, maxlv, maxw, maxh, flags, L);
  c.p = s; c.hash = h; c.maxlv = (signed char)maxlv; c.maxw = (short)maxw; c.maxh = (short)maxh;
  c.flags = (short)flags; c.w = L.width; c.a = L.asc; c.d = L.desc;
  // the layout kept for drawing it (built again there: one mi_build more per new entry)
  mi_layout & K = lc_slot(s, h, c.lv, flags);
  K.ops.swap(L.ops); K.width = L.width; K.asc = L.asc; K.desc = L.desc; K.cx = L.cx; K.cy = L.cy; K.ch = L.ch;
  return c;
}
static void draw_math(const char * s, const fitc & c, int x, int base, int ink, int bg, int flags, int n = -1) {
  ui_math_draw(layout_of(s, c.lv, flags, n), s, c.lv, x, base, 0, ink, bg, UC_ACC);
}

// A whole line that is one call of a menu function with a plain name is shown as its first argument, the
// function being named apart (the status bar while it is typed, the strip over an answer, the history):
// solve(x^2=4,x) is x^2=4, "Solve for x"; solve([a,b],[x,y]) the equations after a brace, "Solve for x,y";
// subst(f,x=2) is f, "Value at x=2". The text itself stays the call.
struct fnview { const char * s; int off, n; const char * name, * sep; int vo, vn, fl, extra; const char * want; }; // s[off, off+n): the argument;
  // sep: the word before a second one, s[vo, vo+vn), shown with the name (0: none); fl: MI_F_SYSTEM; extra: it has more commas than it needs
  // (subst: s[off, off+n) is the whole call, drawn as f | x=2)
struct fndef { const char * f, * name, * sep; char c0; const char * want; char whole; }; // c0: its commas (sep 0: any number, all shown); want: what to type (0: an expression); whole: from a menu it takes the whole line, wherever the caret is
  // (Not here: a function of 3 arguments and more, whose boxes name them.)
static const char T_MAT[] = "Type a matrix, like [[1,2],[3,4]]", T_LIST[] = "Type a list, like [3,1,2]", T_INT[] = "Type a whole number",
  T_NUM[] = "Type a number", T_CPX[] = "Type a complex number, like 2+3i", T_NUMS[] = "Type two numbers or more";
static const fndef FNS[] = {
  {"solve(", "Solve", " for ", 1, "Type an equation; a comma adds another", 1},
  {"subst(", "Value", 0, 1, "Type an expression, then the value of x", 1},
  {"factor(", "Factor", 0, 0, 0, 1},
  {"expand(", "Expand", 0, 0, 0, 1},
  {"simplify(", "Simplify", 0, 0, 0, 1},
  {"partfrac(", "Partial fractions", 0, 0, "Type a fraction, like 1/(x^2-1)", 1},
  {"analyze(", "Analyze", 0, 0, "Type a function of x", 1},
  {"tangent(", "Tangent line", " at x = ", 1, "Type a function, then the value of x", 1},
  {"diffquot(", "Difference quotient", 0, 0, "Type a function of x", 1},
  {"invf(", "Inverse", 0, 0, "Type a function of x; a comma: x>=0", 1},
  {"canonical_form(", "Complete the square", 0, 0, "Type a quadratic, like x^2+6x+5", 1},
  {"lineeq(", "Line through", 0, 1, "Type two points: [1,2],[3,4]", 1},
  {"combfg(", "Combine", 0, 0, "Type f(g(x)), then f=... and g=...", 1},
  {"implicitdiff(", "Implicit dy/dx", " in ", 2, "Type an equation in x and y", 1},
  {"iquorem(", "Divide", 0, 1, "Type two whole numbers or polynomials"},
  {"ifactor(", "Prime factors", 0, 0, T_INT, 1},
  {"gcd(", "GCD", 0, 1, "Type two numbers or polynomials"},
  {"isprime(", "Is prime?", 0, 0, T_INT, 1},
  {"nextprime(", "Next prime", 0, 0, T_INT},
  {"egcd(", "Bezout", 0, 1, "Type a, b; for au+bv=c, a comma and c"},
  {"exact(", "Exact", 0, 0, "Type a decimal"},
  {"approx(", "Decimal", 0, 0, 0},
  {"floor(", "Floor", 0, 0, T_NUM},
  {"ceil(", "Ceiling", 0, 0, T_NUM},
  {"round(", "Round", 0, 0, T_NUM},
  {"sign(", "Sign", 0, 0, T_NUM},
  {"max(", "Maximum", 0, 1, T_NUMS},
  {"min(", "Minimum", 0, 1, T_NUMS},
  {"arg(", "Argument", 0, 0, T_CPX},
  {"re(", "Real part", 0, 0, T_CPX},
  {"im(", "Imaginary part", 0, 0, T_CPX},
  {"conj(", "Conjugate", 0, 0, T_CPX},
  {"csolve(", "Complex solutions", " for ", 1, "Type an equation", 1},
  {"cfactor(", "Complex factors", 0, 0, 0, 1},
  {"cpartfrac(", "Complex partial fractions", 0, 0, 0, 1},
  {"pcoeff(", "From roots", 0, 0, "Type a list of roots, like [1,2]"},
  {"det(", "Determinant", 0, 0, T_MAT},
  {"ranm(", "Random matrix", 0, 1, "Type the rows, then the columns"},
  {"rref(", "Row reduce", 0, 0, T_MAT},
  {"curl(", "Curl", 0, 0, "Type a field, like [x*y,y*z,x*z]"},
  {"div(", "Divergence", 0, 0, "Type a field, like [x*y,y*z,x*z]"},
  {"crit(", "Critical points", 0, 0, "Type a function of x and y"},
  {"tran(", "Transpose", 0, 0, T_MAT},
  {"egvl(", "Eigenvalues", 0, 0, T_MAT},
  {"egv(", "Eigenvectors", 0, 0, T_MAT},
  {"randint(", "Random integer", 0, 1, "Type the lowest number, then the highest"},
  {"binomial(", "Binomial", 0, 1, "Type n, then k: ways to choose k of n"},
  {"range(", "Range", 0, 0, "Type the start, then the end (left out)"},
  {"len(", "Length", 0, 0, T_LIST},
  {"append(", "Append", 0, 1, "Type a list, then the item to add"},
  {"ranv(", "Random list", 0, 0, "Type how many numbers"},
  {"sort(", "Sort", 0, 0, T_LIST},
  {"apply(", "Apply", 0, 1, "Type a function, then a list"},
  {"desolve(", "Diff. equation", " in ", 2, "Type an equation, like y'=x*y", 1},
  {"laplace(", "Laplace", " in ", 2, "Type a function of t", 1},
  {"ilaplace(", "Inverse Laplace", " in ", 2, "Type a function of s", 1},
  {"fsolve(", "Solve in decimals", " for ", 1, "Type an equation", 1},
  {"resultant(", "Resultant", 0, 1, "Type two polynomials"},
  {"propfrac(", "Long division", 0, 0, "Type a fraction, like (x^2+1)/(x-1)", 1},
  {"degree(", "Degree", 0, 0, "Type a polynomial"},
  {"lcm(", "LCM", 0, 1, "Type two numbers or polynomials"},
  {"idivis(", "Divisors", 0, 0, T_INT},
  {"powmod(", "Power mod", 0, 2, "Type a, the power n, then m"},
  {"mean(", "Mean", 0, 0, T_LIST},
  {"median(", "Median", 0, 0, T_LIST},
  {"stddev(", "Standard deviation", 0, 0, T_LIST},
  {"variance(", "Variance", 0, 0, T_LIST},
  {"charpoly(", "Characteristic poly", " in ", 1, T_MAT},
  {"inv(", "Inverse", 0, 0, T_MAT},
  {"trace(", "Trace", 0, 0, T_MAT},
  {"angle(", "Angle between", 0, 1, "Type two vectors, like [1,2],[3,4]"},
  {"hex(", "Hexadecimal", 0, 0, T_INT},
  {"bin(", "Binary", 0, 0, T_INT},
};
enum { FNW = 40 }; // ("Implicit dy/dx in ", 17 letters, the caret)
static bool fn_view(const char * s, fnview & v, bool edit = false) { // (edit: a second argument of any length, it is drawn in the line)
  for (unsigned k = 0; k < sizeof(FNS) / sizeof(*FNS); ++k) {
    const fndef & f = FNS[k];
    const int l = *s == *f.f ? strlen(f.f) : 0;
    if (!l || strncmp(s, f.f, l)) continue;
    int d = 0, i = l, c = 0, at = 0, z = 0; // at: the first comma; z: the end of the first group
    for (; s[i]; ++i) {
      if (s[i] == '"') return false;
      if (s[i] == '(' || s[i] == '[' || s[i] == '{') ++d;
      else if (s[i] == ')' || s[i] == ']' || s[i] == '}') { if (!d--) break; if (!d && !z) z = i; }
      else if (s[i] == ',' && !d && !c++) at = i;
    }
    v.sep = c ? f.sep : 0; // (solve(z^2=1), without its letter)
    if (s[i] != ')' || s[i + 1]) return false;
    // shortcut: a second argument too long for the strip shows the call: draw its end there if it ever matters
    if (v.sep && (c > f.c0 || ((!edit || s[l] == '[') && (int)(strlen(f.name) + strlen(f.sep)) + i - at > FNW - 4))) return false;
    v.extra = c > f.c0;
    v.s = s; v.off = l; v.n = (v.sep ? at : i) - l; v.name = f.name; v.want = f.want ? f.want : "Type an expression"; v.vo = v.sep ? at + 1 : i; v.vn = i - v.vo; v.fl = f.want == T_LIST ? MI_F_LIST : 0;
    if (mi_drawn_as_template(f.f, l - 1, c + 1)) { v.off = v.extra = v.vn = 0; v.vo = v.n = i + 1; }
    if (!k && c && s[l] == '[') { // a system
      if (z != at - 1 || s[at + 1] != '[' || s[i - 1] != ']' || i - at < 3) return false;
      ++v.off; v.n -= 2; ++v.vo; v.vn -= 2; v.fl = MI_F_SYSTEM;
    }
    return true;
  }
  return false;
}
// the function's name as words ("Solve for x"): b of FNW
static void fn_words(const fnview & v, char * b, bool apart = true) { // (apart: x, y)
  strcpy(b, v.name);
  if (v.sep) { strcat(b, v.sep); strncat(b, v.s + v.vo, v.vn); }
  if (apart)
    for (char * p = b; (p = strchr(p, ',')) && strlen(b) < FNW - 1; p += 2) { memmove(p + 2, p + 1, strlen(p)); p[1] = ' '; }
}
// ... for the edit line, with the caret in it (or not on it): before the name or after the ) the call is shown
static bool fn_edit(const char * s, int caret, fnview & v) {
  return s && fn_view(s, v, true) && (caret < 0 || (caret >= v.off && caret <= v.off + v.n) || (v.sep && caret >= v.vo && caret <= v.vo + v.vn));
}
// the second argument in the header: letters only ("Solve for x"), the caret not in it. Else it is drawn in the
// line after its comma, with the header the name alone (fsolve(cos(x)=1,x=0..20): typed in the header, it was not seen)
static bool fn_plain(const fnview & v) {
  if (!v.vn || (int)(strlen(v.name) + strlen(v.sep)) + v.vn > FNW - 5) return false;
  for (int i = 0; i < v.vn; ++i) if (!isalpha((unsigned char)v.s[v.vo + i]) && v.s[v.vo + i] != ',') return false;
  return true;
}
static bool fn_line(fnview & v, int caret) { // v is then both arguments (a system's letters: always in the header)
  if (!v.sep || (v.fl & MI_F_SYSTEM) || (caret <= v.off + v.n && fn_plain(v))) return false;
  v.n = v.vo + v.vn - v.off; v.sep = 0; v.fl = 0;
  return true;
}
int focus_fn_named(const char * s) {
  for (unsigned k = 0; k < sizeof(FNS) / sizeof(*FNS); ++k) if (!strncmp(s, FNS[k].f, strlen(FNS[k].f))) return 1 + FNS[k].whole;
  return 0;
}
int focus_fn_arg(const char * s, int * off, int * n) {
  fnview v;
  if (!fn_view(s, v, true) || !v.off) return 0; // (floor and its kind are drawn: they stay in the line)
  *off = v.off; *n = v.n;
  return v.fl & MI_F_SYSTEM ? 2 : 1;
}
int focus_fn_end(const char * s, bool start) {
  fnview v;
  if (!fn_view(s, v, true)) return -1;
  return start ? v.off : v.sep && v.vn && !fn_plain(v) ? v.vo + v.vn : v.off + v.n;
}
int focus_move(const char * s, int caret, int dir) { // mi_move on the line as drawn
  fnview v;
  const int len = strlen(s);
  if (fn_edit(s, caret, v)) {
    if ((v.fl & MI_F_SYSTEM) && caret > v.off + v.n) { // (a system's letters)
      if (dir >= 2) return -1;
      if (caret == (dir ? v.vo + v.vn : v.vo)) return dir ? caret : v.off + v.n;
      return caret + (dir ? 1 : -1);
    }
    fnview w = v;
    fn_line(w, caret);
    const int p = caret - w.off, q = mi_move(s + w.off, w.n, p, dir, focus_metrics());
    if (q < 0) return q;
    if (q != p) return q + w.off;
    if (dir >= 2) return caret;
    return dir && w.sep ? v.vo + v.vn : caret; // (off its end: to the second argument's, never out of the call)
  }
  if (dir < 2 && fn_view(s, v, true)) { // back into it, not between its brackets
    if (dir && caret < v.off) return v.off;
    if (caret > v.vo) return v.vo + v.vn;
  }
  return mi_move(s, len, caret, dir, focus_metrics());
}
static int bracket(char c) { return c == '(' || c == '[' || c == '{' ? 1 : c == ')' || c == ']' || c == '}' ? -1 : 0; }
static int items(const char * s, int n) { // of the list s[0, n), its brackets left out
  int c = 1, d = 0;
  for (int i = 0; i < n; ++i) { d += bracket(s[i]); c += s[i] == ',' && !d; }
  return c;
}
static void put_solve(char * s, const std::string & eq, const std::string & let) { // one equation: without the lists
  const bool sys = items(eq.c_str(), eq.size()) > 1;
  strcpy(s, ((sys ? "solve([" : "solve(") + eq + (sys ? "],[" : ",") + let + (sys ? "])" : ")")).c_str());
}
// a comma or a closing bracket typed in such a line, where me_key would leave the function or make it a call that is
// not one of these. A comma: the next input. Solve: one more equation, and a letter for it; implicitdiff: the
// letters. A bracket never goes out of the function. false: not handled
bool focus_fn_key(char * s, int cap, int * caret, int key) {
  fnview v;
  int p = *caret;
  if (!fn_edit(s, p, v)) return false;
  const int end = v.off + v.n;
  if (key != ',') {
    const int n = strlen(s), hi = p <= end ? end : v.vo + v.vn;
    if (!me_key(s, cap, caret, key)) return false;
    if ((int)strlen(s) == n && *caret > hi) *caret = hi;
    return true;
  }
  if (!v.sep) return false;
  if (p > end) {
    if (*v.name == 'I') return true; // (its two letters only)
    if (v.fl & MI_F_SYSTEM) return false;
    p = end;
  }
  for (int i = p - 1, d = 0; i >= v.off; --i) {
    const int b = bracket(s[i]);
    if (b <= 0 || d) { d -= b; continue; }
    if (i == v.off || !me_one(s, i)) return false; // (in a call or a list: its comma)
    for (int k = 0; (k += bracket(s[p])) >= 0; ++p) ; // out of the exponent, the denominator, sin(
    ++p;
  }
  if (*s != 's') { *caret = v.vo + v.vn; return true; }
  if ((v.fl & MI_F_SYSTEM) && s[p] == ',' && (p + 1 == end || s[p + 1] == ',')) { *caret = p + 1; return true; } // (the next one is empty)
  std::string let(s + v.vo, v.vn);
  if (v.vn && items(s + v.off, v.n) == items(let.c_str(), v.vn)) { // x,y: then z; x,y,z: then t
    char c = let[v.vn - 1];
    if (c < 'a' || c > 'z') c = 'w';
    for (int k = 0; k < 26 && (strchr(let.c_str(), c) || c == 'e' || c == 'i'); ++k) c = c == 'z' ? 't' : c == 'w' && k > 3 ? 'a' : c + 1;
    let += ','; let += c;
  }
  if (v.n + (int)let.size() + 16 >= cap) return true;
  put_solve(s, std::string(s + v.off, p - v.off) + "," + std::string(s + p, end - p), let);
  *caret = 7 + p - v.off + 1;
  return true;
}
// DEL where me_backspace would leave half of the call: an empty input goes with its comma (an equation with its
// letter, down to a single one); at the start of a system's equations they stay alone, at the start of the letters
// the caret goes back to the equations. false: not there
bool focus_fn_del(char * s, int * caret) {
  fnview v;
  const int p = *caret;
  if (!fn_edit(s, p, v)) return false;
  const int lo = v.sep && p > v.off + v.n ? v.vo : v.off, hi = lo == v.vo ? v.vo + v.vn : v.off + v.n;
  if (p > lo && s[p - 1] == ',' && (p == hi || s[p] == ',') && items(s + lo, p - lo) > items(s + lo, p - 1 - lo)) {
    if ((v.fl & MI_F_SYSTEM) && lo == v.off) {
      int l = v.vn;
      if (items(s + lo, v.n) == items(s + v.vo, l)) while (l && s[v.vo + --l] != ',') ;
      put_solve(s, std::string(s + lo, p - 1 - lo) + std::string(s + p, hi - p), std::string(s + v.vo, l));
      *caret = (strncmp(s, "solve([", 7) ? 6 : 7) + p - 1 - lo;
      return true;
    }
    if (!(v.fl & MI_F_SYSTEM) && v.extra) { memmove(s + p - 1, s + p, strlen(s + p) + 1); *caret = p - 1; return true; }
  }
  if (*s != 's' && v.sep && p == v.vo && !v.vn) { memmove(s + p - 1, s + p, strlen(s + p) + 1); *caret = p - 1; return true; } // (csolve(8,), laplace(8,): the letter is optional)
  if (!(v.fl & MI_F_SYSTEM)) return false;
  if (p == v.vo) { *caret = v.off + v.n; return true; }
  if (p != v.off) return false;
  memmove(s, s + v.off, v.n);
  s[(int)strspn(s, ",") >= v.n ? 0 : v.n] = 0;
  *caret = 0;
  return true;
}

// 2nd clear: the function goes, what it was used on stays, analyze(x^2-4x) -> x^2-4x: the expression alone where
// it takes one (without the letter, the point), else its arguments. false: no such line
bool focus_fn_drop(char * s, int * caret) {
  fnview v;
  if (!fn_view(s, v, true)) return false;
  int at = v.off, n = v.n;
  if (!at) { at = strchr(s, '(') + 1 - s; n = strlen(s) - 1 - at; } // (drawn as a whole: subst)
  if (focus_fn_named(s) == 2 && !(v.fl & MI_F_SYSTEM))
    for (int i = 0, d = 0; i < n; ++i) { d += bracket(s[at + i]); if (s[at + i] == ',' && !d) n = i; }
  const int p = *caret - at;
  memmove(s, s + at, n);
  s[(int)strspn(s, ",") >= n ? 0 : n] = 0; // (empty boxes: an empty line)
  n = strlen(s);
  *caret = p < 0 ? 0 : p > n ? n : p;
  return true;
}

// messages ("Done", "f(x) defined", warnings) rather than math
static bool is_text(const char * s) {
  if (!*s) return true;
  if (s[0] == '"' && s[1] == '/' && s[2] == '/') return true; // an error: "// Error: ..."
  if (*s == '"' || strstr(s, "cases(")) return false; // (x<0 or x>3 in a piecewise function: math)
  for (const char * p = s; *p; ++p)
    if (*p == ' ' && ((p[1] | 32) >= 'a' && (p[1] | 32) <= 'z') && p > s && p[-1] != ',') return true;
  { // a word, then a space: words too ("converges (p-series)", "diverges (to -infinity)": drawn as math, p - series)
    const char * p = s;
    while (*p >= 'a' && *p <= 'z') ++p;
    if (p - s >= 3 && *p == ' ') return true;
  }
  if (*s >= 'A' && *s <= 'Z') {
    const char * p = s + 1;
    while (*p >= 'a' && *p <= 'z') ++p;
    if (!*p && p - s > 2) return true;
  }
  return false;
}
// an antiderivative: integrate(f,x) or int(f,x) with 2 arguments (or 1: in x): its result gets "+ C"
static bool is_antideriv(const char * s) {
  while (*s == ' ') ++s;
  const char * p = !strncmp(s, "integrate(", 10) ? s + 10 : !strncmp(s, "int(", 4) ? s + 4 : 0;
  if (!p) return false;
  int depth = 0, commas = 0;
  for (; *p; ++p) {
    if (*p == '(' || *p == '[') ++depth;
    else if (*p == ')' || *p == ']') { if (!depth--) break; }
    else if (*p == ',' && !depth) ++commas;
  }
  return commas <= 1;
}

static int ui_text(const ui_face * f, const char * s, int x, int base, int fg, int bg, int align) {
  int w = ui_text_width(f, s, -1);
  if (align == 1) x -= w / 2;
  else if (align == 2) x -= w;
  ui_draw_text(f, s, -1, x, base, ramp(fg, bg), 0);
  return w;
}

// a message (an error, "Out of memory", "no limit...") centered on up to 4 lines of width w
// between top and bot, cut at spaces; giac's "// " prefix dropped
__attribute__((noinline)) void focus_text_wrapped(const char * s, int top, int bot, int w) {
  if (s[0] == '"') ++s;
  if (s[0] == '/' && s[1] == '/') for (s += 2; *s == ' '; ++s) ;
  if (const char * e = strstr(s, "Error: ")) s = e; // (the problem before it is in the strip)
  char b[200]; // (giac's line breaks are where 40 letters were full)
  strncpy(b, s, 199); b[199] = 0;
  for (char * p = b; *p; ++p) if (*p == '\n') *p = ' '; else if (*p == '"' && !p[1]) *p = 0;
  s = b;
  const char * ln[4];
  int ll[4], n = 0;
  while (*s && n < 4) {
    int j = 0, last = -1;
    while (s[j] && s[j] != ';' && ui_text_width(&ui_tr12, s, j + 1) <= w) { if (s[j] == ' ') last = j; ++j; }
    if (s[j] && s[j] != ';' && last > 0) j = last;
    if (!j) j = 1;
    ln[n] = s; ll[n++] = j;
    s += j;
    while (*s == ' ' || *s == ';') ++s; // (a case a line)
  }
  int y = (top + bot) / 2 - (n - 1) * 8 + 4;
  for (int k = 0; k < n; ++k, y += 16)
    ui_draw_text(&ui_tr12, ln[k], ll[k], (UI_W - ui_text_width(&ui_tr12, ln[k], ll[k])) / 2, y, ramp(UC_SUB, UC_BG), 0);
}

// ------------------------------------------------------------------ entries
struct model { int hist, sel, selout, col_n, col_h, scroll, hero_y, ll; unsigned form; }; // form: the selected answer's text (F4 changes it), hashed
static model M, PM = {0, -1, 0, 0, 0, 0, 0, -1, 0}; // the model, the one on screen (ll = -1: none)
struct fent { short in, out, m0; short h, inh, outh, msgs; const void * pi, * po; char est; }; // est: h is a guess (1: also in the last model, 2: new)
static fent * E; // heap (see FC)
static int NE;
// the input of an entry the steps screen explains (a derivative or an integral with a math
// answer), else 0
static unsigned nosteps[4]; // the last problems whose steps failed, hashed: not offered again
static unsigned char nosn;
void focus_steps_none(const char * s) { nosteps[nosn++ & 3] = shash(s); }
// an answer in words that has steps too: a limit's "does not exist", a series' "converges (by the ratio test)"
static bool explained(const char * r) {
  static const char * const W[] = {"does not exist", "diverges", "converges", "no limit", "no solution",
#ifdef FLOWCE_VECTORS
    "only ", "the whole curve", "the curve does not", "not on the curve", "skew", "parallel", "the same line", "intersects", "domain", "every t", "no ", "it meets",
#endif
  };
  for (const char * w : W) if (!strncmp(r, w, strlen(w))) return true;
#ifdef FLOWCE_VECTORS
  if (r[0] >= 'a' && r[0] <= 'z' && r[1] == ' ' && r[2] == '=') return true; // (t = 2)
#endif
  return false;
}
static const char * steps_input(const fent & e) {
  const char * r = e.out < 0 ? 0 : shown((const char *)Line[e.out].str);
  if (const char * f = e.out < 0 ? 0 : console_form_steps((const char *)Line[e.out].str)) return focus_steps_able(f) ? f : 0; // (DeltaCE: F4's completed square, long division, factored)
  if (e.in < 0 || !r || (is_text(r) && !explained(r))) return 0;
  const char * s = (const char *)Line[e.in].str;
  const unsigned h = shash(s);
  for (int k = 0; k < 4; ++k) if (nosteps[k] == h) return 0;
  return focus_steps_able(s, r) ? s : 0;
}
static void scan_lines() { // the entries' lines; their heights: scan
  NE = 0;
  if (!E) E = (fent *)calloc(MAXE, sizeof(fent));
  for (int l = 0; l < Last_Line; ++l) {
    int t = Line[l].type;
    if (t == LINE_TYPE_CONT || !Line[l].str) continue;
    if (t == LINE_TYPE_INPUT || NE == 0) {
      if (NE == MAXE) break;
      fent & e = E[NE++];
      e.in = t == LINE_TYPE_INPUT ? l : -1; e.out = e.m0 = -1;
      if (t == LINE_TYPE_INPUT) continue;
    }
    fent & e = E[NE - 1];
    if (e.m0 < 0) e.m0 = l;
    e.out = l;
  }
  for (int k = 0; k < NE; ++k) {
    fent & e = E[k];
    const void * pi = e.in >= 0 ? Line[e.in].str : 0, * po = e.out >= 0 ? Line[e.out].str : 0;
    if (k + 1 < MAXE && e.pi != pi && E[k + 1].pi == pi && E[k + 1].po == po) { // (a full history: its oldest entry dropped, the others moved up)
      const fent & n = E[k + 1];
      e.h = n.h; e.inh = n.inh; e.outh = n.outh; e.msgs = n.msgs; e.pi = pi; e.po = po; e.est = n.est;
    }
    if (!e.h || e.pi != pi || e.po != po) { e.pi = pi; e.po = po; e.h = 52; e.est = 2; }
  }
}
// an entry's input: the part drawn as math, tw the width of the function's name before it (0: none)
static __attribute__((noinline)) void in_view(const fent & e, fnview & v, int & tw, const char * s = 0) { // (s: shown instead of its line)
  if (!s) s = (const char *)Line[e.in].str;
  tw = 0;
  if (fn_view(s, v)) { char b[FNW]; fn_words(v, b); tw = ui_text_width(&ui_tr10, b, -1) + 10; }
  else { v.s = s; v.off = 0; v.n = strlen(s); v.fl = 0; }
}
static __attribute__((noinline)) void entry_size(fent & e, bool idle = false) {
    const int h0 = e.h, est = e.est;
    e.est = 0;
    e.inh = 0; e.outh = 0; e.msgs = 0;
    if (e.in >= 0) { fnview v; int tw; in_view(e, v, tw); fitc c = fitted(v.s + v.off, IN_LV, W_IN - tw, IN_MAXH, MI_F_TIDY | v.fl, v.n); e.inh = c.a + c.d; if (tw && e.inh < 13) e.inh = 13; }
    for (int l = e.m0; l >= 0 && l < e.out; ++l)
      if (Line[l].type != LINE_TYPE_CONT && e.msgs < NMSG) ++e.msgs;
    if (idle) key_latch(); // (between two formulas: together they take longer than a quick press)
    if (e.out >= 0) {
      const char * s = shown(Line[e.out].str);
      if (is_text(s)) e.outh = SB == 30 ? 16 : 13; // (TI look: the large font)
      else {
        fitc c = fitted(s, OUT_LV, W_OUT, 64, MI_F_IMPLDOT);
        e.outh = c.a + c.d;
      }
    }
    e.h = 7 + e.inh + 5 + e.msgs * 11 + e.outh + 8;
    // an entry above the screen, its height a guess until now: what is under it stays where it is
    if (est == 1) { const int d = e.h - h0; hscroll += d; M.scroll += d; M.col_h += d; PM.scroll += d; PM.col_h += d; }
}
// the heights: those of the entries that can be seen (sel: the one selected, or -1), the others' as
// they were last, or a guess (measuring all of a long history took 1.4 s at the start, 50 ms a key)
static void scan(int sel) {
  int sum = 0;
  const int need = sel >= 0 ? SH + 40 : 0; // (else the last one shows, under the edit line's part)
  for (int k = NE - 1; k >= 0; --k) {
    fent & e = E[k];
    if (k >= NE - 2 || k == sel || (e.est && (sum < need || (sel >= 0 && k == sel - 1) || (sel >= 0 && k > sel)))) entry_size(e);
    else if (e.est) e.est = 1;
    sum += e.h;
  }
}
int focus_hist_warm() { // one more entry measured ahead; 0: none left
  for (int k = NE - 1; k >= 0; --k)
    if (E[k].est) {
      const int n = lcn;
      entry_size(E[k], true);
      if (k < NE - 4) lcn = n; // (its layout: in the next slot, the screen's kept)
      key_latch(); // (a key pressed meanwhile is kept)
      return 1;
    }
  return 0;
}
void focus_hist_load() { scan_lines(); scan(-1); } // (the start screen still shown)
static int entry_of_line(int l) {
  while (l > 0 && Line[l].type == LINE_TYPE_CONT) --l;
  for (int k = NE - 1; k >= 0; --k)
    if (E[k].in == l || (E[k].m0 >= 0 && l >= E[k].m0 && l <= E[k].out)) return k;
  return NE - 1;
}

static __attribute__((noinline)) void draw_result(const fent & e, int right, int base, int ink, int bg) {
  const char * s = shown(Line[e.out].str);
  if (is_text(s)) { // one line, right-aligned, cut with ... when longer than the row
    if (s[0] == '"') ++s;
    if (s[0] == '/' && s[1] == '/') for (s += 2; *s == ' '; ++s) ;
    int n = strlen(s), cut = 0;
    if (n && s[n - 1] == '"') --n;
    const ui_face * tf = &ui_tr10;
    const int tc = UC_SUB;
    while (n > 1 && ui_text_width(tf, s, n) > 280) { --n; cut = 1; }
    int w = ui_text_width(tf, s, n) + (cut ? ui_text_width(tf, "...", 3) : 0);
    int x = ui_draw_text(tf, s, n, right - w, base, ramp(tc, bg), 0);
    if (cut) ui_draw_text(tf, "...", 3, right - w + x, base, ramp(tc, bg), 0);
    return;
  }
  fitc c = fitted(s, OUT_LV, W_OUT, 64, MI_F_IMPLDOT);
  int cw = 0;
  if (e.in >= 0 && is_antideriv(Line[e.in].str) && !console_form_check((const char *)Line[e.out].str)) { // "+ C" in the secondary color (KhiCAS: none)
    const ui_face * f = &ui_mu17;
    cw = ui_text_width(f, "+ ", -1) + ui_text_width(&ui_mi17, "C", -1) + 4;
    int x = right - cw + 4;
    x += ui_draw_text(f, "+ ", -1, x, base, ramp(UC_SUB, bg), 0);
    ui_draw_text(&ui_mi17, "C", -1, x, base, ramp(UC_SUB, bg), 0);
  }
  const int avail = W_OUT - cw;
  if (c.w > avail) { // too long even small: its end, clipped, "..." in front (it ran off the left)
    const int dw = ui_text_width(&ui_tr10, "...", 3) + 4;
    ui_draw_text(&ui_tr10, "...", 3, right - avail, base, ramp(UC_SUB, bg), 0);
    ui_clip(right - avail + dw, 0, right - cw, UI_H);
    draw_math(s, c, right - cw - c.w, base, ink, bg, MI_F_IMPLDOT);
    ui_noclip();
    return;
  }
  draw_math(s, c, right - cw - c.w, base, ink, bg, MI_F_IMPLDOT);
}

static __attribute__((noinline)) void draw_entry(const fent & e, int y, int sel, int selout, int rule) {
  const int bg = UC_BG, ibg = bg, obg = bg, ic = sel && !selout ? UC_ACC : UC_SUB, oc = sel && selout ? UC_ACC : UC_INK;
  if (sel) ui_mark(y, e.h - 1, 0);
  int b = y + 7;
  if (e.in >= 0) {
    fnview v;
    int tw;
    in_view(e, v, tw);
    fitc c = fitted(v.s + v.off, IN_LV, W_IN - tw, IN_MAXH, MI_F_TIDY | v.fl, v.n);
    if (tw) { char w[FNW]; fn_words(v, w); ui_text(&ui_tr10, w, 14, b + c.a, ic, ibg, 0); }
    const int cx1 = ui_cx1;
    if (c.w > UI_W - 28 - tw) { // too long even small: its start, "..." after it (it ran off the right edge)
      ui_draw_text(&ui_tr10, "...", 3, UI_W - 20, b + c.a, ramp(ic, ibg), 0);
      ui_cx1 = UI_W - 24;
    }
    draw_math(v.s + v.off, c, 14 + tw, b + c.a, ic, ibg, MI_F_TIDY | v.fl, v.n);
    ui_cx1 = cx1;
    b += e.inh;
  }
  b += 5;
  for (int l = e.m0, n = 0; l >= 0 && l < e.out && n < NMSG; ++l)
    if (Line[l].type != LINE_TYPE_CONT) {
      b += 11;
      ui_text(&ui_tr9, Line[l].str, UI_W - 14, b - 2, UC_SUB, bg, 2);
      ++n;
    }
  if (e.out >= 0) {
    const char * s = shown(Line[e.out].str);
    {
      int a = is_text(s) ? 11 : fitted(s, OUT_LV, W_OUT, 64, MI_F_IMPLDOT).a;
      draw_result(e, UI_W - 14, b + a, oc, obg);
    }
  }
  if (rule) ui_fill(14, y + e.h - 1, UI_W - 28, 1, col(UC_LINE));
}

// ------------------------------------------------------------------ hero (the edit line)
// a key and what it does, a line of them at the bottom of a page: a word, or an arrow (^ v < >) as a small
// triangle, then the label, in color c; the x of the next one (draw 0: only that)
int focus_key_hint(int x, int base, const char * k, const char * label, int c, int draw) {
  const char a = k[1] ? 0 : k[0];
  if (a && draw)
    for (int i = 0; i < 4; ++i)
      if (a == '<' || a == '>') ui_fill(x + (a == '<' ? i : 3 - i), base - 4 - i, 1, 2 * i + 1, col(c));
      else ui_fill(x + 3 - i, base - 4 + (a == '^' ? i - 2 : 1 - i), 2 * i + 1, 1, col(c));
  x += (!a ? draw ? ui_text(&ui_tb9, k, x, base, c, UC_BG, 0) : ui_text_width(&ui_tb9, k, -1) : a == '<' || a == '>' ? 4 : 7) + 4;
  return x + (draw ? ui_text(&ui_tr9, label, x, base, c, UC_BG, 0) : ui_text_width(&ui_tr9, label, -1)) + 14;
}

// The hero is prepared (what it shows, the edit line's layout and position) before it is painted:
// a banded repaint paints it once per band from these.
enum { HM_HINT, HM_MATH, HM_TEXT, HM_RESULT };
static int hm = HM_HINT, hy0, hh, hx, hbase, hcaret;
// (DeltaCE) the action row under an answer shown large: the action selected (-1: none, act_n:
// "more"), its actions (their labels and chips' widths, found once a repaint: hero_prepare), its
// baseline (0: no row on screen)
static int act_sel = -1, act_n, act_y;
static const char * act_lab[3];
static short act_w[3];
static mi_layout * HL; // HM_MATH: the edit line's layout (heap)
static int hero_fl;     // ... the flags it was made with
static int hb_y0, hb_y1; // HM_MATH: the rows it covers (ink overhang included)
static int help_e = -1;  // HM_MATH: the command the caret is in (catalog entry), for the help lines
enum { HELP_H = 32 };    // ... at the bottom of the hero

static bool fn_on;     // HM_MATH: the line is shown as a function's argument (FN), its name in the status bar
static fnview FN;
static int fn_empty; // a box of it is empty: what to type is said under it
static char fn_lab[FNW]; // that name, \1 where the caret is in a system's letters; empty: none

static void hero_prepare(int y0, int h) {
  fn_on = false; fn_lab[0] = 0;
  hy0 = y0; hh = h;
  act_y = 0;
  const char * s = (const char *)Console_GetEditLine();
  hcaret = console_caret();
  const char * const s0 = s;
  const int c0 = hcaret;
  help_e = -1;
  if (s && *s && console_edit2d()) {
    if ((fn_on = fn_edit(s, hcaret, FN))) {
      const char * const sep = FN.sep;
      if (fn_line(FN, hcaret) && hcaret == FN.vo && !FN.vn) // (its box is empty)
        FN.want = sep[1] == 'a' ? "Type the value of x" : *s == 'f' ? "Type x, or x=0..20 to search there" : "Type a letter, like x";
      const int p = hcaret - FN.vo; // (the caret in a system's letters: drawn there)
      fn_words(FN, fn_lab, !FN.sep || p < 0); // (it counts them)
      if (FN.sep && p >= 0) {
        const int l = strlen(fn_lab) - FN.vn + p;
        memmove(fn_lab + l + 1, fn_lab + l, strlen(fn_lab + l) + 1);
        fn_lab[l] = 1;
      }
      s += FN.off;
      hcaret = hcaret > FN.off + FN.n ? -1 : hcaret - FN.off;
    }
    hero_fl = MI_F_CALLBOX | MI_F_HINTS | (fn_on ? FN.fl : 0);
    if (!HL) HL = new mi_layout;
    mi_layout & L = *HL;
    focus_phase = 2;
    mi_arg_label = focus_arg_label; // empty arguments show their names (focus_catalog.cc)
    static int kept; // the height the layout was made for, if its size was right at once (else the next one may be larger)
    const int n = fn_on ? FN.n : strlen(s), hm0 = h - 24 > 20 ? h - 24 : 20;
    if (kept != hm0 || hcaret < 0 || !mi_caret(s, n, hcaret, ui_math_metrics(hero_lv, hero_fl), L)) {
      const int lv = hero_lv;
      hero_lv = ui_math_refit(s, n, hcaret, HERO_LV, lv, 296, hm0, hero_fl, L);
      kept = hero_lv == lv ? hm0 : 0;
    }
    focus_phase = 3;
    hx = (UI_W - L.width) / 2; hbase = y0 + (h - (L.asc + L.desc)) / 2 + L.asc;
    if (L.width > 296) { // caret kept in view
      hx = UI_W / 2 - L.cx;
      if (hx > 12) hx = 12;
      if (hx + L.width < UI_W - 12) hx = UI_W - 12 - L.width;
    }
    hb_y0 = hbase - L.asc - 4; hb_y1 = hbase + L.desc + 4;
    fn_empty = fn_on && (!FN.n || *s == ',' || s[FN.n - 1] == ',' || !strncmp(s, "subst(,", 7) || strstr(s, "=)"));
    if (fn_empty) hb_y1 += 30; // (what to type, under the caret)
    if (fn_empty && c0 > 0 && !(strchr("([,=", s0[c0 - 1]) && strchr(",)]", s0[c0]))) FN.want = "Press comma for the next box"; // (this one is filled)
    // in a command of several arguments: what it does and an example, under the line if it fits
    if (!fn_on && hcaret >= 0 && hb_y1 + 4 <= y0 + h - HELP_H && (help_e = focus_call_entry(s0, c0)) >= 0) hb_y1 = y0 + h;
    hm = HM_MATH;
  } else if (s && *s) hm = HM_TEXT; // Python: plain text
  else if (hero_last && NE && E[NE - 1].out >= 0) hm = HM_RESULT;
  else hm = HM_HINT;
  if (hm != HM_RESULT) act_sel = -1;
  act_n = 0;
  if (hm == HM_RESULT && !is_text(shown(Line[E[NE - 1].out].str))) {
    signed char idx[3];
    act_n = console_answer_row(act_lab, idx);
    for (int k = 0; k < act_n; ++k) act_w[k] = (short)(ui_text_width(&ui_tb9, act_lab[k], -1) + 12);
  }
}
// rows [y0, y1) meet the band (the clip) being painted: what is outside is not drawn (a full
// repaint paints the hero once per band)
static bool in_band(int y0, int y1) { return y1 > ui_cy0 && y0 < ui_cy1; }

// A result too wide for one line even at the smallest size is wrapped at its top-level + and -
// (between terms) and after its top-level commas (a list of solutions: x=pi/12,x=pi/6,... ran off
// both sides of the card) on up to WL lines of one level: each term is measured once, the lines
// are packed greedily, then measured. The lines are copies (0-terminated) in WB, without a comma
// at their end; wrapped() caches the last result.
enum { WL = 6 };
static char * WB;                    // the lines, one after the other
static const char * wl_src;          // the result wrapped (Line str), its hash
static unsigned wl_hash;
static int wl_n, wl_lv, wl_w, wl_h;  // lines, level, widest line, height of a line
static int wl_in;                    // the lines after the first further in (a sum, a list), or under it (solutions)
static int wl_a, wl_d;               // the lines' largest ascent and descent (a line's baseline: wl_a down)
static short wl_at[WL];              // line k: WB + wl_at[k]
static mi_layout * WLL;              // (one layout for all the measures: less code)
__attribute__((noinline)) static int mwidth(const char * s, int n, int lv, int & h) {
  if (!WLL) WLL = new mi_layout;
  mi_build(s, n, -1, ui_math_metrics(lv, MI_F_IMPLDOT), *WLL);
  if (WLL->asc + WLL->desc > h) h = WLL->asc + WLL->desc;
  if (WLL->asc > wl_a) wl_a = WLL->asc;
  if (WLL->desc > wl_d) wl_d = WLL->desc;
  return WLL->width;
}
__attribute__((noinline)) static int wrap_at(const char * r, int maxw, int maxh, int lvmax, int lvmin, bool commas) { // (commas: solutions kept whole)
  int n = strlen(r), nc = 0, d = 0;
  short cut[48], tw[48];
  const bool num = n == (int)strspn(r, "0123456789"); // 50!: cut anywhere
  bool list = r[0] == '[' && r[1] != '['; // ([1,2,3], not [x=1,y=2],[x=2,y=1])
  for (int k = 0, e = 0; list && k < n - 1; ++k) { e += r[k] == '[' ? 1 : r[k] == ']' ? -1 : 0; if (!e) list = false; }
  const bool sys = commas && r[0] == '[' && !list; // (a system's solutions: one a line)
  wl_in = commas && !list ? 0 : 10;
  cut[nc++] = 0;
  int i = 0;
  for (; i < n && nc < 47; ++i) { // the terms: r[cut[k], cut[k+1]) (from 0: a ( there counts,
    char c = r[i];                            // (13x^14+...)/182 was cut inside its parentheses)
    if (c == '(' || c == '[') ++d;
    else if (c == ')' || c == ']') --d;
    else if (i && !d && !commas && (c == '+' || c == '-') && !strchr("^*/(e=,", r[i - 1])) cut[nc++] = (short)i;
    else if (d == list && c == ',' && i + 1 < n) { int j = i + 1; while (r[j] == ' ' || r[j] == '\n') ++j; cut[nc++] = (short)j; } // (a list's too)
    else if (num && i && i % 12 == 0) cut[nc++] = (short)i;
  }
  cut[nc] = (short)n;
  if (nc < 2 || n > 600 || (i < n && (num || r[0] == '['))) return 0; // (or too many terms: the last line would hold the rest)
  free(WB);
  if (!(WB = (char *)malloc(n + WL + 1))) return 0;
  for (int lv = lvmin; lv < lvmax; ++lv) { // larger than the single line's level
    int lh = 0, gap = 2 * ui_math_metrics(lv, MI_F_IMPLDOT).opgap + 2, lines = 0, k = 0, w = 0, p = 0;
    wl_a = wl_d = 0;
    int sum = 0, j = 0;
    for (; j < nc && sum <= WL * maxw; ++j) // each term's width (its sign drawn as binary)
      sum += tw[j] = (short)(mwidth(r + cut[j], cut[j + 1] - cut[j], lv, lh) + (j ? gap : 0));
    if (j < nc) continue; // (more than the lines can hold)
    while (k < nc && lines < WL) {
      int j = k, lw = 0;
      while (j < nc && (j == k || (!(sys && nc <= WL) && lw + tw[j] <= maxw))) lw += tw[j++];
      wl_at[lines++] = (short)p;
      memcpy(WB + p, r + cut[k], cut[j] - cut[k]);
      p += cut[j] - cut[k];
      while (strchr(", \n", WB[p - 1])) --p; // (a trailing comma: an empty box after it)
      WB[p++] = 0;
      k = j;
    }
    if (k < nc || lines * (wl_a + wl_d + 4) > maxh) continue;
    for (k = 0; k < lines; ++k) { // the real widths
      int x = mwidth(WB + wl_at[k], strlen(WB + wl_at[k]), lv, lh);
      if (x > w) w = x;
    }
    if (w <= maxw) { wl_n = lines; wl_lv = lv; wl_w = w; wl_h = wl_a + wl_d + 4; return wl_n; }
  }
  return 0;
}
static int wrapped(const char * r, int maxw, int maxh, int lvmax, int lvmin = 3) {
  const unsigned hs = shash(r);
  if (r == wl_src && hs == wl_hash) return wl_n;
  wl_src = r; wl_hash = hs; wl_n = 0;
  if (strchr(r, ',') && wrap_at(r, maxw, maxh, lvmax, lvmin, true)) return wl_n;
  return wrap_at(r, maxw, maxh, lvmax, lvmin, false);
}

// the layouts kept are built again when drawn: a history of long lists held half the heap, and the app quit
void focus_layouts_free() {
  delete[] LCL; LCL = 0;
  memset(LCK, 0, sizeof LCK); // (its keys: the next ones allocated are empty)
  delete WLL; WLL = 0;
}

// a line of help under the edit line: pre (gray) then t in color fg, centered, cut with an
// ellipsis when wider than the screen (one pass over t)
static void help_line(const ui_face * f, const char * t, int base, int fg, const char * pre) {
  static const char ell[] = "\xe2\x80\xa6";
  const int maxw = UI_W - 20, pw = pre ? ui_text_width(f, pre, -1) : 0;
  int n = strlen(t), tw = ui_text_width(f, t, n), cut = tw + pw > maxw;
  if (cut) { // the chars that fit with the ellipsis after them
    const int ew = ui_text_width(f, ell, -1);
    int k = 0, w = 0;
    for (int cw; k < n && w + (cw = ui_text_width(f, t + k, 1)) <= maxw - pw - ew; ++k) w += cw;
    n = k; tw = w + ew;
  }
  int x = (UI_W - pw - tw) / 2;
  if (pre) x += ui_draw_text(f, pre, -1, x, base, ramp(UC_SUB, UC_BG), 0);
  x += ui_draw_text(f, t, n, x, base, ramp(fg, UC_BG), 0);
  if (cut) ui_draw_text(f, ell, -1, x, base, ramp(fg, UC_BG), 0);
}

// A matrix answer ([[1,0],[0,1]]: rref, an inverse...): its rows one under the other, the columns
// aligned, in brackets, as large as fits in maxw by [top, bot) (one line, it was a small row of
// lists across an empty screen: the user). 0 if r is not one: rows of the same length, 6 by 6 at
// most, at least 14 px.
// a matrix [[a,b],[c,d]] (2 to 6 rows of 1 to 6 cells) as a grid: at the largest level from lv0 it
// fits maxw x maxh at, drawn (draw) centered (right < 0) or ending at column right, from row top; its
// height (0: not a matrix, or too large)
static __attribute__((noinline)) int matrix_grid(const char * r, int top, int maxh, int maxw, int lv0, int right, int draw) {
  const int n = strlen(r);
  if (n < 5 || n > 400 || r[0] != '[' || r[1] != '[' || r[n - 1] != ']') return 0;
  char * b = (char *)malloc(n + 1);
  if (!b) return 0;
  memcpy(b, r, n + 1);
  const char * cell[36];
  int nr = 0, nc = -1, k = 0, d = 1, ok = 1;
  for (int i = 1; i < n - 1 && ok; ++i) { // depth 1: rows; 2: a row's cells; deeper: inside a cell
    const char c = b[i];
    if (d == 1) {
      if (c == '[') { if (k == 36) ok = 0; else { d = 2; cell[k++] = b + i + 1; } }
      else if (c != ',' && c != ' ') ok = 0;
    } else if (d == 2 && (c == ',' || c == ']')) {
      b[i] = 0;
      if (c == ']') {
        d = 1;
        const int m = k - nr * (nc < 0 ? 0 : nc); // cells of this row
        if (nc < 0) nc = m;
        else if (m != nc) ok = 0;
        ++nr;
      } else if (k == 36) ok = 0;
      else cell[k++] = b + i + 1;
    }
    else if (c == '(' || c == '[') ++d;
    else if (c == ')' || c == ']') --d;
  }
  if (!ok || d != 1 || nr < 2 || nc < 1 || nr > 6 || nc > 6) { free(b); return 0; }
  for (int i = 0; i < k; ++i) while (*cell[i] == ' ') ++cell[i];
  short cw[6], ra[6], rd[6];
  int lv = lv0, w = 0, h = 0;
  const int gx = 14, gy = 6;
  for (; lv < UI_NSIZES - 2; ++lv) { // the largest level the matrix fits at
    memset(cw, 0, sizeof cw); memset(ra, 0, sizeof ra); memset(rd, 0, sizeof rd);
    for (int i = 0; i < nr; ++i)
      for (int j = 0; j < nc; ++j) {
        const fitc c = fitted(cell[i * nc + j], lv, 600, 200, MI_F_IMPLDOT);
        if (c.w > cw[j]) cw[j] = (short)c.w;
        if (c.a > ra[i]) ra[i] = (short)c.a;
        if (c.d > rd[i]) rd[i] = (short)c.d;
      }
    w = 16 + gx * (nc - 1); h = gy * (nr - 1);
    for (int j = 0; j < nc; ++j) w += cw[j];
    for (int i = 0; i < nr; ++i) h += ra[i] + rd[i];
    if (w <= maxw && h <= maxh) break;
  }
  if (lv >= UI_NSIZES - 2 || !draw) { free(b); return lv >= UI_NSIZES - 2 ? 0 : h + 6; }
  const int x0 = right < 0 ? (UI_W - w) / 2 : right - w, y = top + 3 + (right < 0 ? (maxh - h) / 2 : 0), ink = col(UC_INK);
  for (int s = 0; s < 2; ++s) { // the brackets: a bar and its two ends
    const int bx = s ? x0 + w - 2 : x0;
    ui_fill(bx, y - 3, 2, h + 6, ink);
    ui_fill(s ? bx - 4 : bx, y - 3, 6, 2, ink);
    ui_fill(s ? bx - 4 : bx, y + h + 1, 6, 2, ink);
  }
  int yy = y;
  for (int i = 0; i < nr; ++i) {
    int xx = x0 + 8;
    for (int j = 0; j < nc; ++j) {
      const char * t = cell[i * nc + j];
      const fitc c = fitted(t, lv, 600, 200, MI_F_IMPLDOT);
      draw_math(t, c, xx + (cw[j] - c.w) / 2, yy + ra[i], UC_INK, UC_BG, MI_F_IMPLDOT);
      xx += cw[j] + gx;
    }
    yy += ra[i] + rd[i] + gy;
  }
  free(b);
  return 1;
}
static int hero_matrix(const char * r, int top, int bot, int maxw) { return matrix_grid(r, top, bot - top - 6, maxw, 2, -1, 1) != 0; }

// s with ans() written out as a, in parentheses where it needs them; in sub (the caller's); 0: no memory
static __attribute__((noinline)) const char * ans_out(const char * s, const char * a, char *& sub) {
  int na = 1, d = 0;
  bool sum = *a == '-'; // (its top level: a sum, 1 - (x+2); a relation)
  const bool rel = strpbrk(a, "=<>") != 0;
  for (const char * r = a; *r; ++r) { d += *r == '(' || *r == '[' ? 1 : *r == ')' || *r == ']' ? -1 : 0; sum = sum || (!d && r > a && (*r == '+' || *r == '-')); }
  for (const char * r = s; (r = strstr(r, "ans()")); r += 5) ++na;
  free(sub);
  if (!(sub = (char *)malloc(strlen(s) + (strlen(a) + 2) * na + 1))) return 0;
  char * q = sub;
  for (const char * r = s; *r;) {
    if (strncmp(r, "ans()", 5)) { *q++ = *r++; continue; }
    const bool par = (r > s && !strchr("(,=<>", r[-1]) && (rel || !(r[-1] == '+' ? *a != '-' : r[-1] == '-' && !sum))) || (r[5] && !strchr(rel ? ")," : "),=<>+-", r[5]));
    if (par) *q++ = '(';
    strcpy(q, a); q += strlen(a);
    if (par) *q++ = ')';
    r += 5;
  }
  *q = 0;
  return sub;
}
static const char * const HINTS[3][2] = {{"math", "templates"}, {"^", "history"}, {"v", "search"}};
static bool hint_on; // the empty line's keys are on screen, under a history (drawn when idle: focus_hint_warm)
__attribute__((noinline)) static void hero_paint() { // in the current clip
  const char * s = (const char *)Console_GetEditLine();
  int y0 = hy0, h = hh;
  if (hm == HM_MATH) {
    focus_phase = 4;
    if (fn_on) s += FN.off;
    ui_math_draw(*HL, s, hero_lv, hx, hbase, 0, UC_INK, UC_BG, UC_ACC);
    focus_phase = 5;
    if (fn_empty) ui_text(&ui_tr12, FN.want, UI_W / 2, hb_y1 - 4, UC_SUB, UC_BG, 1);
    if (hcaret >= 0) ui_math_caret(*HL, hx, hbase, 0, UC_ACC);
    if (help_e >= 0) { // the command's description (it names the arguments as the boxes do), an example
      char d[128], ex[72];
      focus_entry_help(help_e, d, sizeof(d), ex, sizeof(ex));
      int b = y0 + h - 22;
      if (*d) help_line(&ui_tr10, d, b, UC_SUB, 0);
      if (*ex) { // (drawn as math, as in the command list; too tall or wide for its line: as typed)
        const fitc c = fitted(ex, UI_NSIZES - 2, UI_W - 80, 20, 0);
        if (c.a + c.d > 20 || c.w > UI_W - 80) help_line(&ui_tr10, ex, b + 14, UC_INK, "e.g.  ");
        else {
          const int pw = ui_text_width(&ui_tr10, "e.g.  ", -1), x = (UI_W - pw - c.w) / 2;
          ui_text(&ui_tr10, "e.g.", x, b + 14, UC_SUB, UC_BG, 0);
          draw_math(ex, c, x + pw, b + 14, UC_INK, UC_BG, 0);
        }
      }
    }
  } else if (hm == HM_TEXT) {
    ui_text(&ui_tr12, s, 12, y0 + h / 2 + 4, UC_INK, UC_BG, 0);
  } else if (hm == HM_RESULT) {
    const fent & e = E[NE - 1];
    const char * r = shown(Line[e.out].str);
    // what was typed in the strip at the top, as over a step (focus_steps.cc card); the answer alone,
    // centered; under it its decimal value or form, then one line of keys
    const int RW = UI_W - 28, x0 = (UI_W - RW) / 2;
    int top = y0;
    if (e.in >= 0) {
      fnview v;
      int tw;
      char tag[FNW];
      in_view(e, v, tw);
      if (tw) fn_words(v, tag); else strcpy(tag, "Problem");
      tw = ui_text_width(&ui_tr12, tag, -1) + 10;
      const int sx = x0 + tw, sw = RW - tw, fl = MI_F_TIDY | (v.fl ? v.fl : MI_F_IMPLDOT); // (as over the steps)
      fitc c = fitted(v.s + v.off, 5, sw, 34, fl, v.n);
      // Ans as the expression it was, where that fits
      const char * const in = (const char *)Line[e.in].str, * const a = NE > 1 && E[NE - 2].out >= 0 && strstr(in, "ans()") ? shown((const char *)Line[E[NE - 2].out].str) : 0;
      if (a && !is_text(a) && strcmp(a, "Graph") && !console_error_text(a) && (*a == '[' || !strchr(a, ','))) {
        static char * sub;
        fnview w;
        int t2;
        if (const char * const s2 = ans_out(in, a, sub)) {
          in_view(e, w, t2, s2);
          const fitc d = fitted(w.s + w.off, 5, sw, 34, fl, w.n);
          if (d.w <= sw && d.a + d.d <= 34 && !t2 == (v.s == in && !v.off)) { v = w; c = d; }
        }
      }
      const int sh = c.a + c.d + 8 > 20 ? c.a + c.d + 8 : 20, sb = top + (sh + c.a - c.d) / 2;
      if (in_band(top, top + sh)) {
        ui_strip(top, sh, 0);
        ui_text(&ui_tr12, tag, x0, sb, UC_SUB, UC_BG, 0);
        const int cx1 = ui_cx1;
        if (c.w > sw) { // too long even small: its start, "..." after it (it ran off the screen)
          ui_text(&ui_tr10, "...", UI_W - 14, sb, UC_SUB, UC_BG, 2);
          ui_cx1 = UI_W - 28;
        }
        draw_math(v.s + v.off, c, sx, sb, UC_INK, UC_BG, fl, v.n);
        ui_cx1 = cx1;
      }
      top += sh;
    }
    // the decimal value of an exact result, or the form shown (F4 cycles them, main.cc
    // console_cycle_form) when it is not the exact one: under the answer, centered with it
    const char * const why = steps_why && !strcmp((const char *)Line[e.out].str, console_approx_for) ? steps_why : 0;
    const bool dom = why && !strncmp(why, "domain: ", 8); // (f and g combined: its domain, in that place)
    const bool gr = !strcmp((const char *)Line[e.out].str, "Graph"), er = console_error_text((const char *)Line[e.out].str), st = er || gr || steps_input(e) != 0, check = e.in >= 0 && is_antideriv(Line[e.in].str);
    char val[140] = "";
    if (!is_text(r)) {
      const char * fn = console_form_of((const char *)Line[e.out].str) ? console_form_name : "";
      const char * ap = !strcmp((const char *)Line[e.out].str, console_approx_for) ? console_approx() : "";
      if (*ap) { strcpy(val, "\xe2\x89\x88 "); strncat(val, ap, 48); } // ≈ value
      if (why && (!dom || is_text(why + 8))) { if (*val) strcat(val, strchr(val, ',') ? "   " : ", "); // (after a list of values: apart from it
        strncat(val, steps_why, 64); }
      if (strcmp(fn, "exact")) { if (*val && *fn) strcat(val, "   "); strncat(val, fn, 40); }
    }
    // an inequality's answer: the same in interval notation, there
    const std::string iv = *val || is_text(r) || (e.in >= 0 && strstr((const char *)Line[e.in].str, "],[")) ? // (a system: y<-2 is no interval)
      std::string() : dom && !is_text(why + 8) ? std::string(why + 8) : interval_text(r);
    fitc ic = {0};
    if (!iv.empty()) ic = fitted(iv.c_str(), 4, RW, 34, MI_F_IMPLDOT);
    const bool ivs = ic.p && ic.w <= RW;
    enum { VH = 22 }; // (that line's room)
    const int na = act_n, ab = y0 + h - 6; // the baseline of the line of keys
    const int end = na || st ? ab - 14 : y0 + h, vh = *val ? VH : ivs ? ic.a + ic.d + 8 : 0;
    int cy = end - 8; // that value's baseline
    const int bot = end - 5 - vh;
    top += 5;
    if (!in_band(top - 4, end)) ;
    else if (is_text(r)) focus_text_wrapped(r, top, bot, RW);
    else if (hero_matrix(r, top, bot, RW)) ;
    else {
      int anti = e.in >= 0 && is_antideriv(Line[e.in].str) && !console_form_check((const char *)Line[e.out].str);
      const ui_face * cu = &ui_mu20, * ci = &ui_mi20; // "+ C": as large as a large answer when it fits
      const auto c_width = [&] { return ui_text_width(cu, "+ ", -1) + ui_text_width(ci, "C", -1) + 6; };
      int cw = c_width();
      if (!anti) cw = 0; // (not `anti ? c_width() : 0`: the CE's compiler dropped that call, and + C was cut off)
      fitc c = fitted(r, HERO_LV, RW - cw, bot - top > 18 ? bot - top : 18, MI_F_IMPLDOT);
      if (anti && c.lv == HERO_LV) {
        cu = &ui_mu28; ci = &ui_mi28;
        if (c.w + c_width() <= RW) cw = c_width(); else { cu = &ui_mu20; ci = &ui_mi20; }
      }
      int x = (UI_W - c.w - cw) / 2, base, it, ib;
      ui_math_ink(layout_of(r, c.lv, MI_F_IMPLDOT, -1), r, c.lv, it, ib);
      base = top + (bot - top - (ib - it)) / 2 - it; // (its ink in the middle)
      cy = base + ib + VH - 2;
      const bool many = (c.w > RW - cw || c.lv >= 5) && wrapped(r, RW - cw, bot - top, c.w > RW - cw ? UI_NSIZES : c.lv);
      if (!many && anti && c.w > RW - cw) { cu = &ui_mu12; ci = &ui_mi12; cw = c_width(); x = (UI_W - c.w - cw) / 2; } // (one wide fraction: a small + C, not "...")
      if (many) { // on several lines
        int bx = (UI_W - wl_w - cw - wl_in) / 2,
            b0 = top + (bot - top - wl_n * wl_h) / 2 + wl_a + 2; cy = b0 + (wl_n - 1) * wl_h + wl_d + VH - 4; // (deep fractions of the last line reached the chips)
        for (int k = 0; k < wl_n; ++k) {
          const char * t = WB + wl_at[k];
          fitc lc = fitted(t, wl_lv, 600, 200, MI_F_IMPLDOT);
          draw_math(t, lc, bx + (k ? wl_in : 0), b0 + k * wl_h, UC_INK, UC_BG, MI_F_IMPLDOT);
          if (k == wl_n - 1) { c = lc; x = bx + (k ? wl_in : 0); base = b0 + k * wl_h; }
        }
      } else if (c.w > RW - cw) { // still too long: its start, "..." after it
        const int dw = ui_text_width(&ui_tr12, "...", 3) + 4;
        ui_clip(x0, 0, x0 + RW - dw, UI_H);
        draw_math(r, c, x0, base, UC_INK, UC_BG, MI_F_IMPLDOT);
        ui_noclip();
        ui_draw_text(&ui_tr12, "...", 3, x0 + RW - dw + 4, base, ramp(UC_INK, UC_BG), 0);
        anti = 0;
      } else draw_math(r, c, x, base, UC_INK, UC_BG, MI_F_IMPLDOT);
      if (anti) {
        int cx = x + c.w + 6;
        cx += ui_draw_text(cu, "+ ", -1, cx, base, ramp(UC_SUB, UC_BG), 0);
        ui_draw_text(ci, "C", -1, cx, base, ramp(UC_SUB, UC_BG), 0);
      }
    }
    if (ivs && in_band(top - 4, end)) { // (cy, set above: a baseline for small text, 9 px high)
      cy += ic.a - 8;
      if (in_band(cy - ic.a, cy + ic.d)) {
        const int lw = dom ? ui_text_width(&ui_tr10, "domain", -1) + 8 : 0, x = (UI_W - ic.w - lw) / 2;
        if (dom) ui_text(&ui_tr10, "domain", x, cy, UC_SUB, UC_BG, 0);
        draw_math(iv.c_str(), ic, x + lw, cy, UC_SUB, UC_BG, MI_F_IMPLDOT);
      }
    }
    if (*val && in_band(cy - 14, cy + 5)) ui_text(ui_text_width(&ui_tr12, val, -1) <= RW ? &ui_tr12 : &ui_tr10, val, UI_W / 2, cy, UC_SUB, UC_BG, 1);
    // the keys: enter its steps, F4 an antiderivative's check, the right arrow what to do next: then the
    // actions (console.cc, the likeliest first, "more" the whole list) take the line, left and right
    // move, enter does the one selected
    act_y = na ? ab : 0;
    const bool forms = console_forms_known((const char *)Line[e.out].str) == 1 && (na || st || cy + 6 < ab - 14); // (no line of keys yet: where it is free)
    if ((na || st || forms) && in_band(ab - 14, ab + 6)) {
      ui_fill(0, ab - 14, UI_W, 1, col(UC_LINE));
      int x = x0;
      if (act_sel < 0) {
        if (st) x = focus_key_hint(x, ab, "enter", er ? "edit" : gr ? "open" : "steps", UC_ACC);
        if (check || forms) focus_key_hint(x, ab, "F4", check ? "check" : "forms");
        if (na) focus_key_hint(UI_W - focus_key_hint(0, 0, ">", "graph, more", 0, 0), ab, ">", "graph, more");
      }
      else for (int k = 0; k <= na; ++k) {
        const int on = act_sel == k, bw = k < na ? act_w[k] : ui_text_width(&ui_tb9, "more", -1) + 12;
        if (on) ui_fill(x, ab + 3, bw - 12, 2, col(UC_ACC));
        ui_text(&ui_tb9, k < na ? act_lab[k] : "more", x, ab, on ? UC_ACC : UC_SUB, UC_BG, 0);
        x += bw + 8;
      }
    }
  } else {
    int m = y0 + h / 2 - 6, b = m + 20;
    // the prompt on the empty console only: not under the history, nor when a calculation starts
    // (its entry is in the history: painting it there cost 70 ms a calculation). (DeltaCE's tip
    // under it is gone: "2nd then down, on the steps: jump to the answer" puzzled the user.)
    int x = 14;
    if (NE) { // (under the history: the keys alone, in the line where an answer has its own)
      b = y0 + h - 6;
      if (!hint_on || !in_band(b - 14, b + 6)) return;
      ui_fill(0, b - 14, UI_W, 1, col(UC_LINE));
    } else {
      if (in_band(m - 16, m + 8)) ui_text(&ui_tr12, "Type a calculation", UI_W / 2, m, UC_SUB, UC_BG, 1);
      if (!in_band(b - 12, b + 8)) return;
      int w = -14;
      for (int k = 0; k < 3; ++k) w += focus_key_hint(0, 0, HINTS[k][0], HINTS[k][1], 0, 0);
      x = (UI_W - w) / 2;
    }
    for (int k = 0; k < 3; ++k) x = focus_key_hint(x, b, HINTS[k][0], HINTS[k][1]);
  }
}

static const char * peek_was; // what right does, as on screen
static bool peek_due;         // to be found out when idle (focus_peek_warm)
static const char * peek_right() { return !M.selout ? "answer" : M.sel >= 0 && M.sel < NE && steps_input(E[M.sel]) ? "steps" : 0; }
static void hero_peek_paint(int y) { // history mode: the edit line, small, at the bottom
  ui_fill(0, y, UI_W, 1, col(UC_LINE));
  const char * s = (const char *)Console_GetEditLine();
  int b = y + 14;
  if (s && *s && console_edit2d()) { fitc c = fitted(s, 5, 230, 16, MI_F_CALLBOX); draw_math(s, c, 14, b, UC_SUB, UC_BG, MI_F_CALLBOX); }
  else { // how to reuse a calculation (B. Parisse looked for the way to paste an entry)
    int x = focus_key_hint(14, b, "enter", "paste", UC_ACC);
    x = focus_key_hint(x, b, "<", "entry");
    if (!peek_due) peek_was = peek_right();
    if (peek_was) focus_key_hint(x, b, ">", peek_was);
  }
  focus_key_hint(UI_W - focus_key_hint(0, 0, "v", "back", 0, 0), b, "v", "back");
}

// ------------------------------------------------------------------ status bar and F-key bar
// Both bars are redrawn only when what they show changes (each key would otherwise redraw them
// up to three times); full redraws pass force.
static int hist_sel = -1; // entry selected in the history, -1 in edit mode
// the status bar in 3 zones redrawn separately: mode label | message | 2nd/alpha chip, battery
enum { SZ_R = 226 }; // (where the right zone starts: the app's name, or the 2nd/alpha chip)
static int stat_x0; // where the label ends
static char stat_l[32], stat_m[sizeof(smsg)];
static int stat_r = -1;
static const char * stat_view; // a full-screen view's label (focus_status_label), 0: the console's
static char stat_f[FNW];       // the function's name shown (fn_lab)
static int stat_x = SZ_R;      // where the right zone starts (further left with a function's name)
static int stat_chip;          // the view shows the 2nd/alpha chip (the program editor types with them)

// battery level 0-4: boot_GetBatteryStatus takes about 150 ms, during which a key is not seen, so it
// is read at startup, then when no key came for most of a minute (focus_idle) at most
// once a minute (after a few seconds, a quick key pressed then was lost), never while keys are handled
static int battery_lv = 4, battery_min = -1;
static void read_battery() {
#ifdef TICE
  const int m = rtc_Minutes;
  if (m == battery_min) return;
  battery_min = m;
  battery_lv = boot_GetBatteryStatus();
#endif
}

static int fresh();
static const char * CHIP(int fl) { return (fl & 1) ? "2nd" : (fl & 4) ? ((fl & 8) ? "a-lock" : "A-LOCK") : ((fl & 8) ? "a" : "A"); }
static void status_draw(int force) {
  if (focus_hold) return; // (the start screen: no status line over it, the idle redraw included)
  unsigned char ph = focus_phase;
  focus_phase = 12;
  char buf[sizeof(stat_l)];
  if (stat_view) { strncpy(buf, stat_view, sizeof(buf) - 1); buf[sizeof(buf) - 1] = 0; }
  else if (hist_sel >= 0) {
    strcpy(buf, "History \xc2\xb7 ");
    int n = hist_sel + 1, t = NE, k = strlen(buf);
    if (n >= 10) buf[k++] = '0' + n / 10;
    buf[k++] = '0' + n % 10; memcpy(buf + k, " of ", 4); k += 4;
    if (t >= 10) buf[k++] = '0' + t / 10;
    buf[k++] = '0' + t % 10; buf[k] = 0;
  } else strcpy(buf, os_get_angle_unit() ? "Radians \xc2\xb7 Exact" : "Degrees \xc2\xb7 Exact");
  // a view types letters directly (the command search locks alpha): no 2nd/alpha chip there
  int fl = stat_view && !stat_chip ? 0 : os_key_flags() & 15, lv = battery_lv, r = fl | lv << 4;
  // the middle: a message, else the modes go on as on a TI ("SIMPLIFY OFF", mode's setting)
  const char * mid = smsg[0] || stat_view || answer_simplify_on ? smsg : "\1Simplify off";
  const char * fnl = stat_view || hist_sel >= 0 ? "" : fn_lab;
  if (*fnl && !*mid) { // (focus_fn_drop; beside a long name the angle mode alone)
    mid = "\1" "2nd clear: remove";
    if (ui_text_width(&ui_tr10, buf, -1) + ui_text_width(&ui_tr10, mid + 1, -1) + ui_text_width(&ui_tb10, fnl, -1) > SZ_R + 14)
      if (char * p = strchr(buf, ' ')) *p = 0; // (the room: from 14 + 6 + 4 to UI_W - 30 - 8 - 14 - 4)
  }
  const int df = strcmp(fnl, stat_f);
  int dl = force || strcmp(buf, stat_l), dm = force || df || strcmp(mid, stat_m), dr = force || df || r != stat_r;
  const ui_face * const lf = &ui_tb10;
  const int c2 = fl & 1, cw = fl & 3 ? ui_text_width(lf, CHIP(fl), -1) + 10 : 0; // (the 2nd / alpha chip)
#ifdef FLOWCE_EVO // (no battery: the SDK has no call for its level)
  enum { BX = UI_W - 6 };
#else
  enum { BX = UI_W - 30 }; // (the battery: it ends with the page's lines)
#endif
  const int fx = BX - 8 - ui_text_width(lf, fnl, -1) - 2 * (strchr(fnl, 1) != 0), zx = *fnl ? fx - cw - 14 : SZ_R; // (the name; the zone)
  if (dr && zx != stat_x) { stat_x = zx; dm = true; }
  if (!dl && !dm && !dr) { focus_phase = ph; return; }
  focus_phase = 13;
  if (dl) {
    strcpy(stat_l, buf);
    stat_x0 = 14 + ui_text_width(&ui_tr10, buf, -1) + 6;
    dm = true;
    ui_clip(0, 0, stat_x0, SB);
    ui_fill(0, 0, stat_x0, SB, col(UC_HEAD));
    ui_text(&ui_tr10, buf, 14, 12, UC_HEADSUB, UC_HEAD, 0);
  }
  if (dm) {
    strcpy(stat_m, mid);
    ui_clip(stat_x0, 0, stat_x, SB);
    ui_fill(stat_x0, 0, stat_x - stat_x0, SB, col(UC_HEAD));
    const int cl = (unsigned char)mid[0] < 3; // (1: after the label; 2: the clock)
    const ui_face * mf = mid[0] == 1 ? &ui_tr10 : &ui_tb9;
    const char * mt = mid[0] && cl ? mid + 1 : mid;
    const int mw = ui_text_width(mf, mt, -1);
    int mx = mid[0] == 1 ? stat_x0 + 4 : (UI_W - mw) / 2; // the middle of the screen, unless it would touch the texts beside it
    if (mx + mw > stat_x - 4) mx = stat_x - 4 - mw;
    if (mx < stat_x0 + 4) { mx = stat_x0 + 4; if (mid[0] == 1 && *fnl) mt = ""; }
    ui_text(mf, mt, mx, 12, mid[0] && cl ? UC_HEADSUB : UC_INK, UC_HEAD, 0);
  }
  if (dr) {
    stat_r = r;
    strcpy(stat_f, fnl);
    ui_clip(stat_x, 0, UI_W, SB);
    ui_fill(stat_x, 0, UI_W, SB, col(UC_HEAD));
    if (*fnl) { // the function typed in, at the app's name's place; the caret in a system's letters
      const char * q = strchr(fnl, 1);
      int x = fx + ui_draw_text(lf, fnl, q ? q - fnl : -1, fx, 12, ramp(UC_HEADINK, UC_HEAD), 0);
      if (q) { ui_fill(x, 3, 1, 11, col(UC_HEADINK)); ui_draw_text(lf, q + 1, -1, x + 2, 12, ramp(UC_HEADINK, UC_HEAD), 0); }
    }
    if (cw) {
      const int c = c2 ? UC_BLUE : UC_GREEN, x = (*fnl ? fx : BX) - 8 - cw;
      ui_rrect(0, x, 2, cw, 12, 4, c, UC_HEAD);
      ui_text(lf, CHIP(fl), x + cw / 2, 11, UC_WHITE, c, 1);
    }
    else if (!*fnl) { // the app's name by the battery (the 2nd/alpha chip takes its place)
      ui_text(&ui_tr10, "FlowCE", BX - 8, 12, UC_HEADSUB, UC_HEAD, 2);
    }
#ifndef FLOWCE_EVO
    const int bx = BX;
    ui_rframe(0, bx, 4, 15, 8, 2, UC_HEADSUB, UC_HEAD);
    ui_fill(bx + 15, 6, 1, 4, col(UC_HEADSUB));
    ui_fill(bx + 2, 6, lv > 0 ? (lv * 11 + 3) / 4 : 1, 4, col(lv <= 1 ? UC_RED : UC_HEADSUB));
#endif
  }
  ui_noclip();
  focus_phase = ph;
}
extern "C" void focus_status(void) { status_draw(0); }
void focus_status_label(const char * s) { stat_view = s; stat_chip = 0; status_draw(0); }

// a TI-83 Premium CE's trig key (it has no cos or tan keys): the six functions on a strip over the key
// bar, a digit picks one, enter sin, as KhiCAS's 83 build (k_csdk.c getkey; 0: none); the bar's
// pixels put back after, whatever screen is under it
extern "C" int focus_trig(void) {
  static const char * const fn[6] = {"sin", "cos", "tan", "asin", "acos", "atan"};
  static const int keys[6] = {KEY_CHAR_SIN, KEY_CHAR_COS, KEY_CHAR_TAN, KEY_CHAR_ASIN, KEY_CHAR_ACOS, KEY_CHAR_ATAN};
  oom_soft = 1; // (no memory: the bar is not put back)
  unsigned char * fb = ui_fb + SBOT * UI_W, * keep = (unsigned char *)malloc(UI_W * MB);
  oom_soft = 0;
  if (keep) memcpy(keep, fb, UI_W * MB);
  ui_clip(0, SBOT, UI_W, UI_H);
  ui_fill(0, SBOT, UI_W, MB, col(UC_BAR));
  for (int i = 0; i < 6; ++i) { // "1 sin" centered in each sixth
    const char d[2] = {(char)('1' + i), 0};
    const int dw = ui_text_width(&ui_tb10, d, 1), fw = ui_text_width(&ui_tr10, fn[i], -1), x = 27 + 53 * i - (dw + 4 + fw) / 2;
    ui_draw_text(&ui_tb10, d, 1, x, SBOT + 15, ramp(UC_ACC, UC_BAR), 0);
    ui_draw_text(&ui_tr10, fn[i], -1, x + dw + 4, SBOT + 15, ramp(UC_BARINK, UC_BAR), 0);
  }
  ui_noclip();
  int k;
  for (;;) {
    GetKey(&k);
    if (k == KEY_CTRL_EXIT || k == KEY_CTRL_AC || k == KEY_CTRL_QUIT) { k = 0; break; }
    if (k == KEY_CTRL_EXE) { k = KEY_CHAR_SIN; break; }
    if (k >= KEY_CHAR_1 && k < KEY_CHAR_1 + 6) { k = keys[k - KEY_CHAR_1]; break; }
  }
  if (keep) { memcpy(fb, keep, UI_W * MB); free(keep); }
  return k;
}

const char * focus_msg_next;
void focus_status_keep(const char * msg) { focus_status_msg(focus_msg_next = msg); }
extern "C" void focus_status_msg(const char * msg) {
  char m[sizeof(smsg)];
  if (!msg || !strcmp(msg, session_filename)) m[0] = 0;
  else { strncpy(m, msg, sizeof(m) - 1); m[sizeof(m) - 1] = 0; }
  if (!strcmp(m, smsg)) return;
  strcpy(smsg, m);
  status_draw(0);
}

static int forms_key(); // F4 shows forms (a result is selected, or shown large)
static const char * const tab_word[5] = {"Algebra", "Calculus", "Trig", "Symbols", "More"};
enum { LB = 16 }; // the labels' baseline under SBOT

// tab i's ground (an open menu's tab has its word in the accent color)
void focus_tab_ground(int i, int bank) {
  const int x = 64 * i;
  ui_clip(x, SBOT, x + 64, UI_H);
  ui_fill(x, SBOT, 64, MB, ui_col(bank, UC_BAR));
  ui_fill(x, SBOT, 64, 1, ui_col(bank, UC_BARLINE));
}
// The key bar: a word per key, the menus' names (focus_menu.cc; F4: an answer's forms); 2nd and
// alpha show KhiCAS's own menus. The tab of F-key i in the standard layer; on: its menu is open
void focus_tab(int i, int on, int bank) {
  focus_tab_ground(i, bank);
  const char * w = i == 3 && forms_key() ? "Forms" : tab_word[i];
  ui_draw_text(&ui_tr10, w, -1, 32 + 64 * i - ui_text_width(&ui_tr10, w, -1) / 2, SBOT + LB, ui_ramp(bank, on ? UC_ACC : UC_BARINK, UC_BAR), 0);
  ui_noclip();
}

static int bar_keyflag;
static char bar_sig[100];
static void bar_draw(int keyflag, int force) {
  unsigned char ph = focus_phase;
  focus_phase = 10;
  bar_keyflag = keyflag;
  int layer = keyflag == 1 ? 1 : (keyflag & 0xc) ? 2 : 0;
  char lab[5][20], sig[sizeof(bar_sig)];
  int k = 0;
  sig[k++] = '0' + layer;
  const int words = layer;
  if (!words) sig[k++] = '0' + forms_key();
  else for (int i = 0; i < 5; ++i) { // labels without the padding of the classic bar
    const char * p = console_fkey_label(layer, i);
    while (*p == ' ') ++p;
    int n = strlen(p);
    while (n && p[n - 1] == ' ') --n;
    if (n > 19) n = 19;
    memcpy(lab[i], p, n); lab[i][n] = 0;
    if (lab[i][0] >= 'a' && lab[i][0] <= 'z') lab[i][0] -= 32;
    if (k + n + 2 < (int)sizeof(sig)) { memcpy(sig + k, lab[i], n); k += n; sig[k++] = '|'; }
  }
  sig[k] = 0;
  if (!force && !strcmp(sig, bar_sig)) { focus_phase = ph; return; }
  // the plain layer where only the forms tab changed (an answer came or went): that tab alone, over
  // the bar as it is (the five tabs were a tenth of an enter)
  const int one = !force && !layer && bar_sig[0] == '0' && bar_sig[1] && !bar_sig[2];
  strcpy(bar_sig, sig);
  focus_phase = 11;
  int band = ui_band_open(MB) >= MB; // no blank frame when the labels change
  if (band) { ui_band_begin(SBOT, UI_H); if (one) ui_band_load(); }
  ui_clip(0, SBOT, UI_W, UI_H);
  if (one) focus_tab(3, 0, 0);
  else if (!words) {
    ui_fill(0, SBOT, UI_W, MB, col(UC_BAR));
    ui_fill(0, SBOT, UI_W, 1, col(UC_BARLINE));
    for (int i = 0; i < 5; ++i) focus_tab(i, 0, 0);
  } else {
    ui_fill(0, SBOT, UI_W, MB, col(UC_BAR));
    ui_fill(0, SBOT, UI_W, 1, col(UC_BARLINE));
    for (int i = 0; i < 5; ++i) {
      ui_text(&ui_tr10, lab[i], 32 + 64 * i, SBOT + LB, UC_BARINK, UC_BAR, 1);
    }
  }
  ui_noclip();
  if (band) {
    ui_band_end();
  }
  ui_band_close();
  focus_phase = ph;
}
void focus_bar(int keyflag) { bar_draw(keyflag, 0); }
// the bar as 5 text tabs (the command search's categories), tab on drawn as an open menu's tab
void focus_bar_tabs(const char * const * labels, int on) {
  int band = ui_band_open(MB) >= MB;
  if (band) ui_band_begin(SBOT, UI_H);
  ui_clip(0, SBOT, UI_W, UI_H);
  ui_fill(0, SBOT, UI_W, MB, col(UC_BAR));
  ui_fill(0, SBOT, UI_W, 1, col(UC_BARLINE));
  for (int i = 0; i < 5; ++i) {
    ui_text(&ui_tr10, labels[i], 32 + 64 * i, SBOT + LB, i == on ? UC_ACC : UC_BARINK, UC_BAR, 1);
  }
  ui_noclip();
  if (band) ui_band_end();
  ui_band_close();
  bar_sig[0] = 0; // the console's own bar is drawn again by the next bar_draw
}

// ------------------------------------------------------------------ the stage
// A model (what the stage shows) is computed first; painting rows draws whatever intersects them.
// Repaints go through the RAM strip (ui_band_*), so the screen never shows a blank frame:
// typing repaints the expression's rows, a move in the history the entries whose selection
// changed, and a scroll moves the pixels (memmove, gliding in steps) and paints the rows uncovered.

static void stage_paint(int y0, int y1) { // rows [y0, y1) of the stage, in the current band
  ui_clip(0, y0, UI_W, y1);
  ui_fill(0, y0, UI_W, y1 - y0, col(UC_BG));
  int bot = M.hist ? HB : M.hero_y, yy = ST + TOP - M.scroll;
  for (int k = 0; k < M.col_n; ++k) {
    const fent & e = E[k];
    if (yy + e.h > y0 && yy < y1 && yy < bot && y0 < bot) { // (y0: a clip upside down drew all over memory)
      ui_clip(0, y0 > ST ? y0 : ST, UI_W, y1 < bot ? y1 : bot);
      draw_entry(e, yy, k == M.sel, M.selout, !M.hist || k < M.col_n - 1);
    }
    yy += e.h;
  }
  if (M.hist) {
    if (y1 > HB) { ui_clip(0, y0 > HB ? y0 : HB, UI_W, y1); hero_peek_paint(HB); }
  } else if (M.hero_y < y1) {
    ui_clip(0, y0 > M.hero_y ? y0 : M.hero_y, UI_W, y1);
    hero_paint();
  }
  ui_noclip();
}

static int stage_shift; // the next stage_rows moves the stage up by so many rows first (down if < 0), its first band ready
static void shift_now(unsigned char * scr) {
  const int d = stage_shift;
  stage_shift = 0;
  if (d > 0) memmove(scr + ST * UI_W, scr + (ST + d) * UI_W, (HB - ST - d) * UI_W);
  else if (d < 0) memmove(scr + (ST - d) * UI_W, scr + ST * UI_W, (HB - ST + d) * UI_W);
}
static void stage_rows(int y0, int y1) { // repaints rows [y0, y1) through the strip
  if (y0 < ST) y0 = ST;
  if (y1 > SBOT) y1 = SBOT;
  if (y0 >= y1) return;
  int rows = ui_band_open(64);
  unsigned char * scr = ui_fb; // the screen (no band open)
  if (!rows) { shift_now(scr); stage_paint(y0, y1); return; } // no memory: directly
  for (int b = y0; b < y1; b += rows) {
    int e = b + rows < y1 ? b + rows : y1;
    ui_band_begin(b, e);
    unsigned char ph = focus_phase;
    focus_phase = 30;
    stage_paint(b, e);
    focus_phase = 31;
    if (stage_shift) shift_now(scr);
    ui_band_end();
    focus_phase = ph;
    key_latch(); // (a key typed during a repaint of the stage, 0.3 s after a menu, is kept)
  }
}

static int entry_top(int k) { int y = ST + TOP - M.scroll; for (int i = 0; i < k; ++i) y += E[i].h; return y; }

// The screen still shows the Focus stage: it only uses palette entries >= 128, every other
// KhiCAS screen (menus, graphs, the editor) only < 128.
static int screen_is_ours() { // a grid of 6 x 6 points: a message box over the stage hits some
  for (int y = 3; y < UI_H; y += 46)
    for (int x = 3; x < UI_W; x += 62)
      if (ui_fb[y * UI_W + x] < 128) return 0;
  return 1;
}
// idle: whether F4 has other forms of the answer shown large, for its hint; false: nothing to do
bool focus_forms_warm() {
  if (hm != HM_RESULT || !NE || !screen_is_ours()) return false;
  const int l = E[NE - 1].out;
  if (console_forms_known((const char *)Line[l].str) >= 0 || is_text(shown(Line[l].str)) || !console_forms_warm(l)) return false;
  if (console_forms_known((const char *)Line[l].str) == 1) { stage_rows(hy0 + hh - 21, hy0 + hh); ui_band_close(); focus_phase = 0; }
  return true;
}

// idle, the line empty under a history: its keys drawn (with the repaint they cost each calculation 70 ms); false: nothing to do
bool focus_hint_warm() {
  if (hint_on || hm != HM_HINT || !NE || M.hist || hh < 40 || !screen_is_ours()) return false;
  hint_on = true;
  stage_rows(hy0 + hh - 21, hy0 + hh); ui_band_close(); focus_phase = 0;
  return true;
}

// idle in the history: whether the entry selected has steps, its hint drawn; false: nothing to do
bool focus_peek_warm() {
  if (!peek_due || !M.hist || !screen_is_ours()) return false;
  const char * const w = peek_right();
  if (w != peek_was) { peek_was = w; stage_rows(HB, SBOT); ui_band_close(); focus_phase = 0; }
  peek_due = false; // (after the drawing: it takes peek_was as it is)
  return true;
}

// Calculating: enter on a long calculation left the prompt ("Type a calculation") on screen for
// seconds, no sign of work (the user, 2026-10-07). While giac works, its control_c checks call
// focus_busy_tick (main.cc sets giac::control_c_hook): after 0.4 s the prompt becomes
// "Calculating" over three dots lit in turn, 4 a second. A quick answer shows nothing. The steps'
// waiting screen (focus_steps.cc) has the dots at once, at its row.
// The time of the next frame, not the frame of the elapsed time: (t >> 13) % 3 in 32 bits was a
// remainder loop in the OS at every 8th check (0.3% of a calculation).
static long busy_next = -1; // clock() (32768 Hz) when the dots change next; -1: no calculation
static signed char busy_fr;
static int busy_y; // the dots' top row, 0 under the prompt
// Enter: the line goes into the history on screen with its answer, in one repaint; before it only when
// the calculation lasts (0.1 s: focus_busy_tick)
namespace giac { extern size_t stack_floor; } // (kglobal.cc)
static bool disp_wait;
static long disp_t;
void focus_disp_later() {
#ifdef TICE
  disp_wait = true;
  disp_t = (long)(clock)();
#else
  focus_disp(1);
#endif
}
void focus_busy(int on) { // on > 1: the dots' top row
#ifdef TICE
  if (on != 1) disp_wait = false; // (a view with its own waiting screen, or done)
  busy_next = !on ? -1 : disp_wait ? disp_t + 3277 : (long)(clock)() + (on > 1 ? 0 : 13107); // 0.4 s ((clock): giac's first.h makes clock() 0)
  busy_fr = on > 1 ? 2 : -1;
  busy_y = on > 1 ? on : 0;
#endif
}
bool focus_busy_tick() {
#ifdef TICE
  static unsigned char calls;
  if (busy_next < 0 || (++calls & 7)) return false; // the clock every 8 checks (it cost 3% of a sum)
  long t = (long)(clock)();
  if (t < busy_next) return false;
  if (disp_wait) {
    if (!screen_is_ours()) { busy_next = -1; return false; }
    busy_next = disp_t + 13107;
    if ((size_t)&t > giac::stack_floor + 4096) focus_disp(1); // (deep in a recursion: at a later check)
    else busy_next = t + 1024;
    return false;
  }
  busy_next = t + 8192; // 4 frames a second
  int fr = busy_fr < 0 || busy_fr == 2 ? 0 : busy_fr + 1;
  int m = hy0 + hh / 2 - 2, b = busy_y ? busy_y + 9 : m + 20; // where hero_paint wrote the prompt
  const int x0 = UI_W / 2 - 15;
  if (!screen_is_ours() || (busy_fr < 0 && (hm != HM_HINT || M.hist))) { busy_next = -1; return false; } // (a program draws)
  if (busy_fr < 0) {
    focus_status_msg(STOP_KEYS);
    ui_noclip();
    ui_fill(0, m - 18, UI_W, b + 10 - (m - 18), col(UC_BG)); // the prompt and its key hints
    ui_text(&ui_tr12, "Calculating", UI_W / 2, m, UC_SUB, UC_BG, 1);
  }
  for (int k = 0; k < 3; ++k) ui_rrect(0, x0 + 12 * k, b - 9, 6, 6, 3, k == fr ? UC_ACC : UC_LINE, UC_BG);
  busy_fr = (signed char)fr;
#endif
  return false;
}

static __attribute__((noinline)) void compute_model() {
  focus_phase = 20;
  scan_lines();
  int cl = console_caret() < 0 ? Start_Line + Cursor.y : -1; // a history line, or -1
  M.hist = cl >= 0 && cl < Last_Line && NE > 0;
  scan(M.hist ? entry_of_line(cl) : -1);
  focus_phase = 6;
  const char * s = (const char *)Console_GetEditLine();
  if (s && *s) hero_last = 0;
  int show_last = !TOP && !M.hist && hero_last && NE && (!s || !*s); // (TI look: never)
  M.col_n = show_last ? NE - 1 : NE;
  int y = 0;
  for (int k = 0; k < M.col_n; ++k) y += E[k].h;
  M.col_h = y;
  M.sel = M.hist ? entry_of_line(cl) : -1; M.selout = 0;
  if (M.hist) { act_y = 0; act_sel = -1; } // (the answer shown large went into the history)
  if (M.sel >= 0) M.selout = cl != E[M.sel].in;
  M.form = M.sel >= 0 && E[M.sel].out >= 0 ? shash(shown(Line[E[M.sel].out].str)) : 0;
  hist_sel = M.sel;
  if (M.hist) {
    int top = 0;
    for (int k = 0; k < M.sel; ++k) top += E[k].h;
    int bot = top + E[M.sel].h, view = SH - PEEK;
    if (!PM.hist) hscroll = M.col_h + PEEK - SH;
    if (top < hscroll + 4) hscroll = top - 4;
    if (bot > hscroll + view) hscroll = bot - view;
    int lo = M.col_h + PEEK - SH < -4 ? M.col_h + PEEK - SH : -4, hi = M.col_h + PEEK - SH;
    if (hscroll > hi) hscroll = hi;
    if (hscroll < lo) hscroll = lo;
    M.scroll = hscroll;
  } else {
    int keep = M.col_n ? E[M.col_n - 1].outh + 12 : 0;
    if (show_last) keep = 0; // (an answer has the screen alone)
    M.scroll = M.col_n ? M.col_h - keep : 0;
    if (M.col_n && E[M.col_n - 1].out < 0) M.scroll = M.col_h - (E[M.col_n - 1].inh + 12);
  }
  M.hero_y = ST + TOP + M.col_h - M.scroll;
  if (!M.hist && M.hero_y < ST) M.hero_y = ST;
  M.ll = Last_Line;
}

// a move in the history, the stage's content going up by d rows (down if d < 0): the rows uncovered and
// the entry now selected, then the one that was; each row painted once
static void move_stage(int d) {
  if (d >= SH / 2 || d <= -SH / 2) { stage_rows(ST, SBOT); return; }
  int a = 0, b = 0, oa = 0, ob = 0; // the entries' rows, now and before
  if (M.sel >= 0 && (M.sel != PM.sel || M.selout != PM.selout || M.form != PM.form)) { a = entry_top(M.sel); b = a + E[M.sel].h; }
  if (PM.sel >= 0 && PM.sel < M.col_n && PM.sel != M.sel) { oa = entry_top(PM.sel); ob = oa + E[PM.sel].h; }
  if (d) { // with the rows uncovered
    const int ua = d > 0 ? HB - d : ST, ub = d > 0 ? HB : ST - d;
    if (a >= b) { a = ua; b = ub; }
    else { if (ua < a) a = ua; if (ub > b) b = ub; }
    if (a < ST) a = ST;
    if (b > HB) b = HB;
  }
  if (oa < ST) oa = ST;
  if (ob > HB) ob = HB;
  if (oa < ob && a < b) { // both in one band, or the old one's rows the first did not paint
    const int lo = oa < a ? oa : a, hi = ob > b ? ob : b;
    if (hi - lo <= 64) { a = lo; b = hi; }
    if (oa >= a && oa < b) oa = b;
    if (ob > a && ob <= b) ob = a;
  }
  stage_shift = d;
  stage_rows(a, b);
  stage_rows(oa, ob);
}

bool focus_hold; // the start screen stays while the session loads (it painted half a console)
void focus_disp(int mode) {
  if (focus_hold) return;
  disp_wait = peek_due = hint_on = false;
  focus_phase = 1;
  const char * es = (const char *)Console_GetEditLine();
  int nonempty = es && *es;
  (void)mode; // KhiCAS asks for full redraws on most cursor moves: what changed is computed here
  ui_set_theme(ui_themes[theme_i]); // cheap; repairs entries 128-255 if anything reset the palette
  int ours = PM.ll == Last_Line && screen_is_ours();
  if (ours && !PM.hist && hm != HM_RESULT && console_caret() >= 0 && nonempty && console_edit2d()) {
    // typing: only the expression changed (the entries above did not move; after a result shown
    // large, the first key takes the full path: that entry goes back into the column)
    int was_math = hm == HM_MATH, oy0 = hb_y0, oy1 = hb_y1;
    hero_prepare(M.hero_y, SBOT - M.hero_y);
    if (strcmp(fn_lab, stat_f)) status_draw(0);
    {
      if (was_math) stage_rows(oy0 < hb_y0 ? oy0 : hb_y0, oy1 > hb_y1 ? oy1 : hb_y1);
      else stage_rows(M.hero_y, SBOT);
      ui_band_close();
      focus_phase = 0;
      return;
    }
  }
  if (!nonempty) hero_lv = HERO_LV; // a new expression starts large
  compute_model();
  if (ours && M.hist != PM.hist && !nonempty && M.col_n == PM.col_n && M.col_h == PM.col_h && M.scroll == PM.scroll) {
    // into the history or out of it, the edit line empty, the screen staying as it was: the entry
    // selected (or no longer) and the rows under the entries (the edit line, or its peek)
    focus_phase = 24;
    if (!M.hist) hero_prepare(M.hero_y, SBOT - M.hero_y);
    const int k = M.hist ? M.sel : PM.sel;
    if (k >= 0 && k < M.col_n) { const int t = entry_top(k); stage_rows(t, t + E[k].h); }
    stage_rows(entry_top(M.col_n) - 1, SBOT); // (the last entry's line: not in the history)
    ui_band_close();
    status_draw(0);
    bar_draw(bar_keyflag, 0);
    PM = M;
    focus_phase = 0;
    return;
  }
  if (ours && M.hist && PM.hist && M.col_n == PM.col_n && M.col_h == PM.col_h) {
    // a move in the history: scroll if needed, then the entries whose selection changed
    // (in one go: the pixels moved as the new entry's rows are ready, then the old entry)
    focus_phase = 21;
    peek_due = !nonempty && M.selout; // (whether it has steps: up to 0.13 s of giac's parser, each key waited for it)
    move_stage(M.scroll - PM.scroll);
    focus_phase = 23;
    if (!nonempty && !peek_due && peek_right() != peek_was) stage_rows(HB, SBOT);
    ui_band_close();
    status_draw(0);
    bar_draw(bar_keyflag, 0); // (symbols on an input, forms on an answer)
    PM = M;
    focus_phase = 0;
    return;
  }
  // the status line drawn again where it changed, unless a page covered the screen (they
  // invalidate it) or KhiCAS drew there (11 ms twice for each answer: the line before the
  // calculation and after)
  if (!M.hist) hero_prepare(M.hero_y, SBOT - M.hero_y); // (the function's name in the status line)
  status_draw(PM.ll < 0 || !screen_is_ours());
  focus_phase = 7;
  stage_rows(ST, SBOT);
  ui_band_close();
  focus_phase = 8;
  // the bar drawn again where it changed, unless a page covered the screen (they invalidate it) or
  // KhiCAS drew there (a new answer only: the forms tab)
  bar_draw(bar_keyflag, PM.ll < 0 || !screen_is_ours());
  PM = M;
  focus_phase = 0;
  if (ui_fading()) focus_fade_in(); // (after the start screen: drawn at the background's color)
}

// the last answer is the current one: shown large (TI look: just computed, the edit line empty,
// as the OS keeps it in the history), enter opens its steps, F4 cycles its forms
static int fresh() {
  return hm == HM_RESULT;
}
// F4 cycles the forms of a result: one selected in the history, or the last one shown large
int focus_result_line() {
  int cl = console_caret() < 0 ? Start_Line + Cursor.y : -1; // the history line of the cursor
  if (cl >= 0 && cl < Last_Line) return Line[cl].type == LINE_TYPE_OUTPUT ? cl : -1;
  return fresh() && NE ? E[NE - 1].out : -1;
}
static int forms_key() { return focus_result_line() >= 0; }
static __attribute__((noinline)) const char * entry_steps(int k, const char ** ans) {
  const char * s = steps_input(E[k]);
  if (s) *ans = shown((const char *)Line[E[k].out].str);
  // (DeltaCE) Ans in it (solve(Ans=0,x) from the answer actions): the answer before, in parentheses
  static char * sub;
  const char * p = s ? strstr(s, "ans()") : 0;
  if (p && k > 0 && E[k - 1].out >= 0 && Line[E[k - 1].out].str) return ans_out(s, (const char *)Line[E[k - 1].out].str, sub);
  return p ? 0 : s; // (Ans and no answer before: no steps)
}
const char * focus_steps_input(const char ** ans) { return fresh() && NE ? entry_steps(NE - 1, ans) : 0; }
// the same for the calculation whose answer is history line l
const char * focus_steps_at(int l, const char ** ans) {
  scan_lines();
  const int k = l < Last_Line ? entry_of_line(l) : -1;
  return k >= 0 && k < NE ? entry_steps(k, ans) : 0;
}
bool focus_is_text(const char * s) { return is_text(s); }
// History by calculations, as the prototype: the console line to select for dir 0 up, 1 down,
// 2 left (the input), 3 right (the result); Last_Line for the edit line. Up and down keep the
// part (input or result) that is selected.
int focus_hist_line(int dir) {
  focus_status_msg(0); // clears "Oldest calculation"
  scan_lines();
  if (!NE) return Last_Line;
  int cl = console_caret() < 0 ? Start_Line + Cursor.y : Last_Line, k = cl < Last_Line ? entry_of_line(cl) : NE;
  int in = k < NE && cl == E[k].in;
  if (dir == 2 || dir == 3) {
    if (k >= NE) return cl;
    int l = dir == 2 ? E[k].in : E[k].out;
    return l >= 0 ? l : cl;
  }
  int k2 = dir == 0 ? (k > 0 ? k - 1 : -1) : k + 1;
  if (k2 < 0) { focus_status_msg("Oldest calculation"); return cl; }
  if (k2 >= NE) return Last_Line;
  int l = in ? E[k2].in : E[k2].out;
  return l >= 0 ? l : (E[k2].out >= 0 ? E[k2].out : E[k2].in);
}

void focus_repaint(int y0, int y1) { stage_rows(y0, y1); ui_band_close(); }
void focus_bar_redraw() { bar_draw(bar_keyflag, 1); }
void focus_bar_reset() { bar_draw(0, 1); }
int focus_bar_layer() { return bar_sig[0] > '0'; } // (1: the 2nd or alpha words shown)
int focus_view;
// a full-screen view (the command search) drew over everything with entries >= 128, so
// screen_is_ours() cannot tell: forget what is on screen
void focus_invalidate() { PM.ll = -1; for (int k = 0; k < NE; ++k) E[k].est = 2; }

void focus_init() {
  const char * t = read_file("FocusUI"); // the theme chosen last: its digit (P or N before 2.0)
  theme_i = !t ? 0 : t[0] == 'N' ? 1 : t[0] > '0' && t[0] < '0' + UI_NTHEMES ? t[0] - '0' : 0;
  ui_set_theme(ui_themes[theme_i]);
  read_battery();
}
static void save_ui() {
  const char d[2] = {(char)('0' + theme_i), 0};
  write_file("FocusUI", d, 2);
}
// every Focus pixel is a palette entry: the new theme shows at once, without a redraw
int focus_theme() { return theme_i; }
void focus_set_theme(int i) {
  theme_i = i;
  ui_set_theme(ui_themes[i]);
  save_ui();
}
extern "C" void focus_idle(int away) { // getkey, after a few idle seconds
  if (away) read_battery();
  status_draw(0);
}
// turned on after 2nd ON at the console's key wait (getkey; not after the idle power-off, nor in a
// menu or a view): the start screen played again, then the console drawn whole
extern "C" void focus_wake(void) {
  focus_splash(2);
  focus_splash_exit();
  focus_invalidate();
  bar_keyflag = GetSetupSetting(0x14); // (2nd ON left the 2nd layer up: the keys as they are now)
  focus_disp(0);
}
void focus_evaluated() { hero_last = 1; act_sel = -1; }
// (DeltaCE) the action row's selection: the action selected (-1: none, the row's count: "more"),
// -1 without a row; select k (-1: none) and repaint the row and the steps chip; 0: no row shown
int focus_act() { return act_y ? act_sel : -1; }
int focus_act_select(int k) {
  if (!act_y || k < -1 || k > act_n) return 0;
  if (k != act_sel) { act_sel = k; focus_repaint(act_y - 14, act_y + 5); }
  return 1;
}
int focus_clear_hero() {
  if (!hero_last) return 0;
  hero_last = 0;
  focus_disp(1);
  return 1;
}
const mi_metrics & focus_metrics() { return ui_math_metrics(hero_lv, hero_fl ? hero_fl : MI_F_CALLBOX | MI_F_HINTS); } // as drawn
