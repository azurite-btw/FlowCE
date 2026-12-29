"""link.py <rEVOluTIon folder> <objects>: the speed test as out/speed.evapp, with the SDK's linker script and packer."""
import sys, tempfile
from pathlib import Path
H = Path(__file__).resolve().parent; S = Path(sys.argv[1]).resolve(); O = Path(sys.argv[2]); sys.path.insert(0, str(S / 'evoker/tools'))
import build_app, evimg, evopack
evimg.IMAGE_MAX = 0x300000  # (2 MB there; the calculator takes 2.4, evo/sizetest)
s = (S / 'api/app.ld').read_text(); assert s.count('LENGTH = 0x200000') == 1
(O / 'app.ld').write_text(s.replace('LENGTH = 0x200000', 'LENGTH = 0x300000')); build_app.API = O
image = build_app.link_app(build_app.find_cc(), build_app.find_ld(), sorted(O.rglob('*.o')), O / 'app.elf', '_start', 60000, 49152, evimg.FLAG_DIRECT_SCREEN)
h = evimg.validate(image); print({k: h[k] for k in ('text_size', 'data_size', 'bss_size', 'stack_size', 'reloc_count')})
p = evopack.build_app_package(image, 'FLOWCE SPEED', 'A few problems, timed'); (H / 'out').mkdir(exist_ok=True)
(H / 'out/speed.evapp').write_bytes(p); print(H / 'out/speed.evapp', len(p), 'bytes')
