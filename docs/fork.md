# This fork and the original

Build 91 (release 1.5) against the original FlowCE 3.0, both measured on 2026-12-29: the code with `git diff`, the behaviour by running both. What is older says so.

| | Original | Forked at | Newer on `main` | Ours since |
|---|---|---|---|---|
| FlowCE | [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE) | `aa2c5cb` (2026-11-27, version 3.0) | nothing | 139 commits on `speed`, to build 91 |
| giac | [tommyb3ll/ti-ce-giac](https://github.com/tommyb3ll/ti-ce-giac) | `95bfe97` (the submodule of that commit) | nothing | 26 commits on `speed` |

Two branches of the original hold work we do not have: [Not merged](#not-merged).

## In short

- **Faster everywhere measured:** answers 3.1 times as fast in total, analyses 3.0, first steps 1.3 to 3.6, graphs 1.9 to 4, menus 2 to 3.
- **More right answers:** divergent integrals, trig equations and inequalities, limits, `ifactor`, letters in inequalities.
- **More steps:** of 1,336 problems, 1,282 have steps instead of 1,108.
- **Another look:** no filled blocks, steps one at a time, interval notation.
- **Smaller:** all four packs fit in one app; the original's did not with the toolchain used here. KhiCAS + Flow and the web installer are gone.
- **What the original does better:** [below](#where-the-original-is-better).

## How it was compared

- **Emulator:** the original without packs, ours with all four, built here with the same compiler (nightly) but each with its own makefile settings. An emulated TI-84 Plus CE of the older kind (parallel flash). Nothing here was timed on a real calculator.
- **PC:** both versions built for the PC, with all packs. Quicker, but it can differ from the calculator, so the answers in [the table](#answers) were run on the emulator.
- The original's own release builds were not run.

## Speed

Emulated seconds, or milliseconds until the calculator takes the next key.

| What | Original | Build 91 |
|---|---|---|
| 42 short problems, answers | 444.0 s | 83.0 s |
| 142 textbook problems, answers | 998.8 s | 377.9 s |
| 60 functions analyzed | 880.1 s | 294.7 s |
| All steps ready, 13 problems both finish (build 27) | 129.1 s | 64.2 s |
| Start, until the home page is still (2 entries, 34 entries) | 3.3 s, 3.8 s | 2.5 s, 2.5 s |

- Of 184 answers timed one by one, 180 are faster, 1.7 times as fast in the median case. Three take longer: the limit of ∫4/(4−x²) from 0 to t as t nears 2 (7.8 s instead of 6.7), `egcd(2^25,3)` (0.5 s instead of 0.4) and ∫e^(−x²) from 0 to 1 (2.15 s instead of 2.05). The totals are led by slow problems: 38 took over 10 s, now 3. The original was stopped at 90 s on two of them, so its total is too low.
- Build 49 took 10% less time for answers and 8% less for analyses, build 69 3% less for both. The time went into room (shared machine code, builds 53, 59, 87 and 89) and into checks of answers.

First steps screen, everyday problems:

| Problem | Original | Build 91 |
|---|---|---|
| ∫x·eˣ | 3.0 s | 1.9 s |
| ∫1/(x²−4) | 8.7 s | 2.5 s |
| x²−5x+6=0 | 2.4 s | 1.2 s |
| (x²·sin x)′ | 2.2 s | 1.7 s |
| lim sin(x)/x at 0 | 4.1 s | 2.3 s |

Graphs, 15 of them (the sum of all 15, and how many times as fast it is):

| Action | Faster by | Original | Build 91 |
|---|---|---|---|
| Open | 1.9 times | 39.2 s | 20.4 s |
| Move right | 3.0 | 23.1 s | 7.8 s |
| Zoom in | 2.0 | 27.3 s | 13.7 s |
| Trace on | 2.7 | 16.8 s | 6.2 s |
| Trace a step | 4.0 | 21.2 s | 5.3 s |

Parametric and polar graphs gain least on a zoom: 1.2 and 1.1 times. Opening the parametric one is slower than in the original: 2.9 s instead of 1.7.

Keys (busy time):

| Action | Original | Build 91 |
|---|---|---|
| Enter on `1+1`, short history | 205 ms | 155 ms |
| Enter with 34 entries | 360 ms | 185 ms |
| Open Algebra, Calculus, Trig, Symbols | 285, 425, 265, 240 ms | 140, 140, 130, 130 ms |
| Left or right in a line | 45 to 50 ms | 10 ms |
| Type a digit | 10 to 20 ms | 10 to 20 ms |

Typing itself is about the same.

**How:** the hot routines run from RAM (`src/ramcode.h`), giac copies and compares less, integrals with roots of quadratics have their own method, hopeless integrals are given up early, and history and menus are worked out while the calculator is idle. The whole story: [how.md](how.md); build by build: [speed.md](speed.md).

## Answers

Of 1,436 textbook problems, 63 give another answer, not counting decimals added to an exact one. About half are antiderivatives in another form, mostly shorter (two are longer, such as ∫√(2−x²)/x). The rest are "diverges" with the reason instead of "undefined", trig solutions that were missing, solutions that were none, Bezout and Divide as an equation, sums with their value, and integrals the original left unsolved.

These differ on the emulator:

| Typed | Original | Build 91 |
|---|---|---|
| `integrate(1/x^2,x,-1,inf)` | −1 | diverges |
| `integrate(1/(x^2-1),x,-inf,inf)` | 0 | diverges |
| `integrate(sin(x)/x,x,0,inf)` | not solved | π/2 |
| `integrate(exp(x)/(x^4+1),x)` | a wrong formula | left as it is |
| `limit(sqrt(x^4+x^2)/x,x,0)` | 1 | does not exist: −1 and 1 |
| `limit((sqrt(x+1)-sqrt(x))*sqrt(x)*atan(x),x,inf)` | −∞ | π/4 |
| `limit((x^3+x^2)^(1/3)-x,x,-inf)` | "does not exist", 58 s | 1/3, 1.1 s |
| `sin(x)<2` | no solution | all x |
| `sin(x)>1/2` | an error text | π/6 < x < 5π/6 |
| `sin(x)*cos(x)=1/4` | 2 solutions of 4 | all 4 |
| `cot(x)=1` | π/4 | π/4, 5π/4 |
| `x^(1/3)=-2` | no solution | −8 |
| `x^(2/3)=4` | 8 | −8, 8 |
| `ifactor(30)` | 30 | 2·3·5 |
| `ifactor(1234567890)` | 137174210·3² | 2·3²·5·3607·3803 |
| `x+a<3` | 3>(x+a) | x<3−a |
| `a*x>1` | (a·x)>1 | the cases a>0 and a<0 |
| `5-+3` | garbage | 2 |
| `sqrt(x^2-2x-1)>=0` | includes the gap between | x≤1−√2, x≥1+√2 |
| `ln(x)-ln(x-1)<1` | x<0 too | x>e/(e−1) |
| `4^x-3*2^x<-2` | no solution | 0<x<1 |
| `integrate((x+1)^3/x,x)` | (x+1)⁴/(4·[1,−1]) | x³/3+3x²/2+3x+ln\|x\| |
| `fsolve(cos(x)=1,x=0..20)` | 0 | all 4 |
| `laplace(abs(sin(t)),t,s)` | 0 | (1+e^(−πs))/((s²+1)(1−e^(−πs))) |
| `irem(-17,-5)` | −7 | 3 |
| `sum(1/n^2,n,1,inf)` | converges | π²/6 |

Other bugs of the original, found by an audit of build 13 and fixed here (the audit is in git: `git show 7de408b:docs/audit.md`):

- **Data:** a session that no longer fit was deleted; a session over about 8 KB could open empty with RAM nearly full; "Save as" replaced a session of the same name; each calculation overwrote the calculator's own Y2.
- **Crashes:** steps for the derivative of asin, acos or atan in degree mode ended at "RAM Cleared"; some integrals filled the memory.
- **Degree mode:** most integrals were wrong, and graphs and analyses stayed in radians.

## Steps

| Problems (PC) | Count | Original has steps | Build 91 |
|---|---|---|---|
| Textbook set | 685 | 639 | 680 |
| Rational functions | 266 | 235 | 266 |
| Algebraic functions | 236 | 109 | 187 |
| Trig | 114 | 104 | 114 |
| Roots | 35 | 21 | 35 |
| Together | 1,336 | 1,108 | 1,282 |

- Counted with `stepcount.py`. 31 problems came to the textbook set since release 1.2, most of them for steps added since then; on the 1,305 of that release it is 1,106 and 1,251, as in build 69.
- Each problem is counted once. Up to build 68 this table had 1,344 (979 and 1,128 with steps): 39 were in it twice, and 162 lines in the test files' own notation were not read, so they counted as without steps in both.
- New: Euler's substitutions, reduction formulas for secⁿ and cscⁿ, power sums, telescoping sums, trig inequalities, |f|, letters that hold a value, degree mode, differential equations (also Cauchy-Euler, orders 3 to 6, and systems), matrices (row reduction, determinants, inverses, eigenvectors), curl, divergence and critical points of two letters, Laplace transforms of pieces too, inverses of functions, systems that are not linear.
- The one that lost its steps, ∫√(1−x)/(x+1) from 2 to 3, is not real there.
- The original crashes on three of the algebraic problems, on the PC. That was not tried on the emulator.
- Steps are shown one at a time, the full page is on F5.

## Analyses

Build 27: 1,000 generated functions on the PC: 232 rows list more points than the original's, one lists fewer. An independent scan found no zero missing in ours, but it is too coarse to see one right beside a pole, like that one ([below](#where-the-original-is-better)). 998 of the 1,000 reports read differently, because of the new names and interval notation.

## Interface

- **Look:** one thing on a screen, thin lines instead of filled blocks, centered answers. The menus and most of their items are the same.
- **Themes:** twelve instead of nine (Coal, Clean, Clean dark).
- **Functions** without a symbol say what to type in each box.
- **`<` and `>`** are on the symbols card.
- **Interval notation** under the answer of an inequality, and in analyses.
- **F4 forms** under an answer that has other forms; 2nd clear drops the function in the header; an answer or problem can be pasted alone.
- **Command list** (build 27) without packs: 169 entries instead of 179. Gone are 18 commands of packs that are not in the app, and `debug`; new are `apply`, `binomial`, `makelist`, `max`, `min`, `product`, `randint`, `range`, `round`.

## Behaviour that differs on purpose

- cos(x)=2 answers "no solution" (was ±1.31696i); `csolve` still gives complex solutions.
- With 5 stored in x, x²=4 is solved for x, which keeps its 5.
- Graphs and analyses follow degree mode.
- A graph pans by 8 pixels, not 9.
- The commands listed in [pruning.md](pruning.md) are plain names.

## Size

| | Original | Ours |
|---|---|---|
| All four packs | 3,092,167 B: does not fit | 2,764,039 B: fits, 54 KB free (the default, build 91) |
| Statistics and differential equations (the original's release set) | 2,846,199 B: 28 KB too big | not built |
| No packs | not recorded | 2,643,559 B: 174 KB free (build 27) |

The limit is 2,818,045 B (43 pages). The original was built with the v15 toolchain, ours with the nightly one, so part of the difference is the compiler. 

The room comes from sharing repeated machine code (`tools/dev/share.py`), float comparisons as calls (`src/fcmp.c`) and the pruning.

## Code

| | Files | Lines added | Lines removed |
|---|---|---|---|
| FlowCE, all | 595 | 42,632 | 28,350 |
| of these, new files (the bench: 146) | 232 | 26,552 | |
| of these, deleted files | 253 | | 14,298 |
| giac, all | 69 | 3,069 | 29,395 |
| of these, deleted files | 38 | | 28,621 |

What was removed and why: [pruning.md](pruning.md).

The lines in the next table are build 27's:

| File | Main changes |
|---|---|
| `src/answer.cc` (+1,118 −250) | trig equations over whole periods, trig and letter inequalities, poles and divergent integrals, one-sided limits, letters that hold a value, degree mode, interval notation |
| `src/steps.cc` (+804 −111), `steps_text.h` | hopeless substitutions rejected early, failures remembered, the new methods above |
| `src/focus_steps.cc` (+587 −160) | steps one at a time; the long page moves its pixels |
| `src/analyze.cc` (+547 −79) | zeros remembered, a search near the domain's edges, periods, degrees |
| `src/focus_graph.cc` (+934 −334) | smooth parts interpolated, points reused on a pan, empty blocks of implicit curves skipped, sin(xy)=1/2 by level lines |
| `src/focus.cc`, `focus_menu.cc`, `ui_gfx.c`, `mathinput.cc` | the look, the cursor from noted places, forms |
| `src/console.cc` (−1,788), `menufr.cc` (−1,198), `main.cc` (−924), `file.cc` (−454), `textGUI.cc` (−622) | KhiCAS's screens removed; sessions kept when memory is short |
| `src/ramcode.c`, `src/fcmp.c` (new) | division and shifts from RAM; float comparisons as calls |
| `tools/dev/share.py`, `fcmp_ir.py`, `v15_flagcheck.py`, `hot.txt` (new) | the link step: shared code, a check for a compiler fault |
| `tools/hostgiac/known.txt`, `intervals.txt`, `nosteps.txt` (new) | test inputs |
| giac `kintg.cc` (+582 −46) | roots of quadratics, early proofs that there is no formula |
| giac `kgen.cc`, `gen.h`, `poly.h` | cheaper copies and comparisons |
| giac `ksym2poly.cc`, `kvecteur.cc`, `kalg_ext.cc`, `kseries.cc`, `kusual.cc`, `kmoyal.cc`, `input_parser.cc` | polynomial roots, remembered signs, wrong answers and crashes |
| giac `kreader.cc` (new) | cuts the typed line into signs, words and numbers in place of the generated `input_lexer.cc` (build 42) |
| giac `static_lexer.h`, `static_lexer_.h` | typed commands left out |

## Where the original is better

- **Three slower answers:** under [Speed](#speed), 0.1 to 1.2 s. **Opening a parametric graph** takes 1.2 s longer.
- **One slower steps page:** ∫x²·e^(−x³) from 0 to ∞ has all its steps after 7.6 s (build 29) instead of 4.8 s. It has been so since build 14 at the latest.
- **KhiCAS + Flow**, French, and installing from a web page exist only there.

Wrong in the original, right here since build 29: `csolve(x^5-x=0,x)` gives only x=0, and `solve(z^2-1=0)` without `,z` says "no solution".

## Not merged

| Branch of the original | What it brings | Merging it here |
|---|---|---|
| `pr7` (`ee725c0`, 2026-12-01), a contribution not in its `main` | steps for complex zeros, arithmetic with i, long and synthetic division, completing the square; a fix for the `csolve` bug above | conflicts in 12 files, among them `answer.cc`, `steps.cc`, `focus_steps.cc` |
| `bioche` (`3fc6677`, 2026-10-08) | the substitution t = tan(v): ∫1/(1+sin²x) in 10 s instead of 49 s by its own notes | conflicts in `answer.cc`; ours takes 8.6 s already |

Neither was built or run; what they bring is from their commits. giac's branch `tice-fixes` shows four commits that `speed` lacks (`fc694eb`, `52c3fee`, `d3741ea`, `8e1c140`), but their changes are already in under other commits.

## Compare again, merge

    git fetch upstream; git log --oneline speed..upstream/main
    git diff --stat aa2c5cb speed
    git -C src/giac fetch upstream; git -C src/giac log --oneline speed..upstream/main
    git -C src/giac diff --stat 95bfe97 speed

The original to run: `flowce-bench/host/bin/hostgiac-orig` on the PC, the state `base` on the emulator (`bench.sh`, `graphbench.py`, `uilat.py`).

To merge a newer original: expect conflicts in the files the pruning cut most (`console.cc`, `main.cc`, `menufr.cc`, `focus.cc`, `file.cc`). A file deleted here stays deleted. In giac, dead `#ifdef` blocks were left in so that merges stay easy.
