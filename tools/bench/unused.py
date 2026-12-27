#!/usr/bin/env python3
"""unused.py [-d]: functions of src/ (not giac) that nothing names outside their own definition and declarations; -d deletes them. Repeats until none is left."""
import re, glob, sys, collections, os
os.chdir(os.path.expanduser('~/Projects/flowce/src')); DEL = '-d' in sys.argv; FORCE = {a for a in sys.argv[1:] if a[0] != '-'} # names: dead whatever still mentions them
fs = [f for e in ('c', 'cc', 'h', 'inc') for f in glob.glob('*.' + e) if 'fontdata' not in f and not f.startswith(('toolchain', 'allocator', 'ramcode', 'fake'))]
rd = lambda f: open(f, encoding='latin-1', newline='').read()
def blank(t): # comments and strings blanked, same length; asm text kept
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', lambda m: m[0] if m[0][0] == '"' and re.search(r'\b(call|jp|ld)\b.*_\w', m[0]) else re.sub(r'[^\n]', ' ', m[0]), t, flags=re.S)
ID = re.compile(r'\b[A-Za-z_]\w*\b'); ext = collections.Counter()
for f in glob.glob('giac/*.cc') + glob.glob('giac/*.h') + glob.glob('../tools/hostgiac/**/*.*', recursive=True) + glob.glob('../tests/host/*.*') + glob.glob('../tools/emu/*.py') + glob.glob('../../flowce-bench/*.py') + glob.glob('ustl/*.cc') + glob.glob('../ustl/*') + ['fake.cc', 'allocator_custom.c', 'ramcode.c', 'ramcode.h', 'toolchain_compat.h']:
    if os.path.isfile(f):
        try: ext.update(set(ID.findall(blank(rd(f)) if f.endswith(('.cc', '.h', '.c')) else rd(f))))
        except Exception: pass
KW = set('if for while switch return else do sizeof catch namespace struct class enum union'.split())
def tops(b): # top-level items: (start, end, brace start or None), namespaces and extern "C" are walked into
    i = 0; n = len(b); s = 0; par = 0; out = []
    while i < n:
        c = b[i]
        if c == '#' and b[b.rfind('\n', 0, i) + 1:i].strip() == '':
            while True:
                j = b.find('\n', i); j = n if j < 0 else j
                if b[j - 1] == '\\' or b[j - 2:j] == '\\\r': i = j + 1; continue
                break
            i = s = j + 1; continue
        if c == '(': par += 1
        elif c == ')': par -= 1
        elif c == ';' and not par: out.append((s, i + 1, None)); s = i + 1
        elif c == '}' : s = i + 1
        elif c == '{' and not par:
            h = b[s:i]
            if re.search(r'\bnamespace\b|\bextern\b\s*$', h) and '(' not in h: s = i + 1; i += 1; continue
            d = 0; k = i
            while k < n:
                if b[k] == '{': d += 1
                elif b[k] == '}':
                    d -= 1
                    if not d: break
                k += 1
            if re.search(r'=\s*$|\b(struct|class|enum|union)\b[^()]*$', h): i = k + 1; continue
            out.append((s, k + 1, i)); i = s = k + 1; continue
        i += 1
    return out
tot = 0; gone = []
while True:
    T = {f: rd(f) for f in fs}; B = {f: blank(t) for f, t in T.items()}; C = collections.Counter(); defs = collections.defaultdict(list); decl = collections.defaultdict(list)
    for f in fs:
        C.update(ID.findall(B[f]))
        for s, e, br in tops(B[f]):
            h = B[f][s:br] if br else B[f][s:e]
            m = re.match(r'\s*(?!return\b|using\b|typedef\b)[^=(]*?\b(\w+)\s*\(', re.sub(r'__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)', lambda x: ' ' * len(x[0]), h))
            if not m or m[1] in KW or 'template' in h or 'operator' in h or '::' in h[:m.end(1)].split()[-1]: continue
            if not re.match(r'\s*\S+[\s*&]+\S', h[:m.end(1)]) : continue
            (defs if br else decl)[m[1]].append((f, s, e))
    dead = [n for n in defs if n in FORCE or not ext[n] and C[n] - sum(len(re.findall(r'\b%s\b' % n, B[f][s:e])) for f, s, e in defs[n] + decl[n]) == 0 and n not in ('main',)]
    if not dead: break
    cuts = collections.defaultdict(list)
    for n in dead:
        gone.append(n)
        for f, s, e in defs[n] + decl[n]: cuts[f].append((s, e))
    for f, L in cuts.items():
        t = T[f]
        for s, e in sorted(L, reverse=True):
            # the item's own comment lines above it go too
            a = s
            while a < e and t[a] in ' \t\r\n': a += 1
            p = B[f].find(next(iter(re.findall(r'\S', B[f][s:e])), ''), s); a = p
            # keep earlier comments separated by an empty line
            pre = t[s:a]; k = max(pre.rfind('\n\n'), pre.rfind('\n\r\n')); st = s + k + 2 if k >= 0 else (s if s == 0 else s + (pre.find('\n') + 1 if '\n' in pre else 0))
            nl = t.find('\n', e); tail = t[e:nl] if nl >= 0 else t[e:]
            en = nl + 1 if tail.strip() == '' or tail.strip().startswith('//') else e
            tot += t[st:en].count('\n'); t = t[:st] + t[en:]
        T[f] = t
        if DEL: open(f, 'w', encoding='latin-1', newline='').write(t)
    print(len(dead), ' '.join(sorted(dead)), '\n')
    if not DEL: break
print('functions', len(gone), 'lines', tot)
