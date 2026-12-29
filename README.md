<h1 align="center">FlowCE Speed</h1>

<p align="center">
  <b>A full computer algebra system on a TI-84 Plus CE. Now fast.</b><br>
  Type math the way it looks, get exact answers, and press <code>enter</code> to see every step.
</p>

<p align="center">
  <a href="https://github.com/azurite-btw/FlowCE/releases/latest"><img src="https://img.shields.io/github/v/release/azurite-btw/FlowCE?label=download&color=245ccc" alt="Download the latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-blue" alt="License: GPL-3.0"></a>
  <img src="https://img.shields.io/badge/calculator-TI--84%20Plus%20CE-2a5bd7" alt="TI-84 Plus CE">
  <img src="https://img.shields.io/badge/engine-Giac-555" alt="Engine: Giac">
</p>

<p align="center">
  <img src="docs/flowce_steps.gif" width="480" alt="The integral of x sin x typed from the calculus menu, its answer, then each step of the integration by parts">
</p>

<table align="center">
  <tr>
    <td align="center"><b>3.2×</b><br>faster answers</td>
    <td align="center"><b>3.1×</b><br>faster analyses</td>
    <td align="center"><b>+145</b><br>problems with steps</td>
    <td align="center"><b>4 of 4</b><br>math packs in one app</td>
  </tr>
</table>

FlowCE Speed is a fork of [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE) 3.0, itself built on
KhiCAS and the Giac engine. It keeps what makes FlowCE good, and reworks the engine, the steps and
the screens underneath. [**Download the latest release**](https://github.com/azurite-btw/FlowCE/releases/latest)
or read [how to install it](#install).
**For the TI-84 Evo** there is a version too, from the same source: [install it](https://github.com/azurite-btw/FlowCE/tree/ti-84-evo#readme).
It needs a third-party jailbreak. Everything below is about the TI-84 Plus CE; the times are those of build 69 (release 1.2),
the rest is up to date with build 91. The latest release is build 89: what came after it is in [the build log](docs/speed.md).

## Against the original

How long you wait, on average, on the same emulated calculator (the older hardware with parallel flash):

| | FlowCE 3.0 | Build 69 | |
|---|--:|--:|--:|
| An answer (184 textbook problems) | 7.8 s | 2.4 s | **3.2×** |
| Analyzing a function (60 functions) | 14.7 s | 4.7 s | **3.1×** |
| Opening a graph (15 graphs) | 2.6 s | 1.3 s | **1.9×** |
| Moving a graph | 1.5 s | 0.5 s | **3.0×** |
| Zooming in on a graph | 1.8 s | 0.9 s | **2.0×** |
| Tracing to the next point | 1.4 s | 0.35 s | **4.0×** |
| Opening a menu (F1 to F4) | 0.30 s | 0.14 s | **2.2×** |
| Moving the cursor, left or right | 0.045 s | 0.010 s | **4.5×** |

Answers that take over 10 seconds: 38 of the 184 in FlowCE 3.0, 2 in build 69.

From `enter` to the first step on screen:

| Problem | FlowCE 3.0 | Build 69 |
|---|--:|--:|
| ∫ x·eˣ dx | 3.0 s | 1.8 s |
| ∫ 1/(x² − 4) dx | 8.7 s | 2.5 s |
| x² − 5x + 6 = 0 | 2.4 s | 1.1 s |
| (x²·sin x)′ | 2.2 s | 1.4 s |
| lim sin(x)/x, x → 0 | 4.1 s | 2.3 s |

The original was stopped at 90 seconds on two answers, so its average is a little too low. Nothing in these
tables was timed on a real calculator. The full comparison, with what the original does better:
[docs/fork.md](docs/fork.md).

## What's in it

<table>
  <tr>
    <td width="50%"><img src="docs/flowce_compose.gif" alt="Combine functions: f = x² and g = x + 1 entered in a form, (f∘g)(x) worked out, then its steps"></td>
    <td width="50%"><img src="docs/flowce_graph.gif" alt="x³ − 3x typed, graphed, zoomed, then traced from key point to key point"></td>
  </tr>
  <tr>
    <td align="center"><b>Functions, combined</b><br>f + g, f/g, (f∘g)(x), with domain and steps</td>
    <td align="center"><b>Graphs that know their points</b><br>zeros and extrema, exact, one key apart</td>
  </tr>
</table>

### Steps, one at a time

Each screen holds one idea: the rule, what goes into it, what comes out. A part worked out on the
side gets its own steps, and **F5** shows everything on one page.

| | | |
|:-:|:-:|:-:|
| ![Integration by parts](docs/screenshots/steps_parts.png) | ![The quadratic formula](docs/screenshots/steps_quadratic.png) | ![A limit of the form 0/0](docs/screenshots/steps_limit.png) |
| integration by parts | the quadratic formula | L'Hôpital's rule |
| ![A definite integral evaluated from π/6 to π/2](docs/screenshots/steps_eval.png) | ![A separable differential equation](docs/screenshots/steps_desolve.png) | ![A system by elimination](docs/screenshots/steps_system.png) |
| a definite integral | a differential equation | a system, by elimination |

**New here,** each with its steps:
- **Functions:** piecewise ones, combined ones, and the inverse, also on a part (x² − 4x for x ≥ 2)
- **Differential equations:** separable, linear, exact, Bernoulli, homogeneous, Cauchy-Euler, second order,
  orders 3 to 6 with constant coefficients, and linear systems of two or three
- **Laplace transforms** and their inverses, of piecewise functions too
- **Integrals and sums:** Euler's substitutions, reduction formulas for secⁿ and cscⁿ, telescoping sums
- **Inequalities:** with sines, and systems of them
- **Matrices** (after release 1.4): row reduction, determinants, inverses, eigenvalues and eigenvectors
- **Two letters** (after release 1.4): curl, divergence, critical points and limits

### One answer, several forms

**F4** under an answer shows it another way: factored, expanded, one fraction, a completed square, as one
cosine, logarithms split. For an antiderivative it shows the derivative, as a check. The hint appears only
when there is another form. A division gives quotient and remainder at once: (x³ − 1)/(x − 2) is x² + 2x + 4 + 7/(x − 2).

### Answers you can trust

| | | |
|:-:|:-:|:-:|
| ![The sum of 1/n² is π²/6, converges by the p-series test](docs/screenshots/basel.png) | ![An integral across a pole: diverges](docs/screenshots/diverges.png) | ![sin(x) > 1/2 with its interval](docs/screenshots/inequality.png) |
| exact, with the decimal and the reason | says when an integral diverges | inequalities, in interval notation |

Some of what the original gets wrong:

| Typed | FlowCE 3.0 | Here |
|---|---|---|
| ∫ 1/x² dx from −1 to ∞ | −1 | diverges |
| ∫ sin(x)/x dx from 0 to ∞ | not solved | π/2 |
| lim √(x⁴+x²)/x, x → 0 | 1 | does not exist: −1 and 1 |
| sin(x)·cos(x) = 1/4 | 2 of 4 solutions | all 4 |
| x^(2/3) = 4 | 8 | −8, 8 |
| 4ˣ − 3·2ˣ < −2 | no solution | 0 < x < 1 |
| ln(x) − ln(x − 1) < 1 | x < 0 too | x > e/(e − 1) |
| `fsolve(cos(x)=1,x=0..20)` | 1 of 4 solutions | all 4 |
| Laplace transform of \|sin t\| | 0 | the right one |

An answer that holds only for some letters says so: ∫ e^(−st) dt from 0 to ∞ is 1/s, for s > 0.

### Analyze, with the work

`analyze(f)` gives the vertex form of a quadratic, the domain, intercepts, asymptotes, extrema, concavity and inflection points. Pick a
part and press `enter`: it shows how that part is found, a step at a time. Piecewise functions get a report too,
and Degrees work as well as Radians.

| | | |
|:-:|:-:|:-:|
| ![The report on (x² − 1)/(x − 2)](docs/screenshots/analyze.png) | ![The work behind the symmetry of x³ − 3x](docs/screenshots/analyze_work.png) | ![x³ − 3x with its key points labeled](docs/screenshots/graph_points.png) |
| the report | the work behind one part | the same points on the graph |

### All four packs in one app

Series, vectors, statistics and differential equations, together. With this toolchain the original is
274 KB too big for that. Here 54 KB is still free: [how it fits](docs/how.md#room).

| | | |
|:-:|:-:|:-:|
| ![The normal curve between −1 and 1](docs/screenshots/prob_normal.png) | ![The vectors menu](docs/screenshots/vectors.png) | ![The region of a system of inequalities, shaded](docs/screenshots/region.png) |
| statistics and probability | vectors, lines and curves | systems of inequalities, shaded |

### A calmer screen

One thing at a time, thin lines, centered answers, and signs from a real math font, sharpened
for the calculator's pixels. Twelve themes change the whole screen as you move.

| | | |
|:-:|:-:|:-:|
| ![A definite integral being typed](docs/screenshots/typing_integral.png) | ![The calculus menu](docs/screenshots/menu_calculus.png) | ![The themes, as the selection moves](docs/flowce_themes.gif) |
| what you type is what you see | menus drawn as math | twelve themes |

## How it got fast, and how it fits

A TI-84 Plus CE runs an eZ80 at 48 MHz, and code read from its flash costs about 10 cycles a byte.
Most of the work went into avoiding that.

- **Hot loops run from RAM.** Division, shifts and other small routines are copied there at the
  start (`src/ramcode.c`).
- **The engine copies less.** Giac compares and copies expressions far less often, remembers the signs
  of square roots, and gives up early on integrals it can prove have no formula.
- **Idle time is used.** History entries and menus are laid out while you read, and keys pressed
  meanwhile are kept.
- **Graphs skip what they can.** Smooth stretches are interpolated, points are reused when you pan,
  and empty blocks of implicit curves are never computed.

Room was the other limit: an app has 43 flash pages, and all four packs had to fit in them.

- **Repeated machine code is shared.** A link step of our own finds identical instruction runs and turns
  them into functions, twice over, and the ends of functions too: over 500 KB freed (`tools/dev/share.py`), part of it spent again on speed.
- **Speed only where it counts.** The 367 functions where the time goes are compiled for speed, all others
  for size. One fast setting for everything would take 160 KB more (`tools/dev/cold_ir.py`).
- **Float comparisons are calls.** 98 KB less, and right where the compiler's inline code went wrong.
- **A line reader of our own** replaces the generated one, 38 KB smaller (`src/giac/kreader.cc`).

The whole story, with the measuring tools, the compiler's faults and what did not work:
[docs/how.md](docs/how.md).

## How it is checked

- **1,037 problems with known answers,** each run on every full check.
- **1,305 problems for steps:** 1,251 have them, 1,106 in the original (PC builds).
- **1,436 textbook answers** compared with the build before: each one that changes is looked at.
- **Random problems:** thousands of equations, inequalities, transforms and piecewise functions, each
  answer checked against the problem itself with numbers.
- **On the emulator:** the 184 timed problems, and sessions of 120 step problems and 120 analyses.
- **Independent checks:** an analysis' points against a scan of the function, shaded regions pixel by pixel.

The checks and times are from the emulator, not from a real calculator. The Evo version passes the same checks
([what differs](evo/app/README.md)). Found a wrong answer?
[Open an issue](https://github.com/azurite-btw/FlowCE/issues) with what you typed.

## Install

You need a **TI-84 Plus CE** (or TI-83 Premium CE), [arTIfiCE](https://yvantt.github.io/arTIfiCE/) and
[the latest release's `.b84` file](https://github.com/azurite-btw/FlowCE/releases/latest).

**Back up first.** FlowCE fills most of the memory (about 2.7 MB): installing it erases the
calculator's apps and archived files. It is a computer algebra system, so follow your class and
test rules (some tests, like the ACT, don't allow one).

On OS 5.8.5, follow [these instructions](docs/install/os-5.8.5.md) instead.

<details>
<summary>OS 5.3 to 5.8.4, with TI Connect CE</summary>

1. **Clear the memory:** `2nd` `+` (MEM) → `7:Reset...` → right arrow twice to **ALL** →
   `1:All Memory...` → `2:Reset`.
2. **Send the files:** arTIfiCE first ([its page](https://yvantt.github.io/arTIfiCE/)), then
   the `.b84` file: drag them onto the calculator in TI Connect CE and send them.
3. **Run the installer:** `prgm` → `enter` → `enter` opens the arTIfiCE shell; `enter` starts
   INST and `enter` again installs. It counts down to 0; don't touch the calculator.
4. At *"Success! Will now reset"*, press `enter` (a few times if the screen looks odd).
5. **Start:** `clear`, then `apps` → **FlowCE**.

| 1. Clear the memory | 3. Run the installer | 5. Start FlowCE |
|:-:|:-:|:-:|
| ![Clearing the memory: MEM, Reset, ALL, All Memory, Reset](docs/install/install_1_reset.gif) | ![prgm, enter, enter, the arTIfiCE shell, INST, the countdown, Success](docs/install/install_3_run.gif) | ![apps, FlowCE, the start screen](docs/install/install_5_start.gif) |

**If something goes wrong**
- *The screen freezes at "Success! Will now reset":* press the reset button on the back of the
  calculator (a pen tip or a paperclip). FlowCE stays installed.
- *The calculator acts strangely* (menus glitch, TI Connect CE stays on "refreshing"): clear the
  RAM: `2nd` `+` (MEM) → `7:Reset...` → `1:All RAM...` → `2:Reset`. This does not remove FlowCE.
- *The calculator stays unresponsive:* hold the reset button for a few seconds.

</details>

## Using it

After an answer, `enter` shows its steps, **F4** its other forms and `▶` what to do next. **▲** walks
through your history and **▼** searches every command, by textbook words too.

<details>
<summary>All keys</summary>

| Key | What it does |
|---|---|
| F1 to F5 | menus: algebra, calculus, trig, symbols, more (with `2nd` or `alpha`: more menus) |
| F1 / F2 action after typing | applies to what you typed: `x^2−1` then Factor is `factor(x^2−1)` (on an empty line: the last answer) |
| `enter` after an answer | its steps (calculus, equations, inequalities, factoring, divisions) |
| `enter` on a step | the next step; after the last, back |
| `enter` after an error | your line again, to fix it |
| `▶` after an answer | the row of next steps: `◀` `▶` move, `enter` does it; *more* also pastes the answer or the problem alone, for another operation |
| left, right on the steps | the step before, the next one |
| F5 on the steps or an analysis | everything on one long page, and back |
| F4 on the steps page | another method, when there is one (long or synthetic division, factoring or the quadratic formula, L'Hôpital's rule or the Taylor series) |
| `math` | templates: fraction, root, integrals, derivative, limit, sum; `0`: log with any base |
| ▲ / ▼ | history / search every command |
| `▶` on an answer in the history | its steps |
| F4 on an answer | its other forms, when the line below it says so (on an antiderivative, its derivative as a check) |
| `(-)` | a minus sign; `2nd (-)` is the last answer (Ans) |
| `+` `−` `×` `÷` `^` `x²` first | works on the last answer, as on a TI (`× 2` is Ans·2) |
| `2nd enter` | the last input again (ENTRY); press again for the one before |
| `sto→` | stores a value: `5 → b` |
| `clear` | erases the line (`▲` right after it: undo); on an empty line, the answer |
| `2nd clear` | removes the function named at the top right (Analyze, Factor...) and keeps the expression |
| `2nd quit` | back to the calculation screen from anywhere; there, quits (your session is kept) |
| ON or `clear` while computing | stops the calculation |
| calculus menu, `0` | Applications: area, volumes, arc length, surface area, average value |
| *more* → Graph | graphs the line or the answer (arrows pan, `+` `−` zoom, F1 trace, F2 zoom, F3 key points, F4 table) |
| *more* → Themes | twelve themes, shown as you move |
| *more* → Statistics, Probability | data and fitted curves, distributions and tests |
| `mode` | settings (*Simplify answers* on or off), shortcuts, about |

</details>

## What was left out

- **Only in the original:** KhiCAS + Flow, French, the web installer, units, the periodic table, the
  spreadsheet, typed programs (loops and `if`) and some rare commands.
- **Commands that repeated another one:**

| Gone | Use |
|---|---|
| `texpand`, `tlin`, `tcollect`, `trigsin`, `trigcos`, `trigtan` | the expression alone, then **F4** |
| `canonical_form` | `analyze`, or **F4** for the completed square |
| `rem`, `quo` | the division itself; **F4** gives the remainder alone |
| `iegcd`, `abcuv`, `iabcuv` | Bezout, `egcd(a,b)` or `egcd(a,b,c)` |
| Remainder and Quotient in the menu | Divide: 17 = 5·3 + 2 (`irem` and `iquo` still work when typed) |

The whole list, with reasons and the way back: [docs/pruning.md](docs/pruning.md).

## Read more

| | |
|---|---|
| [docs/fork.md](docs/fork.md) | this fork against the original, in full |
| [docs/how.md](docs/how.md) | how it got fast, and how all four packs fit |
| [docs/speed.md](docs/speed.md) | what each build changed, and by how much |
| [docs/factoring.md](docs/factoring.md) | what the factoring steps explain, and their tests |
| [docs/remaining.md](docs/remaining.md) | what is left to fix, for both calculators |
| [evo/app/README.md](evo/app/README.md) | the TI-84 Evo version: how it is built and tested |

## Building

FlowCE builds on Linux with the [CE C/C++ toolchain](https://github.com/CE-Programming/toolchain)'s
nightly release, plus `python3`. Clone with `--recursive` (the engine is the `src/giac` submodule).
`tools/dev/build.sh` builds the working tree and prints where the result is; its first lines list the
folders it expects. `tools/dev/wsl_build_v15.sh`, which it calls, links the app and cuts it into the
AppIns appvars that the INST program installs. The packs (series, vectors, statistics, differential
equations) are part of the variant's name: `en-steps-p0011-v15-nightly` has the last two.
[tools/bench](tools/bench/README.md) sets up the whole workshop on a new computer: the compiler, the emulator, a reference build,
and every script that compares and times builds. `tools/emu/` drives the CEmu emulator for the regression tests, `tools/hostgiac/build.sh` builds the
PC version, and `tests/host/` holds PC tests of the editor and the 2D layout.

The app must fit in 43 flash pages (at most 2,818,045 bytes); the build prints the room left.

The TI-84 Evo version is built from the same files with `FLOWCE_EVO` defined, by `evo/math/build.sh`: [evo/app/README.md](evo/app/README.md).

## Credits and license

FlowCE Speed is a fork of [FlowCE](https://github.com/tommyb3ll/FlowCE) by Tommy Bell, itself a fork of [KhiCAS](https://www-fourier.univ-grenoble-alpes.fr/~parisse/)
by Bernard Parisse.

- **Math engine:** Giac, by Bernard Parisse and contributors (Institut Fourier, Université
  Grenoble Alpes).
- **Console interface:** adapted from Eigenmath for the Casio Prizm by G. Maia, Mike Smith,
  Nemhardy and LePhenixNoir.
- **Thanks** to Adrien Bertrand, Xavier Andreani and the TI-83/84 development community,
  especially Jacob Young, commandblockguy and Matt Waltz.
- **Installer:** [arTIfiCE](https://yvantt.github.io/arTIfiCE/) by YvanTT.
- **Fonts:** Atkinson Hyperlegible (Braille Institute) and STIX Two, under the SIL Open Font
  License (`tools/fonts/src`).

FlowCE is free software under the [GNU General Public License](LICENSE), version 3 or later. It
comes with no warranty.

Parts of FlowCE 2.0 (the algebra steps, the graph screen, analyze, statistics and probability)
were adapted from [DeltaCE](https://github.com/bupfff/DeltaCE), a GPL-3.0 fork of FlowCE.
