#!/usr/bin/env python3
"""compare.py <out-before> <out-after>: what got worse, then changed answers, then totals.
Exit code 1 when a case got worse."""
import collections, sys
RANK = ['correct', 'decimal', 'unevaluated', 'unverified', 'error', 'timeout', 'wrong']
TAGS = ('jump', 'complex', 'neg-param')
def load(p):
    r = {}
    for l in open(p):
        c, ms, note, q, ans = l.rstrip('\n').split('\t')
        r[q] = c, float(ms), note, ans
    return r
def rank(x): return RANK.index(x[0]), sum(t in x[2].split() for t in TAGS)
def label(x): return x[0] + (f' [{x[2]}]' if x[2] else '')
def texts(q):
    print(f'  {q}')
    for n, r in (('before', a[q]), ('after ', b[q])): print(f'    {n} {len(r[3]):4}  {label(r)}: {r[3]}')
if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    a, b = load(sys.argv[1]), load(sys.argv[2])
    both = [q for q in a if q in b]
    worse = sorted((q for q in both if rank(b[q]) > rank(a[q])), key=lambda q: rank(b[q]), reverse=True)
    better = [q for q in both if rank(b[q]) < rank(a[q])]
    same = [q for q in both if q not in worse and q not in better and a[q][3] != b[q][3]]
    for title, l in (('WORSE', worse), ('BETTER', better), ('SAME CLASS, OTHER TEXT', same)):
        print(f'== {title}: {len(l)}')
        for q in l: texts(q)
    print('== TOTALS')
    na, nb = (collections.Counter(r[q][0] for q in both) for r in (a, b))
    for c in RANK: print(f'  {c:12} {na[c]:5} -> {nb[c]:5}')
    longer = sum(len(b[q][3]) > len(a[q][3]) for q in both); shorter = sum(len(b[q][3]) < len(a[q][3]) for q in both)
    print(f'  answers longer {longer}, shorter {shorter}; time {sum(a[q][1] for q in both):.0f} -> {sum(b[q][1] for q in both):.0f} ms')
    for q in a.keys() ^ b.keys(): print('  only in one file:', q)
    sys.exit(bool(worse))
