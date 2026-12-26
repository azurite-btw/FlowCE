# Speed work on FlowCE

What the `speed` branch changes, what it gained, how it was checked, and what is still slow. What each build fixed is under [Checks](#checks). Everything against the original, measured on build 27: [fork.md](fork.md).

All times are from an emulated TI-84 Plus CE with parallel flash (hardware before revision M), OS 5.4.0. The later test builds have not been timed on a real calculator. "Build" numbers are the test builds made along the way; build 11 is build 10 after the [pruning](pruning.md), build 12 has the faster compile and steps, build 13 the smoother drawing, builds 14 to 18 mostly fixes, and build 19 faster steps and analyze. Build 19 is the current one.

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
| The same (build 11 to 12) | 70 s | 9.8 s |
| Steps of ∫√(tan x) | over 90 s, none shown | 11.5 s |
| Steps of ∫tan x/√(9−cos²x) | 27.8 s | 13.2 s |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 33.6 s | 25.3 s |
| Answer of ∫√(tan x) | 23.3 s | 4.0 s |
| Answer of ∫atan(x)/x | 7.8 s | 2.3 s |
| Every calculation: 184 answers (build 11 to 12) | 500 s | 465 s |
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

Smoother drawing (build 12 to 13), from the key press to the last pixel, with the 60 Hz frames in which something on the screen changed:

| Action | Before | After |
|---|---|---|
| Another menu's key in an open menu | 320 ms, 12 frames, the console lit up in between | 256 ms, 6 frames, no flash |
| Highlight in a menu | 144 ms, two lit for 3 frames | 80 ms, one frame |
| Highlight in the catalog | old and new row a frame apart | together |
| Enter on `1+1` | 240 ms, the screen moves twice | 208 ms, once |
| Holding Up in a long history | 256 ms a step | about 180 ms a step |
| Next step on the steps page, a short move | 190 ms | 80 ms |
| The same, a move of most of a screen | 230–310 ms | 250–310 ms, but the top is there after about 50 ms |
| Holding Down on the steps page | the page stood still until the key was released | it follows |

## What changed

### Hot code in RAM

Code running from flash is slow, so the few routines a profile shows at the top run from RAM: function prologues, giac's `gen` copies, the allocator, the glyph and line drawing. They are marked `RAMFUNC` (`src/ramcode.h`). Each byte comes out of the heap, so the list stays short.

Since build 12, division, remainder and two shifts run from RAM too (`src/ramcode.c`), in place of the calculator's boot code. Its division takes 24 steps for any size; ours takes 8 or 16 for small numbers. They were compared with the boot code on 6,000 inputs. 205 bytes of heap, 3 to 4% faster.

### Compiler settings

The flash freed by the pruning was tried on several settings (42 answers, 14 steps pages):

| Setting | Flash | Time |
|---|---|---|
| Link inline threshold 0, not −10 (kept until build 16) | 19 KB | −4% |
| Threshold 5, not 0 (kept, build 17) | 18 KB | answers −7%, steps −3% |
| Threshold 10, not 0: does not fit | 46 KB | answers −7.5%, steps −6% |
| Threshold 15, not 0: does not fit | 62 KB | answers −8%, steps −6% |
| `kgen.cc` at `-O2` | 46 KB | −4.5% |
| Six busy giac files at `-Os` | 73 KB, does not fit | about −4% |
| Float comparisons as calls (kept) | −98 KB | none measured |
| giac's small allocator from RAM | 0, but 800 B of heap | −0.2 to −2% |

### Giac (`src/giac`)

- **Constant checks** look at the structure of an expression first and derive only when terms may cancel.
- **Substitutions** are tested once each, not at every node.
- **Roots of quadratics:** a rational function times an odd power of √(Ax²+Bx+C) is integrated by a direct reduction (`sqrt_quadratic`), not the general search.
- **No elementary antiderivative:** proved early for many roots of polynomials (`genus_rule`) and for polynomials times powers of sine and cosine (`trig_residue`). Such an integral comes back as typed.
- **Double integrals** such as that of e^(y²) are done by parts when the inner one has no formula, so some are now exact.
- **Sign checks** try a few values before the exact study.
- **Polynomial roots** are corrected after giac's Schur iterations, which sometimes stopped too early.

### Answers, steps and analyze

- `A cos(u) + B sin(u) = 0` is solved as `tan(u) = -A/B`.
- Steps reject a hopeless substitution with two numeric checks, and remember integrals that failed.
- A definite integral with no antiderivative goes straight to its decimal value, and the steps say so. The old title, "No elementary antiderivative", was false for some, such as √(1+cos x).
- The steps reuse what the answer found out: integrals that failed, the last signs, the last 8 limits.
- ∫√(tan u) and ∫1/√(tan u), u linear, have a direct answer and direct steps. ∫atan(x)/x and similar are proved to have no formula by a residue, before any search.
- Before factoring a radicand to take a square out of the root, a cheap test for a repeated factor.
- Analyze reuses the zeros already found, and solves simple factors and many limits directly.

### Graphs (`src/focus_graph.cc`)

- Smooth parts are evaluated every 4th column and interpolated between. Corners, jumps and poles are evaluated in full.
- A pan moves the points already computed. It is 8 pixels, not 9.
- For equations in x and y, blocks the curve cannot enter are skipped, using a curvature bound. Equations with sin, cos, tan, floor or ceil never skip, because the bound is not reliable for them.

### Interface

- ∫, Σ, √ are drawn once and kept. The menus' formulas are laid out while the calculator is idle.
- A digit pressed after a menu key acts without waiting for the menu to be drawn.
- Each formula is read once, not once per font size tried.
- **History:** only the entries that can be seen are measured. The others keep their last height or a guess, and are measured while idle. When a guess above the screen is corrected, the scroll position moves with it, so nothing on screen shifts.
- **Catalog search:** the packed descriptions are searched as they are, without unpacking them.
- **Menus:** another menu's key draws its card over the open one. Rows where the old card would show beside the new one are composed from the console first.
- **Highlights:** the row left and the row reached are drawn in one strip when it holds both.
- **History moves:** the pixels move once, when the new entry is ready to be shown. Each row is drawn once.
- **Enter:** the line moves into the history together with its answer. If the calculation takes more than 0.1 s, it moves then. Factorials and powers of 2 digits and up move at once, because giac may work on them without calling back.
- **Steps page:** a move shifts the pixels already drawn and moves the line that marks the step. Only the rows uncovered are drawn, and a key pressed meanwhile keeps what is done.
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
- **Build 13:** 1,448 answers on the PC and 184 on the emulator are unchanged, and so are 120 steps pages and the analyze sessions. Random keys in the menus, the history and the catalog end on the same screens as build 11, apart from key slips of the emulator that both builds show. One pixel of one steps page differs by a shade.
- **Correction:** builds 10 to 13 did change some answers. From build 10 on, definite integrals of absolute values and of √(square) across a sign change were wrong: ∫₋₁² |x²−1| dx gave 0 instead of 8/3. A cache compared the assumptions on x by their intervals, and those counted as equal. Build 12 also broke functions of a variable named `i`. The comparisons above had no such input; [known.txt](../tools/hostgiac/known.txt) has now. Both are fixed in build 14.
- **Build 14** (fixes of the [audit](audit.md), not speed): 15 of 1,448 answers on the PC differ from build 13, each a correction, a clearer message or an equal form. All 151 known answers are right.
- **Build 15:** 98 KB of flash freed. The compiler's inline float comparisons were wrong somewhere, so analyze missed zeros it searches for numerically: x·sin x had one critical number instead of five, in the original app too. Comparisons as calls fixed it. Also new: trig inequalities, critical numbers on a bounded domain (x·arcsin x), and 3^(x²−2)=4 in 2.3 s instead of 24 s. No answer of the 1,448 changed.
- **Build 16:** the list of what the audit left ([remaining.md](remaining.md)), easiest first.
  - A damaged session, or one that did not load for lack of memory, is kept as `sessold` instead of being overwritten without a word. If loading one ever ends the app, the next start skips it.
  - Integrals: √x/(x⁴+1) from 0 to ∞ did not finish in 90 s and takes 2.8 s; sin²x/x² from 0 to ∞ is π/2 in 0.8 s instead of 1.57073 in 59 s; an integral through a pole says "diverges" instead of coming back unsolved.
  - Answers: `abs(x)=x` is x≥0, sin(x)>x/2 has 0 as its bound, x·cos x at infinity "oscillates", limits and series work in degrees, a number too large to show says so.
  - Steps: trig inequalities, √(x²−x), x⁴√(1−x), tanh, x²/(x²+x+1)²; 41 more of the 1,339 test problems have steps, none lost any.
  - Graphs: piecewise functions open in 1.1 s instead of 2.2 s; sin(x)=0 draws all its lines; the Window prompts show the present values.
- **Build 17:** the rest of that list, done in three parallel parts.
  - A variable holding a value no longer spoils a problem in that variable: with 5 stored in x, x²+2x−63x=456 is solved, has its steps, and x keeps its value. The same for integrals, derivatives, limits, sums, series and inequalities.
  - Graph and analyze follow degree mode, and the steps say "Degrees to radians".
  - Speed: implicit graphs take about half the time (sin(xy)=1/2: 10.7 s, now 5.3 s), analyze of eˣ−x 2.2 s instead of 10.7 s.
  - Answers: solutions over the whole period of cos(x/2) and the like, x+a<3 as x<3−a, the ends of a power series' interval tested, 1/(1+√(sin x)) given up in 0.7 s instead of 52 s.
  - Steps: power sums, odd powers of sec and csc, |f| split at its zeros, inequalities with two trig functions such as cos(2x)<cos(x). Of 134 problems that offered steps and showed none, 31 have steps and 43 no longer offer them.
  - Catalog: 9 more entries, and argument boxes for the list commands.
  - Slower: the steps of (x³+x)/(x²−2x+5)² take 62 s, 49 s in build 15.
  - Checks: 244 known answers right; of 1,448 answers 4 differ, each on purpose. Not tried on a real calculator.
- **Build 18:** analyze finds zeros close to the edge of the domain (5x−2ln(−2x−2)−5 at −1.00334) and close to 0 (eˣ−1000x at 0.001001), which it left out. Of 1,000 functions on the PC, 143 reports changed; an independent scan for sign changes finds no x-intercept missing. It costs 0.2 to 0.6 s for functions that mix x with eˣ or ln x, 2.6 s in the worst case tried.
  cos(x)=2 and other trig equations without a real solution answer "no solution", as their steps do, not two of their infinitely many complex ones. `csolve` still gives those.
  `implicitdiff` works when x or y holds a value.
  Telescoping sums of any function (cos(π/k) − cos(π/(k+1)), arctan, roots) have their value: before, only the steps and the PC build, which has the series pack, found it. √(k+1) − √k diverges to +∞; it said its terms do not go to 0.
  Analyze sees the period of shifted functions: sin(2x+π/6) is shown on 0 to π, in 3.8 s instead of 9.0 s.
- **Build 19:** a fraction over a power of a quadratic with an x term, such as (x²−2x+5)², is no longer split term by term first, which led nowhere (`splits` in `src/steps.cc`).
  Steps of (x³+x)/(x²−2x+5)²: 63 s, now 29 s; x²/(x²+x+1)²: 51 s, now 31 s; (x+3)/(x²+2x+5)²: 36 s, now 18 s, with 25 steps instead of 44. (x²+1)/(x²+2x+2)² takes another way of the same length, 24 s as before.
  Of 1,353 problems on the PC 13 differ from build 18, none lost its steps, and none got longer.
  Analyze no longer calls giac's `solve` for an equation that mixes x (or a root of it) with ln x, eˣ, arctan x...: in 1,660 of them it gave decimals, nothing or an error, never an exact zero. Its own search (`edgeroots`), which ran after it anyway, now tests 0 and 1 exactly and also searches outward from 0 when the domain has other edges.
  Analyze 5x−2ln(−2x−2)−5: 25 s, now 4 s; ln(x)²−√x+1: 37 s, now 18 s; x·arcsin x: 27 s, now 16 s; 17 others take the same time.
  Of 1,000 functions on the PC 36 reports differ from build 18: none lost a point; 9 rows gained one (0 for e^(−x²)+√x−1), √x·ln x−x+20 is now decreasing (it said nowhere), and the others write 1 instead of 1.0.
- **Build 20:** five small fixes to steps and analyze.
  `sin^2(x)>cos(x)` offers its steps like `sin(x)^2>cos(x)` (`plain_pows` in `src/focus_steps.cc`). `diff(x^2,x)+x` with a value in x no longer offers steps it cannot show (`two_meanings` there).
  Equations in sec, csc or cot have steps, by the reciprocal of both sides (sec(x)=2: cos(x)=1/2); so has 1/cos(x)=2. tan(x)²=−1 stops at "no real solution".
  Analyze writes the derivative of sin(2x+π/6) as 2cos(2x+π/6).
  Checks: `check.py full` finds no difference from build 19; 1,364 step texts and 1,000 analyze reports on the PC are unchanged. 12.0 KB of flash free.
- **Build 21:** the medium and hard items left.
  - Analyze: sin(πx) has period 2 and is shown from 0 to 2. x is counted in units of the slope (`unit` in `src/analyze.cc`), as Degrees already did, so the zeros stay multiples of π. x+sin(πx/2) is shown from −4 to 4.
  - Steps: ln(sin(x))<0 undoes the log, asks that its inside is positive, then goes on as sin(x)<1 (`ineq_trig`). A fraction in x and the root of a quadratic has steps by a substitution that removes the root (`euler`): 49 of the 56 problems that offered steps and had none, 1/(x√(x²−x)) in 4 steps. 1/(x√(x²+x)) takes 3.5 s on the calculator, 1/(√(x²+1)+1) 31 s (build 20: 67 s, then none). It is tried only where the other methods found nothing, so no text that existed changed. Its definite integrals with more than two different roots end in decimals: giac's `simplify` never returned.
  - Answers: definite integrals across two very close poles of eˣ, ln, sin, cos or tan say "diverges" (`exact_pole` solves each factor below the bar). `a*x>1` answers by cases: a>0: x>1/a; a<0: x<1/a, and a=0 where that can hold.
  - Graphs: an equation with x and y in one sin, cos or tan only (tan(xy)=1, sin(xy)=1/2) is drawn as the level lines of the inside (`periodic`, `levels`). Before, the picture was wrong: fragments, or closed loops that are not there. It takes longer: tan(xy)=1 9.7 s (7.3 s before), sin(xy)=1/2 9.5 s (5.4 s), sin(x+y)²=1/4 6.8 s (5.6 s), tan(x²+y²)=1 14.1 s (9.8 s).
  - 1.3 KB of flash free (1,286 B) (12.0 KB in build 20).
- **Build 22:** the shared code, and the last batch of fixes.
  - `<` and `>` are on the symbols card (F4), in a fifth row.
  - Answers: `a*sin(x)>1` and its kind answer by cases, as `a*x>1` does (a>0: sin(x)>1/a; a<0: sin(x)<1/a). ∫1/(cos x(cos x−1/500)) from 0 to 2 says "diverges" in 1.0 s, over 150 s before: with two or more factors under the bar and a sin, cos or tan, the poles are looked for before giac integrates (`pole_first`). Such an integral with a value takes about 0.3 s longer (4.2 → 4.5 s).
  - Steps: the first screen is shown as soon as it is laid out, the rest is laid out after it (`first_screen` in `src/focus_steps.cc`). Until all is ready there is no scroll bar, and a key pressed is kept. x²/(x²+x+1)² shows at 20.6 s, 30.0 before; 14 usual problems 77.0 → 63.3 s to the first screen, 74.3 s until ready.
  - Steps for √((x²+1)/(x²+2x+1)), √(1+x)·√(x+x²) and their kind: the roots become one, its squares are taken out (`oneroot`). The other 1,337 step texts compared are unchanged.
  - Graphs: tan(xy)=1 9.7 → 8.0 s, sin(xy)=1/2 9.5 → 7.9 s, sin(x+y)²=1/4 6.8 → 5.2 s, tan(x²+y²)=1 14.1 → 12.6 s, cos(x/y)=0 6.0 → 4.4 s, the same pictures. Ordinary graphs as before.
  - Answers 83.0 → 77.0 s over 42 problems. The hot list now samples graphs too.
- **In build 22 too:** the link step shares repeated machine code (`tools/dev/share.py`): 13,000 short runs, used at 100,000 places, become small functions. The compiler does not do it itself where arguments are pushed for a call, which is most of giac (`push hl; call ~gen; pop hl` alone: 22,000 times).
  - Alone it frees 440 KB and costs 7% of time. The 400 functions where the time goes are left out (`tools/dev/hot.txt`, made by `flowce-bench/hotlist.py`), and the link inlines more (`LTOINL` 5 to 50).
  - Together: 190 KB of flash free (build 21: 1.3 KB); answers 83.0 → 77.8 s over 42 problems (first noted as 76.8: one timer had stopped early), steps 75.0 → 72.1 s over 14.
  - Checks: `check.py full` finds no difference from build 19; 20 deeply nested problems answer as in build 21. The tool expands its result back at each build and compares it with its input.
  - With all four packs (`p1111`) at `LTOINL=15`: it fits with 34 KB free, answers 84.8 s, steps 75.3 s. Only a few pack commands were tried.
- **Build 23:** the cursor on the input line. Each left or right parsed the text twice and went through the whole layout three times. Now the places noted when the line is laid out are looked up (`pt` in `src/mathinput.cc`; `mi_caret`, `mi_move`), and the line is only drawn again.
  - One move: 60 → 35 ms in `12+3x`, 135 → 50 ms in 17 characters, 230 → 90 ms in an integral of 36, 275 → 65 ms in 49. The first move after a paste is as slow as before (0.45 s in the 49 characters), because the size is looked for again.
  - Held: repeats after 0.3 s (0.5) and every 75 ms (270 in the 49 characters). The app repeats the key itself on the console (`arrow_hold` in `src/k_csdk.c`).
  - Checks: `tools/dev/caret_test.cc` compares the lookup with the full search, 259,016 moves on 2,090 texts, all equal. Presses of 20 to 270 ms move once, quick presses are all counted.
- **Build 23 too:** the steps one at a time (`card` in `src/focus_steps.cc`). Enter opens the first step alone; left and right change the step, up and down read on in one taller than the screen, F5 changes between this and the long page. Both draw the same items, laid out once.
  - The line at the top is the problem, or, for a step inside another, that step and what is being worked out. The same part is blue in the equation it comes from, unless it stands inside a parenthesis or a fraction.
  - One step: about 0.1 to 0.2 s, 0.5 s on average and 1 s at worst with large fractions. A key pressed while a step is drawn is taken at once.
  - Checks: `cardtest.py` (to the answer and back, 8 problems, the first screen against the finished one); the long page is the one of build 22 but for one or two pixels of a letter (`steptest.py`, and 120 problems in `stepsession.py`, through F5).
  - Cost: 5.7 KB of flash.
- **Build 24:** the interface overhaul: the answer screen in the look of the steps, and menu functions shown without their call.
  - Answer: what was typed in the strip at the top, the answer alone and centered, one line of keys; the right arrow turns that line into the actions. The end of the calculation before is not shown over it any more.
  - Solve, factor, expand, simplify and partial fractions: a line that is one such call shows its argument only, and the status bar says "Solve for x" (`fn_view` in `src/focus.cc`). The text stays the call. Before the name or after the last parenthesis the call is shown as typed. The history and the answer's strip name the function too.
  - Also analyze, `subst` ("Value at x=2") and a system: its equations one under the other after a brace (`MI_F_SYSTEM` in `src/mathinput.cc`), a comma adds one. Right from the end goes to the end of the letters or the value in the status bar.
  - Menus: whole pages with thin lines (`src/focus_menu.cc`), the algebra menu by name with an example. The scene is not dimmed any more, and nothing beside a card is repainted. Key press to ready, build 23 and now: algebra 215 and 100 ms, calculus 205 and 145, trig 175 and 125, symbols 195 and 125, more 140 and 75. Closing takes the same 95 ms. The graph is hidden while one of its menus is open.
  - Analyze: one part on a screen, the function in the strip, F5 the whole report as before (`report_` in `src/focus_steps.cc`). A period or a window shown stands under the domain. The time to the first screen is unchanged (1.8 s for x^3-3x, 10.8 s for (x^3+1)/(x^2-4)), a part takes 0.1 to 0.4 s. `cardtest.py` with `ANA=1` walks eight functions both ways, `anasession.py` compares the whole report.
  - History, home, key bar: no frame around the selected entry; the keys as words and small triangles (`focus_key_hint` in `src/focus.cc`), no keycaps; the bar's tabs are words, their icons are gone. A move in the history takes 20 to 90 ms, as before.
  - Command search, value prompt, messages: pages with the strip at the top and the keys at the bottom (`plain_page` in `src/focus_menu.cc`), no card, chips or magnifier. A long message goes on several lines (it was cut). Nothing dims the screen any more: `ui_dim` and the colors `UC_DIM`, `UC_DIMBAR` and `UC_SHADOW` are gone.
  - Functions by name: implicit dy/dx and the commands of the 2nd and alpha menus with one or two arguments (`FNS` in `src/focus.cc`), the help line under those with two. With three or more (`powmod`, `quo`, `matrix`) the call stays, as its boxes name the arguments. "Type an expression" goes with the first key typed.
  - Start screen: the name, its line and the wave rise together and fade, then the whole console fades in. The wave no longer flies to the trig tab; the way out takes 0.6 s (0.9 s before).
  - The old text menu is gone: `doMenu` opens the list page at any length (Load session, over 40 variables), left and right move a page. 8.4 KB of flash free.
  - Checks: `fntest.py` (left, right and delete from every place of nineteen lines, against build 23). On purpose, the arrows skip the places between the call's hidden brackets, where delete left `solv(` or half a system.
  - `check.py full` against build 19: answers, steps, analyses, cursor and long graph sessions equal; every scene of the interface and the history, and the last one of each graph, differs by the new look (all looked at).
- **Build 25:** the fixes of a review of every page and theme.
  - Comma in a function shown by name (`focus_fn_key`, `focus_fn_del` in `src/focus.cc`). It turned the line back into the typed call (`subst(`). Now it goes to the next input: in "Value at x=" from the expression to the value, there it adds one (x=2,y=3); in "Solve for x" it makes a system, in a system it adds an equation and the next letter. DEL on an empty input takes both back. The functions without a second input show all they are given. A closing bracket does not leave the function either. Check: `fncomma.py` (125 cases over all the functions, 100 wrong in build 24).
  - "Clear the history?" selects Cancel: clear, clear, enter erased it.
  - Colors: Paper's strip is gray (it was 1.01 to 1 against the page); stronger accents and selections in Rose, Sand, Mint and Arctic, 2nd and alpha labels that can be read. `rgb565` sets green's lowest bit (bit 15 of a palette entry): without it white was slightly pink. All of it judged on the emulator only.
  - The same everywhere: line of keys 20 rows high with enter at its left, selection from 6 to 314 with radius 6, scroll bar of 2 px, margins of 14. Shortcuts, About and the graph's table have the strip and the line of keys. The steps start at the row the answer's strip has, and both strips draw the problem alike (`MI_F_TIDY | MI_F_IMPLDOT`).
  - The long page of steps counts as the steps one at a time do ("STEP 1 / 2"). The graph lights only the open menu's tab. Lists in an analysis have a gap after each comma and around "or".
  - Checks: the 1,448 PC answers, the 264 known ones and the emulator sets equal; 9% and 7% faster than build 19, as build 24. All screens differ from build 19 by the colors and the layout: the interface, history and graph ones looked at, the 120 steps pages equal to build 24 moved up by 2 pixels, the 120 analyses to build 19 but for the gaps.
- **Build 26:** menu functions a new user can work out.
  - "Value at x =" is drawn as f | x=2, as in a textbook (`K_AT` in `src/mathinput.cc`): the value was typed in the status bar, and in a longer line (`5+` before it) the call `subst(` came back, since only a function alone on the line was shown by name. Comma and the right arrow go to the value, a comma in the value adds one (x=2, y=3), DEL on an empty one takes it back (`src/mathedit.cc`). Factor, Solve and the others still show their call in a longer line: they have no such notation.
  - Each function says what it takes while a box is empty ("Type a matrix, like [[1,2],[3,4]]", `FNS` in `src/focus.cc`), then "Press comma for the next box". It replaces the description and the typed example under the two-box functions.
  - A comma in a function of one argument (`sin(x`) goes out of it first (`me_one`); it added an empty box there.
  - Enter with the value missing goes to its box; it was "syntax error". Solve in C and Partial fractions in C open with one box, `rand()` with none.
  - Cost: 3.3 KB of flash. Checks: full, answers equal to build 25, the emulator sets 1.5% slower (short problems) and 2% faster (long ones), cause not looked at; the screens equal but for the menu previews and the hints; `fncomma.py` 139 cases, now with longer lines; the value bar added to `caret_test.cc`.
- **Build 27:** no filled shapes, everything centered, a tenth theme.
  - What is selected has a line in the accent color instead of a filled, rounded block (`ui_mark` in `src/ui_gfx.c`, `focus_tab_ground` in `src/focus.cc`), in menus, history, command list, forms, tabs, statistics and the long pages. The code that recolored the block is out (`ui_rebase`, `ui_map`, `ui_map3`).
  - Answers are centered by their ink, with the decimal value under them (`ui_math_ink`): the room kept for letters below the line put them 6 to 19 pixels too high. Messages in the top bar are centered on the screen and move aside only to clear the texts beside them. The version number is in About only.
  - "Value at x" opens a form (f(x) and x) on an empty line; in a longer line its text goes there as before. All forms share the page's height among their fields and are centered (`af_place`).
  - The command list shows names, and a panel explains the selected one. The long pages of steps and analyses have the strip and the line of keys; an analysis is a table (names left, values right).
  - Coal: near-black grays and orange, after the first sketch of the steps. The Themes page has two columns, `0` picks the tenth.
  - Interval notation: an analysis writes its domain, slope and concavity in it (missing points stay x ≠ 2), and an inequality's answer has it underneath, on the answer screen and in its steps (`interval_text`, `interval_of` in `src/answer.cc`; pieces that touch are joined). `[`, `]` and ∪ are characters of their own in `src/mathinput.h`, because a bracket may face a parenthesis; ∪ came into the math fonts with `tools/fonts/add_union.py`. Not shown: regions (y < x+1), and an interval too wide for the screen. 5 KB.
  - "as x → −∞" beside a horizontal asymptote is drawn as math: the text font has no arrow or ∞, and "as x −" was shown.
  - Checks: full, against build 25, before the intervals and again on the packed build. The 1,448 PC answers, the 264 known ones, the emulator sets (+0.3% and −0.4% time), 1,339 step texts, 1,637 cursor texts and `fncomma.py` equal, no session stuck; every screen differs by design, a sample of each kind looked at. 179,846 B of flash free (build 26: 179,750). After them: analyses of 1,000 functions equal to the old inequalities rewritten as intervals (3,996 lines), 24 cases in `tools/hostgiac/intervals.txt` (`hostgiac -I`), and the answers, step texts and cursor texts again; 174,486 B of flash free. Times over the emulator sets: +2.2% and +0.3% against build 25 (short answers 10 to 20 ms longer).
- **Build 28:** the user's ten notes on build 27's look, and the difference quotient.
  - Grid menus have thin lines between their cells, and the selected one is marked by its color alone. The open menu's tab too. All tabs, 2nd's and alpha's as well, have one size (10 px) and one color.
  - The strip at the top has the page's own color with a line under it (`ui_strip` in `src/ui_gfx.c`): menus, forms, search, answers, steps. A darker line separates the search's list from its description.
  - A step or a part of an analysis taller than the screen says "more above" and "more below" over the rows where it goes on, with a scroll bar (`c_signs` in `src/focus_steps.cc`).
  - Algebra is a grid like Calculus, with Inequality (key 3) and Solve in C (9) added: Factor to Value at x moved from keys 3 to 7 to keys 4 to 8.
  - `diffquot(f)`, on the Applications bar (key 0): (f(x+h) − f(x))/h with its steps, by expanding, one fraction or the conjugate (`dq_` in `src/steps.cc`). Other functions (sin x, eˣ, ln x, |x|, sums with a root) stay as the quotient, in one step.
  - Checks: the 1,448 PC answers, 1,339 step texts, 24 intervals and 1,643 cursor texts are unchanged, 270 known answers (six new). Screens differ from the reference by design; compared with build 27, 120 step pages, 120 analyses and the history and graph scenes differ only in the strips, the tabs and missed keys, which build 27 has as often (F1: 4 of 30 on both). Looked at in all ten themes: the Algebra menu; in five, search and a long analysis.
  - Algebra takes 135 ms to open instead of 90, for its ten formulas. Flash: 4.4 KB more.
- **Build 29:** wrong answers, then slow steps.
  - Two inequalities together crashed the app in builds 17 to 28 (endless recursion): `solve(1<=2x+3<9,x)`, `solve(x>=2 and x<5,x)`, `solve(abs(x)<3 and x>0,x)`. The original answered them. Fixed in giac's `sym_add` (`kgen.cc`) and `answer_after` (`src/answer.cc`). `-2<x<5` typed alone is now solved too, with its interval.
  - `csolve(x^5-x=0,x)` and its kind give all their solutions (`ksolve.cc`), `cfactor((x^2-2x+5)^2*(x-1))` no factor twice (`kgausspol.cc`). `solve(z^2-1=0)` takes its only letter; with several letters a message asks for one.
  - Analyze lists a zero right beside a pole: `exp(7x)-1/(x-2)+50` at 2.0000008 (`steep` in `src/analyze.cc`).
  - Steps, all ready: 1/(√(x²+1)+1) 29.5 to 16.2 s, x²/(x²+x+1)² 30.4 to 28.5 s, (x³+x)/(x²−2x+5)² 28.0 to 25.1 s, ∫x²·e^(−x³) from 0 to ∞ 7.7 to 7.6 s. The search drops a substitution whose rest is not a function of u before trying it (`halfright` in `src/steps.cc`).
  - Checks: full, against build 28. Screens, cursor positions, graphs and analyses equal, 282 known answers (12 new), the 1,448 PC answers equal, the emulator sets −0.1% and +0.5% time. Three of 1,339 step texts have terms in another order. Two of 120 step pages differed: the test's F5 landed on the home screen, once in each build. Flash: 2.3 KB more, 10 KB with the notes below.
  - The user's eight notes on build 28 are in it too:
    - Menu titles are centered. Value at x and Difference quotient open empty, and the calculus forms keep their inputs. The search's descriptions wrap (4 lines at most, `wrap_desc` in `src/focus_catalog.cc`).
    - The caret stays inside a line shown by its function's name (`solve(...)` came back after 2nd right). No key leaves it (up to build 37 right did, at the end of one that gives a number).
    - The 2nd and alpha menus show pictures (`fm_lab` in `src/focus_menu.cc`), one of them with λ (`tools/fonts/add_lambda.py`).
    - floor, ceil, conj, det, tran, matpow, binomial and product are drawn with their symbols, in lines and answers (`spec` in `src/mathinput.cc`).
    - A typed matrix is a grid in every build. New matrix asks for the size, then shows empty cells (`focus_matrix_new`).
    - `csolve` has steps: those of `solve`, and the factors without real roots by the formula (`allz_` in `src/steps.cc`).
    - Checks: full again, and every screen that differs from build 28 is a menu's title, the Value at x card, a 2nd or alpha menu, or the search page. 1,676 cursor texts (16 new, matrices and symbols) and `fncomma.py` are right. The 2nd and alpha menus open in 200 to 220 ms (220 to 300 before).
- **Build 30:** all four math packs in the one app.
  - They were 142 KB too big. Now only the functions where the time goes (`tools/dev/hot.txt`) and the short ones they call are inlined fully, all others hardly (`tools/dev/cold_ir.py`, `LTOCOLD` in the makefile). 21 KB is free. Without the short helpers it is 22 KB smaller and steps are 5% slower.
  - `hot.txt` was made again with 18 pack problems (`flowce-bench/packs-hot.txt`), without the names the link step makes up.
  - The series pack looks at a limit in n or k by growth rates first. When those said nothing it asked giac for limits it then threw away: `limit((2n)^(1/n)-n^(1/n),n,inf)` took 9.7 s with the packs, now 2.5 s (2.2 s without). `quickL_` and `rootexp` in `src/steps.cc`. Such limits still take 0.2 to 0.5 s more than without the pack; (1+1/n)^n and (-1)^n/n take less than half as long.
  - Against build 29 on the emulator: the 42 answers 77.4 to 76.2 s (three of them much faster, a typical one 2 to 5% slower), the 14 steps 37.2 to 38.2 s, `broad.txt` +2.8%, 120 step pages +2.1%. The heap has 2.1 KB less (42 KB).
  - Checks: full. The 1,448 PC answers and 282 known ones are equal, no session stuck, graphs, analyses and cursor positions equal. Three answers differ: the two under Math packs in [remaining.md](remaining.md), and `integrate(exp(5*x+2),x,0,1)` as e^7/5 - e^2/5 instead of one fraction. Screens differ where the packs add menu entries and commands, and lists have angle brackets.
- **Build 31:** what is typed stays math when a function is chosen.
  - Any function with a name (`FNS`, `src/focus.cc`), and sum, product, desolve, plot and |x|, takes the typed line as its first argument, from the grids, the 2nd and alpha menus and the command search (`console_apply_action`, `src/console.cc`). `x^2-4=0` then Solve in C gave `x^2-4=0csolve()`.
  - A typed equation becomes the first line of a system; Inequality turns its = into >. A function that cannot take an equation or a system says so and leaves the line. factor, expand, simplify and cfactor take both sides.
  - 24 more functions are shown by name: laplace, ilaplace, desolve, fsolve, mean, quo, inv, charpoly and others. A letter a command works in is filled in (`laplace(,t,s)`, `focus_call_template`). The example under a call is drawn as math. In a longer line (`2+csolve()`) a function is still a call.
  - Lists of numbers (`mean([1,2,3])`) no longer offer steps they do not have.
  - Out: programs, the 34 px font and 42 rare commands ([pruning.md](pruning.md)). 67 KB is free.
  - Checks: full, against build 29. 282 known answers, 1,448 PC answers, graphs, analyses and cursor positions equal; `fncomma.py` 196 of 196. Answers differ only as in build 30. Differing screens come from the packs and the smaller font. Full was run again after the trims.
- **Build 32:** the math packs, right answers and look.
  - An infinite sum shows its value with the test under it: pi^2/6, "≈ 1.64493, converges (p-series)". Exact for c/(n+b)^p where a closed form is known (`zexact`, `src/steps.cc`), else a decimal by Levin's u transform of 11 to 14 terms in whole numbers (`zdecimal`), because the calculator's floats have 7 digits. Two estimates must agree to 6 digits, or only the test is shown (terms with ln, (9/10)^n, n^(1/3)).
  - What the value costs, on the emulator: 0.4 s when exact (1/n^2: 0.85 to 1.25 s), 2.5 to 4.5 s for a decimal (1/n^3: 0.9 to 3.4 s; 1/n^(3/2): 5.5 to 9 s; (-1)^n/sqrt(n): 2.2 to 6.7 s).
  - `sum(0.9^n*n^2,n,1,inf)` said "diverges": 1710. The decimals are made exact first.
  - `taylor(f,x,n,a)` (the TI-89's order) was written around n instead of a. sin(3)-(-cos(3))(x-3) is sin(3)+cos(3)(x-3).
  - `desolve` gives one solution without the list around it, two as y=..., y=....
  - Lists of data are [1,2,3], vectors stay <1,2,3> (`list_at`, `src/mathinput.cc`). covariance, correlation, linear_regression, quartiles and sum([...]) no longer offer steps they do not have.
  - The data table has thin lines and a tint of the accent color behind the selected cell (the only selection with a fill: a line was lost among the rows'), two columns of the same width with the values under the middle of their headings, the curves' list draws its formulas, and "Clear history" is in File only, so that More fits nine numbered lines.
  - 131 pack problems are in `tools/hostgiac/known.txt`; the emulator gives the same answers (`binomial(10,3,0.5)` rounds its last digit differently).
- **Build 33:** piecewise functions, functions combined.
  - Algebra's Applications bar opens a card: Piecewise function, Difference quotient. The line has `cases(f1,c1,f2,c2)`, drawn after one brace in the line, the strip, the history and the answer (`cases_place`, `src/mathinput.cc`); `cases_in` (`src/answer.cc`) turns it into giac's `piecewise(c1,f1,...)`. An own name because giac puts the condition first and the page the value.
  - A last piece without a condition is "otherwise". The comma goes to the next box and, after the last condition, adds a piece; DEL removes an empty one.
  - Right now: the value at x, "undefined" outside all pieces, `solve` when every piece has a condition (it said "no solution"), conditions as typed (`-3<x<-1`; giac's `-1>x`).
  - The graph of a piecewise function was wrong in builds with the wave tables, 32 included: a false condition (`O_IF`) ran on into `O_WAVE`, and could crash. A jump is a gap now.
  - Combine functions, on the same card: f, g, one of f+g, f-g, fg, f/g, f(g(x)), g(f(x)), at any x or a number. The call is `combfg(f(g(-1)), f=x^2, g=x+1)` (`fg_`, `src/steps.cc`; giac has its own `combine`), with steps and, for any x, the domain before simplifying under the answer ((x^2-1)/(x+1) is x-1, x not -1), by the vectors pack's `cdom`.
  - Checks: full, against build 31. 487 known answers, 1,448 PC answers, graphs, analyses and cursor positions right; screens differ in the Algebra bar and build 32's menus only. Three integrals of the long steps session differed by the emulator's clock and are identical by themselves. Times as build 32's (35 problems: 41.7 and 41.5 s). 45 KB free (60 before).
- **Build 34:** piecewise functions, second part; differential equations with steps; systems of inequalities.
  - Steps for a piecewise function's value, derivative, integral, limit and equation (`src/steps_pw.inc`): each piece with its condition, then what happens where they meet. 12 KB.
  - The derivative leaves out a border where the pieces or their slopes do not meet (`x>1`, not `x>=1`), and keeps one where they do. The antiderivative's pieces meet, by a constant added.
  - A constant piece equal to the other side is a solution as a whole: `x<0, x=3`.
  - A number stored in x no longer goes into the difference quotient and combined functions (`hold_vars`, `src/answer.cc`).
  - Steps for first-order differential equations, separable or linear, with or without y(a)=b (`src/steps_de.inc`, 11 KB): variables separated or the integrating factor, both integrals with their own steps, the constant, and giac's solution once it fits the line before it at three points (`de_fits`). Solutions lost by dividing (y=0 of y'=y^2) are named. First screen after 2 to 8 s.
  - `desolve` gave both roots where only one goes through the given point, and left y'=(2x+1)(4-y) as an integral, or as an empty list with a point (`de_sols`). An empty list says "could not be solved" now. The original does the same as before.
  - 466 first-order equations, each solution put back in numerically: every one with a closed solution is right and has steps; the roots of sqrt(y) hold where their sign fits.
  - Systems of inequalities in x and y, up to six (`src/steps_iq.inc`): solved for y, those not needed left out, the corners under the answer. The original said "no solution" to all. The plane is cut at every x where the borders' order can change, and one column between two cuts decides (`iq_solve`). Rational in x, at most degree 2 in y; others say "could not be solved". Steps: each border, solid or dashed, a test point, where the borders cross, the region. 15 KB.
  - Graph shades the region of up to four inequalities (`plot([y<4-x,y>x])`, or Graph on such an answer), dashed borders where they do not count (`strip_of`, `src/focus_graph.cc`). A pan takes 1.5 s instead of 1.05 for three lines, 1.7 instead of 1.2 for a circle and a line. A dashed curve looks solid where it is very steep.
  - 1,200 random systems against the inequalities at 7,300 points each: none wrong. `flowce-bench/regiontest.py`: the tinted pixels of ten graphs.
  - Checks so far: 521 known answers; 240 random piecewise functions, each derived, integrated twice and solved, against a numeric calculation: 960 right. Full check against build 33: passed, but for differences that are meant (three answers corrected, two factors in another order, the last step with its formula) and three screens where the emulator took F5 twice or not at all. Answers take the same time (−0.9% and +0.2% on two lists).
  - "+ C" was cut to dots beside an answer just too wide (36 pixels kept free, 47 needed; `src/focus.cc`).
  - **Checked by four agents, then fixed:**
    - Room: 2.4 to 16 KB free. Four cuts gave 23 KB (a font nothing linked uses, the lexer's column update in every rule, two checks in `kprog.cc` whose text is never shown), the fixes took 9.
    - Wrong answers of the original too: a hole stays out of an inequality's solution (`(x^2-1)/(x-1)<3`: x<1, 1<x<2; "no solution" before, from missing braces in `in_solve_inequation`; `without_holes`); a root where a logarithm or an even root is of a negative number is dropped (`outside`); `3.5*10^50` (`sci_exact`); two different angles in degrees (`trig_interval` solves in radians); two conics as a system (`steps_iq_points`); `abs(x-a)=b` with letters; det, inverse and powers of a matrix that is not square say so.
    - Piecewise: a limit where the pieces do not meet names both sides, also with letters; integrals from or to infinity; the derivative at a filled hole by its definition (`pw_end`).
    - `desolve`: the starting value for any letter (v(0)=0); decimals made exact; a solution that only fits the point is dropped.
    - Systems of inequalities: numbers from 10,000 up, borders 0.001 apart, `0<x<3` inside; a third letter says "could not be solved".
    - Messages instead of giac's error texts.
    - Screens: points keep their parentheses in steps; no last step without a formula; no steps offered for matrices and lists; STAT opens the data table; the VARS page in words; clearing the variables asks with Cancel selected; the time as 00.03; a + in front of a wrapped fraction; F1 to F5 switch between a graph's menus; `5>=3` is not graphed; Graph from an empty line takes the last answer; systems with several solutions wrap between them.
    - Speed: steps of √(x²+1)/x at +∞ 12.4 to 4.8 s, of √(x²+4x)−x 13.6 to 10.7, of (3x²+1)/(2x²−5) 5.5 to 3.6 (the check at 10^6 and 10^7 in decimals); a parametric graph opens in 3.5 s instead of 5.1, a polar one in 2.5 instead of 3.7 (`quick_`, the sort in `prange`).
- **Build 35:** the work behind every part of an analysis, two themes, room.
  - The parser without the programs: 50 KB free instead of 16. `tools/dev/parser_tables.py` reads the full tables in `input_parser.cc` back into the parser's states, drops what no token of the lexer can reach (219 of 443 states and 115 of 203 rules are used) and writes `input_parser_small.h`: 9 KB of tables instead of 34. The rest was the code of the rules without a use. The script compares both parsers on every token in every state they can be in (13,012 cases); besides, 56,680 random lines and the 1,448 answers are the same. Its first lines say when to run it again.
  - Analyze shows how it got each part: enter opens its work a step at a time, clear goes back to the same part. Domain: a condition a step (denominator, root, log, tan, asin), solved, then all together. Intercepts: f(0) with 0 put in, f(x)=0 factored. Symmetry: f(−x) beside f(x), or two values that show neither. Asymptotes: a table of the limits at each gap, then the highest powers or the limits at infinity. Slope, Extrema, Concavity: the derivative, where it is 0, a test point in each interval, the values at the turns. Enter used to close the report; now only clear does.
  - The report keeps what it found (`an_kept`, `analyze_work` in `src/analyze.cc`) and the work is written when it is opened, in 0.15 to 1.5 s: written with the report, it made analyses 0.3 to 4.6 s longer. The sign of an infinite limit is read from f's values on the way there: giac gives oo for ln(x²−5x+3) at (5−√13)/2.
  - Fixed: analyze gave x/√(x²−4) the intercept (0, 0), in a gap of its domain (`in_gap`).
  - Checked by `workcheck.py` and `worksigns.py` (bench): 200 functions against their own values.
  - ON or clear while a part's work is worked out goes back to the report ("Stopped"); running out of memory there is cleaned up (`lay_work`).
  - Checks: full before that last fix (the Themes page differs as meant, four PC answers as since build 34, four step sessions by the emulator's F5 bounces, their texts the same), quick after it: all passed.
  - Themes: Clean (white, black text, one blue) and Clean dark (neutral gray), twelve in all; the tiles are 30 rows high instead of 36.
- **Build 36:** right answers for lines typed as in a book, keys that lead on. 8 KB of flash.
  - `y'=2y`, `dy/dx=x`, with `y(0)=1` after it: solved as differential equations (`typed_de`, `src/answer.cc`). `x+y=3,x-y=1`, the same with "and", `solve([...])` without its letters, and inequalities in two letters: systems (`typed_system`). All with their steps. More letters than equations: as typed.
  - `lim(`, `derivative(`, `integral(`, `arcsin(`, `10 nCr 3` are read (`book_names`). `expand((2x-3y)^2)` has 9y², not (-3y)². Matrices and vectors whose sizes do not fit say so: `[1,2]*[1,2,3]` was 5, a 2x2 plus a 1x3 a broken matrix (`mat_size`).
  - `(-)` types a subscript only after a, b, c, s, u, S and T; after x it is a minus. `|x-2|<5` has an absolute value's steps, not a radius of convergence.
  - enter goes to the next step and leaves after the last (in an analysis' work: back to the report). After an error it brings the line back; on "Graph" it opens the graph again. Right on an older answer: its steps, offered only when it has some.
  - clear on a line of 3 characters or more: up right after it brings it back. 2nd quit goes home from every screen (`GetKey`, `src/k_csdk.c`: clear is given to the screens under it until the console waits); at home it quits.
  - The status bar says "stored in x" after `x=5`, and "with x = 5" with answers that used it (`answer_note`).
  - 23 more known answers; `flowce-bench/keyways.py`: nine pairs of key presses that must end on the same screen.
  - Checks: full. Screens differ from build 33 only in the new hints and messages (and the Themes page, since build 35), the same four PC answers and four step sessions as in build 35, all 1,448 PC answers as in build 34. Math problems +1.3 to +1.9% emulated time against build 33.
- **Build 37:** the steps that jumped. 6 KB of flash.
  - Quadratics are factored when whole numbers do it, the formula with F4 (`q_factor`, `src/steps.cc`). In sin(x) and 2^x too.
  - Partial fractions in an integral: A and B worked out under them (`ratfrac`, only for a way that ends).
  - Odd powers of sin and cos: the identity, then the substitution (`oddpow`); sin(x)^5 went by multiple angles.
  - Limits 0/0 at 0 with known series: L'Hopital first, the Taylor series with F4; over x^4 or more the series first (four rounds of the rule fill pages). x e^(-x) becomes x/e^x, not x/(1/e^(-x)).
  - Improper integrals: the limit at the bound worked out (`bound_lim`). A trig substitution: the double angle, the triangle and t = asin(...) before x is back.
  - Power series: both ends of the interval tested, then the closed interval (`ser_end`). `flowce-bench/endtest.py`: 140 series, the steps' interval against the answer's.
  - `|x-1|^2/9<1`: an absolute value's words. "Back to step 1: Sum rule" and "Answer" are titles on their pages, and the answer is counted.
  - The combiner's chosen operation: colored whole, as in a menu, without the line.
  - Times, emulated, build 33 to 37, Enter to all steps ready: x^2-5x+6=0 1.4 to 1.9 s, the fraction (3x+5)/(x^2-x-6) 4.1 to 5.8 s, sin(x)^5 3.9 to 3.2 s, a power series with its ends 4 to 6 s. 120 problems in a row: +9%, none stuck.
  - Checks: full. Every steps page differs from build 33 (the count, the titles, the new steps); menus, history and graphs only as in build 36. All 1,448 PC answers as in build 36, no problem lost its steps.
- **Build 38:** the user's notes on build 37. 2 KB of flash.
  - A function chosen in a menu that is for a whole line (solve, factor, analyze...: `whole` in `FNS`, `src/focus.cc`) takes it wherever the caret is; it was typed into the middle as `solve(`. It still goes in at the caret where something is missing (`2*`, an empty box). Functions with a value (gcd, integral, derivative) go in at the caret as before (`console_apply_action`, `src/console.cc`).
  - Right at the end of a function that gives a number does not bring the call back (`gcd(12,18)`). To go on with its value: enter, then `+1`.
  - `f(2)=` before the pieces of a piecewise function is its value there, with steps (`typed_piece`, `src/answer.cc`); it was solved as an equation, "no solution".
  - Applications, Piecewise function is a form: the pieces after their brace and "at x ="; without a value of x it is kept as f(x). In a longer line (`f(x)=`) the template is inserted as before.
  - Menus: no line at the left edge of the item selected; its words and formula in the accent color are enough.
  - 7 more known answers; `keyways.py` has four more pairs (a menu function inside the line, the piecewise form).
  - `check.py full` takes 6.5 minutes instead of 13: the reference is build 37, its parts run side by side, a difference seen twice the same is not tried again, and the long sessions are tried again when a key press was lost.
  - Checks: full, against build 37. 29 screens differ, all only by the mark removed from the menus. The 1,448 PC answers are the same. Math problems -0.5 and +1.5% emulated.
- **Build 39:** groups C and E of the proposals: finding things, the small line under an answer. 8 KB of flash.
  - The search knows the words of a textbook (`WORDS` in `src/focus_catalog.cc`: vertex, inequality, converge, foil...) and takes the space key and 23 letters. Of 109 words tried 104 find a command. New in the list: cases, combfg, expand, rref, tangent, canonical_form, dot, cross, perm.
  - Tangent line: `tangent(f,a)`, a form in Calculus, Applications (7), with steps (`tg_` in `src/steps.cc`). A corner, a jump and a vertical tangent are said to have none.
  - Matrices is 9 in More; Quit is 0. Inverse is new on that card.
  - Names: Complex solutions (Solve in C), Sum or series, Analyze: max, min, and the tabs matrices (lin. alg.), numbers (reals), integers (arithm.).
  - Under an answer: the decimals of solutions that are not whole numbers or fractions, "no real solution" with complex ones, "for 0 <= x < 2 pi" (360 in degrees) with a trig equation's, "no formula found" with an integral that comes back, which offers no steps any more (`solutions_approx`, `one_turn` in `src/answer.cc`).
  - 8 more known answers.
  - Checks: full, against build 38. 65 screens differ, all by the new names, Matrices and the tangent line. The 1,448 PC answers are the same but for the new notes. Math problems -0.1 and -0.2% emulated. `fncomma.py` 200 of 200, `keyways.py` 13 of 13.
- **Build 40:** room, from giac: 25 KB of flash is free, 1 KB before.
  - What typed programs left behind, under `NO_PROGRAMS` ([pruning.md](pruning.md)): 20 KB.
  - Multiplying numbers of over 360 digits by the plain method only (`bn_mp_mul.c`, `bn_mp_sqr.c`): the same digits, 4 KB.
  - Eight integer routines of the boot code run from RAM (`src/ramcode.c`: and, multiply, shifts, 16-bit division), 190 bytes of the heap. Answers 1.8% faster together, most of them 3 to 5%. `ramtest.py` compares each with the boot code's on 1,000 inputs.
  - `extend` in the command list opens with two boxes and shows `extend([1,2],[3])`: its example was the form `l1.extend(l2)`, which is gone.
  - 18 more known answers: storing, `f(x):=`, lists, matrices, big numbers.
  - Checks: full, against build 39: no screen, step or analysis differs; of the 1,448 PC answers only `l.append(x)` and `l1.extend(l2)`. Math problems -1.8 and -3.6% emulated. `fncomma.py` 200 of 200, `keyways.py` 13 of 13.
- **Build 41 (packed with 42):** each sum, difference and product looks through its operands for undef once instead of twice (`sym_add_`, `sym_sub_`, `sym_mult_` in giac's `kgen.cc`), and the two scans (`has_undef`, `may_hold_program`) read numbers and names without a call each. The 42 answers 77.6 to 75.5 s (-2.7%), 14 steps pages 85.7 to 84.9 s (-1%), 1.8 KB of flash back.
- **Build 42 (packed): a line reader of our own.** `src/giac/kreader.cc` (700 lines) cuts the typed line into signs, words and numbers in place of the generated lexer (`input_lexer.cc`, now empty for us). 37.6 KB of flash back: 65 KB is free.
  - First made equal in everything, oddities included, then compared token by token with the old one (`flowce-bench/reader/cmp`): 333,000 strings of up to three pieces, 800,000 random ones, the 4,233 texts our tests read and 517 traps: no difference. That gave 27 KB.
  - Then the signs that no key, menu, example or printed answer gives were left out ([pruning.md](pruning.md)), with the parser's rules for them and its modes for other calculators: 10.7 KB. What stays was compared again the same way.
  - Right now: `x--y` and `x++y` (they were "lower x by one": a syntax error), `a%b` and `5%x` (`%b` was read as a name), `7%%(3)`. A syntax error next to a quoted text says so instead of showing the text.
  - Checks: full, against build 39: no screen, step or analysis differs; of the 1,448 PC answers only `l.append(x)` and `l1.extend(l2)`, syntax errors now. Math problems -3.9% (build 41: -4.5%): only `integrate(-6*csc(5*x)^2*exp(cot(5*x)),x)` is slower, 5.05 to 5.55 s; it took 6.0 s in builds 33 and 38, its search depends on where functions lie in memory. Reading a line is 0.15% of an answer. Stored values and functions come back after leaving the app.
- **Build 43 (packed): what the line reader still read wrong.**
  - `[5,6][1]` is the entry 6 and `a[1][2]` an entry of an entry; a comma is put between `][` only for the rows of a matrix, `[[1,2][3,4]]`, now with a space too. `[1,2][3,4]` alone was two lists and is an index out of range.
  - `and(a,b)`, `or(a,b)`, `xor(a,b)` and `mod(7,3)` work as functions where a value begins; `mod(a,b)` is `irem(a,b)`, while `7 mod 3` stays giac's `1 % 3`.
  - `x>y?1:2`: `?` is no longer part of a name or a number (`5?` was the interval [4,6]; no key help or example had it).
  - `5°` is pi/36, or 5 in degrees. Minutes and seconds, `1°30′`, are no longer read: no key types them.
  - `irem`: a zero divisor is undefined (it crashed the PC build), `irem(x^2,x-1)` is 1 (was x^2), `irem(k,3)` is `k-3*floor(k/3)` (was k, so `sum(irem(k,3),k,1,10)` gave 55 for 10). giac's own rule for (-1)^(3n) keeps the old one, `irem_coeffs`.
- **Build 44 (checked, not committed): the font's own signs, sharper small text, (f∘g)(x).**
  - The integral, sum and product signs and the ring are STIX Two Math's own (`tools/fonts/add_operators.py`). Bounds stand at the sign's ends, the lower one in under its slant, a thin space before the integrand and before dx (`cons` in `src/mathinput.cc`). A taller sign or parenthesis keeps its ends and stretches only its middle third (`ui_draw_glyph_v`). The root stays drawn with lines: it fits any height.
  - The interface's text (9, 10, 12 px) and the small math (10, 12, 14 px) are drawn again with their strokes on whole pixels (`tools/fonts/hint.py`, FreeType's hinter; run it after `mkfonts.py` and `add_operators.py`). Each letter has 1 px after it: 9 and 10 px text is 6 to 12% longer, 12 px text and the math are not. `flowce-bench/labels.py` lists the menu labels too wide for a cell. The empty boxes of small math are square: round ones read as a 0.
  - (f∘g)(x) in the form, the problem line and the steps, which begin with what it means; ∘ is in the Symbols menu, and `(f∘g)(2)` or `f∘g(x)` can be typed (`im_compose` in `src/tiinput.cc` makes it f(g(x)); without an argument, `(f∘g)`, it is a syntax error). In steps π/6 is one fraction, no longer 1/6 π (`pi_top` in `src/focus_steps.cc`).
  - The probability page opens in 0.59 s (0.99): every 2nd or 4th height of the curve is worked out, a cubic through them gives the rest within about 1/16 px (`pcurve`). The search page: the description's lines are found once for each entry (`desc_lines`), a key takes 10 to 30% less.
  - Fixed: enter on "Set time" with nothing typed set the clock to 00:00, and took 0.9 s. The blank in "d x" under a derivative in the steps is gone (`unwrap`).
  - Checks: known answers 607 of 607; of the 1,448 PC answers only the two list methods of build 42 differ; the 1,344 step texts on the PC are the same as build 39's. Math problems on the emulator -6.0% and -5.6% against build 39 (build 43: -3.5%). 120 problems with steps and 120 analyses in long sessions: none stuck, 556 s (589) and 537 s (564). Five long graph sessions, 13 key pairs, 200 comma cases and 2,007 cursor texts pass. Screens cannot be compared with build 39, nearly all changed: the menus, forms, typing and some steps were looked at, history and graph scenes were not compared. Room 61.0 KB (64.7): fonts, signs and the ring.
- **Sessions:** long runs of graphs, steps and analyses in one session, without a crash.

## Known limits

- A time can move by up to 20% from build to build without a cause in the change: `integrate(-6csc(5x)^2 e^(cot(5x)),x)` takes 5.0 to 6.0 s, and its neighbor with 4x the other way round.
- A spike narrower than 4 columns between smooth samples is not drawn until zoomed in.
- Zooming a parametric or polar graph shows a rough picture first, and the sharp one 0.2–0.3 s later than build 7 did.
- A few y-values in analyze went from exact to decimal.
- 60 KB of flash is free with the four packs (build 29 without them: 159 KB). The float comparisons as shared functions (`src/fcmp.c`, `tools/dev/fcmp_ir.py`) freed 98 KB, shared machine code (`tools/dev/share.py`) 440 KB, part of it spent on speed.
- Tearing (a frame caught half drawn) cannot be judged in the emulator.

## Still slow

The slow problems and what is known about each: [remaining.md](remaining.md), Slow. Besides those: opening a polar graph takes 3.9 s, the start 2.3 s with 8 entries (mostly the animation, kept by choice), a letter in the catalog search about 0.3 s, the graphs of tan(xy)=1 and sin(xy)=1/2 8.0 s and 7.9 s.

## Working on it

Build and test commands, emulator quirks and code pitfalls are in [CLAUDE.md](../CLAUDE.md).
