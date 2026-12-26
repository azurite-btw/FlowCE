# This fork and the original

Build 27 (`0e43b62`) against the original FlowCE 3.0, compared on 2026-12-25; the tables under Speed were measured again with build 49, those under Steps with build 44: the code with `git diff`, the behaviour by running both.

| | Original | Forked at | Newer on `main` | Ours since |
|---|---|---|---|---|
| FlowCE | [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE) | `aa2c5cb` (2026-11-27, version 3.0) | nothing | 39 commits on `speed`, to build 49 |
| giac | [tommyb3ll/ti-ce-giac](https://github.com/tommyb3ll/ti-ce-giac) | `95bfe97` (the submodule of that commit) | nothing | 14 commits on `speed` |

Two branches of the original hold work we do not have: [Not merged](#not-merged).

## In short

- **Faster everywhere measured:** answers 3.5 times as fast in total, analyses 3.3, steps about 2, graphs 2 to 3.4, menus 2 to 3.
- **More right answers:** divergent integrals, trig equations and inequalities, limits, `ifactor`, letters in inequalities.
- **More steps:** of 1,344 problems, 1,128 have steps instead of 979.
- **Another look:** no filled blocks, steps one at a time, interval notation.
- **Smaller:** all four packs fit in one app; the original's did not with the toolchain used here. KhiCAS + Flow and the web installer are gone.
- **What the original does better:** [below](#where-the-original-is-better).

## How it was compared

- **Emulator:** both apps without packs, built here with the same compiler (nightly) but each with its own makefile settings. An emulated TI-84 Plus CE of the older kind (parallel flash). Nothing here was timed on a real calculator.
- **PC:** both versions built for the PC, with all packs. Quicker, but it can differ from the calculator, so the answers in [the table](#answers) were run on the emulator.
- The original's own release builds were not run.

## Speed

Emulated seconds, or milliseconds until the calculator takes the next key.

| What | Original | Build 49 |
|---|---|---|
| 42 short problems, answers | 444.0 s | 76.9 s |
| 142 textbook problems, answers | 998.8 s | 338.8 s |
| 60 functions analyzed | 882.2 s | 271.1 s |
| All steps ready, 13 problems both finish (build 27) | 129.1 s | 64.2 s |
| Start, until the home page is still (empty, with 8 entries) | 3.4 s, 3.4 s | 1.3 s, 2.3 s (build 27) |

- Of 183 answers timed one by one, 178 are faster, 1.8 times as fast in the median case. The two that take clearly longer: the Taylor series of sin x (3.8 s instead of 3.5) and the limit of ∫4/(4−x²) from 0 to t as t nears 2 (7.4 s instead of 6.7). The totals are led by slow problems: 38 took over 10 s, now 2. The original was stopped at 90 s on two of them, so its total is too low.

First steps screen, everyday problems:

| Problem | Original | Build 49 |
|---|---|---|
| ∫x·eˣ | 3.0 s | 1.6 s |
| ∫1/(x²−4) | 8.7 s | 2.3 s |
| x²−5x+6=0 | 2.4 s | 1.1 s |
| (x²·sin x)′ | 2.2 s | 1.2 s |
| lim sin(x)/x at 0 | 4.1 s | 2.2 s |

Graphs, 15 of them (the sum of all 15, and how many times as fast it is):

| Action | Faster by | Original | Build 49 |
|---|---|---|---|
| Open | 2.0 times | 39.2 s | 19.5 s |
| Move right | 2.5 | 23.1 s | 9.1 s |
| Zoom in | 2.1 | 27.3 s | 13.2 s |
| Trace on | 2.7 | 16.8 s | 6.1 s |
| Trace a step | 3.4 | 21.2 s | 6.3 s |

Parametric and polar graphs zoom at the same speed as before.

Keys (busy time):

| Action | Original | Build 49 |
|---|---|---|
| Enter on `1+1`, short history | 205 ms | 140 ms (build 27) |
| Enter with 34 entries | 360 ms | 155 ms (build 27) |
| Open Algebra, Calculus, Trig, Symbols | 285, 425, 265, 240 ms | 145, 145, 130, 130 ms |
| Left in a line | 45 to 50 ms | 10 ms |
| Type a digit | 10 to 20 ms | 10 to 15 ms |

Typing itself is about the same.

**How:** the hot routines run from RAM (`src/ramcode.h`), giac copies and compares less, integrals with roots of quadratics have their own method, hopeless integrals are given up early, and history and menus are worked out while the calculator is idle. The whole story: [how.md](how.md); build by build: [speed.md](speed.md).

## Answers

Of 1,448 textbook problems, 42 give another answer. The changed antiderivatives were checked with numbers: both versions' are right, ours mostly shorter (two are longer, such as ∫√(2−x²)/x). The rest are "diverges" with the reason instead of "undefined", trig solutions that were missing, and integrals the original left unsolved.

These differ on the emulator:

| Typed | Original | Build 27 |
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

The list of known answers (`tools/hostgiac/known.txt`) differs on 152 of the 237 problems that could be compared. That is no error rate: most of its inputs are there because something was wrong with them.

Other bugs of the original, found by an audit of build 13 and fixed here (the audit is in git: `git show 7de408b:docs/audit.md`):

- **Data:** a session that no longer fit was deleted; a session over about 8 KB could open empty with RAM nearly full; "Save as" replaced a session of the same name; each calculation overwrote the calculator's own Y2.
- **Crashes:** steps for the derivative of asin, acos or atan in degree mode ended at "RAM Cleared"; some integrals filled the memory.
- **Degree mode:** most integrals were wrong, and graphs and analyses stayed in radians.

## Steps

| Problems (PC) | Count | Original has steps | Build 44 |
|---|---|---|---|
| Textbook set | 657 | 487 | 493 |
| Rational functions | 272 | 241 | 272 |
| Algebraic functions | 265 | 125 | 213 |
| Trig | 114 | 104 | 114 |
| Roots | 36 | 22 | 36 |
| Together | 1,344 | 979 | 1,128 |

- 29 of the algebraic ones are in the set twice.
- New: Euler's substitutions, reduction formulas for secⁿ and cscⁿ, power sums, telescoping sums, trig inequalities, |f|, letters that hold a value, degree mode.
- The one that lost its steps, ∫√(1−x)/(x+1) from 2 to 3, is not real there.
- The original crashes on three of the algebraic problems, on the PC. That was not tried on the emulator.
- Steps are shown one at a time, the full page is on F5.

## Analyses

1,000 generated functions on the PC: 232 rows list more points than the original's, one lists fewer. An independent scan found no zero missing in ours, but it is too coarse to see one right beside a pole, like that one ([below](#where-the-original-is-better)). 998 of the 1,000 reports read differently, because of the new names and interval notation.

## Interface

- **Look:** one thing on a screen, thin lines instead of filled blocks, centered answers. The menus and most of their items are the same.
- **Themes:** twelve instead of nine (Coal, Clean, Clean dark).
- **Functions** without a symbol say what to type in each box.
- **`<` and `>`** are on the symbols card.
- **Interval notation** under the answer of an inequality, and in analyses.
- **Command list** without packs: 169 entries instead of 179. Gone are 18 commands of packs that are not in the app, and `debug`; new are `apply`, `binomial`, `makelist`, `max`, `min`, `product`, `randint`, `range`, `round`.

## Behaviour that differs on purpose

- cos(x)=2 answers "no solution" (was ±1.31696i); `csolve` still gives complex solutions.
- With 5 stored in x, x²=4 is solved for x, which keeps its 5.
- Graphs and analyses follow degree mode.
- A graph pans by 8 pixels, not 9.
- The commands listed in [pruning.md](pruning.md) are plain names.

## Size

| | Original | Ours |
|---|---|---|
| All four packs | 3,092,167 B: does not fit | 2,817,431 B: fits, 0.6 KB free (build 49, the default) |
| Statistics and differential equations (the original's release set) | 2,846,199 B: 28 KB too big | not built |
| No packs | not recorded | 2,643,559 B: 174 KB free (build 27) |

The limit is 2,818,045 B (43 pages). The original was built with the v15 toolchain, ours with the nightly one, so part of the difference is the compiler. 

The room comes from sharing repeated machine code (`tools/dev/share.py`), float comparisons as calls (`src/fcmp.c`) and the pruning.

## Code

| | Files | Lines added | Lines removed |
|---|---|---|---|
| FlowCE, all | 370 | 16,076 | 22,185 |
| of these, new files | 34 | 4,020 | |
| of these, deleted files | 240 | | 9,861 |
| giac, all | 61 | 2,462 | 28,756 |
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

- **Two slower answers:** under [Speed](#speed), 0.4 and 0.8 s.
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
