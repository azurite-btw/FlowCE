// Device side of the MathPrint-style input (mathinput.cc): draws a layout with KhiCAS's fonts,
// in the style of the results (kdisplay.cc), so input and output look the same.
#include <string.h>
#include "console.h"
#include "main.h"
#include "mathinput.h" // last: it maps std to ustl on the calculator

namespace xcas {
  void text_print(int fontsize,const char * s,int x,int y,int c,int bg,int mode); // kdisplay.cc
}

// KhiCAS fonts: big = text_print size 18 (8 px per char; glyphs up to 11 px above and 3 below
// the baseline, so a plain line fits a 15 px console row), small = size 12 (exponents, bounds:
// 5 px per char). text_print's y is not the baseline: it is 4 (big) / 3 (small) px below it.
extern const mi_metrics mi_device_metrics={{8,11,3},{5,7,2},2,0,0,0,0,0,0}; // extern: a const is internal otherwise

static const int MI_INK=COLOR_BLACK;

