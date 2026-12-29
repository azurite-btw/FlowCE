#!/usr/bin/env python3
"""answers.py [-j jobs] [-t seconds] [-o results] <file of input TAB answer>: each problem entered in out/flowce.evapp on an emulated Cortex-M33 (a
fresh start each; one that differs again, after the lines before it that store, purge or set a mode), and its answer in the history against the file's (tools/hostgiac/known.txt: the PC build's). NM: arm-none-eabi-nm. Needs unicorn."""
import argparse, os, struct, subprocess, time
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from screens import H, K, TICKS, DELAY, check
from unicorn.arm_const import *
ELF = H.parents[2] / 'flowce-bench/evo/obj-sdk-app/app.elf'; RAM = check.RAM
SYM = {l.split()[-1]: int(l.split()[0], 16) for l in subprocess.run([os.environ.get('NM', 'arm-none-eabi-nm'), ELF], capture_output=True, text=True, check=True).stdout.splitlines() if len(l.split()) == 3}
P = (H / 'out/flowce.evapp').read_bytes()
class done(Exception): pass
SETS = (':=', '=>', 'purge(', 'angle_radian(', 'assume(', 'restart', 'python_compat(', 'with_sqrt(', 'autosimplify(')
def solve(q, limit, before=()):
    s = dict(ms=1000., rest=0, step=0, t=time.monotonic()); got = []; todo = [*before, q]
    def call(u, i):
        w = lambda a: struct.unpack('<I', u.mem_read(a, 4))[0]; v = 0
        if i in (7, 32) and time.monotonic() - s['t'] > limit: got.append('TIME'); raise done # (32: key_down, giac's stop checks)
        if i == 7:
            s['rest'] += s.pop('slept', 0) # (not while it calculates: no wait between two looks)
            if s['rest'] > 8:
                s['rest'] = 0; s['step'] += 1
                if s['step'] < 3: v = K['enter'] # (the start screen)
                elif todo: u.mem_write(w(SYM['_ZL9Edit_Line']), todo.pop(0).encode() + b'\0'); s['t'] = time.monotonic(); v = K['enter']
                else:
                    at = w(SYM['Line']) + 16 * (w(SYM['Last_Line']) - 1); a = w(at) if w(SYM['Last_Line']) else 0
                    got.append(bytes(u.mem_read(a, 2100)).split(b'\0')[0].decode(errors='replace') if a else '(nothing entered)'); raise done
        elif i == 3: got.append('CLOSED: ' + bytes(u.mem_read(u.reg_read(UC_ARM_REG_R2), 64)).split(b'\0')[0].decode())
        elif i == 6: raise done
        elif i == DELAY: s['ms'] += u.reg_read(UC_ARM_REG_R0); s['slept'] = 1
        elif i == TICKS: s['ms'] += .05; v = int(s['ms'])
        u.reg_write(UC_ARM_REG_R0, v)
    try: check.run(P, 0, RAM, call)
    except done: pass
    except Exception as e: got.append(f'CRASH {e}')
    return got[-1] if got else 'ENDED', time.monotonic() - s['t']
flat = lambda t: ' '.join(t.split())
def go(a):
    r = solve(a[0], a[2])
    return *a[:2], *(r if flat(r[0]) == a[1] or r[0] in STOPS or not a[3] else solve(a[0], a[2], a[3]))
STOPS = ('Out of memory', 'TIME', 'Too many recursion levels')
if __name__ == '__main__':
    a = argparse.ArgumentParser(); a.add_argument('file'); a.add_argument('-j', type=int, default=12); a.add_argument('-t', type=int, default=60); a.add_argument('-o', default='/dev/null'); A = a.parse_args()
    Q = [l.rstrip('\n').split('\t')[:2] for l in open(A.file) if '\t' in l and l[0] != '#']; n = Counter(); sets = [i for i, q in enumerate(Q) if any(s in q[0] for s in SETS)]
    Q = [(q, flat(want), A.t, [Q[k][0] for k in sets if k < i]) for i, (q, want) in enumerate(Q)]
    with ProcessPoolExecutor(A.j, max_tasks_per_child=25) as p, open(A.o, 'w', 1) as f:
        for q, want, got, t in p.map(go, Q):
            got = flat(got); k = 'same' if got == want else 'other order' if sorted(got.replace('+', '')) == sorted(want.replace('+', '')) else got if got in STOPS else 'DIFFERENT'
            n[k] += 1; f.write(f'{k}\t{t:.1f}s\t{q}\n' + ('' if k == 'same' else f'  evo {got}\n  pc  {want}\n'))
    print(len(Q), 'problems:', dict(n))
