# Left to fix after build 22

The only list of open work. When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

Every item was seen on build 18's sources or later, on the PC build or the emulator. Function names are given instead of lines, which move.

## Order (set 2026-12-24)

1. **Interface batch, as build 23:** below.
2. **Math packs:** make them fit without losing the speed, then test them.

Decided: the plain app (`p0000`) stays the default, and the freed flash goes to speed (`LTOINL=50`), not to the packs. 184 KB is free. After large changes make `tools/dev/hot.txt` again (`flowce-bench/hotlist.py`).

## Fixes

1. **Five test problems offer steps and show none:** [nosteps.txt](../tools/hostgiac/nosteps.txt). The offer is decided before the search, and only the search knows. They are rare and have no method in common: x⁴+5 below the bar, sign(x) without bounds, two integrals that are not real or diverge on their interval, a sum with (−x)ⁿ.
2. **`a*x^2>1`, `a*sqrt(x)>1` and `a/x>1` stay as typed.** `letter_inequality` in `src/answer.cc` gives the cases for x alone and for one function of x (`a*sin(x)>1`), not for powers.
3. **sin(xy)=1/2 and its kind still take 5 to 13 s to draw** (tan(xy)=1: 8 s). What is left is spread out: the system's float calls 27%, `levels` in `src/focus_graph.cc` 15%, the line drawing 12%. Near a pole of the inside (cos(x/y)=0 along y=0) the lines too close together are left out, with a ragged edge.

## Interface batch (asked for 2026-12-24)

1. **The cursor on the input line lags:** measured on build 22, from the key to the cursor's move, growing with the length of the expression:

   | On the line | One move |
   |---|---|
   | `12+3x` | 65 ms |
   | `(x^2+1)/(x+3)` | 110 ms |
   | `x^3-4x^2+7x+123` | 135 ms |
   | `integrate((x^3+2x)/(x^2-2x+5)^2,x)` | 240 ms |
   | a sum of 49 characters | 275 ms |

   A held arrow waits 0.3 to 0.5 s after its first move (the system's key repeat), then moves every 120 ms in a medium line, but only every 270 ms in the 49 characters. Of those 275 ms, 127 are `mi_move` (it parses the text and goes through the whole layout twice to find the next place), 99 `hero_prepare` (the same text parsed and measured again), about 30 the drawing. To do: keep the parsed text while it does not change (`prep` in `src/mathinput.cc`), and for left and right look only at the part around the cursor. Estimate, not tried: 100 to 150 ms in long lines. The wait before the repeat could be shortened by reading the arrows directly, as the graph does.
2. **Steps one at a time:** each step on a screen of its own, instead of one long page. It gives long steps the whole screen, and only the step shown needs its layout (text and layout are about a third of the wait on the longest problems; the search for the steps, the rest, stays). To settle: the current expression stays at the top so the reader does not lose the place, how nested steps show what they belong to, and whether the long page stays behind a key. `lay_steps`, `show` and `paint` in `src/focus_steps.cc`; the analysis uses the same page.
3. **The old text menu (`doMenu`) replaced:** first the lists of over 40 entries and Load session move to the new menus. About 6 KB, less what the replacement takes.
4. **The largest math font (34 px) out:** 14 KB; short expressions show one size smaller. Advice: only if the packs need the room, since it changes what the user sees most.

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

- The largest math font and the old text menu: in the interface batch.
- Eigenvalues, eigenvectors and `jordan`: 20 KB. Loops and typed programs: up to 43 KB. The 170 commands named nowhere in the app: 30 KB together.
- Not worth it: a rewrite of the interface. Menus, history, editor and math display are 4 to 5% of the app; giac is 64%.

## Slow

Times on the emulator, build 22. "First screen": the first steps can be read, the rest is still being laid out (a key pressed meanwhile is kept and acts when all is ready).

| What | First screen | All ready | What is known |
|---|---|---|---|
| Steps of 1/(x⁴+1) | 33.1 s | 50.7 s | 30 parts |
| Steps of 1/(√(x²+1)+1) and its kind | 25.5 s | 26.4 s | few steps, long search |
| Steps of x²/(x²+x+1)² | 20.6 s | 30.2 s | about 60% search, 30% text and layout. Checking the substitutions' results again and again is only 5 to 10%: not worth the risk of leaving it out |
| Steps of (x³+x)/(x²−2x+5)² | 20.3 s | 27.8 s | the same |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 13.6 s | 17.8 s | |
| Steps of ∫√(tan x) from 0 to 1 | 9.2 s | 16.1 s | |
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
