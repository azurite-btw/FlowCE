# Refactoring and checks to do

Apart from [remaining.md](remaining.md), which lists what is left to fix. None of these is started.

1. **Compiler bug check.** Add a script beside `tools/dev/v15_carrycheck.py` that finds the places where clang 22 drops a float's high byte, and run it on the whole app. Seen in `pcurve` (`src/focus_stats.cc`) while making build 70: a loop with `h[c] = cond ? h[N - c] : f(x); if (!fin_(h[c])) h[c] = 0;` lost the `ld a,l` that reloads the high byte, so every value came out near 1e-38 and the curve was drawn flat. The PC build of the same code is right, so only the assembly (`obj/lto.s`) or a picture of the screen shows it.
2. **Slowest graphs.** Profile curves like `sin(xy)=1/2` (5 to 13 s; a first profile is in [remaining.md](remaining.md), Fixes), then decide whether a speedup is worthwhile.
3. **`steps_input` in `src/focus.cc`.** Replace the chain of about 20 text comparisons with a small table. Cleanup only, no speed gain.
