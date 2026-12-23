# Speed work on FlowCE

What the `speed` branch changes, what it gained, how it was checked, and what is still slow.

All times are from an emulated TI-84 Plus CE with parallel flash (hardware before revision M), OS 5.4.0. The later test builds have not been timed on a real calculator. "Build" numbers are the test builds made along the way; build 10 is the current one.

## Results

### Answers

| Problem | Original | Now (build 5) |
|---|---|---|
| 184 test problems | about 1,443 s | 520 s |
| `integrate(-6*csc(5*x)^2*exp(cot(5*x)),x)` | over 90 s | 7.4 s (first round) |
| `integrate(x*sec(x),x)` | not measured | 1.0 s (over 90 s in build 4) |
| `integrate(sqrt(9+x^2)/x^2,x)` | not measured | 4.4 s (15.5 s in build 4) |

### Steps, analyze and graphs

| Action | Before | After |
|---|---|---|
| Steps pages of 156 problems (build 5 to 6) | 1,226 s | 932 s |
| Steps of ∫√(1+sin⁴x·cos⁶x) from 0 to 2 (build 9 to 10) | over 240 s | 71 s |
| Steps of ∫√(1+x⁴) from 0 to 1 | 22.5 s | 1.9 s |
| Steps of the limit of (2n)^(1/n) − n^(1/n) | 32.9 s | 9.1 s |
| Steps of 30 other slow problems (build 9 to 10) | 503 s | 432 s |
| Analyze, 60 functions (build 6 to 7) | 622 s | 336 s |
| Open a graph, 15 graphs (build 7 to 8) | 36.6 s | 25.1 s |
| Pan a graph right, 15 graphs | 21.1 s | 12.1 s |
| Zoom in, 15 graphs | 28.7 s | 16.5 s |
| Redraw x³+y³=6xy after a pan | 6.8 s | 3.0 s |

### Interface

| Action | Before | After |
|---|---|---|
| Calculus menu, later openings | 420 ms | 205 ms |
| Closing a menu | 170 ms | 90 ms |
| Start, 20 long calculations in the history (build 8 to 9) | 4.6 s | 2.8 s |
| Enter on `1+1`, full history | 320 ms | 200 ms |
| Up in a full history, after the first | 155–180 ms | 45–100 ms |
| Catalog search, 2nd letter (build 9 to 10) | 445 ms | 320 ms |
| Catalog search, 1st letter | 335 ms | 280 ms |

## What changed

### Hot code in RAM

Code running from flash is slow, so the few routines a profile shows at the top run from RAM: function prologues, giac's `gen` copies, the allocator, the glyph and line drawing. They are marked `RAMFUNC` (`src/ramcode.h`). Each byte comes out of the heap, so the list stays short.

### Giac (`src/giac`)

- **Constant checks** look at the structure of an expression first and derive only when terms may cancel.
- **Substitutions** are tested once each, not at every node.
- **Roots of quadratics:** a rational function times an odd power of √(Ax²+Bx+C) is integrated by a direct reduction (`sqrt_quadratic`), not the general search.
- **No elementary antiderivative:** proved early for many roots of polynomials (`genus_rule`) and for polynomials times powers of sine and cosine (`trig_residue`). Such an integral comes back as typed. The `genus_rule` part is left out of KhiCAS + Flow for lack of room.
- **Double integrals** such as that of e^(y²) are done by parts when the inner one has no formula, so some are now exact.
- **Sign checks** try a few values before the exact study.
- **Polynomial roots** are corrected after giac's Schur iterations, which sometimes stopped too early.

### Answers, steps and analyze

- `A cos(u) + B sin(u) = 0` is solved as `tan(u) = -A/B`.
- Steps reject a hopeless substitution with two numeric checks, and remember integrals that failed.
- A definite integral with no antiderivative goes straight to its decimal value, and the steps say so. The old title, "No elementary antiderivative", was false for some, such as √(1+cos x).
- The steps reuse what the answer found out: integrals that failed, the last signs, the last 8 limits.
- Before factoring a radicand to take a square out of the root, a cheap test for a repeated factor.
- Analyze reuses the zeros already found, and solves simple factors and many limits directly.

### Graphs (`src/focus_graph.cc`)

- Smooth parts are evaluated every 4th column and interpolated between. Corners, jumps and poles are evaluated in full.
- A pan moves the points already computed. It is 8 pixels, not 9.
- For equations in x and y, blocks the curve cannot enter are skipped, using a curvature bound. Equations with sin, cos, tan, floor or ceil never skip, because the bound is not reliable for them.

### Interface

- ∫, Σ, √ and the bar's icons are drawn once and kept. The menus' formulas are laid out while the calculator is idle.
- A digit pressed after a menu key acts without waiting for the menu to be drawn.
- Each formula is read once, not once per font size tried.
- **History:** only the entries that can be seen are measured. The others keep their last height or a guess, and are measured while idle. When a guess above the screen is corrected, the scroll position moves with it, so nothing on screen shifts.
- **Catalog search:** the packed descriptions are searched as they are, without unpacking them.
- **Start:** the session loads while the start screen is held. The animation itself is unchanged, by choice.

## Bugs fixed on the way

- sin, cos and tan graphs were wrong for arguments between about −25.1 and −12.6: the CE converts floats from −2²⁴ to −2²³ to integers wrongly.
- After several graphs, the app could quit when no single free block was large enough for the drawing strip.
- Long second derivatives in analyze became rounded decimals with false factors.
- Some asymptotes, intercepts and minimums were missing from analyze.

## Checks

- **Answers:** about 4,800 inputs compared on the PC when the integral rules were added. No formula was lost; some answers have a different but equal form. The later steps and analyze rounds changed none of 4,911 answers.
- **Steps:** 17 of about 3,200 problems differ. Five gained steps they did not have, one got shorter, five got 1 to 5 steps longer.
- **Steps, build 10:** 69 of 1,339 problems differ from build 9: a new title or a new page for 54, three that crashed the PC build now work, another order of terms or a shorter identity for the rest. No steps were lost, and none of 1,448 answers changed.
- **Analyze:** about a third of 1,640 reports changed, nearly all from the second derivative fix. Not every change was read.
- **Screens:** 288 interface screens match from build to build. Curves on 135 graph screens differ by at most 62 edge pixels, by one shade.
- **Sessions:** long runs of graphs, steps and analyses in one session, without a crash.

## Known limits

- A spike narrower than 4 columns between smooth samples is not drawn until zoomed in.
- Zooming a parametric or polar graph shows a rough picture first, and the sharp one 0.2–0.3 s later than build 7 did.
- A few y-values in analyze went from exact to decimal.
- Some integrals were already wrong before this work and still are, such as `1/(1+sqrt(sin(x)))`.
- About 3 KB of flash is free in the variant tested.
- The new integral rules were not checked in degree mode.
- The KhiCAS + Flow variant builds, but was only partly tested.

## Still slow

| What | Time |
|---|---|
| Steps of ∫√(1+sin⁴x·cos⁶x) from 0 to 2 | 71 s |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 34 s |
| Steps of ∫tan x/√(9−cos²x) | 26 s |
| ∫√(tan x) | 24 s |
| Analyze eˣ−x | 11 s |
| Graph of sin(xy)=1/2 | 11 s |
| ∫atan(x)/x | 7.9 s |
| Opening a polar graph | 3.9 s |
| Start, mostly the animation | 2.8 s |
| Catalog search, per letter | about 0.3 s |

## Working on it

Build and test commands, emulator quirks and code pitfalls are in [CLAUDE.md](../CLAUDE.md).
