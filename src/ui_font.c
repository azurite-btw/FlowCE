// ui_font.c - draws the 4-shade fonts of ui_fontdata.c (see ui_font.h, tools/fonts/mkfonts.py).
#include <stdlib.h>
#include "ui_font.h"
#include "ui_gfx.h"
#include "ramcode.h"
#if defined TICE || defined FLOWCE_EVO
extern volatile char oom_soft; // allocator_custom.c: NULL when memory is short
#else
static char oom_soft;
#endif

// glyph codes above 0x7f: 0x80 + index here (same order as EXTRA in mkfonts.py)
static const unsigned short extra_cp[] = {0x3c0, 0x2212, 0xb7, 0x3b8, 0x3a3, 0xb1, 0xd7, 0x221e,
                                          0x2192, 0x2264, 0x2265, 0x2260, 0x2248, 0x2026, 0x3bc, 0x3c3, 0x3bb, 0x222a,
                                          0x222b, 0x2211, 0x220f, 0x2218}; // (μ σ λ: text faces; ∪ ∫ ∑ ∏ ∘: math)

unsigned ui_utf8(const char ** sp, const char * end) {
  const unsigned char * s = (const unsigned char *)*sp;
  if ((end && (const char *)s >= end) || !*s) return 0;
  unsigned c = *s++;
  int n = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;
  if (n) c &= 0x3f >> n;
  for (; n && (!end || (const char *)s < end) && (*s & 0xc0) == 0x80; --n) c = (c << 6) | (*s++ & 0x3f);
  *sp = (const char *)s;
  return c;
}

static int code_of(unsigned cp) {
  if (cp < 0x80) return cp;
  for (unsigned i = 0; i < sizeof(extra_cp) / sizeof(extra_cp[0]); ++i)
    if (extra_cp[i] == cp) return 0x80 + i;
  return -1;
}

const ui_glyph * ui_glyph_of(const ui_face * f, unsigned cp) {
  int c = code_of(cp);
  if (c < 0) return 0;
  unsigned char i = f->index[c];
  return i == 255 ? 0 : f->glyphs + i;
}

int ui_text_width(const ui_face * f, const char * s, int n) {
  const char * e = n < 0 ? 0 : s + n;
  int w = 0;
  unsigned cp;
  while ((cp = ui_utf8(&s, e))) {
    const ui_glyph * g = ui_glyph_of(f, cp);
    if (g) w += g->adv;
  }
  return w;
}

// the 4 pixels of a glyph byte, high bits first: their masks and the level-2 value under each
static const unsigned char pmask[4] = {0xc0, 0x30, 0x0c, 0x03}, pmid[4] = {0x80, 0x20, 0x08, 0x02};
#ifdef TICE
// the same loop in assembly (tools/asm/ui_blit.asm), for glyphs not clipped horizontally and not
// opaque: KhiCAS runs from flash, where every instruction fetch is slow
#include "ui_blit_code.h" // (run from RAM: ~50 ms of a menu's opening from flash)
typedef void (*ui_blit_fn)(unsigned char *, const unsigned char *, unsigned char, unsigned char,
                           unsigned char, const unsigned char *);
unsigned char ui_blit_c; // test switch (tools/emu pokes it): 1 = always the C loop
#endif

// rows of 2-bit pixels (4 per byte, high bits first, rows back to back) starting at pixel mi of
// *bp, w wide, drawn at dst (screen rows); only columns [xa, xb) are touched. No shifts in the
// loop (each one is a helper call on the eZ80): masks walk the byte, consumed bits are cleared,
// so a zero byte means the rest of it is transparent.
static void blit_rows(unsigned char * dst, const unsigned char * bp, unsigned char mi, unsigned char uw,
                      unsigned char rows, unsigned char xa, unsigned char xb, const unsigned char * ramp, int opaque) {
#ifdef TICE
  if (!ui_blit_c && !xa && xb == uw && !opaque) {
    ((ui_blit_fn)(const void *)ui_blit2_code)(dst, bp, mi, uw, rows, ramp);
    return;
  }
#endif
  unsigned char r0 = ramp[0], r1 = ramp[1], r2 = ramp[2], r3 = ramp[3], clipx = xa || xb < uw;
  unsigned char b = *bp++;
  if (mi) b &= 0xff >> (2 * mi);
  for (unsigned char yy = 0; yy < rows; ++yy, dst += UI_W) {
    unsigned char * q = dst;
    for (unsigned char xx = 0; xx < uw;) {
      if (!b && !opaque) { // the rest of this byte is transparent
        unsigned char t = 4 - mi;
        if (t > uw - xx) t = uw - xx;
        xx += t; q += t; mi += t;
        if (mi == 4) { mi = 0; b = *bp++; }
        continue;
      }
      unsigned char m = pmask[mi], v = b & m;
      b ^= v;
      if (!clipx || (xx >= xa && xx < xb)) {
        if (v) {
          unsigned char o = *q, c = v == m ? r3 : v == pmid[mi] ? r2 : r1;
          if (o == r0 || opaque) *q = c;
          else { // overlaps keep the darker shade
            unsigned char lv = v == m ? 3 : v == pmid[mi] ? 2 : 1;
            unsigned char ol = o == r3 ? 3 : o == r2 ? 2 : o == r1 ? 1 : 0;
            if (lv > ol) *q = c;
          }
        } else if (opaque) *q = r0;
      }
      ++xx; ++q;
      if (++mi == 4) { mi = 0; b = *bp++; }
    }
  }
}

RAMFUNC int ui_draw_glyph(const ui_face * f, unsigned cp, int x, int y, const unsigned char * ramp, int opaque) {
  const ui_glyph * g = ui_glyph_of(f, cp);
  if (!g) return 0;
  int x0 = x + g->ox, y0 = y + g->oy, w = g->w, h = g->h;
  if (x0 >= ui_cx1 || y0 >= ui_cy1 || x0 + w <= ui_cx0 || y0 + h <= ui_cy0 || !w) return g->adv;
  // visible columns [xa, xb) and rows [ya, yb) of the glyph box (all < 256)
  unsigned char xa = x0 < ui_cx0 ? ui_cx0 - x0 : 0, xb = x0 + w > ui_cx1 ? ui_cx1 - x0 : w;
  unsigned char ya = y0 < ui_cy0 ? ui_cy0 - y0 : 0, yb = y0 + h > ui_cy1 ? ui_cy1 - y0 : h;
  unsigned k = (unsigned)ya * (unsigned)w;
  blit_rows(ui_fb + (y0 + ya) * UI_W + x0, f->bits + g->off + k / 4, k & 3, w, yb - ya, xa, xb, ramp, opaque);
  return g->adv;
}

int ui_draw_glyph_v(const ui_face * f, unsigned cp, int x, int ytop, int h, const unsigned char * ramp) {
  const ui_glyph * g = ui_glyph_of(f, cp);
  if (!g || !g->w || !g->h || h <= 0) return g ? g->adv : 0;
  int x0 = x + g->ox, w = g->w;
  if (x0 >= ui_cx1 || x0 + w <= ui_cx0) return g->adv;
  unsigned char xa = x0 < ui_cx0 ? ui_cx0 - x0 : 0, xb = x0 + w > ui_cx1 ? ui_cx1 - x0 : w;
  const int e = h > g->h ? g->h / 3 : 0; // taller: the ends as they are, the middle third stretched (all of it: rough ends)
  for (int yy = 0; yy < h; ++yy) { // each row from the source row at the same height
    int sy = ytop + yy;
    if (sy < ui_cy0 || sy >= ui_cy1) continue;
    const int row = yy < e ? yy : yy >= h - e ? g->h - h + yy : e + ((yy - e) * 2 + 1) * (g->h - 2 * e) / (2 * (h - 2 * e));
    unsigned k = (unsigned)row * (unsigned)w;
    blit_rows(ui_fb + sy * UI_W + x0, f->bits + g->off + k / 4, k & 3, w, 1, xa, xb, ramp, 0);
  }
  return g->adv;
}

int ui_draw_text(const ui_face * f, const char * s, int n, int x, int y, const unsigned char * ramp, int opaque) {
  const char * e = n < 0 ? 0 : s + n;
  int x0 = x;
  unsigned cp;
  if (y - f->size * 2 >= ui_cy1 || y + f->size <= ui_cy0) return ui_text_width(f, s, n); // (a repaint's other bands)
  while ((cp = ui_utf8(&s, e))) x += ui_draw_glyph(f, cp, x, y, ramp, opaque);
  return x - x0;
}

// Shapes drawn with lines (the integral sign, the bar's icons) kept as 2-bit pixels, drawn again
// as a glyph: a third of the calculus card's opening was their lines. The first drawing is the
// real one, read back from its box when the box was clean before and whole inside the clip.
typedef struct { unsigned char kind, a, b, c, w, h, bits[1]; } shape;
enum { SH_N = 24, SH_MAX = 600 }; // (at most ~14 KB, 1-2 KB in use)
static shape * sh_tab[SH_N], sh_new;
static unsigned char sh_next;
static int sh_x, sh_y;
static const unsigned char * sh_ramp; // the ramp of the shape being drawn, 0: not to be kept

int ui_shape(int kind, int a, int b, int c, int x, int y, int w, int h, const unsigned char * ramp) {
  sh_ramp = 0;
  if (w <= 0 || h <= 0 || w > 255 || h > 255 || a > 255 || b > 255 || c > 255) return 0;
  for (int i = 0; i < SH_N; ++i) {
    const shape * s = sh_tab[i];
    if (!s || s->kind != kind || s->a != a || s->b != b || s->c != c) continue;
    if (x >= ui_cx1 || y >= ui_cy1 || x + w <= ui_cx0 || y + h <= ui_cy0) return 1;
    const unsigned char xa = x < ui_cx0 ? ui_cx0 - x : 0, xb = x + w > ui_cx1 ? ui_cx1 - x : w;
    const unsigned char ya = y < ui_cy0 ? ui_cy0 - y : 0, yb = y + h > ui_cy1 ? ui_cy1 - y : h;
    const unsigned k = (unsigned)ya * (unsigned)w;
    blit_rows(ui_fb + (y + ya) * UI_W + x, s->bits + k / 4, k & 3, w, yb - ya, xa, xb, ramp, 0);
    return 1;
  }
  if (x < ui_cx0 || y < ui_cy0 || x + w > ui_cx1 || y + h > ui_cy1 || (unsigned)w * h > 4 * SH_MAX) return 0;
  const unsigned char * p = ui_fb + y * UI_W + x;
  for (int j = 0; j < h; ++j, p += UI_W)
    for (int i = 0; i < w; ++i) if (p[i] != ramp[0]) return 0;
  sh_new.kind = kind; sh_new.a = a; sh_new.b = b; sh_new.c = c; sh_new.w = w; sh_new.h = h;
  sh_x = x; sh_y = y; sh_ramp = ramp;
  return 0;
}

void ui_shape_end(void) {
  const unsigned char * r = sh_ramp;
  if (!r) return;
  sh_ramp = 0;
  const int w = sh_new.w, h = sh_new.h;
  oom_soft = 1; // (no memory: not kept)
  shape * s = (shape *)calloc(1, sizeof(shape) + (w * h + 3) / 4); // (one byte more: the copier reads ahead)
  oom_soft = 0;
  if (!s) return;
  s->kind = sh_new.kind; s->a = sh_new.a; s->b = sh_new.b; s->c = sh_new.c; s->w = w; s->h = h;
  const unsigned char * p = ui_fb + sh_y * UI_W + sh_x;
  unsigned char * q = s->bits, mi = 0;
  for (int j = 0; j < h; ++j, p += UI_W)
    for (int i = 0; i < w; ++i) {
      const unsigned char o = p[i];
      if (o == r[0]) ; // (most of them)
      else if (o == r[3]) *q |= pmask[mi];
      else if (o == r[2]) *q |= pmid[mi];
      else if (o == r[1]) *q |= pmask[mi] & ~pmid[mi];
      else { free(s); return; }
      if (++mi == 4) { mi = 0; ++q; }
    }
  free(sh_tab[sh_next]);
  sh_tab[sh_next] = s;
  sh_next = (unsigned char)(sh_next + 1 == SH_N ? 0 : sh_next + 1);
}
