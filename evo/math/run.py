#!/usr/bin/env python3
"""run.py [-S | -A] [-H heap bytes] [-j jobs] [-t seconds] [-n first problems] [-o name] <file>: each problem (a line, up to a tab) in a fresh start of
math.elf on an emulated Cortex-M33 and in the PC build, and what differs; with -S their steps, with -A their analysis. Prints the memory each took at its
peak: heap (claimed from the system, gaps included) and stack. The rest is in flowce-bench/evo/<-o, else run>.txt. Needs unicorn (pip)."""
import argparse, os, re, struct, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor
from unicorn import *; from unicorn.arm_const import *
B = os.environ.get('BENCH') or os.path.realpath(os.path.dirname(os.path.abspath(__file__)) + '/../../../flowce-bench')
RAM, HOST = 0x20000000, 0x30000000
a = argparse.ArgumentParser(); a.add_argument('file'); a.add_argument('-S', action='store_true'); a.add_argument('-A', action='store_true'); a.add_argument('-H', type=int, default=8 << 20)
a.add_argument('-j', type=int, default=12); a.add_argument('-t', type=int, default=60); a.add_argument('-n', type=int); a.add_argument('-o', default='run'); a.add_argument('-s', type=int, default=1 << 20)
A = a.parse_args(); OPT = ['-S' if A.S else '-A' if A.A else '-p', '-k', '-e']
d = open(f'{B}/evo/math.elf', 'rb').read(); ph, n = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
SEG = [struct.unpack_from('<8I', d, ph + 32 * i) for i in range(n)]
SYM = {l.split()[2]: int(l.split()[0], 16) for l in open(f'{B}/evo/math.sym') if len(l.split()) == 3}
def arm(q):
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS); u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M33)
    u.mem_map(0x8000000, 4 << 20, UC_PROT_READ | UC_PROT_EXEC); u.mem_map(RAM, 32 << 20); u.mem_map(HOST, 0x1000); u.mem_write(HOST, b'\x70\x47' * 64)
    for t, off, va, pa, fs, ms, fl, al in SEG:
        if t == 1 and fs: u.mem_write(va, d[off:off + fs])
    heap = SYM['__bss_end'] + 7 & ~7; low = RAM + (24 << 20); top = low + A.s # the stack far from the heap, filled to see how deep it went
    u.mem_write(low, b'\xa5' * A.s)
    args, p, av = [b'x', *(o.encode() for o in OPT), q.encode()], RAM + (30 << 20), []
    for s in args: av.append(p); u.mem_write(p, s + b'\0'); p += len(s) + 1
    p = p + 7 & ~7; u.mem_write(p, struct.pack(f'<{len(av) + 1}I', *av, 0))
    out, st, t0 = bytearray(), {'exit': None, 'oom': 0}, time.monotonic()
    def hook(u, at, size, _):
        r = [u.reg_read(x) for x in (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2)]; i = (at - HOST) // 2
        if i == 0: st['exit'] = r[0]; u.emu_stop()
        elif i == 1:
            if r[0] == 1: out.extend(u.mem_read(r[1], r[2]))
            u.reg_write(UC_ARM_REG_R0, r[2])
        elif i == 2: u.mem_write(r[1], struct.pack('<Q', int((time.monotonic() - t0) * 1e6)))
        elif i == 3: st['oom'] = st['oom'] or r[2]
    u.hook_add(UC_HOOK_CODE, hook, begin=HOST, end=HOST + 8)
    for r, v in ((UC_ARM_REG_R0, len(av)), (UC_ARM_REG_R1, p), (UC_ARM_REG_R2, heap), (UC_ARM_REG_R3, heap + A.H), (UC_ARM_REG_R9, SYM['_GLOBAL_OFFSET_TABLE_']), (UC_ARM_REG_SP, top)): u.reg_write(r, v)
    why = ''
    try:
        u.emu_start(SYM['_start'] | 1, HOST + 0x800, timeout=A.t * 1000000)
        if st['exit'] is None: why = 'time'
        elif st['exit']: why = f"exit {st['exit']}"
    except UcError as e: why = f"{e} at {u.reg_read(UC_ARM_REG_PC):#x} from {u.reg_read(UC_ARM_REG_LR):#x}"
    s = bytes(u.mem_read(low, A.s)); w = lambda n: struct.unpack('<I', u.mem_read(SYM[n], 4))[0]
    return out.decode('latin1'), why, st['oom'], w('heap_at') - heap, w('heap_peak'), A.s - (len(s) - len(s.lstrip(b'\xa5'))), time.monotonic() - t0
def pc(q): return subprocess.run([f'{B}/host/bin/hostgiac-worktree', *OPT, q], capture_output=True, timeout=120).stdout.decode('latin1')
clean = lambda t: re.sub(r', *\d* ms\]', ']', t).strip()
def go(q): return q, arm(q), pc(q)
if __name__ == '__main__':
    Q = [l.rstrip('\n').split('\t')[0] for l in open(A.file) if l.strip() and l[0] != '#'][:A.n]
    with ProcessPoolExecutor(A.j) as p: R = list(p.map(go, Q))
    bad = order = 0
    with open(f'{B}/evo/{A.o}.txt', 'w') as f:
        for q, (o, why, oom, used, peak, stack, t), want in R:
            o, want = clean(o), clean(want); same = 'ok  ' if o == want and not why else 'ORD ' if sorted(o.replace('+', '')) == sorted(want.replace('+', '')) and not why else 'DIFF'; bad += same == 'DIFF'; order += same == 'ORD '
            f.write(f'{same} heap {used} ({peak} live) stack {stack} {t:.1f}s oom {oom} {why}\t{q}\n' + ('' if same == 'ok  ' else f'  evo {o}\n  pc  {want}\n'))
    print(len(R), 'problems,', bad, 'differ,', order, 'have the same characters in another order (giac sorts by the address of functions),', sum(1 for r in R if r[1][2]), 'ran out of memory')
    for i, n in ((3, 'heap'), (4, 'live'), (5, 'stack')):
        v = sorted(((r[1][i], r[0]) for r in R), reverse=True); print(n, 'median', v[len(v) // 2][0], '| most:', *(f'{b} {q[:60]};' for b, q in v[:6]))
