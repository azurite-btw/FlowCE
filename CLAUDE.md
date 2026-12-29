# FlowCE (speed fork)

**This branch, `ti-84-evo`, is the TI-84 Evo port** (build 5). Its open work: [docs/remaining.md](docs/remaining.md), edited on `speed` and merged here, its builds: [README.md](README.md), how to build and test: [evo/app/README.md](evo/app/README.md). Work is done on `speed`, not here.

A CAS for the TI-84 Plus CE and the TI-84 Evo, based on KhiCAS/Giac. The goal of this fork: make it fast in real use without changing answers or screens. It holds FlowCE only: KhiCAS + Flow, the web installer and the other variants were removed (see [docs/pruning.md](docs/pruning.md)).

- `src/` is the app, `src/giac/` a submodule with its own fork. Work is on branch `speed` in both; `main` stays untouched.
- **One source for both calculators, on `speed`:** the Evo's parts are under `#ifdef FLOWCE_EVO`, its build, screen and keys in `evo/`. See [The Evo](#the-evo).
- **Now (2026-12-29):** CE build 91 and Evo build 5 are the latest; the source has one small CE fix more (92 in docs/speed.md). 91 is `speed-1.5`, the latest CE release (44 was `speed-1.0`, 54 `speed-1.1`, 69 `speed-1.2`, 77 `speed-1.3`, 89 `speed-1.4`). What each build changed: [docs/speed.md](docs/speed.md). For the Evo `evo-3` (a pre-release) is the latest; build 5 is packed for testing (`flowce-bench/test-on-calculator/evo-5/flowce.evapp`), not released. Next: high priority in [docs/remaining.md](docs/remaining.md). The user tries the builds on the calculator.
- `origin` is the user's fork, `upstream` the original. Push giac first, then FlowCE.
- Commit or push only when the user asks. Git has no identity set here, so pass it with each commit, in both repositories: `GIT_AUTHOR_NAME` and `GIT_COMMITTER_NAME` `azurite-btw`, `GIT_AUTHOR_EMAIL` and `GIT_COMMITTER_EMAIL` `114111818+azurite-btw@users.noreply.github.com`. Never the user's own address: the forks are public. Push with `git push origin refs/heads/speed:refs/heads/speed`.
- What is left to fix: [docs/remaining.md](docs/remaining.md), the only list of open work, for the CE and the Evo (edited on `speed` only), with the function to change for each item. Delete an item when it is done and note it in [docs/speed.md](docs/speed.md).

| Read | For |
|---|---|
| [docs/remaining.md](docs/remaining.md) | what to do next |
| [docs/fork.md](docs/fork.md) | this fork against the original: speed, answers, interface, size, code; how to compare and merge |
| [docs/speed.md](docs/speed.md) | what each build changed, its times and checks, known limits |
| [docs/how.md](docs/how.md) | how it got fast and how the packs fit: the write-up for readers |
| [docs/pruning.md](docs/pruning.md) | what was removed, and what was kept on purpose |
| [docs/factoring.md](docs/factoring.md) | what the factoring steps explain, their tests |
| [tools/bench/README.md](tools/bench/README.md) | the bench: setting it up on a new computer, less usual tools |

- `~/Projects/flowce-bench` holds the emulator, toolchain, states and test builds, outside of git. Its scripts and lists are links to `tools/bench/` here: edit those (`sed -i` on a link needs `--follow-symlinks`), and after adding one run `tools/bench/setup.sh`. A new computer, and what to back up: [tools/bench/README.md](tools/bench/README.md).

## Build and test

Run from `~/Projects/flowce-bench`. One command builds, installs and compares with the accepted reference build:

    python3 check.py quick [ui history graph steps analyze math]   # while working: only the areas touched (default: ui)
    python3 check.py full                                          # once, before packing a test build
    python3 check.py ref <state>                                   # after a test build is accepted: compare with it from now on

- **Two tiers.** Use `quick` while working and `full` once at the end. When only the interface changed (no change in giac, `answer.cc` or the steps), `full ui history` and `quick graph steps analyze math` are enough: the user asked for checks of what a change can affect. Group several changes into one build.
- The reference is build 90 (`ref/STATE`), so what `full` reports of small fractions, bounds and "+ C" is build 91's. Move it on after each accepted build: every screen changed on purpose is drawn again, which doubled the time of `full`. Everything `full` reports is new since then: look at all of it.
- The PC build and the app both have all four packs, but `#ifdef FLOWCE_SERIES` without `HOSTGIAC` differs: try sums, series and limits on the emulator too.
- Before `ref`, install the build under its own name: `. ./env.sh; python3 install.py en-steps-p1111-v15-nightly <name> shots`. `dev` is overwritten by every check. `ref` also copies the PC build in `host/bin`, so run it while that matches the same sources (after `check.py full`).
- The variant tested is `en-steps-p1111-v15-nightly` (`p<series><vectors><stats><diffeq>`: the packs). It must fit 43 flash pages (2,818,045 B); the build prints the room left (54 KB).
- Apps built with the plain v15 toolchain (`*-v15`) reset at the first key in this emulator: use them for size only.
- The PC has 7 GB of RAM and no swap: one build at a time. An emulator takes only a few MB: `check.py` runs up to 22 at once (`EMUS`), its parts side by side; what the reference showed in the steps and analyses is kept in `ref/<state>/` (`refcache.py`).
- Put temporary files in `flowce-bench/tmp`. Screenshots add up fast and `/tmp` has a small quota.

Finding what is slow (each script's first lines explain its arguments; run `. ./env.sh` first):

| Script | Use |
|---|---|
| `genbench.py`, `histbench.py` | start, quit, Enter, history |
| `uilat.py`, `uilat2.py` | busy time after each key, by page |
| `graphbench.py`, `stepbench.py`, `anabench.py`, `bench.sh` | graphs, steps, analyze, answers |
| `tools/hostgiac/known.txt` (repo) | inputs with their right answers, checked by `check.py` in the `math` area: add one for each wrong answer fixed; `intervals.txt` beside it: interval notation |
| `keys.py <out> "<state>\|<keys>"...` | screens after typing something on the emulator, tiled in `shots/<out>.png`: the quickest way to look at a fix, two builds side by side |
| `uigal.py <state> <dir> [part of a name]...` | 109 screens photographed, twice the size and in sheets of nine (35 s; `THEME=<n>`: another theme): a look at the whole interface |
| `tiles.py <state> <out.png> <problem>...` | the answer page of each problem, five a row: a look at many answers in a minute |
| `known.py` | the known answers alone, in a second |
| `slow.py <reference> <state>...` | answers, steps and analyses: how much slower each build is, medians (1 min for two) |
| `anstime.py <a> <b> [problems]` | time of each answer, two builds, without the emulator's clock jumps (30 s): when `full` shows the answers 1 to 2% slower |
| `reader/build.sh`, then `reader/cmp < reader/seen.txt`, `cmp all 3`, `cmp rand 400000 <seed>` | the line reader against the old one, token by token (each under 20 s); `reader/treediff.py <texts>`: the trees that differ, `reader/rhs.py`: what each grammar rule reads; `reader/session.py <older state> dev`: stored values after leaving the app and opening it again |
| `anacmp.py <older PC binary>`, `percmp.py` | analyze on 1,000 and 220 functions, its points checked by an independent scan |
| `pccmp.sh <old binary> <new binary> 40` | the 1,448 answers of two PC builds (whole paths) |
| `stepcount.py <PC build>...` | how many of the step problems have steps, for the README and docs/fork.md (10 s a build) |
| `offered.py [out]` | problems that offer steps but have none |
| `cmpsteps.py stepcorpus/*.txt` | step texts of the PC build against the reference (look at LOST STEPS and other) |
| `chainprof.py <state> <problem> [min %]` | a slow problem as a call tree, each function with the time under it (`STEPS=1`: its steps; `analyze(f)` too; 1 min) |
| `de2chk.py [older PC binary]` | second order differential equations: about 400 answers put back into their equations (25 s) |
| `mixchk.py` | random `and`/`or` conditions with sines against their values (PC, ~15 s): after a change to `mixed_solve` or `any_of` |
| `casechk.py` | random inequalities of degree 2 with a letter against their values (PC, ~20 s): after a change to `quad_cases` |
| `angchk.py <seed>` | 150 random integrals of products of trig functions of several angles, the slope against the integrand (PC, ~1 min): after a change to `many_angles` or `cos_split` |
| `titles.py` | step titles too wide for the page with all steps (1 s): after adding or changing one |
| `stepfirst.py` | time from Enter to the first steps screen, and until all steps are ready |
| `phasetime.py <state> <problem>...` | the time in each phase of a steps page, and when its screen changed |
| `incprof.py <state> <problem> [least ms]` | time by function, callers included, while the steps are worked out (`IN=<symbol>`: inside one, `ANS=1`: the answer instead) |
| `graphself.py <state> <keys> <ms> <function>...` | own time by function for each frame of a graph |
| `graphpix.py <a> <b>` | 26 graphs opened, moved, zoomed and traced on two builds: the pixels that differ (2 min; a missed press shows as thousands: try other start times) |
| `cardtest.py <state>` | the steps one at a time: to the answer and back, the same screens; time per step (`ANA=1`: the parts of analyses) |
| `workcheck.py [seed]`, `worksigns.py` | the work shown in an analysis against the function's own values, on the PC (1 min) |
| `anatime.py <a> <b>` | time to an analysis' first screen and per part, two builds |
| `fntest.py <a> <b>` | left, right and delete in lines shown without their function's name, two builds (over 2 min) |
| `fncomma.py <state>` | comma, `)`, DEL and 2nd clear in every function shown by name: the call must not come back (2 min), and functions in longer lines |
| `formkeys.py <state>...` | keys pressed while the forms of an answer are looked for: none lost, the longest wait, when "F4 forms" comes (1 min): after a change to idle work |
| `menus_cmp.py [older state]` | the 2nd and alpha menus and the File menu's pages, an older state against `dev` (1 min) |
| `reader/script.py <state>...` | a saved session with a script in it keeps the script (30 s): after a change in `file.cc` |
| `keyways.py <state>` | 13 pairs of key presses that must end on the same screen: 2nd quit, undo, enter through the steps, a menu function inside the line (15 s) |
| `hb.sh` | the PC build in one word, errors only |
| `work.sh <function> [part]` | the work behind the parts of an analysis (PC); `worktime.py <a> <b>`: time to its first step and to all of it; `workput.py`: every number put in, checked |
| `pwwork.py [seed]` | the work behind an analysis of 60 random piecewise functions, sums and products of them, and their steps, against the functions (PC, seconds) |
| `invtest.py [seed]` | the inverse (`invf`) of 300 random functions and of 120 on a part, its domain too, against the functions (PC, seconds) |
| `detest.py [seed]`, `lptest.py [seed]` | 240 random differential equations, their solutions put back in; 200 Laplace transforms and back (PC, seconds) |
| `dschk.py [n] [seed]` | random systems of differential equations, domains with a sine, cosine or tan, systems of inequalities with |x| or a root, by numbers (PC, seconds) |
| `lachk.py [n] [seed]` | random matrices, eigenvectors, curl and div, critical points, limits in two letters, equations with two absolute values, by numbers (PC, ~20 s) |
| `panshots.py <a> <b> <graph>...` | time from a key to the last change of a graph's screen, and the pixels that differ, two builds |
| `pwan.py [seed]`, `pwdeg.py [seed]` | Analyze on 150 random piecewise functions, and on those with sines in Degrees, against a scan of them (PC, seconds) |
| `intcheck/check.py <PC build> corpus.txt <out>` | giac's own integrals against the integrand, before FlowCE's corrections (from its folder, 20 s) |
| `divtest.py [seed]` | the remainder F4 shows for 300 random divisions, "Divide" of 500 pairs of whole numbers and "Bezout" of 300, against exact division (PC, seconds) |
| `vertextest.py [seed]` | the vertex form Analyze gives for 150 random quadratics, and its work, against the functions (PC, seconds) |
| `nltest.py [seed]` | systems that are not linear: the steps' solutions against the answer and the equations (PC, seconds) |
| `formtest.py [seed]` | F4's forms of 120 random expressions with sines, cosines and logarithms against the expression (PC, seconds) |
| `fsolvetest.py [seed]` | `fsolve` on 400 random equations with known roots 200 between bounds and 200 with a root at an edge or on a bound (PC, seconds) |
| `ineqtest.py [seed] [n]` | random inequalities with roots, logarithms, powers and absolute values, and equations with these, against their own values (PC, seconds) |
| `pw2chk.py [n] [seed]` | random equations with two piecewise functions and inequalities with a square root, against their values (PC, 5 s) |
| `hotsize.py <weights>` | the functions of `hot.txt` with the most room for the least time (how: its first lines) |
| `trigand.py`, `casetest.py` | 0<sin x<1/2 and its kind, and a·x²>1 by cases, against their values (PC, seconds) |
| `laptest.py [seed] [n]` | random Laplace transforms, pieces and `Heaviside` too, against numeric integrals (PC, seconds) |
| `endtest.py` | the ends of the interval of convergence in the steps against the answer, 140 power series (PC, seconds) |
| `regiontest.py <state>` | shaded regions of ten systems of inequalities against the inequalities, pixel by pixel |
| `steptime.py`, `lateprof.py` | time per search step, function names every 2.5 s |
| `hotfn.py`, `exp.sh` | time by function and giac file; build, install and time an experiment |
| `prove.sh save`, `prove.sh cmp` | removing dead code: the smallest and fullest pack sets must stay byte-identical (builds are reproducible) |
| `farchk.py` | the link step's shorter reads of far locals (`far` in `tools/dev/share.py`) proved again on the last build (30 s): after a change there or a new compiler |
| `mapdiff.py`, `unused.py`, `notlinked.py` | functions whose size changed, that nothing names, that the link drops |
| `neverrun.py` | giac functions that no test problem runs, by flash size (its first lines: how to make the coverage build) |
| `bootprof.py <state> <problems>` | time in the boot ROM and RAM, with the callers |
| `ramtest.py <state>` | the integer routines in `src/ramcode.c` against the boot code's (40 s): after any change there |
| `modpow.py <state>` | powers modulo large numbers and primes against Python, 105 problems (1 min): after any change in `src/tommath` |
| `keeps.py [a+b...]` | bytes of flash that go when these commands or functions leave the app (no names: every command) |
| `previews.py <state> [name...]` | the README's pictures and animations (1.5 min): after a change of the look |
| `labels.py [old ui_fontdata.c]` | menu labels too wide for their cell: after a font change |
| `flowprof.py`, `pcprof.py` | time by function after a key, then by address inside one function |

The PC build: `cd ~/Projects/flowce-bench; HG_BUILD=$PWD/host SAN= OPT=-O2 flock /tmp/flowce-build.lock bash ../flowce/tools/hostgiac/build.sh worktree` makes `host/bin/hostgiac-worktree`. The reference: `ref/<state>/hostgiac`; the original: `hostgiac-orig`. `-p -k -f <file>` answers a file in one session, `-S -e '<problem>'` prints steps (`STEPDBG=1`: the search), `-Q -e` whether steps are offered, `-A -e` analyze (`ANDEG=1`: degrees). The app: `./build.sh`, then `. ./env.sh; python3 install.py en-steps-p1111-v15-nightly dev shots`.

Function names in profiles can be wrong: the linker merges identical functions, so an unrelated giac name often stands for a UI one.

## The Evo

The TI-84 Evo has a Cortex-M33; FlowCE runs there as an app of [rEVOluTIon](https://github.com/Adamkadaban/rEVOluTIon), a third-party jailbreak. How it works, what differs and all check results: [evo/app/README.md](evo/app/README.md). Where the tools come from: [tools/bench/README.md](tools/bench/README.md#the-evos-tools).

Run from this folder; on Alpine in the container (`distrobox enter -T flowce -- bash -c '...'`):

    ~/Projects/flowce-bench/hb.sh                      # the PC build's tree is what the Evo build compiles: after each change in giac or tools/hostgiac
    . evo/app/env.sh; app                              # builds evo/app/out/flowce.evapp (30 s)
    python3 evo/app/screens.py <folder> <keys...>      # screens after typing something
    python3 evo/app/compare_ce.py -o <folder> <file>   # the same keys on the CE's state "dev" and here
    python3 evo/app/keytest.py                         # every key against what is printed on it (10 s): after a change in getkey
    evo/app/check.sh [folder]                          # everything (20 min): build and install the CE's `dev` first

- A change in `src/` reaches both calculators: build both, check the CE with `check.py`, then the Evo. Something for one of them alone goes under `FLOWCE_EVO`.
- **Branch `ti-84-evo`** is what Evo users download: `speed` and its own README.md (with the Evo's builds), line 3 of CLAUDE.md, and `docs/remaining-evo.md`, a pointer that old release notes link to. Work on `speed`, then `git merge speed` in its worktree `~/Projects/flowce-evo`: if git reports a conflict in one of those three, keep the branch's own (`git checkout --ours README.md`). Never merge it back into `speed`.
- **Limits:** one app file of 2,398,804 bytes is the largest proven on a real Evo (build 5: 2,383,500); 80 KB is free for a calculation, besides a 40 KB reserve.
- **Sending an app to the calculator is the user's step** (`evo/sizetest/install.py`). Don't contact it, even when it is plugged in.
- **Release,** only when the user asks: tag `evo-<build>` on `ti-84-evo`, marked as a pre-release so that the CE's stays "latest", with `flowce.evapp` under that name; keep a copy as `flowce-bench/evo/flowce-evo-build<n>.evapp`.

## Emulator quirks

- Its clock sometimes jumps 1–2 s, turning a press into a hold: several moves or zooms from one key. Repeat before calling it a bug.
- The battery is read at most once a minute and can swallow a very short press. This is old, deliberate behaviour.
- `check.py` retries a differing scene from other start times, the reference build too. A screen caught in the middle of a redraw can still fail: look at it before blaming the change. To repeat one history scene by hand: `SHIFT=<ms> python3 histshots.py <state> <dir> <scene>` with several shifts, on both builds.
- A third CLEAR on an empty line opens "Clear the history?", with Cancel selected (up to build 24, Enter accepted it).
- Emulated times are for the older hardware with parallel flash. Results still need a try on a real calculator.

## Code that is easy to get wrong

- Flash is slow: code running from it costs roughly 10 cycles a byte. Move only small, hot loops to RAM with `RAMFUNC` (`src/ramcode.h`); each byte comes out of the heap.
- Float operations are OS calls, thousands of cycles each. Prefer integers in drawing loops.
- Keep big menu functions `noinline`: once locals pass the 8-bit IX offsets, the code grows a lot.
- Converting a float between -2^24 and -2^23 to an integer gives a wrong result on the CE: convert the absolute value.
- nan−nan is 0 on the CE, and nan passes `v-v==0`: test for a number by comparisons (`v>=-1e38 && v<=1e38`).
- A large `malloc` can fail with plenty of memory free, because the heap is in pieces, and then the app quits. Set `oom_soft` around it and handle null.
- Drawing or idle work longer than a few tens of ms should call `key_latch()`, so a key pressed meanwhile is kept.
- `shortcut:` comments mark known limits.
- The steps are in `src/steps.cc` and the `src/steps_*.inc` files it includes; each file's first lines say what it covers. `steps_quiet` runs steps that are thrown away: some answers come from their own steps that way (`steps_de_value`, `steps_int_value`).

- The compiler can drop a guarded call when it zeroes a register between the test and the call (`x ? f(x) : 0`). `tools/dev/v15_flagcheck.py` refuses such a build: make the call always and drop its value after (`cw` in `hero_paint`), or put it in a small `noinline` function.
- The link step makes every C++ function and variable private to the program (`tools/dev/intern_ir.py`), so the compiler drops unused parameters and settings that never change: one named in an assembly file (`.s`) must be left out there. C names stay public.
- The link step replaces repeated instruction runs by shared functions named `__share_<n>`, repeated ends of functions by jumps to `__tail_<n>` and the entry of a stack frame by `__frame_<bytes>` (`tools/dev/share.py`); `obj/lto_c.s` is the assembly before it. Functions in `tools/dev/hot.txt` are left alone, and only they and their short helpers are inlined fully (`tools/dev/cold_ir.py`): when the slow parts change add what `python3 hotlist.py dev problems.txt steps-hot.txt packs-hot.txt ana-hot.txt` finds: a new list alone drops functions that are quiet because they are fast (answers 3.4% slower). To force the link step, delete `src15n/obj/lto.*` and `src15n/obj/DEMO.o`.
- Float comparisons become calls of `src/fcmp.c` at the link step (`tools/dev/fcmp_ir.py`): 98 KB less flash, and right answers where the compiler's own inline comparison went wrong (analyze missed critical numbers of x·sin x in every earlier build; the faulty instructions were not found).

## Pruning rules

- Leave dead `#ifdef` blocks inside giac: they cost no flash, and removing them makes merges from upstream hard.
- A typed command is left out by putting its line under `#ifdef RELEASE` in both `static_lexer.h` and `static_lexer_.h`. The two must stay in step. If its letters end in another command (`tlin`: t·lin), add it to `gone` in `src/tiinput_glue.cc`.
- giac still tests `focus_on`, `lang`, `WITH_EQW` and `FLOWCE_STEPS`: keep their definitions.
- `src/giac/kreader.cc` reads the typed line (`FLOWCE_READER` in giac's `config.h`; `input_lexer.cc` is only kept for merges). Its tables `signs` and `words` must stay constant for the compiler (pointers, no `char s[6]`), `words` sorted. After a change there run `reader/build.sh` and `reader/cmp`.
- The parser's tables are written by `tools/dev/parser_tables.py`: run it again after a change to a token `kreader.cc` returns, or a new kind of token in `static_lexer.h` or `lexer_tab_int.h`. A token it left out is a syntax error, and so is a rule in its `CUT`.
- The fonts: `tools/fonts/add_operators.py`, `hint.py`, then `slim.py`, all on `src/ui_fontdata.c` as it was before build 44 (`git show ea7b8ba:src/ui_fontdata.c`).
- After changing a catalog text or a step title, run `tools/catpack.py` (its first lines explain it).

## Test builds

`./pack.sh <n>` packs `flowce-bench/test-on-calculator/FlowCE-speed-<n>.b84`, with the loose files in `files/` (the previous set is renamed `files-<n-1>`): every `AppIns*.8xv` of the build plus `app_tools/INST.8xp`. It checks the bundle against `files/`.

## Release

Only when the user asks, after both repositories are pushed: `gh release create speed-<version> -R azurite-btw/FlowCE --target speed --draft --title "FlowCE Speed <version> (build <n>)" --notes-file <file> <the .b84>`. Take the last release's notes as the pattern. Show the user the draft; on their OK, `gh release edit speed-<version> -R azurite-btw/FlowCE --draft=false --latest`. Then update **Now** above and the build's row in docs/speed.md.

## Reporting

- Short replies: the result or the next action first, numbered steps, at most five items in a list.
- Lead with before and after times for things the user does, and say what was not tested.
- The user likes test problems shown as textbook-style math.
