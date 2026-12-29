#!/usr/bin/env python3
"""compare_ce.py [-j jobs] [-s state] [-o folder] <file of scenes> [name...]: the same keys pressed in FlowCE for the CE (a CEmu state at the console,
tools/emu) and in out/flowce.evapp (screens.py), and each screen of one against the other's, without the status line (the CE's has a battery). A
scene: `name: key key...`, the keys of screens.py, `p:text` a text on the line at once (~ a space), `wN` N s more for the CE, `restart` 2nd quit and FlowCE opened again. A scene that differs is
pressed on the CE again from up to 3 other start times, as tools/bench/check.py does (its emulator's clock jumps hold a key too long): only what differs each
time counts, up to 40 pixels apart (a graph's mark a pixel over) as `small`. What differs: <folder>/<scene>-<n>.png, CE left.
Env: NM (arm-none-eabi-nm), PYTHONPATH with unicorn."""
import argparse, os, re, struct, subprocess, sys, time, zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
from PIL import Image
H = Path(__file__).resolve().parent; sys.path[:0] = [str(H), str(H.parents[1] / 'tools/emu')]
import screens
B = Path(os.environ.get('KB', Path.home() / 'Projects/flowce-bench'))
CE = dict(f1='y=', f2='window', f3='zoom', f4='trace', f5='graph', x='xton', lparen='(', rparen=')', neg='(-)', square='sq', frac='apps', dot='.', add='+', sub='-', mul='*', div='/', pow='^', **{f'd{i}': str(i) for i in range(10)})
def ce(state, keys, limit, shift=0):
    from cemu import Emu
    e = Emu(image=str(B / f'emu/states/{state}.ce')); e.run(800 + shift); e.wait_idle(timeout=5000); out = []; bmp = f'/tmp/cmp_{os.getpid()}.bmp'
    for k in keys:
        if re.match(r'w\d+$', k): e.run(int(k[1:]) * 1000); continue
        if k == 'restart':
            for x, ms in ('2nd', 150), ('mode', 4000), ('clear', 1000), ('apps', 6000), ('2', 6000): e.cmd(f'key {x} 60'); e.run(ms)
            continue
        if k[:2] == 'p:': e.paste(k[2:].replace('~', ' ')); e.run(100); continue
        e.cmd(f'key {CE.get(k, k)} 40'); e.wait_idle(step=20, timeout=limit * 1000); h = e.hash(); q = t = 0
        while t < 20000 and q < 1500: # (what comes when nothing is pressed is drawn, too)
            e.run(50); t += 50; g = e.hash(); q = q + 50 if g == h else 0; h = g
        e.cmd(f'screenshot {bmp}'); out.append(Image.open(bmp).convert('RGB').tobytes())
    e.close(); os.remove(bmp); return out
UP = {'^': '/', '/': '*', '*': '-', '-': '+'} # (2nd: what the CE has on the first of each pair is printed on the second there)
def evo(keys):
    A = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([os.environ.get('NM', 'arm-none-eabi-nm'), str(B / 'evo/obj-sdk-app/app.elf')], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}
    out = []; w = lambda u, a: struct.unpack('<I', u.mem_read(a, 4))[0]
    def grab(u, f):
        v = struct.unpack('<76800H', u.mem_read(screens.check.FB, 153600)); out.append(b''.join(bytes(((p >> 11) << 3, (p >> 6 & 31) << 3, (p & 31) << 3)) for p in v))
    screens.png = grab
    def paste(u, t): # (and the caret to its end, as tools/emu/cemu.py's)
        u.mem_write(w(u, A['_ZL9Edit_Line']), t.encode() + b'\0'); u.mem_write(A['Cursor'], struct.pack('<i', len(t) - max(0, len(t) - 38))); u.mem_write(w(u, A['Line']) + w(u, A['Last_Line']) * 16 + 8, struct.pack('<ii', max(0, len(t) - 38), len(t)))
    screens.paste = paste
    files, parts = {}, [['enter', 'enter', 'enter']]
    keys = [UP.get(k, k) if b == '2nd' else k for b, k in zip(['', *keys], keys)]
    for k in keys:
        if k == 'restart': parts[-1] += ['2nd', 'mode']; parts.append(['wait:8000'])
        elif not re.match(r'w\d+$', k): parts[-1] += [k] if k[:2] == 'p:' else [k, '=s']
    for p in parts: said, alive = screens.play((H / 'out/flowce.evapp').read_bytes(), H, p, files=files)
    return out, said
def differ(a, b): # pixels away from each other by more than the colors' rounding, below the status line
    return [i // 3 for i in range(16 * 960, len(a), 3) if any(abs((a[i + c] >> 3) - (b[i + c] >> 3)) > 1 for c in range(3))] if a != b else []
def go(a):
    name, keys, state, limit, folder = a; keys = keys.split(); t = time.monotonic(); L = []; bad = small = 0
    try:
        X = [ce(state, keys, limit)]; y, said = evo(keys); off = lambda: any(all(differ(x[n], y[n]) for x in X) for n in range(min(len(y), len(X[0]))))
        for shift in 91, 37, 153:
            if not off(): break
            X.append(ce(state, keys, limit, shift))
    except Exception as e: return name, 0, 1, 0, [f'  {name}: {type(e).__name__} {e}']
    shown = [k for k in keys if k[:2] != 'p:' and k != 'restart' and not re.match(r'w\d+$', k)]
    if said: L.append(f'  the Evo said {said}')
    for n, k in enumerate(shown):
        if n >= len(y): L.append(f'  {n} {k}: the Evo has no screen'); bad += 1; break
        x = min((x[n] for x in X), key=lambda a: len(differ(a, y[n]))); d = differ(x, y[n])
        if d:
            small += len(d) <= 40; bad += len(d) > 40; r = [p // 320 for p in d]; c = [p % 320 for p in d]; L.append(f'  {n} {k}: {len(d)} pixels, rows {min(r)}-{max(r)}, columns {min(c)}-{max(c)}')
            im = Image.new('RGB', (644, 240), 'red'); im.paste(Image.frombytes('RGB', (320, 240), x), (0, 0)); im.paste(Image.frombytes('RGB', (320, 240), y[n]), (324, 0)); im.save(f'{folder}/{name}-{n:02d}.png')
    return name, len(shown), bad, small, L + [f'  ({time.monotonic() - t:.0f} s)']
if __name__ == '__main__':
    a = argparse.ArgumentParser(); a.add_argument('file'); a.add_argument('names', nargs='*'); a.add_argument('-j', type=int, default=8); a.add_argument('-s', default='dev'); a.add_argument('-t', type=int, default=120); a.add_argument('-o', default='/tmp/compare_ce'); A = a.parse_args()
    os.makedirs(A.o, exist_ok=True); Q = [l.strip().split(': ', 1) for l in open(A.file) if ': ' in l and l[0] != '#']; Q = [q for q in Q if not A.names or q[0] in A.names]; N = D = S = 0
    with ProcessPoolExecutor(A.j, max_tasks_per_child=4) as p:
        for name, n, bad, small, L in p.map(go, [(*q, A.s, A.t, A.o) for q in Q]): N += n; D += bad; S += small; print(f'{name}: {n} screens, {bad} differ, {small} small', *(L if bad or small else []), sep='\n', flush=True)
    print(N, 'screens,', D, 'differ,', S, 'small')
