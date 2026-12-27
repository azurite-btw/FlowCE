# Refactoring and checks to do

Apart from [remaining.md](remaining.md), which lists what is left to fix. None of these is started.

1. **Slowest graphs.** Profile curves like `sin(xy)=1/2` (5 to 13 s; a first profile is in [remaining.md](remaining.md), Fixes), then decide whether a speedup is worthwhile.
2. **`steps_input` in `src/focus.cc`.** Replace the chain of about 20 text comparisons with a small table. Cleanup only, no speed gain.
