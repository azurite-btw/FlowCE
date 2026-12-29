# Size test for the TI-84 Evo

Does the Evo take and run one app file as large as FlowCE (about 2.4 MB)? rEVOluTIon's tools stop at 2 MB; whether the calculator does is not known.

    python3 build.py <rEVOluTIon folder>                 # out/size2400.evapp, size1500.evapp, size900.evapp
    python3 check.py out/*.evapp                         # on an emulated Cortex-M33 (needs unicorn)
    python3 install.py <rEVOluTIon folder> out/size2400.evapp

Built with rEVOluTIon 7484db9 and Arm GNU Toolchain 14.2. The app shows "ALL PARTS OK" or the part that failed, the time to read the filler and the free RAM. Remove it with DEL in EVOKER. A failure of 2400: try 1500, then 900, to find the limit.

Result on a calculator: not run yet.
