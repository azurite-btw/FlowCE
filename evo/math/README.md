# Stage 2: the math on the Evo's processor, without the Evo

giac, steps and Analyze with the PC build's test driver, compiled as an EVOKER app is (Cortex-M33, no FPU, position independent,
r9 as the table's address), run on an emulated chip and compared with the PC build. Nothing goes on a calculator.

    ARM=<arm-none-eabi-gcc's bin folder> evo/math/build.sh      (after hb.sh: it uses the PC build's tree)
    python3 evo/math/run.py -H 241664 tools/hostgiac/known.txt  (-S steps, -A Analyze; needs unicorn)

`patch.py` is all that giac needed: 32-bit sizes, and a gen of 12 bytes with full doubles (16 as the compiler lays it out).

## Results (28-29 December 2026, 236 KB of heap: the estimate for a real Evo)

| | problems | same | other order of terms | differ |
|---|---|---|---|---|
| known answers | 1,037 | 1,031 | 4 | 2 |
| steps | 688 | 676 | 11 | 1 |
| Analyze | 369 | 365 | 2 | 2 |

Other order: giac sorts some terms by the address of a function, so each build has its own order.

The five that differ:
- `integrate(1/x^3,x,-1,2)`: out of memory (300 KB without the limit; its numeric integration keeps splitting the interval)
- `integrate(x^2/(x^8+1),x,0,inf)`: right, but over the 100 s given beside the others (43 s of emulation alone)
- steps of `integrate(sqrt(x)/sqrt(1+x^3),x)`: out of memory (309 KB without the limit)
- Analyze `2*x^4-x^(2/5)+9*x^(1/4)-3/x^3`: out of memory
- Analyze `2*x^6-4*x^4+6*sqrt(x)+x^(2/5)`: WRONG, the critical number 1.04386 is missing. The PC build is unsure there too:
  `60*x^6-80*x^4+15*sqrt(x)+2*x^(2/5)=0` gives 1.04385 and 1.04386 (one root), and 0.753493 for 0.753487. Cause not found.

Out of memory crashes in this test. The CE app gives back 8 KB and stops giac; done here too, but all three needed more than that.

Memory: known answers' median 14 KB of heap (8 KB of it the reserve), stack at most 20 KB: the SDK's 16 KB is too small.
Work: 1-6 million instructions for a usual problem, 32 for `integrate(1/(x^4+1),x,0,inf)`, 121 for `tan(x)=x+sin(x)`. At 156 MHz and
one a cycle: 0.01-0.04 s, 0.2 s, 0.8 s. The real chip is slower by its archive's wait states: to be measured.

## For stage 3

- The C library isn't built with r9 kept: its `qsort` and `strtod` call back (comparison, malloc) with their own value in r9.
  `evo/libc.c` replaces the first; the shim restores r9 for malloc, with a fixed address that an app doesn't have.
- The same library finds its own variables (stdio, malloc, locale, errno) by fixed addresses, which an app can't. Solved: the SDK's
  own library (api/libc) is built as the app is, see evo/speed. `src/allocator_custom.c` can replace malloc (its pools assume the CE's sizes).
- The reserve for running out of memory can be larger than 8 KB here.
