#!/usr/bin/env python3
"""quick.py: quick key presses in out/flowce.evapp must end on the screen of slow ones, as tools/bench's histshots.py (long-fast), cardtest.py, steptest.py and
graphtest.py ask of the CE. The processor's time counts (its code's bytes, BYTES a ms), and a press is seen only by a look at the keys while it is held:
a real OS keeps more of them. Env: PYTHONPATH with unicorn."""
import hashlib, sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; sys.path.insert(0, str(H))
import screens; from screens import K, TICKS, DELAY, DOWN, check
from unicorn import *; from unicorn.arm_const import *
BYTES = 81000 # (156 MHz, 5 cycles an instruction: measured on a TI-84 Evo)
class done(Exception): pass
def play(first, quick, gap, hold=40): # first: slow keys; quick: held `hold` ms, `gap` ms between; the screen's hash after them
    s = dict(ms=0., cpu=False, again=False, n=0, seen=0, rest=0, slept=0); first = [*first]; T = []; got = [False] * len(quick)
    def now(): return next(((i, K[k]) for i, (k, a, b) in enumerate(T) if a <= s['ms'] < b), (None, 0))
    def call(u, i):
        r = lambda n: u.reg_read((UC_ARM_REG_R0, UC_ARM_REG_R1)[n]); v = 0
        if i == 6: v = K['enter']
        elif i == 7:
            s['rest'] = s['rest'] + s['slept'] if not T or s['ms'] > T[-1][2] else 0; s['slept'] = 0
            if first:
                if s['rest'] > 40: v = K[first.pop(0)]; s['rest'] = 0
            elif quick and not T:
                if s['rest'] > 40:
                    if not s['cpu']: s['cpu'] = s['again'] = True; u.emu_stop(); return # (from here on the time counts: run() goes on)
                    t = s['ms'] + 20
                    for k in quick: T.append((k, t, t + hold)); t += hold + gap
            else:
                n, k = now()
                if n is not None and not got[n]: got[n] = True; v = k
                elif s['rest'] > 60:
                    raise done
        elif i == DELAY: s['ms'] += r(0); s['slept'] = 1
        elif i == TICKS: s['ms'] += .05; v = s['ms']
        elif i == DOWN:
            n, k = now(); v = n is not None and k == r(0)
            if v: got[n] = True
        u.reg_write(UC_ARM_REG_R0, int(v) if i != 5 else 0)
    keep = []
    def block(u, a, n, _): s['ms'] += n / BYTES
    def uc(*a):
        u = Uc(*a); keep.append(u); start = u.emu_start
        def go(a, end):
            start(a, end)
            while s['again']: s['again'] = False; u.ctl_flush_tb(); u.hook_add(UC_HOOK_BLOCK, block); start(u.reg_read(UC_ARM_REG_PC) | 1, end)
        u.emu_start = go; return u
    check.Uc = uc
    try: check.run((H / 'out/flowce.evapp').read_bytes(), 0, api_call=call)
    except done: pass
    return hashlib.md5(bytes(keep[0].mem_read(check.FB + 16 * 640, 153600 - 16 * 640))).hexdigest(), sum(got)
START = ['enter'] * 3; HIST = [k for i in range(1, 22) for k in (*str(i), 'add', '1', 'enter')]
STEPS = dict(poly='x pow 2', xsin='x mul sin x rparen', quad='x pow 2 right mul sin x rparen', frac='1 div x pow 2 right add 1') # (steptest.py's: their derivatives)
def job(j): return j[:3], play(*j[3:])
def jobs():
    G = dict(sin=['sin', 'x', 'rparen'], inv=['1', 'div', 'x'], sq=['x', 'pow', '2', 'right', 'sub', '3'])
    for g, k in G.items():
        for m in (['f5'], ['f5', 'f1']):
            for gap, hold in (3000, 30), (300, 30), (300, 120), (200, 60), (500, 60), (700, 200): yield f'5 taps, {g}, ' + ('trace' if m[1:] else 'move'), gap, hold, START + k + m, ['right'] * 5, gap, hold
    for q, k in STEPS.items():
        S = START + ['f2', '1', *k.split(), 'enter', 'enter']
        for gap in 3000, 60, 120, 250: yield f'8 downs, all steps, {q}', gap, 40, S + ['f5'], ['down'] * 8, gap
        for gap in 3000, 60, 120, 200, 400: yield f'6 rights, a step at a time, {q}', gap, 40, S, ['right'] * 6, gap
    for gap in 3000, 60, 120: yield 'history, 21 ups', gap, 40, START + HIST, ['up'] * 21, gap; yield 'history, 15 downs', gap, 40, START + HIST + ['up'] * 21, ['down'] * 15, gap
if __name__ == '__main__':
    bad = 0; slow = {}
    with ProcessPoolExecutor(14) as p:
        for (n, gap, hold), (h, seen) in p.map(job, jobs()):
            if gap == 3000: slow[n] = h, seen; continue
            ok = h == slow[n][0]; bad += not ok; print('same' if ok else 'ELSEWHERE', n, f'gap {gap} hold {hold}: {seen} presses seen, slow {slow[n][1]}')
    print(bad, 'end elsewhere'); sys.exit(bad > 0)
