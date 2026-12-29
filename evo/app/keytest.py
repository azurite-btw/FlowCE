#!/usr/bin/env python3
"""keytest.py: every key of the Evo that types something, alone, with 2nd and with alpha, in out/flowce.evapp: the line must hold what is printed on the
key (from a photo of the keypad), with the caret where the next key belongs (on an empty line ) has nothing to close). Env as compare_ce.py's (. evo/app/env.sh). 10 s."""
import os, struct, subprocess, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; sys.path.insert(0, str(H))
import screens
B = Path(os.environ.get('KB', Path.home() / 'Projects/flowce-bench'))
ONE = {'frac': '(9)/()', 'pow': '^(9)', 'sin': 'sin(9)', 'cos': 'cos(9)', 'tan': 'tan(9)', '/': '(9)/()', 'square': '^(2)9', ',': ',9', '(': '(9)', ')': '9', '*': '*9', 'log': 'log10(9)', '-': '-9',
       'ln': 'ln(9)', '+': '+9', 'sto': '=>9', '.': '.9', 'neg': '-9', 'x': 'x9'} | {d: d + '9' for d in '0123456789'}
TWO = {'math': '=9', 'pow': 'surd(,9)', 'sin': 'asin(9)', 'cos': 'acos(9)', 'tan': 'atan(9)', '/': 'pi*9', 'square': 'sqrt(9)', ',': 'E9', '(': '{9}', ')': '}9', '*': 'e*9', 'log': '10^(9)', '-': '[9]',
       'ln': 'exp(9)', '+': ']9', '.': 'i*9', 'neg': 'ans()*9'} | {d: f'Y{d}9' for d in '123456789'}
ALPHA = {k: c + '9' for c, k in screens.L.items()} | {'sto': 'x9', '3': 'theta9', '0': ' 9', '.': ':9', 'neg': '?9', 'toggle': '"9'}
def go(a):
    k, want = a; S = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([os.environ['NM'], str(B / 'evo/obj-sdk-app/app.elf')], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}
    got = []; screens.png = lambda u, f: got.append(bytes(u.mem_read(struct.unpack('<I', u.mem_read(S['_ZL9Edit_Line'], 4))[0], 60)).split(b'\0')[0].decode('latin-1'))
    screens.play((H / 'out/flowce.evapp').read_bytes(), H, ['enter', 'enter', 'enter', *k, '9', '=s']); return ' '.join(k), want, got[0] if got else None
if __name__ == '__main__':
    J = [([k], w) for k, w in ONE.items()] + [(['2nd', k], w) for k, w in TWO.items()] + [(['alpha', k], w) for k, w in ALPHA.items()]
    with ProcessPoolExecutor(int(os.environ.get('JOBS', 16))) as p: R = list(p.map(go, J))
    bad = [r for r in R if r[1].replace('*', '') != (r[2] or '').replace('*', '')]
    for k, w, g in bad: print(f'{k}: {g!r}, not {w!r}')
    print(len(R), 'keys,', len(bad), 'wrong'); sys.exit(bool(bad))
