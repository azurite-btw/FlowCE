"""link.py <rEVOluTIon folder> <objects> [1]: the speed test as out/speed.evapp (1: FlowCE, ../app/out/flowce.evapp), with the SDK's linker script and packer."""
import sys, tempfile
from pathlib import Path
H = Path(__file__).resolve().parent; S = Path(sys.argv[1]).resolve(); O = Path(sys.argv[2]); APP = len(sys.argv) > 3; sys.path.insert(0, str(S / 'evoker/tools'))
import build_app, evimg, evopack
evimg.IMAGE_MAX = 0x300000  # (2 MB there; the calculator takes 2.4, evo/sizetest)
s = (S / 'api/app.ld').read_text(); assert s.count('LENGTH = 0x200000') == 1
(O / 'app.ld').write_text(s.replace('LENGTH = 0x200000', 'LENGTH = 0x300000')); build_app.API = O
image = build_app.link_app(build_app.find_cc(), build_app.find_ld(), sorted(O.rglob('*.o')), O / 'app.elf', '_start', *((130000, 65536) if APP else (60000, 49152)), evimg.FLAG_DIRECT_SCREEN)
h = evimg.validate(image); print({k: h[k] for k in ('text_size', 'data_size', 'bss_size', 'stack_size', 'reloc_count')})
p = evopack.build_app_package(image, *(('FLOWCE TEST', 'Experimental: do not use') if APP else ('FLOWCE SPEED', 'A few problems, timed')))
F = H.parent / ('app/out/flowce.evapp' if APP else 'speed/out/speed.evapp'); F.parent.mkdir(exist_ok=True); F.write_bytes(p); print(F, len(p), 'bytes')
