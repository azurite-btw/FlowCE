# Left to fix after build 21

The only list of open work. Each group is easiest first. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Fixes

1. **Seven test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They have no method in common: x⁴+5 below the bar, √((x²+1)/(x²+2x+1)), a cube root over 2x−6.
2. **`a*sin(x)>1` stays as typed.** `letter_inequality` in `src/answer.cc` gives the cases a>0 and a<0 for x alone (`a*x>1`), not for a function of x.
3. **sin(xy)=1/2 and its kind draw slowly:** 7 to 14 s until the graph is complete (tan(xy)=1: 9.7 s). `levels` in `src/focus_graph.cc` looks at every 6-pixel cell; three float subtractions and conversions a cell are the largest part. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.

**Flash is nearly full:** build 21 leaves 1.3 KB. Anything larger needs room first; the largest new functions are `euler` (3.6 KB) and `letter_inequality` (2.2 KB).

## Slow

Times on the emulator, builds 17 and 18; the first four are build 19's.

| What | Time | What is known |
|---|---|---|
| Steps of x²/(x²+x+1)² | 31 s | 51 s in build 18. One round of the search, 17 tries, no dead end of note left: the time is spread over the steps |
| Steps of (x³+x)/(x²−2x+5)² | 29 s | 63 s in build 18; the same |
| Analyze ln(x)²−√x+1 | 18 s | 37 s in build 18. giac's `solve` is no longer called for it; what is left was not profiled again |
| Analyze x·arcsin x | 16 s | 27 s in build 18; the same |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 19 s | |
| Answer of `cos(x/2)<cos(x)` | 17 s | |
| Steps of ∫√(tan x) from 0 to 1 | 17 s | |
| ∫tan x/√(9−cos²x): the answer, then its steps | 14 s, 13 s | |
| Answer of 1/(cos(x)(cos(x)−1/500)) from 0 to 2 | over 150 s | builds 20 and 21; "diverges" at once on the PC. giac's integration comes first, `exact_pole` only after it |
| Steps of 1/(√(x²+1)+1) and its kind | 31 s; from 2 to 3 with x²+x 44 s | build 20 searched 67 s and showed none. Differentiating the result to check it is a large part |

Trace a steps search with `STEPDBG=1 host/bin/hostgiac-worktree -S -e '<problem>'` on the PC, next to `steptime.py` on the emulator.

## Not tested

- Builds 14 to 21 have no reported try on a real calculator (the user chose to go by the emulator, 2026-12-24). For build 19: analyze(5x-2ln(-2x-2)-5) takes about 4 s, not 25. For build 18: `cos(x)=2` says "no solution", `analyze(sin(2x+pi/6))` says period π, `sum(cos(pi/k)-cos(pi/(k+1)),k,3,inf)` is −1/2.
- Pack sets other than the plain one (`p0000`) have not been run since build 17. Of them only `p0010` (statistics) was built with build 18's sources: it fits, but only at the inline threshold −20 (2,813,079 B), so it is slower. Builds 20 and 21 take 13 KB more: it probably no longer fits. `tools/dev/packs_build.sh` finds the setting for each set.

## Known limits, left on purpose

- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
