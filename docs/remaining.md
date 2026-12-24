# Left to fix after build 17

Easiest first. Finished items are deleted from here; [speed.md](speed.md) says what each build fixed.

## Medium

- [ ] `implicitdiff` gives an error when x holds a value; `partfrac`, `factor` and `expand` without a variable use the value, as for any expression.
- [ ] Analyze can say "x-intercepts: none" when the search for zeros misses one, as in 5x − 2ln(−2x−2) − 5.
- [ ] Analyze does not see that sin(2x+π/6) is periodic.
- [ ] Two very close poles whose denominator is not a polynomial can be missed: the definite integral then comes back unsolved.

- [ ] 60 of the test problems still offer steps and then show none, nearly all integrals such as 1/(√(x²+1)+1): the chip is decided before the search, and a check that knows would be the search itself.
- [ ] `diff(x^2,x)+x` with x holding a value offers steps and shows none.
- [ ] `sum(cos(pi/k)-cos(pi/(k+1)),k,3,inf)` comes back unsolved when k holds a value.
- [ ] `sin^2(x)>cos(x)`, typed that way, has no steps; `sin(x)^2>cos(x)` has.
- [ ] Slow steps: (x³+x)/(x²−2x+5)² 62 s, x²/(x²+x+1)² 51 s, ∫cot⁵(2x) 19 s, ∫√(tan x) from 0 to 1 17 s, ∫tan x/√(9−cos²x) 13 s. Slow answer: `cos(x/2)<cos(x)` 17 s.

## Hard

- [ ] tan(xy)=1 is drawn as fragments at the opening window, because its branches are closer than the 6-pixel cells (tan(0.1xy)=1 is right). It needs the contours of xy.
- [ ] Inequalities whose answer depends on a letter's sign (`a*x>1`, `a*sin(x)>1`) stay as typed.
