# Left to do

The only list of open work, gone through on 2026-12-28 after build 87: what is rare or has no good way was moved to "Dropped". When an item is done, delete it here, note it in [speed.md](speed.md), and add its input to [known.txt](../tools/hostgiac/known.txt) if it had a wrong answer.

## Open

Each is something a class asks for.

1. **A wrong answer: a system of differential equations typed as separate equations.** `desolve([x'=y,y'=-x],[x,y])` gives 1 (PC build, 2026-12-28), with the variable (`t,[x,y]`) "could not be solved". The matrix form is right: `desolve(y'=[[0,1],[-1,0]]*y,x,y)`. Turn the one into the other, or at least say "could not be solved".
2. **Steps for `a*sin(x)>1`** and its kind: the answer is there, by cases, as sin(x)>1/a. The other inequalities with a letter have steps (`letter_steps`, `root_ineq` in `src/steps.cc`).
3. **Steps for systems of differential equations**: none, in the matrix form too.
4. **The domain of combined functions** when a sine, cosine or tan is in a condition, like x/sin(x) (`fg_` in `src/steps.cc`): the answer stands without one.
5. **Systems of inequalities with |x| or a root in a border** (`src/steps_iq.inc`): "could not be solved", though Graph shades them.

## Dropped, not worth it

Rare, not taught, or tried without gain. Taken up again only if the user asks.

- **Integrals:** products of several angles with a zero below the bar of order 4 and more when the product changes sign after half a turn, of order 6 and more, or with more than 12 zeros (`many_angles`); ∫√(3−2x−x²)/(x²+4), decimals between bounds only.
- **Inequalities:** two letters (a·√x+b>1), √x>a², more than 9 pieces, 0<sin(x)<x.
- **Differential equations:** y''+by'+cy=0 with the sign of b²−4c open is solved for b²−4c > 0 only (it says so); steps for an order above 2 with given values; y''=y³ stays an integral (elliptic functions).
- **Systems of equations:** no steps when the values are roots within roots, or above 16 solutions or 120 lines (`src/steps_nl.inc`).
- **Inverses (`invf`):** x³+x, e^(3x)+e^x, 8^x−3·2^(−x), piecewise functions, x·|x|, √(x+1)−√x.
- **Five test problems offer steps and show none** ([nosteps.txt](../tools/hostgiac/nosteps.txt)): the offer is decided before the search, and they have no method in common.
- **Speed, looked at:** remembering `ratnormal`'s results (no gain), programs run from RAM (no gain), the boot ROM's float routines (3%), one gcd method instead of three (slow integrals use them), a shaded region's strips shifted on a pan, 16-bit divisions in `src/mathinput.cc` (1 to 2%).
- **Room, looked at:** packing the fonts' pixels (3 to 13% before the code that reads them), a rewrite of the interface (4 to 5% of the app; giac is 64%).

## Room

**Measured on build 86** (free; answers, steps, analyses slower than build 86, whose list has 459 functions and left 10.6 KB): 43 of them off `hot.txt` 73 KB, 0.9%, 0.6%, 0.7% (**done in build 87**); 63 off 94 KB, 2.7%, 1.6%, 1.9%; 87 off 113 KB, 3.9%, 3.3%, 2.7%; the list all but empty 153 KB, 31%, 29%, 29%, graphs 9%. So the last 40 KB cost ten times what the first 100 do: take the next functions `hotsize.py` names first. Splitting the app's largest functions would give a few KB each at best.

Drop nothing from `hot.txt` without timing it. The user takes up to 10% of speed for room. If that is not enough: list and row tools (13 KB), special functions like the incomplete gamma (10 KB), eigenvalues with decimals (7.5 KB), 80 commands named nowhere in the app (15 KB); the user wants to keep what a class might use. What was cut, and how to bring it back: [pruning.md](pruning.md).

## Decided by the user

- One app with all four packs (`p1111`; how: [speed.md](speed.md), build 30). Other pack sets build, nothing more is checked.
- An infinite sum shows its value with the reason below it.
- Disks / washers and Shells stay two entries, since classes ask for one method.
- Not the same, so kept: `evalc` (typing 1/(1+i√3) does not split it), `propfrac` (F4's steps use it), `taylor` (`taylor(f,x,3)` is of order 3, `series(f,x,3)` around 3), `ratnormal` (keeps the denominator factored; the steps read it).

## Interface

The look (builds 24, 27 and 28): one thing on a screen, no filled or rounded blocks, the subject in a strip at the top in the page's own color with a line under it (`ui_strip`), the keys in one line at the bottom, thin lines between the cells of a grid. The accent color marks only what is selected or comes next: the words and formula themselves in every menu and in the tab of an open one, a line at the screen's left edge in the history, the search and the steps, a line under the text in a form, a tint behind the selected cell of the data table (the one fill, chosen by the user). Black is for names and values, gray for labels, hints and general rules, red for errors and a low battery. The main key (enter) is at the left of the bottom line in the accent color, the others gray after it, the way out at the right; the command search has it at the right, its example takes the left. Text, grids and lines start at 14 and end at 306. A heading strip is 24 rows high (`PT`, `HH`), a list's right-hand words are in the 10 px font.

Chosen by the user and done in build 86: the home page's key hints in the bottom line whenever the line is empty (`focus_hint_warm`, drawn when idle), and the expression instead of "Ans" in the strip over an answer, where it fits (`ans_out` in `src/focus.cc`).

## Slow, left as it is

The time is spread over all of the work in each; nothing single is left to speed up.

Times on the emulator, build 74 or the one named. "First screen": the first steps can be read, the rest is still being laid out (a key pressed meanwhile is kept and acts when all is ready).

| What | First screen | All ready | What is known |
|---|---|---|---|
| Steps of 1/(x⁴+1) | 19.6 s | 27.3 s | (build 81.) 18 steps |
| Steps of x²/(x²+x+1)² | not timed again | 25.9 s | (build 86.) 33.8 s before the reduction formula. Checking the substitutions' results again and again is only 5 to 10%: not worth the risk of leaving it out |
| Steps of (x³+x)/(x²−2x+5)² | not timed again | 27.3 s | the same |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 13.1 s | 17.4 s | no part over 3 s |
| Steps of ∫√(tan x) from 0 to 1 | 11.3 s | 16.1 s | |
| Steps of 1/(√(x²+1)+1) and its kind | 18.0 s | 18.5 s | half of it substitutions, a third Euler's |
| Analyze ln(x)²−√x+1, then x·arcsin x | | 17.5 s, 15.3 s | the first: 7 s zeros, 5 s factoring over roots |
| Analyze ∫(2x−3)/((2x²+3)(x−2)) | | 32.7 s | (build 86.) 7 s zeros, the rest spread |
| `sum(atan(1/n)/n,n,1,inf)` | | 5.4 s | (build 86.) Sums by a test take 2 to 5 s, part of it the first 200 terms (`sum200`) |
| Graph of sin(xy)=1/2 and its kind | | 8 s | half of it drawing the lines, a quarter finding them, a quarter the values |
| Answer of ∫tan x/√(9−cos²x) | | 13 s | giac's integral, 9 s, spread |

Trace a steps search with `STEPDBG=1 host/bin/hostgiac-worktree -S -e '<problem>'` on the PC, next to `steptime.py` on the emulator. `chainprof.py` shows which function called the slow one.

## Known limits, left on purpose

- Vectors, Matrices and Other plots take 0.20 to 0.28 s to open: their formulas are laid out first, 0.11 to 0.13 s (the main menus keep theirs). The Algebra menu's 145 ms is all drawing.
- Tommath's Montgomery reduction is wrong on the calculator for numbers of 29 to 56 bits; the cause was not found, and it is not used any more (`src/tommath/bn_mp_exptmod.c`). `flowce-bench/modpow.py` checks the powers.
- `partfrac`, `factor` and `expand` without a variable use the value x holds, as any expression does.
- `fsolve` has 7 digits on the calculator: a root where the curve is very flat is right to about 4, (sin(x)−1)²=0 gives 1.57075.
- Two zeros of a function very close together can be missed by analyze when no sample lands near them.
- Telescoping sums are found for terms that cancel up to 3 places apart.
- More, about graphs and drawing: [speed.md](speed.md), Known limits.
