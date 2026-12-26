# Left to fix after build 45

The only list of open work. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Order (set 2026-12-25)

1. **Requests on build 44:** answers in giac's notation, then the decimal value under an answer.
2. **What is left of piecewise and combined functions:** Requests on build 30.

55 KB of flash is free.

The app is the one with all four packs (`p1111`). After large changes make `tools/dev/hot.txt` again (`flowce-bench/hotlist.py`).

## Found with the release (build 44)

1. **The Algebra menu opens in 145 ms, 90 in build 27** (135 since build 28, 150 in build 33). Calculus is unchanged. The added Applications row is a guess.
2. **Other menu pages:** Vectors, Matrices and Other plots take 0.20 to 0.28 s to open, no single cause seen.
3. **`(f∘g)` without an argument** is a syntax error (`im_compose` in `src/tiinput.cc`): say what is missing, or answer the formula.

## Requests on build 44 (the user, 2026-12-25)

1. **Answers in giac's own notation instead of proper output.** Seen on the emulator, from a run of the menu functions and the common catalog ones (`src/answer.cc` rewrites others already):

   | Typed | Shown | Should be |
   |---|---|---|
   | `pcoeff([-1,1])` (Polynomials, From roots) | poly1⟨1, 0, −1⟩ | x² − 1 |
   | `coeff(x^2-1,x)` | poly1⟨1, 0, −1⟩ | the coefficients with their powers |
   | `charpoly(A)` without a letter | ⟨1, −5, −2⟩ | x² − 5x − 2 |
   | `linear_regression`, `polynomial_regression`, `exponential_regression` | their numbers alone (the last too long for the line) | y = 5/2 x − 2/3 |
   | `egcd`, `iegcd` (Bezout) | ⟨−1, 1, 6⟩ | 12(−1) + 18(1) = 6 |
   | `17 mod 5` | 2 mod 5 | 2 |
   | `hex(255)`, `bin(5)` | "0xff" in quotes | FF, 101 with their base |
   | `lu(A)`, `jordan(A)` | ⟨0, 1⟩ and matrices, unnamed | P, L, U and P, J named |
   | `quartiles` | a column of five numbers | named: min, Q1, median, Q3, max |
   | `egv` of a matrix without enough eigenvectors | ⟨⟩ | in words |
   | `legendre(10)`, `laguerre(10)`, `rsolve(...)` | the call again, or an error about solve | in the catalog but left out of the app: take the entries out |

   `proot` of a cubic also opens with ⟨ and closes with ] on several lines.

## Giac, measured (2026-12-25)

`neverrun.py`, `bootprof.py`, `hotfn.py` and `keeps.py` in `flowce-bench`; what they found is done in build 40 ([speed.md](speed.md)). Left:

1. **An entry that is not there** (`[5,6][2]`, `l[7]`) shows giac's own text, "Index outside range : 2, vector size is 2, syntax compatibility mode xcas": say in plain words that entries count from 0 (the texts of `answer_before` in `src/answer.cc`).
2. **Only if the room is needed:** list and row tools (13 KB), special functions like the incomplete gamma (10 KB), eigenvalues of matrices with decimals (7.5 KB). The user wants to keep what a class might use.
3. **Looked at, not worth it:** remembering the results of `ratnormal` while steps are made (the last 16; no step text changed, but 14 steps pages took 84.85 s with it and 84.87 s without: the repeated calls are small ones); the scans for undef and programs run from RAM (no gain, 404 bytes of the heap); no giac function takes over 2.5% of an answer; the boot ROM's float routines (3%); one gcd method instead of three (the slow integrals use them); the fonts (50 KB, read while drawing).

## Seen while building the proposals (builds 36 to 39)

The proposals of the scan of build 35 are all built (A and B: build 36, D: 37, C and E: 39).

1. **A list in braces**, `{1,2,3,4}`, is a syntax error, stored or not.
2. **The ends of an interval of convergence stay untested in the steps** when a test is not known for the series there, 1/ln(n) in `sum(x^n/ln(n),n,2,inf)`: the steps end at -1 < x < 1, the answer says -1 <= x < 1 (`ser_end` in `src/steps.cc`, `converges_at` in `src/answer.cc`).
3. **`integrate(e^(2x)cos(e^x),x)` says "no formula found" but has one:** u = e^x gives u cos(u), so e^x sin(e^x) + cos(e^x). The substitution is not tried with a power of e^x left over.
4. **Words the search does not know:** degrees, radians, percent, sequence, newton (`WORDS` in `src/focus_catalog.cc`; the first two are settings, not commands).
5. **Analyze of an antiderivative can go on for minutes:** `analyze(integrate((2x-3)/((2x^2+3)*(x-2)),x))` still says "Analyzing" after 55 s on the emulator and crashes the PC build (since build 30 at the latest): `decompose` in giac's `ksym2poly.cc` calls itself without end, from `analyze_of` (`src/analyze.cc`).

## Left from the check of build 34 (2026-12-25)

Four agents went over it. All else they found is fixed ([speed.md](speed.md), build 34).

1. **A Lagrange system** (`y=2*l*x, x=2*l*y, x^2+y^2=8`), and other systems of three curves, say "could not be solved" (`steps_iq_points` in `src/steps_iq.inc` crosses two curves in two letters).
2. **A system with several solutions has no steps** (`steps_able` in `src/focus_steps.cc` does not offer them now).
3. **Not tried for speed:** a shaded region's strips shifted on a pan instead of worked out again (`region` in `src/focus_graph.cc`; a trace step keeps them since build 45); 16-bit divisions in `src/mathinput.cc`, 1 to 2% of every answer, an estimate.

## Requests on build 30

1. **Piecewise functions, what is left:** Analyze refuses them (`analyze_of` gave wrong results for one). Only one operation on one piecewise function has steps and the border rules (`src/steps_pw.inc`): 2 times one, or the sum of two, goes to giac as before.
2. **Combining functions, what is left** (`fg_` in `src/steps.cc`): no domain is given when it needs tan, or a sine or cosine in a condition (x/sin(x)), or for a piecewise function; the answer stands without one.
3. **Systems of inequalities, what is left** (`src/steps_iq.inc`): borders with sin, e^x, roots or |x| ("could not be solved"; Graph shades them), letters besides x and y.

## Fixes

1. **Five test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They are rare and have no method in common: x⁴+5 below the bar, sign(x) without bounds, two integrals that are not real or diverge on their interval, a sum with (−x)ⁿ.
2. **`a*x^2>1`, `a*sqrt(x)>1` and `a/x>1` stay as typed.** `letter_inequality` in `src/answer.cc` gives the cases for x alone and for one function of x (`a*sin(x)>1`), not for powers.
3. **sin(xy)=1/2 and its kind still take 5 to 13 s to draw** (tan(xy)=1: 8 s). What is left is spread out: the system's float calls 27%, `levels` in `src/focus_graph.cc` 15%, the line drawing 12%. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.
4. **A pan of an implicit curve (x^3+y^3=6xy) takes 2.1 s**, all of it worked out again. To try: the grid of cells fixed to the plane, not the screen, and the values at its corners kept (8 KB): 0.8 s, an estimate (`lattice`, `implicit`, `corner` in `src/focus_graph.cc`).
5. **`or` is not solved:** `x<-2 or x>5` answers `(((-2)>x) or (x>5))` and `solve(x<-2 or x>5,x)` "could not be solved"; `solve(x=2 or x=3,x)` says "all x in the domain", which is wrong. In the original too. `and` and `-2<x<5` are solved (`two_inequalities` in `src/answer.cc`); `0<sin(x)<1/2` says "could not be solved", and none of them has steps.
6. **csolve of a polynomial of degree 7 with several factors can give decimals off in the 5th digit** (-0.500011+0.866023i): `8x^7+12x^6-136x^5-2x^4-82x^3+136x^2-6x+70`. In the original too. Branch `pr7` solves each rational factor alone (`poly_all` in its `answer.cc`).
7. **csolve offers steps it does not have** when the polynomial does not factor over the rational numbers: `x^4+x+1`, `x^4+4` (the difference of squares with a middle term added is not tried). `eq_factor` in `src/steps.cc`; the same with `solve`.

## Interface

The look (builds 24, 27 and 28): one thing on a screen, no filled or rounded blocks, the subject in a strip at the top in the page's own color with a line under it (`ui_strip`), the keys in one line at the bottom, thin lines between the cells of a grid. The accent color marks only what is selected or comes next: the words and formula themselves in every menu and in the tab of an open one, a line at the screen's left edge in the history, the search and the steps, a line under the text in a form, a tint behind the selected cell of the data table (the one fill, chosen by the user). Text starts at 14 and ends at 306.

1. **The decimal value under an answer is small and blurry** (the user, 2026-12-25): draw it somewhat larger and sharper, without overdoing it; the exact answer stays the main thing. `hero_prepare` in `src/focus.cc` picks its font and place.
2. **Curve colors weak on their page:** orange in Rose (contrast 1.6), Sand, Mint and Paper (2.5 to 3), red in Rose and Arctic (2.2). In the tables of `src/ui_gfx.c`.
3. **Offered, not chosen yet:** the home page's key hints back whenever the line is empty (drawn when idle: 70 ms a calculation otherwise); the expression instead of "Ans" in the strip (`focus_steps_input` in `src/focus.cc` does it for the steps).
4. **More applications for the Algebra menu,** offered and not chosen: completing the square, the inverse of a function, the line through two points. Chosen: Requests on build 30.

## Math packs

All four (series, vectors, statistics, differential equations) are in the default build now, `p1111`; how: [speed.md](speed.md), build 30. What is below has to fit in the room left. Reserves if it runs out: a shorter `tools/dev/hot.txt`, `BARRETT=1` (7.6 KB).

The user's decisions (2026-12-25): one app, a little time lost is fine; an infinite sum shows its value with the reason below it; steps for differential equations, last.

1. **`desolve` of second order, exact and Bernoulli equations, and `laplace` have no steps** (first order separable and linear do, `src/steps_de.inc`). y''+by'+cy=0 by its characteristic equation is the next one a class needs. y'+xy=1 with a given point says "could not be solved": its integral has no closed form.
2. **Some sums take long to judge:** `sum(n/(n^3+1),n,1,inf)` 19 s, `sum(1/(n*sqrt(n+1)),n,1,inf)` 17 s. Most of it (16 s of 19) is finding the test, not the value.
3. **Typed probability commands come back as typed:** `normalcdf`, `binomial_cdf`, `poisson_cdf`, `invnorm`, `mode`. The Probability page has the distributions (`src/prob_math.h`).

## Possible trims

Nothing visible changes with these, except the last.

- `ui_glyph.code`: 1.6 KB, not built; a glyph's address then needs a multiplication by 7.
- `xcas_mode(n)` (other calculators' syntax, in no menu): about 7 KB, an estimate; the command would go.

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

- Build 44, the release, on a real calculator: speed, and how the sharper small text looks on its screen.
- Pack sets other than all four: they build, nothing more is checked.

## Known limits, left on purpose

- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
