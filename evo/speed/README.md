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

Emulated chip: all nine right, at two places in the archive and in RAM. Real Evo: not run yet.
