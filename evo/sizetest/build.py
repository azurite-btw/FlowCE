#!/usr/bin/env python3
"""build.py <rEVOluTIon folder> [bytes]...: the size test as out/size<KB>.evapp, by default 2.4 MB (FlowCE's size on the Evo),
1.5 MB and 0.9 MB. Needs arm-none-eabi-gcc in PATH; the SDK's own files stay as they are."""
import sys, tempfile
from array import array
from pathlib import Path
H = Path(__file__).resolve().parent; S = Path(sys.argv[1]).resolve(); sys.path.insert(0, str(S / 'evoker/tools'))
import build_app, evimg, evopack
evimg.IMAGE_MAX = 0x300000  # (2 MB there, "sanity bound"; the archive is 3 MB)
cc, ld = build_app.find_cc(), build_app.find_ld()
(H / 'out').mkdir(exist_ok=True)
for size in [int(a) for a in sys.argv[2:]] or [2400000, 1500000, 900000]:
    with tempfile.TemporaryDirectory() as t:
        t = Path(t); n = (size - 3000) // 8
        s = (S / 'api/app.ld').read_text(); assert s.count('LENGTH = 0x200000') == 1
        (t / 'app.ld').write_text(s.replace('LENGTH = 0x200000', 'LENGTH = 0x300000'))
        src = [H / 'a_main.c', t / 'b.S', H / 'c_mid.c', t / 'd.S', H / 'e_end.c']
        for k, f, seed in ((1, 'b', 0x1111), (2, 'd', 0x2222)):
            (t / f'{f}.bin').write_bytes(array('I', ((i + 1) * 0x9E3779B1 & 0xffffffff ^ seed for i in range(n))).tobytes())
            (t / f'{f}.S').write_text(f'.section .rodata.fill{k},"a"\n.balign 4\n.global fill{k}, fill{k}_end\n.hidden fill{k}, fill{k}_end\n'
                                      f'fill{k}:\n.incbin "{t}/{f}.bin"\nfill{k}_end:\n')
        obj = []
        for x in src:
            obj.append(t / f'{x.stem}.o'); build_app.compile_source(cc, x, obj[-1], ['-Wall', '-Wextra'])
        api, build_app.API = build_app.API, t
        image = build_app.link_app(cc, ld, obj, t / 'app.elf', 'app_main')
        build_app.API = api
        p = evopack.build_app_package(image, f'SIZE {size // 1000}K', 'Runs in place, checks itself')
        o = H / f'out/size{size // 1000}.evapp'; o.write_bytes(p); print(o, len(p), 'bytes')
