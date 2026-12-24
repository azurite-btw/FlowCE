# This fork and the original

Compared on 2026-12-24, at build 18, with `git diff` against the commits the fork started from.

| | Original | Forked at | Newer there | Ours since |
|---|---|---|---|---|
| FlowCE | [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE), `main` | `aa2c5cb` (2026-11-27, version 3.0) | nothing | 13 commits on `speed` |
| giac | [tommyb3ll/ti-ce-giac](https://github.com/tommyb3ll/ti-ce-giac), `main` | `95bfe97` (the submodule of that FlowCE commit, newer than its `main`) | nothing | 7 commits on `speed` |

giac's branch `tice-fixes` shows four commits that `speed` lacks (`fc694eb`, `52c3fee`, `d3741ea`, `8e1c140`). Their changes are already in under other commits; there is nothing to merge.

To compare again:

    git fetch upstream; git log --oneline speed..upstream/main
    git diff --stat aa2c5cb speed
    git -C src/giac fetch upstream; git -C src/giac log --oneline speed..upstream/main
    git -C src/giac diff --stat 95bfe97 speed

To merge a newer original: expect conflicts in the files the pruning cut most (`console.cc`, `main.cc`, `menufr.cc`, `focus.cc`, `file.cc`). A file deleted here stays deleted. In giac, dead `#ifdef` blocks were left in so that merges stay easy.

## Size of the change

| | Files | Lines added | Lines removed |
|---|---|---|---|
| FlowCE, all | 288 | 6,769 | 18,394 |
| of these, deleted files | 211 | | 9,814 |
| giac, all | 51 | 935 | 28,706 |
| of these, deleted files | 38 | | 28,621 |

What was removed and why: [pruning.md](pruning.md).

## What changed, by file

| File | Main changes |
|---|---|
| `src/answer.cc` | a variable holding a value is free in the commands' own variable; whole periods of trig equations; poles and divergent integrals; telescoping sums; "no solution" for trig equations; degree mode |
| `src/steps.cc`, `src/steps_text.h` | rejects hopeless substitutions early and remembers failures; steps for power sums, sec and csc powers, \|f\|, trig inequalities, √(tan x) |
| `src/focus_steps.cc` | the steps page moves its pixels instead of redrawing; which problems offer steps |
| `src/analyze.cc` | remembers zeros; searches near the domain's edges; periods of shifted functions; degrees |
| `src/focus_graph.cc` | interpolates smooth parts, reuses points on a pan, skips empty blocks of implicit curves, draws sin(xy)=1/2 by level lines; degrees |
| `src/console.cc`, `src/focus.cc`, `src/focus_menu.cc`, `src/ui_*` | history measured while idle, menus drawn over each other, icons and formulas kept |
| `src/focus_catalog.cc`, `src/catalog_text.h` | search without unpacking; more entries; no French |
| `src/k_csdk.c`, `src/main.cc`, `src/file.cc` | sessions: a damaged one is kept, nothing is lost when memory is short |
| `src/ramcode.c`, `src/ramcode.h` (new) | division, remainder and shifts from RAM; the `RAMFUNC` mark |
| `src/fcmp.c`, `tools/dev/fcmp_ir.py` (new) | float comparisons as shared functions |
| `tools/dev/share.py`, `tools/dev/hot.txt` (new), `makefile` | repeated machine code as shared functions, except in the functions where the time goes |
| `tools/dev/v15_flagcheck.py` (new) | refuses a build in which the compiler dropped a guarded call |
| `tools/hostgiac/known.txt` (new) | inputs with their right answers |
| giac `kintg.cc` | integrals with roots of quadratics, early proofs that there is no formula, cheap constancy checks |
| giac `kgen.cc`, `gen.h`, `poly.h` | cheaper copies and comparisons |
| giac `kvecteur.cc`, `ksym2poly.cc`, `kalg_ext.cc`, `kseries.cc`, `kusual.cc`, `kmoyal.cc` | polynomial roots corrected, sign checks remembered, wrong answers and crashes found by the audit |
| giac `static_lexer.h`, `static_lexer_.h` | 38 typed commands left out |

## Behaviour that differs on purpose

- cos(x)=2 answers "no solution"; `csolve` still gives complex solutions. Build 13 still gave x=±1.31696i.
- With 5 stored in x, x²=4 is solved for x; build 13 still said 25=4 (the original was not run). x keeps its 5.
- The graph and analyze follow degree mode.
- Integrals through a pole say "diverges".
- A graph pans by 8 pixels, not 9.
- The commands listed in [pruning.md](pruning.md) are plain names.
- KhiCAS + Flow, the script editor and the web installer are gone.
