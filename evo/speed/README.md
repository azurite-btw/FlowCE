# Speed test: the first math on a real Evo

Nine problems as FlowCE's console answers them, each timed and checked against the PC build's answer. Only for measuring: no input.

    SDK=evo/rEVOluTIon ARM=<arm-none-eabi-gcc's bin folder> evo/math/build.sh      # out/speed.evapp (1.9 MB)
    python3 evo/speed/check.py                                                    # on an emulated Cortex-M33 (needs unicorn)
    python3 evo/sizetest/install.py evo/rEVOluTIon evo/speed/out/speed.evapp      # 1.9 MB must be free: remove the size test first

Linked with the SDK's own C library (api/libc), which is built with r9 kept: stage 3's blocker is gone. What it needed:
- `evo/sdk_compat.h`: a few declarations its headers lack
- `evo/libc.c`: a stable sort, and 31-bit random numbers (with the SDK's 15 bits `factor(x^8-1)` never ends)

Heap 68 KB on the emulator: 230 KB of RAM are two drawing buffers of the PC's test code, which the app won't have.
Running out of memory isn't handled yet, so don't add heavy problems.

Emulated chip: all nine right, at two places in the archive and in RAM. 

Real TI-84 Evo (2026-12-29), all nine right, 5,109 ms together:

| problem | ms |
|---|---|
| `1/2+1/3` | 7 |
| `solve(x^2=8,x)` | 38 |
| `diff(x^9*sin(x),x)` | 14 |
| `factor(x^8-1)` | 112 |
| `integrate(x^2*exp(x),x)` | 59 |
| `integrate(1/(x^2+9),x)` | 72 |
| `limit(sin(x)/x,x,0)` | 20 |
| `integrate(1/(x^4+1),x,0,inf)` | 1,098 |
| `tan(x)=x+sin(x)` | 3,689 |

The last two are about 32 and 121 million instructions (evo/math, counted from code size): 29-33 million a second, some 5 cycles each
at 156 MHz. Likely the archive's wait states, not measured apart; then the busiest code in RAM would be the way to speed it up.
