#!/usr/bin/env python3
"""keeps.py [-n 60] [name,name+name...]: bytes of flash that go when typed commands (command table) or functions leave the last build.
No names: every command alone, largest first. a+b: together (a name that is not a command: every function whose readable name matches it as a regex is cut out).
Read from src15n/obj/DEMO.o by reachability; the linker's merging of equal functions makes it a few percent off."""
import re, subprocess, sys, collections, os
os.chdir(os.path.dirname(os.path.abspath(__file__))); O = 'src15n/obj/DEMO.o'
run = lambda *a: subprocess.run(a, capture_output=True, text=True).stdout
size = {}; name = {}; rel = {}
for m in re.finditer(r'^\s*\[\s*(\d+)\]\s(\S*)\s+(PROGBITS|RELA|NOBITS|INIT_ARRAY)\s+\w+ \w+ (\w+) \w+\s+(\w*)\s+(\d+)\s+(\d+)', run('readelf', '-SW', O), re.M):
    i, n, t, s, fl, lk, inf = m.groups(); i = int(i)
    if t != 'RELA' and 'A' in fl: name[i] = n; size[i] = 0 if t == 'NOBITS' else int(s, 16)
byname = {n: i for i, n in name.items()}; sym = {}
for l in run('readelf', '-sW', O).split('\n'):
    p = l.split()
    if len(p) >= 8 and p[6].isdigit(): sym[int(p[0][:-1])] = (int(p[6]), p[7])
edges = collections.defaultdict(list); cur = None
for l in run('readelf', '-rW', O).split('\n'):
    if l.startswith('Relocation'): cur = byname.get(re.search(r"'\.rela(\S*)'", l)[1]); continue
    p = l.split()
    if cur and len(p) > 3 and re.fullmatch(r'[0-9a-f]{8}', p[0]):
        s = sym.get(int(p[1], 16) >> 8)
        if s and s[0] in name: edges[cur].append((int(p[0], 16), s[0]))
dem = dict(zip(name, subprocess.run(['c++filt'], input='\n'.join(re.sub(r'^\.(text|rodata|data|bss)\.(_(?=_Z))?', '', n) for n in name.values()), capture_output=True, text=True).stdout.split('\n')))
tab = next(i for i, n in name.items() if 'builtin_lexer_tab' in n and edges[i]); te = sorted(edges[tab])
cmds = [re.sub(r'.*?(alias_)?at_', '', dem[e[1]].split('::')[-1]) for e in te]
root = [i for i, n in name.items() if n in ('.text', '.data', '.data.ramcode') or n.startswith(('.init', '.fini', '.ctors')) or n.endswith(('._main', '.__start', '._start'))]
def reach(cut=(), dead=()):
    seen = set(root); st = list(root)
    while st:
        i = st.pop()
        for k, j in (enumerate(e[1] for e in te) if i == tab else ((None, e[1]) for e in edges[i])):
            if j in seen or j in dead or (k in cut if k is not None else False): continue
            seen.add(j); st.append(j)
    return seen
if __name__ == '__main__':
    full = reach(); tot = sum(size[i] for i in full); a = sys.argv[1:]; N = 60
    if a[:1] == ['-n']: N = int(a[1]); a = a[2:]
    print(f'reached {tot} of {sum(size.values())} B, {len(cmds)} commands')
    if a:
        for g in ' '.join(a).replace(',', ' ').split():
            cut = set(); dead = set()
            for n in g.split('+'):
                if n in cmds: cut.add(cmds.index(n))
                else: dead |= {i for i in name if re.search(n, dem[i])}
            r = full - reach(cut, dead); print(f'{sum(size[i] for i in r):7d} {g}:', ' '.join(f'{dem[i].split("(")[0].split("::")[-1][:28]}:{size[i]}' for i in sorted(r, key=lambda i: -size[i])[:9]))
    else:
        R = sorted(((sum(size[i] for i in full - reach({k})), c) for k, c in enumerate(cmds)), reverse=True)
        for s, c in R[:N]: print(f'{s:7d} {c}')
