# Size test for the TI-84 Evo

Does the Evo take and run one app file as large as FlowCE (about 2.4 MB)? rEVOluTIon's tools stop at 2 MB; whether the calculator does is not known.

    python3 build.py <rEVOluTIon folder>                 # out/size2400.evapp, size1500.evapp, size900.evapp
    python3 check.py out/*.evapp                         # on an emulated Cortex-M33 (needs unicorn)
    python3 install.py <rEVOluTIon folder> out/size2400.evapp

Built with rEVOluTIon 7484db9 and Arm GNU Toolchain 14.2. The app shows "ALL PARTS OK" or the part that failed, the time to read the filler and the free RAM. Remove it with DEL in EVOKER. A failure of 2400: try 1500, then 900, to find the limit.

Needs EVOKER 2.0 or newer on the calculator: apps run in place from the archive only since then (upstream a0f1d59, 2026-12-26). Tests on OS 7.1.0.4421 before that (2026-12-20/21, with 1.x and hand-made payloads) crashed when code in the archive looped or used the stack; why is not known, so this is also a test of that.

Result on a real TI-84 Evo (2026-12-28, installed with rEVOluTIon 2.2.1): size2400 (2,398,804 bytes in one file) shows "ALL PARTS OK". So the calculator takes one file of that size, and code in it runs in place with loops, calls and the stack. 2,397,000 bytes read in 185 ms (13 MB/s, the checking loop included). Free RAM 250,736 bytes, with EVOKER's back buffer (153,600) and a 16 KB stack taken off: about 404 KB for an app with DIRECT_SCREEN.
