#!/usr/bin/env python3
"""v15_loadcheck.py <lto.s>: refuses a build where a float has lost its high byte (tools/dev/wsl_build_v15.sh
runs it after v15_flagcheck.py).

clang 22 can lose the `ld a, l` that follows the reload of a float's high byte: `ld hl, (iy)` is then
overwritten unread, and the float goes on with the high byte some other value left in a. In pcurve
(src/focus_stats.cc, build 70) every height came out near 1e-38 so; in known_sum (src/answer.cc, up to build 71)
z0 - z1 was z0. Registers are followed through each function (what is live at the end of a block: what the
blocks after it read) to find the loads nothing reads: some 300, most of them pointers loaded for a branch
not taken. Reported are those after which the byte left in a (or e) is a float's: it goes to one of the
runtime's float calls (__fsub), or to the 4th byte of a value in memory. A call of a C function reads no
register (its arguments are on the stack); a call of the runtime's, a return and an unknown jump read all.
Exit 1 and the places when found.
"""
import re, sys
from functools import lru_cache

R = {'a': 1, 'b': 2, 'c': 4, 'd': 8, 'e': 16, 'h': 32, 'l': 64, 'iyh': 128, 'iyl': 256}
R.update(bc=2 | 4 | 512, de=8 | 16 | 1024, hl=32 | 64 | 2048, iy=128 | 256 | 4096)
ALL = 8191
CFUN = re.compile(r'_(_Z|(?!OUTLINED)[A-Za-z])')

def regs(s):
    m = 0
    for w in re.findall(r"[a-z]+", s):
        m |= R.get(w, 0)
    return m

@lru_cache(None)
def parse(x):
    """(what it reads, writes, whether it is a load from memory, the label it may jump to, whether the next is reached)"""
    op, _, rest = x.partition(' ')
    a = [t.strip() for t in rest.split(',')] if rest else []
    if op in ('jr', 'jp', 'djnz'):
        lab, cond = a[-1], len(a) > 1 or op == 'djnz'
        rd = R['b'] if op == 'djnz' else 0
        if not lab.startswith('.L'):
            return (0 if CFUN.match(lab) else ALL), 0, 0, None, cond
        return rd, 0, 0, lab, cond
    if op == 'call':
        f = a[-1]
        return (0, 0 if len(a) > 1 else ALL, 0, None, 1) if CFUN.match(f) else (ALL, 0, 0, None, 1)
    if op in ('ret', 'reti', 'retn', 'rst'):
        return ALL, 0, 0, None, op == 'rst' or bool(a)
    if op in ('ld', 'lea') and len(a) == 2:
        if a[0][0] == '(':
            return regs(a[0]) | regs(a[1]), 0, 0, None, 1
        return regs(a[1]) if '__' not in a[1] else 0, R.get(a[0], 0), op == 'ld' and a[1][0] == '(', None, 1
    if op == 'pop':
        return 0, R.get(a[0], 0), 0, None, 1
    if op in ('xor', 'sub', 'sbc') and len(a) == 2 and a[0] == a[1] and a[0] in R:
        return 0, R[a[0]], 0, None, 1
    if op in ('ldir', 'lddr', 'ldi', 'ldd', 'cpir', 'exx', 'ex'):
        return ALL, 0, 0, None, 1
    if op == 'or' and a in (['a', 'a'], ['a']):
        return 0, 0, 0, None, 1  # (the carry cleared; a condition on a: its load is read as `or a, a` below)
    if op in ('rlca', 'rrca', 'rla', 'rra', 'cpl', 'daa', 'neg'):
        return R['a'], 0, 0, None, 1
    return regs(rest), 0, 0, None, 1

FLOAT = re.compile(r'call __f(add|sub|mul|div|cmp|neg|rem|to\w+)\w*$')

def high_byte(code, P, lab, i, r):
    """whether what r holds after instruction i is next used as a float's high byte"""
    todo, seen = [i + 1], set()
    while todo and len(seen) < 300:
        i = todo.pop()
        if i >= len(code) or i in seen: continue
        seen.add(i)
        x = code[i][1]; rd, w, _, to, falls = P[i]
        if FLOAT.match(x): return True
        if re.match(r'ld \(.*\+ 3\), %s$' % r, x) or re.match(r'ld \(ix - \d+\), %s$' % r, x) and wide_below(code, i): return True
        if to in lab: todo.append(lab[to])
        if falls and not (rd | w) & R[r]: todo.append(i + 1)
    return False

def wide_below(code, i):
    """`ld (ix - n), r` stores the byte above a 24-bit value stored by the instruction before"""
    n = int(re.search(r'- (\d+)', code[i][1])[1])
    return bool(re.match(r'ld \(ix - %d\), (hl|bc|de|iy)$' % (n + 3), code[i - 1][1]))

def check(name, code, lab):
    n = len(code); P = [parse(x) for _, x in code]
    saved = {}  # pop: its push, where the pair only keeps a register around other work
    st = []
    ends = {v for v in lab.values()}
    for i, (_, x) in enumerate(code):
        if i in ends or P[i][3] or x.startswith(('call', 'ret', 'jp', 'jr')):
            st = []
        elif x.startswith('push '):
            st.append(i)
        elif x.startswith('pop ') and st:
            j = st.pop()
            if code[j][1][5:] == x[4:] and x[4:] in R:
                saved[i] = j; saved[j] = -1
    # `or a, a` reads a unless `sbc hl, r` follows (then it only clears the carry)
    rd = [p[0] | (1 if x in ('or a, a', 'or a') and not (i + 1 < n and code[i + 1][1].startswith(('sbc', 'adc'))) else 0)
          for i, (p, (_, x)) in enumerate(zip(P, code))]
    at = {}  # live at each label
    while True:
        live, keep, out, new = ALL, {}, [], dict(at)
        for i in range(n - 1, -1, -1):
            _, w, load, to, falls = P[i]
            if not falls: live = 0
            if to: live |= at.get(to, 0) if to in lab else ALL
            if i in saved:
                r = R[code[i][1].split()[1]]
                if saved[i] >= 0: keep[saved[i]] = live & r; live &= ~r
                else: live = live & ~r | keep[i]
            else:
                if load and w and not w & live and any(live & R[r] and not w & R[r] and high_byte(code, P, lab, i, r) for r in 'ae'): out.append(i)
                live = live & ~w | rd[i]
            for l in lab_at.get(i, ()): new[l] = live
        if new == at: return [(code[i][0], code[i][1]) for i in reversed(out)]
        at = new

bad = []
func, code, lab, lab_at = '?', [], {}, {}
def done():
    if code:
        for l in [l for l, i in lab.items() if i >= len(code)]: del lab[l]
        bad.extend((func, *b) for b in check(func, code, lab))
for i, l in enumerate(open(sys.argv[1], encoding='utf-8', errors='replace'), 1):
    x = l.split(';')[0].strip()
    if not x:
        continue
    if x.endswith(':'):
        if x.startswith('.L'):
            lab[x[:-1]] = len(code); lab_at.setdefault(len(code), []).append(x[:-1])
        else:
            done(); func, code, lab, lab_at = x[:-1], [], {}, {}
    elif x[0] != '.':
        code.append((i, re.sub(r'\s+', ' ', x)))
done()
if bad:
    print('v15_loadcheck: a float lost its high byte (see the docstring; the way out: a separate loop or variable):')
for f, i, x in bad:
    print(f'{f}: line {i} `{x}` is never read, and a float goes on with another high byte')
sys.exit(bool(bad))
