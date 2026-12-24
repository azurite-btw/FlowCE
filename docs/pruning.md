# Pruning

This fork keeps FlowCE only. The original repository, [tommyb3ll/FlowCE](https://github.com/tommyb3ll/FlowCE), still has everything listed here, and so does this one's history before the commits "Keep only what FlowCE needs". The table is of that first round.

| | Before | After |
|---|---|---|
| Tracked files, without giac | 737 | 618 |
| Lines in `src/`, without giac | 48,315 | 40,968 |
| Unused files in giac | 38 (28,600 lines) | 0 |
| Free flash (packs left out), before build 12 used some | 2.9 KB | 50.9 KB |

## Removed

- **KhiCAS + Flow**, the TI-84 look, the French texts, the spreadsheet, units, periodic table and plot viewer switches, and the classic screens the Focus interface replaced.
- **The script editor.** No menu opened it in this build. Programs can still be typed on the edit line.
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
- The shortcut `randbinomial` took above 1,000 trials: 11 KB, and it gave wrong values (`randbinomial(5000,0.5)` was 1537610289). All trials are now counted one by one, which is slower but right.

## Kept on purpose

- **The four packs** (series, vectors, statistics, differential equations) and `tools/dev/packs_build.sh`. Statistics with differential equations, the original's release set, was 143 KB over the limit with this toolchain before the last cuts. All four now fit at a slower setting: [remaining.md](remaining.md), Math packs.
- **Commands** useful in class, in no menu or not: `rank`, `kernel`, `basis`, `image`, `diag`, `horner`, `lagrange`, `l2norm`, the trig rewriting ones (`tan2cossin2`, `acos2asin`...).
- **Loops, `try` and drawing commands:** they are in the catalog.
- **The old text screens** still used for a few things: some name prompts, menus of over 40 entries, Load session. They need a replacement first.
- **Saved sessions' script part**, so sessions saved by older builds still open.
- **Dead branches inside giac:** they take no flash, and removing them would make merges from upstream hard.
- `tests/`, the PC version, the fonts' sources and licenses, `INST.md` and the script that made `INST.8xp`.

## How it was checked

Builds are reproducible, so removed dead code must leave the app byte-identical. That held for the smallest and the fullest pack set after 3,700 lines of dead branches went. Each later step was compared function by function, then with test build 10 as in [speed.md](speed.md).
