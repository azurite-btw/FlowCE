#!/usr/bin/env python3
"""compare_ce.py [-j jobs] [-s state] [-o folder] <file of scenes> [name...]: the same keys pressed in FlowCE for the CE (a CEmu state at the console,
tools/emu) and in out/flowce.evapp (screens.py), and each screen of one against the other's, without the status line (the CE's has a battery). A
scene: `name: key key...`, the keys of screens.py, `p:text` a text on the line at once (~ a space), `wN` N s more for the CE. What differs: <folder>/<scene>-<n>.png, CE left.
Env: NM (arm-none-eabi-nm), PYTHONPATH with unicorn."""
import argparse, os, re, struct, subprocess, sys, time, zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from PIL import Image
H = Path(__file__).resolve().parent; sys.path[:0] = [str(H), str(H.parents[1] / 'tools/emu')]
import screens
B = Path(os.environ.get('KB', Path.home() / 'Projects/flowce-bench'))
CE = dict(f1='y=', f2='window', f3='zoom', f4='trace', f5='graph', x='xton', lparen='(', rparen=')', neg='(-)', square='sq', dot='.', add='+', sub='-', mul='*', div='/', pow='^', **{f'd{i}': str(i) for i in range(10)})
def ce(state, keys, limit):
    from cemu import Emu
    e = Emu(image=str(B / f'emu/states/{state}.ce')); e.run(800); e.wait_idle(timeout=5000); out = []; bmp = f'/tmp/cmp_{os.getpid()}.bmp'
    for k in keys:
        if re.match(r'w\d+$', k): e.run(int(k[1:]) * 1000); continue
        if k[:2] == 'p:': e.paste(k[2:].replace('~', ' ')); e.run(100); continue
        e.cmd(f'key {CE.get(k, k)} 40'); e.wait_idle(step=20, timeout=limit * 1000); h = e.hash(); q = t = 0
        while t < 20000 and q < 1500: # (what comes when nothing is pressed is drawn, too)
            e.run(50); t += 50; g = e.hash(); q = q + 50 if g == h else 0; h = g
        e.cmd(f'screenshot {bmp}'); out.append(Image.open(bmp).convert('RGB').tobytes())
    e.close(); os.remove(bmp); return out
def evo(keys):
    A = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([os.environ.get('NM', 'arm-none-eabi-nm'), str(B / 'evo/obj-sdk-app/app.elf')], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}
    out = []; w = lambda u, a: struct.unpack('<I', u.mem_read(a, 4))[0]
    def grab(u, f):
        v = struct.unpack('<76800H', u.mem_read(screens.check.FB, 153600)); out.append(b''.join(bytes(((p >> 11) << 3, (p >> 6 & 31) << 3, (p & 31) << 3)) for p in v))
    screens.png = grab; screens.paste = lambda u, t: u.mem_write(w(u, A['_ZL9Edit_Line']), t.encode() + b'\0')
    said, alive = screens.play((H / 'out/flowce.evapp').read_bytes(), H, ['enter', 'enter', 'enter'] + [x for k in keys if not re.match(r'w\d+$', k) for x in ([k] if k[:2] == 'p:' else [k, '=s'])])
    return out, said
def differ(a, b): # pixels away from each other by more than the colors' rounding, below the status line
    return [i // 3 for i in range(16 * 960, len(a), 3) if any(abs((a[i + c] >> 3) - (b[i + c] >> 3)) > 1 for c in range(3))] if a != b else []
def go(a):
    name, keys, state, limit, folder = a; keys = keys.split(); t = time.monotonic(); L = []; bad = 0
    try: x = ce(state, keys, limit); y, said = evo(keys)
    except Exception as e: return name, 0, 1, [f'  {name}: {type(e).__name__} {e}']
    shown = [k for k in keys if k[:2] != 'p:' and not re.match(r'w\d+$', k)]
    if said: L.append(f'  the Evo said {said}')
    for n, k in enumerate(shown):
        if n >= len(y): L.append(f'  {n} {k}: the Evo has no screen'); bad += 1; break
        d = differ(x[n], y[n])
        if d:
            bad += 1; r = [p // 320 for p in d]; c = [p % 320 for p in d]; L.append(f'  {n} {k}: {len(d)} pixels, rows {min(r)}-{max(r)}, columns {min(c)}-{max(c)}')
            im = Image.new('RGB', (644, 240), 'red'); im.paste(Image.frombytes('RGB', (320, 240), x[n]), (0, 0)); im.paste(Image.frombytes('RGB', (320, 240), y[n]), (324, 0)); im.save(f'{folder}/{name}-{n:02d}.png')
    return name, len(shown), bad, L + [f'  ({time.monotonic() - t:.0f} s)']
if __name__ == '__main__':
    a = argparse.ArgumentParser(); a.add_argument('file'); a.add_argument('names', nargs='*'); a.add_argument('-j', type=int, default=8); a.add_argument('-s', default='dev'); a.add_argument('-t', type=int, default=120); a.add_argument('-o', default='/tmp/compare_ce'); A = a.parse_args()
    os.makedirs(A.o, exist_ok=True); Q = [l.strip().split(': ', 1) for l in open(A.file) if ': ' in l and l[0] != '#']; Q = [q for q in Q if not A.names or q[0] in A.names]; N = D = 0
    with ProcessPoolExecutor(A.j, max_tasks_per_child=4) as p:
        for name, n, bad, L in p.map(go, [(*q, A.s, A.t, A.o) for q in Q]): N += n; D += bad; print(f'{name}: {n} screens, {bad} differ', *(L if bad else []), sep='\n', flush=True)
    print(N, 'screens,', D, 'differ')
