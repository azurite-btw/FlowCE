# Speed work on FlowCE

What the `speed` branch changes, what it gained, and what is still slow. Everything against the original: [fork.md](fork.md). What is left to do: [remaining.md](remaining.md).

All times are from an emulated TI-84 Plus CE with parallel flash (hardware before revision M), OS 5.4.0. The later builds have not been timed on a real calculator. "Build" numbers are the test builds made along the way; the current one is 73, not released; 69 is `speed-1.2` (44 was `speed-1.0`, 54 `speed-1.1`).

## Results

184 test problems take 446 s in build 69, 416 s in build 49, about 1,443 s in the original and 520 s in build 5. Analyses, graphs, menus and first steps against the original: [fork.md](fork.md).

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
| `kgen.cc` at `-O2` (with build 59: 50 KB, −2%, and `analyze(x^3-3x)` clears the calculator's RAM: not to be used) | 46 KB | −4.5% |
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
- Of the table of antiderivatives only the entry used is read; all 20 took 0.35 s in most integrals. Small polynomials with whole coefficients are read directly (`small_poly` in `src/steps.cc`), without giac's `degree`, `coeff` and `factor`.
- The first step is shown as soon as it is laid out, also when it has steps of its own.
- The steps reuse what the answer found out: integrals that failed, the last signs, the last 8 limits.
- ∫√(tan u) and ∫1/√(tan u), u linear, have a direct answer and direct steps. ∫atan(x)/x and similar are proved to have no formula by a residue, before any search.
- Before factoring a radicand to take a square out of the root, a cheap test for a repeated factor.
- Analyze reuses the zeros already found, and solves simple factors and many limits directly.

### Graphs (`src/focus_graph.cc`)

- Smooth parts are evaluated every 4th column (a polynomial: every 16th) and interpolated between. Corners, jumps and poles are evaluated in full.
- A pan moves the points already computed, a slope field's segments too. It is 8 pixels, not 9.
- While a graph opens, each point is evaluated once: the values that choose the window are the ones drawn. They come from the quick sine table.
- A curve is skipped where it is outside the band being drawn (`past`, in RAM), and steep parts take their divisions from tables (`steep`).
- The numbers on the grid are written once and kept while they are in view.
- Tracing keeps the shaded region of an inequality.
- For equations in x and y, blocks the curve cannot enter are skipped, using a curvature bound. Equations with sin, cos, tan, floor or ceil never skip, because the bound is not reliable for them.

### Interface

- ∫, Σ, √ are drawn once and kept. The menus' formulas are laid out while the calculator is idle.
- A digit pressed after a menu key acts without waiting for the menu to be drawn.
- Each formula is read once, not once per font size tried.
- **History:** only the entries that can be seen are measured. The others keep their last height or a guess, and are measured while idle. When a guess above the screen is corrected, the scroll position moves with it, so nothing on screen shifts.
- **Catalog search:** the packed descriptions are searched as they are, without unpacking them.
- **History moves:** the pixels move once, when the new entry is ready to be shown. Each row is drawn once.
- **Enter:** the line moves into the history together with its answer. If the calculation takes more than 0.1 s, it moves then. Factorials and powers of 2 digits and up move at once, because giac may work on them without calling back.
- **Steps page:** a move shifts the pixels already drawn and moves the line that marks the step. Only the rows uncovered are drawn, and a key pressed meanwhile keeps what is done.
- **Start:** the session loads while the start screen is held. The animation itself is unchanged, by choice.

## Build by build

What each build brought, and the reasons worth knowing. The full log, with every time and check: `git show 7de408b:docs/speed.md`. "Answers" are the 42 problems of `problems.txt`, "steps" 14 steps pages, all emulated.

| Builds | What |
|---|---|
| 1 to 9 | hot code in RAM, giac's constant and sign checks, analyze 622 → 336 s over 60 functions (7), graphs open in 25.1 s instead of 36.6 over 15 (8), history measured only where seen (9) |
| 10 to 12 | direct integral rules, the [pruning](pruning.md) (11), division from RAM, the link inlines more (12) |
| 13 | smoother drawing: menus without a flash, the steps page moves its pixels |
| 14 | 47 problems found by an audit of build 13 (`git show 7de408b:docs/audit.md`) |
| 15 | float comparisons as calls: 98 KB, and right zeros in analyze |
| 16, 17 | what the audit left: damaged sessions kept as `sessold`, letters that hold a value, degree mode in graphs and analyses, trig inequalities, power sums |
| 18 to 20 | analyze finds zeros at the domain's edge and near 0, "no solution" for cos(x)=2, fractions over powers of quadratics without a useless split (63 → 29 s) |
| 21, 22 | Euler's substitutions, inequalities by cases, equations like sin(xy)=1/2 as level lines, shared machine code (190 KB free instead of 1.3), the first steps screen before the rest is laid out |
| 23 | the cursor looks up noted places (230 → 90 ms in an integral), steps one at a time |
| 24 to 28 | the look: pages with thin lines, functions shown by name, forms, interval notation, twelve themes in the end (35), the difference quotient |
| 29 | `1<=2x+3<9` no longer crashes (builds 17 to 28 did), all solutions in csolve, matrices as grids |
| 30 to 32 | all four packs in one app, menu functions take the typed line, values of infinite sums with their test |
| 33, 34 | piecewise functions, functions combined, steps for differential equations, systems of inequalities with shaded regions |
| 35 | the work behind each part of an analysis, the parser without programs (50 KB free instead of 16) |
| 36, 37 | lines typed as in a book (`y'=2y`, `lim(`), enter leads on, steps that no longer skip work |
| 38, 39 | menu functions take the whole line, the search knows textbook words, tangent line, notes under answers |
| 40 | 25 KB from giac, eight integer routines in RAM: answers 1.8% faster |
| 41, 42 | sums look for undef once (−2.7%), a line reader of our own: 37.6 KB |
| 43 | `[5,6][1]`, `and(a,b)`, `mod(7,3)`, right remainders |
| 44 | the font's own signs, sharper small text, (f∘g)(x), the probability page in 0.59 s instead of 0.99. Released as `speed-1.0` |
| 45 | first steps sooner, the first steps of 16 problems 33.3 → 27.3 s in all (∫1/(x²−4) 4.1 → 2.25 s, x²−5x+6=0 1.7 → 1.05); 15 graphs: opening 24.3 → 19.6 s, a pan 11.3 → 9.0, zoom 15.2 → 13.2, trace 8.3 → 6.9, a trace step 8.8 → 6.7 |
| 46 | answers in proper form instead of giac's lists (the polynomial of From roots, y = … of a regression, 12(−1)+18(1)=6, P, L, U, λ), decimals under answers a size larger, `or` solved, lists in braces, x⁴+4 factored with steps, csolve exact where it was off in the 5th digit (a 7th-degree one 30.8 → 10.8 s), no steps offered where there are none (plain lists, x⁵−x−1=0), seven weak curve colors stronger |
| 47 | the work behind each part of Analyze told in full (the numbers put in, the second test, limits step by step), its first step at once; Analyze for piecewise functions, with how the pieces meet; steps for y''+by'+cy=0 and for systems with several solutions; Lagrange systems; `normalcdf`, `binompdf`, `mode` and their kind typed; a·x²>1 by cases, 0<sin x<1/2, ∫e^(2x)cos(eˣ)dx. Wrong before: x²+y²=4, xy=0 lost (0, ±2) and x²+xy=0, y²+xy=3 had "no solution" (a factor x was dropped, `iq_upright`); `sin(x)<0 or sin(x)=1` was "true". 43 KB of flash. The work of a part opens in 0.1 to 1.8 s (0.1 to 2.0 before, for much less of it) and is complete after up to 8.8 s (1.6) |
| 48 | the layout gone over screen by screen (109 screens): 4 px more under a page's heading, grid cells centered between the page's margins (the outer columns were 7 px off), a last row of fewer cells fills its row, the steps' and answers' math in the middle of the free rows, the same margins and heading strip on the statistics, fit and probability pages, a system's solutions one a line. Wrong before: the tabs under Probability > Tests showed random letters (a list of names that was not there), k=(1/2) in a system's solutions, the last word of a message on a line of its own |
| 49 | colors by what they mean: the accent only for what is selected, comes next or is a curve, black for names and values, gray for labels, hints and rules, red for errors and a low battery. In six themes the error red was hard to read or nearly the accent's color (two curves alike in Coal, Ember and Rose). The history keeps its keys on the bottom line while scrolling; the trace's values sit in the graph's corner |
| 50 | 24 KB of room ([pruning.md](pruning.md)): the old text screens, the 24 px math size, factoring modulo a prime. Right answers for large numbers: `isprime(1000000000000037)`, `nextprime(10^15)` and 7 of 150 random powers modulo a number were wrong, in the original too; `isprime` takes 1.2 to 1.7 times as long |
| 51 | Dead code out, 5.7 KB and 0.4 KB of memory: the script editor's text store, the empty Python engine, the turtle, the menus' text cut up at each opening (a table now), 1,400 lines of source. No feature lost. The question "Keep variables?" shows its bottom bar |
| 52 | Piecewise functions: every part of an analysis shows its work, each piece on its own, and the joins too; 2 times one, the sum of two or x times one becomes one piecewise function, with steps, also inside diff, integrate, limit and analyze. "Clear history" asks for history alone or with the variables (the old "Erase" erased nothing). A condition x=0 with its number put in is true or false. 14 KB |
| 53 | 20 KB of room at the same speed: the ends of functions are shared too (`tools/dev/share.py`, 42 KB), and 95 functions of analyses, graphs and the packs joined the list of those built for speed (16 KB). No screen or answer changes |
| 54 | **Answers:** an inequality with a letter shows its cases as math, one a row (`cases_math` in `src/answer.cc`), "or" and "and" upright; a piece whose condition has `or` with an equation in it is right (`cond_in`). The inverse of a function (`invf`, `src/steps_inv.inc`): with its steps, where it holds, and "Not one-to-one: f(1) = f(3)" where there is none, checked with numbers before it is shown. ∫e^(4x)sin(e^(2x)) and its kind (`by_exp`), ∫e^(6x)e^(e^(2x)) by its steps (`steps_int_value`); the pole check looks closer at a steep zero (`nojump`). The ends of an interval of convergence with ln(n) below the bar. **Differential equations with steps:** exact (a factor in x or y alone too), Bernoulli, homogeneous, y''+by'+cy=g(x) by unknown numbers or variation of parameters (`src/steps_dn.inc`), `laplace` and `ilaplace` by the table (`src/steps_lp.inc`). These answers are the steps' own, giac is not run: y''+4y=sin(2x)+x² 7.7 s, y''+y=0 1.2 s (5.1), ilaplace((2s+3)/(s²+2s+5)) 6.6 s (10.8), laplace(t·cos 2t) 9.2 s (19). **giac:** `laplace` takes a sum term by term (sinh(2t)−2e^t was "Bad Argument Value", in the original too). **Faster:** a curve of the kind x³+y³=6xy moves in 0.8 s (2.1), x²y−y³=x+1 in 1.1 (2.9), sin(xy)=1/2 in 6 to 7 (11): the cells stay fixed to the plane and the values at their corners are kept (9 KB of the heap; `settle_cells` in `src/focus_graph.cc`), but zooming them takes 0.3 to 0.4 s longer. A sum giac cannot have a closed form for is seen from its term (`nosum`): n/(n³+1) 10.5 s (18), its steps 7.4 (24); 1/(n√(n+1)) 12 (16), its steps 7.6 (16). 21 KB. Released as `speed-1.1` |
| 55 | Room, at the same speed: the steps of inverse functions, of systems of inequalities and of systems that are not linear written with the short helpers (`src/steps_inv.inc`, `steps_iq.inc`, `steps_nl.inc`). 1,422 such problems and the 1,344 of the step corpus: no answer or step text changed. In giac, functions that were copies of each other are one now: 27 conversion commands (`conv_args` in `ksubst.cc`), the mode setters, stddev and variance, row and col, hex, oct and bin, sinh, cosh and tanh, the expansions and solutions of sine and cosine, `ratnormal` and its recursive twin; 1,426 inputs to them answer as before. Ten commands that repeat another one are out, and `rem`, `quo` and `canonical_form` ([pruning.md](pruning.md)). **Answers:** a division of polynomials typed gives quotient and remainder at once, x²+2x+4+9/(x−2) for (x³+1)/(x−2), where it was the fraction itself until the last step (`steps_is_division` in `src/steps.cc`, up to 11 degrees apart); F4 shows its remainder alone (9), then the single fraction. **Analyze** starts with the vertex form of a quadratic and its vertex, completing the square as its work (`steps_vertex` in `src/steps.cc`) |
| 56 | **The inverse of a function** (`invf`, `src/steps_inv.inc`) for more kinds of problems, each with its steps: on a part of f (`invf(x^2-4x,x>=2)`, or the second box of the form: x≥2, 0≤x≤3, sin x on −π/2≤x≤π/2), eˣ−e⁻ˣ, sinh, cosh, tanh, 4ˣ+2ˣ, x+√x, x+√(x²+1), ln(x)+ln(x+1), x^(3/2), (x³+2)⁵, x⁴−2x² for x≥1. The domain on a part comes from f's values at its ends (`iv_range`). "Not one-to-one" is said only where two x of the same value were found, with them when they are easy (x+1/x: f(−2) = f(−1/2)); a gap in the part is said. The step "take e to the power" read y+2=eˣ=0 in build 54 and 55. Checked: 3,000 random functions and 1,200 on a part against the functions (`invtest.py`), none wrong. Takes 13.8 KB |
| 57 | **One Bezout:** `egcd` takes whole numbers too, `iegcd` is out: egcd(12,18) gives 12(−1)+18(1)=6 (it said 12(1)+18(0)=12). Seven names that repeat another command are out ([pruning.md](pruning.md)); Solve takes the place of Roots in the Polynomials menu, Power left the Matrices menu (the ^ key). `sort` is in the command search. 1.6 KB of room |
| 58 | **2nd clear drops the function in the header and keeps the expression** (`focus_fn_drop` in `src/focus.cc`): analyze(x²−4x) is x²−4x again, from anywhere in the line, also after an analysis or from the history. It keeps the expression alone, without the letter or the point; a function of several numbers (gcd) keeps them all. The status bar names the key, except beside a very long name. In any other line 2nd clear erases it, as clear does |
| 59 | **142 KB of room**, no screen or answer changed: the link step (`tools/dev/share.py`) shares runs with number routines in them and shorter ones, goes over its own result once more, gives stack frames of one size one entry, and picks short jumps last. The list of functions left alone is that of build 52 again (`tools/dev/hot.txt`, 460). Medians against build 58: answers 2.3% slower, steps 1.8%, analyses 2.7%; graphs 1% at most, keys 1 to 5 ms |
| 60 | **`fsolve` without a start** finds the roots of polynomials with whole or fractional coefficients, and of equations that lead to one (ln(x)=1, sin(x)=1/2): it said "could not be solved", in the original too (`_realroot` was given arguments `_proot` refuses). Each root once and in order, also (x−2)³=0; "no real solution" where there is none (`fsolve_roots` in `ksolve.cc`). **`solve` and `csolve` in decimals** end with Newton steps (`root_steps` in `kvecteur.cc`): x⁶−3x+1=0 gave 0.333788 for 0.333794. Analyze takes its points from them: 22 of 1,000 reports changed in the last digits, the 15 worked out exactly all right now (an inflection of atan(x)−1/(x−9) at 4.4253, not 4.42538). 1,600 random equations with known roots: none wrong (`fsolvetest.py`) |
| 61 | **One "Divide"** (`iquorem`) takes the place of Remainder and Quotient in the Integers menu and the command search: 17=5·3+2. Polynomials in it are the fraction typed, with its steps and forms (`typed_divide`, `divide_call` in `src/answer.cc`). `iquo` and `irem` still work when typed, for a number to calculate on with: Σ irem(k,3). **`irem` and `iquo` of two negative numbers** are right: −17 by −5 gave the remainder −7, in the original too (`irem_coeffs` in `kusual.cc`). 1,500 random pairs: none wrong (`divtest.py`) |
| 62 | **`fsolve` finds roots where the curve only touches the axis** (`touching_root`): cos x=1 from 0 to 20 has its four, not one; e^x=x+1 gives 0, not 1.9e−8. `x,0,3` are bounds, as `x=0..3` is (it gave −1.41421 for x²=2, or an error); a polynomial between bounds has all its roots; answers with bounds or a start have their "x=", and "no solution found there" in place of `[]` and `undefined`. **Differential equations:** the constant is chosen so that the answer is short: y=√(C1+x²), not √(x²−2·C1), y=1/√(C1·e^(2x)+1), y=√(C1·e^(−4x)−1) (`de_pair` in `src/steps_de.inc`). **Inverses** of 100(1/2)^(x/5) and its kind: −5·ln(x/100)/ln 2, without the ln of a fifth power (`iv_undo`). `propfrac(17/5)` no longer reads past a list. Random equations: 600 between bounds, 960 differential, none wrong |
| 63 | **Two forms more on F4:** "as one cosine" (sin x+cos x = √2·cos(x−π/4), `FORM_TCOL`; in Radians, not with letters as factors) and "logs split" (ln(x²y) = 2·ln\|x\|+ln y, `FORM_LOGS`). With them `tlin`, `tcollect`, `texpand`, `trigsin`, `trigcos` and `trigtan` are out: typed, they say "Type the expression alone, then press F4". **A command taken out is no longer read as a product:** `texpand(sin(2x))` gave t·sin(2x) and `ifactors(12)` i times 12 without a warning, wrong since each one left (`gone_command` in `src/tiinput_glue.cc`; a new cut whose letters end in another command goes into its list). 635 forms of 360 random expressions against the expression: none wrong (`formtest.py`) |
| 64 | **Bezout takes a third entry:** egcd(48,18,12) gives 48(1)+18(−2)=12, or "no solution: the gcd is 6" (`bezout_call` in `src/answer.cc`); `abcuv` and `iabcuv` are out and say so when typed. **Four wrong answers fixed, all in the original too:** two negative numbers (−2 and −841 for 7 gave an equation that is not true; the gcd of −2 and −3 was −1), a large negative second number, polynomials in another letter than x (t²−1 and t−2 gave the gcd t−2), a polynomial and 0 (gcd 0). u is the smallest one. 2,400 random problems: none wrong (`divtest.py`) |
| 65 | From the user's test of build 64. **What is typed after a comma stays in the line:** fsolve(cos(x)=1,x=0..20) went into the small text of the header; now the header is the name alone, and an empty box says what to type (`fn_line` in `src/focus.cc`). A plain letter with the caret elsewhere is still in the header ("Solve for x"), so are a system's letters. **"F4 forms" under an answer that has other forms:** they are worked out while the calculator waits (`console_forms_warm` in `src/main.cc`), so the hint comes 0.2 to 4 s after the answer and F4 has them ready; a key stops the work (six problems, 14 moments each: no key lost, 0.3 s at most to its screen, once 0.6 s; `formkeys.py`). **2nd clear:** its hint shows beside long names too, and it takes the function out of an analysis in one press, not two. **Up on the first line of the command search** stays there. **"Paste the answer" and "Paste the problem"** at the top of the answer's list (`▶`, more), so its other entries are two numbers further: the expression alone on the line, without factor( or the integral around it (`paste_expression` in `src/console.cc`) |
| 66 | Two kinds of wrong answers. **F4 on a matrix, a vector or a list of answers** gives decimals only: "long division" of [[x²−1,2],[3,4]] was `poly1[...]`, "factored" of x²−1, x+1 lost an entry, and "one fraction" of solutions only added brackets (`form_compute` in `src/answer.cc`). **`fsolve` between bounds finds roots at the edge of the domain:** √(x−2)=0 from 1 to 3, √(4−x²)=0, acos x=0 said "no solution found there" (`domain_edge`, `from_edge` in `ksolve.cc`); not where the expression does not exist, as x·ln x at 0. Also a root on a bound itself (sin x=0 from 0 to π gives π too), and 0/√(−1) is no root. The search starts at the edge, up to 1 s longer where there is one. 12,800 random equations, 3,200 of them with an edge or a root on a bound: none wrong (`fsolvetest.py`). On the calculator, nan−nan is 0: test for a number by comparisons (`is_num`) |
| 67 | The five worst finds of a scan of build 66. **"Ans" put in by a menu function gives way to what is typed next:** Derivative then x^3 gave 0 (the derivative of Ans·x³); enter or an operator keeps it (`ans_drop` in `src/console.cc`). **Inequalities are checked by values** between their bounds and at them, without sines (`checked_solve` in `src/answer.cc`); with a root, a logarithm or powers they are cut at the zeros and the edges of the domain and decided piece by piece, giac's own are not asked: √(x²−2x−1)≥0 took the gap in (19 s, now 3 s), ln x−ln(x−1)<1 had x<0, 4^x−3·2^x<−2 had no solution (41 s, now 1.3 s), \|x−2\|+\|x−5\|=3 had only 2 and 5. Others cost 0.2 to 0.4 s more. 2,800 random ones: none wrong (`ineqtest.py`). **Integrals:** ∫(x+1)³/x was (x+1)⁴/(4·[1,−1]) (`linsub`), and those across the zero of a cube root were complex (`real_ftc`), as ∫1/(x−2)^(2/3) from 0 to 4. **Differential equations:** dy/dt=2y, dT/dt=−k(T−20) and dy/dx inside `desolve` (`leibniz`); y'=−k(y−20) took k for the variable (`de_variable`); equations with letters have steps (`de_letters`) |
| 68 | The rest of that scan. **Improper integrals with letters** (`letters_integral`): ∫e^(−st) from 0 to ∞ is 1/s "for s > 0", it said "diverges"; integrals that diverge and had a value say so (`hidden_pole`). **Laplace** of pieces, `Heaviside` (typed again), \|sin t\| and roots of t, with steps (`steps_lp.inc`); 600 random ones against numeric integrals: none wrong (`laptest.py`). **Differential equations:** x²y''+xy'−y=0 (Cauchy-Euler) and orders 3 to 6 with steps; linear ones with sines by the steps' own integrals, without `simplify` (y'+tan(x)·y=sec(x): over 90 s, now 6 s). **Analyze:** ends of the domain at roots (√(x²−3) starts at −√3, closed), sums of absolute values by pieces. **`fsolve` on the calculator** took poles of tan for roots and lost roots near them (tan x=x from 0 to 5 has 4.49341): a root is now told from a pole inside its own bracket (`bisection_solver_sr`). An equation with a tangent and two angles, one shifted, went on forever; now its roots in decimals in 4 to 8 s (`endless_trig`). Also: series with sin n against a p-series, conj/re/im in equations, systems in 1/x and 1/y, 1000! by its first digits, limits of logarithms at irrational points (ln(x²−2) at −√2 was ∞), the right steps for √(x²−2x+1)=x−1, plain words for errors. |
| 69 | Released as `speed-1.2`. The end of the list, and a cleanup ([pruning.md](pruning.md)). **Integrals with a letter in the root:** ∫√(k−ax²) is an arcsine "for a > 0", it was a logarithm of √(−a), not real there (`letter_arcsine` in `src/answer.cc`); ∫√(a²−x²) from 0 to a is πa²/4 "for a > 0" in 18 s, it took over 90 (`letters_integral`). **∫√(x²+2√2·x+2)** is that of \|x+√2\|, it lost the absolute value and was wrong left of −√2 (`square_roots`). **z·z̄=4** says "every z with \|z\|=2" (`conj_solve`). **Analyze of piecewise functions:** with sines in Degrees too; a piece like x/2, its slope no whole number, was missing from "Increasing" in every build before (`real` in `src/analyze.cc`), and "even" or "odd" is now tried beyond each join (x² up to 5, then 25, was called even). Random ones against a scan: 450 in Radians and 401 in Degrees, none wrong (`pwan.py`, `pwdeg.py`). 6 KB. Answers take as long as before (median of 40), 2% more in total. |
| 70 | Speed of the screens, and one fix. **History:** whether an entry has steps (up to 0.13 s of giac's parser) is found out when idle, not at each key (`focus_peek_warm` in `src/focus.cc`): the slowest move up 310 → 175 ms, down 240 → 155. **Probability:** the area is shaded a run per row, the curve kept while only a bound or the region changes, the normal's and t's worked out for one half (`pcurve`, `paint_plot` in `src/focus_stats.cc`): opening 595 → 455 ms, another bound 565-605 → 305-355; the inverse stops when no float is left between its bounds (`p_inv`): 1,490 → 865 ms at first. 158 screens of these pages as in build 69. **Analyze, the long page:** the selected intercepts and extrema have their labels in the accent color, as the other rows (`unnamed` in `src/focus_steps.cc`). The steps' 120 problems are photographed once the page is done: the check failed on "Working out the steps" (`stepsession.py`). 0.7 KB. |
| 71 | **Menus right after opening:** laid out ahead sooner (one that is not takes 0.42 s to open, else 0.18): Algebra during the start screen, the others every 40 ms instead of 0.32 s and before the history's older entries (`focus_warm`, `warm_menu` in `src/focus_menu.cc`, `getkey` in `src/k_csdk.c`). After launch, Algebra is ready at 1.6 s (2.9) and all five at 2.9 (3.6-4.6) with a short history; at 2.6 (7.3-8.3) and 3.2 (9-10) with a long one. **A quick press was lost** while an older history entry was measured (up to 0.13 s): the keys are read between its two formulas too (`entry_size` in `src/focus.cc`). The steps' and the analyses' sessions wait until FlowCE reads keys again (`stepsession.py`, `anasession.py`): they pressed the second enter during the calculation. Presses lost in 240 problems: 0, 1 in build 69. 16 bytes. |
| 72 | **ALPHA menus** (`menus` in `src/console.cc`): misc is Probability (n!, rand, randint, binomial), program is Define (f(x):=, and, or), colors is out; `hex` and `bin` are in All commands now, `:` and `white` only typed. **A check for floats that lose their high byte** (`tools/dev/v15_loadcheck.py`, 5 s of each build, which it refuses): it finds pcurve's fault of build 70 and found one more, in the test of a sum's terms (`steady` in `src/answer.cc`); 12 sums answer as before, in the same time. 0.4 KB back. |
| 73 | **Slow answers:** `sum(sin(1/n)/n,n,1,inf)` 56 to 3.9 s, `sum(atan(1/n)/n,n,1,inf)` 40 to 19 s: a term that is no c·s^k by its values at 1, 2, 3 is not looked for among the known series (`gratio` in `src/steps.cc`; giac simplified the quotient of two sines). `integrate(1/sqrt(a^2-x^2),x,0,a)` 17 to 12 s, with the root above 18 to 13 s, `integrate(x*e^(-a*x),x,0,inf)` 3.6 to 2.8 s: the test for c/x^p is only made up to infinity and with one letter (`letters_integral` in `src/answer.cc`). `steps_input` in `src/focus.cc`: a table of the answers in words that have steps. The reference is build 72 from here on. |
| 74 | **Algebra, Applications:** "Complete the square" (`canonical_form`, typed again) and "Line through two points" (new, `lineeq([1,2],[3,4])`, `ln_` in `src/steps.cc`), both with steps; `makelist` is out ([pruning.md](pruning.md)). **Slow ones:** `cos(x/2)<cos(x)` 15.1 to 4.3 s, a difference of two sines or cosines solved as a product (`trig_inequality` in `src/answer.cc`); `integrate(1/sqrt(a^2-x^2),x,0,a)` 11.8 to 3.2 s and with the root above 13.0 to 4.4 s, the root of 4a² read off (`sqrt_of_square` in giac's `kintg.cc`); `sum(atan(1/n)/n,n,1,inf)` 20.3 to 12.0 s, only a quotient is compared with c/(n+b)^p (`zexact`); analyze of ∫(2x−3)/((2x²+3)(x−2)) over 2 minutes to 48 s, its f'' from the simplified f', and no exact zeros looked for with ln and atan together (`noexact`); steps of 1/(x⁴+1) 66.9 to 62.8 s, the sign of a quadratic without roots by its discriminant (`quadratic_sign` in `kalg_ext.cc`). New: `chainprof.py`, a profile as a call tree. 2.4 KB. |
| 75 | **Second order differential equations:** those with numbers had steps already (since the four packs); new are two kinds. **Letters** as coefficients (`dn_root`, `de_sign`): y''+w²y=0 is C1·cos(wt)+C2·sin(wt), y''+ky=0 the same with √k "for k > 0", it was powers of e with √(−k); also m·y''+k·y=0, y''−(a+b)y'+ab·y=0, x²y''+xy'−n²y=0. **Without y or without x** (`d2_red`: u=y', two equations of the first order): y''=2yy', y·y''=y'² and y''=2y³ with values "could not be solved" before, y''=y'² with y(0)=0, y'(0)=1 was −ln(x−1)+πi, now −ln(1−x). Times: y''+w²y=0 7.3 to 2.0 s, y''+y'+y=0 16.9 to 12.3, y''+3y'+2y=eˣ 8.5 to 7.5. `de2chk.py` puts some 390 answers back into their equations: none wrong; 150 equations with numbers have the same answers and steps as in build 74. 6.4 KB. |
| 76 | **`and`/`or` of a sine with something else** (`mixed_solve`): sin(x)>0 or x>1 is x>0, 2kπ<x<2kπ+π for k ≤ −1; sin(x)=0 and x>1, tan(x)>1 and x<1, 0<sin(x)<x too, all as typed or "could not be solved" before, 1 to 6 s now. The line is cut at every bound, two turns past the outermost, and each piece judged by the conditions' own solutions; pieces that repeat are written once with k. `mixchk.py` compares random ones with the condition at some 3,600 values: 900, none wrong, 5 without an answer (more than 9 pieces). 12.8 KB. **Step titles that were cut off** on the page with all steps ("Put in and divided by it: the characteristic equat"): 34 of 575 were wider than its 274 px, shortened. `titles.py` measures them all; `labels.py` read widths wrongly since build 50 and is right again. |
| 77 | Released as `speed-1.3`. **Steps for `and`/`or` conditions** (`joined_steps`): each condition solved, then "or: where at least one holds" or "and: where all of them hold"; 1<2x+1<5 as one, the same to all three parts. x²<4 or x>1: first screen 2.5 s. **Inequalities of degree 2 with a letter** (`quad_cases`): a·x²+x>1, x²>a, x²+bx+1>0 by cases of the letter, as typed before; `casechk.py`: 750 random ones, none wrong. **Steps of 1/(x⁴+1) and its kind:** first screen 42.9 to 30.0 s, all ready 62.8 to 49.4: x⁴+px²+q is split without giac (`biquad`), and a line too wide for the page is no longer measured at sizes it cannot use (`ui_math_fit`). 21.0 KB. |
| 78 | **Steps for inequalities with a letter** (`letter_steps`): a·x>1 divided by a where it is positive, negative and 0; a·x²+x>1 by the discriminant, the zeros and the way it opens; first screen 0.6 and 3.3 s. **Wrong answers:** (x+a)²>0 was "true", is x≠−a (`edge_lost`); a(x−1)²>0 said 1<x<1 for a<0, is "no solution". `casechk.py` now reads the steps too (their zeros and discriminant put in): 750 random ones, all with steps, none wrong. **Differential equations:** steps for y''+by'+cy=0 with the sign of b²−4c open, "for b^2-4c > 0"; y'=2−y² and its kind (zeros with roots) solved for y, so y''=−2yy' with values too: 80 random ones against Runge-Kutta, none wrong. `sum(atan(1/n)/n,n,1,inf)` 13.0 to 10.6 s. The Coal theme's grays a step darker. 6.6 KB. |
| 79 | **A greeting on the Coal theme's start screen** (`greet` in `src/focus_menu.cc`): Clawd pops up behind the name, waves, says hi, blinks and leaves with it; the start takes no longer. Coal's orange is Clawd's own (215, 119, 87). **Integrals:** fractions in cos x with a root past 1 (`cos_split`): ∫1/(cos x(cos x−2)) from 0 to 1 47.0 to 10.5 s, without bounds 25.8 to 4.7, ∫1/(cos x−2) from 0 to 1 23.4 to 7.5; products of sines, cosines and tangents of several angles (`many_angles`): sec(4x+3)·tan(x−1) did not end, tan(x)·sin(4x) had no formula, sin(x)/tan(5x) had 34-digit numbers. `angchk.py`: 750 random ones by their slope: 699 right, none wrong, 51 without an answer. **y''=−1/y²** solved as a relation, with steps; with y(0)=1, y'(0)=2 it did not end. 11.6 KB. |
| 80 | **Steps for integrals of two or three angles** (`angles` in `src/steps.cc`, the sum from `many_angles`): sec(4x+3)·tan(x−1), sin(x)/tan(5x), 1/(cos x·cos(x+1)), with bounds too; they offered steps and showed none. `angchk.py` checks the shown sum by number: 160 of 300 random ones have it, none wrong. **y''=k/y³** solved for y, with steps, with values or without (then for y > 0 and "also with a minus sign"): 60 random ones against Runge-Kutta, none wrong. **Steps of 1/(x²+a²)²** and what leads to it (`sqtwo`: x = a·tan t written down, not searched for): 1/(x²+3)² 10.0 to 6.1 s, x²/(x²+x+1)² 37.5 to 33.1, (x³+x)/(x²−2x+5)² 34.4 to 32.7. Tried and left out: for (ax+b)/(x²+bx+c) straight to splitting the numerator, 1/(x⁴+1) 0.8 s sooner, three others 0.4 to 1.1 s later. 4.4 KB. |

### Things that went wrong, and why

- **Builds 10 to 13 gave wrong integrals of |f| across a sign change** (∫₋₁² |x²−1| dx was 0): a cache took assumptions on x with equal intervals for the same. Build 12 broke functions of `i`: the compiler dropped a call. No comparison had such inputs; [known.txt](../tools/hostgiac/known.txt) has them now.
- **The compiler's inline float comparisons** are wrong somewhere: x·sin x had one critical number instead of five, in the original too. The faulty instructions were not found; calls (`src/fcmp.c`) are right and smaller.
- **Converting a float between −2²⁴ and −2²³ to an integer** is wrong on the CE: sin, cos and tan graphs were wrong from −25.1 to −12.6.
- **A graph of a piecewise function could crash** up to build 32: a false condition (`O_IF`) ran on into `O_WAVE`.
- **Enter on an empty "Set time"** set the clock to 00:00 up to build 43.

### Decisions that may look odd

**Answers**
- cos(x)=2 has no solution; `csolve` gives the complex ones.
- A variable that holds a value is still the unknown of an equation or integral.
- An infinite sum's decimal value comes from Levin's u transform in whole numbers (`zdecimal` in `src/steps.cc`), because the calculator's floats have 7 digits. Two estimates must agree to 6 digits, or only the test is shown.
- `cases(f1,c1,...)` and `combfg(...)` are names of our own: giac puts a piece's condition first and has another `combine`.
- `(-)` types a subscript only after a, b, c, s, u, S and T. `5?` and `1°30′` are not read: no key types them.

**Steps and analyze**
- Euler's substitution is tried only where nothing else worked. Its definite integrals with more than two different roots end in decimals: giac's `simplify` never returned.
- Analyze does not call giac's `solve` when x is mixed with ln x, eˣ or arctan x: in 1,660 such equations it never gave an exact zero. `edgeroots` searches instead.
- The work of an analysis is written when it is opened: written with the report, it cost 0.3 to 4.6 s.
- Limits 0/0 at 0: L'Hôpital first, the Taylor series with F4; over x⁴ or more the series first, because four rounds of the rule fill pages.
- Quadratics are factored when whole numbers do it, the formula is on F4. This and the worked out A and B of partial fractions made such steps slower in build 37; build 45 got the time back (x²−5x+6=0: 1.8 s until ready, now 1.1).

**Interface**
- The arrows skip the places between a named function's hidden brackets, where delete left half a call.
- The selected cell of the data table is the only selection with a fill: a line was lost among the rows'.
- The root sign is drawn with lines, not the font's glyph: it fits any height. Small empty boxes are square, because round ones read as a 0.
- 9 and 10 px text is 6 to 12% longer since build 44: each hinted letter keeps 1 px after it.

**Size**
- Only the functions in `tools/dev/hot.txt` and their short helpers are inlined fully (`tools/dev/cold_ir.py`). Without the helpers it is 22 KB smaller and steps are 5% slower.
- Without the list of the 460 busiest functions, which stay unshared, 143 KB more would be free and answers, steps and analyses 34 to 37% slower (build 59). The tool expands its result back at each build and compares.
- The parser's tables keep only what a token can reach: 219 of 443 states, 115 of 203 rules.
- The line reader was first made equal to the old one, oddities included (over 1.1 million strings), then cut.

### How a build is checked

`check.py full` compares answers, steps, analyses, graphs, screens and long sessions with the reference build; the scripts are in [CLAUDE.md](../CLAUDE.md). State at build 49, against build 48:

- 655 of 655 known answers. Of the 1,448 PC answers none differs.
- 120 problems with steps and 120 analyses in long sessions: none stuck.
- Earlier, by separate tests: 466 differential equations put back in numerically, 1,200 random systems of inequalities at 7,300 points each, 960 results on random piecewise functions, 259,016 cursor moves.
- Graphs: at most 13 pixels a screen differ by a shade (rows between evaluated ones); along the edge of a shaded region up to 70, and an axis midway between two pixels can move by one.
- Not tried: a real calculator.

## Known limits

- A time can move by up to 20% from build to build without a cause in the change: `integrate(-6csc(5x)^2 e^(cot(5x)),x)` takes 5.0 to 6.0 s, and its neighbor with 4x the other way round.
- A spike narrower than 4 columns between smooth samples is not drawn until zoomed in.
- Zooming a parametric or polar graph shows a rough picture first, and the sharp one 0.2–0.3 s later than build 7 did.
- A few y-values in analyze went from exact to decimal.
- 138 KB of flash is free with the four packs (build 64). The float comparisons as shared functions (`src/fcmp.c`, `tools/dev/fcmp_ir.py`) freed 98 KB, shared machine code (`tools/dev/share.py`) far more, part of it spent on speed.
- A port to the TI-84 Evo was looked at and set aside (2026-12-26). The math engine alone is 1.83 MB there (Cortex-M33, `-Os`; `flowce-bench/evo/size.mk`), and the largest block of memory measured with the rEVOluTIon jailbreak is about 390 KB (`~/Projects/calcplex-port/docs`). It would have to run from flash; whether that can work was not settled.
- Tearing (a frame caught half drawn) cannot be judged in the emulator.

## Still slow

The slow problems and what is known about each: [remaining.md](remaining.md), Slow. Besides those: opening a parametric graph takes 2.8 s, the start 2.3 s with 8 entries (mostly the animation, kept by choice), a letter in the catalog search about 0.3 s, the graphs of tan(xy)=1 and sin(xy)=1/2 8.0 s and 7.9 s.

## Working on it

Build and test commands, emulator quirks and code pitfalls are in [CLAUDE.md](../CLAUDE.md).
