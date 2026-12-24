# Left to fix after build 17

Each group is easiest first. Finished items are deleted from here; [speed.md](speed.md) says what each build fixed. Items marked (17) were seen again on build 17 in the emulator; the others come from the work on that build.

## Wrong or missing answers

- [ ] (17) Analyze says "x-intercepts: none" for 5x − 2ln(−2x−2) − 5, which has a zero just left of its asymptote x = −1. The search for zeros misses one that close to a pole. **The only known false statement**, so first.
- [ ] (17) `cos(x)=2` answers x = ±1.31696i, while its steps say "no real solution". One of the two should change.
- [ ] (17) `implicitdiff(x^2+y^2=1,x,y)` gives "Bad Argument Value" when x holds a value. The other commands treat x as free since build 17.
- [ ] (17) `sum(cos(pi/k)-cos(pi/(k+1)),k,3,inf)` comes back unsolved on the calculator, with or without a value in k. The PC build gives −1/2, so start with what differs between the two builds.
- [ ] Analyze does not see that sin(2x+π/6) is periodic, and shows −2π to 2π instead of one period.
- [ ] Two very close poles whose denominator is not a polynomial can be missed: the definite integral then comes back unsolved.
- [ ] Inequalities whose answer depends on a letter's sign (`a*x>1`, `a*sin(x)>1`) stay as typed. Hard: the answer needs cases.

## Steps

- [ ] (17) `sin^2(x)>cos(x)`, typed that way, does not offer its steps, though they exist; `sin(x)^2>cos(x)` does. The test is `trig_ineq` in `focus_steps.cc`, which reads the text.
- [ ] (17) `diff(x^2,x)+x` with x holding a value offers steps and shows none.
- [ ] `ln(sin(x))<0` is solved but has no steps (none are offered).
- [ ] 60 of the 134 test problems that offered steps without having any still do, nearly all integrals such as 1/(√(x²+1)+1). Hard: the chip is decided before the search, and only the search itself knows.

## Speed

Times on the emulator.

| What | Time |
|---|---|
| Steps of (x³+x)/(x²−2x+5)² (49 s in build 15) | 62 s |
| Steps of x²/(x²+x+1)² | 51 s |
| Steps of ∫cot⁵(2x) from π/8 to π/4 | 19 s |
| Answer of `cos(x/2)<cos(x)` | 17 s |
| Steps of ∫√(tan x) from 0 to 1 | 17 s |
| Steps of ∫tan x/√(9−cos²x) | 13 s |

For the first two, the search tries substitutions before the partial fractions and in too shallow a first round (`square()` and the `maxlev_` loop in `steps.cc`).

## Graphs

- [ ] tan(xy)=1 is drawn as fragments at the opening window, because its branches are closer than the 6-pixel cells (tan(0.1xy)=1 is right). Hard: it needs the contours of xy.

## Not tested

- [ ] Builds 14 to 17 have no timings from a real calculator.
