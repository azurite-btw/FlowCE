# FlowCE on the TI-84 Evo

FlowCE's own screens (`src/`), compiled for the Evo with `FLOWCE_EVO`. What the calculator gives is in one file, `sys.c`: the screen, the clock,
the held keys and the memory. `include/` stands in for the CE toolchain's headers. Both apps are built from the `speed` branch; the CE's code is unchanged without `FLOWCE_EVO`.

    . evo/app/env.sh; app                                                                   # out/flowce.evapp (2.4 MB); the tools: tools/bench/README.md
    python3 evo/app/screens.py /tmp/shots enter enter x ^ 2 right + 3 x enter =answer         # typed on an emulated Cortex-M33, /tmp/shots/answer.png
    python3 evo/sizetest/install.py evo/rEVOluTIon evo/app/out/flowce.evapp                   # 2.4 MB must be free: remove the speed test first

- Screen: drawn in the CE's 8 bpp memory (77 KB); the rows that changed are shown at each wait and key check.
- Keys: letters and 2nd functions as printed on the Evo, where + - * / sit one row higher than on the CE and what is above them stayed: 2nd / is pi, 2nd * e, 2nd - and + the
  brackets, 2nd x^ a root (its index first), 2nd vars the matrices. n/d: a fraction. 2nd n/d ("angle"): the settings. The exact/decimal key: F4 (the answer's other forms); with
  2nd (printed "mem"): x^-1, which has no key. `keytest.py` presses every key (86, 10 s) and compares the line with what is printed.
- A held arrow or DEL is repeated by FlowCE (`arrow_hold`, `src/k_csdk.c`): the SDK's `poll_key` gives each press once. 0.5 s, then every 95 ms, as the CE's OS. So is a held character (`types_char`), where text is typed: `TEXT_FIELD` marks the fields besides the main line.
- CLEAR stops a calculation: apps don't see ON alone. 2nd MODE leaves FlowCE; so does 2nd ON, during a calculation too.
- Memory: 80 KB free for a calculation, besides a 40 KB reserve given back when it runs out: "Out of memory", and FlowCE goes on. A block that
  doesn't fit even then: a message, and FlowCE closes. Stack 64 KB ("Too many recursion levels" 16 KB above its end).
- Graph: a held key moves 25 frames a second at most (without the limit, too fast to follow on the real Evo).

Real TI-84 Evo (2026-12-29): starts, types, answers and graphs, fast; running out of memory, then `1+1`; saving, 2nd ON.

- Files: `FLOWCES` (history, variables, settings), written on quitting (2nd MODE, 2nd ON) and after 100 s without a key, if it changed, and `FLOWCEU` (the theme), when it is
  chosen. They stay when the app is deleted. DEL held until the start screen is over starts without the session (one that would end the app).

- File menu: sessions under a name, 1 to 8 letters or digits, marked `XCAS` as the CE's; another app's file is never replaced. Run script: a text or
  Python AppVar sent with `installer/install.py --file NAME=script.py`.

Not there: the OS's matrices and Y= (left out of the File menu; `x^2=>Y1` is stored in FlowCE only, and says so), the battery's level and turning off by itself (the SDK has no
call for them: no battery is drawn, and 2nd ON is the only way off).

Emulated chip: menus, steps, a graph, letters, stopping, out of memory (`expand((x+y+z+a)^60)`), endless recursion;
100 problems in one session lose no memory. Saving: variables, functions, degrees, theme and history back after a restart; 2nd ON from a
menu and a graph; archive full (quit or stay); the session skipped.

`answers.py tools/hostgiac/known.txt` types the 1,037 known answers into the app (1 minute): all right but `integrate(x^2/(x^8+1),x,0,inf)`, out of
memory (137 KB; no exact answer on the PC either). 9 show as DIFFERENT: unfinished entries, which the app refuses, and answers of several lines. The
steps of `integrate(sqrt(x)/sqrt(1+x^3),x)` need 288 KB. Analyze: 369 functions, 65 KB at most.

`compare_ce.py [-j jobs] [-s state] [-o folder] <file> [name...]` presses the same keys in FlowCE for the CE (CEmu, `tools/emu`) and here, and compares every screen below the status line; `scenes.txt` has the menus, forms and graphs (5 minutes with `-j 5`). Against build 90 what differs is the clock, the free memory, last digits (doubles are longer here), marks one pixel over, and places where the emulated CE held a key too long (another `wN` before it settles that).

`check.sh [folder]` runs all of it (20 minutes): `ce_tests.py <folder>` writes the CE's full check (`tools/bench/check.py full`) as scenes for `compare_ce.py`
and problems for `answers.py`; `quick.py` is its quick presses, the processor's time counted (1 minute). Build 4, 2026-12-29, against build 91 for the CE:
4,030 screens (interface, history, graphs, steps, Analyze, intervals' inputs, "Run session"), 1,464 answers, 1,037 known answers, 62 series of quick
presses, 2,470 lines for the caret. Nothing fails that is right on the CE. It reports 131 screens that differ (170 when `card1` loses a key), and 256 by 40 pixels or less:

- "F4 forms" comes at once here, on the CE after up to a minute (103 pixels in rows 205-211);
- terms in another order, a last digit, the y-axis one pixel over in a moved graph, a trace that starts at another of two points as near;
- `card1`, in some runs: the emulated CE misses a key, and every screen after it is one step behind;
- `circle`, `line`, `point`, `plotseq` and their kind graph here: the CE's build leaves them out (21 answers "DIFFERENT", with unfinished entries like `a+2b/`);
- out of memory on both: `expand((x+y+z+1)^25)`, `integrate((6-5x)*e^(12x-5x^2)+(20x-24)*sec(12x-5x^2)^2,x)`.

"Run session" (`rs...` in `scenes.txt`, 193 screens): as on the CE. 1 to 200 saved sessions: the list shows 31, opens and saves.
