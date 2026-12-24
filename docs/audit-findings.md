# All audit findings (build 13)

Every finding of the nine audit areas, as each area reported it. [audit.md](audit.md) is the short ranked version, with what was
checked a second time and what is fixed; [remaining.md](remaining.md) lists what is still open. The same bug can appear under several areas. Files, pictures and scripts named below are in
`flowce-bench/tmp/audit/<area>/`, outside the repo. Line numbers are those of build 13.

## Index

**Answers and analyze**

- answers-1. HIGH, CONFIRMED (emulator, v13, k16, base): d/dx arcsin, arccos or arctan in Degrees resets the calculator, "RAM Cleared"
- answers-2. HIGH, CONFIRMED (emulator and PC): definite integrals with |...| or sqrt(square) are wrong, NEW since build 11 (giac 87139d5)
- answers-3. HIGH, CONFIRMED (emulator and PC): an antiderivative over a quartic treats any function on top as a constant
- answers-4. HIGH, CONFIRMED (emulator for the first and sin; PC for the rest): integrals in Degrees are wrong
- answers-5. MEDIUM, CONFIRMED (PC): analyze reports false facts
- answers-6. MEDIUM, CONFIRMED (emulator and PC): a divergent integral says "undefined"
- answers-7. MEDIUM, CONFIRMED: limits
- answers-8. MEDIUM, CONFIRMED: equations and inequalities
- answers-9. LOW, CONFIRMED: integrate(sqrt(x)/(x^4+1),x,0,inf)
- answers-10. LOW, CONFIRMED (PC)

**The CAS core (giac)**

- giac-1. Definite integrals with |...| give wrong values: the new sign cache confuses intervals
- giac-2. Derivative of asin, acos or atan in degree mode resets the calculator, RAM cleared
- giac-3. One integral uses all the memory: an endless polynomial division
- giac-4. (sqrt(quadratic)+c)/x^2 answers only "Done", even as a definite integral
- giac-5. Wrong antiderivative of 1/(x^4+1)^(3/2) and its relatives
- giac-6. Degree mode: wrong or contradictory definite integrals
- giac-7. A limit is 0 instead of -infinity
- giac-8. Divergent integrals of odd functions return 0
- giac-9. An internal function is printed as a limit
- giac-10. factor() is very slow when the end coefficients have many divisors

**Steps**

- steps-1. HIGH, CONFIRMED (PC and emulator). Wrong answers for integrals of |f| or √(f²) across a sign change (regression)
- steps-2. HIGH, CONFIRMED (PC and emulator), old. False algebra: a quadratic solved as if it were linear
- steps-3. HIGH, CONFIRMED (PC and emulator), old. Divergent integrals get a finite value in the steps
- steps-4. MEDIUM, CONFIRMED, old. `limit(f,x=a)`: wild memory read
- steps-5. MEDIUM, CONFIRMED (PC and emulator), old. A minus sign outside is dropped
- steps-6. MEDIUM, CONFIRMED (PC and emulator), old. `solve(diff(f,x)=0,x)` never solves the equation
- steps-7. MEDIUM, CONFIRMED, old. The last line of a definite integral can be wrong or show a false imaginary part
- steps-8. LOW, CONFIRMED, old
- steps-9. MEDIUM, CONFIRMED (emulator, builds 15 and 16). Steps are offered, then not shown (added after the audit)

**Graphs**

- graph-1. x^(1/4), x^1.5, x^pi, x^x are drawn as 0 for negative x. CONFIRMED, old
- graph-2. Degree mode: the curve is in radians, everything else in degrees. CONFIRMED, not checked in base
- graph-3. A solution added to a slope field is not drawn. CONFIRMED, regression (k16 too)
- graph-4. Cancelling a prompt in trace leaves part of its card on the graph. CONFIRMED, regression (k16 too)
- graph-5. Zooming where the traced curve is undefined: Zoom out loses the graph, Zoom in does nothing. CONFIRMED, old
- graph-6. False spikes near x = 0 on the classic limits. CONFIRMED, old
- graph-7. A curve disappears where e^u overflows, though its value is finite. CONFIRMED, old
- graph-8. An equation in y opens in a useless window, and its x range is ignored. CONFIRMED, old
- graph-9. The note of a key point shows at another point or on another curve. CONFIRMED, old by reading
- graph-10. The area moves to another curve but keeps the first one's integral. CONFIRMED, old
- graph-11. "Max and min on [a, b]" invents extrema across an asymptote. CONFIRMED, not checked in base
- graph-12. A zoomed parametric or polar curve loses its end, then vanishes. CONFIRMED, end missing is old
- graph-13. Tangent at a corner: `x = 0` for |x|. CONFIRMED, old
- graph-14. Key points of a fast wave stop part of the way. CONFIRMED, old
- graph-15. A line of an equation that factors is lost. CONFIRMED, old
- graph-16. A false line across the pole of an implicit equation. CONFIRMED, old
- graph-17. A crossing with a vertical line is "undefined". CONFIRMED, not checked in base

**Hands-on UI review**

- ui-review-1. Compiler bug: two calls never made. Functions of i broken (new in build 12), one-sided limits misdrawn (old)
- ui-review-2. ifactor ("Prime factors") returns the number itself
- ui-review-3. Degree mode: graphs and analyze stay in radians
- ui-review-4. Wide answers are cut on both sides with no sign of it
- ui-review-5. A tall problem overlaps its answer and the F4 chip
- ui-review-6. Graph after a graph draws y = x
- ui-review-7. F3 in a one-line form opens KhiCAS's character table and wrecks the screen
- ui-review-8. "undefined" shown for a missing operand
- ui-review-9. Signs missing from the math font: `7 mod 3` answers "1 3"
- ui-review-10. Menu items that cannot work
- ui-review-11. An answer too big to show is called "Done"
- ui-review-12. Cancelling "Save as" leaves alpha locked
- ui-review-13. A system with infinitely many solutions prints `seq[x = (-y+1)]`

**Drawing and history screen**

- drawing-1. High, CONFIRMED, new: Enter shows nothing for up to 49 s on whole numbers typed with many digits
- drawing-2. Medium, CONFIRMED, new: a white line stays under the status bar after switching from the calculus menu
- drawing-3. Medium, CONFIRMED, new: the waiting dots are drawn through the formula when an equation is graphed
- drawing-4. Medium, CONFIRMED, old: F4 on a history result changes the answer but not the screen
- drawing-5. Medium, CONFIRMED, old: F4 in the history, two faults
- drawing-6. Medium, CONFIRMED, old: each calculation leaks memory once the history is full
- drawing-7. Medium, CONFIRMED, old: a long answer is cut on both sides, with no sign of it
- drawing-8. Low, CONFIRMED (memory), old: kept layouts can hold about half of the free heap
- drawing-9. Low, PLAUSIBLE: status messages wider than their zone are cut at both ends
- drawing-10. Low, PLAUSIBLE, old: "no memory" fallbacks that cannot run

**Menus, forms, catalog**

- menus-1. The catalog offers 19 commands that do not exist in this variant. HIGH, CONFIRMED, old (the lexer conditions are not from builds 12 or 13)
- menus-2. In an application's form, vars, 2nd 0, apps and 2nd stat open KhiCAS's old screens and leave them there. HIGH, CONFIRMED for vars and 2nd 0, old (2nd 0 gives the same screen in k16 and in the original app)
- menus-3. Switching menus paints a line of garbage under the status bar, and it stays. MEDIUM, CONFIRMED, new in build 13
- menus-4. In a form, a menu opened from a menu is stacked on it and leaves pieces. MEDIUM, CONFIRMED for v13; the stacking is the same in k16
- menus-5. In a form and in the value prompt, F1 types `'` and F2 types `>`. LOW, CONFIRMED in v13, old code
- menus-6. trigcos, trigsin and trigtan give the expression back unchanged. LOW, CONFIRMED on the PC (trigcos on the emulator too)
- menus-7. The label "Limit n→∞" shows as "Limit n". LOW, CONFIRMED, also in k16
- menus-8. The catalog search cannot take `_` from the (-) key alone. LOW, CONFIRMED
- menus-9. `warm_shapes` can use a preview after it is freed. LOW, PLAUSIBLE (by reading)

**Typing and editing**

- input-1. Pasting past 2047 characters quits the app to the OS, without saving. HIGH, CONFIRMED (v13, k16)
- input-2. The caret vanishes after Ans, and up leaves the expression. HIGH (very common), CONFIRMED (v13, k16, base)
- input-3. Keys get very slow on a long number or name: quadratic width sums. HIGH for long lines, CONFIRMED (v13, k16)
- input-4. Heap overflow: steps of a line with 4 or more Ans. MEDIUM, CONFIRMED (code compiled with ASan)
- input-5. The same in analyze(). LOW, CONFIRMED (ASan)
- input-6. Typing `restart` and choosing Confirm does nothing. MEDIUM, CONFIRMED (v13, base)
- input-7. Ans of an answer of 400 characters or more gives "undefined". MEDIUM, CONFIRMED (v13, k16)
- input-8. Keys pressed while the calculator is off are typed. MEDIUM, CONFIRMED in the emulator only
- input-9. With a history entry selected, inserting does nothing, and F4 opens KhiCAS's old character table. MEDIUM, CONFIRMED (v13)
- input-10. Each new calculation leaks the oldest one once the history is full. LOW to MEDIUM, CONFIRMED (LeakSanitizer)
- input-11. Set time is often a minute early. LOW, PLAUSIBLE (computed with 32-bit floats, not run)
- input-12. Small

**Memory, saving, packaging**

- system-1. A session over about 8 KB is ignored at the start, then overwritten: HIGH, CONFIRMED, old
- system-2. A session that no longer fits in RAM is deleted instead of kept: HIGH, CONFIRMED, old
- system-3. A large variable is lost at the next start, and later answers are wrong: HIGH, CONFIRMED, old
- system-4. Every calculation replaces the user's Y2 in the calculator's own Y= list: MEDIUM, CONFIRMED, old
- system-5. A history of long lists makes the app quit without a message: MEDIUM, CONFIRMED, old (k16 too, one entry later)
- system-6. "Save as" replaces another session without asking: MEDIUM, CONFIRMED, old
- system-7. An archived session stops every calculation: LOW, CONFIRMED, old
- system-8. Config, 7: Quit does not quit: LOW, CONFIRMED (`t14.py`; not compared with older builds)
- system-9. The alpha lock stays on after "Save as": LOW, CONFIRMED in v13 (the `lock_alpha()` call is also in `main`)
- system-10. A failed conversion gives an incomplete build that says OK: LOW, CONFIRMED on the script alone, old
- system-11. By reading only: LOW, PLAUSIBLE

The short "Low" and "Small" lists inside the sections are not in this index.

## Answers and analyze (`answers`)

"Trial fix" means the fix was compiled in `fix/` against the PC objects and tested there. Nothing in the repo was changed.
In a trial build with fixes 1, 2, 3, 5 (tables) and 6, 1,344 corpus lines gave 2 changed answers, both corrections.
PC = `host/bin/hostgiac-worktree`; emulator = state v13.

#### answers-1. HIGH, CONFIRMED (emulator, v13, k16, base): d/dx arcsin, arccos or arctan in Degrees resets the calculator, "RAM Cleared"
- Where: `src/giac/kusual.cc:9652` (and 9665 for gradians).
- Reproduce: mode, 2 (Degrees on), clear, `diff(asin(x),x)`, enter. The TI home screen shows "RAM Cleared". `diff(atan(x),x)` does the same. On the PC all three segfault.
- Cause: the constant 180/pi (`rad2deg_e_symb`) is built with `&_prod`, a function's code address, where its neighbour `deg2rad_e` uses `&__prod`, the operator object. The first use reads code bytes as an object.
- Fix: `&__prod` on both lines, 2 characters, 0 bytes. Trial fix: 180/(sqrt(1-x^2)*pi) and so on, no crash.
- Old: in the original import.

#### answers-2. HIGH, CONFIRMED (emulator and PC): definite integrals with |...| or sqrt(square) are wrong, NEW since build 11 (giac 87139d5)
- Where: `src/giac/kgen.cc`, `abs_sign` (the four remembered signs).
- | Input | Answer | Correct |
  |---|---|---|
  | `integrate(sqrt((x-1)^2),x,0,3)` | -3/2 | 5/2 |
  | `integrate(abs(x^3-x),x,-1,2)` | 9/4 | 11/4 |
  | `integrate(sqrt(sin(x)^2),x,0,2pi)` (PC) | 0 | 4 |
  | `integrate(abs(x),x,0,1)`, then `integrate(abs(x),x,-1,0)` | -1/2 | 1/2 |
  | corpus arc length `sqrt(1+diff(2x^(3/2)/3-x^(1/2)/2,x)^2)` from 1 to 4 (PC) | [-31/6, 5.16667] | 31/6 |
- It is right in `ref/k14`, wrong in k15, k16 and now. The memory also survives from one calculation to the next.
- Cause: the key holds the variable's assumed interval as a `_LINE__VECT`, and giac's `==` on that type (`geo_equal`) compares geometric lines. All real intervals lie on one line, so [0,1] equals [1,3] and the sign of another interval is reused.
- Fix, before `const gen key=`: `for (unsigned i=0;i<v.size();++i) if (v[i].type==_VECT) v[i]=string2gen(v[i].print(contextptr),false);`. Trial fix: every line above is right. Only variables with an assumption pay for the print. Alternative: revert the memory.
- The project's own "answers unchanged" comparison did not catch it, although the arc length above is in `tools/hostgiac/exprs_*`/`corpus_*`: worth checking why.

#### answers-3. HIGH, CONFIRMED (emulator and PC): an antiderivative over a quartic treats any function on top as a constant
- Where: `answer.cc`, `biquad` (after `cn=ap2(_coeff,n,x)`).
- `integrate(exp(x)/(x^4+1),x)` gives exp(x)*sqrt(2)*ln(...)/8+..., whose derivative is not the integrand. Same for sqrt(x), sin(x), ln(x), abs(x), 2^x, x^(1/3) over x^4+1, and sqrt(x)/(x^4+16). 32 of 1,600 generated integrals, all of this shape; no other wrong antiderivative in radians.
- Cause: only the letters of the numerator are checked, and `_coeff(exp(x),x)` returns [exp(x)].
- Fix: `for (unsigned i=0;i<Nv.size();++i) if (!free_of(Nv[i],x)) return 0;`. Trial fix: exp(x)/(x^4+1) comes back as typed; 2/(x^4+5) still works. sqrt(x)/(x^4+1) then becomes "Done" (giac's answer is right but too long to print).
- Old: in main and in k14.

#### answers-4. HIGH, CONFIRMED (emulator for the first and sin; PC for the rest): integrals in Degrees are wrong
- `integrate(1/(1+x^2),x,0,inf)` gives 16200/pi = 5156.6 (pi/2 is 1.5708), with no angle typed. From 0 to 1: [8100/pi, 0.785398]. `integrate(sqrt(1-x^2),x,0,1)`: [45, 0.785398].
- `integrate(sin(x),x)` gives -cos(x), while diff(cos(x),x) gives -pi*sin(x)/180. 28 of 30 antiderivatives tested are wrong.
- Two causes. (a) FlowCE's tables (`table_integral`, `answer.cc:1441`) ignore the mode, giac alone gives -180*cos(x)/pi. (b) giac's own atan and asin antiderivatives are off by (180/pi)^2 or unconverted (`kintg.cc`).
- Fix: (a) `if (!angle_radian(contextptr)) return 0;` first in `table_integral` (trial fix works for tan; `weierstrass`, `table_definite` and `parts_table` need the same). (b) Smallest: evaluate an integral with no sin, cos, tan in it in radians, then restore the mode; its atan would need the note "radians". The docs only say the NEW rules were not checked in degrees.
- `limit(sin(x)/x,x,0)` in Degrees shows giac's raw "This function works only in radian mode Error".
- Old (k14 too). The new sqrt(tan) table adds one more case.

#### answers-5. MEDIUM, CONFIRMED (PC): analyze reports false facts
Same in k14 and k16 where compared.
| Function | Report | Truth | Cause, fix |
|---|---|---|---|
| ln(x)^2, sqrt(x)*ln(x), (x+1)/sqrt(x), x^x | domain x != 0; x-intercept (-1,0) for (x+1)/sqrt(x) | x > 0 | `test()` tries exactly x=-1, where ln(-1)^2 is real. Use `-1.13` for `-1`. Trial fix works |
| sqrt(sin(x)), ln(sin(x)), sqrt(cos(x)), sqrt(tan(x)), ln(cos(x)) | half the true period, defined everywhere | period 2pi (pi for tan), gaps | `period()` ignores a point where one side is undefined. Require both defined or both not. Trial fix works |
| sin(x^2), sin(abs(x)) | "decreasing" everywhere or on half the window, no or false extrema | many | `solve0` keeps only evenly spaced families and drops the others silently. In `fzeros`, send a trig argument not linear in x to `numroots` (not tried) |
| sin(1/x), cos(1/x), x*sin(1/x) | monotonic, no extrema, no zeros | infinitely many | the same; better a line saying it oscillates near 0 |
| x/ln(x), 1/ln(x), ln(x+1)/ln(x) | defined at 0; intercept (0,0) | x > 0 | 1/ln(0) evaluates to 0. `defat` should reject a point where a logarithm's argument is 0 (not tried) |
| abs(x-1)+abs(x+1) | decreasing for x < 1, local min (1,2) | constant on [-1,1] | rounding noise read as a sign in `chart`. Tolerance: "decreasing" is then right (trial value 1e-16 is for the PC; the calculator's floats need about 1e-6) |
| tan(x)-x | no x-intercepts | 0, about +-4.493 | `numroots`' scale is taken at a pole (1e16). Ignore values over 1e4 in it. Trial fix works |
| abs(sin(x)) | no x-intercepts | 0, pi | not traced |
| (x^2-2)/(x-sqrt(2)) | vertical asymptote | hole | not traced |
Report style, low: y-intercept `1/-4` for 1/(x^2-4).

#### answers-6. MEDIUM, CONFIRMED (emulator and PC): a divergent integral says "undefined"
- Where: `answer.cc`, `answer_after`, `msg="undefined"`.
- `integrate(1/x,x,-1,1)`, tan from 0 to pi, x from -inf to inf, sin from 0 to inf: "undefined", while 1/x^2 from -1 to 1 says "diverges (...)".
- Cause: the message for 0/0 is set first, and main.cc:824 then skips `answer_diverges`, whose undef branch is dead.
- Fix: add `!a.definite &&` to that condition. Trial fix: "diverges (the integrand is unbounded on the interval)". Old.

#### answers-7. MEDIUM, CONFIRMED: limits
- PC: `limit(sqrt(x^4+x^2)/x,x,0)` gives 1 (also emulator), `limit(sqrt(x^2-4x+4)/(x-2),x,2)` gives 1. The left limits are -1: neither exists. The one-sided calls are right, so a two-sided limit of a root could be checked with them.
- Emulator: `limit(x^(1/3),x,-8)` gives 1+i*sqrt(3), while (-8)^(1/3) gives -2. PC: `limit(1/x^(2/3),x,0)` says "does not exist: oo from the left, +infinity from the right" (it is +infinity); (x^3+x^2)^(1/3)-x at -inf does the same (it is 1/3). Cause: roots of x stay complex inside limit. analyze converts them (`realroots`, surd) and is right; the same could be done for a limit's input when `real_in`.
- PC: `limit((1/x)^x,x,0)` shows a raw error (right-hand limit 1); `limit(e^(1/x),x,0)` and x*cos(x) at inf show "undef".
- Old (k14).

#### answers-8. MEDIUM, CONFIRMED: equations and inequalities
- `sin(x)<2`: "no solution" (emulator); every x is one. `sin(x)>1/2` shows `x="// Unable to find numeric values solving equation...` (PC).
- Odd roots (emulator for the first): x^(1/3)=-2 "no solution" (-8); x^(2/3)=4 gives 8 only (-8 missing); (x-1)^(1/3)=-1 "no solution" (0); x^(1/3)<1 gives 0<=x<1 (x<1).
- sec, csc, cot are not brought to [0,2pi): cot(x)=1 gives pi/4 only (5pi/4 missing, emulator), sec(x)=2 gives -pi/3, pi/3. `trig_of` looks for sin, cos, tan before evaluation. sin(x)cos(x)=1/4 misses 13pi/12 and 17pi/12. In Degrees sin(2x)=1 gives 45 only.
- sin(x)=x/2: the middle root is shown as -9.01873e-20 on the calculator, not 0.
- Low: x^2<0.25 prints `((x>-0.5) and (0.5>x))`; [x+y=1,2x+2y=2] prints `seq[x=(-y+1)]`; abs(x)=x prints `x>0, x=0`.
- Old where compared.

#### answers-9. LOW, CONFIRMED: integrate(sqrt(x)/(x^4+1),x,0,inf)
- PC: endless recursion (14,000 frames through `bound_value`), stack overflow, k14 too. Emulator: still "Calculating" after 120 s; whether ON stops it was not tried.

#### answers-10. LOW, CONFIRMED (PC)
- `integrate(sin(x)^2/x^2,x,0,inf)` shows 1.57073 (1.57080): the last digits are wrong.
- `sum(x^n/n,n,1,inf)`: -1<x<1, but it converges at x=-1. (Series pack only.)
- `(1/8)^(-2/3)` stays (1/2)^-2; 2^x*2^x is shown as 2^(x+x); `5-+3` shows a function.

### Optimizations
None measured. The sign memory (finding 2) stays worth its cost once its key is right.

### Covered
All numeric checks use an own parser and evaluator (`gx.py`): 1,600 generated antiderivatives; 280 definite integrals against tanh-sinh quadrature; 352 limits; 174 equations by root scan; 109 inequalities by membership; 2,250 random expressions and derivatives (no wrong one in exact forms), 250 of them with F4's forms; 85 sums, systems, matrices; about 110 typed forms (implicit multiplication, spacing, complex numbers) read by eye; 50 inputs in Degrees; 244 analyses against a scan.
The new sqrt(tan) table (`sqtan4`, `over`) and its definite integrals: 10 forms, all right.

### Not covered
Ans and stored variables (main.cc), Simplify answers off, `cands` and `sqtan` as step text (steps.cc), `analyze_points` and `analyze_zeros` on graphs, analyze on the emulator (32-bit floats), analyze in Degrees, memory use, answers with several letters beyond a few.

## The CAS core (giac) (`giac`)

PC tests use `host/bin/hostgiac-worktree -k`. "Old" binaries: `intcheck/hostgiac-before` (before the integral rules), `ref/k14`, `ref/k15`, `ref/k16` (build 11).

### Findings

#### giac-1. Definite integrals with |...| give wrong values: the new sign cache confuses intervals
**HIGH, CONFIRMED (PC and emulator, v13). New: giac commit 87139d5; wrong in k15, k16 and v13, right in k14 and before.**
`kgen.cc`, `abs_sign` (key and `==key` comparison); `geo_equal`, `kgen.cc:7854`.

| Input | Answer now | Correct |
|---|---|---|
| integrate(abs(x^2-1),x,-1,2) | 0 (also on the emulator) | 8/3 |
| integrate(abs(x^2-1),x,-1,8) | -162 | 494/3 |
| integrate(abs(x^3-x),x,0,2) | 2 (in a file of several inputs) | 5/2 |
| integrate(abs(x),x,-2,-1), then integrate(abs(x),x,1,2) | 3/2, then **-3/2** | 3/2, 3/2 |
| after that, integrate(1/abs(x),x,1,2) | -ln(2) | ln(2) |

The error stays for later inputs of the session, until the 4-entry cache turns over. The table's sequences were run on the PC; the emulator run was the first row alone.
Cause: the key holds the assumption on x, whose interval is a `line[a,b]`. giac's `==` compares two `line` lists as geometric lines (`geo_equal`), and all real intervals lie on the same line: `line(-1,1)==line(1,2)` is true. So the sign found on [-1,1] is reused on [1,2].
Smallest fix: do not cache when a variable has an assumption (`if (v[i].type==_VECT) return sturmsign(s,false,contextptr);`), or put the bounds in the key as a plain list. The first loses the speed-up only under an assumption. Add the table above to the answer corpus: none of the 1,448 compared answers caught it.
Same comparison in `int_failed` (`kintg.cc`, `integrate0`, `equalposcomp`): an integrand that failed on one interval counts as failed on another in the same input. PLAUSIBLE, no wrong result found; the harm would be a decimal instead of an exact value.

#### giac-2. Derivative of asin, acos or atan in degree mode resets the calculator, RAM cleared
**HIGH, CONFIRMED (emulator v13 for asin; PC segfault for asin, acos, atan, atan(x^2)). Old: k14 and the main sources have it.**
`kusual.cc:9652` (and the same for grad, `rad2grad_e_symb`).
Keys: mode, 2nd line (Degrees), enter, clear, window, 3, 2nd sin, x, ), enter. The screen shows "Validating OS", then "RAM Cleared".
Cause: `define_alias_ref_symbolic( rad2deg_e_symb ,(size_t)&_prod, ...)` stores the address of the function `_prod`, not of its operator object `__prod`, so code bytes are used as a pointer. `deg2rad_e_symb` just below has `&__prod`.
Fix: `&__prod` in both lines (2 characters, no flash). Not rebuilt or tested here.

#### giac-3. One integral uses all the memory: an endless polynomial division
**HIGH, CONFIRMED. Old: k16, k14 and hostgiac-before do not finish either.**
This is the process stopped at 4.4 GB. It is one problem, not accumulation: `integrate((sqrt(-4*x^2-6*x+3)-1)/x^2,x)` (line 243 of `memory-hog.in`). Alone it passes 1.46 GB in 13 s, in the current build and in k16. The other 246 lines, run 50 at a time, peak at 12 MB. On the emulator the app is gone within 60 s and the OS home screen shows.
Same behaviour: `integrate((5*x+5)*sqrt(-4*x^2+x/2-1)/(x-1)^3,x)`, and the definite version from 1/8 to 1/4. Timeouts, memory not measured: `(sqrt(-9x^2+3x-3)+1)/(x+1)`, `(sqrt(-3x^2+3x-4)+3)/(x+1)`, `(sqrt(-3x^2-2x-4)+1)/(x+1)` (their roots are never real).
Path: `integrate_sqrt` (kintg.cc:1314) > `integrate_rational` > `sqff` > `gcdheu` > `TDivRem` (`poly.h`, `while (a_max >= b_max)`). The quotient keeps growing; the likely reason is a leading term with roots in it that cancels but is not recognised as 0.
Fix: (a) in `TDivRem`, return false when the new leading index is not smaller than the last one: ends the loop for every caller. (b) finding 4's fix avoids this path. Alone, `sqrt(-4x^2-6x+3)/x^2` takes 2 ms.

#### giac-4. (sqrt(quadratic)+c)/x^2 answers only "Done", even as a definite integral
**MEDIUM, CONFIRMED (PC). Old.**
`integrate((sqrt(x^2+3x+3)-1)/x^2,x)` and the same from 1 to 2 print "Done"; so do x^2+2x+3, x^2+4x+5, x^2-2x+3 and 4x^2+x+3. Typed as two terms, `sqrt(x^2+3x+3)/x^2-1/x^2`, the answer is short and exact.
Cause: `sqrt_quadratic` refuses a sum of root and non-root terms, so the old substitution runs and its answer passes the size limit of 256 (`main.cc`, `taille(g,256)`).
Fix: `integrate_sqrt` already splits the integrand into alpha + beta*root; pass the root part to `sqrt_quadratic` there. A few lines; also avoids finding 3 for these inputs.

#### giac-5. Wrong antiderivative of 1/(x^4+1)^(3/2) and its relatives
**MEDIUM, CONFIRMED (PC). (x^4+1)^(-5/4) is wrong in the oldest binary too.**
Answers of the form (integral of 1/(x^4+1)) times the remaining root, as if the root were constant. Slope at x=0.8 against the integrand:

| Integrand | Slope of the answer | Integrand |
|---|---|---|
| 1/(x^4+1)^(5/4) | 0.402 | 0.651 |
| 1/(x^4+1)^(3/2) | 0.141 | 0.598 |
| 1/(x^4+1)^(7/4) | -0.080 | 0.548 |
| x^2/(x^4+1)^(5/4) | 0.368 | 0.417 |
| 1/(x^4+2)^(5/4) | 0.267 | 0.333 |

From 0 to 1 the decimal is right (0.840896 for the first), so only the formula is wrong.
Place: `integrate_id_rem`, f(u)*u' loop, after the call at kintg.cc:3082 has integrated 1/(x^4+1). The exact line was not isolated.

#### giac-6. Degree mode: wrong or contradictory definite integrals
**MEDIUM, CONFIRMED (PC). Old; a wider form of the limit noted in speed.md.**
Integral of 1/(1+x^2) from 0 to 1: `[8100/pi, 0.785398]`. 1/sqrt(1-x^2) from 0 to 1: `90` (1.5708). sqrt(4-x^2) from 0 to 2: `[180, 3.14159]`. atan(x)/x from 1 to 2: "diverges" (finite).
Smallest fix: integrate in radians when the integrand has no trigonometric function, or say that calculus needs radians.

#### giac-7. A limit is 0 instead of -infinity
**MEDIUM, CONFIRMED (PC). Old.**
`limit((sqrt(x)-sqrt(x^2+x))/(atan(x)+1),x,inf)` gives 0; at x=1e8 the expression is -3.9e7. Without the denominator, -infinity is right.

#### giac-8. Divergent integrals of odd functions return 0
**LOW, CONFIRMED (PC). Old.**
`integrate(x*sec(2x),x,-2,2)` gives 0.0 and `integrate(x/cos(x)^2,x,-pi,pi)` gives 0. Both diverge; tan(x) from -2 to 2 is correctly "undefined".

#### giac-9. An internal function is printed as a limit
**LOW, CONFIRMED (PC). Old.**
`limit(((x^3+1)^(1/3)-atan(x))/(x*sin(1/x)+1),x,+inf)` prints `(_x)->...`. With `inf` it gives +infinity.

#### giac-10. factor() is very slow when the end coefficients have many divisors
**LOW, CONFIRMED on the PC only.** `ksym2poly.cc`, `rational_root`, `refactor_into`.
`factor(720720*x^4+x+720720)`: 312 ms on the PC, against 0.2 ms for x^4+x+1; `5040*x^4+x+5040`: 15 ms. Every ±p/q is tried, without skipping p/q not in lowest terms, and ON is not checked. An irreducible factor of degree 3 or more is also factored a second time.
Fix: skip pairs with gcd(p,q)>1 and stop on `interrupted`. The 24-bit bugs it worked around seem fixed since (invmod, powmod, gcd), so the whole pass may be removable; that needs a test on the emulator.

### Optimizations
- Findings 3 and 4 (one change): from never finishing to about 2 ms on the PC for that family.
- Finding 10: about half the tries or fewer skipped (estimate); removing the pass saves its flash too.
- Slow on the PC: definite integrals of atan(x^2+1)/x and /x^2 over ranges holding 0 (420 to 930 ms, against 0.6 ms from 1 to 2). They diverge at 0; checking for the pole first would avoid it.

### Covered
- Read: the changes since main in the giac files; the two lexer tables and kdisplay.cc were not read.
- About 870 generated antiderivatives (derivative compared at 11 points), 700 definite integrals (against tanh-sinh quadrature), 240 factorizations (value, and text against hostgiac-before), 440 limits, 300 simplifications, 15 cases with parameters or double integrals.
- No wrong formula found from `sqrt_quadratic`, `genus_root`, `genus_rule`, `log_residue`, `trig_residue` or the swap of double integrals. The claims of "no formula" were checked by reading the argument, not by an independent program.

### Not covered
- Real time on the calculator, except that findings 1, 2 and 3 were seen in the emulator.
- 32-bit float and 24-bit int effects: the PC build has neither. `polish`, `invmod`, `powmod` and the acos change were only read.
- Complex mode, ON pressed in the middle, leaks and memory errors (no AddressSanitizer build used).
- None of the proposed fixes was built or tested.

## Steps (`steps`)

"PC" is `host/bin/hostgiac-worktree`. "Emulator" is state `v13`. "Old" means the same in `k16` unless said otherwise.
Everything is CONFIRMED on the PC unless marked otherwise.

### Bugs, worst first

#### steps-1. HIGH, CONFIRMED (PC and emulator). Wrong answers for integrals of |f| or √(f²) across a sign change (regression)
- Where: `src/giac/kgen.cc` `abs_sign` (about l.3870), with `geo_equal` (l.7854) as the trap. Found from the steps, but the answer itself is wrong.
- Reproduce: `integrate(abs(x^3),x,-1,1)` gives 0 (true 1/2); `integrate(abs(x^2-x),x,-1,2)` gives 3/2 (true 11/6); `integrate(sqrt(sin(x)^2),x,0,2pi)` gives 0 (true 4). All three seen on the emulator. PC only: `integrate(sqrt(x^2),x,-1,1)` gives 0 (true 1).
- How often: of 417 generated integrals of this kind, 48 are wrong now and 5 in `ref/k14`. In 43 cases only the current build is wrong.
- Since: right in `ref/k14`, wrong in `ref/k15`, `ref/k16` and now. That interval contains giac commit 87139d5 "Sign checks remember the last four signs", which added the memo. So it is older than builds 12/13.
- Cause: the memo's key holds the variable's assumption, and the assumption holds its interval as a `_LINE__VECT` (subtype 6). `==` on two such vectors asks whether they are the same geometric line. All real intervals lie on the real axis, so [-1,0] "equals" [0,1], and the sign found on the first piece is reused on the second. A gdb trace shows the first search, the subtype 6 comparison, then the remembered sign.
- Smallest fix: do not use the memo when a variable's value is a `_VECT` with subtype `_ASSUME__VECT`. If that loses the speedup on ln|1/cos t + tan t|, compare the interval bounds one by one instead. Not built or timed.
- PLAUSIBLE, same trap: `int_failed` in `kintg.cc:3443` compares its key the same way, so "no formula" on one interval may be reused on another. An integral that works on one piece only would prove it.

#### steps-2. HIGH, CONFIRMED (PC and emulator), old. False algebra: a quadratic solved as if it were linear
- Where: `steps.cc` `el_lin`, first line (about l.5676): `if (dep(D(D(evs(l,r),X),X))) return false;`
- Reproduce: `solve(ln(x^2-3)=2,x)` shows "2xx = e²+3" from x²−3 = e² (seen on the emulator), then x = (e²+3)/(2x). `solve(ln(x)+ln(4-x)=1,x)` shows (−x²+4x)/(−2x+4) = e/(−2x+4), then x = e/(−2x+4). Also `solve(3^(x^2-2)=4,x)`, `solve(2^(x^2+x)=5,x)`, `solve(e^(x^2-x)=3,x)`, `solve(log(x)+log(x+3)=1/2,x)`.
- The right roots then appear from nowhere in the "Check" step. The final answer is right.
- Cause: the test for "linear" asks whether the second derivative depends on x. For x² it is the constant 2, so it passes.
- How often: about 70 of the 6,929 problems run (a text search), mostly log equations.
- Smallest fix: `if (!is_zero(D(D(evs(l,r),X),X))) return false;`. A few bytes. These problems then need the quadratic formula with a constant such as e, or they get no steps (as `solve(x^2+x=e,x)` today; `=pi` works).

#### steps-3. HIGH, CONFIRMED (PC and emulator), old. Divergent integrals get a finite value in the steps
- Where: `steps.cc` `one_`, the F(b)−F(a) step.
- Reproduce: `integrate(1/x^2,x,-1,1)`: the steps end at −2, while the answer box says "diverges (the integrand is unbounded on the interval)". Also 1/x³ on −1..2 (3/8), 1/(x−1) on 0..3 (ln 2), tan x and sec²x on 0..π (0).
- How often: 49 of the generated definite integrals.
- Cause: nothing checks for a pole inside the interval.
- Smallest fix: when the console's answer is "undefined" or "diverges" and the integral has bounds, end with a step saying the integrand is unbounded inside. `answer_diverges` (`answer.cc`, about l.4506) already knows it.

#### steps-4. MEDIUM, CONFIRMED, old. `limit(f,x=a)`: wild memory read
- Where: `steps.cc:7274`, `arg(*in0)[1]`.
- Reproduce: `limit(sin(x)/x,x=0)` or `limit(exp(-1/x),x=0,1)`. The console offers steps. The PC crashes; the emulator said "No steps for this one" and went on (one try), so on a calculator the result depends on what is in memory.
- Cause: the code takes the second argument for a name, but it is `x=0`.
- Smallest fix: before this block, rewrite `limit(f,x=a[,d])` as `limit(f,x,a[,d])`. That also gives this syntax its steps.

#### steps-5. MEDIUM, CONFIRMED (PC and emulator), old. A minus sign outside is dropped
- Where: `steps.cc` `dsteps` (about l.1062), `if (u==at_neg) return evn(dsteps(a));`, and the same in `isteps`.
- Reproduce: `diff(-sin(x),x)` has one step, d/dx sin x = cos x; the answer is −cos x. Also `diff(cos(x),x,2)`, `diff(1/x,x,2)`, `integrate(-x*e^x,x)`.
- Related: `diff(x^3,x,4)` ends at 6 while the answer is 0.
- Smallest fix: after such a result push one closing line, `S(R_EQD,f,r)` and the integral equivalent.

#### steps-6. MEDIUM, CONFIRMED (PC and emulator), old. `solve(diff(f,x)=0,x)` never solves the equation
- Where: `steps.cc:7291` (`R_PART`) and the closing line after it.
- Reproduce: `solve(diff(x^3-3x,x)=0,x)` differentiates, then jumps to `solve(...) = list[-1, 1]`. There is no step for 3x²−3 = 0, and the internal word `list[` is shown.
- Smallest fix: after the inner derivative, run the equation steps on the result. At least print x=−1, x=1 instead of the list.

#### steps-7. MEDIUM, CONFIRMED, old. The last line of a definite integral can be wrong or show a false imaginary part
- Where: `steps.cc`, about l.4398, `val=dec_?evf(val):_simplify(val,CTX)`.
- Wrong value: `integrate(sqrt((3x-1))/sqrt(2x+3),x,2,3)` ends at −10.76 (true 0.8989); `integrate(sqrt(x^2+3x+6),x,0,pi)` ends at 0.406 (true 11.514). These 2 were found among the definite integrals run. In the first, giac's `simplify` itself changes the value; typing it gives the same wrong number.
- False imaginary part: `integrate(x/(x^2+2x+2),x,2,3)` ends with + i(…), where the bracket is 0. About 60 generated cases.
- Smallest fix: keep the simplified value only if it agrees numerically with the one before, and has no i when that had none. A few dozen bytes by estimate.

#### steps-8. LOW, CONFIRMED, old
- √(x²) becomes x in steps: `integrate(sqrt(x^2),x)` shows x²/2 (answer x|x|/2); `diff(sqrt(x^2),x)` shows 1.
- `bounded_function(2)` is shown for ∫sin x on 0..∞, and `rootof([[...]])` for ∫tan(x/2)²cos(x/2).
- Equations without real roots: `solve(cos(x)=2,x)` steps say "no solution", the answer box gives x=1.31696*i.
- `solve(sin(x/2)=-1/2,x)` ends with "The solutions in [0, 2pi): none" (true), while the answer lists −π/3 and 7π/3.

#### steps-9. MEDIUM, CONFIRMED (emulator, builds 15 and 16). Steps are offered, then not shown
Reported by the user with `x^2+2x-63x=456`, after the audit.
- Reproduced when x holds a value: after `5→x`, the answer is "−280=456", "steps enter" is offered, and Enter says "No steps for this one".
  With x free the seven steps show: typed or pasted, after F4, a second time, in degrees, and with a long history.
- A scan of the step corpora on the PC: steps are offered for 132 integrals and 2 sums that have none
  (`integrate(1/(sqrt(4x-x^2)+1),x)`, `sum((k/n)^3*(1/n),k,1,n)`). The chip looks only at the command's name, since knowing would take working them out.
- Since build 16 the chip goes after the first failure. It is still offered the first time.
- Build 17: the reported case is fixed. Of 134 problems, 31 have steps, 43 are no longer offered, 60 still are ([remaining.md](remaining.md)).
- To fix: when the unknown holds a value, solve for it anyway or say so, and offer no steps for a relation without an unknown.

### The pixel at (217,217)
Harmless, no fix needed. Repeated on the emulator, `v13` against `k16`: after the first down one pixel differs by one shade (palette 185 against 129), and after the second down none.
The pixel is on an integral sign. `ui_seg16` starts at the first row inside the clip and adds a rounded step per row, so the edge shade can depend on where a paint band starts. Build 13 starts its bands at other rows. A Python copy of that arithmetic changes shade in 13,035 of 181,664 row/start pairs. I infer this cause from the code and that model; I did not trace the pixel itself.

### Build 13 painting (`turn`, `light`, `paint`, `scroll_bar`, `v0`/`v1`)
No bug found.
- By reading: an interrupted paint leaves `v0`/`v1` at finished rows, and the loop calls `turn` again after any key, even one that moves nothing.
- By test: 80 random bursts of quick left/right on three pages, each settled screen compared with the same part reached slowly. 79 were identical and 1 differed by a single pixel at (17,125); I did not look into that one.
- Up/down bursts were not tested. Nine slow downs ended on the same screens as `k16`. In an earlier run three of the middle screens differed; they did not on repeating with longer waits.

### Builds 12/13 changes in `steps.cc`
No lost step found. Corpora (3,119 problems): 3 differ from `k16`, all fine. Generated (3,810): the same text as `k16` apart from times.

### Optimizations
- `integrate(ln(2x+1)*sec(x),x)`: 3.9 s on the PC, then no steps. `integrate(sec(2x)^3*sec(x/2),x,0,pi/2)`: over 10 s on the PC. Both are rare. A lower search budget for products with sec would help; gain not measured.
- Other problems took at most about 0.5 s on the PC. None hit the 1.5 GB cap.

### No steps, though common in courses (old)
`solve(x^2+x=e,x)`, `solve(x^2=e,x)`, `sum(k^2,k,1,n)`, `quo(...)`, `rem(...)`, `integrate(x^4*sqrt(1-x),x)`, `integrate(sqrt((2t)^2+(3)^2),t,0,2)`, `integrate(sqrt(x^2-x),x)`, `integrate(tanh(2x),x)`, `integrate(x^2/(x^2+x+1)^2,x)`.

### Covered
- 6,929 problems through the step engine on the PC. Step lines and last lines of integrals, derivatives, limits and sums checked by a numeric script; flagged ones read by hand.
- 658 `solve` problems: roots put back in the equation, last steps compared with the answer.
- A few series, sums and divisions read by hand.

### Not covered
- A real calculator; the fixes above (none was built); time on the calculator.
- `STEPS_METHOD` 1 and 2, implicit derivatives and the applications beyond what the corpora hold.
- ODEs have no steps.

## Graphs (`graph`)

`focus_graph.cc` has no uncommitted change: nothing here comes from builds 12 or 13. "Regression" means that the `speed`
branch has it (also seen in `k16` where noted) and the original app (`base`) does not. "Old" means also seen in `base`.
The pictures named are in this folder. To repeat a scene: `. ./env.sh`, then
`python3 g.py out.png 'formula|keys @'` (`@` takes a screenshot; F1 to F5 are `y= window zoom trace graph`).
Fixes were not built or tested. Their flash costs are guesses.

### High

#### graph-1. x^(1/4), x^1.5, x^pi, x^x are drawn as 0 for negative x. CONFIRMED, old
- `focus_graph.cc:200` (`O_POW`). Pictures h1, h2.
- `plot(x^(1/4))`: a line on the x-axis for x < 0. The table shows 0 at -4 to -1, and trace shows `x = -0.19 y = 0`. All should be undefined. `(x^2-4)^(1/4)` gets a flat floor from -2 to 2. `x^(3/2)` is right (it reaches the program in another form).
- Cause: `powf` of a negative base and a non-integer exponent returns 0 on the CE, not NaN, so `fin` accepts it.
- Fix: in `O_POW`, return NAN when the base is < 0 and the exponent is not an integer. About 40 bytes.

#### graph-2. Degree mode: the curve is in radians, everything else in degrees. CONFIRMED, not checked in base
- `:139-166` (`qsin`, `fun1`) against `exact_at` `:1546`, `slope` `:1739`, `kpt_find`. Pictures l1, m2.
- Config > Degrees on, `plot(sin(x))`, trace, Enter, 90: the readout says `x = 90 y = 0.894` and under it `Point (90, 1)`. The tangent at 0 is `y = 0.01745x`, visibly not tangent to the curve drawn. `Graph f' too` on x*sin(x) draws a wrong f'.
- Fix: either put the graph in radians while it is open (set giac's angle mode in `focus_graph_input`, restore it on every exit), or scale the arguments of sin, cos, tan and the results of asin, acos, atan in `comp`. The first is smaller; the second respects the setting, and then "Trig" zoom needs -360 to 360.

#### graph-3. A solution added to a slope field is not drawn. CONFIRMED, regression (k16 too)
- `:621-622` (`pmap`), `:1658-1670` (`fpoints_menu`). Pictures l2 (v13), n1 (k16), m3 (base draws it).
- `plotfield(x-y,[x,y])`, F3, Enter, 0, Enter, 1, Enter: the dot at (0, 1) and its readout, no curve. It also stays missing after tracing and panning, until a zoom.
- Cause: the view has not moved and `psw` is set, so `pmap(false)` returns before mapping the new curve. `PM_` for it is uninitialized memory, which a pan then shifts.
- Fix: `pv_.w = 0;` after `solve_ode(NC_)`. A few bytes.

#### graph-4. Cancelling a prompt in trace leaves part of its card on the graph. CONFIRMED, regression (k16 too)
- `:1284-1294` (bands skipped), `redraw` `:1505`. Pictures b1, b2, p1; clean in base (b3, p2).
- `plot(x^2)`, F1, Enter, CLEAR: the top of "Value at x =" stays on the graph. The same with F3 1, F5 4 and F2 7 then CLEAR, and with "Not defined there". It happened every time.
- Cause: `redraw()` before the prompt clears the bits of `stale_`; the card is then drawn over those bands, and the next `paint(false)` skips them as unchanged.
- Fix: `stale_ = 255;` at the end of `ask()` (every return). A few bytes.

#### graph-5. Zooming where the traced curve is undefined: Zoom out loses the graph, Zoom in does nothing. CONFIRMED, old
- `:1417-1425` (`zcenter`), `zoom_menu` `:1512-1515`, `hold` `:1456`. Pictures e2, h2, d1.
- `plot(ln(x))`, F1, left 9 times (x = -0.6), F2 2: the curve, the x-axis and every y number are gone. Only another zoom preset brings them back. At the same place `+` and F2 1 do nothing.
- Cause: `cy` is NAN. `zoom_at` computes with it (`hold` resets the y range afterwards, the menu does not), and its precision limit compares with NaN.
- Fix: in `zcenter`, set `cy = y` only when `ok`. The line can become `if (ok) { cx = x; cy = y; } else if (!KIND_) cx = x;`. No cost.

### Medium

#### graph-6. False spikes near x = 0 on the classic limits. CONFIRMED, old
- `qsin` `:139`, `quick_` `:403`. Pictures a1, b2, b3.
- `plot((x-sin(x))/x^3)`: two vertical lines off the top at x = 0 (the limit is 1/6). `plot((1-cos(x))/x^2)`: a spike above 0.5.
- Cause: the table's error of 3e-5 is divided by x^3 or x^2.
- Fix: do not use the table when the program also has a negative power or `O_INV` (one flag set in `comp`). The cost is time: such graphs, tan(x)/x included, go back to `sinf`. A cheaper choice is to use `sinf` only for |u| < 0.5.

#### graph-7. A curve disappears where e^u overflows, though its value is finite. CONFIRMED, old
- `:159` with `:202`. Picture a1 (base: e1).
- `plot(1/(1+exp(x^2)))`: nothing for |x| > 9.42, where the value is 0. By the same path, logistic curves stop where their exponential passes 88.7, and trace and table would say "undefined" (not run).
- Fix: `case F_EXP: return u > 88 ? 1.6e38f : expf(u);`. Then 1/(1+e^u) is 0 or nearly so. A quotient of two overflowing exponentials would become 1: a known limit to note. About 20 bytes.

#### graph-8. An equation in y opens in a useless window, and its x range is ignored. CONFIRMED, old
- `run` `:1980-1994`, `focus_graph_input` `:2301`. Pictures c1, e1, j1.
- `plot(y=x^2)`: x from about -460 to 460, a slit. `plot(y=x^3)`: x to about 18,000, a vertical line. `plot(y=x^2,x=-3..3)`: the same slit. `plot(y=tan(x))`: noise. The same functions without `y=` open well.
- Cause: the extent over x from -20 to 20 (y up to 1e4) is fitted with equal units.
- Fix: use the `eqs` window only when an equation is a real relation (a flag set in `add_eq` when it does not return at `:2096-2097`), and when no range was typed.

#### graph-9. The note of a key point shows at another point or on another curve. CONFIRMED, old by reading
- `shown_note` `:899`, `note_x`. Pictures m1, b1, d1.
- `plot(x-30)`, F3 5, then trace right until the view recenters: `x = 9.03 y = -20.97`, with `y-intercept (0, -30)` under it. `[sin(x),x^2/4]`: jump to a zero, then Down: the red curve at y = 120.9, with `Zero (-7*pi, 0)`.
- Cause: the note is tied to a pixel column, not to x and the curve.
- Fix: keep `note_t = tx` and the curve's number for every kind, and compare those. It also makes `note_x` a simple flag.

#### graph-10. The area moves to another curve but keeps the first one's integral. CONFIRMED, old
- `:1303-1312`, `fan_of` `:841`. Pictures e2, h2.
- `[5-x,x^2]`, F5 4, 0 to 2, F1, Down: the region under x^2 is shaded, the readout still says `Integral = 8` (it is 8/3).
- PLAUSIBLE, same cause: with data points (Statistics) and one curve, Down to the points makes `tf == NF`. `F.y[tf*UI_W+c]` is then the zeroed rows of an unused curve, so it shades from the top of the screen to the axis. With 6 curves it reads past `y`. Would prove it: a fitted curve, F5 4, F1, Down.
- Fix: remember the curve the area was made for, and use it in place of `tf`.

#### graph-11. "Max and min on [a, b]" invents extrema across an asymptote. CONFIRMED, not checked in base
- `extrema_on` `:1604-1634`. Picture c2.
- `plot(1/x)`, F3 3, -1 to 1: `Absolute max (1, 1)` and `Absolute min (-1, -1)`. There are none.
- Fix: when one of the zeros or undefined points of f' strictly inside [a, b] has no value (`exact_at` false there), say "Not continuous on [a, b]". A jump where f is defined would still pass.

#### graph-12. A zoomed parametric or polar curve loses its end, then vanishes. CONFIRMED, end missing is old
- `psample` `:521`, `ps_seg` `:490`. Pictures d2, e1, p1; numbers from `ps.py`.
- Circle `plotparam([5*cos(t),5*sin(t)],t,0,2*pi)` zoomed at (5, 0): the part just below the x-axis is missing at 2.6 units wide. Window 3.43 to 3.46 by 3.61 to 3.63, trace at t = 0.81: the dot alone on an empty screen.
- Cause: each step can put a few points more than its share, so the last ones find the 400 places full. The points are also shared over all of t, whatever the view: the chord's error is 1.2 px at 0.7 wide, 8.5 px at 0.1, 28 px at 0.03.
- Also, by reading: at very deep zoom `seg16` `:828-829` can overflow its 32-bit product (dx up to 655,360 times dy up to 206,848).
- Fix: in `ps_seg`, do not split a step with both ends beyond the same side of the view. This gives the points to the part in view and cures both, but a pan then needs a new sampling when it leaves the part sampled (as the slope fields do). A smaller repair for the end only: subtract 4 from the share.

#### graph-13. Tangent at a corner: `x = 0` for |x|. CONFIRMED, old
- `:1231-1239`, `line16` `:1769`. Pictures f1, h2.
- `plot(abs(x))`, F5 1: `Tangent x=0`, a vertical line. There is no tangent there.
- Cause: any slope that is not a number is taken as vertical.
- Fix: for a function, call it vertical only if |f(x+h) - f(x)|/h grows as h shrinks (h and h/16), else show "No tangent here".

#### graph-14. Key points of a fast wave stop part of the way. CONFIRMED, old
- `:692` (40 at most), `:768` (12 periods). Pictures d2, e1.
- `plot(sin(5*x))`, F3: the zeros and maxima stop at x = 2.5, and only the two leftmost minima are marked. They are also not worked out again after a pan (by reading: `kpt_find` runs once), so 2nd left/right stop at the edge of the first view.
- Fix: start `k` at the period nearest the middle of the view and go outward, all kinds of a period together. Clear the points when the view has moved by more than its width.

#### graph-15. A line of an equation that factors is lost. CONFIRMED, old
- `add_eq` `:2104-2113`. Pictures c1, h2.
- `x*y=x` draws y = 1 without x = 0. `(x-1)*(y-2)=0` draws y = 2 without x = 1.
- Cause: solving for y divides by a factor in x alone.
- Fix: take the gcd of the coefficients in `cf`; if it depends on x, add its real zeros as vertical lines. A giac `gcd` call, about 100 bytes.

#### graph-16. A false line across the pole of an implicit equation. CONFIRMED, old
- `implicit` `:1066-1072`. Pictures c1, h2.
- `y^3=1/x` crosses from the lower branch to the upper one through x = 0. `tan(x*y)=1` draws its asymptotes too.
- Cause: a sign change through infinity counts as a zero.
- Fix: for equations with `O_INV`, tan or a negative power, evaluate F at the crossing and skip it when |F| there is larger than at both corners. One more evaluation per cell crossed, for those only.

#### graph-17. A crossing with a vertical line is "undefined". CONFIRMED, not checked in base
- `kpt_find` `:783`. Picture n2.
- `[x=2,y=x^2]`, F3 6 (`(2, 4)` Crossing): trace says `x = 2 y = undefined`, on the vertical line. In the order `[y=x^2,x=2]` it is right.
- Cause: `val` is NAN for the vertical line, and `!(NaN > ...)` is true.
- Fix: skip `fin(VX[i])` in that loop.

### Low

18. **Equations drawn as such: F3, F4, F5 say "Fit a curve first"**, a message meant for Statistics (`:2053-2055`; pictures d2, e1). `x^3+y^3=6*x*y`. The grid cannot be turned off there. Fix: "Not for this kind of equation" when `NI`. CONFIRMED, old.
19. **"Points: a solution through a point first" is cut at both ends** in the status bar (`:2046`; picture l2). Fix: "Add a solution first". CONFIRMED, old.
20. **Value at x = -8 on x^(1/3): "Not defined there"**, while the curve, trace and table give -2 (`exact_at` `:1546`; picture b1). Fix: when giac's value is not real but `val` is, use `val`. CONFIRMED.
21. **Jumps drawn as vertical lines**: sign(x), floor(x), piecewise (`joined` `:337-342`; pictures f1, j1). The halfway value equals one side, so it counts as between. Fix: halve 5 more times and refuse when the gap has not shrunk. CONFIRMED, old (m3).
22. **Integral from 2 to 0 of x^2 shows 8/3**, not -8/3 (`:1927`, the limits are swapped before `int_note`; picture o1). Fix: swap only `area_a`, `area_b`. CONFIRMED.
23. **Window with min above max is ignored without a word** (`:1523`; picture f2). The prompts also do not show the present values, so one limit cannot be changed alone. CONFIRMED.
24. **sin(x)=0 draws only x = 0 and x = pi** (`:2099`; picture c1). CONFIRMED.
25. **`Graph f' too` again** adds the same f' again until six curves, then does nothing and says nothing. Past four colors it also replaces `EQ_` of the traced curve, so crossings would be wrong (the last by reading) (`:1933-1940`; picture n2).
26. **Inequalities in x and y** are refused with "one letter, 4 curves at most" (`main.cc`; picture j1). Not supported, but the message misleads. `erf(x)` gets the same text.
27. **Lemniscate r = sqrt(cos(2t))**: two of the four branches stop short of the pole (`ps_seg`: domain ends are halved 4 times only; picture d1). CONFIRMED.

### Slow, and gains

| What | Time measured | Idea | Gain (estimate) |
|---|---|---|---|
| `tan(x*y)=1`: open, pan, zoom | 10.9, 12.9, 13.5 s | a pan evaluates every cell again: keep the corners' signs, shift by whole cells | most of a pan |
| Key points of `y^2=x^3-x` | about 30 s | the lower half is minus the upper: analyze once, mirror | about half |
| `x!`: open, zoom | 5.5, 4.1 s | not compiled, giac at each point | rarely used |
| `piecewise` of 3 parts: open, zoom | 3.1, 1.3 s | compile comparisons, `when`, `piecewise`, `sign` | open near 1 s, about 400 bytes |

- Dead code: `vg` is never true (`:1224`, `:1363-1368`, `vl` in `:1221`): the velocity arrow cannot be shown. Removing it saves about 200 bytes and shortens the band loop.
- For reference: sin(x) opens in 1.5 s, pans in 0.7 s; x^2 opens in 0.65 s.

### Covered
About 90 graphs, nearly all looked at on build 13, some also on `base` and `k16`: functions, equations, parametric, polar, slope fields;
trace, pan there and back (sin x and x^3-x look the same afterwards), zoom menu, window, table (values of 1000+sin x, 1/x, e^x, x^2-1 are right),
key points, tangent, area, f', degree mode.

### Not covered
Statistics' data points on the graph (finding 10), labels on the graph with many points, normal line and osculating circle values,
arc length, extreme zoom of functions (limits read, not driven), memory after long sessions, keys held for long, real hardware.
Checked and dropped: x^(200/3) looks right, `fmtg` and the text buffers fit (one theoretical byte over in `kpt.lt` when both coordinates are negative, below 1e-9 in size).

## Hands-on UI review (`ui-review`)

State `v13`; `base` and `k16` for "old or new". Pictures are in this folder; `d.py` replays a key list (`d.py v13 name keys...`, `p:` pastes a line, `@` takes a shot).
Tall answers, wide answers and steps were pasted, not typed key by key. Everything marked CONFIRMED was seen on the emulator.

### High

#### ui-review-1. Compiler bug: two calls never made. Functions of i broken (new in build 12), one-sided limits misdrawn (old)
CONFIRMED. The nightly ez80-clang sets the flags, then clears HL with `or a,a / sbc hl,hl` (which always sets Z), then does `call nz`: the call is never made.
A scan of the disassembled `src15n/obj/DEMO.o` (`asm/scan.py`) finds exactly two places in the app:
- `gen::gen(string)`, with try_parse inlined: `src/giac/kgen.cc:11299-11300`, `if (... try_parse_i) i_sqrt_minus1(0)`. `f(i):=i^2` answers `table( i = -1 )`, then `f(4)` answers `4*table( i = -1 )`; `makelist(i->i^2,1,5)` is an error, `i:=3` is refused. The PC build gives a function, 16, [1,4,9,16,25] and 3. `base`, `k0`, `k9t`, `k11`, `k15`, `k16` say "f(i) defined"; `x-v12` and `v13` do not. Pictures: f2.png, q2.png.
- `cons()`, `src/mathinput.cc:794`, `if (gm != GM_MEASURE) sl(3, -30000, 0, 1)`: in `limit(1/x,x,0)` then enter, the direction "1" or "-1" is drawn over the 0 (reads "x->0-1"). Also in `base` and `k16`; the PC build is right. Pictures: l.png, z3.png, z4.png (PC).

Fix (not built or tried): move each guarded call into a small noinline helper that takes no constant 0 argument, and add the scan next to `tools/dev/v15_biascheck.py` (`wsl_build_v15.sh:74`) so that a build with the pattern is refused. The scan matters more than the two edits: any later change can move the bug to another function. Cost: a few bytes.

#### ui-review-2. ifactor ("Prime factors") returns the number itself
CONFIRMED, old (`base` too). `ifactor(1001)` = 1001, `ifactor(30)` = 30, `ifactor(1234567890)` = 137174210*3^2; also `1001=>*`. giac's own result is right (7*11*13).
Cause: `src/answer.cc:624` in `positive_first`: the `while` that turns 3*2*x into 6*x multiplies all primes of exponent 1. The PC trace shows it at the `[positive_first]` step.
Fix: do not merge when every factor of the product is an integer or a power of one. Picture: e4.png.

#### ui-review-3. Degree mode: graphs and analyze stay in radians
CONFIRMED, old. mode, Degrees; graph sin(x); points, Value at x, 30: the same readout says `y = -0.988` and `Point (30, 1/2)`. `analyze(sin(x))` gives intercepts at -pi, 0, pi under DEG. The status bar over the graph does not show the angle mode.
Cause: `src/focus_graph.cc:139-161` evaluates with sinf/qsin; only the exact path (`:1545`) follows the mode.
Fix, smallest: set radians while the graph and analyze screens are open (exact values then agree) and say RAD there; scaling the arguments in the compiled program is the full fix. Picture: n1.png.

#### ui-review-4. Wide answers are cut on both sides with no sign of it
CONFIRMED, old. The middle of the answer is shown, no "...": `50!`, `2^900`, `seq(j^2,j,1,25)`, `ranm(7,7)`, `integrate(1/(x^4+1),x)`, `integrate(x^3*exp(2x)*sin(x),x)`. 50! looks like a complete, wrong number. The history shows only the end; the one way to read it all is to paste it and walk the caret. F4 gives an integer no decimal form.
Cause: `src/focus.cc:622-631`: when `wrapped()` returns 0 (no top-level + , or too tall; commas inside [ ] are not cut points, `:438-444`), the line is drawn centered at its full width.
Fix: clip from the left and add "..." as is done for the input 15 lines above (`:596-602`); then let `wrapped()` cut inside one outer [ ] and between digits. Pictures: c2.png, c3.png, c4.png, s3.png, s4.png.

### Medium

#### ui-review-5. A tall problem overlaps its answer and the F4 chip
CONFIRMED, old. Twice in a row `(sin(x)/cos(x)+1/x)/((x^2+1)/(x^3-1)+x/(x-1))`: input, answer and chip are drawn over each other. Also `1+1/(1+1/(...1/x))` after a matrix.
Cause: `src/focus.cc:1202` gives the previous answer its whole height (up to 64 rows and more), then `hero_paint` (`:624`) draws the answer with a minimum of 18 rows even where fewer are left.
Fix: when a result is shown large, cap the rows kept for the previous entry (about 45). Pictures: c6.png, z2.png, m2.png.

#### ui-review-6. Graph after a graph draws y = x
CONFIRMED, old. Graph x^3-3x, clear, more, Graph: the answer line is the word "Graph", so `plot(Graph)` runs, a line y = x appears, and `plot(Graph)` stays in the history.
Cause: `src/console.cc:2345-2351` takes the last output line without checking that it is a message. Fix: if it is "Graph", use the entry's input (drop its `plot(`...`)`). Pictures: k1.png, o1.png.

#### ui-review-7. F3 in a one-line form opens KhiCAS's character table and wrecks the screen
CONFIRMED, old. Points, Value at x, then F3 (also in Save as, Window, Area): "Select char (zoom)" in the OS font over the whole screen; after it only the field is left on white. F1 types `'`, F2 types `>`.
Cause: `src/focus_menu.cc:1059-1060` passes every other key to `keytostring`, whose KEY_CTRL_F3 case calls `chartab()` (`src/console.cc:1731`). Fix: ignore the F keys there. Pictures: h1.png, h3.png.

#### ui-review-8. "undefined" shown for a missing operand
CONFIRMED, old. `sin(1+` enter, `2+*3`, `)2`: the answer is a large italic *undefined* with "exact F4"; the real message ("syntax error line 1 col 7") is only in the history, where after clear just its lower half shows. `1+` alone correctly says "fill in the empty box".
Cause: `console_empty_slot` (`src/console.cc:1956-1991`) looks for a trailing operator only at the end of the line. Same gap for `[x+1,]`: `solve([x+1,],[x,y])`, the "Solve a system" template with its second box left empty, answers `seq[x = -1]`.
Fix: in its loop, an operator or comma followed by `)` or `]` is an empty slot. Pictures: c2.png, c4.png, p2.png.

#### ui-review-9. Signs missing from the math font: `7 mod 3` answers "1 3"
CONFIRMED, old. The answer is `1 % 3`; `%`, `&`, `#`, `$`, `@` have no glyph and are skipped without a trace. In alpha, program, the `&` and `#` tiles seem to insert nothing (they do: `&2` gives `'+'`).
Cause: `tools/fonts/mkfonts.py:33` (MATH_UP leaves them out). Fix: print modular answers with "mod" (`src/giac/kgen.cc:12480`), and take the two tiles out of `src/console.cc:3224`. Pictures: j1.png, j2.png.

#### ui-review-10. Menu items that cannot work
CONFIRMED. The "units" tab (alpha F4) holds one tile, `=>`, and "misc" has `_`; `5_m=>_ft` answers three lines of `convert(""// No physical units in this version Error: Bad Argument Value"...`. "program", Python: `python(x+1)` comes back unchanged.
Fix: take them out of the menu text at `src/console.cc:3224`; frees a few bytes. Pictures: j1.png, j2.png.

#### ui-review-11. An answer too big to show is called "Done"
CONFIRMED, old. `expand((x+1)^50)`, `expand((x+y+z)^12)`: "Done", nothing else. Cause: `src/main.cc:843`. Fix: say "Too long to show". The result is lost (Ans is the text of the last output line, `main.cc:688-695`). Pictures: c3.png, c4.png.

#### ui-review-12. Cancelling "Save as" leaves alpha locked
CONFIRMED, old. File, Save session as, clear: the next `2` types z. Cause: `src/file.cc:276` locks alpha and returns at `:284` without `reset_kbd()`. Picture: al.png.

#### ui-review-13. A system with infinitely many solutions prints `seq[x = (-y+1)]`
CONFIRMED, old. `solve([x+y=1],[x,y])`. It also shows "steps enter", and enter says there are none. Cause: giac prints a one-element sequence as `seq[...]` (`src/giac/kgen.cc:12086`); `shown()` (`src/focus.cc:38`) only handles `list[`. Picture: j2.png.

### Low (all CONFIRMED)

14. "steps enter" is offered, enter says "No steps for this one", and the chip stays: integrals of 1/(x^4+1) and x^3*exp(2x)*sin(x). `src/focus.cc:177-195`. s3.png, s4.png.
15. "exact F4" is shown when there is no other form (5, -1, 50!, matrices): F4 does nothing and says nothing. It also says "exact" over `x = 1.16731`. The "forms" tab is shown over text answers too. `src/focus.cc:641-642`. c2.png.
16. Analyze opened from the graph keeps two rows of the graph at the top of the page: rows 16 and 17 are never cleared (`Y0 = FOCUS_SB + 2`, `src/focus_steps.cc:325`, `:837`). Old. r1.png, z5.png.
17. Import matrix or expression, then clear: the File menu opens over the old card, which shows at both sides. `src/console.cc:2637-2666`. h6.png.
18. Load session, Run session and Run script close without a word when there is no file. `src/main.cc:128`. Add "No file".
19. Status messages outlive their screen: "No steps for this one" stays in the title line of the command search. s3.png.
20. The help line of `implicitdiff` stops at "(implicit differentiat": cut by `char d[72]` (`src/focus.cc:582`) before the "..." logic can see it. p2.png.
21. A history input wider than the screen runs off the right edge without "..." (answers have it). `src/focus.cc:308`. m2.png.
22. Tiles for commands of several arguments insert one box and no help: binomial, append, makelist, randint, plotfield, plotode. j1.png.
23. Wording: "Really clear?" does not say what (variables); "Format HH.mm 0.0300" for the time; "X,T,theta,n: m and R" under a tangent; "d x" with a gap at large sizes in the steps (zd.png); no space after commas in analyze.
24. "Clear the history?" is asked even when the history is empty, with the destructive choice selected.
25. During a long integral "ON or clear: stop" is not shown: it is set only in `do_eval` (`src/main.cc:435`), after the work done in `answer_before`. m3.png.
26. Rose theme: weak contrast for the 2nd and 4th curves (2.1 and 1.7 to 1); Arctic red 2.2, light themes' orange 2.5 to 2.9. Computed from `src/ui_gfx.c:106-169`. The palettes were picked on a real screen, so judge it there.

### Optimizations
None measured; this area looked at screens only. Items 9 and 10 remove menu text.

### Covered
Console (empty, short, tall, wide, matrices, text, errors), history, every F-key card and every tile of the 2nd and alpha layers and of Other plots, applications (area run to its answer; shells, arc length, average value opened), search, settings, shortcuts, about, all nine theme tiles (six seen while choosing; Night, Rose, Arctic on more screens), graph (pan, zoom menu, points, tangent, normal, circle, area, table, polar, implicit, slope field, four curves), steps (derivative, limits, long and synthetic division, system, factoring, inequality, series), analyze, calculation in progress and its stop, quit.

### Not covered
The start screen and restoring a session after quitting; saving, loading and running real files; washers and surface forms; the colors tab beyond red; packs not in this variant (statistics, series, vectors, differential equations); Out of memory; a real calculator's screen.

## Drawing and history screen (`drawing`)

Emulator states: `v13` (build 13), `k16` (build 11). Scripts and pictures are in this folder.
"New" means build 13 shows it and `k16` does not.

### Findings

#### drawing-1. High, CONFIRMED, new: Enter shows nothing for up to 49 s on whole numbers typed with many digits
- Where: `console.cc:3346` (`big_integers`), `console.cc:3367`, `focus.cc:1127` (`focus_disp_later`).
- Reproduce: `isprime(170141183460469231731687303715884105727)`, Enter. The line stays large with its caret for the whole 49 s calculation. Only the small "ON or clear: stop" appears. `k16` moves the line into the history after 0.2 s. `ifactor(1000000016000000063)`: the line moves after 4.6 s, 0.1 s in `k16` (`t2.py`, `t3.py`, `s2.png`, `s3.png`).
- Cause: the delayed layout is drawn only from giac's ON-key checks, and integer routines make none. `big_integers` only looks for `!` and for `^` followed by two digits.
- Fix: `big_integers` also returns 1 for a run of about 10 digits or more. A few bytes of flash.

#### drawing-2. Medium, CONFIRMED, new: a white line stays under the status bar after switching from the calculus menu
- Where: `focus_menu.cc:528` (`open_card`, `paint_rows(m, uy - 2 < py ? uy - 2 : py, ...)`), with `focus_stage_band` (`focus.cc:1359`).
- Reproduce: `window`, `zoom`, `clear`. Rows 14 and 15 differ over the full width. All 5 switches from calculus do it, none of the 25 from the other menus (`t8.py`, `t9.py`, `s8.png`). Seen in Paper, Night, Sand and Grape (`s20.png`). It survives a calculation (`2+3`, Enter).
- Cause: the calculus card starts at row 16, so `uy - 2` is 14. `focus_stage_band` paints from row 16 only, so the band's rows 14 and 15 keep old strip pixels, and they are copied to the screen.
- Fix: start at `max(ST, uy - 2)`. No cost.

#### drawing-3. Medium, CONFIRMED, new: the waiting dots are drawn through the formula when an equation is graphed
- Where: `focus_graph.cc:2290` (`working(true)`), `focus.cc:1135` (`focus_busy`, on > 1).
- Reproduce: `plot(x^3+y^3=6*x*y)`, Enter. The three dots sit over `+ y` in the large formula for about 1.8 s, until the graph covers them. In `k16` the line is in the history and the dots are on an empty stage (`t4.py`, `s4_v13.png`, `s4_k16.png`).
- Cause: `focus_busy(on > 1)` drops the pending layout (`disp_wait = false`) without drawing it.
- Fix: let `Console_GetLine` draw at once for a line that starts with `plot` (one more test beside finding 1). Do not call `focus_disp` from `focus_busy`: `kpt_find` uses it over an open graph, where `disp_wait` can still be set.

#### drawing-4. Medium, CONFIRMED, old: F4 on a history result changes the answer but not the screen
- Where: `focus.cc:1277` to `1288`, `move_stage` (`focus.cc:1212`).
- Reproduce: `7/3`, Enter, `up`, then `trace` (F4) three times. The third press turns 2+1/3 back into 7/3, but the screen still shows 2+1/3 until another key moves the selection (`t1.py`, `s1.png`).
- Cause: the new form has the same height, so the same totals, scroll and selection. The fast path for history moves then paints nothing.
- Fix: keep the selected entry's output pointer in `model`, and leave the fast path when it changed for the same entry.

#### drawing-5. Medium, CONFIRMED, old: F4 in the history, two faults
- Reproduce a: `7/3`, Enter, `up`, `left` (the input selected), `trace`. KhiCAS's old "Select char (zoom)" table opens (`t17.py`, `s17.png`).
  Cause: `fresh()` (`focus.cc:1308`) tests `hm == HM_RESULT`, and `hm` is not updated in the history. `focus_result_line()` is then 0 or more, the popover test fails, and `console.cc:2489` calls `chartab()`.
  Fix: `return hm == HM_RESULT && !M.hist;`
- Reproduce b: the same, with `1`, `clear` typed before `up`. The F4 tab says "forms" on an input (F4 opens the symbols) and "symbols" on a result (F4 cycles its forms) (`t18.py`, `s18.png`).
  Cause: the history fast path (`focus.cc:1284`) calls `status_draw` but not `bar_draw`.
  Fix: `bar_draw(bar_keyflag, 0);` there. It only redraws when the label changes.

#### drawing-6. Medium, CONFIRMED, old: each calculation leaks memory once the history is full
- Where: `console.cc:1352` (`Console_NewLine`), in the console auditor's area too.
- Reproduce: a 101-character line entered 110 times. From calculation 40 to 104 the free heap falls from 44,473 to 37,545 B: 108 B each, exactly that line's block (`t19.py`).
- Cause: with 64 lines the first one is dropped by copying the others over it, and its text is not freed.
- Fix: `free(Line[0].str);` before the loop.

#### drawing-7. Medium, CONFIRMED, old: a long answer is cut on both sides, with no sign of it
- Where: `focus.cc:619` to `630`.
- Reproduce: `integrate(sqrt(tan(x)),x)`, `factor(x^24-1)`, `expand((x+16)^20)`. The answer is centered at the smallest size and runs off both edges, without "...", and "+ C" is off the screen (`t14.py`, `s14all.png`). The history shows its end only.
- Cause: `wrapped()` cuts only at top-level `+`, `-` and commas, and gives up beyond 6 lines. The code then centers the whole width.
- Fix, smallest: when it is wider than `RW`, draw from the left edge, clipped, with "..." after it, as the input line does at `focus.cc:601`. Better: also cut at top-level `*`.

#### drawing-8. Low, CONFIRMED (memory), old: kept layouts can hold about half of the free heap
- Where: `focus.cc:67` to `87` (`LCL`, 16 layouts that are never released).
- Measured: 16 calculations `expand((x+k)^20)` take the free heap from 61 KB to 33 KB in new space, plus 9 KB in pieces. The texts explain about 6 KB of it. With 301-character lines about 20 KB were left, in pieces. On the PC, one such line's layout is 175 pieces, about 3.9 KB.
- No failure was found: four heavier calculations gave the same results after it.
- Fix: release `LCL` in the allocator's chain next to `focus_menu_release`, but not while a layout is being drawn.

#### drawing-9. Low, PLAUSIBLE: status messages wider than their zone are cut at both ends
- Where: `focus.cc:774`; the zone is 114 px. Widths measured with the app's font: "Points: a solution through a point first" 160 px (also 1 character over the 39 kept), "Trace follows curves y = f(x)" 122 px.
- To prove: reach `focus_graph.cc:2045` and `2046`. My two attempts opened other screens. Fix: shorter texts.

#### drawing-10. Low, PLAUSIBLE, old: "no memory" fallbacks that cannot run
- Where: `corner_table` (`ui_gfx.c:414`), `ui_shape_end` (`ui_font.c:176`), `focus_trig` (`focus.cc:810`).
- `malloc` returns null only with `oom_soft` set. Without it, a small request first uses up the 8 KB reserve and stops the calculation, then ends the app. Fix: set `oom_soft` around them. The reserve is still tried first, so `allocator_custom.c` must test `oom_soft` before it.

Outside this area: `comb(2000,1000)` answers "undefined", in `k16` too.

### Optimizations
- None worth a build beyond the fixes. `draw_result` (`focus.cc:283`) measures a long text again for each character removed, and in each band. Not timed.

### Covered
- `move_stage`, `stage_shift`: read for all cases. Four random sessions of 36 steps were compared with the same keys and a full repaint forced each time (`t16.py`). The differences found: the F4 tab (finding 5b), 1 to 5 pixels in a root sign, and in two sessions (2 and 4) runs that parted. In session 2 the pictures show a key slip; session 4 was not looked at.
- Delayed layout: no re-entry into giac found by reading (history drawing evaluates nothing). Stack room is 20 KB, or 8 KB in the small stack, for screens that use 7 KB. The strip taken by a calculation is handled, and every path back to the console clears `disp_wait`.
- No-memory drawing: 19 steps without the strip end on the right screens; the only differences are finding 2, which needs the strip.
- `ui_rebase`, `ui_map3`, `revict`, clipping, height guesses, battery: read only, no fault found.

### Not covered
- A real calculator, tearing, the TI-83 Premium CE keys, a full ramp table, running out of memory during a delayed layout.
- `ui_blit_code.h` was not checked against its assembly source, and `graphic.c` was only read.

## Menus, forms, catalog (`menus`)

Scripts are in this folder: `run.py` (keys, then shots), `pairs.py` (every menu to every other, v13 against k16), `cat.py` (catalog against the lexer), `typ.py`.

### Findings

#### menus-1. The catalog offers 19 commands that do not exist in this variant. HIGH, CONFIRMED, old (the lexer conditions are not from builds 12 or 13)
- `src/menufr.cc`, `completeCaten[]`. Only `odesolve` is under an `#ifdef`.
- Commands: mean, median, stddev, stdDev, variance, correlation, covariance, linear_, polynomial_, exponential_, logarithmic_ and power_regression, desolve, laplace, ilaplace, fourier_an, fourier_bn, fourier_cn, transpose.
- Reproduce: type `mean([1,2,3])` and enter. The answer is `mean([1,2,3])`. The same was seen for median, stddev, stdDev, variance, correlation, covariance, laplace, ilaplace and transpose. `desolve(diff(y,x)=y,x,y)` gives `de fsolve(0=y,x,y)`, which looks like an answer. The regressions and fourier_* were not run: they are listed from the lexer conditions only.
- Cause: `static_lexer.h` has them only with WITH_STATS, WITH_DESOLVE or WITH_LAPLACE. `transpose` is in no lexer at all; the command is `tran`, and the entry's own text names `trn`.
- Three descriptions (correlation, linear_regression, mean) also send the user to "Statistics (more menu)", which this variant does not have.
- Fix: put the entries under the same `#if` as the lexer lines, and rename `transpose(A)` to `tran(A)`. Frees some flash (not measured) and shortens each search a little.

#### menus-2. In an application's form, vars, 2nd 0, apps and 2nd stat open KhiCAS's old screens and leave them there. HIGH, CONFIRMED for vars and 2nd 0, old (2nd 0 gives the same screen in k16 and in the original app)
- `src/focus_menu.cc`, `af_edit` (its `keytostring` call).
- Reproduce: F2, 0, 1, x, 2nd 0, enter. A black and white list "All" covers the form. After the choice only the field's row is repainted; the list stays over the rest of the form. vars does the same with "Variables, 60 KB free".
- apps (KEY_CHAR_MAT) and 2nd stat (KEY_CHAR_LIST) go to `showCatalog` by the same code: read, not run.
- The same in the value prompt, `focus_prompt`: graph, zoom, 7 (Window), vars. The card stays under the field and the dimming ends. CONFIRMED.
- Fix: before `keytostring` in both functions, ignore the keys that open a screen (F1 to F20, VARS, CATALOG, MAT, LIST, SOLVE). About 50 B.

#### menus-3. Switching menus paints a line of garbage under the status bar, and it stays. MEDIUM, CONFIRMED, new in build 13
- `src/focus_menu.cc`, `open_card`: `paint_rows(m, uy - 2 < py ? uy - 2 : py, ...)`.
- Reproduce: F2, then any other menu key. Rows 14 and 15 (622 pixels) keep old pixels of the drawing strip. They remain after clear, and after the next calculations (`1+1`, enter). k16 is clean.
- Cause: the calculus card's top is `uy` = 16 = ST, so the first band starts at row 14. `focus_stage_band` paints from ST only, and with `under` set the band is not loaded from the screen, so rows 14 and 15 are copied out unpainted.
- `pairs.py`: over the 30 pairs of menus, these two rows are the only difference from k16. The earlier random walk compared rows 16 and below, so it could not see them.
- Fix: start at `max(ST, min(uy - 2, py))`. A few bytes. Include rows 0 to 15 in the walk's comparison.

#### menus-4. In a form, a menu opened from a menu is stacked on it and leaves pieces. MEDIUM, CONFIRMED for v13; the stacking is the same in k16
- `src/focus_menu.cc`, `focus_popover` (the `af_nest` case) and `app_form` (`top`).
- Reproduce: F2, 0, 1, math, F3, clear. The top of the math card stays above the form until the form closes. With F3 then F4, both cards and both open tabs show together.
- Cause: with `af_nest`, `close_card` repaints nothing, and `app_form` repaints from the last card's top, not the highest one.
- Fix: with `af_nest`, return FA_NONE for another menu's key and let `app_form` repaint, then open the new menu. Or keep the smallest `py` and repaint before the next card.

#### menus-5. In a form and in the value prompt, F1 types `'` and F2 types `>`. LOW, CONFIRMED in v13, old code
- The bar shows "algebra" and "calculus" at that moment. Same cause and same fix as finding 2.

#### menus-6. trigcos, trigsin and trigtan give the expression back unchanged. LOW, CONFIRMED on the PC (trigcos on the emulator too)
- `trigcos(sin(x)^4)` gives `sin(x)^4`. giac alone gives `cos(x)^4-2*cos(x)^2+1`; the simplification after it undoes the rewriting. `sin(x)^2=>cos`, which the catalog's `=>` entry describes, also comes back unchanged.
- Fix: skip the final simplification for these commands, as a rewriting was asked for. It is outside my files (the answer code), so check with that area.

#### menus-7. The label "Limit n→∞" shows as "Limit n". LOW, CONFIRMED, also in k16
- `src/focus_menu.cc`, `m_calc`. The card's preview above it is right. Most likely the 10 px label face has no → and ∞ (inferred from the screen, not checked in the font).
- Fix: a label in plain words, such as "Limit at infinity".

#### menus-8. The catalog search cannot take `_` from the (-) key alone. LOW, CONFIRMED
- `src/focus_catalog.cc`, `focus_catalog`, the line that maps KEY_CHAR_PMINUS to `_`. With alpha locked the key arrives as `?`, so nothing is typed. It works only after 2nd. `draw_line` typed as spelled finds nothing.
- Fix: accept `'?'` as `_` too.

#### menus-9. `warm_shapes` can use a preview after it is freed. LOW, PLAUSIBLE (by reading)
- `src/focus_menu.cc`, `warm_shapes`. It draws from `KP[c]->L` while `PL` is 0. `ui_shape_end` allocates up to about 600 B. If that fails, the allocator calls `focus_menu_release`, which frees every kept preview that is not `PL`, including the one being drawn.
- Needs a nearly full heap while idle. `warm_shapes` runs before the 40 KB check, so nothing prevents it. It also assumes that `calloc` goes through `_custom_malloc`, which I did not check. To prove it: fill the heap in the emulator until that allocation fails.
- Fix: set `PL = q->L` around `ui_math_draw`, then `PL = 0`.

### Dead or duplicated code
- `console.cc`, `if (key==KEY_CTRL_SYMB)` after the popovers: by reading, every path of the popover returns or continues, so it cannot run. It is one of the callers of `showCatalog`.
- With that branch gone and finding 2 fixed, `showCatalog` (433 B), `doCatalogMenu` (2,004 B) and `insert_string` (181 B) should have no caller left: about 2.6 KB. Part of `doMenu` (6.3 KB) may follow. Sizes from the build's map; the removal was not tried.
- `doCatalogMenu` prints a description without `catalog_desc()`, so its help page would show packed bytes.
- `focus_warm` tests `next >= NW` twice.

### Optimizations
- None worth a change found in these files beyond the flash above.

### Covered
- Run on the emulator: all 30 menu to menu changes against k16; all of the algebra menu and the first 9 calculus items inserted; the area form (fields, missing bound, result, values kept) and the disks form opened; the themes (preview, cancel, keep); three of the 2nd and alpha menus; the catalog (search, paging, scrolling, no match, delete); one graph prompt.
- Run on the PC: 188 catalog examples.
- Read: focus_menu.cc, focus_catalog.cc, focus_stats.cc, textGUI.cc, and menufr.cc's code and entries. In `rows_update` and `repaint_sel`/`only` I found no fault.

### Not covered
- focus_stats.cc was read once and not run: it is not in this variant. No finding from it.
- The vectors pack's cards, the TI look, the shells, arc length, surface and average forms, a low heap, a real calculator.
- The trig, symbols and math items were not inserted one by one. In the more menu, Other plots was not opened, and File's entries were not run.
- catalog_text.h is generated and was not checked against `catpack.py`.

## Typing and editing (`input`)

All findings are old (code also on `main` or seen in `k16`/`base`) unless stated. No bug found in the build 13 change itself.
Scripts, harnesses and trial fixes are in this folder (`fix/mathinput.cc`: finding 2; `fix/mathinput2.cc`: findings 2 and 3).

### Findings

#### input-1. Pasting past 2047 characters quits the app to the OS, without saving. HIGH, CONFIRMED (v13, k16)
- `console.cc:956` (`Console_InsStr` returns `CONSOLE_MEM_ERR` for "line full"), `2882`, `2468`, `2472`, `2648`, `2665` (`return Console_Input(...)`), `3369`, `main.cc` `main1`: `stop("memory error")`.
- Repro: `quit.py v13 2044`. Edit line of 2044 characters (poked), 2nd DEL pastes 5 more: the OS home screen. With 2000 characters: pasted normally.
- By keys: recall long answers (up, enter) until the line passes 2047; also reachable by importing a large matrix. The key-only route was not completed: each key takes many seconds on such lines (finding 3).
- `stop()` does not save. The last automatic save is before the last evaluation, so at least that answer is lost.
- Smallest fix: `Console_InsStr` returns `CONSOLE_NO_EVENT` when the line is full, with a status message ("Line full"). Check `Console_Output`'s callers (they ignore the value). A few bytes. `CONSOLE_ARG_ERR` is also -2, the "quit" value of `Console_GetKey`: no route found, but same trap.

#### input-2. The caret vanishes after Ans, and up leaves the expression. HIGH (very common), CONFIRMED (v13, k16, base)
- `mathinput.cc`, `place()`, branch `k <= K_CALL`: the hidden `()` of `ans()` emit no positions, so the caret after Ans has location (0,0), height 0.
- Repro: `7 enter x + 2nd (-)`: no caret until the next character. `1 / 2nd (-) up`: goes into the history; with `1 / 2 up` it goes to the numerator.
- Fix (tested on the PC: 32 cases and 800 checks of the repo's test pass; 0 lost carets in the fuzz, thousands before), after the `if (vis && (d.f & F_CLOSED)) {...}` block:
  `else if (!vis && k == K_CALL) { alias(pp + 1, d.b); P(d.b, xx, y, sm, dp); }`

#### input-3. Keys get very slow on a long number or name: quadratic width sums. HIGH for long lines, CONFIRMED (v13, k16)
- `mathinput.cc:1074-1075`: the width of `[c,p)` is measured again for every character; an arrow does it twice.
- Busy time in the emulator: 20 digits 0.14 s per arrow, 40 digits 0.38 s, 151 digits (recall of 2^500) 3.1 s to paste and 4.3 s per arrow, 302 digits 6 s and 15 s or more. Keys are lost meanwhile.
- Fix: add up the width as p advances (3 lines). PC check: same layouts and moves on 20,000 random lines at every caret. Glyph widths measured per arrow: 440 to 98 (20 digits), 2600 to 248 (50), 23103 to 753 (151). Time on the calculator not measured. The unit branch (1068) has the same pattern on short text.

#### input-4. Heap overflow: steps of a line with 4 or more Ans. MEDIUM, CONFIRMED (code compiled with ASan)
- `focus.cc`, `focus_steps_input`: `malloc(strlen(s) + strlen(a) * 3 + 8)`, but every `ans()` is replaced, without a limit.
- Repro: previous answer of 30 characters, then `diff(ans()^4+ans()^3+ans()^2+ans(),x)`, enter, enter for the steps. 3 Ans fit; 4 overflow once the answer is longer than about 20 characters.
- Not seen crashing on the emulator (not tried). Fix: count the `ans()` and size with that.

#### input-5. The same in analyze(). LOW, CONFIRMED (ASan)
- `console.cc:2190-2197`: the test leaves no room for the text that follows. Answer of 40 characters, `analyze(ans()+ans()+ans()+ans()+ans()+1234567*x^3+1234567*x^2)`. Same fix; one shared helper could serve 4 and 5.

#### input-6. Typing `restart` and choosing Confirm does nothing. MEDIUM, CONFIRMED (v13, base)
- `main.cc`, `main1`: the `restart` branch handles Cancel only; `run(expr)` is never called. `5=>a`, `restart`, Confirm, `a`: still 5. Config > Clear variables calls `run("restart")` directly.
- Fix: `else run("restart");` in that branch.

#### input-7. Ans of an answer of 400 characters or more gives "undefined". MEDIUM, CONFIRMED (v13, k16)
- `main.cc`, `do_run`: `ll<400`, else giac's own `ans()` is evaluated. `expand((x+1)^34)` (435 characters), then `Ans+1`: undefined. With `^30` (358) it works. By reading, answers containing a space and a 9th Ans take the same path.
- Fix: a message ("Ans is too long") instead of a wrong answer, or a larger limit (it is only a malloc).

#### input-8. Keys pressed while the calculator is off are typed. MEDIUM, CONFIRMED in the emulator only
- `k_csdk.c:207`: after 2nd ON, `getkey` goes on reading keys with the screen off. `7`, 2nd ON, `5`, ON: `75`. An Enter in a bag would evaluate. After the idle power-off, keys are ignored as they should be.
- The key wait also keeps polling while off. On a real calculator, check this and the battery use: the emulator may return from `boot_TurnOff` earlier.
- Fix: `if (j<joff && !lcd_off)`. A few bytes.

#### input-9. With a history entry selected, inserting does nothing, and F4 opens KhiCAS's old character table. MEDIUM, CONFIRMED (v13)
- `console.cc:1257` (read-only line: ignored). Digits, letters and the matrix, prgm and stat cards' choices are dropped silently; the F1 to F3 cards and the search do go to the edit line.
- `console.cc:2489`: F4 on a selected *input*, under the label "forms", shows the old full-screen "Select char" table; the character chosen is dropped.
- Fix: before inserting, move down to the edit line (the loop already used at 2322). F4 on an input: do nothing, or cycle its answer. `chartab()` could then go if `keytostring` and `inputline` no longer need it.

#### input-10. Each new calculation leaks the oldest one once the history is full. LOW to MEDIUM, CONFIRMED (LeakSanitizer)
- `console.cc:1360-1370`: `Line[0].str` is overwritten without `free`. From the 32nd calculation on, the oldest input and answer are lost to the heap each time (37 blocks after 50 calculations). Long answers cost hundreds of bytes each.
- Fix: `free(Line[0].str);` before the loop.

#### input-11. Set time is often a minute early. LOW, PLAUSIBLE (computed with 32-bit floats, not run)
- `console.cc:878`: `m=100*(d-h)` truncates: 642 of the 1440 times are off (01:01 becomes 01:00). 23:59 is refused (`d<23.59`), and 12.75 is accepted as minute 75. Fix: round (`+0.5`) and check `m<60`.

#### input-12. Small
- "No steps for this one" and "ON or clear: stop" can stay in the status bar while the next line is typed (seen after keys pressed during a calculation). LOW, CONFIRMED.
- Clearing or loading a session from the history leaks the 2 KB edit buffer: `Line[Last_Line].str` is a copy then (`console.cc:1062`, `3193`). LOW, PLAUSIBLE.
- A lone `,` can be left before a caret at 0 when a group is deleted (`(` `,` DEL...): only CLEAR or right then DEL removes it. LOW, CONFIRMED on the PC.

### Build 13: `big_integers` and `focus_disp_later`
Every exit read: new line, quit (-2), memory error, `kill`, `restart`, `=>`, plot, busy views. Each one ends in `Console_Disp(1)` or leaves the app.
Large-integer inputs the test does not catch (`nextprime(10^9)`, `binomial(300,150)`, `ifactor(...)`) still showed the line and the busy text within 2 s. No problem found.

### Optimizations
- Finding 3: the largest gain (about 4 times fewer width lookups at 20 digits, 30 times at 151).
- Dead code: `console.cc` 2601-2609 and 2693-2703 (`0`), 2977-2980 (after an unconditional `continue` at 2958), 2749-2763 and 2774-2788 (up/down are handled earlier; the ALPHA_UP/DOWN swaps with them), 3123-3176 if `focus_screen()` always holds there. Flash gain not measured.

### Covered
- The 3 repo host tests: all pass. Fuzz of the console's own insert, cursor, delete and template code with mathedit, mathinput and tiinput under ASan and UBSan: about 115,000 key sequences, plus a 60-byte line buffer. No memory error, no caret out of range.
- Without quotes or stray closers, the arrows always reach both ends. With an unterminated `"` inside a template, right can cycle: rare, not reported as a bug.
- Emulator: Ans, history recall, power off (2nd ON and idle) and wake, type-ahead, 120 ms typing (no key lost), full history.

### Not covered
- A real calculator; the TI-83 Premium CE keys; loading and saving sessions; Y0-Y9 and matrix import; `run_session`; alpha lock beyond reading the code.
- Keys typed during a large-integer calculation are lost (4 of 4): giac does not look at the keyboard there, a limit the code comments already state.

## Memory, saving, packaging (`system`)

Audited: the working tree on `d4ad8bf` plus the uncommitted builds 12 and 13 (unchanged since the audit began), emulator state `v13`, OS 5.4.0.
Everything found is old code, already in `main`. Nothing wrong was found in what builds 12 and 13 added in this area.

Files here: `lib.py`, `mk.py` (helpers), `t2..t14.py` (reproductions; run `. ../../../env.sh` first), `asmsim.py` (interpreter for the assembly of
`src/ramcode.c`), `romdis.py` (the boot code's routines), `alloc_fuzz.c` with `inc/` (allocator fuzz; build line in "Checked"), `bundle.py`.
`crash.ce`/`crash.map` are NOT a crash found in the app: `t3.py` saves its last state under that name whatever happened. The one kept is a healthy
build 13 with a full history (63 lines, 13.9 KB session); `t7.py` starts from it. `home.ce` is the TI home screen after a quit, for `t10.py`.
Both states can be deleted.

### Findings, worst first

#### system-1. A session over about 8 KB is ignored at the start, then overwritten: HIGH, CONFIRMED, old
- Where: `src/k_csdk.c` `read_file` (`s -= 4`, line 457 in `d4ad8bf`).
- Reproduce: `t7.py 1`. A 13,671 B session, quit, 75 KB of variables sent to RAM, FlowCE opened: empty history, the first-start screen. After
  `1+1` the session is 108 B: the history and variables are lost, without a message.
- Cause: the header skipped is 5 bytes, but 4 are subtracted, so the test for a final 0 reads the byte after the variable. When that byte is not 0 the
  file is copied to free RAM; `stack_reserve` leaves only 8 KB there when the RAM is fairly full, the copy does not fit, and 0 means "no session".
- Control: `t7.py -96`, the same with a 0 as the next byte: all 63 lines are back.
- Fix: `s -= 5`. Small. With a file name in the header (`dx>0`) the skip is `6+dx`, not `5+dx`: correct both.

#### system-2. A session that no longer fits in RAM is deleted instead of kept: HIGH, CONFIRMED, old
- Where: `src/k_csdk.c` `write_file` (`os_DelAppVar`, then `os_CreateAppVar`); `src/file.cc` `save_console_state_smem` ignores its result.
- Reproduce: `python3 t2.py 80000 v13 "('['+'12345678,'*70+str(j)+']')" 17`. With 80 KB of variables in RAM the session is saved at 7,489 B, and at
  the next Enter it is gone. The app later ran out of memory (finding 3) and reopened empty.
- The room is 8 KB plus the old session's size when free RAM is between about 32 and 73 KB, and less than that with fuller RAM.
- Fix: before deleting, compare `os_MemChk` plus the old size with the new size; if too small, keep the old session and say "Session not saved: RAM
  full". `console_changed=0` should then not be set.

#### system-3. A large variable is lost at the next start, and later answers are wrong: HIGH, CONFIRMED, old
- Where: `src/main.cc` `khicas_state`: `char buf[2048]`; a variable whose text does not fit is skipped without a word.
- Reproduce: `t9.py`. `a:=seq(12345678,k,1,115)`, the same for `b`, `c:=5`; `size(a)+1000*size(b)+c` gives 115120. Quit, reopen: 1120, because `b` is
  now an undefined letter. The limit is about 1,900 characters for all variables together.
- Fix: build the text in a `string` (the caller already uses its size) and raise the loader's limit (`L>4096` rejects the whole session), or
  at least tell the user which variable was not saved. The loader keeps the text on the stack, 24 KB in the smallest case.

#### system-4. Every calculation replaces the user's Y2 in the calculator's own Y= list: MEDIUM, CONFIRMED, old
- Where: `src/main.cc` `do_run`: `int yn=0x11;` then `os_CreateEquation`.
- Reproduce: `t11.py`. Y2=X² in the OS; in FlowCE `3*4`; quit: Y2=12.
- It looks like a KhiCAS feature (the last answer goes to Y2), but nothing in the docs or the app says so. Typing `...=>Y5` picks the equation.
- Fix, if not wanted: write only when `=>Yk` was typed (start with `yn=0` and test it). It also saves the tokenizing at each Enter.

#### system-5. A history of long lists makes the app quit without a message: MEDIUM, CONFIRMED, old (k16 too, one entry later)
- Where: `src/allocator_custom.c` `_custom_malloc`: once the 8 KB reserve is spent, `abort()`.
- Reproduce: `t3.py v13 70 20`. Lists of 70 numbers of 8 digits: back at the TI home screen after 7 to 10 of them, at 9.5 to 12 KB of text.
- The session was saved before that calculation, so it reopens. Lists of 22 numbers fill the 64 lines without trouble.
- Which allocation fails was not traced. Fix to consider: when `oom_reserve` cannot be taken again after a calculation (`oom_rearm`), drop the oldest
  history lines, or show "Memory low: clear the history".

#### system-6. "Save as" replaces another session without asking: MEDIUM, CONFIRMED, old
- Where: `src/file.cc` `get_filename`: `file_exists("abc.xw")`, but the variable is named `abc`.
- Reproduce: `t6.py`: `abc` saved twice, replaced with no question. Names of 8 letters or more are asked about, as only 8 are looked at.
- Fix: look for the name without its extension, cut to 8 letters.

#### system-7. An archived session stops every calculation: LOW, CONFIRMED, old
- `t10.py`: it loads, then each Enter first shows "session.xw: unarchive variable!" in the old KhiCAS colors and waits for a key. Nothing new is saved.
- Fix: say it once at the start. (`warn_archived`, `src/k_csdk.c`.)

#### system-8. Config, 7: Quit does not quit: LOW, CONFIRMED (`t14.py`; not compared with older builds)
- Where: `src/console.cc` `menu_setup`: `if (c==QUIT) break;` closes the menu, and neither caller looks further. `more`, 7 does quit.
- Fix: remove the item, or return a value that the `mode` handler turns into `-2`, as the File menu does.

#### system-9. The alpha lock stays on after "Save as": LOW, CONFIRMED in v13 (the `lock_alpha()` call is also in `main`)
- `t6.py`: after OK, `a-lock` is still in the status bar and the menu keys open the letters' menus. Fix: `reset_kbd()` after `inputline`.

#### system-10. A failed conversion gives an incomplete build that says OK: LOW, CONFIRMED on the script alone, old
- `app_tools/make_segments.py` ignores `os.system`'s result. With a `convbin` that fails on `AppIns02`, it exits 0 and the file is missing.
  `wsl_build_v15.sh` prints the number of files, not a check; `pack.sh` compares the bundle only with what was there.
- Harm is limited: INST refused a set without `AppIns20` ("Invalid last AppIns", `t12.py`) and changed nothing.
- Fix: `subprocess.run(..., check=True)`, or compare the count with `$segs`.

#### system-11. By reading only: LOW, PLAUSIBLE
- `pack.sh` packs whatever is in `out/`, so after a failed build it packs the previous one under a new number. A too big build is also copied to
  `out/` before the error. To prove: run it after a failed build. Fix: compare `out/.../SNAPSHOT` with the tree.
- `load_console_state_smem` trusts the lengths in the file (script size, line length up to 65,535) and puts them on the stack: a damaged session
  file could crash the app at each start, until it is deleted. To prove: poke a wrong length into `session`.
- `README.md`, Install: "your own build: drag it" and "opens the arTIfiCE shell" describe the original's bundle. `build.sh` makes loose files, and
  build 13's bundle holds only INST and the AppIns.

### Checked, no problem found
- `src/ramcode.c`: `__idivu`, `__iremu`, `__irems`, `__idivs`, `__ishl`, `__lshru` are exact on 3,000 random and edge inputs in `asmsim.py`, and
  keep the registers they must and SP, with the memory below SP overwritten at each push as an interrupt would. `_ui_map3`: 300 cases.
  One mismatch is the test's own (-8,388,610 is outside 24 bits). `__ishl`, `__sshl` and `__lshru` are the boot code's instructions one for one, so a count of 0
  and the flags are as before. Divisors over 2^23 are wrong in both, as the comment says.
- Allocator: 6 runs of 400,000 malloc, free and realloc: contents kept, no overlap, all memory back in 2 blocks, the reserve and the strip
  released once each. On a PC with 8-byte pointers, so the 24-bit arithmetic itself is not covered.
  `gcc -O1 -w -no-pie -Iinc -I<repo>/src alloc_fuzz.c -o alloc_fuzz -Wl,--defsym=__heapbot=0x200052C6,--defsym=__heaptop=0x20013FD8`
- RAM nearly full (125 KB of variables): starts with the 24 KB stack in the heap, calculates, saves, quits, reopens.
- Power: 2nd ON at the console and in a menu, wake, calculate. Quit: the reserved RAM is given back, the home screen and the OS's graph work.
- Build 13's bundle: 43 AppIns, contiguous, archived, checksums right, joined equal to `_DEMO.bin`; INST has the reviewed hash.

### Optimizations
None worth a build. Finding 4's fix removes one tokenizing and one RAM variable per Enter; not measured.

### Not covered
A real calculator, newer OS versions, revision M hardware; the idle power-off after about 100 s; ON pressed during a save; a reset during a save; a deep recursion
(stack floor); the pack variants other than p0000; the installer's own code beyond the missing file test; the build scripts were read, not run.
