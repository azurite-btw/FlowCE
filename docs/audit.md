# Audit of build 13

Nine areas, each read and tried in the emulator or on the PC build. **Build 14 fixes the 47 numbered problems below**, except 8 (in part), 14, 15 and 18; build 15 adds 14 and 18:

- 8: `sqrt(x)/(x^4+1)` from 0 to infinity no longer fills the memory since build 14, and gives its exact value in 2.8 s since build 16.
- 14: in degree mode a few integrals stay unevaluated. `sqrt(tan(x))` and its steps are right since build 15.
- 15: the graph and analyze work in degrees since build 17.
- 18: build 15 solves inequalities such as `sin(x)>1/2` from 0 to 2π. `ln(sin(x))<0` is solved since build 17, without steps; those with a letter in front of x stay as typed.

In part 5, piecewise graphs are fast since build 16, and `tan(x*y)=1` takes 7.4 s since build 17 (15.5 s before).

Every finding, with causes and proposed fixes: [audit-findings.md](audit-findings.md). Still open: [remaining.md](remaining.md).

- **Checked**: "yes" = reproduced a second time, apart from the area's own report; "code" = the cause was read in the code;
  "report" = only the area's report shows it.
- **Since**: the first build with the bug; "old" = it comes from the original code.

## 1. Loses data or resets the calculator

| # | Problem | Where | Since | Checked |
|---|---|---|---|---|
| 1 | Degree mode: the derivative of asin, acos or atan ends at "RAM Cleared" | `giac/kusual.cc:9652, 9665`: `&_prod` must be `&__prod` | old | yes |
| 2 | With RAM fairly full, a session over about 8 KB opens as empty, and the next Enter overwrites it | `k_csdk.c:457`: 5 header bytes, 4 subtracted | old | yes |
| 3 | A session that no longer fits is deleted instead of kept | `k_csdk.c` `write_file`: deletes before it creates | old | code |
| 4 | Variables beyond about 1,900 characters in total are dropped on quit, so later answers are wrong | `main.cc` `khicas_state`: 2 KB buffer | old | code |
| 5 | Pasting past 2,047 characters quits the app without saving | `console.cc:956, 3369` | old | yes |
| 6 | "Save as" replaces a session of the same name without asking (names under 8 letters) | `file.cc` `get_filename` | old | report |
| 7 | A history of long lists (7 to 10 of 70 numbers) quits the app without a message | `allocator_custom.c` | old | report |
| 8 | Some integrals eat all the memory or recurse: `(sqrt(-4x^2-6x+3)-1)/x^2`, `sqrt(x)/(x^4+1)` from 0 to infinity | `poly.h` `TDivRem`; `kintg.cc` | old | yes (second one, PC) |
| 9 | Heap overflow in the steps or analyze of a line with 4 or more Ans | `focus.cc` `focus_steps_input`, `console.cc:2190` | old | report |
| 10 | Each calculation replaces the calculator's own Y2 | `main.cc` `do_run` | old | report |

## 2. Wrong answers

| # | Problem | Where | Since | Checked |
|---|---|---|---|---|
| 11 | **Regression.** Definite integrals of absolute values and square roots of squares across a sign change | `giac/kgen.cc` `abs_sign` (giac `87139d5`) | 10 | yes |
| 12 | **Regression.** Functions of `i`: `f(i):=i^2` gives `table( i = -1 )`. The compiler drops a call | `giac/kgen.cc:11299` | 12 | yes |
| 13 | A function over a quartic is treated as a constant: `e^x/(x^4+1)` | `answer.cc` `biquad` | old | yes |
| 14 | Degree mode: most integrals are wrong; one gives a list of two different values | `answer.cc` `table_integral`, `giac/kintg.cc` | old | yes |
| 15 | Degree mode: graphs and analyze stay in radians (sin at 90 shows 0.894 and 1) | `focus_graph.cc:139-166` | old | yes |
| 16 | `ifactor(30)` gives 30 | `answer.cc:624` | old | yes |
| 17 | Wrong antiderivative of `1/(x^4+1)^(3/2)` and relatives | `giac/kintg.cc` | old | yes |
| 18 | `sin(x)<2`: "no solution"; `cot(x)=1` misses 5pi/4 | solve | old | yes |
| 19 | Limit of `(sqrt(x)-sqrt(x^2+x))/(atan(x)+1)` at infinity: 0, not -infinity | giac limits | old | yes |
| 20 | `(sqrt(x^2+3x+3)-1)/x^2`: only "Done" | `giac/kintg.cc` | old | yes |
| 21 | Analyze: wrong domain of ln(x)^2, half the period of sqrt(sin x), sin(x^2) "decreasing" | `answer.cc`, analyze | old | report |
| 22 | Divergent integrals say "undefined"; some odd ones give 0 | giac | old | yes (`1/x`) |
| 23 | Ans of 400 characters or more gives "undefined" | `main.cc` `do_run` | old | report |

## 3. Wrong work in the steps

| # | Problem | Where | Since | Checked |
|---|---|---|---|---|
| 24 | Quadratics from logarithms solved as if linear: `ln(x^2-3)=2` | `steps.cc:5676` | old | yes |
| 25 | The derivative of `-sin(x)` loses its minus sign | `steps.cc` | old | yes |
| 26 | Divergent integrals end on a finite value | `steps.cc` | old | report |
| 27 | `solve(diff(f,x)=0,x)` jumps from the derivative to the answer | `steps.cc` | old | report |
| 28 | The last line of some definite integrals is wrong, or shows a false imaginary part | `steps.cc` | old | report |
| 29 | `limit(f,x=a)` reads wild memory | `steps.cc:7274` | old | report |
| 30 | One-sided limits draw the direction over the 0. The compiler drops a call | `mathinput.cc:794` | old | report |

## 4. Screen and keys

| # | Problem | Where | Since | Checked |
|---|---|---|---|---|
| 31 | **Regression.** Enter shows nothing while a long whole number is worked on (up to 49 s) | `console.cc` `big_integers` | 13 | yes |
| 32 | **Regression.** A stray line under the status bar after switching menus | `focus_menu.cc:528` | 13 | yes |
| 33 | **Regression.** Waiting dots drawn through the formula on some `plot(...)` lines | `focus.cc` `focus_busy` | 13 | report |
| 34 | **Regression.** Cancelling a prompt in trace leaves the top of its card | `focus_graph.cc` `ask` | 11 | yes |
| 35 | **Regression.** A solution added to a slope field is not drawn | `focus_graph.cc:622` | 11 | screenshots |
| 36 | The cursor vanishes after Ans, and Up leaves the expression | `mathinput.cc` `place` | old | yes |
| 37 | Wide answers are cut on both sides without a sign: 50! | `focus.cc:619-631` | old | yes |
| 38 | The catalog offers 19 commands this variant does not have (`laplace`, `mean`, `desolve`...) | `menufr.cc` | old | yes (`laplace`) |
| 39 | In a form, vars and 2nd 0 open KhiCAS's screens over it; F3 opens its character table | `focus_menu.cc` `af_edit` | old | yes (2nd 0) |
| 40 | `x^(1/4)`, `x^1.5`, `x^x` drawn as 0 for negative x | `focus_graph.cc:200` | old | yes |
| 41 | Zoom out where the curve is undefined loses the graph | `focus_graph.cc:1417` | old | yes |
| 42 | False spikes at 0 on `(1-cos(x))/x^2` | `focus_graph.cc` `qsin` | old | report |
| 43 | Graph after a graph draws y = x | `console.cc:2345` | old | report |
| 44 | `7 mod 3` shows "1 3": the math font has no `%`, `&`, `#` | `mkfonts.py:33` | old | report |
| 45 | F4 on a history entry: old form left on screen, or KhiCAS's character table | `focus.cc:1277, 1308` | old | report |
| 46 | A full history leaks the oldest entry at each calculation | `console.cc:1352, 1360` | old | report |
| 47 | `restart` and Confirm does nothing | `main.cc` `main1` | old | report |

The reports list about 40 smaller ones: labels, messages, rare graphs, contrast in two themes.

## 5. Speed and size

| What | Now | Idea |
|---|---|---|
| Arrow keys on a long number | 0.38 s at 40 digits, 4.3 s at 151 | add widths up as the line is read (3 lines, `mathinput.cc:1075`) |
| `tan(x*y)=1`: open, pan, zoom | 11 to 13.5 s | keep the corners' signs when panning |
| Key points of `y^2=x^3-x` | about 30 s | analyze one half, mirror it |
| Piecewise graphs | 3.1 s to open | compile them (about 400 bytes) |
| Old catalog screens | | about 2.6 KB of flash once #39 is fixed |

## Checks to add

- The absolute value integrals and a set of degree-mode inputs in the answer corpus: the 1,448 comparisons missed #11.
- The scan for dropped calls (`flowce-bench/tmp/audit/ui-review/asm/scan.py`) in the build. PC comparisons cannot see #12 and #30.
- Rows 0 to 15 in the random walk: it skipped them and missed #32.

## Held up

- The integral rules of builds 10 to 12: about 870 antiderivatives and 700 definite integrals, no wrong formula from them in radians.
- The faster steps: about 6,900 problems, none lost its steps.
- The assembly routines: 3,000 simulated rounds (300 for the recoloring one). The allocator: 2.4 million operations on the PC.
- Build 13's bundle matches the built image.

## Not covered

A real calculator, newer OS versions, the other pack sets, power loss during a save, and very long sessions.
