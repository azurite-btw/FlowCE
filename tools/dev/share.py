#!/usr/bin/env python3
"""share.py <in.s> <signatures.ll> <assembler> <out.s> [min=5] [hot=file]: repeated instruction runs of the
link step's assembly become small shared functions (the makefile runs it; nothing else changes).

The compiler's own outliner leaves out runs that push arguments, and those are most of giac: 25,000 times
`push hl; call ~gen; pop hl`. A run is shared only if replacing it by a call cannot be noticed:
- no label, jump, return or mention of sp inside, and it never pops more than it pushed;
- each function it calls is in the .ll with fixed arguments, all of them pushed inside the run (the return
  address of the shared function would otherwise shift them). Runtime helpers are not in the .ll: those listed below take registers.
It goes over its own result a second time: runs with calls of the first round's functions in them.
min: bytes a run must be longer than a call by (1: smallest app, more calls). hot: a list of functions left alone, the ones
where the time goes (tools/dev/hot.txt; flowce-bench/hotlist.py makes it from a profile).
Then the ends of functions (tail=<bytes>, 0: not): what comes before a return or a jump to another function, without a label
or a branch inside, is the same in many. Each such end becomes a jump to one copy, a longer copy ends with a jump to a
shorter one. Nothing can notice it: the stack and the registers are as before. tail: the least bytes of an end.
Before both, the first instructions of functions with a stack frame are shared by the frame's size; after both, jumps within reach
become the short ones (see frames and jumps).
Self-check at each run: every shared run and end is expanded back and must give the input.
"""
import collections, functools, gc, heapq, os, re, subprocess, sys, tempfile
gc.disable() # (millions of tuples, no cycles: half the time)
SRC, LL, AS, OUT = sys.argv[1:5]; opt = dict(a.split('=', 1) for a in sys.argv[5:])
MIN = int(opt.get('min', 5)); TAIL = int(opt.get('tail', 7)); MAX = 24; ROUNDS = int(opt.get('rounds', 2))
base = lambda n: re.sub(r'(\.\d+|\.llvm\.\d+)+$', '', n) # (the numbers of static functions change with each build)
HOT = {base(n) for n in open(opt['hot']).read().split()} if opt.get('hot') else set()

@functools.cache # (the same few lines, over and over)
def clean(l): return re.sub(r'\s+', ' ', l.split(';')[0]).strip()
@functools.cache
def data(t): return bool(re.match(r'd[bwl]\b|d24\b|d32\b|"', t) or '"' in t or "'" in t or '$' in t)
@functools.cache
def iy(t): # what an instruction does to iy: 'jump', 'ret', 'call' (and its match), False: writes it, True: reads it, None: neither
    for k, x in ('jump', r'(?:jp|jr|djnz) (?:(\w+), )?(\S+)$'), ('ret', r'ret\b ?(\w*)'), ('call', r'call (?:\w+, )?(\S+)$'):
        if m := re.match(x, t): return k, m
    if re.match(r'(ld iy, [^i]*$|ld iy, \(ix|lea iy, ix|pop iy$)', t): return False
    return True if re.search(r'\biy', t) or re.match(r'(rst|ex|exx|jp)\b(?! de, hl)', t) else None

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
# The runtime's number routines: arguments and result in registers (the 64-bit ones, __ll..., take the stack)
ARGS.update((f'__{n}', 0) for n in ('idivs idivu irems iremu imulu ineg inot iand ior ixor ishl ishru ishru_1 ishrs ishrs_1 icmpzero '
    'ladd ladd_1 lsub lsub_1 lmulu land lor lneg lshl lshru lshrs lcmpu lcmps lcmpzero ldivu ldivs lremu fadd fsub fmul fdiv fneg ltof ultof ftol '
    'sand sor snot sneg sshl sshru sshrs smulu sdivs sdivu bshl bshru bremu').split())

def far(lines): # a local beyond ix's reach: lea iy, ix+n; ld de, m; add iy, de; ld hl, (iy+0) (12 bytes), by hl itself (10), where iy is not read after
    keep = lambda f: 'OUTLINED' in f or re.match(r'_(?!_Z)_', f) # (what may read iy: the compiler's own shared runs, the runtime's helpers)
    S = []; code = False
    for i, l in enumerate(lines):
        t = clean(l)
        if not t: continue
        if t.startswith('.section') or t in ('.text', '.data', '.bss'):
            code = t.startswith('.section .text') or t == '.text'
            if code: S.append([])
        elif code and (t.endswith(':') or t[0] != '.'): S[-1].append((i, t))
    n = 0
    for s in S:
        if not any(t == 'add iy, de' for _, t in s): continue
        out = any(t.endswith(':') and 'OUTLINED' in t for _, t in s); at = {}; old = None; here = {t[:-1] for _, t in s if t.endswith(':')}
        while at != old: # iy's use, backwards, until the loops settle
            old = dict(at); live = True; after = [True] * len(s)
            for k in range(len(s) - 1, -1, -1):
                t = s[k][1]; after[k] = live
                if t.endswith(':'): at[t[:-1]] = live
                elif type(u := iy(t)) is not tuple: live = live if u is None else u
                elif u[0] == 'jump':
                    to = old.get(u[1][2], False) if u[1][2] in here else True
                    live = to or live if u[1][1] or t.startswith('djnz') else to
                elif u[0] == 'ret': live = out or bool(u[1][1]) and live
                else: live = live or bool(keep(u[1][1]))
        for k in range(len(s) - 3):
            (a, x), (b, y), (c, z), (d, w) = s[k:k + 4]
            if z == 'add iy, de' and w == 'ld hl, (iy + 0)' and not after[k + 3] and re.match(r'ld de, -?\d+$', y) and (m := re.match(r'lea iy, (ix [+-] \d+)$', x)):
                lines[a] = f'\tlea\thl, {m[1]}'; lines[c] = '\tadd\thl, de'; lines[d] = '\tld\thl, (hl)'; n += 1
    print(f'share.py: {n} locals far down the stack read by hl alone, {2 * n} bytes less')
    return lines

def frames(lines): # ld hl, -9; call __frameset (8 bytes): a call of a function that does the two (4), one for each size used often enough
    code = skip = False; last = None; at = []
    for i, l in enumerate(lines):
        t = clean(l)
        if not t: continue
        if t.startswith('.section') or t in ('.text', '.data', '.bss'): code = t.startswith('.section .text') or t == '.text'
        elif t.endswith(':') and t[0] != '.': skip = base(t[:-1]) in HOT
        elif t == 'call __frameset' and code and not skip and last and (m := re.match(r'ld hl, -(\d+)$', last[1])): at.append((last[0], i, m[1]))
        last = (i, t)
    n = collections.Counter(z for _, _, z in at); n = {z: c for z, c in n.items() if 4 * c > 8}
    for a, b, z in at:
        if z in n: lines[a] = ''; lines[b] = f'\tcall\t__frame_{z}'
    for z in n: lines += [f'\t.section\t.text.__frame_{z},"ax",@progbits', f'__frame_{z}:', f'\tld\thl, -{z}', '\tjp\t__frameset']
    print(f'share.py: {len(n)} sizes of stack frames, {sum(4 * c - 8 for c in n.values())} bytes less')
    return lines
def share(lines, first): # repeated runs, numbered from first
    KEY = [-1] * len(lines); ids = {}; text = []; code = skip = False # -1: ends a run, -2: a comment or .loc-like line inside one
    for i, l in enumerate(lines):
        t = clean(l)
        if not t: KEY[i] = -2; continue
        if t.startswith('.section'): code = t.startswith('.section .text'); continue
        if t in ('.text', '.data', '.bss'): code = t == '.text'; continue
        if t.endswith(':'):
            if not t.startswith('.'): skip = base(t[:-1]) in HOT
            continue
        if t[0] == '.' or not code or skip or data(t): continue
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

    reach = [MAX] * len(K) # how long a run from i can be and still be found elsewhere
    for n in 2, 4, 8, 12, 16:
        g = [tuple(K[i:i + n]) for i in range(len(K))]; c = collections.Counter(g)
        for i, w in enumerate(g):
            if c[w] < 2 and reach[i] >= n: reach[i] = n - 1
    del g, c
    def runs(i): # (end, bytes) of each run from i that can be shared
        d = b = 0
        for j in range(i, min(i + reach[i], len(K))):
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
            if cnt[w] < 2: break # (nor any longer one)
            occ[w].append(i); size[w] = b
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
            out.append(f'\tcall\t__share_{first + at[i]}'); back += w
        else:
            out.append(l)
            if i is not None: back.append(K[i])
    assert back == K, 'share.py: the shared runs do not expand to the input'
    for n, (w, _) in enumerate(shared):
        out += [f'\t.section\t.text.__share_{first + n},"ax",@progbits', f'__share_{first + n}:'] + ['\t' + text[k] for k in w] + ['\tret']
    ARGS.update((f'__share_{first + n}', 0) for n in range(len(shared)))
    print(f'share.py: {len(shared)} runs shared at {len(at)} places, {saved} bytes less')
    return out, first + len(shared)

def lengths(T): # the bytes of each instruction, from the assembler
    with tempfile.TemporaryDirectory() as d:
        T = [re.sub(r'\b\d+[fb]$', '0', re.sub(r'^jr\b', 'jp', t)) for t in T] # (a local label is not known here)
        open(d + '/a.s', 'w').write('\t.assume adl=1\n' + ''.join(f'q{n}:\n\t{t}\n' for n, t in enumerate(T)) + f'q{len(T)}:\n')
        subprocess.run([AS, '-march=ez80+full', '-o', d + '/a.o', d + '/a.s'], stderr=subprocess.DEVNULL, check=True)
        nm = subprocess.run([os.path.join(os.path.dirname(AS), 'z80-none-elf-nm'), d + '/a.o'], capture_output=True, text=True, check=True).stdout
        a = {int(m[2]): int(m[1], 16) for m in re.finditer(r'^(\w+) \w q(\d+)$', nm, re.M)}
        return [a[n + 1] - a[n] for n in range(len(T))]

def tails(lines):
    sys.setrecursionlimit(9999)
    ids = {}; text = []; I = []; code = skip = False # I: (line, instruction), -1: a label or anything else that ends a run
    for i, l in enumerate(lines):
        t = clean(l)
        if not t: continue
        k = -1
        if t.startswith('.section'): code = t.startswith('.section .text')
        elif t in ('.text', '.data', '.bss'): code = t == '.text'
        elif t.endswith(':'):
            if not t.startswith('.'): skip = base(t[:-1]) in HOT
        elif not (t[0] == '.' or not code or skip or data(t)):
            if t not in ids: ids[t] = len(text); text.append(t)
            k = ids[t]
        I.append((i, k))
    size = lengths(text)
    branch = [bool(re.match(r'(jr|jp) \w+ ?,|djnz|ret \w|(jr|jp) .*(\.L|\b\d+[fb]$)|jr\b', t)) for t in text]
    end = [bool(re.match(r'(ret|reti|retn|jp [^,]+)$', t)) for t in text]
    root = [{}, 0, 0, 0, None]; sites = [] # a node: its children by the instruction before, sites, those that end here, bytes, its number
    for p, (_, k) in enumerate(I):
        if k < 0 or not end[k] or branch[k]: continue
        w = [k]; q = p - 1
        while q >= 0 and I[q][1] >= 0 and not branch[I[q][1]] and not end[I[q][1]] and len(w) < 60: w.append(I[q][1]); q -= 1
        nd = root; nd[1] += 1
        for k in w:
            nd = nd[0].setdefault(k, [{}, 0, 0, nd[3] + size[k], None]); nd[1] += 1
        nd[2] += 1; sites.append((p, w))
    memo = {}
    def best(nd, b): # (bytes saved below nd, with a copy of b bytes to jump to; whether nd gets its own copy)
        if (id(nd), b) in memo: return memo[id(nd), b]
        def rest(b):
            s = nd[2] * max(0, b - 4)
            for c in nd[0].values(): s += best(c, b)[0] if c[1] > 1 else max(0, b - 4)
            return s
        x = rest(b); y = rest(nd[3]) - (nd[3] - b + (4 if b else 0)) if nd[3] >= TAIL and nd[3] > b + 4 else -1
        memo[id(nd), b] = r = (y, True) if y > x else (x, False)
        return r
    saved = best(root, 0)[0]; body = []; place = {}
    for p, w in sites:
        nd = root; b = 0; at = None; n = 0
        for d, k in enumerate(w):
            nd = nd[0][k]
            if nd[1] < 2: break
            if best(nd, b)[1]:
                if nd[4] is None: nd[4] = len(body); body.append((w[n:d + 1][::-1], at))
                at = nd[4]; b = nd[3]; n = d + 1
        if at is not None: place[p] = (n, at)
    def whole(n): return body[n][0] + (whole(body[n][1]) if body[n][1] is not None else [])
    cut = {}
    for p, (n, at) in place.items():
        assert [k for _, k in I[p - n + 1:p + 1]] == whole(at), 'share.py: an end does not expand to the input'
        cut[I[p - n + 1][0]] = (I[p][0], at)
    out = []; i = 0
    while i < len(lines):
        if i in cut: out.append(f'\tjp\t__tail_{cut[i][1]}'); i = cut[i][0] + 1
        else: out.append(lines[i]); i += 1
    for n, (w, at) in enumerate(body):
        out += [f'\t.section\t.text.__tail_{n},"ax",@progbits', f'__tail_{n}:'] + ['\t' + text[k] for k in w] + ([f'\tjp\t__tail_{at}'] if at is not None else [])
    print(f'share.py: {len(body)} ends of functions shared at {len(place)} places, {saved} bytes less')
    return out

def jumps(lines): # last: call f; ret is jp f, and a jump within reach is the short one (the compiler chose before all this)
    ids = {}; text = []; F = []; f = None # F: the sections; an item: (line, label or None, instruction or None)
    for i, l in enumerate(lines):
        t = clean(l)
        if not t: continue
        if t.startswith('.section') or t in ('.text', '.data', '.bss'):
            f = [] if t.startswith('.section .text') else None
            if f is not None: F.append(f)
        elif f is None: continue
        elif t.endswith(':'): f.append((i, t[:-1], None))
        elif t[0] != '.':
            if t not in ids: ids[t] = len(text); text.append(t)
            f.append((i, None, ids[t]))
        elif not re.match(r'\.(local|globl|weak|hidden|type|size|assume|file|ident|addrsig|addrsig_sym|loc|cfi_\w+)\b', t): f.append((i, None, None)) # (data: left alone)
    calls = short = 0
    for f in F:
        for k in range(len(f) - 1):
            (i, _, a), (j, _, b) = f[k], f[k + 1]
            if a is not None and b is not None and text[b] == 'ret' and (m := re.match(r'call (\S+)$', text[a])) and ARGS.get(m[1]) == 0:
                t = 'jp ' + m[1]
                if t not in ids: ids[t] = len(text); text.append(t)
                lines[i] = '\tjp\t' + m[1]; lines[j] = ''; f[k] = (i, None, ids[t]); f[k + 1] = (j, '', None); calls += 1
    size = lengths(text)
    for f in F:
        if any(n is None and k is None or k is not None and re.match(r'd[bwl]\b|d24\b|d32\b|"', text[k]) for _, n, k in f): continue
        b = [0 if k is None else 2 if re.match(r'(jr|djnz)\b', text[k]) else size[k] for _, _, k in f]; at = {n: q for q, (_, n, _) in enumerate(f) if n}
        J = {q: (m[1], m[2]) for q, (_, _, k) in enumerate(f) if k is not None and (m := re.match(r'jp ((?:n?[zc], )?)(\.L\w+)$', text[k])) and m[2] in at}
        while True: # (each short one brings others in reach)
            pos = [0]
            for x in b: pos.append(pos[-1] + x)
            new = [q for q, (_, n) in J.items() if -128 <= pos[at[n]] - pos[q + 1] + (2 if at[n] < q else 0) <= 127]
            if not new: break
            for q in new: c, n = J.pop(q); b[q] = 2; lines[f[q][0]] = f'\tjr\t{c}{n}'
            short += len(new)
    print(f'share.py: {calls} calls before a return are jumps, {short} jumps are short ones, {calls + 2 * short} bytes less')
    return lines

out = frames(far(lines)); n = 0
for _ in range(ROUNDS): out, n = share(out, n) # (again: runs with calls of the first round's functions in them)
if TAIL: out = tails(out)
out = jumps(out)
open(OUT, 'w', errors='surrogateescape').write('\n'.join(out) + '\n')
