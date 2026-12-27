# Left to fix after build 67

The only list of open work. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Order (set 2026-12-26)

1. **More speed or room** (looked at after build 59, 138 KB free): 92 busy functions more in `hot.txt` (`hotlist.py` on v59) take 24 KB for about 1% of time: not done, too little to notice. Splitting the app's largest functions (`analyze_of`, `ssteps`, `answer_after`, `Console_GetKey`) would give a few KB each at best, by hand: only when room is short again.
2. **Next (2026-12-26):** the scan of build 66 below, as far as the user chooses; release 1.2 when the user says so, then Analyze for piecewise functions with sines in Degrees (Requests on build 30, item 1).
3. The other items, none of them urgent.

**The settings of `share.py`, measured on build 59** (room, answers slower than build 58): `SHARE=5` with the list of 556 functions (`git show c5dabaf:tools/dev/hot.txt`) 85 KB, 0.6%; `SHARE=3` with it 126 KB, 1.5%; as it is now 146 KB, 2.3%; without a list 289 KB, 37%. The user takes up to 10%.

The app is the one with all four packs (`p1111`). After large changes add to `tools/dev/hot.txt` what `flowce-bench/hotlist.py` finds, and drop nothing without timing it.

## Found by the scan of build 66 (2026-12-26)

The five worst are fixed in build 67; the user asked for all of them (build 68). In the order to fix them. Run again on the PC build unless marked (a): seen by the scanning agent only. "Fork": right in an earlier build.

1. **"diverges" when it depends on a letter:** `integrate(e^(-s*t),t,0,inf)` (1/s for s>0), `integrate(1/(x^2+a^2),x,0,inf)`. `answer_diverges` in `src/answer.cc`.
2. **Divergent integrals with a value:** `tan(x)*sec(x)^3` 0 to 2π (fork, between builds 14 and 33), `1/(x*ln(x)^2)` 0 to inf, `tan(x)` from 3 to 0 (fork).
3. **Series:** `sum((2+sin(n))/n^2,n,1,inf)` "diverges"; it converges. The `away` test in `src/answer.cc`.
4. **Steps of √(x²−2x+1)=x−1** say "every number is a solution"; the answer, x>=1, is right since build 67.
5. **Laplace:** the pieces of `cases` are ignored (`laplace(cases(1,t<2,0,t>=2),t,s)` gives 1/s), and `abs(sin(t))` gives 0 (a). `Heaviside(t-2)` and `sqrt(t)` say "Bad Argument Value".
6. **Analyze:** an end of the domain is open and its x-intercept missing at some irrational ends (`sqrt(x^2-3)` at -√3); false critical numbers for sums of absolute values (`abs(x-1)+abs(x+2)`: -1.99702 and 0).
7. **Equations and lists:** `tan(x/2)=cos(x-pi/3)` "no solution" on the PC (right: near 1.476; fork, between builds 14 and 19); `z+2conj(z)=3+i` and `conj(z)=2+i` are solved as if conj(z) were z; `[1,2,3]-[4,5]` gives [-3,-3,3]; `cosec` and `cotan` (a) are read as letters.
8. **No or poor answer:** `y'+cot(x)*y=csc(x)` too large on the PC, over 40 s on the emulator; `x^2*y''+x*y'-y=0` and `solve([1/x+1/y=1/2,1/x-1/y=1/6],[x,y])` "could not be solved"; `integrate(x+sec(x),x)` unreadable; `1000!` too large on the PC, over 25 s on the emulator; `y'=e^(x-y)` leaves out constants (ln(e^x-e^C1)); constants of y''''-y=0 not gathered (a).
9. **Slow** (a, PC): `integrate(sec(4x+3)*tan(x-1),x)` over 20 s, `integrate(sin(x)/tan(5x),x)` 3 s with 34-digit numbers.
10. **Wording:** `det([1,2])` says "Error: Bad Argument Value", not what is wrong with it.
11. **Inequalities cut at their zeros** (`checked_solve`, build 67): `4^x-7*2^x<-8` takes 10 s on the calculator, most of it simplifying its two logarithms.

## Requests of 2026-12-26

1. **Functions that relate to each other as one:** Bezout is one command and seven repeated names are out since build 57, "Divide" is one since build 61, the six trig commands are F4's forms since build 63, `abcuv` and `iabcuv` are Bezout's third entry since build 64. Offered and not chosen yet:

| Together | How | Gives | Lost |
|---|---|---|---|
| `makelist` | `seq` does the same; kept by the user before | 1 KB | the menu entry "New list" |

Kept by the user (2026-12-26): Disks / washers and Shells as two entries, since classes ask for one method.

Looked at and not the same, so kept: `evalc` (typing 1/(1+i√3) does not split it), `propfrac` (divides with letters, sums of fractions and over 11 degrees apart; F4's steps use it), `taylor` (`taylor(f,x,3)` is of order 3, `series(f,x,3)` around 3), `ratnormal` (keeps the denominator factored; the steps read it).

## Giac, measured (2026-12-25)

`neverrun.py`, `bootprof.py`, `hotfn.py` and `keeps.py` in `flowce-bench`; what they found is done in build 40 ([speed.md](speed.md)). Left:

1. **Only if the room is needed** (not now): list and row tools (13 KB), special functions like the incomplete gamma (10 KB), eigenvalues of matrices with decimals (7.5 KB). The user wants to keep what a class might use.
2. **Looked at, not worth it:** remembering the results of `ratnormal` while steps are made (the last 16; no step text changed, but 14 steps pages took 84.85 s with it and 84.87 s without: the repeated calls are small ones); the scans for undef and programs run from RAM (no gain, 404 bytes of the heap); no giac function takes over 2.5% of an answer; the boot ROM's float routines (3%); one gcd method instead of three (the slow integrals use them); the fonts (50 KB, read while drawing).

## Seen while building the proposals (builds 36 to 39)

The proposals of the scan of build 35 are all built (A and B: build 36, D: 37, C and E: 39).

1. **Analyze of an antiderivative with a square root in it** takes about two minutes and shows an f'' that is not simplified: `analyze(integrate((2x-3)/((2x^2+3)*(x-2)),x))` (up to build 45 the app quit; `decompose` in giac's `ksubst.cc` gives up now, so its logarithms stay as they are).

## Left from the check of build 34 (2026-12-25)

Four agents went over it. All else they found is fixed ([speed.md](speed.md), build 34).

1. **Systems with several solutions, what is left:** no steps when their values are roots within roots (x²−3y²=−5, xy=2) or there are more than 16 solutions or 120 lines (`src/steps_nl.inc`).
2. **Not tried for speed:** a shaded region's strips shifted on a pan instead of worked out again (`region` in `src/focus_graph.cc`; a trace step keeps them since build 45); 16-bit divisions in `src/mathinput.cc`, 1 to 2% of every answer, an estimate.

## Requests on build 30

1. **Piecewise functions, what is left:** Analyze does not take one with sines in Degrees ("Set Radians for this one"): x is studied in other units there (`turned` in `src/analyze.cc`), and the conditions would need it too. An equation with two piecewise functions in it has no steps (`cases_solve` in `src/answer.cc` takes one).
2. **Combining functions, what is left** (`fg_` in `src/steps.cc`): no domain is given when it needs tan, or a sine or cosine in a condition (x/sin(x)), or for a piecewise function; the answer stands without one.
3. **Systems of inequalities, what is left** (`src/steps_iq.inc`): borders with sin, e^x, roots or |x| ("could not be solved"; Graph shades them), letters besides x and y.

## Fixes

1. **Five test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They are rare and have no method in common: x⁴+5 below the bar, sign(x) without bounds, two integrals that are not real or diverge on their interval, a sum with (−x)ⁿ.
2. **sin(xy)=1/2 and its kind still take 5 to 13 s to open or zoom,** 6 to 7 to move. What is left is spread out: the system's float calls 27%, `levels` in `src/focus_graph.cc` 15%, the line drawing 12%. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.
3. **`or` and `and` of a sine with something else** (`sin(x)>0 or x>1`, `0<sin(x)<x`), of sines with different periods, or with a letter besides x: as typed or "could not be solved" (`any_of` in `src/answer.cc`). None of them has steps.
4. **Letters in powers:** `a*x^2>1`, `a*sqrt(x)>1` and `a/x>1` are done (`power_cases`); not with a second term in x (`a*x^2+x>1`) or another power.
5. **The inverse of a function (`invf`), what is left:** "No formula found" for x³+x and e^(3x)+e^x (cubic formulas, not taught), 8^x−3·2^(−x), a cube inside another cube, piecewise functions, x·|x| and √(x+1)−√x (`iv_solve` in `src/steps_inv.inc`).
6. **`fsolve`, what is left** (`touching_root`, `bisection_solver` in `src/giac/ksolve.cc`): on the calculator, with 7 digits, a root where the curve is very flat is right to about 4: (sin(x)−1)²=0 gives 1.57075 and 7.85419. So is one too near the edge of the domain, where the curve is steep: √(x−2)=0.01 (2.0001) is not found there.

## Interface

The look (builds 24, 27 and 28): one thing on a screen, no filled or rounded blocks, the subject in a strip at the top in the page's own color with a line under it (`ui_strip`), the keys in one line at the bottom, thin lines between the cells of a grid. The accent color marks only what is selected or comes next: the words and formula themselves in every menu and in the tab of an open one, a line at the screen's left edge in the history, the search and the steps, a line under the text in a form, a tint behind the selected cell of the data table (the one fill, chosen by the user). Black is for names and values, gray for labels, hints and general rules, red for errors and a low battery. The main key (enter) is at the left of the bottom line in the accent color, the others gray after it, the way out at the right; the command search has it at the right, its example takes the left. Text, grids and lines start at 14 and end at 306. A heading strip is 24 rows high (`PT`, `HH`), a list's right-hand words are in the 10 px font.

1. **Offered, not chosen yet:** the home page's key hints back whenever the line is empty (drawn when idle: 70 ms a calculation otherwise); the expression instead of "Ans" in the strip (`focus_steps_input` in `src/focus.cc` does it for the steps).
2. **More applications for the Algebra menu:** offered and not chosen: completing the square, the line through two points.

## Math packs

All four (series, vectors, statistics, differential equations) are in the default build now, `p1111`; how: [speed.md](speed.md), build 30.

The user's decisions (2026-12-25): one app, a little time lost is fine; an infinite sum shows its value with the reason below it; steps for differential equations, last.

1. **`desolve`, what has no steps:** equations without a closed form (y'+xy=1 with a given point says "could not be solved"), of a higher order, systems.
2. **Sums by a test** take 5 to 12 s, about half of it the first 200 terms for the decimal value (an estimate): `sum200` in `src/answer.cc`.

## Possible trims

The list of what was cut, and how to bring it back: [pruning.md](pruning.md).

- Not worth it: packing the fonts' pixels. Runs and codes save 3 to 13% before the code that reads them.

Decided earlier:

- Everything chosen on 2026-12-25 is out ([pruning.md](pruning.md)). Of the commands, 80 more are named nowhere in the app, about 15 KB, kept because a class might use them.
- Not worth it: a rewrite of the interface. Menus, history, editor and math display are 4 to 5% of the app; giac is 64%.

## Slow

Times on the emulator, steps of build 29, answers and analyses of build 22. "First screen": the first steps can be read, the rest is still being laid out (a key pressed meanwhile is kept and acts when all is ready).

| What | First screen | All ready | What is known |
|---|---|---|---|
| Steps of 1/(x⁴+1) | 31.8 s | 50.0 s | 39 steps. 7 s: factoring x⁴+1 over Q(√2), giac's. 18 s: laying out the formulas |
| Steps of x²/(x²+x+1)² | 18.7 s | 28.5 s | about 60% search, 30% text and layout. Checking the substitutions' results again and again is only 5 to 10%: not worth the risk of leaving it out |
| Steps of (x³+x)/(x²−2x+5)² | 17.3 s | 25.1 s | the same |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 13.6 s | 17.8 s | |
| Steps of ∫√(tan x) from 0 to 1 | 11.6 s | 16.2 s | |
| Steps of 1/(√(x²+1)+1) and its kind | 15.7 s | 16.2 s | build 28: 29.0 s |
| Analyze ln(x)²−√x+1, then x·arcsin x | | 32 s together | not profiled since build 19 |
| Answer of `cos(x/2)<cos(x)` | | 15 s | spread over giac's basic operations, no single slow function |
| Answer of ∫tan x/√(9−cos²x) | | 13 s | |
| Answer of ∫1/(cos x(cos x−2)) from 0 to 1 and its kind | | over 20 s | it has a value, so the early test for a pole does not help |

Trace a steps search with `STEPDBG=1 host/bin/hostgiac-worktree -S -e '<problem>'` on the PC, next to `steptime.py` on the emulator.

## Not tested

- Build 44, release 1.0, on a real calculator: speed, and how the sharper small text looks on its screen.
- Builds 47 to 67 on a real calculator, but for a first look at 64.
- Pack sets other than all four: they build, nothing more is checked.

## Known limits, left on purpose

- Vectors, Matrices and Other plots take 0.20 to 0.28 s to open: their formulas are laid out first, 0.11 to 0.13 s (the main menus keep theirs). The Algebra menu's 145 ms is all drawing.
- Tommath's Montgomery reduction is wrong on the calculator for numbers of 29 to 56 bits; the cause was not found, and it is not used any more (`src/tommath/bn_mp_exptmod.c`). `flowce-bench/modpow.py` checks the powers.
- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
