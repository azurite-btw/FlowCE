# Pruning

This fork keeps FlowCE only. The original repository, [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE), still has everything listed here, and so does this one's history before the commits "Keep only what FlowCE needs". The table is of that first round.

| | Before | After |
|---|---|---|
| Tracked files, without giac | 737 | 618 |
| Lines in `src/`, without giac | 48,315 | 40,968 |
| Unused files in giac | 38 (28,600 lines) | 0 |
| Free flash (packs left out), before build 12 used some | 2.9 KB | 50.9 KB |

## Cut features, and how to bring them back

Everything a user could notice, newest first. "Room" is what the feature gave back when it went, and about what it costs to have again. 89 KB is free now (build 69). None of the ways back was tried since the cut, except where it says so: expect to fix a line or two.

| Cut | With | What is gone | Room | The way back |
|---|---|---|---|---|
| `abcuv`, `iabcuv` (catalog, typed) | 64 | the user, 2026-12-26: Bezout, `egcd(a,b,c)`, does both | none: `egcd` uses them | the `RELEASE` lines in `static_lexer.h` and `static_lexer_.h`, their lines in `src/menufr.cc`, and out of `gone` in `src/tiinput_glue.cc` |
| `tlin`, `tcollect`, `texpand`, `trigsin`, `trigcos`, `trigtan` (menu, catalog, typed) | 63 | the user, 2026-12-26: F4 of the expression gives them. Not inside a longer line, not tan(x)² in terms of sin, nor e^(x+y) as e^x·e^y | none: F4 uses them | their lines in `src/menufr.cc`, `FNS` in `src/focus.cc`, the `RELEASE` lines in `static_lexer.h` and `static_lexer_.h`, and out of `gone` in `src/tiinput_glue.cc` |
| Remainder and Quotient (menu, catalog) | 61 | the user, 2026-12-26: "Divide" (`iquorem`) gives both, 17=5·3+2. `irem` and `iquo` still work when typed | none | their lines in `src/menufr.cc`, `FNS` in `src/focus.cc`, `menus` in `src/console.cc` and `fm_lab` in `src/focus_menu.cc` |
| Eight names that repeat another command (menus, catalog, typed) | 57 | the user, 2026-12-26: `iegcd` (`egcd`), `float` (`approx`), `sorted` (`sort`), `map` (`apply`, the function first), `proot` (`csolve`, not a list of coefficients), `matpow` (`^`, not a letter as the power), `eval` and `quote` (type the expression). Scripts of older sessions that use them no longer run them | 1.6 KB | as the ten below, and their lines in `src/menufr.cc`, `src/console.cc`, `src/focus.cc`, `src/focus_menu.cc`, `src/answer.cc` (proot) |
| Ten commands that repeat another one | 55 | `ifactors` (`ifactor`), `inverse` (`inv`; read as that when typed since build 68), `combine` (`lncollect`, F4, `simplify`), `trigexpand`, `expexpand`, `lnexpand` (F4), `expm1` (e^x-1), `simp2` (type the fraction), `preval` (f(b)-f(a)), `fmod` (`irem`): in no menu | 3 KB | take a command's line out of `#ifdef RELEASE` in both `static_lexer.h` and `static_lexer_.h` (giac) |
| `canonical_form` (catalog, typed) | 55 | Analyze gives the vertex form with its work, F4 the completed square with its steps (also inside a root or a fraction). Not of a quadratic with letters, a·x²+b·x+c | none: both use it | its line in `src/menufr.cc`, and out of `#ifdef RELEASE` in both lexer tables (giac) |
| `rem`, `quo` (menu, catalog, typed) | 55 | the user, 2026-12-26: a division typed gives both, F4 the remainder alone. Not where a factor cancels, (x^2-1)/(x^2-3x+2), nor with a second letter: `quorem(p,q)`, typed only, gives quotient and remainder there | 0.3 KB | their lines in `src/console.cc`, `src/focus.cc`, `src/focus_menu.cc`, `src/menufr.cc`, and out of `#ifdef RELEASE` in both lexer tables (giac) |
| Factoring modulo a prime | 50 | `factor((x^2+1) % 5)` says "Bad Argument Type". gcd modulo a prime, `mod`, `powmod` stay | 2.9 KB | delete `NO_MOD_FACTOR` in `src/giac/config.h` |
| The 24 px math size | 50 | answers too wide for 28 px are drawn at 20 | 8.7 KB | the faces from `git show 4bd5f7d:src/ui_fontdata.c` (each glyph has one number more there: its code, drop it), then level 2 in `level()` and the tables of `src/ui_math.cc`, `FACE` in `src/focus_steps.cc` |
| Faster powers of large numbers | 50 | `isprime` takes 1.2 to 1.7 times as long; the fast way was wrong for some numbers | 5.1 KB | only with the fault found: the `#ifdef TICE` at the top of `src/tommath/bn_mp_exptmod.c` |
| Signs and words of other programs | 42 | `+=`, `<<`, `@@`, Maple's and the TI-89's modes (full list below) | part of the reader's 38 KB | `signs` and `words` in `src/giac/kreader.cc`, then `tools/dev/parser_tables.py` |
| Loops and typed programs | 31, 35, 40 | `for`, `while`, `if ... then`, `local`, `print`, `input`, `L.append(4)` | about 70 KB | `NO_PROGRAMS` in `src/giac/config.h`, and the entries taken from `kreader.cc`. Too big today |
| The 34 px math font | 31 | short answers are drawn at 28 px | 14 KB | the faces from `git show c958c93:src/ui_fontdata.c`, level 0 in `src/ui_math.cc` |
| Rare commands, 42 | 31 | `randrange`, `gaussquad`, `bitand` and its kind | about 10 KB | take a command's line out of `#ifdef RELEASE` in both `static_lexer.h` and `static_lexer_.h` (giac) |
| Typed commands in no menu, about 40 | 11 | `chinrem`, `ptayl`, `hadamard`, `cond`, `ibpu`... | small, not kept apart | the same |
| Units, periodic table, spreadsheet, script editor, French, KhiCAS + Flow, web installer | 11 | whole screens | about 48 KB with the rest of that round | from the original, [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE); too much has changed to switch them on |

## Removed

- **KhiCAS + Flow**, the TI-84 look, the French texts, the spreadsheet, units, periodic table and plot viewer switches, and the classic screens the Focus interface replaced.
- **The script editor.** No menu opened it in this build.
- **Builds:** the CEdev v14.2 build and its scripts, the web page and web installer with their tests, the installers for the emulator.
- **Tools:** the scripts that recorded the README's pictures, and the leak-hunt scripts and patches of the PC version.
- **Media:** 40 screenshots nothing showed, and the pictures of KhiCAS + Flow and the web page.
- **With build 16:** the emulator's 86 case files and nine one-off scripts nothing used any more, the original's issue forms, an unused font and two unused functions. The app stayed byte-identical.
- **Typed commands** in no menu, and in the catalog only for `debug`, which did nothing here. Typed now, they are plain names:
  - debugger: `debug`, `sst`, `sst_in`, `breakpoint`, `rmbreakpoint`, `watch`, `rmwatch`, `halt`, `cont`
  - polynomials: `divpc`, `ptayl`, `peval`, `truncate`, `factor_xn`, `tcoeff`, `fcoeff`, `reorder`, `realproot`
  - matrices: `makemat`, `hadamard`, `blockmatrix`, `cond`, `l1norm`, `linfnorm`, `maxnorm`, `matrix_norm`, `rownorm`, `colnorm`
  - numbers and lists: `iratrecon`, `chinrem`, `count`, `count_eq`, `count_inf`, `count_sup`, `float2rational`, `epsilon2zero`
  - integration by parts by hand: `ibpu`, `ibpdv`
- **With build 31, chosen by the user:** 46.6 KB together, 67 KB is free.
  - **Loops and typed programs:** `for`, `while`, `repeat`, `if ... then`, `switch`, `try`, blocks with `local`, `return`, `print`, `input`. `NO_PROGRAMS` in giac's `config.h` leaves out their keywords (`lexer_tab_int.h`, `kreader.cc`), the parser's rules (`input_parser.cc`) and the functions (`kprog.cc`). The words are plain names now.
  - **The 34 px math font:** short expressions are drawn at 28 px. Level 0 of the sizes stays as a number and gives level 1 (`ui_math.cc`).
  - **Rare commands without a use in class,** 42 entries: `randrange`, `sleep`, `cat`, `cas_setup`, `integer_format`, `halftan_hyp2exp`, `gaussquad`, `bitand` and its kind, internal ones (`pnt`, `algvar`, `array_sto`...).
- **With build 40:** what those programs left behind, 20 KB, all under `NO_PROGRAMS`. `a+=3`, `a++`, `a::b`, methods like `L.append(4)` and entries of a table or a text (`t[3]:=4` for a new t) are errors now. `f(x):=`, storing, and changing an entry of a list or matrix work as before.
- **With build 42, in the line reader:** signs and words of other programs, which no key, menu, example or printed answer gives. They are syntax errors now (the words: plain names).
  - `+=`, `-=`, `*=`, `/=`, `^=`, `**=`, `%=`, `&=`, `|=`, `===`, `=<`, `=%`, `<<`, `>>`, `/%`, `%/`, `%$`, `&*`, `&^`, `^*`, `@`, `@@`, `@1`, `#a`, `a.b`, `a::b`, `-/-`, `/* */`
  - brackets: `%[ %]`, `%%[ %%]`, `%%%[ %%%]`, `%_( %_)`, `%%( %%)`, `%%%( %%%)`, `%%%%( %%%%)`, `matrix[`, `curve[`, `halfline[`, `logo[`, `rpn_func[`. Those a printed value can have stay: `poly1[ set[ list[ assume[ seq[ group[ line[ pnt[ point[ tuple[ vector[ i[ {/ %{ %%{ %%%{`
  - operators as texts, `'+'`, `'-'`, `'*'`; `$x` alone, `5=>,`, `integer x`
  - words: `ou`, `feuille` (`op` stays), `args`, `label`, `throw`, `augmente_de`, `diminue_de`, `est_divise_par`, `est_multiplie_par`, `est_eleve_puissance`, and `xcas_mode`, the only way into the modes for Maple, MuPAD and the TI-89
  - `&`, `|`, `~`, `=>*` and `=>+` stay: they are in the catalog.
  - with build 43: `5?` (an interval) and minutes and seconds, `1°30′`
- **With build 51:** 5.7 KB, nothing a user can notice: what the script editor (a session's script is still kept as it is), Python and the turtle left behind, `textGUI.cc`, drawing functions nothing called, commented-out code.
- **With build 50:** 24.7 KB. The five of the table above that name it, and what nobody sees:
  - **The old text screens,** 5.3 KB: two bitmap fonts, KhiCAS's menu box, its prompt and its question. The pages of the interface always open now; `draw_string` writes in the interface's font. A session that cannot be loaded says so.
  - **Each glyph's code** in the font tables, 1.5 KB (`tools/fonts/slim.py`): the index tables find a glyph without it.
- **With build 69,** before a move to a new computer. Tools and tests only, nothing in the app:
  - **From the repository,** what nothing used: five emulator scripts of the interface's first weeks (`catalog.py`, `catalog_fuzz.py`, `edit2d.py`, `keytime.py`, and `patch_cemu.py`, for an older CEmu), two of the PC build (`mkhostpatch.sh`, `setup_work.sh`), `ui_preview_all.sh`, and the C++ test of which problems offer steps, now a comparison with the PC build (`run_able_tests.sh`). Four of the tests in `tests/host` no longer ran or passed: they were behind the app and are repaired.
  - **From the bench,** 28 of its 29 GB: old builds, states, references, profiles and pictures, and 34 scripts nothing used. The rest of its scripts are in `tools/bench` now.
- **Big-number shortcuts** (`mp_toom_*`, `mp_karatsuba_*`): from about 360 digits on only, the plain product gives the same.
- The shortcut `randbinomial` took above 1,000 trials: 11 KB, and it gave wrong values (`randbinomial(5000,0.5)` was 1537610289). All trials are now counted one by one, which is slower but right.

## Kept on purpose

- **The four packs** (series, vectors, statistics, differential equations) and `tools/dev/packs_build.sh`. Statistics with differential equations, the original's release set, was 143 KB over the limit with this toolchain before the last cuts. All four are in the app since build 30 ([speed.md](speed.md)).
- **`makelist` and `range`** (the user, 2026-12-26), though `seq` does the same: they are in the menus.
- **Commands** useful in class, in no menu or not: `rank`, `kernel`, `basis`, `image`, `diag`, `horner`, `lagrange`, `l2norm`, the trig rewriting ones (`tan2cossin2`, `acos2asin`...).
- **Drawing commands:** they are in the catalog. `when`, `ifte`, `piecewise` and `f(x):=` do not count as programs.
- **Eigenvalues, eigenvectors and `jordan`** (the user, 2026-12-25), and every rare command a math class might use: `horner`, `trigsimplify`, `lagrange`, `kernel`, `randmatrix`...
- **The old text screens** still used for a few things: some name prompts, menus of over 40 entries, Load session. They need a replacement first.
- **Saved sessions' script part**, so sessions saved by older builds still open.
- **Dead branches inside giac:** they take no flash, and removing them would make merges from upstream hard.
- `tests/`, the PC version, the fonts' sources and licenses (with the scripts that made the fonts, `add_upright_caps.py` too), `INST.md` and the script that made `INST.8xp`.

## How it was checked

Builds are reproducible, so removed dead code must leave the app byte-identical. That held for the smallest and the fullest pack set after 3,700 lines of dead branches went. Each later step was compared function by function, then with test build 10 as in [speed.md](speed.md).
