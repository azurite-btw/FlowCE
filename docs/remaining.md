# Left to fix after build 18

The only list of open work. Each group is easiest first. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources, on the PC build or the emulator. Function names are given instead of lines, which move.

## Quick

1. **`sin^2(x)>cos(x)` does not offer its steps**, though they exist (22 of them); `sin(x)^2>cos(x)` offers them. `trig_ineq` in `src/focus_steps.cc` reads the typed text and takes `(` right after the function's name only, not `^2(`.
2. **`diff(x^2,x)+x` with x holding a value offers steps and shows none.** With x free it has 3. With 5 in x the answer is 2x+5: the last x takes the value. `steps_free` in `src/steps.cc` frees x inside commands only, on purpose, so the simple fix is not to offer them (`focus_steps_able` in `src/focus_steps.cc`).
3. **sec(x)=2, sec(x)=1/2 and csc(x)=1/2 offer steps and show none.** The trig equation code in `src/steps.cc` (`tr_find`, `tr_fn`, `tr_one`) knows sin, cos and tan only: write sec(x)=2 as cos(x)=1/2 first, as one step.
4. **The steps of tan(x)²=−1 contradict themselves:** "no real solution", then "Complex solutions: tan(x)=±i". The answer is "no solution" since build 18. Stop after the first line when the square is of a trig function; x²=−1 keeps its complex solutions.
5. **Analyze writes the derivative of sin(2x+π/6) as 2cos((π+12x)/6)**, not 2cos(2x+π/6). Right, but not as on paper. In degrees it is right (2x+30).

## Medium

6. **Analyze does not see that sin(πx) is periodic** and shows −2π to 2π, not 0 to 2. `period` in `src/analyze.cc` takes slopes that are fractions only. The period would no longer be a multiple of π, which `simple0` and `found` there count on for exact zeros.
7. **ln(sin(x))<0 is solved but has no steps** (none are offered). `ineq_trig` in `src/steps.cc` would need the log undone first: sin(x)<1, and sin(x)>0 for the domain.
8. **Definite integrals across two very close poles** give `undef`, a giac error or the integral back, when they should say "diverges": 1/((eˣ−2)(eˣ−2.001)) from 0 to 1, 1/(cos(x)(cos(x)−1/500)) from 0 to 2, 1/((ln x−1)(ln x−1.001)) from 2 to 3. `exact_pole` in `src/answer.cc` looks for the zeros of polynomial denominators only, and `pole_inside` takes 64 samples, so both poles fall between two. Solving each factor of the denominator for 0 would find them.

## Hard

9. **56 test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. Nearly all are one family, a fraction in x and the root of one quadratic: 1/(x√(x²+x)), 1/(√(x²+1)+1), (√(x²−x)+x)/x². One general method for it (Euler's substitution, or u=1/x for 1/(x√q)) would do more than a better test for the offer. It may need more flash than the 15 KB left.
10. **Inequalities whose answer depends on a letter's sign** (`a*x>1`, `a*sin(x)>1`) stay as typed. The answer needs cases (a>0, a<0). `letter_inequality` in `src/answer.cc` does those that need none (x+a<3).
11. **tan(xy)=1 is drawn as fragments at the opening window:** its branches are closer than the 6-pixel cells of `implicit` in `src/focus_graph.cc` (tan(0.1xy)=1 is right). It needs the contours of xy itself.

## Slow

Times on the emulator, builds 17 and 18.

| What | Time | What is known |
|---|---|---|
| Steps of (x³+x)/(x²−2x+5)² | 62 s | 49 s in build 15. The first, shallow round of the search fails, so everything is tried twice: `square` and the `maxlev_` loop in `src/steps.cc` |
| Steps of x²/(x²+x+1)² | 51 s | the same; over 90 s before build 17 |
| Analyze ln(x)²−√x+1 | 37 s | not profiled; giac's `solve` is the suspect. Analyze has its own search for zeros since build 18 (`edgeroots` in `src/analyze.cc`), which might replace it where no exact zero exists |
| Analyze x·arcsin x | 27 s | not profiled |
| Analyze 5x−2ln(−2x−2)−5 | 24 s | not profiled, as the first |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 19 s | |
| Answer of `cos(x/2)<cos(x)` | 17 s | |
| Steps of ∫√(tan x) from 0 to 1 | 17 s | |
| ∫tan x/√(9−cos²x): the answer, then its steps | 14 s, 13 s | |

Trace a steps search with `STEPDBG=1 host/bin/hostgiac-worktree -S -e '<problem>'` on the PC, next to `steptime.py` on the emulator.

## Not tested

- Builds 14 to 18 have no reported try on a real calculator. For build 18: `cos(x)=2` says "no solution", `analyze(sin(2x+pi/6))` says period π, `sum(cos(pi/k)-cos(pi/(k+1)),k,3,inf)` is −1/2.
- Pack sets other than the plain one (`p0000`) have not been run since build 17. Of them only `p0010` (statistics) was built with build 18's sources: it fits, but only at the inline threshold −20 (2,813,079 B), so it is slower. `tools/dev/packs_build.sh` finds the setting for each set.

## Known limits, left on purpose

- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
