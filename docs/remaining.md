# Left to fix after build 81

The only list of open work. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Order (set 2026-12-27)

1. **First, build 84 (asked by the user, 2026-12-27): optimize.** Take out dead, unnecessary and redundant code, and anything else that helps, not only in the app: the compiler and its settings, the build, the tools and the checks too. Where it is worth it, replace something by its simplest alternative. The changes are gone over with an agent.
2. **Needs the user: the start screen of build 83 on a real calculator** (Clawd's peek, the fade). Build 81 was tried on one: the user's only note was the old greeting.
3. **A key lost after the start screen:** a key pressed during it, then `1+2` typed 3.5 s later, sometimes loses the "1" (2 of 9 runs, builds 81 and 82 alike). Not known yet: the app or only the emulator.
4. **Still slow:** the steps of x²/(x²+x+1)² and (x³+x)/(x²−2x+5)² (about 33 s each), and analyze of one antiderivative with a square root (48 s). "Slow" below.
5. **Rare math gaps:** for example y''=y³ with starting values, fourth-order angle products like tan(x)³·tan(3x), steps for a·√x>1, and equations with two piecewise functions.
6. **Two interface ideas, not decided by the user:** key hints on the home page whenever the line is empty, and the expression instead of "Ans" in the top strip ("Interface" below).
7. **More speed or room** (looked at after build 59, 138 KB free): 92 busy functions more in `hot.txt` (`hotlist.py` on v59) take 24 KB for about 1% of time: not done, too little to notice. Splitting the app's largest functions (`analyze_of`, `ssteps`, `answer_after`, `Console_GetKey`) would give a few KB each at best, by hand: only when room is short again.
8. The other items, none of them urgent. The list was gone through on 2026-12-26 before release 1.2: what is left is rare, needs a method of its own, or was not chosen.

**The settings of `share.py`, measured on build 59** (room, answers slower than build 58): `SHARE=5` with the list of 556 functions (`git show c5dabaf:tools/dev/hot.txt`) 85 KB, 0.6%; `SHARE=3` with it 126 KB, 1.5%; as it is now 146 KB, 2.3%; without a list 289 KB, 37%. The user takes up to 10%.

The app is the one with all four packs (`p1111`). After large changes add to `tools/dev/hot.txt` what `flowce-bench/hotlist.py` finds, and drop nothing without timing it.

## Left from the scan of build 66 (2026-12-26)

Its five worst finds are fixed in build 67, the others in builds 68 and 69, except:

1. **Integrals of several angles** are done for zeros below the bar of order 1 and 2, and of order 3 when the product has period π (`many_angles` in `src/answer.cc`, build 81; steps: `angles` in `src/steps.cc`); not beyond (sec(x)³·sin(2x+1), tan(x)³·tan(3x)) or with more than 12 zeros. Some of those do not end. Longer answers show "Done" on the PC build's one line.
2. **Still slow** (calculator): `sum(atan(1/n)/n,n,1,inf)` 10.6 s (40 up to build 72, 20 in 73, 13 in 77), in giac's series of the term for the tests.
3. **No formula found** for `integrate(sqrt(3-2*x-x^2)/(x^2+4),x)`: giac splits it and leaves a part (`intcheck` in the bench; between bounds it gives decimals).

## Requests of 2026-12-26

1. **Functions that relate to each other as one:** Bezout is one command and seven repeated names are out since build 57, "Divide" is one since build 61, the six trig commands are F4's forms since build 63, `abcuv` and `iabcuv` are Bezout's third entry since build 64. `makelist` is out since build 74, `seq` does the same.

Kept by the user (2026-12-26): Disks / washers and Shells as two entries, since classes ask for one method.

Looked at and not the same, so kept: `evalc` (typing 1/(1+i√3) does not split it), `propfrac` (divides with letters, sums of fractions and over 11 degrees apart; F4's steps use it), `taylor` (`taylor(f,x,3)` is of order 3, `series(f,x,3)` around 3), `ratnormal` (keeps the denominator factored; the steps read it).

## Giac, measured (2026-12-25)

`neverrun.py`, `bootprof.py`, `hotfn.py` and `keeps.py` in `flowce-bench`; what they found is done in build 40 ([speed.md](speed.md)). Left:

1. **Only if the room is needed** (not now): list and row tools (13 KB), special functions like the incomplete gamma (10 KB), eigenvalues of matrices with decimals (7.5 KB). The user wants to keep what a class might use.
2. **Looked at, not worth it:** remembering the results of `ratnormal` while steps are made (the last 16; no step text changed, but 14 steps pages took 84.85 s with it and 84.87 s without: the repeated calls are small ones); the scans for undef and programs run from RAM (no gain, 404 bytes of the heap); no giac function takes over 2.5% of an answer; the boot ROM's float routines (3%); one gcd method instead of three (the slow integrals use them); the fonts (50 KB, read while drawing).

## Seen while building the proposals (builds 36 to 39)

The proposals of the scan of build 35 are all built (A and B: build 36, D: 37, C and E: 39).

1. **Analyze of an antiderivative with a square root in it** takes 48 s since build 74 (over two minutes before): `analyze(integrate((2x-3)/((2x^2+3)*(x-2)),x))`. Left: 14 s of limits, 10 s of looking for zeros in decimals.

## Left from the check of build 34 (2026-12-25)

Four agents went over it. All else they found is fixed ([speed.md](speed.md), build 34).

1. **Systems with several solutions, what is left:** no steps when their values are roots within roots (x²−3y²=−5, xy=2) or there are more than 16 solutions or 120 lines (`src/steps_nl.inc`).
2. **Not tried for speed:** a shaded region's strips shifted on a pan instead of worked out again (`region` in `src/focus_graph.cc`; a trace step keeps them since build 45); 16-bit divisions in `src/mathinput.cc`, 1 to 2% of every answer, an estimate.

## Requests on build 30

1. **Piecewise functions, what is left:** an equation with two piecewise functions in it has no steps (`cases_solve` in `src/answer.cc` takes one).
2. **Combining functions, what is left** (`fg_` in `src/steps.cc`): no domain is given when it needs tan, or a sine or cosine in a condition (x/sin(x)), or for a piecewise function; the answer stands without one.
3. **Systems of inequalities, what is left** (`src/steps_iq.inc`): borders with sin, e^x, roots or |x| ("could not be solved"; Graph shades them), letters besides x and y.

## Fixes

1. **Five test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They are rare and have no method in common: x⁴+5 below the bar, sign(x) without bounds, two integrals that are not real or diverge on their interval, a sum with (−x)ⁿ.
2. **sin(xy)=1/2 and its kind still take 8 s to open** (emulator, build 72), 7 to move. Profiled on 2026-12-27, no worthwhile speedup left: about half is drawing the lines (`ui_seg16`, `ui_stroke`), a quarter finding them (`levels` in `src/focus_graph.cc`), a quarter the function's values; whole-number steps in place of the divisions in `corner` gave 1% and were left out. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.
3. **`or` and `and` of a sine with something else** (`sin(x)>0 or x>1`) are done (`mixed_solve` in `src/answer.cc`, build 76); not when the answer has more than 9 pieces, or with a letter besides x. Steps since build 77 (`joined_steps` in `src/steps.cc`), when each condition has its own: not `0<sin(x)<x`.
4. **Letters in powers:** `a*x^2>1`, `a*sqrt(x)>1` and `a/x>1` are done (`power_cases`), degree 2 with one letter too (`a*x^2+x>1`, `quad_cases`, build 77); not with two letters or another power. Steps for degree 1 and 2 since build 78 (`letter_steps` in `src/steps.cc`); not for `a*sqrt(x)>1`, `a/x>1` and `a*sin(x)>1`.
5. **The inverse of a function (`invf`), what is left:** "No formula found" for x³+x and e^(3x)+e^x (cubic formulas, not taught), 8^x−3·2^(−x), a cube inside another cube, piecewise functions, x·|x| and √(x+1)−√x (`iv_solve` in `src/steps_inv.inc`).
6. **`fsolve`, what is left** (`touching_root`, `bisection_solver` in `src/giac/ksolve.cc`): on the calculator, with 7 digits, a root where the curve is very flat is right to about 4: (sin(x)−1)²=0 gives 1.57075 and 7.85419.

## Interface


The look (builds 24, 27 and 28): one thing on a screen, no filled or rounded blocks, the subject in a strip at the top in the page's own color with a line under it (`ui_strip`), the keys in one line at the bottom, thin lines between the cells of a grid. The accent color marks only what is selected or comes next: the words and formula themselves in every menu and in the tab of an open one, a line at the screen's left edge in the history, the search and the steps, a line under the text in a form, a tint behind the selected cell of the data table (the one fill, chosen by the user). Black is for names and values, gray for labels, hints and general rules, red for errors and a low battery. The main key (enter) is at the left of the bottom line in the accent color, the others gray after it, the way out at the right; the command search has it at the right, its example takes the left. Text, grids and lines start at 14 and end at 306. A heading strip is 24 rows high (`PT`, `HH`), a list's right-hand words are in the 10 px font.

1. **Offered, not chosen yet:** the home page's key hints back whenever the line is empty (drawn when idle: 70 ms a calculation otherwise); the expression instead of "Ans" in the strip (`focus_steps_input` in `src/focus.cc` does it for the steps).

## Math packs

All four (series, vectors, statistics, differential equations) are in the default build now, `p1111`; how: [speed.md](speed.md), build 30.

The user's decisions (2026-12-25): one app, a little time lost is fine; an infinite sum shows its value with the reason below it; steps for differential equations, last.

1. **`desolve`, what is left:** of the second order, y''+by'+cy=0 with the sign of b²−4c open is solved for b²−4c > 0 only (it says so), and y''=y³ without values is left as an integral since build 81 (its solutions are elliptic functions); with values it "could not be solved". y''=k/y³ is solved since build 80. y''=−1/y² is a relation between x and y since build 79 (`dn_fall`), for C1 > 0 without values. No steps for an order above 2 with given values, or for systems. y'+xy=1 with a given point has no closed form.
2. **Sums by a test** take 2 to 5 s (build 73: `sum(ln(n)/n^2,n,1,inf)` 3.8 s, `sum(2^n/n!,n,0,inf)` 2.4 s), part of it the first 200 terms for the decimal value: `sum200` in `src/answer.cc`.

## Possible trims

The list of what was cut, and how to bring it back: [pruning.md](pruning.md).

- Not worth it: packing the fonts' pixels. Runs and codes save 3 to 13% before the code that reads them.

Decided earlier:

- Everything chosen on 2026-12-25 is out ([pruning.md](pruning.md)). Of the commands, 80 more are named nowhere in the app, about 15 KB, kept because a class might use them.
- Not worth it: a rewrite of the interface. Menus, history, editor and math display are 4 to 5% of the app; giac is 64%.

## Slow

Times on the emulator, build 74. "First screen": the first steps can be read, the rest is still being laid out (a key pressed meanwhile is kept and acts when all is ready).

| What | First screen | All ready | What is known |
|---|---|---|---|
| Steps of 1/(x⁴+1) | 19.6 s | 27.3 s | (build 81.) 18 steps |
| Steps of x²/(x²+x+1)² | 21.3 s | 33.1 s | (build 80.) Two thirds search, spread over all of it, one third text and layout. Checking the substitutions' results again and again is only 5 to 10%: not worth the risk of leaving it out |
| Steps of (x³+x)/(x²−2x+5)² | 22.7 s | 32.7 s | the same |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 13.1 s | 17.4 s | no part over 3 s |
| Steps of ∫√(tan x) from 0 to 1 | 11.3 s | 16.1 s | |
| Steps of 1/(√(x²+1)+1) and its kind | 18.0 s | 18.5 s | half of it substitutions, a third Euler's |
| Analyze ln(x)²−√x+1, then x·arcsin x | | 17.5 s, 15.3 s | the first: 7 s zeros, 5 s factoring over roots |
| Answer of ∫tan x/√(9−cos²x) | | 13 s | giac's integral, 9 s, spread |

Trace a steps search with `STEPDBG=1 host/bin/hostgiac-worktree -S -e '<problem>'` on the PC, next to `steptime.py` on the emulator. `chainprof.py` shows which function called the slow one.

## Not tested

- Build 44, release 1.0, on a real calculator: speed, and how the sharper small text looks on its screen.
- Builds 82 and 83 on a real calculator (81 was tried by the user, 64 looked at).
- Pack sets other than all four: they build, nothing more is checked.

## Known limits, left on purpose

- Vectors, Matrices and Other plots take 0.20 to 0.28 s to open: their formulas are laid out first, 0.11 to 0.13 s (the main menus keep theirs). The Algebra menu's 145 ms is all drawing.
- Tommath's Montgomery reduction is wrong on the calculator for numbers of 29 to 56 bits; the cause was not found, and it is not used any more (`src/tommath/bn_mp_exptmod.c`). `flowce-bench/modpow.py` checks the powers.
- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
