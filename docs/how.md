# How it got fast, and how it all fits

What it took to make FlowCE 3.5 times as fast and to put all four math packs in one app. Build by build: [speed.md](speed.md). Against the original: [fork.md](fork.md).

## The two limits

- **Time.** The calculator runs an eZ80 at 48 MHz with no floating point unit, and on the older models it reads code from flash at about 10 cycles a byte. A float operation is a call into the calculator's system: thousands of cycles.
- **Room.** An app can have 43 flash pages, 2,818,045 bytes. With this toolchain the original with all four packs needs 3,092,167: 274 KB too many.

The two pull against each other: most ways to make code faster make it larger. So the room was won first, then spent on the few functions where the time goes.

## Measuring first

Nothing was changed on a guess. What had to exist before the work could start:

- **An emulator driven by scripts** (`tools/emu/` and [tools/bench](../tools/bench/README.md), on CEmu): it types, waits, takes pictures of the screen and reads memory, up to 16 at once.
- **Profiles from the running app:** time by function, by address inside a function, and by phase (search, text, layout, drawing). Typing, menus, graphs, steps and analyses each have their own.
- **A PC build of the same engine** (`tools/hostgiac/`): thousands of answers in seconds, against minutes on the emulator.
- **A reference build:** each full check compares answers, steps, analyses, graphs and screens with the last accepted build. A faster build that changes an answer shows at once.
- **Reproducible builds:** the same sources give the same bytes. Removing dead code must leave the app byte-identical, which proves it was dead.

## Time

| What | How | Where |
|---|---|---|
| Hot code from RAM | Division, remainder, shifts, copies of expressions, the allocator, glyphs and lines are copied to RAM at the start. Our division takes 8 or 16 rounds for small numbers, the calculator's always 24 | `src/ramcode.c`, `RAMFUNC` |
| Fewer copies in giac | Copies and comparisons of expressions are cheaper and fewer | `kgen.cc`, `gen.h`, `poly.h` |
| Remembering | Signs of square roots, the last limits, integrals that failed and zeros already found are kept, so steps and analyses reuse what the answer worked out | `steps.cc`, `analyze.cc` |
| Giving up early | Many integrals can be proved to have no formula by a quick test. The search for one took most of their time | `kintg.cc` (`genus_rule`, `trig_residue`) |
| Direct methods | Roots of quadratics are integrated by a reduction, not the general search | `sqrt_quadratic` |
| Idle time | History and menus are laid out while the calculator waits for a key. A key pressed meanwhile is kept | `focus.cc`, `key_latch` |
| Graphs | Smooth parts are evaluated every 4th column (polynomials every 16th) and interpolated. A pan moves the points it has | `focus_graph.cc` |
| Drawing | Only rows that changed are drawn, pages move their pixels, integer sums replace floats in the loops | `ui_gfx.c`, `focus_steps.cc` |

## Room

The largest gains, in the order a build applies them:

1. **Leaving out what the app does not use** ([pruning.md](pruning.md)): KhiCAS's own screens, typed programs, rare commands. 48 KB in the first round, 47 KB with build 31, 20 KB with build 40.
2. **A smaller reader for typed lines.** `kreader.cc` replaces the generated one: 38 KB. `tools/dev/parser_tables.py` rebuilds the parser's tables with only what a line can reach, 219 of 443 states.
3. **Float comparisons as calls** (`tools/dev/fcmp_ir.py`). The compiler writes about 117 bytes for each comparison. Calls of three small functions free 98 KB, and are right where its own code was wrong.
4. **Speed only where it counts** (`tools/dev/cold_ir.py`). About 370 functions from the profiles (`tools/dev/hot.txt`) are compiled for speed together with the short ones they call. All others are kept small. One fast setting for all would take 160 KB more.
5. **One closed program** (`tools/dev/intern_ir.py`, build 84). The compiler is told that nobody outside calls the app's functions: it drops parameters nobody uses and code behind settings that never change.
6. **Sharing repeated machine code** (`tools/dev/share.py`). Giac's machine code repeats itself: "clean up this expression" alone appears 25,000 times. Runs of equal instructions become one small function. Without a list of hot functions left alone, all would be 35% slower (143 KB less, build 59). Each build expands the result back and must get the input.
7. **Sharing the ends of functions** (the same script). What comes before a return is the same in many functions: they jump to one copy. 42 KB for up to 2% of the time, which 95 more functions in `hot.txt` (16 KB) won back until build 59.
8. **Sharing again** (build 59, the same script). Runs with calls of the number routines are shared too, which take their numbers in registers; a second round shares runs of what the first one made; shorter runs count. The first 8 bytes of 4,700 functions, which make room for their variables, are a call of 4. Jumps are chosen last, when it is known what is in reach. 142 KB for 2 to 3% of the time.

Texts are packed as well: the catalog's descriptions and the steps' rules are kept as byte pairs (`tools/catpack.py`).

### The packs

| Build | Packs in the app | Room left |
|---|---|---|
| Original, with this toolchain | all four | 274 KB too big |
| 21 | none | 1.3 KB |
| 22, with shared machine code | none | 190 KB |
| 30, with speed only for the hot functions | all four | 21 KB |
| 31, programs and rare commands out | all four | 67 KB |
| 42, the reader of our own | all four | 65 KB |
| 49 | all four | 0.6 KB |
| 50, old text screens and one font size out | all four | 24 KB |
| 51, dead code out | all four | 30 KB |
| 52, piecewise work | all four | 16 KB |
| 53, ends of functions shared | all four | 36 KB |
| 54, differential equations, transforms, inverse of a function | all four | 1.3 KB |
| 55, copies of functions merged | all four | 16.6 KB |
| 56, inverse of more functions | all four | 2.8 KB |
| 57, repeated commands out | all four | 4.5 KB |
| 58 | all four | 3.8 KB |
| 59, machine code shared twice, number routines too | all four | 146 KB |
| 60 | all four | 145 KB |
| 61 | all four | 144 KB |
| 62 | all four | 140 KB |
| 63 | all four | 139 KB |
| 64 | all four | 138 KB |
| 68, transforms of pieces, higher orders, letters in integrals | all four | 95 KB |
| 69 | all four | 89 KB |

The room between builds 31 and 49 went into features: piecewise functions, functions combined, steps for differential equations, systems of inequalities with shaded regions, the work behind each part of an analysis.

## The compiler's faults

A build this large meets faults in the compiler itself. A script looks for each known one in the finished machine code and refuses the build:

- **A call that is never made:** the flags of a test are overwritten before they are used (`v15_flagcheck.py`). It broke functions of *i* in build 12.
- **A subtraction with a stale borrow** (`v15_carrycheck.py`): a 3-pixel tile was drawn over 16 million rows.
- **A stack that ends in the wrong place** (`v15_biascheck.py`).
- **A float without its high byte** (`v15_loadcheck.py`): the byte is loaded, then not copied to the register that needs it. The Probability curve was flat while build 70 was made; up to build 71 one test on a sum's terms compared with a wrong number (no answer seen to change).
- **Powers of large numbers with a wrong result:** some primes of 9 to 17 digits were called composite. The cause was not found; another method, smaller and slower, is right.
- **Float comparisons with a wrong result.** The faulty instructions were not found. Calls replace them all.

## What did not work

- **Compiling all of giac for speed:** 46 KB for one file and 4.5% of time, 73 KB for six busy ones and 4%. Neither was worth its room.
- **Sharing runs shorter than 7 bytes:** larger, and slower.
- **Sharing code that differs in one number:** 28 KB at the very most, counted as if a register were free at every place and the call cost nothing more (build 53, not built).
- **A new list of slow functions in place of the old one:** answers 3.4% slower. A function made fast no longer shows in the profile, and dropped out of the list. New ones are added to the old list instead.
- **Ordering each function's variables by use,** so that the busiest are in short reach: 2.4 KB (build 59).
- **Rewriting the interface to save room:** it is a small part of the app. Giac is about 70%.
- **Moving more code to RAM:** each byte comes out of the memory left for calculations.
