# Left to fix after build 29

The only list of open work. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Order (set 2026-12-25)

1. **Math packs:** put off by the user, as the largest hurdle. Make them fit without losing the speed, then test them.

Decided: the plain app (`p0000`) stays the default, and the freed flash goes to speed (`LTOINL=50`), not to the packs. 159 KB is free. After large changes make `tools/dev/hot.txt` again (`flowce-bench/hotlist.py`).

## Fixes

1. **Five test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They are rare and have no method in common: x⁴+5 below the bar, sign(x) without bounds, two integrals that are not real or diverge on their interval, a sum with (−x)ⁿ.
2. **`a*x^2>1`, `a*sqrt(x)>1` and `a/x>1` stay as typed.** `letter_inequality` in `src/answer.cc` gives the cases for x alone and for one function of x (`a*sin(x)>1`), not for powers.
3. **sin(xy)=1/2 and its kind still take 5 to 13 s to draw** (tan(xy)=1: 8 s). What is left is spread out: the system's float calls 27%, `levels` in `src/focus_graph.cc` 15%, the line drawing 12%. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.
4. **`or` is not solved:** `x<-2 or x>5` answers `(((-2)>x) or (x>5))` and `solve(x<-2 or x>5,x)` "could not be solved"; `solve(x=2 or x=3,x)` says "all x in the domain", which is wrong. In the original too. `and` and `-2<x<5` are solved (`two_inequalities` in `src/answer.cc`); `0<sin(x)<1/2` says "could not be solved", and none of them has steps.
5. **csolve of a polynomial of degree 7 with several factors can give decimals off in the 5th digit** (-0.500011+0.866023i): `8x^7+12x^6-136x^5-2x^4-82x^3+136x^2-6x+70`. In the original too. Branch `pr7` solves each rational factor alone (`poly_all` in its `answer.cc`).
6. **`desolve(y'=y,x,y)` in the plain app answers `defsolve(0=y,x,y)`:** differential equations are in a pack that is left out, and nothing says so.
7. **csolve offers steps it does not have** when the polynomial does not factor over the rational numbers: `x^4+x+1`, `x^4+4` (the difference of squares with a middle term added is not tried). `eq_factor` in `src/steps.cc`; the same with `solve`.

## Interface

The look (builds 24, 27 and 28): one thing on a screen, no filled or rounded blocks, the subject in a strip at the top in the page's own color with a line under it (`ui_strip`), the keys in one line at the bottom, thin lines between the cells of a grid. The accent color marks only what is selected or comes next: a line at the screen's left edge in a list, the words and formula themselves in a grid and in the tab of an open menu, a line under the text in a form. Text starts at 14 and ends at 306.

1. **The largest math font (34 px) out:** 14 KB; short expressions show one size smaller. Advice: only if the packs need the room, since it changes what the user sees most.
2. **Curve colors weak on their page:** orange in Rose (contrast 1.6), Sand, Mint and Paper (2.5 to 3), red in Rose and Arctic (2.2). In the tables of `src/ui_gfx.c`.
3. **Offered, not chosen yet:** the home page's key hints back whenever the line is empty (drawn when idle: 70 ms a calculation otherwise); the expression instead of "Ans" in the strip (`focus_steps_input` in `src/focus.cc` does it for the steps).
4. **More applications for the Algebra menu:** it has the difference quotient, opened straight from the Applications bar. The user has not chosen others; offered: completing the square, the inverse of a function, the line through two points. With a second one the bar opens a card, as in Calculus (`FA_DQ`, `m_alg` in `src/focus_menu.cc`).

## Math packs

Series, vectors, statistics and differential equations (`p<series><vectors><stats><diffeq>` in the variant's name). The goal: all four in one app, still faster than build 21 (83.0 s for the 42 problems of `bench.sh`, 75.0 s for 14 steps problems).

| Build | Size | Answers | Steps |
|---|---|---|---|
| `p0000`, `LTOINL=50` (the default) | fits, 184,406 B free (build 22) | 77.0 s | 72.1 s |
| `p1111`, `LTOINL=50` | 2,931,559 B: 113,514 B too big | | |
| `p1111`, `LTOINL=15` | fits, 33,990 B free | 84.8 s | 75.3 s |

1. **Size of each pack alone:** not measured. Build `p1000`, `p0100`, `p0010`, `p0001` at the default; one or two may fit at full speed.
2. **Middle setting:** in `p0000`, `LTOINL=25` frees 95 KB more than 50 and takes 80.5 s. If the packs behave the same, about 19 KB is still missing.
3. **Trim inside the packs:** their code was not looked at. `flowce-bench/keeps.py` tells what a command or function keeps in flash; it reads the last build, so build `p1111` first.
4. **Speed:** `tools/dev/hot.txt` was made from problems without packs. Add pack problems to `hotlist.py`'s input.
5. **Tests:** `check.py` runs the plain variant only, and the PC build always has all packs. Each pack needs its own problems with known answers, run on the emulator. So far only six commands were tried with `p1111`: `taylor`, `sum`, `dot`, `cross` and `desolve(y'=y,y)` answered (`C1*exp(x)`); `normalcdf(0,1,-1,1)` came back as typed, in the plain app too, not looked into.

`LTOINL=15 ./build.sh en-steps-p1111-v15-nightly` builds it: the variable is read from the environment. `tools/dev/packs_build.sh` tries settings by itself, but only 50, then 0 and below.

## Possible trims

Measured on build 21 and not needed now. Sizes are estimates.

- The largest math font: under Interface.
- Eigenvalues, eigenvectors and `jordan`: 20 KB. Loops and typed programs: up to 43 KB. The 170 commands named nowhere in the app: 30 KB together.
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

- Builds 14 to 22 have no reported try on a real calculator (the user chose to go by the emulator, 2026-12-24). For build 19: analyze(5x-2ln(-2x-2)-5) takes about 4 s, not 25. For build 18: `cos(x)=2` says "no solution", `analyze(sin(2x+pi/6))` says period π, `sum(cos(pi/k)-cos(pi/(k+1)),k,3,inf)` is −1/2.
- Pack sets other than the plain one (`p0000`): see Math packs.

## Known limits, left on purpose

- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
