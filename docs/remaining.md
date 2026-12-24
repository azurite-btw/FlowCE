# Left to fix after build 21

The only list of open work. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Order (set 2026-12-24)

1. **The last batch, as build 22:** the three Fixes below, then what can be gained in the Slow table. The working tree already holds one change that no packed build has: the link step that shares repeated code (`tools/dev/share.py`), which passed `check.py full`. Build 22 is the first to ship it.
2. **Math packs:** make them fit without losing the speed, then test them. After the last batch, because the fixes take space too.

Decided: the plain app (`p0000`) stays the default, and the freed flash goes to speed (`LTOINL=50`), not to the packs. 190 KB is free. After large changes make `tools/dev/hot.txt` again (`flowce-bench/hotlist.py`).

## Fixes

Easiest first.

1. **Seven test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They have no method in common: x⁴+5 below the bar, √((x²+1)/(x²+2x+1)), a cube root over 2x−6.
2. **`a*sin(x)>1` stays as typed.** `letter_inequality` in `src/answer.cc` gives the cases a>0 and a<0 for x alone (`a*x>1`), not for a function of x.
3. **sin(xy)=1/2 and its kind draw slowly:** 7 to 14 s until the graph is complete (tan(xy)=1: 9.7 s). `levels` in `src/focus_graph.cc` looks at every 6-pixel cell; three float subtractions and conversions a cell are the largest part. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.

## Math packs

Series, vectors, statistics and differential equations (`p<series><vectors><stats><diffeq>` in the variant's name). The goal: all four in one app, still faster than build 21 (83.0 s for the 42 problems of `bench.sh`, 75.0 s for 14 steps problems).

| Build | Size | Answers | Steps |
|---|---|---|---|
| `p0000`, `LTOINL=50` (the default) | fits, 190,294 B free | 76.8 s | 72.1 s |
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

- The largest math font (34 px): 14 KB; short expressions would show one size smaller.
- The old text menu (`doMenu`): 6 KB, once long lists and Load session have a new screen.
- Eigenvalues, eigenvectors and `jordan`: 20 KB. Loops and typed programs: up to 43 KB. The 170 commands named nowhere in the app: 30 KB together.
- Not worth it: a rewrite of the interface. Menus, history, editor and math display are 4 to 5% of the app; giac is 64%.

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
- Pack sets other than the plain one (`p0000`): see Math packs.

## Known limits, left on purpose

- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
