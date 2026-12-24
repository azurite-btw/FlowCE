# Left to fix after build 16

Easiest first. Finished items are deleted from here; [speed.md](speed.md) says what each build fixed.

## Medium

- [ ] Steps offered but not shown, reported with `x^2+2x-63x=456`: it happens when x already holds a value (steps-9 in [audit-findings.md](audit-findings.md)). The equation then comes back as −280=456 instead of solved. The same chip is offered once for integrals and sums no method explains.
- [ ] Menu tiles of commands with several arguments (`binomial`, `makelist`, `randint`, `plotfield`...) insert one box and no help.
- [ ] `sum(x^n/n,n,1,inf)` leaves out x = −1 (series pack only).
- [ ] `integrate(1/(1+sqrt(sin(x))),x)` comes back unsolved, after 50 s.
- [ ] Limits and series in degree mode have right answers, but no steps.
- [ ] `sin(x/2)<-1/2` could not be solved: its solutions are all past 2π.
- [ ] Two poles closer than 1/64 of the interval can be missed when a definite integral has no value (it then comes back unsolved).

## Hard

- [ ] Inequalities with a second letter (`a*sin(x)>1`) come back unchanged.
- [ ] Steps for inequalities with two trig functions, such as `cos(2x)<cos(x)`.
- [ ] Graph and analyze in degrees (they work in radians, and say so).
- [ ] Graphs of tan(xy)=1 (11 to 13.5 s) and sin(xy)=1/2 (11 s).
- [ ] Slow steps: ∫cot⁵(2x) from π/8 to π/4 (25 s), ∫√(tan x) from 0 to 1 (22 s), ∫tan x/√(9−cos²x) (13 s). Slow analyze: eˣ−x (11 s).
- [ ] Use the free flash for speed: `kgen.cc` at `-O2` (46 KB, 4.5% on an older build). Measure again.
