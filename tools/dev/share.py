#!/usr/bin/env python3
"""share.py <in.s> <signatures.ll> <assembler> <out.s> [min=5] [hot=file]: repeated instruction runs of the
link step's assembly become small shared functions (the makefile runs it; nothing else changes).

The compiler's own outliner leaves out runs that push arguments, and those are most of giac: 25,000 times
`push hl; call ~gen; pop hl`. A run is shared only if replacing it by a call cannot be noticed:
- no label, jump, return or mention of sp inside, and it never pops more than it pushed;
- each function it calls is in the .ll with fixed arguments, all of them pushed inside the run (the return
  address of the shared function would otherwise shift them). Runtime helpers are not in the .ll: never shared.
min: bytes a run must be longer than a call by (1: smallest app, more calls). hot: a list of functions left alone, the ones
where the time goes (tools/dev/hot.txt; flowce-bench/hotlist.py makes it from a profile).
Self-check at each run: every shared run is expanded back and must give the input.
"""
import collections, heapq, os, re, subprocess, sys, tempfile
SRC, LL, AS, OUT = sys.argv[1:5]; opt = dict(a.split('=', 1) for a in sys.argv[5:])
MIN = int(opt.get('min', 5)); MAX = 24
base = lambda n: re.sub(r'(\.\d+|\.llvm\.\d+)+$', '', n) # (the numbers of static functions change with each build)
HOT = {base(n) for n in open(opt['hot']).read().split()} if opt.get('hot') else set()

def signatures():
    size = [(r'(ptr|i24|i16|i8|i1)\b', 3), (r'(i32|float|double|i48)\b', 6), (r'i64\b', 9)]; res = {}
    for l in open(LL, errors='replace'):
        m = re.match(r'(?:define|declare)\b.*?@("?)([^"( ]+)\1\((.*)\)', l)
        if not m or 'setjmp' in m[2] or 'longjmp' in m[2]: continue
        d = 0; p = ['']
        for ch in m[3]:
            d += (ch in '([{<') - (ch in ')]}>')
            if d < 0: break
            if ch == ',' and not d: p.append('')
            else: p[-1] += ch
        p = [q.strip() for q in p if q.strip()]
        n = [None if 'byval' in q or 'inreg' in q else next((s for t, s in size if re.match(t, q)), None) for q in p]
        if None not in n: res['_' + m[2]] = sum(n)
    return res

ARGS = signatures(); lines = open(SRC, errors='surrogateescape').read().split('\n')
KEY = [-1] * len(lines); ids = {}; text = []; code = skip = False # -1: ends a run, -2: a comment or .loc-like line inside one
for i, l in enumerate(lines):
    t = re.sub(r'\s+', ' ', l.split(';')[0]).strip()
    if not t: KEY[i] = -2; continue
    if t.startswith('.section'): code = t.startswith('.section .text'); continue
    if t in ('.text', '.data', '.bss'): code = t == '.text'; continue
    if t.endswith(':'):
        if not t.startswith('.'): skip = base(t[:-1]) in HOT
        continue
    if t[0] == '.' or not code or skip or re.match(r'd[bwl]\b|d24\b|d32\b|"', t) or '"' in t or "'" in t or '$' in t: continue
    if t not in ids: ids[t] = len(ids); text.append(t)
    KEY[i] = ids[t]
kind = []; plain = []
for t in text:
    m = re.match(r'call (?:(?:nz|z|nc|c|p|m|po|pe), )?(\S+)$', t)
    if m: k = ('c', ARGS[m[1]]) if m[1] in ARGS else ('x', 0)
    elif re.search(r'\bsp\b', t) or re.match(r'(jr|jp|djnz|ret|reti|retn|rst|call|di|ei|halt|rsmix|stmix)\b', t): k = ('x', 0)
    else: k = ('+', 3) if re.match(r'(push|pea)\b', t) else ('-', 3) if re.match(r'pop\b', t) else ('.', 0)
    kind.append(k)
with tempfile.TemporaryDirectory() as d: # the instructions' lengths, from the assembler
    ok = [i for i, k in enumerate(kind) if k[0] != 'x']
    open(d + '/a.s', 'w').write('\t.assume adl=1\n' + ''.join(f'q{n}:\n\t{text[i]}\n' for n, i in enumerate(ok)) + f'q{len(ok)}:\n')
    subprocess.run([AS, '-march=ez80+full', '-o', d + '/a.o', d + '/a.s'], stderr=subprocess.DEVNULL, check=True)
    nm = subprocess.run([os.path.join(os.path.dirname(AS), 'z80-none-elf-nm'), d + '/a.o'], capture_output=True, text=True, check=True).stdout
    at = {int(m[2]): int(m[1], 16) for m in re.finditer(r'^(\w+) \w q(\d+)$', nm, re.M)}
    LEN = dict((i, at[n + 1] - at[n]) for n, i in enumerate(ok))
P = [i for i, k in enumerate(KEY) if k != -2]; K = [KEY[i] for i in P] # (comments dropped)

def runs(i): # (end, bytes) of each run from i that can be shared
    d = b = 0
    for j in range(i, min(i + MAX, len(K))):
        if K[j] < 0: return
        k, n = kind[K[j]]
        if k == 'x': return
        if k == '+': d += n
        elif k == '-':
            d -= n
            if d < 0: return
        elif k == 'c' and d < n: return
        b += LEN[K[j]]
        if not d and b >= 4 + MIN: yield j + 1, b

cnt = collections.Counter(tuple(K[i:j]) for i in range(len(K)) for j, _ in runs(i))
occ = collections.defaultdict(list); size = {}
for i in range(len(K)):
    for j, b in runs(i):
        w = tuple(K[i:j])
        if cnt[w] > 1: occ[w].append(i); size[w] = b
gain = lambda n, b: n * (b - 4) - (b + 1)
heap = [(-gain(len(o), size[w]), w) for w, o in occ.items() if gain(len(o), size[w]) > 0]; heapq.heapify(heap)
used = bytearray(len(K)); at = {}; shared = []; saved = 0
while heap: # the best run first; places taken since are recounted
    g, w = heapq.heappop(heap); n = len(w); last = -1; o = []
    for i in occ[w]:
        if i >= last and not any(used[i:i + n]): o.append(i); last = i + n
    G = gain(len(o), size[w])
    if G <= 0: continue
    if heap and -G > heap[0][0]: occ[w] = o; heapq.heappush(heap, (-G, w)); continue
    saved += G
    for i in o: used[i:i + n] = b'\1' * n; at[i] = len(shared)
    shared.append((w, len(o)))
out = []; back = []; k = 0; pos = {p: i for i, p in enumerate(P)}; end = -1
for p, l in enumerate(lines):
    i = pos.get(p)
    if p < end: continue
    if i in at:
        w = shared[at[i]][0]; end = P[i + len(w) - 1] + 1
        out.append(f'\tcall\t__share_{at[i]}'); back += w
    else:
        out.append(l)
        if i is not None: back.append(K[i])
assert back == K, 'share.py: the shared runs do not expand to the input'
for n, (w, _) in enumerate(shared):
    out += [f'\t.section\t.text.__share_{n},"ax",@progbits', f'__share_{n}:'] + ['\t' + text[k] for k in w] + ['\tret']
open(OUT, 'w', errors='surrogateescape').write('\n'.join(out) + '\n')
print(f'share.py: {len(shared)} runs shared at {len(at)} places, {saved} bytes less')
