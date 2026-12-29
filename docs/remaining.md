# Left to do

The one list of open work, for the TI-84 Plus CE and the TI-84 Evo. It is edited on the `speed` branch only and reaches `ti-84-evo` with a merge. When an item is done, delete it here and note it: for the CE in [speed.md](speed.md), for the Evo under Builds in [its README](https://github.com/azurite-btw/FlowCE/blob/ti-84-evo/README.md#builds). If it had a wrong answer, add its input to [known.txt](../tools/hostgiac/known.txt).

- [TI-84 Plus CE](#ti-84-plus-ce) (after build 90): [high](#ce-high-priority), [low](#ce-low-priority)
- [TI-84 Evo](#ti-84-evo) (after build 3): [high](#evo-high-priority), [low](#evo-low-priority)
- [Background](#background): nothing to do there; dropped ideas, decisions, room, known limits

# TI-84 Plus CE

## CE: high priority

- **Fractions shown as n/d** (asked for by the user): a fraction used as a power, or inside other functions such as integrals, should be stacked with a bar, not written n/d. Where it is decided: `K_FRAC` in `src/mathinput.cc`, which writes a fraction in small text (`sm`) on one line on purpose.
- **Analyze misses zeros when different roots of x are mixed** (`fzeros`, `src/analyze.cc`): with √x and x^(2/5), for example, giac's `solve` needs a polynomial of degree 30 to 140 and leaves zeros out, or gives them wrong in the 5th digit. PC build: `2*x^4-x^(2/5)+9*x^(1/4)-3/x^3` shows no x-intercept (0.722238) and no inflection point (1.06698); `2*x^6-4*x^4+6*sqrt(x)+x^(2/5)` shows 0.753493 and 1.04385 for 0.753487 and 1.04386, and no inflection point (0.91621). Fixed on the Evo branch (`bcdb010`: `sharpen`, `manyroots`), where doubles have 64 bits; on the CE to be tried with its 32-bit floats, and for size and time.
- **"+ C" cut off** (calculator only, since a build between 84 and 88, so in releases with those): a long antiderivative, `integrate(x^2*sin(x),x)`, runs off the right edge with its "+ C". The compiler drops the call that measures "+ C" (`int cw = anti ? c_width() : 0;`, `hero_paint`, `src/focus.cc`): it sets hl to 0 between the test and `call nz`. Way out: call it always, then `if (!anti) cw = 0;`. `tools/dev/v15_flagcheck.py` is there to refuse such a build and misses it, because the replaced flags go through a `push af`/`pop af`: it must keep them on a stack. Checked on build 90's code, this is the only such place.

## CE: low priority

- **Critical points with a sine or cosine of both letters** (`la_crit`, `src/steps_la.inc`): `crit(sin(x)*sin(y))` says "could not be solved".
- **Critical points are slow** (`la_crit`): `crit(x^3-3x*y+y^3)` takes 7.6 s, its steps 16 s (emulator).
- **Eigenvalues without a short formula** (`la_eigen`): decimals or `rootof`, as for [[1,2,3],[4,5,6],[7,8,10]], have no steps.
- **Statistics distributions:** t, chi-square, Poisson are not in the app; the calculator's own DISTR menu has them.
- **`draw_polygon` with a polygon that is not closed** (`draw_polygon`, `src/console.cc`): `v1.push_back(v1.front())` reads the first point after the list may have moved. It ended the Evo app; no crash seen on the CE. Fixed on the Evo branch (`c28920f`).

# TI-84 Evo

## Evo: high priority

- **Two problems run out of memory:** `integrate(x^2/(x^8+1),x,0,inf)` needs 137 KB (no exact answer on the PC either), the steps of `integrate(sqrt(x)/sqrt(1+x^3),x)` 288 KB. About 80 KB is free for a calculation, besides a 40 KB reserve.
- **Fractions shown as n/d:** the same code as the CE's, see there.

## Evo: low priority

- **Saving while idle, at the main screen only** (`getkey`, `src/k_csdk.c`): with a graph, a menu or steps open nothing is saved until FlowCE quits.
- **The lists of saved sessions and scripts show the first 31** (`os_file_browser`, `src/k_csdk.c`), without a word about the rest. More do no harm: tried with 200.
- **"…" for "+ C"** in a very wide answer, `integrate(5/((x-5)^2*(x+2)),x)` (`hero_paint`, `src/focus.cc`).
- **The same code as the CE's, see there:** critical points with a sine or cosine of both letters, eigenvalues without a short formula, statistics distributions.
- **Waits for rEVOluTIon,** whose SDK has no call for these:
  - The battery's level (`src/focus.cc`: none is drawn).
  - Turning off after a while (`getkey`, `src/k_csdk.c`).
  - The calculator's own Y= and matrices (`src/file.cc`, `src/console.cc`): out of the File menu; `x^2=>Y1` is stored in FlowCE only, and says so.
  - ON alone to stop a calculation (`evo/app/sys.c`): `clear` does it.

# Background

Not open work. About the CE where nothing else is said; the math and the interface are the same code on both.

## Courses compared

A comparison with what algebra, calculus 1 to 3, linear algebra and differential equations courses ask for (2026-12-28, about 55 problems) found these, all done in build 90: steps for rref, determinants, inverses, eigenvalues and eigenvectors; curl, divergence, critical points of f(x,y) and limits in two letters; steps for equations with two absolute values; `taylor(f,x,0,n)`, which expanded around n.

## Dropped, not worth it

Rare, not taught, or tried without gain. Taken up again only if the user asks.

- **Matrices** (`src/steps_la.inc`): no steps for eigenvectors that are not real or too few, eigenvalues above 3×3, inverses above 4×4.
- **Two letters:** critical points where the derivatives are zero along a line; a limit that none of the paths and none of the bounds decide says "could not be worked out".
- **Integrals:** products of several angles with a zero below the bar of order 4 and more when the product changes sign after half a turn, of order 6 and more, or with more than 12 zeros (`many_angles`); ∫√(3−2x−x²)/(x²+4), decimals between bounds only.
- **Inequalities:** two letters (a·√x+b>1), √x>a², more than 9 pieces, 0<sin(x)<x.
- **Differential equations:** y''+by'+cy=0 with the sign of b²−4c open is solved for b²−4c > 0 only (it says so); steps for an order above 2 with given values; y''=y³ stays an integral (elliptic functions).
- **Systems of differential equations** (`src/steps_ds.inc`): not when not linear (x'=xy) or with given values for only one of the functions; three functions: the answer without steps, 32 s.
- **Systems of inequalities:** |y|, a root of y, a letter besides x and y.
- **Systems of equations:** no steps when the values are roots within roots, or above 16 solutions or 120 lines (`src/steps_nl.inc`).
- **Inverses (`invf`):** x³+x, e^(3x)+e^x, 8^x−3·2^(−x), piecewise functions, x·|x|, √(x+1)−√x.
- **Five test problems offer steps and show none** ([nosteps.txt](../tools/hostgiac/nosteps.txt)): the offer is decided before the search, and they have no method in common.
- **Speed, looked at:** remembering `ratnormal`'s results (no gain), programs run from RAM (no gain), the boot ROM's float routines (3%), one gcd method instead of three (slow integrals use them), a shaded region's strips shifted on a pan, 16-bit divisions in `src/mathinput.cc` (1 to 2%).
- **Room, looked at:** packing the fonts' pixels (3 to 13% before the code that reads them), a rewrite of the interface (4 to 5% of the app; giac is 64%).

## Room on the CE

**54 KB free in build 90** (54,198 bytes): its new steps took 34 KB. `hot.txt` has 367 functions since build 89, which had 88 KB free. Free then, and how much slower than build 88 (54 KB free, 416 functions) at the median for answers, steps, analyses:

| Off the list | Free | Slower | |
|---|---|---|---|
| 46 | 87 KB | 2.8%, 2.2%, 2.2% | |
| **49** | **88 KB** | **2.6%, 2.8%, 2.7%**, graphs 0.3% | build 89; the slowest single answer of 0.1 s and more 5% |
| 50 | 91 KB | 2.8%, 2.5%, 2.4% | with `steps_able`: answers under 0.5 s 4 to 7% slower |
| 51 | 98 KB | 3.4%, 3.1%, 2.7% | with giac's parser `giac_yyparse` too: single answers up to 10% |

So the next ones cost short answers most. Measured on build 86, the list all but empty gave 40 KB more than the 113 KB setting there and cost ten times as much: 31%, 29%, 29%, graphs 9%. Splitting the app's largest functions would give a few KB each at best.

Drop nothing from `hot.txt` without timing it. The user takes up to 10% of speed for room. If that is not enough: list and row tools (13 KB), special functions like the incomplete gamma (10 KB), eigenvalues with decimals (7.5 KB), 80 commands named nowhere in the app (15 KB); the user wants to keep what a class might use. What was cut, and how to bring it back: [pruning.md](pruning.md).

## Room on the Evo

The app is 2,383,380 bytes. 2,398,804 is the largest file tried on a real Evo, and it ran ([evo/sizetest](https://github.com/azurite-btw/FlowCE/blob/ti-84-evo/evo/sizetest/README.md)), so 15 KB are left before a larger size has to be tried.

## Looked at on the Evo

- **A higher resolution:** the screen is 320 x 240 pixels, as the CE's, and FlowCE uses all of them.
- **Smoother letters** (8 or 16 shades for 4): hardly to be seen in a comparison, a little softer, and 16 shades take 30 KB more for the fonts. The palette has no room for 8 shades of all color pairs; a 16-bit screen would take 77 KB from the calculations.
- **Code paced by the frame rate:** only `hold` (`src/focus_graph.cc`), capped since build 1. The other animations, the busy dots and the repeated keys go by the clock.

## Decided by the user

- One app with all four packs (`p1111`; how: [speed.md](speed.md), build 30). Other pack sets build, nothing more is checked.
- An infinite sum shows its value with the reason below it.
- Disks / washers and Shells stay two entries, since classes ask for one method.
- Not the same, so kept: `evalc` (typing 1/(1+i√3) does not split it), `propfrac` (F4's steps use it), `taylor` (`taylor(f,x,3)` is of order 3, `series(f,x,3)` around 3), `ratnormal` (keeps the denominator factored; the steps read it).

## Interface

The look (builds 24, 27 and 28): one thing on a screen, no filled or rounded blocks, the subject in a strip at the top in the page's own color with a line under it (`ui_strip`), the keys in one line at the bottom, thin lines between the cells of a grid. The accent color marks only what is selected or comes next: the words and formula themselves in every menu and in the tab of an open one, a line at the screen's left edge in the history, the search and the steps, a line under the text in a form, a tint behind the selected cell of the data table (the one fill, chosen by the user). Black is for names and values, gray for labels, hints and general rules, red for errors and a low battery. The main key (enter) is at the left of the bottom line in the accent color, the others gray after it, the way out at the right; the command search has it at the right, its example takes the left. Text, grids and lines start at 14 and end at 306. A heading strip is 24 rows high (`PT`, `HH`), a list's right-hand words are in the 10 px font.

Chosen by the user and done in build 86: the home page's key hints in the bottom line whenever the line is empty (`focus_hint_warm`, drawn when idle), and the expression instead of "Ans" in the strip over an answer, where it fits (`ans_out` in `src/focus.cc`).

## Slow, left as it is

The time is spread over all of the work in each; nothing single is left to speed up.

Times on the emulator, build 74 or the one named. "First screen": the first steps can be read, the rest is still being laid out (a key pressed meanwhile is kept and acts when all is ready).

| What | First screen | All ready | What is known |
|---|---|---|---|
| Steps of 1/(x⁴+1) | 19.6 s | 27.3 s | (build 81.) 18 steps |
| Steps of x²/(x²+x+1)² | not timed again | 25.9 s | (build 86.) 33.8 s before the reduction formula. Checking the substitutions' results again and again is only 5 to 10%: not worth the risk of leaving it out |
| Steps of (x³+x)/(x²−2x+5)² | not timed again | 27.3 s | the same |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 13.1 s | 17.4 s | no part over 3 s |
| Steps of ∫√(tan x) from 0 to 1 | 11.3 s | 16.1 s | |
| Steps of 1/(√(x²+1)+1) and its kind | 18.0 s | 18.5 s | half of it substitutions, a third Euler's |
| Analyze ln(x)²−√x+1, then x·arcsin x | | 17.5 s, 15.3 s | the first: 7 s zeros, 5 s factoring over roots |
| Analyze ∫(2x−3)/((2x²+3)(x−2)) | | 32.7 s | (build 86.) 7 s zeros, the rest spread |
| `sum(atan(1/n)/n,n,1,inf)` | | 5.4 s | (build 86.) Sums by a test take 2 to 5 s, part of it the first 200 terms (`sum200`) |
| Graph of sin(xy)=1/2 and its kind | | 8 s | half of it drawing the lines, a quarter finding them, a quarter the values |
| Answer of ∫tan x/√(9−cos²x) | | 13 s | giac's integral, 9 s, spread |

Trace a steps search with `STEPDBG=1 host/bin/hostgiac-worktree -S -e '<problem>'` on the PC, next to `steptime.py` on the emulator. `chainprof.py` shows which function called the slow one.

## Known limits, left on purpose

- Vectors, Matrices and Other plots take 0.20 to 0.28 s to open: their formulas are laid out first, 0.11 to 0.13 s (the main menus keep theirs). The Algebra menu's 145 ms is all drawing.
- Tommath's Montgomery reduction is wrong on the calculator for numbers of 29 to 56 bits; the cause was not found, and it is not used any more (`src/tommath/bn_mp_exptmod.c`). `flowce-bench/modpow.py` checks the powers.
- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- `fsolve` has 7 digits on the calculator: a root where the curve is very flat is right to about 4, (sin(x)−1)²=0 gives 1.57075.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
