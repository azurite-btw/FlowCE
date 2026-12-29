# FlowCE on the TI-84 Evo: the first version with a screen and keys (experimental, do not use)

FlowCE's own screens (`src/`), compiled for the Evo with `FLOWCE_EVO`. What the calculator gives is in one file, `sys.c`: the screen, the clock,
the held keys and the memory. `include/` stands in for the CE toolchain's headers. The CE's code is unchanged without `FLOWCE_EVO`.

    APP=1 SDK=evo/rEVOluTIon ARM=<arm-none-eabi-gcc's bin folder> evo/math/build.sh          # out/flowce.evapp (2.4 MB)
    python3 evo/app/screens.py /tmp/shots enter enter x ^ 2 right + 3 x enter =answer         # typed on an emulated Cortex-M33, /tmp/shots/answer.png
    python3 evo/sizetest/install.py evo/rEVOluTIon evo/app/out/flowce.evapp                   # 2.4 MB must be free: remove the speed test first

- Screen: drawn in the CE's 8 bpp memory (77 KB); the rows that changed are shown at each wait and key check.
- Keys: letters as printed on the Evo. n/d: a fraction. The exact/decimal key: F4 (the answer's other forms); with 2nd: x^-1.
- CLEAR stops a calculation: apps don't see ON. 2nd MODE or 2nd ON leaves FlowCE.
- Memory: 80 KB free for a calculation, besides a 40 KB reserve given back when it runs out: "Out of memory", and FlowCE goes on. A block that
  doesn't fit even then: a message, and FlowCE closes. Stack 64 KB ("Too many recursion levels" 16 KB above its end).
- Graph: a held key moves 25 frames a second at most (without the limit, too fast to follow on the real Evo).

Real TI-84 Evo (2026-12-29): starts, types, answers and graphs, fast; `integrate(1/x^3,x,-1,2)` runs out of memory and `1+1` follows. Saving not tried there yet.

- Files: `FLOWCES` (history, variables, settings), written on quitting (2nd MODE, 2nd ON) if it changed, and `FLOWCEU` (the theme), when it is
  chosen. They stay when the app is deleted. DEL held until the start screen is over starts without the session (one that would end the app).

Not there yet: sessions with a name and programs (the File menu), the battery's level, turning off by itself. 2nd ON during a calculation
waits for its end.

Emulated chip: menus, steps, a graph, letters, stopping, out of memory (`integrate(1/x^3,x,-1,2)`, `expand((x+y+z+a)^60)`), endless recursion;
100 problems in one session lose no memory. Saving: variables, functions, degrees, theme and history back after a restart; 2nd ON from a
menu and a graph; archive full (quit or stay); the session skipped.
