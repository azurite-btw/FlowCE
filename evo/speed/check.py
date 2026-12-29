#!/usr/bin/env python3
"""check.py [app.evapp]: the speed test on an emulated Cortex-M33, as EVOKER's loader runs it, at two places in the archive and in RAM:
every answer must be right (the times mean nothing here). Needs unicorn (pip)."""
import sys
from pathlib import Path
H = Path(__file__).resolve().parent; sys.path.insert(0, str(H.parent / 'sizetest'))
from check import RAM, run
p = Path(sys.argv[1] if len(sys.argv) > 1 else H / 'out/speed.evapp').read_bytes()
for where in ((0, RAM), (100004, RAM + 0x5a38)):
    out = run(p, *where); print(*out, sep='\n'); assert out[-1] == 'ALL ANSWERS OK'
